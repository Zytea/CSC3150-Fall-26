/*
 * Question 12: large files, find a block         (Homework 4)
 *
 * bmap(ip, bn) returns the disk block that holds block bn of the file.
 * A block number 0 means "not there yet": allocate one.
 *
 *   ip->addrs[0..9]    data blocks                          bn 0 to 9
 *   ip->addrs[10]      index block -> data                  256 blocks
 *   ip->addrs[11]      index block -> index block -> data   65,536 blocks
 *   ip->addrs[12]      the same as slot 11                  65,536 blocks
 *
 * An index block is an array of NINDIRECT = 256 block numbers.
 * The first two cases are given. Write the case of slots 11 and 12:
 * it is the given singly-indirect case with one more index block.
 *
 * Given:
 *   uint balloc(uint dev);                  a new zeroed block, 0: disk full
 *   struct buf *bread(uint dev, uint b);    read block b into bp->data
 *   void log_write(struct buf *bp);         after changing bp->data
 *   void brelse(struct buf *bp);            done with bp
 */
#include "fs.h"

uint bmap(struct inode *ip, uint bn)
{
    uint addr, *a, slot;
    struct buf *bp;

    // given: direct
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

    // given: singly-indirect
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
    bn -= NINDIRECT;

    if (bn < 2 * DNINDIRECT) {
//{
        // 1. the slot, 11 or 12, then bn counts inside that slot
        slot = NDIRECT + 1 + «bn / DNINDIRECT»;
        bn = «bn % DNINDIRECT»;

        // 2. the first index block is in ip->addrs[slot], allocate if 0
        if ((addr = «ip->addrs[slot]») == 0) {
            addr = «balloc(ip->dev)»;
            if (addr == 0)
                return 0;
            «ip->addrs[slot] = addr»;
        }

        // 3. the second index block is in entry bn / NINDIRECT, allocate if 0
        //    (bread, look, log_write if changed, brelse: as in the given case)
        bp = «bread(ip->dev, addr)»;
        a = (uint *)bp->data;
        if ((addr = «a[bn / NINDIRECT]») == 0) {
            addr = balloc(ip->dev);
            if (addr) {
                «a[bn / NINDIRECT] = addr»;
                «log_write(bp)»;
            }
        }
        «brelse(bp)»;
        if (addr == 0)
            return 0;

        // 4. the data block is in entry bn % NINDIRECT, allocate if 0
        //    (the same steps again)
        bp = bread(ip->dev, addr);
        a = (uint *)bp->data;
        if ((addr = «a[bn % NINDIRECT]») == 0) {
            addr = balloc(ip->dev);
            if (addr) {
                «a[bn % NINDIRECT] = addr»;
                log_write(bp);
            }
        }
        brelse(bp);
        return addr;
//}
    }
    return 0;
}
