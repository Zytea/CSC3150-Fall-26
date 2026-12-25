// a pretend xv6 disk behind bitmap.h; include it AFTER answer.c.
// A driver defines MINE_xxx before answer.c for the functions the student writes.
#include <setjmp.h>
#include "fail.h"
#include "bitmap.h"

#define FSSIZE (BPB + 300)                     // two bitmap blocks: blocks 3 and 4
#define NINODES 32
#define NBUF 8
#define NINODE 16
#define DATA0 5                                 // first data block
#define DEV2 2                                  // a second device

static const char *now = "";
struct superblock sb = {FSMAGIC, FSSIZE, FSSIZE - DATA0, NINODES, 0, 1, 1, 3};   // inodes 1-2, bitmap 3-4
static uchar disk[FSSIZE][BSIZE];
static struct buf bufs[NBUF];
static int held[NBUF], logged[NBUF];
static int log_writes, iupdates, ops, bzeros, readis;
static int acquires, begins;                    // calls of acquire, begin_op
static struct inode icache[NINODE];
__typeof__(itable) itable;
static struct proc theproc;
static jmp_buf jb;
static int catching;
static char *panicked;
static char *args[2];
static struct inode *keep_locked;            // the driver holds this one locked
static uint dev2;                            // this inode is the root of device DEV2 (0: none)

struct proc *myproc(void)
{
    return &theproc;
}

__attribute__((noreturn)) void panic(char *s)
{
    if (catching) {
        catching = 0;
        panicked = s;
        longjmp(jb, 1);
    }
    fail("%s: panic: %s", now, s);
}

struct buf *bread(uint dev, uint blockno)
{
    want(dev == ROOTDEV || dev == DEV2, "%s: bread needs the device: ip->dev or dev", now);
    want(blockno > 0 && blockno < FSSIZE, "%s: bread of block %u, which is no block", now, blockno);
    for (int i = 0; i < NBUF; i++)
        want(!held[i] || bufs[i].blockno != blockno,
             "%s: block %u read twice without brelse: waits forever", now, blockno);
    for (int i = 0; i < NBUF; i++) {
        if (!held[i]) {
            held[i] = 1;
            logged[i] = 0;
            bufs[i].dev = dev;
            bufs[i].blockno = blockno;
            memcpy(bufs[i].data, disk[blockno], BSIZE);
            return &bufs[i];
        }
    }
    fail("%s: too many blocks held: brelse is missing", now);
}

static int bufno(struct buf *b)
{
    int i = (int)(b - bufs);
    want(i >= 0 && i < NBUF && held[i], "%s: this buf is not held (brelse twice?)", now);
    return i;
}

void log_write(struct buf *b)
{
    int i = bufno(b);
    logged[i] = 1;
    log_writes++;
    memcpy(disk[b->blockno], b->data, BSIZE);
}

void brelse(struct buf *b)
{
    int i = bufno(b);
    want(memcmp(disk[b->blockno], b->data, BSIZE) == 0,
         "%s: block %u was changed but not written: log_write is missing before brelse",
         now, b->blockno);
    held[i] = 0;
}

void bzero(int dev, int bno)
{
    struct buf *bp = bread(dev, bno);
    memset(bp->data, 0, BSIZE);
    log_write(bp);
    brelse(bp);
    bzeros++;
}

#ifndef MINE_BALLOC
static uint balloc(uint dev)
{
    int b, bi, m;
    struct buf *bp;
    for (b = 0; b < (int)sb.size; b += BPB) {
        bp = bread(dev, BBLOCK(b, sb));
        for (bi = 0; bi < BPB && b + bi < (int)sb.size; bi++) {
            m = 1 << (bi % 8);
            if ((bp->data[bi / 8] & m) == 0) {
                bp->data[bi / 8] |= m;
                log_write(bp);
                brelse(bp);
                bzero(dev, b + bi);
                return b + bi;
            }
        }
        brelse(bp);
    }
    return 0;
}

static void bfree(int dev, uint b)
{
    struct buf *bp = bread(dev, BBLOCK(b, sb));
    int bi = b % BPB;
    int m = 1 << (bi % 8);
    if ((bp->data[bi / 8] & m) == 0)
        panic("freeing free block");
    bp->data[bi / 8] &= ~m;
    log_write(bp);
    brelse(bp);
}
#endif

static int bit(uint b)                          // 1: block b is in use in the bitmap
{
    return (disk[BBLOCK(b, sb)][b % BPB / 8] >> (b % 8)) & 1;
}

