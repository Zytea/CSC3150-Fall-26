/*
 * Question 8: fork copies the memory             (Homework 3)
 *
 * uvmcopy copies the parent's pages from start to end (end not included)
 * to the child: the same addresses and permissions, new physical pages.
 * fork calls it twice: for the heap [0, sz), then for the stack
 * [STACK_LIMIT, STACK_TOP). Pages that are not mapped are skipped.
 * Return 0, or -1 after freeing what was copied.
 *
 * Given:
 *   pte_t *walk(pagetable_t pagetable, uint64 va, int alloc);
 *                        address of va's PTE, or 0. alloc = 0: only look
 *   PTE2PA(*pte)         the physical page in a PTE
 *   PTE_FLAGS(*pte)      its permission bits
 *   void *kalloc(void);  void kfree(void *mem);
 *   void *memmove(void *to, void *from, uint64 n);
 *   int mappages(pagetable_t pagetable, uint64 va, uint64 size,
 *                uint64 mem, int perm);                  0, or -1
 *   void uvmunmap(pagetable_t pagetable, uint64 va, uint64 npages, int free);
 */
#include "xv6.h"

int uvmcopy(pagetable_t old, pagetable_t new, uint64 start, uint64 end)
{
    uint64 va;
    pte_t *pte;
    char *mem;

    for (va = start; va < end; va += PGSIZE) {
//{
        // 1. the parent's PTE. Not mapped: skip this page
        pte = «walk(old, va, 0)»;
        if («pte == 0» || «(*pte & PTE_V) == 0»)
            «continue»;

        // 2. get a new page. None left: goto err
        mem = «kalloc()»;
        if (mem == 0)
            goto err;

        // 3. copy the parent's page into it
        memmove(mem, (char *)«PTE2PA(*pte)», «PGSIZE»);

        // 4. map it in the child: same va, same flags.
        //    Failed: free it, goto err
        if (mappages(«new», «va», PGSIZE, (uint64)mem, «PTE_FLAGS(*pte)») != 0) {
            «kfree(mem)»;
            goto err;
        }
//}
    }
    return 0;

err:
//{
    // 5. unmap and free the pages copied so far, return -1
    uvmunmap(new, start, «(va - start) / PGSIZE», 1);
    return -1;
//}
}
