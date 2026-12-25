/* 4.1 solution: the stack grows by itself */
#include "xv6.h"

uint64 vmfault(pagetable_t pagetable, uint64 psz, uint64 va, int read)
{
    char *mem;

    if (va >= psz) {         // not the heap
        if (va < STACK_LIMIT || va >= STACK_TOP)
            return 0;        // not the window
        if (!ismapped(pagetable, PGROUNDDOWN(va) + PGSIZE))
            return 0;        // not the guard page
    }
    va = PGROUNDDOWN(va);
    if (ismapped(pagetable, va))
        return 0;            // mapped already

    mem = kalloc();
    if (mem == 0)
        return 0;
    memset(mem, 0, PGSIZE);  // zero-filled
    if (mappages(pagetable, va, PGSIZE, (uint64)mem, PTE_R | PTE_W | PTE_U) != 0) {
        kfree(mem);          // nothing stays allocated
        return 0;
    }
    return (uint64)mem;
}
