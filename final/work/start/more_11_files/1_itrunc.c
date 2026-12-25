/*
 * 11.1  Large files: free the blocks            (Project 4, Task 1)
 *
 * itrunc(ip) frees every block of a file and sets its size to 0.
 * A slot or entry 0 means "no block": never free it.
 *
 *   ip->addrs[0..9]    data blocks
 *   ip->addrs[10]      index block -> data
 *   ip->addrs[11]      index block -> index block -> data
 *   ip->addrs[12]      the same as slot 11
 *
 * Write the whole function; in the exam the direct and single cases are given.
 *
 * Given:
 *   struct buf *bread(uint dev, uint b);    read block b into bp->data
 *   void brelse(struct buf *bp);            done with bp
 *   void bfree(uint dev, uint b);           mark block b free
 *   void iupdate(struct inode *ip);         write the inode to disk
 *
 * Solution: 1_itrunc_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 11.1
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

void itrunc(struct inode *ip)
{
    // TODO
}
