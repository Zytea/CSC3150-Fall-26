/*
 * Question 9: six short ones                     (Homework 3)
 *
 * The heap ends at p->sz and may grow up to STACK_LIMIT, not beyond.
 * The stack is above it, in [STACK_LIMIT, STACK_TOP).
 *
 * Given:
 *   uint64 uvmalloc(pagetable_t pagetable, uint64 from, uint64 to, int perm);
 *                        map new pages [from, to). 0 on failure
 *   int copyin(pagetable_t pagetable, uint64 sz, char *dst, uint64 va,
 *              uint64 len);             copy from the user. 0, or -1
 *   void uvmunmap(pagetable_t pagetable, uint64 va, uint64 npages, int free);
 *                        free = 1: also free the physical pages
 *   int ismapped(pagetable_t pagetable, uint64 va);      1 or 0
 *   uint64 r_sp(void);   the stack pointer
 *   MAX_STACK_PAGES      pages in the stack area
 */
#include "xv6.h"

// lazy sbrk: only move p->sz up by n >= 0. Return 0, or -1
int grow_lazy(struct proc *p, int n)
{
//{
    // 1. beyond STACK_LIMIT: return -1. Exactly STACK_LIMIT is fine
    if («p->sz + n > STACK_LIMIT»)
        return -1;

    // 2. the heap is n bytes longer
    «p->sz += n»;
    return 0;
//}
}

// eager sbrk: map the memory now, n > 0. Return 0, or -1
int grow_eager(struct proc *p, int n)
{
//{
    // 1. beyond STACK_LIMIT: return -1
    if («p->sz + n > STACK_LIMIT»)
        return -1;

    // 2. map [p->sz, p->sz + n), writable. Failed: return -1
    if (uvmalloc(p->pagetable, «p->sz», «p->sz + n», PTE_W) == 0)
        return -1;

    // 3. the heap is n bytes longer
    p->sz += n;
    return 0;
//}
}

// read the 8 bytes at user address addr into *ip. Return 0, or -1
int fetchaddr(uint64 addr, uint64 *ip)
{
    struct proc *p = myproc();

//{
    // 1. addr + 8 wraps around: return -1
    if («addr + sizeof(uint64) < addr»)
        return -1;

    // 2. copy 8 bytes from the user. Failed: return -1
    if (copyin(p->pagetable, p->sz, «(char *)ip», «addr», sizeof(*ip)) != 0)
        return -1;
    return 0;
//}
}

// the lowest mapped page of the stack. No page mapped: STACK_TOP
uint64 stack_bottom(pagetable_t pagetable)
{
    uint64 bottom = STACK_TOP;

//{
    // 1. go down one page while the page below is mapped,
    //    not further than STACK_LIMIT
    while («bottom > STACK_LIMIT» && ismapped(pagetable, «bottom - PGSIZE»))
        «bottom -= PGSIZE»;
    return bottom;
//}
}

// the process ends: unmap the whole stack area and free its pages
void free_stack(pagetable_t pagetable)
{
//{
    // 1. all MAX_STACK_PAGES pages from STACK_LIMIT, freeing them
    uvmunmap(pagetable, «STACK_LIMIT», «MAX_STACK_PAGES», «1»);
//}
}

// user program: write one byte to the page right below the stack page
void touch_guard(void)
{
//{
    // 1. the start of the stack page that sp is in
    uint64 page = «PGROUNDDOWN(r_sp())»;

    // 2. the page below it, as a pointer (volatile: really do the write)
    volatile char *guard = (volatile char *)(«page - PGSIZE»);

    // 3. write one byte
    «*guard = 1»;
//}
}