uint bmap(struct inode *ip, uint bn)
{
    uint addr, *a;
    struct buf *bp;
    if (bn < NDIRECT) {
        if ((addr = ip->addrs[bn]) == 0) {
            addr = balloc(ip->dev);
            if (addr == 0)
                return 0;
            ip->addrs[bn] = addr;
        }
        return addr;
    }
    bn -= NDIRECT;
    if (bn < NINDIRECT) {
        if ((addr = ip->addrs[NDIRECT]) == 0) {
            addr = balloc(ip->dev);
            if (addr == 0)
                return 0;
            ip->addrs[NDIRECT] = addr;
        }
        bp = bread(ip->dev, addr);
        a = (uint *)bp->data;
        if ((addr = a[bn]) == 0) {
            addr = balloc(ip->dev);
            if (addr) {
                a[bn] = addr;
                log_write(bp);
            }
        }
        brelse(bp);
        return addr;
    }
    panic("bmap: out of range");
}

static struct dinode *dino(uint inum)           // the disk inode, straight on the disk
{
    return (struct dinode *)disk[IBLOCK(inum, sb)] + inum % IPB;
}

struct inode *iget(uint dev, uint inum)
{
    struct inode *empty = 0;
    if (dev2 != 0 && inum == dev2)              // its tree lives on device DEV2
        dev = DEV2;
    want(inum > 0 && inum < NINODES, "%s: iget of inode %u, which is no inode", now, inum);
    for (int i = 0; i < NINODE; i++) {
        struct inode *ip = &icache[i];
        if (ip->ref > 0 && ip->dev == dev && ip->inum == inum) {
            ip->ref++;
            return ip;
        }
        if (empty == 0 && ip->ref == 0)
            empty = ip;
    }
    want(empty != 0, "%s: iget: no inodes: iput is missing", now);
    memset(empty, 0, sizeof(*empty));
    empty->dev = dev;
    empty->inum = inum;
    empty->ref = 1;
    return empty;
}

struct inode *idup(struct inode *ip)
{
    ip->ref++;
    return ip;
}

void ilock(struct inode *ip)
{
    want(ip != 0 && ip->ref >= 1, "%s: ilock of no inode", now);
    want(!ip->lock.locked, "%s: ilock of inode %u, which is locked already: waits forever", now, ip->inum);
    ip->lock.locked = 1;
    if (!ip->valid) {
        struct dinode *dip = dino(ip->inum);
        ip->type = dip->type;
        ip->major = dip->major;
        ip->minor = dip->minor;
        ip->nlink = dip->nlink;
        ip->size = dip->size;
        memcpy(ip->addrs, dip->addrs, sizeof(ip->addrs));
        ip->valid = 1;
        if (ip->type == 0)
            panic("ilock: no type");
    }
}

void iunlock(struct inode *ip)
{
    want(ip != 0 && ip->lock.locked, "%s: iunlock of an inode that is not locked", now);
    ip->lock.locked = 0;
}

void iupdate(struct inode *ip)
{
    want(ip->lock.locked, "%s: iupdate of inode %u without ilock", now, ip->inum);
    struct buf *bp = bread(ip->dev, IBLOCK(ip->inum, sb));
    struct dinode *dip = (struct dinode *)bp->data + ip->inum % IPB;
    dip->type = ip->type;
    dip->major = ip->major;
    dip->minor = ip->minor;
    dip->nlink = ip->nlink;
    dip->size = ip->size;
    memcpy(dip->addrs, ip->addrs, sizeof(ip->addrs));
    log_write(bp);
    brelse(bp);
    iupdates++;
}

void itrunc(struct inode *ip)
{
    want(ip->lock.locked, "%s: itrunc needs ip->lock (acquiresleep first)", now);
    want(!itable.lock.locked, "%s: itrunc with itable.lock held: release it first (itrunc reads the disk)", now);
    for (int i = 0; i < NDIRECT; i++) {
        if (ip->addrs[i]) {
            bfree(ip->dev, ip->addrs[i]);
            ip->addrs[i] = 0;
        }
    }
    if (ip->addrs[NDIRECT]) {
        struct buf *bp = bread(ip->dev, ip->addrs[NDIRECT]);
        uint *a = (uint *)bp->data;
        for (uint j = 0; j < NINDIRECT; j++)
            if (a[j])
                bfree(ip->dev, a[j]);
        brelse(bp);
        bfree(ip->dev, ip->addrs[NDIRECT]);
        ip->addrs[NDIRECT] = 0;
    }
    ip->size = 0;
    iupdate(ip);
}

