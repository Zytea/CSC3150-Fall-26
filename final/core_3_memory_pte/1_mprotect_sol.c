/* 3.1 solution: the mprotect system call */
#include "xv6.h"

uint64 sys_mprotect(void)
{
    struct proc *p = myproc();
    uint64 addr, len, end;
    int prot, perm = 0;                   // no permissions yet
    pte_t *pte, other;

    argaddr(0, &addr);
    argaddr(1, &len);
    argint(2, &prot);

    end = PGROUNDUP(addr + len);          // include the last partial page
    if (addr % PGSIZE != 0)               // not page-aligned
        return -1;
    if (len == 0)                         // empty
        return -1;
    if (end <= addr)                      // addition or rounding wrapped
        return -1;

    if ((prot & ~(PROT_READ | PROT_WRITE | PROT_EXEC)) != 0)
        return -1;                        // unknown bits
    if ((prot & PROT_WRITE) != 0 && (prot & PROT_EXEC) != 0)
        return -1;                        // W^X

    if ((prot & PROT_READ) != 0)          // PROT bits differ from PTE bits
        perm |= PTE_R;
    if ((prot & PROT_WRITE) != 0)
        perm |= PTE_R | PTE_W;            // write implies read
    if ((prot & PROT_EXEC) != 0)
        perm |= PTE_X;

    for (uint64 va = addr; va < end; va += PGSIZE) {  // no changes on failure
        if (va >= p->sz)
            return -1;                    // outside user memory
        pte = walk(p->pagetable, va, 0);  // 0: no allocation
        if (pte == 0 || (*pte & PTE_V) == 0)
            return -1;                    // not mapped
        if ((*pte & PTE_U) == 0)
            return -1;                    // not a user page
    }

    for (uint64 va = addr; va < end; va += PGSIZE) {
        pte = walk(p->pagetable, va, 0);  // 0: no allocation
        other = *pte & ~(PTE_R | PTE_W | PTE_X);  // keep all other bits
        *pte = other | perm;
    }

    sfence_vma();                         // TLB drops old PTEs
    return 0;
}
