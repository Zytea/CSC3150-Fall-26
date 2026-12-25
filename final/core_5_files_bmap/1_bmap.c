/*
 * 5.1  Large files: find a block                (Project 4, Task 1)
 *
 * bmap(ip, bn) returns the disk block that holds block bn of the file.
 * A slot or entry 0 means "no block yet": allocate one. Return 0 if the disk is full.
 *
 *   ip->addrs[0..9]    data blocks                          bn 0 to 9
 *   ip->addrs[10]      index block -> data                  bn 10 to 265
 *   ip->addrs[11]      index block -> index block -> data   bn 266 to 65,801
 *   ip->addrs[12]      the same as slot 11                  bn 65,802 to 131,337
 *
 * An index block is an array of NINDIRECT = 256 block numbers.
 * Write the whole function; in the exam the direct and single cases are given.
 *
 * Given:
 *   uint balloc(uint dev);                  a new zeroed block, 0: disk full
 *   struct buf *bread(uint dev, uint b);    read block b into bp->data
 *   void log_write(struct buf *bp);         after changing bp->data
 *   void brelse(struct buf *bp);            done with bp
 *   void panic(char *text);                 stop the kernel
 *
 * Solution: 1_bmap_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 5.1
 */
#include "fs.h"

/*
 * From fs.h (given):
 *   #define BSIZE 1024
 *   #define NDIRECT 10
 *   #define NINDIRECT 256                          block numbers in one index block
 *   #define DNINDIRECT (NINDIRECT * NINDIRECT)
 *   struct inode { uint dev; uint size; uint addrs[NDIRECT + 3]; };
 *   struct buf { uint blockno; uchar data[BSIZE]; ... };
 */

 static uint follow(struct inode *ip, uint slot, uint *index, int depth){
    uint addr, *a;
    struct buf *bp;
    
    addr = ip->addrs[slot];
    if (addr == 0) {
        addr = balloc(ip->dev);
        if (addr == 0) {
            return 0;
        }
        ip->addrs[slot] = addr;
    }

    for (int level = 0; level < depth; level++)
    {
        bp = bread(ip->dev, addr);
        a = (uint*)bp->data;
        addr = a[index[level]];

        if (addr == 0) {
            addr = balloc(ip->dev);
            if (addr == 0) {
                brelse(bp);
                return 0;
            }
            a[index[level]] = addr;
            log_write(bp);
        }
        brelse(bp);
    }
    return addr;
    

}

static uint bmap(struct inode *ip, uint bn)
{
    // TODO
    uint slot; uint index[2];

    if (bn < NDIRECT) 
        return follow(ip, bn, index,0);
    bn -= NDIRECT;

    if (bn < NINDIRECT) {
        index[0] = bn;
        return follow(ip, NDIRECT, index,1);
    }
    bn -= NINDIRECT;

    if (bn < 2*DNINDIRECT) {
        slot = NDIRECT + 1 + bn / DNINDIRECT;
        bn = bn % DNINDIRECT;
        index[0] = bn / NINDIRECT;
        index[1] = bn % NINDIRECT;
        return follow(ip, slot, index,2);
    }
    panic("bmap: out of range");

    
}