void acquire(struct spinlock *lk)
{
    want(!lk->locked, "%s: acquire(&itable.lock) twice: release is missing", now);
    lk->locked = 1;
    acquires++;
}

void release(struct spinlock *lk)
{
    want(lk->locked, "%s: release of a lock that is not held", now);
    lk->locked = 0;
}

void acquiresleep(struct sleeplock *lk)
{
    want(!lk->locked, "%s: acquiresleep of an inode lock held already: waits forever", now);
    lk->locked = 1;
}

void releasesleep(struct sleeplock *lk)
{
    want(lk->locked, "%s: releasesleep of an inode lock that is not held", now);
    lk->locked = 0;
}

#ifndef MINE_IPUT
void iput(struct inode *ip)
{
    want(ip != 0 && ip->ref >= 1, "%s: iput of an inode with no reference: iput twice?", now);
    if (ip->ref == 1 && ip->valid && ip->nlink == 0) {
        want(!ip->lock.locked, "%s: the last iput of inode %u while it is locked: iunlockput", now, ip->inum);
        ip->lock.locked = 1;                    // the last link and the last pointer: free it
        itrunc(ip);
        ip->type = 0;
        iupdate(ip);
        ip->valid = 0;
        ip->lock.locked = 0;
    }
    ip->ref--;
}
#endif

void iunlockput(struct inode *ip)
{
    iunlock(ip);
    iput(ip);
}

#ifndef MINE_IALLOC
struct inode *ialloc(uint dev, short type)
{
    for (uint inum = 1; inum < sb.ninodes; inum++) {
        struct buf *bp = bread(dev, IBLOCK(inum, sb));
        struct dinode *dip = (struct dinode *)bp->data + inum % IPB;
        if (dip->type == 0) {
            memset(dip, 0, sizeof(*dip));
            dip->type = type;
            log_write(bp);
            brelse(bp);
            return iget(dev, inum);
        }
        brelse(bp);
    }
    return 0;
}

void stati(struct inode *ip, struct stat *st)
{
    st->dev = ip->dev;
    st->ino = ip->inum;
    st->type = ip->type;
    st->nlink = ip->nlink;
    st->size = ip->size;
}
#endif

static int copy_fail;                           // 1: the next copy fails (a bad user address)

int either_copyout(int user_dst, uint64 dst, void *src, uint64 len)
{
    want(user_dst == 0, "%s: a kernel copy needs user_dst = 0", now);
    if (copy_fail)
        return -1;
    memmove((void *)dst, src, len);
    return 0;
}

int either_copyin(void *dst, int user_src, uint64 src, uint64 len)
{
    want(user_src == 0, "%s: a kernel copy needs user_src = 0", now);
    if (copy_fail)
        return -1;
    memmove(dst, (void *)src, len);
    return 0;
}

#ifndef MINE_READI
int readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n)
{
    uint tot, m;
    struct buf *bp;
    want(ip->lock.locked, "%s: readi of inode %u without ilock", now, ip->inum);
    readis++;
    if (off > ip->size || off + n < off)
        return 0;
    if (off + n > ip->size)
        n = ip->size - off;
    for (tot = 0; tot < n; tot += m, off += m, dst += m) {
        uint addr = bmap(ip, off / BSIZE);
        if (addr == 0)
            break;
        bp = bread(ip->dev, addr);
        m = min(n - tot, BSIZE - off % BSIZE);
        either_copyout(user_dst, dst, bp->data + (off % BSIZE), m);
        brelse(bp);
    }
    return tot;
}

int writei(struct inode *ip, int user_src, uint64 src, uint off, uint n)
{
    uint tot, m;
    struct buf *bp;
    want(ip->lock.locked, "%s: writei of inode %u without ilock", now, ip->inum);
    if (off > ip->size || off + n < off)
        return -1;
    if (off + n > MAXFILE * BSIZE)
        return -1;
    for (tot = 0; tot < n; tot += m, off += m, src += m) {
        uint addr = bmap(ip, off / BSIZE);
        if (addr == 0)
            break;
        bp = bread(ip->dev, addr);
        m = min(n - tot, BSIZE - off % BSIZE);
        either_copyin(bp->data + (off % BSIZE), user_src, src, m);
        log_write(bp);
        brelse(bp);
    }
    if (off > ip->size)
        ip->size = off;
    iupdate(ip);
    return tot;
}
#endif

