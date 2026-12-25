/*
 * 10.1  undo mprotect                  (Project 3, Task 3, changed)
 *
 * int munprotect(void *addr, uint64 len);
 * sys_munprotect() sets every page in [addr, PGROUNDUP(addr + len)) to what sbrk gives:
 *   - readable and writable again
 *   - not executable
 * Returns 0, or -1 and changes no page when:
 *   - addr is not page-aligned, len is 0, or addr + len wraps around
 *   - a page is not below p->sz, or is not mapped as a user page
 * Only R, W, X of a PTE change.
 * After the last change, flush the TLB: sfence_vma().
 *
 * Given:
 *   struct proc *myproc(void);          p->sz, p->pagetable
 *   void argaddr(int n, uint64 *ip);
 *   pte_t *walk(pagetable_t pagetable, uint64 va, int alloc);
 *   void sfence_vma(void);
 *   PGSIZE  PGROUNDUP  PTE_V PTE_R PTE_W PTE_X PTE_U
 *
 * Solution: 1_munprotect_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 10.1
 */
#include "xv6.h"

uint64 sys_munprotect(void)
{
    // TODO
    struct proc *p = myproc();
    uint64 addr, len, end;
    int perm = PTE_R | PTE_W;
    pte_t *pte, other;

    argaddr(0, &addr);
    argaddr(1, &len);

    end = PGROUNDUP(addr + len);
    if(addr % PGSIZE != 0) return -1;
    if(len == 0) return -1;
    if(end <= addr) return -1;

    for (uint64 va = addr; va < end; va+=PGSIZE)
    {
        if (va >= p->sz) return -1;
        pte = walk(p->pagetable,va,0);
        if (pte == 0 || (*pte & PTE_U) == 0 || (*pte & PTE_V) == 0) return -1;
    }

    for (uint64 va = addr; va < end; va+=PGSIZE)
    {
        pte = walk(p->pagetable,va,0);
        other = *pte & ~(PTE_R | PTE_W | PTE_X);
        *pte = perm | other;
    }
    sfence_vma();
    return 0;


    



}
