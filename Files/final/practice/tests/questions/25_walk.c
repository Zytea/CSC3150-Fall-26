/*
 * Question 25: walk the page table               (Lec 16, Homework 3)
 *
 * A virtual address has three indexes, one per level, and an offset:
 *
 *     PX(2, va)  PX(1, va)  PX(0, va)  va % PGSIZE
 *
 * walk       returns the address of the PTE for va, in the last table.
 *            If a table on the way is missing:
 *            alloc = 0: return 0. alloc = 1: make an empty one.
 * translate  returns the physical address for va, or 0 if a user
 *            program may not use it.
 *
 * Given:
 *   PTE2PA(pte)          the physical address in a PTE
 *   PA2PTE(pa)           a PTE for this physical address, all flags 0
 *   PTE_V, PTE_U         the flags valid and user
 *   void *kalloc(void);  a new page, or 0. It is full of garbage
 */
#include "xv6.h"

#define PX(level, va) (((va) >> (12 + 9 * (level))) & 0x1FF)

pte_t *walk(pagetable_t pagetable, uint64 va, int alloc)
{
    for (int level = 2; level > 0; level--) {
//{
        // 1. the PTE of this level
        pte_t *pte = «&pagetable[PX(level, va)]»;

        // 2. valid: go to the next table, continue with the next level
        if («*pte & PTE_V») {
            pagetable = (pagetable_t)«PTE2PA(*pte)»;
            continue;
        }

        // 3. missing: return 0, or make a new table, full of zeros
        if («alloc == 0»)
            return 0;
        pagetable = (pagetable_t)«kalloc()»;
        if (pagetable == 0)
            return 0;
        «memset(pagetable, 0, PGSIZE)»;

        // 4. this PTE points to the new table and is valid
        *pte = «PA2PTE(pagetable) | PTE_V»;
//}
    }

//{
    // 5. the PTE in the last table
    return «&pagetable[PX(0, va)]»;
//}
}

uint64 translate(pagetable_t pagetable, uint64 va)
{
//{
    // 1. the PTE, make no tables. It is not there: return 0
    pte_t *pte = «walk(pagetable, va, 0)»;
    if (pte == 0)
        return 0;

    // 2. not valid, or not for the user: return 0
    if («(*pte & PTE_V) == 0 || (*pte & PTE_U) == 0»)
        return 0;

    // 3. the physical page + the offset
    return «PTE2PA(*pte) + va % PGSIZE»;
//}
}
