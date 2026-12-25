/*
 * 7.1  heapSize()                               (IIT Bombay lab quiz 2, Q3)
 *
 * struct proc has a new field: uint64 heapbase (exec sets it to p->sz; fork copies it).
 * uint64 sys_heapSize(void)                            kernel/sysproc.c
 *     heapSize(): the caller's heap size in bytes:
 *       - the sum of the n passed to sbrk since exec
 *       - sbrk(1024) gives 1024 (no rounding to pages)
 *       - sbrk(-n) makes it smaller
 *       - 0 right after exec
 *
 * Given (proc.h):
 *     struct proc *myproc(void)                        p->sz, p->heapbase
 *
 * Solution: 1_heapsize_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 7.1
 */
#include "proc.h"

uint64 sys_heapSize(void)
{
    // TODO
    struct proc *p = myproc();
    return  p->sz - p->heapbase;
}
