/* 10.2 solution: which pages were accessed */
#include "xv6.h"

uint64 sys_pgaccess(void)
{
    struct proc *p = myproc();
    uint64 addr, maskaddr, va;
    uint64 mask = 0;             // no accesses recorded yet
    int n;
    pte_t *pte;

    argaddr(0, &addr);
    argint(1, &n);
    argaddr(2, &maskaddr);

    for (int i = 0; i < n; i++) {
        va = addr + i * PGSIZE;  // page i
        pte = walk(p->pagetable, va, 0);  // 0: no allocation
        if (pte == 0 || (*pte & PTE_A) == 0)
            continue;            // no PTE or no access
        mask |= 1ULL << i;       // bit i in 64-bit mask
        *pte &= ~PTE_A;          // detect the next access
    }

    sfence_vma();                // TLB drops old PTEs
    return copyout(p->pagetable, p->sz, maskaddr, (char *)&mask, sizeof(mask));
}
