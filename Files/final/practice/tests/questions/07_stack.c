/*
 * Question 7: the stack grows by itself          (Homework 3)
 *
 * The stack owns the pages from STACK_LIMIT to STACK_TOP. exec maps only
 * the top one. Touching the page right below the lowest mapped page adds
 * that page, so the stack grows down one page at a time.
 *
 *   STACK_TOP ->    +------------+
 *                   |  mapped    |
 *                   |  mapped    |
 *                   |  new page  |  <- allowed: the page above is mapped
 *                   |  ...       |  <- not allowed
 *   STACK_LIMIT ->  +------------+
 *
 * vmfault runs when the page of va is missing:
 *   va below psz           the heap: allowed
 *   va in the stack area   allowed only if the page right above is mapped
 *   va anywhere else       not allowed
 * Allowed: map a new zeroed page, return its address. Not allowed: return 0.
 *
 * Given:
 *   int ismapped(pagetable_t pagetable, uint64 va);      1 or 0
 *   void *kalloc(void);                                  a new page, or 0
 *   void kfree(void *mem);                               give it back
 *   int mappages(pagetable_t pagetable, uint64 va, uint64 size,
 *                uint64 mem, int perm);                  0, or -1
 *   PTE_R  PTE_W  PTE_U  PGSIZE  PGROUNDDOWN(x)
 */
#include "xv6.h"

uint64 vmfault(pagetable_t pagetable, uint64 psz, uint64 va, int read)
{
    char *mem;

    if (va >= psz) {
//{
        // 1. not in the stack area: return 0
        if («va < STACK_LIMIT» || «va >= STACK_TOP»)
            return 0;

        // 2. the page right above va's page is not mapped: return 0
        if (!ismapped(pagetable, «PGROUNDDOWN(va) + PGSIZE»))
            return 0;
//}
    }

//{
    // 3. from here on, va is the start of its page
    va = «PGROUNDDOWN(va)»;

    // 4. mapped already: return 0
    if («ismapped(pagetable, va)»)
        return 0;

    // 5. get a new page. None left: return 0
    mem = «kalloc()»;
    if («mem == 0»)
        return 0;

    // 6. fill it with zeros
    memset(mem, «0», «PGSIZE»);

    // 7. map it for the user, read and write. Failed: free it, return 0
    if (mappages(pagetable, va, PGSIZE, (uint64)mem, «PTE_R | PTE_W | PTE_U») != 0) {
        «kfree(mem)»;
        return 0;
    }

    // 8. return its address
    return (uint64)mem;
//}
}
