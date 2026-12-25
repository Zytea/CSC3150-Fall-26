/*
 * Question 6: mprotect                           (Homework 3)
 *
 * mprotect(addr, len, prot) changes the permissions of the pages from
 * addr to PGROUNDUP(addr + len). Return 0, or -1 if a rule is broken:
 *   - addr is page-aligned, len > 0
 *   - prot has no bits but PROT_READ, PROT_WRITE, PROT_EXEC
 *   - never PROT_WRITE and PROT_EXEC together
 *   - every page is below p->sz, mapped (PTE_V) and a user page (PTE_U)
 * One bad page: change NO page. So check all pages first.
 * PROT_WRITE also gives PTE_R. The other PTE bits stay as they are.
 *
 * Given:
 *   pte_t *walk(pagetable_t pagetable, uint64 va, int alloc);
 *                        address of va's PTE, or 0. alloc = 0: only look
 *   void sfence_vma(void);                       flush the TLB
 *   PTE_V  PTE_R  PTE_W  PTE_X  PTE_U            bits of a PTE
 *   PGSIZE  PGROUNDUP(x)  PGROUNDDOWN(x)
 */
#include "xv6.h"

uint64 sys_mprotect(void)
{
    struct proc *p = myproc();
    uint64 addr, len, end, va;
    int prot;
    int perm = 0;
    pte_t *pte;

    argaddr(0, &addr);
    argaddr(1, &len);
    argint(2, &prot);
    end = PGROUNDUP(addr + len);

//{
    // 1. addr is not page-aligned: return -1
    if («addr % PGSIZE != 0»)
        return -1;

    // 2. len is 0, or addr + len wrapped around (end <= addr): return -1
    if («len == 0» || «end <= addr»)
        return -1;

    // 3. prot has a bit that is none of the three: return -1
    if ((prot & «~(PROT_READ | PROT_WRITE | PROT_EXEC)») != 0)
        return -1;

    // 4. write and exec together: return -1
    if («(prot & PROT_WRITE) && (prot & PROT_EXEC)»)
        return -1;

    // 5. every page from addr to end: return -1 if it is not below p->sz,
    //    has no PTE, or its PTE lacks PTE_V or PTE_U. Change nothing yet
    for (va = addr; «va < end»; «va += PGSIZE») {
        if («va >= p->sz»)
            return -1;
        pte = «walk(p->pagetable, va, 0)»;
        if («pte == 0»)
            return -1;
        if ((*pte & PTE_V) == 0 || «(*pte & PTE_U) == 0»)
            return -1;
    }

    // 6. turn prot into PTE bits
    if (prot & PROT_READ)
        perm = perm | PTE_R;
    if (prot & PROT_WRITE)
        perm = perm | «PTE_R | PTE_W»;
    if (prot & PROT_EXEC)
        perm = perm | PTE_X;

    // 7. every page from addr to end: clear R, W, X in its PTE, then set perm
    for (va = addr; va < end; va += PGSIZE) {
        pte = walk(p->pagetable, va, 0);
        *pte = *pte & «~(PTE_R | PTE_W | PTE_X)»;
        *pte = *pte | «perm»;
    }

    // 8. flush the TLB, return 0
    «sfence_vma()»;
    return 0;
//}
}
