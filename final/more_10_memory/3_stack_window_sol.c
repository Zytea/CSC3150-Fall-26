/* 10.3 solution: the heap stops at the stack window */
#include "xv6.h"

uint64 uvmdealloc(pagetable_t pagetable, uint64 oldsz, uint64 newsz);
void uvmfree(pagetable_t pagetable, uint64 sz);

int growproc(int n)
{
    struct proc *p = myproc();
    uint64 sz = p->sz;

    if (n > 0) {
        if (sz + n > STACK_LIMIT)
            return -1;  // into the stack window
        sz = uvmalloc(p->pagetable, sz, sz + n, PTE_W);
        if (sz == 0)
            return -1;
    } else if (n < 0) {
        sz = uvmdealloc(p->pagetable, sz, sz + n);
    }
    p->sz = sz;
    return 0;
}

int fetchaddr(uint64 addr, uint64 *ip)
{
    struct proc *p = myproc();
    uint64 n = sizeof(uint64);                 // 8 bytes
    int heap, stack;

    heap = addr < p->sz && addr + n <= p->sz;  // both: addr + n may wrap
    stack = addr >= STACK_LIMIT && addr <= STACK_TOP - n;
    if (!heap && !stack)
        return -1;
    if (copyin(p->pagetable, p->sz, (char *)ip, addr, n) != 0)
        return -1;
    return 0;
}

void proc_freepagetable(pagetable_t pagetable, uint64 sz)
{
    uvmunmap(pagetable, USYSCALL, 1, 0);  // 0: not freed
    uvmunmap(pagetable, TRAMPOLINE, 1, 0);
    uvmunmap(pagetable, TRAPFRAME, 1, 0);
    uvmunmap(pagetable, STACK_LIMIT, MAX_STACK_PAGES, 1);  // 1: freed
    uvmfree(pagetable, sz);
}
