/*
 * 10.2  which pages were accessed        (Project 3, Task 1, changed)
 *
 * int pgaccess(void *addr, int n, uint64 *mask);
 * sys_pgaccess() looks at the n pages from addr (n <= 64):
 *   - bit i of the mask is 1 if page i has a PTE with PTE_A set
 *   - that PTE_A is then cleared
 *   - flush the TLB
 *   - copy the mask (a uint64) to the user address mask
 *   - return what copyout returns (0, or -1)
 *
 * Given:
 *   struct proc *myproc(void);          p->sz, p->pagetable
 *   void argaddr(int n, uint64 *ip);
 *   void argint(int n, int *ip);
 *   pte_t *walk(pagetable_t pagetable, uint64 va, int alloc);
 *   void sfence_vma(void);
 *   int copyout(pagetable_t pagetable, uint64 psz, uint64 dstva, char *src, uint64 len);
 *   PGSIZE  PTE_A
 *
 * Solution: 2_pgaccess_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 10.2
 */
#include "xv6.h"

uint64 sys_pgaccess(void)
{
    // TODO
}
