/* 11.1 solution: Large files: free the blocks */
#include "fs.h"

// Free block b and every block under it.
// depth: index blocks from b down to the data, 0 = b is a data block.
static void freetree(uint dev, uint b, int depth)
{
    struct buf *bp;
    uint *a;

    if (depth > 0) {                             // b is an index block
        bp = bread(dev, b);
        a = (uint *)bp->data;
        for (int j = 0; j < NINDIRECT; j++) {
            if (a[j] != 0)                       // 0: no block
                freetree(dev, a[j], depth - 1);  // one level down
        }
        brelse(bp);
    }
    bfree(dev, b);                               // after the blocks under it
}

void itrunc(struct inode *ip)
{
    int depth;

    for (int i = 0; i < NDIRECT + 3; i++) {
        if (ip->addrs[i] == 0)  // 0: no block
            continue;
        if (i < NDIRECT)
            depth = 0;          // direct
        else if (i == NDIRECT)
            depth = 1;          // single
        else
            depth = 2;          // double
        freetree(ip->dev, ip->addrs[i], depth);
        ip->addrs[i] = 0;
    }
    ip->size = 0;
    iupdate(ip);
}
