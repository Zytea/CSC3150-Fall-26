# Core 7: System Calls

- Every kernel task of the other pages is reached through a **handler** `uint64 sys_x(void)`.
- A handler **fetches** its arguments, works on kernel data, **returns** one number.
- **Type** in `core_7_syscall/`: `1_heapsize.c` (check 7.1), `2_getprocessesinfo.c` (check 7.2).

## 1. In and Out

| Direction | Line |
|---|---|
| a number in | `argint(n, &i);` |
| an address in | `argaddr(n, &addr);` |
| a string in | `argstr(n, buf, MAXPATH)`: its length, or -1 |
| a number out | `return x;`<br>failure: `return -1;` |
| bytes out | fill a kernel variable, then `copyout(p->pagetable, p->sz, addr, (char *)&x, sizeof(x))`: 0 or -1 |

- A handler has **no C parameters**: argument `n` is fetched by number, starting at 0.
- A **user address is never dereferenced** in the kernel: `copyout` writes to it, `copyin` reads from it.
- **`kernel/defs.h` lists the kernel functions other files may call, with their parameters.** Read the line there before a call: the Project 3 tree has `copyout(pagetable, psz, dstva, src, len)`, the Project 2 and 4 trees `copyout(pagetable, dstva, src, len)`.

## 2. The Process Table

```c
// kernel/proc.h: the fields the tasks use
struct proc {
    // guards state and pid
    struct spinlock lock;
    // UNUSED, USED, SLEEPING,
    // RUNNABLE, RUNNING, ZOMBIE
    enum procstate state;
    int pid;
    // guarded by wait_lock
    struct proc *parent;
    // user memory is [0, sz)
    uint64 sz;
    pagetable_t pagetable;
};
// kernel/proc.c: all NPROC slots
struct proc proc[NPROC];
```

- `myproc()` is the **calling** process. `proc[]` holds **every** process.
- A slot with `state == UNUSED` is free: no process is in it.

## 3. The Smallest Handler

**Spine**: `myproc()` → the number.

```c
uint64 sys_heapSize(void)
{
    struct proc *p = myproc();

    // heapbase: p->sz as it was after exec
    return p->sz - p->heapbase;
}
```

## 4. Every Process, One Struct Out

**Spine**: the address argument → every slot of `proc[]`, under its lock → fill a kernel struct → `copyout`.

```c
uint64 sys_getprocessesinfo(void)
{
    struct proc *p = myproc();
    struct proc *q;
    struct processes_info info;
    uint64 addr;
    int total = 0;

    // 1 where the user wants the answer
    argaddr(0, &addr);

    // 2 every slot
    for (q = proc; q < &proc[NPROC]; q++) {
        // order: lock before reading state
        acquire(&q->lock);
        // nothing there: skip a free slot
        if (q->state != UNUSED) {
            // 3 fill the kernel struct
            info.pids[total] = q->pid;
            info.times_scheduled[total]
                = q->times_scheduled;
            info.tickets[total] = q->tickets;
            total++;
        }
        // still held: also for a free slot
        release(&q->lock);
    }
    info.num_processes = total;

    // 4 copy it to the user
    // bad input: an address outside user memory
    if (copyout(p->pagetable, p->sz, addr,
                (char *)&info, sizeof(info)) < 0)
        return -1;
    return 0;
}
```

- The loop runs over **pointers**: `q = proc`, `q < &proc[NPROC]`, `q++`, and `q->pid`.
- The index is **`total`**, not the slot number: the answer has no gaps.
- `copyout` wants bytes: **`(char *)&info`** and `sizeof(info)`.

## 5. A Call That Is Not Wired Up

| File | Line to add |
|---|---|
| `kernel/syscall.h` | `#define SYS_x 39` (the next free number) |
| `kernel/syscall.c` | `extern uint64 sys_x(void);` and, in the table, `[SYS_x] = sys_x,` |
| `kernel/sysproc.c` | the handler `uint64 sys_x(void)` |
| `user/usys.pl` | `entry("x");` |
| `user/user.h` | `int x(int);` |

## 6. Rule Changes

| The task says | Change | Tested in |
|---|---|---|
| **count** the processes in one state | step 3: `if (q->state == RUNNABLE) total++;`<br>after the loop: `return total;`, no `copyout` | |
| the **parent's pid** | under `wait_lock`: `p->parent->pid`<br>the first process has no parent: `p->parent` is 0 | |
| every **descendant** of `pid` | step 3: from `a = q`, `while (a != 0 && a->pid != pid) a = a->parent;`<br>`a != 0`: keep `q->pid`<br>the whole loop under `wait_lock` | 12.2 |
| a new **per-process counter** | a field in `struct proc`, 0 in `allocproc`, `++` at the event, then the smallest handler returns it | |
| **one int out** through a pointer | `copyout(p->pagetable, p->sz, addr, (char *)&n, sizeof(n))` | |
