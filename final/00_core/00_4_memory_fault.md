# Core 4: Memory, Page Fault

- **Project 3, Task 4**: the stack **grows one page per page fault**, inside a fixed window.
- You write `vmfault` in `kernel/vm.c`: it decides if the fault may be served, then maps a page.
- **Type** in `core_4_memory_fault/`: `1_vmfault.c` (check 4.1).

## 1. Who Calls It and What It Sees

```text
a load or store on an unmapped page
  trap: scause 13 (load) or 15 (store)
        stval = the address
usertrap
  vmfault(p->pagetable, p->sz, r_stval(), read)
    != 0: the instruction runs again
    == 0: the process is killed
copyin, copyout call vmfault too
```

```text
+------------------+ STACK_TOP
| stack pages      | mapped
| guard page       | a fault here: grow
| not mapped       | a fault here: kill
+------------------+ STACK_LIMIT
| not mapped       | a fault here: kill
+------------------+ psz
| heap, data, text | a lazy page: a fault maps
+------------------+ 0
```

- ==**Guard page**==: the unmapped page of the window **right below a mapped page**.

| Name | Gives |
|---|---|
| `kalloc()` | one free physical page as `void *`, or **0**<br>its content is garbage |
| `kfree(mem)` | gives the page back |
| `memset(mem, 0, PGSIZE)` | fills the page with 0 |
| `mappages(pagetable, va, size, pa, perm)` | makes the PTEs and adds `PTE_V`<br>**0** ok, **-1** no memory for a table |
| `ismapped(pagetable, va)` | 1: `va` has a valid PTE |
| `uvmunmap(pagetable, va, npages, 1)` | removes PTEs<br>the last 1 also frees the pages |

## 2. `vmfault`

**Spine**: allowed place? → round down → new zeroed page → map it → on failure free it.

**1 Is the place allowed?**

```c
uint64 vmfault(pagetable_t pagetable, uint64 psz,
               uint64 va, int read)
{
    char *mem;

    // below psz is the heap: allowed
    if (va >= psz) {
        // bad input: outside the stack window
        if (va < STACK_LIMIT || va >= STACK_TOP)
            return 0;
        // boundary: only the guard page grows,
        // so the page above it must be mapped
        if (!ismapped(pagetable,
                      PGROUNDDOWN(va) + PGSIZE))
            return 0;
    }
```

**2 Round down to the page**

```c
    va = PGROUNDDOWN(va);
    // bad input: mapped already,
    // so the fault is a permission fault
    if (ismapped(pagetable, va))
        return 0;
```

**3 A new zeroed page**

```c
    mem = kalloc();
    // nothing there: out of memory
    if (mem == 0)
        return 0;
    memset(mem, 0, PGSIZE);
```

**4 Map it**

```c
    if (mappages(pagetable, va, PGSIZE, (uint64)mem,
                 PTE_R | PTE_W | PTE_U) != 0) {
        // half done: free the page again
        kfree(mem);
        return 0;
    }
    return (uint64)mem;
}
```

- `STACK_TOP` itself is **outside** the window: `va >= STACK_TOP`, with `>=`.
- `mem` is a pointer, `mappages` wants a number: **`(uint64)mem`**.
- Steps 3 and 4 are **the block for every new user page**: `kalloc`, test 0, fill it, `mappages`, `kfree` on failure.
    - fill: `memset` for an empty page, `memmove` for a copy

## 3. The Other Places of the Same Task

| Place | Its line |
|---|---|
| `growproc` (sbrk) | `if (sz + n > STACK_LIMIT) return -1;`: the heap stops at the window |
| `kfork` | a second `uvmcopy` for `[STACK_LIMIT, STACK_TOP)`<br>an unmapped page: `continue` |
| `proc_freepagetable` | `uvmunmap(pagetable, STACK_LIMIT, MAX_STACK_PAGES, 1);` before `uvmfree` |
| `kexec` | maps only the top page<br>`sp` starts at `STACK_TOP` |

## 4. Rule Changes

| The task says | Change |
|---|---|
| **lazy allocation** of the heap only | step 1 becomes `if (va >= psz) return 0;` |
| the stack may grow on **any** page of the window | step 1 loses the guard-page test |
| the window is **N pages** | only `MAX_STACK_PAGES` |
| a new page is **read-only** | step 4: the permissions are `PTE_R` and `PTE_U`, without `PTE_W` |
| **count** the page faults of a process | one counter in `struct proc`, `++` where `usertrap` calls `vmfault` |
