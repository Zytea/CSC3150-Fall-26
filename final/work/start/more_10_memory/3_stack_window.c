/*
 * 10.3  the heap stops at the stack window          (Project 3, Task 4)
 *
 * The heap is [0, p->sz); the stack window is [STACK_LIMIT, STACK_TOP).
 *
 * growproc(n): eager sbrk.
 *   - n > 0: map [p->sz, p->sz + n) writable
 *       - p->sz + n beyond STACK_LIMIT: -1, nothing mapped
 *   - n < 0: unmap
 *   - return 0, or -1 (p->sz unchanged)
 * fetchaddr(addr, ip): read the 8 bytes at user address addr into *ip.
 *   - all 8 bytes in the heap, or all 8 in the stack window: copy them
 *   - otherwise -1 before copyin
 *   - return 0, or -1
 * proc_freepagetable(pagetable, sz): unmap USYSCALL, TRAMPOLINE, TRAPFRAME.
 *   - 1 page each, not freed
 *   - unmap and free the whole stack window
 *   - then uvmfree(pagetable, sz)
 *
 * Given:
 *   struct proc *myproc(void);   p->sz  p->pagetable
 *   uint64 uvmalloc(pagetable_t pagetable, uint64 oldsz, uint64 newsz, int xperm);
 *       - newsz, or 0
 *   uint64 uvmdealloc(pagetable_t pagetable, uint64 oldsz, uint64 newsz);  newsz
 *   int copyin(pagetable_t pagetable, uint64 psz, char *dst, uint64 srcva, uint64 len);
 *       - 0, or -1
 *   void uvmunmap(pagetable_t pagetable, uint64 va, uint64 npages, int free);
 *   void uvmfree(pagetable_t pagetable, uint64 sz);
 *   STACK_LIMIT STACK_TOP MAX_STACK_PAGES USYSCALL TRAMPOLINE TRAPFRAME
 *
 * Solution: 3_stack_window_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 10.3
 */
#include "xv6.h"

uint64 uvmdealloc(pagetable_t pagetable, uint64 oldsz, uint64 newsz);
void uvmfree(pagetable_t pagetable, uint64 sz);

int growproc(int n)
{
    // TODO
}

int fetchaddr(uint64 addr, uint64 *ip)
{
    // TODO
}

void proc_freepagetable(pagetable_t pagetable, uint64 sz)
{
    // TODO
}
