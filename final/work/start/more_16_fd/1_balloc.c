/*
 * 16.1  Free blocks: the bitmap                 (xv6 kernel/fs.c)
 *
 * balloc(dev): marks the first free block of the disk in use.
 *   - returns its number, the block zeroed
 *   - returns 0 if the disk is full
 * bfree(dev, b): marks block b free.
 *   - panic("freeing free block") if it is free already
 *
 * The bitmap: bit b of the bitmap blocks is 1 if block b is in use.
 * BBLOCK(b, sb) is the bitmap block that holds bit b; BPB bits per bitmap block.
 *
 * Given:
 *   struct buf *bread(uint dev, uint b);    read block b into bp->data
 *   void log_write(struct buf *bp);         after changing bp->data
 *   void brelse(struct buf *bp);            done with bp
 *   void bzero(int dev, int bno);           fill block bno with zeros
 *   void panic(char *text);                 stop the kernel
 *   struct superblock sb;                   sb.size: blocks on the disk
 *
 * Solution: 1_balloc_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 16.1
 */
#include "bitmap.h"

static uint balloc(uint dev)
{
    // TODO
}

static void bfree(int dev, uint b)
{
    // TODO
}
