// a pretend disk behind fake/fs.h
#include "fail.h"
#include "fs.h"

static const char *now = "";

#define NBLOCKS 700
#define FIRST 100                          // the first block balloc gives
#define NBUF 4
static uchar disk[NBLOCKS][BSIZE];
static int used[NBLOCKS];
static struct buf bufs[NBUF];
static int open_bufs[NBUF], logged[NBUF];
static int ballocs, balloc_fails;          // balloc number balloc_fails returns 0

static void fresh(void)
{
    memset(disk, 0, sizeof disk);
    memset(used, 0, sizeof used);
    memset(open_bufs, 0, sizeof open_bufs);
    ballocs = balloc_fails = 0;
}

static int blocks_used(void)
{
    int n = 0;
    for (int i = 0; i < NBLOCKS; i++)
        n += used[i];
    return n;
}

static void finish(void)
{
    for (int i = 0; i < NBUF; i++)
        want(!open_bufs[i], "%s: a block is still held at the end: brelse is missing", now);
}

uint balloc(uint dev)
{
    want(dev == 1, "%s: balloc needs ip->dev", now);
    if (++ballocs == balloc_fails)
        return 0;
    for (int i = FIRST; i < NBLOCKS; i++) {
        if (!used[i]) {
            used[i] = 1;
            memset(disk[i], 0, BSIZE);
            return i;
        }
    }
    return 0;
}

void bfree(uint dev, uint b)
{
    want(dev == 1, "%s: bfree needs ip->dev", now);
    want(b != 0, "%s: bfree(0): there is no block 0 to free, check for 0 first", now);
    want(b < NBLOCKS, "%s: bfree of %u, which is no block number", now, b);
    want(used[b], "%s: block %u is freed twice", now, b);
    used[b] = 0;
}

struct buf *bread(uint dev, uint b)
{
    want(dev == 1, "%s: bread needs ip->dev", now);
    want(b != 0, "%s: bread of block 0: the index block is missing, check for 0 first", now);
    want(b < NBLOCKS, "%s: bread of %u, which is no block number", now, b);
    want(used[b], "%s: block %u is read after it was freed", now, b);
    for (int i = 0; i < NBUF; i++)
        want(!open_bufs[i] || bufs[i].blockno != b, "%s: block %u is read twice without brelse: waits forever", now, b);
    for (int i = 0; i < NBUF; i++) {
        if (!open_bufs[i]) {
            open_bufs[i] = 1;
            logged[i] = 0;
            bufs[i].blockno = b;
            bufs[i].beyond = 0xDEAD;
            memcpy(bufs[i].data, disk[b], BSIZE);
            return &bufs[i];
        }
    }
    fail("%s: too many blocks are held: brelse is missing", now);
}

static int number(struct buf *bp)
{
    int i = (int)(bp - bufs);
    want(i >= 0 && i < NBUF && open_bufs[i], "%s: this block is not held any more", now);
    return i;
}

void log_write(struct buf *bp)
{
    int i = number(bp);
    logged[i] = 1;
    memcpy(disk[bp->blockno], bp->data, BSIZE);
}

void brelse(struct buf *bp)
{
    int i = number(bp);
    want(memcmp(disk[bp->blockno], bp->data, BSIZE) == 0,
         "%s: an index block was changed, but not written: log_write is missing", now);
    open_bufs[i] = 0;
}

void iupdate(struct inode *ip)
{
    (void)ip;
}

void panic(char *text)
{
    fail("%s: panic: %s", now, text);
}
