/*
 * 3.1  the mprotect system call          (Project 3, Task 3)
 *
 * int mprotect(void *addr, uint64 len, int prot);
 * sys_mprotect() sets every page's permissions to prot in [addr, PGROUNDUP(addr + len)).
 * Returns 0, or -1 and changes no page when:
 *   - addr is not page-aligned, len is 0, or addr + len wraps around
 *   - prot has a bit other than PROT_READ, PROT_WRITE, PROT_EXEC
 *   - prot has PROT_WRITE and PROT_EXEC together (W^X)
 *   - a page is not below p->sz, or is not mapped as a user page
 * PROT_WRITE implies PROT_READ.
 * Only R, W, X of a PTE change.
 * After the last change, flush the TLB: sfence_vma().
 *
 * Given:
 *   struct proc *myproc(void);          p->sz, p->pagetable
 *   void argaddr(int n, uint64 *ip);
 *   void argint(int n, int *ip);
 *   pte_t *walk(pagetable_t pagetable, uint64 va, int alloc);
 *   void sfence_vma(void);
 *   PGSIZE  PGROUNDUP  PTE_V PTE_R PTE_W PTE_X PTE_U  PROT_READ PROT_WRITE PROT_EXEC
 *
 * Solution: 1_mprotect_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 3.1
 */
#include "xv6.h"

uint64 sys_mprotect(void)
{
    // TODO
    struct proc *p = myproc();
    uint64 addr, len, end;
    int prot, perm = 0;
    pte_t *pte, other;

    argaddr(0,&addr);
    argaddr(1, &len);
    argint(2, &prot);

    end = PGROUNDUP(addr + len);
    if (addr % PGSIZE != 0) return -1;
    if (len == 0) return -1;
    if (end <= addr) return -1;
    if ((prot & ~(PROT_READ | PROT_WRITE | PROT_EXEC)) !=0) return -1;
    if ((prot & PROT_WRITE) != 0 && (prot & PROT_EXEC) != 0) return -1;

    if (prot  & PROT_READ) perm |= PTE_R;
    if (prot  & PROT_WRITE) perm |= PTE_R | PTE_W;
    if (prot  & PROT_EXEC) perm |= PTE_X;

    for (uint64 va = addr; va < end; va+= PGSIZE) {
        if (va >= p->sz) return -1;
        pte = walk(p->pagetable, va, 0);
        if (pte == 0 || (*pte & PTE_V) == 0 || (*pte & PTE_U) == 0) return -1;
    }

    for (uint64 va = addr; va < end; va+= PGSIZE) {
        pte = walk(p->pagetable, va, 0);
        other = *pte & ~(PTE_R | PTE_W | PTE_X);
        *pte = other | perm;

    }
    sfence_vma();
    return 0;
    
}