int namecmp(const char *s, const char *t)
{
    return strncmp(s, t, DIRSIZ);
}

#ifndef MINE_DIR
struct inode *dirlookup(struct inode *dp, char *name, uint *poff)
{
    uint off;
    struct dirent de;
    if (dp->type != T_DIR)
        panic("dirlookup not DIR");
    for (off = 0; off < dp->size; off += sizeof(de)) {
        if (readi(dp, 0, (uint64)&de, off, sizeof(de)) != sizeof(de))
            panic("dirlookup read");
        if (de.inum == 0)
            continue;
        if (namecmp(name, de.name) == 0) {
            if (poff)
                *poff = off;
            return iget(dp->dev, de.inum);
        }
    }
    return 0;
}

#endif

#if !defined(MINE_DIR) && !defined(MINE_DIRLINK)
int dirlink(struct inode *dp, char *name, uint inum)
{
    int off;
    struct dirent de;
    struct inode *ip;
    if ((ip = dirlookup(dp, name, 0)) != 0) {
        iput(ip);
        return -1;
    }
    for (off = 0; off < (int)dp->size; off += sizeof(de)) {
        if (readi(dp, 0, (uint64)&de, off, sizeof(de)) != sizeof(de))
            panic("dirlink read");
        if (de.inum == 0)
            break;
    }
    strncpy(de.name, name, DIRSIZ);
    de.inum = inum;
    if (writei(dp, 0, (uint64)&de, off, sizeof(de)) != sizeof(de))
        return -1;
    return 0;
}
#endif

#ifndef MINE_NAMEX
static char *skipelem(char *path, char *name)
{
    char *s;
    int len;
    while (*path == '/')
        path++;
    if (*path == 0)
        return 0;
    s = path;
    while (*path != '/' && *path != 0)
        path++;
    len = path - s;
    if (len >= DIRSIZ) {
        memmove(name, s, DIRSIZ);
    } else {
        memmove(name, s, len);
        name[len] = 0;
    }
    while (*path == '/')
        path++;
    return path;
}

static struct inode *namex(char *path, int nameiparent, char *name)
{
    struct inode *ip, *next;
    if (*path == '/')
        ip = iget(ROOTDEV, ROOTINO);
    else
        ip = idup(myproc()->cwd);
    while ((path = skipelem(path, name)) != 0) {
        ilock(ip);
        if (ip->type != T_DIR) {
            iunlockput(ip);
            return 0;
        }
        if (nameiparent && *path == '\0') {
            iunlock(ip);
            return ip;
        }
        if ((next = dirlookup(ip, name, 0)) == 0) {
            iunlockput(ip);
            return 0;
        }
        iunlockput(ip);
        ip = next;
    }
    if (nameiparent) {
        iput(ip);
        return 0;
    }
    return ip;
}
#endif

struct inode *namei(char *path)
{
    char name[DIRSIZ];
    return namex(path, 0, name);
}

struct inode *nameiparent(char *path, char *name)
{
    return namex(path, 1, name);
}

#ifndef MINE_CREATE
int isdirempty(struct inode *dp)
{
    struct dirent de;
    for (uint off = 2 * sizeof(de); off < dp->size; off += sizeof(de)) {
        if (readi(dp, 0, (uint64)&de, off, sizeof(de)) != sizeof(de))
            panic("isdirempty: readi");
        if (de.inum != 0)
            return 0;
    }
    return 1;
}

struct inode *create(char *path, short type, short major, short minor)
{
    struct inode *ip, *dp;
    char name[DIRSIZ];
    if ((dp = nameiparent(path, name)) == 0)
        return 0;
    ilock(dp);
    if ((ip = dirlookup(dp, name, 0)) != 0) {
        iunlockput(dp);
        ilock(ip);
        if (type == T_FILE && (ip->type == T_FILE || ip->type == T_DEVICE))
            return ip;
        iunlockput(ip);
        return 0;
    }
    if ((ip = ialloc(dp->dev, type)) == 0) {
        iunlockput(dp);
        return 0;
    }
    ilock(ip);
    ip->major = major;
    ip->minor = minor;
    ip->nlink = 1;
    iupdate(ip);
    if (type == T_DIR) {
        if (dirlink(ip, ".", ip->inum) < 0 || dirlink(ip, "..", dp->inum) < 0)
            panic("create dots");
    }
    if (dirlink(dp, name, ip->inum) < 0)
        panic("create dirlink");
    if (type == T_DIR) {
        dp->nlink++;
        iupdate(dp);
    }
    iunlockput(dp);
    return ip;
}
#endif

