# More 10: Memory, Other Loops over Pages

- **Project 3 with another rule**: the page loop of Core 3 in 2 more forms, and the heap's limit of Core 4's task.
- In `sys_munprotect`, `// changed:` marks what changes against Core 3's `sys_mprotect`.
- **Files** in `more_10_memory/`: `1_munprotect.c` (check 10.1), `2_pgaccess.c` (check 10.2), `3_stack_window.c` (check 10.3).

## 1. Undo: `sys_munprotect(addr, len)`

**Core 3 without `prot`**: every page of the range gets R and W again, no X.

**Spine**: arguments → check them → **check** every page → **change** every page → flush the TLB.

```c
uint64 sys_munprotect(void)
{
    struct proc *p = myproc();
    uint64 addr, len, end;
    // changed: no prot argument, perm is fixed
    int perm = PTE_R | PTE_W;
    pte_t *pte, other;

    // 1 arguments
    argaddr(0, &addr);
    argaddr(1, &len);

    // 2 check them
    end = PGROUNDUP(addr + len);
    // bad input: not page-aligned
    if (addr % PGSIZE != 0)
        return -1;
    // bad input: empty range
    if (len == 0)
        return -1;
    // bad input: addr + len or the rounding
    // wrapped around to a small number
    if (end <= addr)
        return -1;

    // 3 check every page: this loop only looks
    for (uint64 va = addr; va < end; va += PGSIZE) {
        // bad input: outside user memory
        if (va >= p->sz)
            return -1;
        pte = walk(p->pagetable, va, 0);
        // nothing there: not mapped
        if (pte == 0 || (*pte & PTE_V) == 0)
            return -1;
        // bad input: not a user page
        if ((*pte & PTE_U) == 0)
            return -1;
    }

    // 4 change every page
    for (uint64 va = addr; va < end; va += PGSIZE) {
        pte = walk(p->pagetable, va, 0);
        // not mine: all other bits stay
        other = *pte & ~(PTE_R | PTE_W | PTE_X);
        *pte = other | perm;
    }

    // 5 flush the TLB
    sfence_vma();
    return 0;
}
```

- Gone against Core 3: `argint(2, &prot)`, the 2 `prot` checks, the step that turns `prot` into PTE bits.
- X is **cleared**, not kept: the 3 bits R, W, X are replaced together.

## 2. Accessed Pages: `sys_pgaccess(addr, n, mask)`

**The hardware sets `PTE_A`** when a page is read, written or executed. The call reports it for `n` pages as a bit mask, and clears it.

**Spine**: arguments → every page: A set? → set bit `i`, clear A → flush the TLB → `copyout` the mask.

```c
uint64 sys_pgaccess(void)
{
    struct proc *p = myproc();
    uint64 addr, maskaddr, va;
    // no bit set yet
    uint64 mask = 0;
    int n;
    pte_t *pte;

    // 1 arguments
    argaddr(0, &addr);
    argint(1, &n);
    argaddr(2, &maskaddr);

    // 2 every page: one loop looks and changes
    for (int i = 0; i < n; i++) {
        va = addr + i * PGSIZE;
        pte = walk(p->pagetable, va, 0);
        // nothing there: no PTE, or A is 0:
        // bit i stays 0, no failure
        if (pte == 0 || (*pte & PTE_A) == 0)
            continue;
        // 3 bit i of the 64-bit mask
        mask |= 1ULL << i;
        // 3 clear A: the next access sets it
        *pte &= ~PTE_A;
    }

    // 4 hardware rule: the TLB keeps old PTEs
    sfence_vma();
    // 5 a user address: the mask goes out
    // through copyout
    return copyout(p->pagetable, p->sz, maskaddr,
                   (char *)&mask, sizeof(mask));
}
```

- **`1ULL << i`**: plain `1` is a 32-bit `int`, wrong from bit 31 on.
- **One loop is enough**: no page makes the call fail, so no check loop comes first.
- The result of `copyout` is the result of the call: 0, or -1 when the copy fails.

## 3. The Heap Stops at the Stack Window

**Core 4's task, the other places**: the heap is `[0, p->sz)`, the stack window is `[STACK_LIMIT, STACK_TOP)`.

**`growproc(n)`**: `sbrk` calls it to grow or shrink the heap by `n` bytes.

```c
int growproc(int n)
{
    struct proc *p = myproc();
    uint64 sz = p->sz;

    if (n > 0) {
        // bad input: the heap would reach
        // into the stack window
        // boundary: up to STACK_LIMIT is allowed
        if (sz + n > STACK_LIMIT)
            return -1;
        sz = uvmalloc(p->pagetable, sz, sz + n,
                      PTE_W);
        // nothing there: out of memory
        if (sz == 0)
            return -1;
    } else if (n < 0) {
        sz = uvmdealloc(p->pagetable, sz, sz + n);
    }
    // half done: p->sz changes only on success
    p->sz = sz;
    return 0;
}
```

**`fetchaddr(addr, ip)`**: reads the 8 bytes at a user address into `*ip`. `exec` reads each `argv[i]` with it.

```c
int fetchaddr(uint64 addr, uint64 *ip)
{
    struct proc *p = myproc();
    // 8 bytes
    uint64 n = sizeof(uint64);
    int heap, stack;

    // all 8 bytes in the heap
    // bad input: addr + n may wrap around,
    // so both ends are tested
    heap = addr < p->sz && addr + n <= p->sz;
    // or all 8 bytes in the stack window
    stack = addr >= STACK_LIMIT
            && addr <= STACK_TOP - n;
    // bad input: in neither
    if (!heap && !stack)
        return -1;
    if (copyin(p->pagetable, p->sz, (char *)ip,
               addr, n) != 0)
        return -1;
    return 0;
}
```

**`proc_freepagetable(pagetable, sz)`**: removes every mapping of a process, and frees its stack, its heap and its page table.

```c
void proc_freepagetable(pagetable_t pagetable,
                        uint64 sz)
{
    // last 0: these pages are not freed
    uvmunmap(pagetable, USYSCALL, 1, 0);
    uvmunmap(pagetable, TRAMPOLINE, 1, 0);
    uvmunmap(pagetable, TRAPFRAME, 1, 0);
    // the whole stack window
    // last 1: its pages are freed
    uvmunmap(pagetable, STACK_LIMIT,
             MAX_STACK_PAGES, 1);
    // order: last, it frees the heap and the
    // tables; a mapping left behind: panic
    uvmfree(pagetable, sz);
}
```

- The stack window is user memory **outside `[0, p->sz)`**.
- So the functions that check or walk user memory **change**: these 3, and `kfork` and `kexec` of Core 4's table.
- `uvmunmap` skips a page that is not mapped: the whole window may be passed.
- `uvmalloc` returns the **new size, or 0**. `uvmdealloc` returns the new size and cannot fail.
