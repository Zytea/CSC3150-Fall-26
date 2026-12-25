/*
 * Question 19: large files, free the blocks      (Homework 4)
 *
 * itrunc(ip) frees every block of a file and sets its size to 0.
 * A block number 0 means "not there": never free it.
 * Free the blocks an index block lists first, then the index block.
 *
 *   ip->addrs[0..9]    data blocks
 *   ip->addrs[10]      index block -> data
 *   ip->addrs[11]      index block -> index block -> data
 *   ip->addrs[12]      the same as slot 11
 *
 * The first two cases are given. Write the case of slots 11 and 12:
 * the given singly-indirect case, inside one more loop.
 *
 * Given:
 *   struct buf *bread(uint dev, uint b);    read block b into bp->data
 *   void brelse(struct buf *bp);            done with bp
 *   void bfree(uint dev, uint b);           free block b
 *   void iupdate(struct inode *ip);         write the inode to disk
 */
#include "fs.h"

void itrunc(struct inode *ip)
{
    int i, j, k;
    struct buf *bp, *bp2;
    uint *a, *a2;

    // given: direct
    for (i = 0; i < NDIRECT; i++) {
        if (ip->addrs[i]) {
            bfree(ip->dev, ip->addrs[i]);
            ip->addrs[i] = 0;
        }
    }

    // given: singly-indirect
    if (ip->addrs[NDIRECT]) {
        bp = bread(ip->dev, ip->addrs[NDIRECT]);
        a = (uint *)bp->data;
        for (j = 0; j < NINDIRECT; j++) {
            if (a[j])
                bfree(ip->dev, a[j]);
        }
        brelse(bp);
        bfree(ip->dev, ip->addrs[NDIRECT]);
        ip->addrs[NDIRECT] = 0;
    }

    for (i = NDIRECT + 1; i < NDIRECT + 3; i++) {
//{
        // 1. the slot is empty: next slot
        if («ip->addrs[i] == 0»)
            continue;

        // 2. read the first index block
        bp = bread(ip->dev, «ip->addrs[i]»);
        a = (uint *)bp->data;

        // 3. go through its NINDIRECT entries. An empty entry: next one
        for (j = 0; j < «NINDIRECT»; j++) {
            if («a[j] == 0»)
                continue;

            // 4. read the second index block
            bp2 = bread(ip->dev, «a[j]»);
            a2 = (uint *)bp2->data;

            // 5. free every data block it lists
            for (k = 0; k < NINDIRECT; k++) {
                if («a2[k]»)
                    bfree(ip->dev, «a2[k]»);
            }

            // 6. release the second index block, free it
            «brelse(bp2)»;
            bfree(ip->dev, «a[j]»);
        }

        // 7. release the first index block, free it, empty the slot
        «brelse(bp)»;
        bfree(ip->dev, «ip->addrs[i]»);
        «ip->addrs[i] = 0»;
//}
    }

    ip->size = 0;
    iupdate(ip);
}
