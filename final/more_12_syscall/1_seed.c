/*
 * 12.1  setSeed(seed), getRandomNumber()            (BUET CSE314 online B1)
 *
 * uint64 sys_setSeed(void)                             kernel/sysproc.c
 *     setSeed(seed): keeps seed for every later getRandomNumber call (any process).
 *       - returns 0
 * uint64 sys_getRandomNumber(void)
 *     getRandomNumber(): the seed goes up by 1; returns the new seed.
 *
 * Given (proc.h):
 *     void argint(int n, int *ip)
 *     acquire, release; initlock(&seedlock, "seed") is in main()
 *
 * Solution: 1_seed_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 12.1
 */
#include "proc.h"

struct spinlock seedlock;  // guards seed
int seed;                  // kept after the setter exits

uint64 sys_setSeed(void)
{
    // TODO
    int s;
    argint(0,&s);
    acquire(&seedlock);
    seed = s;
    release(&seedlock);
}

uint64 sys_getRandomNumber(void)
{
    // TODO
    int s;
    acquire(&seedlock);
    seed++;
    s = seed;
    release(&seedlock);
    return s;
}
