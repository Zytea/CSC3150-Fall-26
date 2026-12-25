/* 16.1 solution: Free blocks: the bitmap */
#include "bitmap.h"

static uint balloc(uint dev)
{
    struct buf *bp;
    uint byte;
    int mask;

    for (uint b = 0; b < sb.size; b += BPB) {  // one bitmap block
        bp = bread(dev, BBLOCK(b, sb));        // held
        for (uint bi = 0; bi < BPB && b + bi < sb.size; bi++) {  // disk end
            byte = bi / 8;                     // 8 bits per byte
            mask = 1 << (bi % 8);              // bit in the byte
            if ((bp->data[byte] & mask) != 0)  // in use
                continue;

            bp->data[byte] |= mask;            // mark in use
            log_write(bp);                     // before release
            brelse(bp);
            bzero(dev, b + bi);                // the new data block
            return b + bi;                     // disk block number
        }
        brelse(bp);                            // full
    }

    printf("balloc: out of blocks\n");
    return 0;                                  // disk full
}

static void bfree(int dev, uint b)
{
    struct buf *bp;
    uint bi, byte;
    int mask;

    bp = bread(dev, BBLOCK(b, sb));    // held
    bi = b % BPB;                      // bit in this bitmap block
    byte = bi / 8;                     // 8 bits per byte
    mask = 1 << (bi % 8);              // bit in the byte
    if ((bp->data[byte] & mask) == 0)  // free already
        panic("freeing free block");

    bp->data[byte] &= ~mask;           // mark free
    log_write(bp);                     // before release
    brelse(bp);
}
