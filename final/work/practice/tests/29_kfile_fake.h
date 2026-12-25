// a pretend xv6 behind file.h: one process, ftable, inodes, a log, pipes
// a driver defines OWN_FD, OWN_CLOSE or OWN_WRITE when the answer writes those functions
#include "fail.h"
#include "file.h"

static const char *now = "";
static struct proc proc;
struct ftable ftable;
struct devsw devsw[NDEV];
static long long args[4];
static int held;                // spinlocks held now
static int acquires;            // acquire calls on ftable.lock
static int in_op;
static uint op_bytes;             // bytes writei wrote in this log operation
static uint max_op_bytes;         // the most bytes one log operation wrote
static int writes;                // writei calls in this case
static struct inode inodes[8];
static int pipe_closes, pipe_closed_writable;
static int fail_alloc;          // 1: filealloc returns 0
static int alloc_budget;        // > 0: filealloc fails after that many more
static void (*ilock_hook)(struct inode *ip);   // runs while ilock waits
static void (*release_hook)(void);              // runs after a release: another CPU's turn
static void (*iunlock_hook)(struct inode *ip); // runs after iunlock: another process's turn
static int writei_user_src = -1;               // >= 0: writei must get this user_src

struct proc *myproc(void)
{
    return &proc;
}

void argint(int n, int *ip)
{
    *ip = (int)args[n];
}

void argaddr(int n, uint64 *ip)
{
    *ip = (uint64)args[n];
}

void panic(char *s)
{
    fail("%s: panic(\"%s\")", now, s);
}

void acquire(struct spinlock *lk)
{
    want(!lk->locked, "%s: acquire of a spinlock this CPU holds: waits forever", now);
    lk->locked = 1;
    held++;
    if (lk == &ftable.lock)
        acquires++;
}

void release(struct spinlock *lk)
{
    want(lk->locked, "%s: release of a spinlock that is not held", now);
    lk->locked = 0;
    held--;
    if (release_hook)
        release_hook();
}

void begin_op(void)
{
    want(held == 0, "%s: begin_op can sleep: release the spinlock first", now);
    want(!in_op, "%s: begin_op twice", now);
    in_op = 1;
    op_bytes = 0;
}

void end_op(void)
{
    want(in_op, "%s: end_op without begin_op", now);
    in_op = 0;
    if (op_bytes > max_op_bytes)
        max_op_bytes = op_bytes;
}

void ilock(struct inode *ip)
{
    if (ilock_hook)
        ilock_hook(ip);
    want(held == 0, "%s: ilock can sleep: never under a spinlock", now);
    want(ip->ref > 0, "%s: ilock of an inode nobody holds", now);
    want(!ip->locked, "%s: the inode is locked twice: waits forever", now);
    ip->locked = 1;
}

void iunlock(struct inode *ip)
{
    want(ip->locked, "%s: iunlock of an inode that is not locked", now);
    ip->locked = 0;
    if (iunlock_hook)
        iunlock_hook(ip);
}

struct inode *idup(struct inode *ip)
{
    ip->ref++;
    return ip;
}

void iput(struct inode *ip)
{
    want(held == 0, "%s: iput can sleep: release ftable.lock before iput", now);
    want(in_op, "%s: iput outside begin_op / end_op", now);
    want(ip->ref > 0, "%s: the inode is let go twice", now);
    ip->ref--;
}

int readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n)
{
    (void)user_dst;
    want(ip->locked, "%s: readi needs the locked inode", now);
    if (off > ip->size)
        return 0;
    if (n > ip->size - off)
        n = ip->size - off;
    memcpy((char *)dst, ip->data + off, n);
    return (int)n;
}

int writei(struct inode *ip, int user_src, uint64 src, uint off, uint n)
{
    want(writei_user_src < 0 || user_src == writei_user_src,
         "%s: writei's user_src must be %d (the zeros are kernel memory), got %d", now, writei_user_src, user_src);
    want(ip->locked, "%s: writei needs the locked inode", now);
    want(in_op, "%s: writei outside begin_op / end_op", now);
    want(++writes < 10000, "%s: writei is called forever: the loop never ends", now);
    if (off > ip->size)
        return -1;
    op_bytes += n;
    memcpy(ip->data + off, (char *)src, n);
    if (off + n > ip->size)
        ip->size = off + n;
    return (int)n;
}

void pipeclose(struct pipe *pi, int writable)
{
    (void)pi;
    want(held == 0, "%s: pipeclose under ftable.lock: release it first", now);
    pipe_closes++;
    pipe_closed_writable = writable;
}

int pipewrite(struct pipe *pi, uint64 addr, int n)
{
    (void)pi;
    (void)addr;
    return n;
}

struct file *filealloc(void)
{
    if (fail_alloc)
        return 0;
    if (alloc_budget > 0) {
        alloc_budget--;
        if (alloc_budget == 0)
            fail_alloc = 1;
    }
    for (int i = 0; i < NFILE; i++) {
        if (ftable.file[i].ref == 0) {
            ftable.file[i].ref = 1;
            return &ftable.file[i];
        }
    }
    return 0;
}

struct file *filedup(struct file *f)
{
    want(f->ref >= 1, "%s: filedup of a closed file", now);
    f->ref++;
    return f;
}

static int copyout_fails;        // 1: the first copyout fails, 2: the second
static int copyouts;

