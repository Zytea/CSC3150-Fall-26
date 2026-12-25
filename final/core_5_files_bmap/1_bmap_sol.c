/* 5.1 solution: Large files: find a block */
#include "fs.h"

// Start at ip->addrs[slot], then follow entry index[0], index[1], ...
// through depth index blocks. A 0 on the way: allocate. 0: disk full.
static uint follow(struct inode *ip, uint slot, uint *index, int depth)
{
    uint addr, *a;
    struct buf *bp;

    addr = ip->addrs[slot];         // the root, in the inode
    if (addr == 0) {
        addr = balloc(ip->dev);
        if (addr == 0)
            return 0;               // disk full
        ip->addrs[slot] = addr;
    }

    for (int level = 0; level < depth; level++) {
        bp = bread(ip->dev, addr);  // one index block
        a = (uint *)bp->data;
        addr = a[index[level]];
        if (addr == 0) {
            addr = balloc(ip->dev);
            if (addr == 0) {
                brelse(bp);
                return 0;           // disk full
            }
            a[index[level]] = addr;
            log_write(bp);          // the index block changed
        }
        brelse(bp);
    }
    return addr;
}

static uint bmap(struct inode *ip, uint bn)
{
    uint slot;
    uint index[2];

    if (bn < NDIRECT)                          // direct
        return follow(ip, bn, index, 0);
    bn -= NDIRECT;

    if (bn < NINDIRECT) {                      // single
        index[0] = bn;
        return follow(ip, NDIRECT, index, 1);
    }
    bn -= NINDIRECT;

    if (bn < 2 * DNINDIRECT) {                 // double
        slot = NDIRECT + 1 + bn / DNINDIRECT;  // 11 or 12
        bn %= DNINDIRECT;
        index[0] = bn / NINDIRECT;
        index[1] = bn % NINDIRECT;
        return follow(ip, slot, index, 2);
    }
    panic("bmap: out of range");
}
