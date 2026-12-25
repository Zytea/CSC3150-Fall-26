/*
 * 4.1  the stack grows by itself                     (Project 3, Task 4)
 *
 * User memory is [0, psz) plus the stack window [STACK_LIMIT, STACK_TOP).
 * exec maps only the top page of the window.
 *
 * vmfault(pagetable, psz, va, read) runs when the page of va is missing.
 *   - va below psz: the heap. Map the page
 *   - va in the window, and the page right above it is mapped: map the guard page
 *   - anything else: return 0
 * A new page is zero-filled, readable, writable, user.
 * Return its physical address, or 0 when:
 *   - va is not allowed
 *   - the page is mapped already
 *   - kalloc or mappages failed
 * On failure, nothing may stay allocated.
 *
 * Given:
 *   int ismapped(pagetable_t pagetable, uint64 va);      1 or 0
 *   void *kalloc(void);                                  a page, or 0
 *   void kfree(void *mem);
 *   int mappages(pagetable_t pagetable, uint64 va, uint64 size, uint64 mem, int perm);
 *       - 0, or -1
 *   PTE_R PTE_W PTE_U PGSIZE PGROUNDDOWN(x) STACK_TOP STACK_LIMIT
 *
 * Solution: 1_vmfault_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 4.1
 */
#include "xv6.h"

uint64 vmfault(pagetable_t pagetable, uint64 psz, uint64 va, int read)
{
    // TODO
}
