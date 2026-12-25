# More 12: System Calls, State in the Kernel

- **2 tasks from other courses' lab exams**: a value the kernel **keeps between calls**, and a walk over the **process tree**.
- Core 7's ways in and out are all they need: `argint`, `argaddr`, `return`, `copyout`.
- **Files** in `more_12_syscall/`: `1_seed.c` (check 12.1), `2_descendants.c` (check 12.2).

## 1. Where a Value Lives

| It must last | It lives in | Guarded by |
|---|---|---|
| one call | a local variable of the handler | nothing |
| all calls of **one process** | a new field of `struct proc` | `p->lock`, if other processes read it |
| all calls of **every process** | a kernel global | its own `struct spinlock` |

- A shared value is read and changed **between `acquire` and `release`**.
- The lock itself is set up once at boot: `initlock(&seedlock, "seed");` in `main()`.

## 2. `setSeed(seed)`, `getRandomNumber()`

**The seed is kept for every later call of any process.** `getRandomNumber` adds 1 to it and returns the new value.

**Spine of `setSeed`**: argument → lock → set the seed → unlock → return 0.

**Spine of `getRandomNumber`**: lock → add 1 → copy the new value to a local → unlock → return the local.

```c
// guards seed
struct spinlock seedlock;
// a kernel global: it is still there
// after the caller exits
int seed;

uint64 sys_setSeed(void)
{
    int s;

    // 1 the argument
    argint(0, &s);
    // 2 lock: every process shares seed
    acquire(&seedlock);
    // 3 change the global
    seed = s;
    // 4 unlock
    release(&seedlock);
    return 0;
}

uint64 sys_getRandomNumber(void)
{
    int n;

    acquire(&seedlock);
    // order: add 1 first, the new value
    // is the result
    seed++;
    // still held: copy it to a local
    // before the release
    n = seed;
    release(&seedlock);
    // the local, not seed: another process
    // may have changed seed by now
    return n;
}
```

- **`return seed;` after the release is the trap**: the value is read without the lock.

## 3. `getDescendants(pid, max, array)`

```text
pids, a child under its parent
1
├── 3
└── 5
    ├── 7
    │   └── 9
    └── 8

descendants of 5: 5, 7, 8, 9
from 9: 9 → 7 → 5              found
from 3: 3 → 1 → no parent      not found
```

- A process knows only its **parent**: `q->parent`. No list of children exists.
- So the handler asks every process: **is `pid` on your way up?**

**Spine**: arguments → every used slot `q` → climb from `q` towards the root → met `pid` on the way: keep `q->pid` → `copyout` the array → return the count.

```c
uint64 sys_getDescendants(void)
{
    struct proc *p = myproc();
    struct proc *q, *a;
    int pid, maxDescendants;
    // a kernel array: at most 1 pid per slot
    int descendants[NPROC];
    int total = 0;
    uint64 addr, len;

    // 1 arguments
    argint(0, &pid);
    argint(1, &maxDescendants);
    argaddr(2, &addr);

    // order: wait_lock guards every parent
    // link; it is taken before any p->lock
    acquire(&wait_lock);
    // 2 every slot
    for (q = proc; q < &proc[NPROC]; q++) {
        acquire(&q->lock);
        // nothing there: skip a free slot
        if (q->state != UNUSED) {
            // 3 climb; boundary: start at q
            // itself, pid counts as its own
            // descendant
            a = q;
            // nothing there: the first process
            // has no parent, its parent is 0
            while (a != 0 && a->pid != pid)
                a = a->parent;
            // 4 pid was on the way: keep q->pid
            if (a != 0) {
                descendants[total] = q->pid;
                total++;
            }
        }
        // still held: also for a free slot
        release(&q->lock);
    }
    release(&wait_lock);

    // nothing there: no process has this pid
    if (total == 0)
        return -1;
    // boundary: copy the smaller count:
    // no more pids than fit, or than exist
    if (maxDescendants > total)
        maxDescendants = total;
    len = maxDescendants * sizeof(int);
    // 5 copy the pids out
    if (copyout(p->pagetable, p->sz, addr,
                (char *)descendants, len) < 0)
        return -1;
    // total, even if fewer fit
    return total;
}
```

- In `(char *)descendants` the array **turns into the address** of its first element: no `&`.
- A struct needs the `&`: Core 7's `(char *)&info`.
- The length is **in bytes**: elements × `sizeof(int)`.
- `total == 0` can only mean a wrong `pid`: an existing process is its own descendant.
