// the parts of xv6's file system (kernel/fs.h, file.h, buf.h, stat.h) that the bitmap task uses
#ifndef XV6_BITMAP_H
#define XV6_BITMAP_H
#include <stdio.h>
#include <string.h>

typedef unsigned int uint;
typedef unsigned short ushort;
typedef unsigned char uchar;
typedef unsigned long long uint64;

#define BSIZE 1024                          // block size
#define ROOTDEV 1                           // device number of the file system
#define ROOTINO 1                           // root i-number
#define FSMAGIC 0x10203040
#define NDIRECT 12
#define NINDIRECT (BSIZE / sizeof(uint))
#define MAXFILE (NDIRECT + NINDIRECT)
#define DIRSIZ 14
#define MAXPATH 128
#define T_DIR 1
#define T_FILE 2
#define T_DEVICE 3
#define min(a, b) ((a) < (b) ? (a) : (b))

struct superblock {
    uint magic;                             // FSMAGIC
    uint size;                              // blocks in the image
    uint nblocks;                           // data blocks
    uint ninodes;                           // inodes
    uint nlog;                              // log blocks
    uint logstart;                          // first log block
    uint inodestart;                        // first inode block
    uint bmapstart;                         // first bitmap block
};

struct dinode {                             // on disk: 64 bytes
    short type;                             // 0: free
    short major;
    short minor;
    short nlink;                            // directory entries that name it
    uint size;                              // bytes
    uint addrs[NDIRECT + 1];
};

#define IPB (BSIZE / sizeof(struct dinode))             // inodes per block
#define IBLOCK(i, sb) ((i) / IPB + sb.inodestart)       // block of inode i
#define BPB (BSIZE * 8)                                 // bitmap bits per block
#define BBLOCK(b, sb) ((b) / BPB + sb.bmapstart)        // bitmap block of block b

struct dirent {
    ushort inum;                            // 0: a free entry
    char name[DIRSIZ];                      // not 0-terminated if 14 long
};

struct spinlock {
    int locked;
};

struct sleeplock {
    int locked;
};

struct inode {                              // in memory
    uint dev;
    uint inum;
    int ref;                                // pointers to it (iget, idup)
    struct sleeplock lock;                  // ilock / iunlock
    int valid;                              // read from disk?
    short type;                             // copy of the disk inode
    short major;
    short minor;
    short nlink;
    uint size;
    uint addrs[NDIRECT + 1];
};

struct buf {
    uint dev;
    uint blockno;
    uchar data[BSIZE];
};

struct stat {
    int dev;
    uint ino;
    short type;
    short nlink;
    uint64 size;
};

struct proc {
    struct inode *cwd;                      // current directory
};

extern struct superblock sb;
extern struct {
    struct spinlock lock;                   // guards every ref
} itable;

struct buf *bread(uint dev, uint blockno);
void brelse(struct buf *b);
void log_write(struct buf *b);
#define bzero bzero_xv6                     // gcc knows another bzero
void bzero(int dev, int bno);
uint bmap(struct inode *ip, uint bn);
struct inode *iget(uint dev, uint inum);
struct inode *idup(struct inode *ip);
struct inode *ialloc(uint dev, short type);
void ilock(struct inode *ip);
void iunlock(struct inode *ip);
void iput(struct inode *ip);
void iunlockput(struct inode *ip);
void iupdate(struct inode *ip);
void stati(struct inode *ip, struct stat *st);
int readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n);
int writei(struct inode *ip, int user_src, uint64 src, uint off, uint n);
int namecmp(const char *s, const char *t);
struct inode *dirlookup(struct inode *dp, char *name, uint *poff);
int dirlink(struct inode *dp, char *name, uint inum);
struct inode *namei(char *path);
struct inode *nameiparent(char *path, char *name);
int isdirempty(struct inode *dp);
struct inode *create(char *path, short type, short major, short minor);
int either_copyout(int user_dst, uint64 dst, void *src, uint64 len);
int either_copyin(void *dst, int user_src, uint64 src, uint64 len);
struct proc *myproc(void);
void begin_op(void);
void end_op(void);
int argstr(int n, char *buf, int max);
__attribute__((noreturn)) void panic(char *s);
void acquire(struct spinlock *lk);
void release(struct spinlock *lk);
void acquiresleep(struct sleeplock *lk);
void releasesleep(struct sleeplock *lk);
void itrunc(struct inode *ip);
#endif
