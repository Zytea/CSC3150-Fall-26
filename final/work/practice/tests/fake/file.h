// the parts of xv6 that the file-descriptor tasks use: kernel/file.h, param.h, proc.h, fcntl.h, defs.h
#ifndef XV6_FILE_H
#define XV6_FILE_H
#include <string.h>

typedef unsigned int uint;
typedef unsigned long long uint64;
typedef uint64 *pagetable_t;

#define NOFILE 16               // open files per process
#define NFILE 100               // open files per system
#define NDEV 10
#define BSIZE 1024
#define MAXOPBLOCKS 10
#define O_RDONLY 0x000
#define O_WRONLY 0x001
#define O_RDWR 0x002
#define O_CREATE 0x200
#define O_TRUNC 0x400
#define O_APPEND 0x800          // append: you add this
#define O_CLOEXEC 0x1000        // cloexec: you add this
#define O_ALONE 0x2000          // alone: you add this
#define SEEK_SET 0              // lseek: you add these
#define SEEK_CUR 1
#define SEEK_END 2

struct spinlock {
    int locked;
};

struct inode {
    uint dev;
    uint inum;
    int ref;                    // in-memory pointers to this inode (struct file, cwd)
    int locked;                 // the sleeplock: ilock / iunlock
    short type;
    short nlink;                // directory entries (hard links) on disk
    uint size;
    char data[8192];
};

struct pipe;

struct file {
    enum { FD_NONE, FD_PIPE, FD_INODE, FD_DEVICE } type;
    int ref;                    // descriptors (ofile slots) that point here
    char readable;
    char writable;
    struct pipe *pipe;          // FD_PIPE
    struct inode *ip;           // FD_INODE and FD_DEVICE
    uint off;                   // FD_INODE
    short major;                // FD_DEVICE
    char append;                // append: you add this
    char alone;                 // alone: you add this
};

struct proc {
    pagetable_t pagetable;
    struct file *ofile[NOFILE]; // the process's table of open files
    int fdlimit;                // limit: you add this
    char cloexec[NOFILE];       // cloexec: you add this
};

struct devsw {
    int (*read)(int, uint64, int);
    int (*write)(int, uint64, int);
};

struct ftable {
    struct spinlock lock;
    struct file file[NFILE];
};                              // xv6: struct { ... } ftable; in kernel/file.c

extern struct ftable ftable;
extern struct devsw devsw[NDEV];

struct proc *myproc(void);
void argint(int n, int *ip);
void argaddr(int n, uint64 *ip);
void acquire(struct spinlock *lk);
void release(struct spinlock *lk);
__attribute__((noreturn)) void panic(char *s);
void begin_op(void);
void end_op(void);
void ilock(struct inode *ip);
void iunlock(struct inode *ip);
struct inode *idup(struct inode *ip);
void iput(struct inode *ip);
int readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n);
int writei(struct inode *ip, int user_src, uint64 src, uint off, uint n);
void pipeclose(struct pipe *pi, int writable);
int pipewrite(struct pipe *pi, uint64 addr, int n);
struct file *filealloc(void);
struct file *filedup(struct file *f);
void fileclose(struct file *f);
int fileread(struct file *f, uint64 addr, int n);
int filewrite(struct file *f, uint64 addr, int n);
int argfd(int n, int *pfd, struct file **pf);
int fdalloc(struct file *f);
int pipealloc(struct file **f0, struct file **f1);
int copyout(pagetable_t pagetable, uint64 dstva, char *src, uint64 len);
#endif
