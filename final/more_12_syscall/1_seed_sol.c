/* 12.1 solution: setSeed(seed), getRandomNumber() */
#include "proc.h"

struct spinlock seedlock;  // guards seed
int seed;                  // kept after the setter exits

uint64 sys_setSeed(void)
{
    int s;

    argint(0, &s);
    acquire(&seedlock);  // shared by all processes
    seed = s;
    release(&seedlock);
    return 0;
}

uint64 sys_getRandomNumber(void)
{
    int n;

    acquire(&seedlock);  // shared by all processes
    seed++;              // increment first
    n = seed;            // save before unlocking
    release(&seedlock);
    return n;
}