int pipealloc(struct file **f0, struct file **f1)
{
    *f0 = filealloc();
    if (*f0 == 0)
        return -1;
    *f1 = filealloc();
    if (*f1 == 0) {
        (*f0)->ref = 0;
        return -1;
    }
    (*f0)->type = FD_PIPE;
    (*f0)->readable = 1;
    (*f0)->writable = 0;
    (*f0)->pipe = (struct pipe *)&pipe_closes;
    (*f1)->type = FD_PIPE;
    (*f1)->readable = 0;
    (*f1)->writable = 1;
    (*f1)->pipe = (struct pipe *)&pipe_closes;
    return 0;
}

int copyout(pagetable_t pagetable, uint64 dstva, char *src, uint64 len)
{
    (void)pagetable;
    copyouts++;
    if (copyouts == copyout_fails)
        return -1;
    memcpy((char *)dstva, src, len);
    return 0;
}

#ifndef OWN_CLOSE
void fileclose(struct file *f)
{
    want(held == 0, "%s: fileclose under a spinlock", now);
    want(f->ref >= 1, "%s: fileclose of a file that is closed already", now);
    f->ref--;
    if (f->ref > 0)
        return;
    struct file ff = *f;
    f->type = FD_NONE;
    if (ff.type == FD_PIPE) {
        pipeclose(ff.pipe, ff.writable);
    } else if (ff.type == FD_INODE || ff.type == FD_DEVICE) {
        begin_op();
        iput(ff.ip);
        end_op();
    }
}
#endif

int fileread(struct file *f, uint64 addr, int n)
{
    want(f->type == FD_INODE, "%s: fileread: only inodes here", now);
    ilock(f->ip);
    int r = readi(f->ip, 1, addr, f->off, n);
    if (r > 0)
        f->off += r;
    iunlock(f->ip);
    return r;
}

#ifndef OWN_FD
int argfd(int n, int *pfd, struct file **pf)
{
    int fd;
    struct file *f;
    argint(n, &fd);
    if (fd < 0 || fd >= NOFILE)
        return -1;
    f = myproc()->ofile[fd];
    if (f == 0)
        return -1;
    if (pfd)
        *pfd = fd;
    if (pf)
        *pf = f;
    return 0;
}

int fdalloc(struct file *f)
{
    struct proc *p = myproc();
    for (int fd = 0; fd < NOFILE; fd++) {
        if (p->ofile[fd] == 0) {
            p->ofile[fd] = f;
            return fd;
        }
    }
    return -1;
}
#endif

// a fresh world: no open files, inode 0 is "foo.txt" with 300 bytes 'a'..'z' repeated
static void fresh(const char *text)
{
    now = text;
    memset(&proc, 0, sizeof proc);
    proc.fdlimit = NOFILE;
    memset(&ftable, 0, sizeof ftable);
    memset(inodes, 0, sizeof inodes);
    held = in_op = pipe_closes = fail_alloc = acquires = alloc_budget = 0;
    copyout_fails = copyouts = 0;
    max_op_bytes = 0;
    writes = 0;
    pipe_closed_writable = -1;
    ilock_hook = 0;
    iunlock_hook = 0;
    for (int i = 0; i < 8; i++) {
        inodes[i].inum = i + 1;
        inodes[i].type = 2;
        inodes[i].nlink = 1;
    }
    inodes[0].size = 300;
    for (int i = 0; i < 300; i++)
        inodes[0].data[i] = (char)('a' + i % 26);
}

// what sys_open does: a new struct file on inode i at fd (ref 1, offset 0)
static struct file *xopen(int fd, int i, int omode)
{
    struct file *f = filealloc();
    f->type = FD_INODE;
    f->ip = idup(&inodes[i]);
    f->off = 0;
    f->readable = !(omode & O_WRONLY);
    f->writable = (omode & O_WRONLY) || (omode & O_RDWR);
    f->append = (omode & O_APPEND) != 0;
    f->alone = (omode & O_ALONE) != 0;
    proc.ofile[fd] = f;
    return f;
}

static struct inode pipe_inode = {.ref = 1};   // a pipe has no inode: lseek must not use ip

static struct file *xpipe(int fd, int writable)
{
    struct file *f = filealloc();
    f->ip = &pipe_inode;
    f->type = FD_PIPE;
    f->pipe = (struct pipe *)&pipe_closes;
    f->readable = !writable;
    f->writable = (char)writable;
    proc.ofile[fd] = f;
    return f;
}

// every file in ftable: ref equals the ofile slots that point to it; inode refs match
static void consistent(void)
{
    want(held == 0, "%s: a spinlock is still held at the end", now);
    want(!in_op, "%s: end_op is missing", now);
    int iref[8] = {0};
    for (int i = 0; i < NFILE; i++) {
        struct file *f = &ftable.file[i];
        int n = 0;
        for (int fd = 0; fd < NOFILE; fd++)
            if (proc.ofile[fd] == f)
                n++;
        want(f->ref == n, "%s: a struct file has ref %d but %d descriptors point to it", now, f->ref, n);
        if (f->ref > 0 && f->type == FD_INODE)
            iref[f->ip - inodes]++;
    }
    for (int i = 0; i < 8; i++) {
        want(!inodes[i].locked, "%s: an inode is still locked at the end", now);
        want(inodes[i].ref == iref[i], "%s: inode %d has ref %d, but %d open file descriptions use it",
             now, i + 1, inodes[i].ref, iref[i]);
    }
}
