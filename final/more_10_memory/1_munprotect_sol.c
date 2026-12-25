/* 10.1 solution: undo mprotect */
#include "xv6.h"

uint64 sys_munprotect(void)
{
    struct proc *p = myproc();
    uint64 addr, len, end;
    int perm = PTE_R | PTE_W;                         // sbrk permissions, no X
    pte_t *pte, other;

    argaddr(0, &addr);
    argaddr(1, &len);

    end = PGROUNDUP(addr + len);                      // include the last partial page
    if (addr % PGSIZE != 0)                           // not page-aligned
        return -1;
    if (len == 0)                                     // empty
        return -1;
    if (end <= addr)                                  // addition or rounding wrapped
        return -1;

    for (uint64 va = addr; va < end; va += PGSIZE) {  // no changes on failure
        if (va >= p->sz)
            return -1;                                // outside user memory
        pte = walk(p->pagetable, va, 0);              // 0: no allocation
        if (pte == 0 || (*pte & PTE_V) == 0)
            return -1;                                // not mapped
        if ((*pte & PTE_U) == 0)
            return -1;                                // not a user page
    }

    for (uint64 va = addr; va < end; va += PGSIZE) {
        pte = walk(p->pagetable, va, 0);              // 0: no allocation
        other = *pte & ~(PTE_R | PTE_W | PTE_X);      // keep all other bits
        *pte = other | perm;
    }

    sfence_vma();                                     // TLB drops old PTEs
    return 0;
}
