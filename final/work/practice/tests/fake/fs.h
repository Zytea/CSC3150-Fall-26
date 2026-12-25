// the parts of xv6 that the questions on files use
#ifndef FAKE_FS_H
#define FAKE_FS_H
typedef unsigned int uint;
typedef unsigned char uchar;

#define BSIZE 1024
#define NDIRECT 10
#define NINDIRECT 256
#define DNINDIRECT (NINDIRECT * NINDIRECT)

struct inode {
    uint dev;
    uint size;
    uint addrs[NDIRECT + 3];
};

struct buf {
    uint blockno;
    uchar data[BSIZE];
    uint beyond;            // what a[NINDIRECT] would read: no block number
};

uint balloc(uint dev);
void bfree(uint dev, uint b);
struct buf *bread(uint dev, uint b);
void log_write(struct buf *bp);
void brelse(struct buf *bp);
void iupdate(struct inode *ip);
__attribute__((noreturn)) void panic(char *text);
#endif
