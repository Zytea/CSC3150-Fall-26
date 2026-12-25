# Core 3: Memory, Page Permissions

- **Project 3, Task 3**: `mprotect(addr, len, prot)` sets R, W, X on every page of a range.
- The system call is wired up. You write `sys_mprotect` in `kernel/sysproc.c`.
- **Type** in `core_3_memory_pte/`: `1_mprotect.c` (check 3.1).

## 1. The PTE and Its Names

```text
va ──walk(p->pagetable, va, 0)──> pte_t *pte

*pte, 64 bits
| ppn | rsw | D | A | G | U | X | W | R | V |
53..10  9, 8  7   6   5   4   3   2   1   0
```

- `ppn`: the **physical page number**.
- `rsw`: 2 bits the hardware ignores, **free for the kernel's own marks**.

| Name | Gives |
|---|---|
| `argaddr(n, &x)`, `argint(n, &i)` | argument `n` of the system call, as `uint64` / `int` |
| `p->sz` | user memory is `[0, p->sz)` |
| `PGSIZE` | 4096 |
| `PGROUNDUP(a)`, `PGROUNDDOWN(a)` | `a` moved up / down to a page boundary |
| `walk(p->pagetable, va, 0)` | a **pointer** to the PTE of `va`<br>**0**: no table on the way |
| `PTE_V` | the PTE is valid<br>without it the page is not mapped |
| `PTE_R`, `PTE_W`, `PTE_X` | read, write, execute |
| `PTE_U` | user code may use the page |
| `PTE_A`, `PTE_D` | the hardware sets them: accessed, written |
| `PTE2PA(*pte)` | the physical address of the page |
| `sfence_vma()` | empties the TLB |

- Test a bit: `(*pte & PTE_V) == 0`. **The parentheses are needed**: `==` binds before `&`.
- Set bits: `*pte |= PTE_R;`. Clear bits: `*pte &= ~(PTE_R | PTE_W);`.

## 2. `sys_mprotect`

**Spine**: arguments → check them → `prot` to PTE bits → **check** every page → **change** every page → flush the TLB.

**1 The arguments**

```c
uint64 sys_mprotect(void)
{
    struct proc *p = myproc();
    uint64 addr, len, end;
    // no permissions yet
    int prot, perm = 0;
    pte_t *pte, other;

    argaddr(0, &addr);
    argaddr(1, &len);
    argint(2, &prot);
```

**2 Check them**

```c
    // the range ends on a page boundary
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

    // bad input: a bit that is no PROT bit
    if ((prot & ~(PROT_READ | PROT_WRITE
                  | PROT_EXEC)) != 0)
        return -1;
    // bad input: writable and executable (W^X)
    if ((prot & PROT_WRITE) != 0
        && (prot & PROT_EXEC) != 0)
        return -1;
```

**3 `prot` to PTE bits**

```c
    // PROT_READ is 1 but PTE_R is 2:
    // translate bit by bit
    if ((prot & PROT_READ) != 0)
        perm |= PTE_R;
    // hardware rule: W needs R
    if ((prot & PROT_WRITE) != 0)
        perm |= PTE_R | PTE_W;
    if ((prot & PROT_EXEC) != 0)
        perm |= PTE_X;
```

**4 Check every page**

```c
    // half done: a bad page in the middle
    // must leave every page unchanged,
    // so this loop only looks
    for (uint64 va = addr; va < end; va += PGSIZE) {
        // bad input: outside user memory
        if (va >= p->sz)
            return -1;
        // 0: do not make missing tables
        pte = walk(p->pagetable, va, 0);
        // nothing there: not mapped
        if (pte == 0 || (*pte & PTE_V) == 0)
            return -1;
        // bad input: not a user page
        if ((*pte & PTE_U) == 0)
            return -1;
    }
```

**5 Change every page**

```c
    for (uint64 va = addr; va < end; va += PGSIZE) {
        pte = walk(p->pagetable, va, 0);
        // not mine: V, U, A, D and
        // the page number stay
        other = *pte & ~(PTE_R | PTE_W | PTE_X);
        *pte = other | perm;
    }
```

**6 Flush the TLB**

```c
    // hardware rule: the TLB keeps old PTEs
    sfence_vma();
    return 0;
}
```

- `pte == 0` is tested **before** `*pte`: a null pointer must not be read.
- Step 4 and step 5 are the **same loop header**. Only the body differs.

## 3. Rule Changes

**Two loops** where a bad page must leave every page unchanged. **One loop** where no page makes the call fail.

| The task says | Change | Tested in |
|---|---|---|
| **undo**: back to read + write | no `prot`, no step 3: `perm` holds `PTE_R` and `PTE_W` | 10.1 |
| make the range **read-only** | no `prot`, no step 3<br>only writing goes: step 5 is `*pte &= ~PTE_W;`<br>R alone stays: `perm` holds `PTE_R` | |
| which pages were **accessed** | one loop: `PTE_A` set → set bit `i` of a 64-bit mask (`1ULL << i`), clear it: `*pte &= ~PTE_A;`<br>after the loop: flush, then `copyout` the mask | 10.2 |
| **print** or **count** the mapped pages | one loop over `[0, p->sz)`<br>a missing page: `continue`<br>no change, no flush | |
| the **physical address** of `va` | `PTE2PA(*pte) + va % PGSIZE` | |
