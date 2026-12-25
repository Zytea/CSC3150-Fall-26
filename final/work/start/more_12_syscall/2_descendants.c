/*
 * 12.2  getDescendants(pid, maxDescendants, descendants)
 *       (IIT Bombay lab quiz 2, Q2)
 *
 * uint64 sys_getDescendants(void)                      kernel/sysproc.c
 *     getDescendants(pid, maxDescendants, descendants): the descendants of process pid:
 *       - the process itself included (a leaf has 1)
 *       - children, grandchildren, and so on
 *       - their pids go to the user array descendants[0 .. total - 1], any order
 *       - the array has maxDescendants elements
 *       - returns total, or -1 if no process has this pid
 *
 * Given (proc.h):
 *     proc[NPROC]
 *     wait_lock  (guards every p->parent)
 *     struct proc *myproc(void)
 *     void argint(int n, int *ip)
 *     void argaddr(int n, uint64 *ip)
 *     acquire, release
 *     int copyout(pagetable_t pt, uint64 psz, uint64 dstva, char *src, uint64 len)
 *         - 0 or -1
 *
 * Solution: 2_descendants_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 12.2
 */
#include "proc.h"

uint64 sys_getDescendants(void)
{
    // TODO
}