void begin_op(void)
{
    ops++;
    begins++;
}

void end_op(void)
{
    want(ops > 0, "%s: end_op without begin_op", now);
    ops--;
}

int argstr(int n, char *buf, int max)
{
    if (args[n] == 0)
        return -1;
    strncpy(buf, args[n], max);
    return (int)strlen(buf);
}

// ---- for the drivers ----

static void mark(uint b)
{
    disk[BBLOCK(b, sb)][b % BPB / 8] |= 1 << (b % 8);
}

// a fresh file system: the root directory (inode 1) holds "." and ".." in block DATA0
static void fresh(void)
{
    memset(disk, 0, sizeof(disk));
    memset(held, 0, sizeof(held));
    memset(icache, 0, sizeof(icache));
    itable.lock.locked = 0;
    log_writes = iupdates = ops = bzeros = 0;
    catching = 0;
    panicked = 0;
    keep_locked = 0;
    dev2 = 0;
    for (uint b = 0; b <= DATA0; b++)
        mark(b);
    struct dinode *root = dino(ROOTINO);
    root->type = T_DIR;
    root->nlink = 1;
    root->size = 2 * sizeof(struct dirent);
    root->addrs[0] = DATA0;
    struct dirent *de = (struct dirent *)disk[DATA0];
    de[0].inum = ROOTINO;
    strcpy(de[0].name, ".");
    de[1].inum = ROOTINO;
    strcpy(de[1].name, "..");
    theproc.cwd = iget(ROOTDEV, ROOTINO);
}

static int refs(void)                           // all pointers to inodes, the cwd's included
{
    int n = 0;
    for (int i = 0; i < NINODE; i++)
        n += icache[i].ref;
    return n;
}

// at the end of a call: no buf held, no inode locked, no transaction open, refs as before
static void clean(int refs_before)
{
    for (int i = 0; i < NBUF; i++)
        want(!held[i], "%s: block %u still held at the end: brelse is missing", now, bufs[i].blockno);
    for (int i = 0; i < NINODE; i++)
        want(!icache[i].lock.locked || &icache[i] == keep_locked, "%s: inode %u still locked at the end: iunlock is missing",
             now, icache[i].inum);
    want(ops == 0, "%s: begin_op without end_op", now);
    want(refs() == refs_before, "%s: %d inode reference(s) %s: iput %s", now,
         refs() > refs_before ? refs() - refs_before : refs_before - refs(),
         refs() > refs_before ? "leaked" : "dropped too often",
         refs() > refs_before ? "is missing" : "once too often");
}

// the inode number that directory inode dinum maps name to, straight from the disk; 0: none
static uint entry_of(uint dinum, const char *name)
{
    struct dinode *d = dino(dinum);
    for (uint off = 0; off < d->size; off += sizeof(struct dirent)) {
        struct dirent *de = (struct dirent *)(disk[d->addrs[off / BSIZE]] + off % BSIZE);
        if (de->inum != 0 && strncmp(de->name, name, DIRSIZ) == 0)
            return de->inum;
    }
    return 0;
}

// a new inode of this type named name in directory inode dinum, built straight on the disk
static uint make(uint dinum, const char *name, short type)
{
    uint inum = 2;
    while (dino(inum)->type != 0)
        inum++;
    struct dinode *ip = dino(inum);
    ip->type = type;
    ip->nlink = 1;
    struct dinode *d = dino(dinum);
    struct dirent *de = (struct dirent *)(disk[d->addrs[0]] + d->size);
    de->inum = inum;
    strncpy(de->name, name, DIRSIZ);
    d->size += sizeof(struct dirent);
    if (type == T_DIR) {
        uint b = DATA0 + 1;
        while (bit(b))
            b++;
        mark(b);
        ip->addrs[0] = b;
        ip->size = 2 * sizeof(struct dirent);
        de = (struct dirent *)disk[b];
        de[0].inum = inum;
        strcpy(de[0].name, ".");
        de[1].inum = dinum;
        strcpy(de[1].name, "..");
        d->nlink++;
    }
    for (int i = 0; i < NINODE; i++)            // drop a cached copy
        if (icache[i].inum == dinum)
            icache[i].valid = 0;
    return inum;
}
