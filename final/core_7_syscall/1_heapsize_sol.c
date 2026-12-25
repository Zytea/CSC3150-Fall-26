/* 7.1 solution: heapSize() */
#include "proc.h"

uint64 sys_heapSize(void)
{
    struct proc *p = myproc();

    return p->sz - p->heapbase;  // bytes grown since exec
}
