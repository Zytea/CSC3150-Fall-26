# Lec 8: Lock Implementation and Semaphores

## Exam Facts

- **Missed wakeup**: a release between the check and the sleep wakes no one.
  - Fix: the check and the sleep are **one atomic step**.

| Lock | Check and set atomic by | A waiter | User code | Multiprocessor | Stops missed wakeup | Cost |
|---|---|---|:-:|:-:|---|---|
| **Naive** | interrupts off, whole critical section | nothing else runs | ❌ | ❌ | no one sleeps | machine can hang |
| **`value` + wait queue** | interrupts off around `value` | sleeps | ❌ | ❌ | interrupts off through `sleep()` | syscall for every acquire, release |
| **Spin lock** | test&set | busy-waits | ✅ | ✅ | no one sleeps | wasted cycles<br>cache ping-pong |
| **`guard` + wait queue** | test&set on `guard` | sleeps | ❌ | ✅ | `sleep() & guard = 0` atomic | syscall to sleep<br>short spin on `guard` |
| **T&S + futex** | test&set | sleeps | ✅ | ✅ | atomic check in `FUTEX_WAIT` | syscall for every unlock |

| Primitive | Atomically | RISC-V |
|---|---|---|
| **test&set** | returns the old value, sets 1 | `amoswap.w` with 1 |
| **swap** | exchanges a register and memory | `amoswap.w` |
| **compare&swap** | writes only if memory still equals the expected value | `lr.w`/`sc.w` loop |

- **Semaphore**: a non-negative integer with atomic P and V.
  - **P** = `semaP` = `sem_wait` = `wait`: wait until positive, then decrement
  - **V** = `semaV` = `sem_post` = `signal`: increment, wake a waiting P

  $$
  \text{value} = \text{initial value} + \#\text{V} - \#\text{completed P} \ge 0
  $$

| Use | Initial value |
|---|:-:|
| mutual exclusion | 1 |
| scheduling constraint | 0 |
| $N$ units of a resource | $N$ |

- **B must run after A**: one semaphore per arrow, at 0.
  - `V` after A's work, `P` before B's work
- **Bounded buffer**:
  - producer: `P(empty_slots)`, `P(mutex)`, enqueue, `V(mutex)`, `V(full_slots)`
  - consumer: the same with `full_slots` and `empty_slots` swapped
  - **order of P's matters**: `P(mutex)` first → sleeps holding `mutex` → **deadlock**
  - order of V's doesn't: V never blocks

## 1. Implementing Locks

- Lock before the critical section, unlock after it.
- `acquire` and `release` must be **atomic**.
  - Two threads see the lock free → only one gets it.

> [!NOTE]
>
> **Q. Hardware lock instruction? Is this a good idea? What about putting a task to sleep? What is the interface between the hardware and scheduler? Complexity?** *(slide question)*
>
> ❌:
>
> - **Sleep**: the instruction must put tasks on the scheduler's wait queues.
> - **Interface**: a complex one between the HW and the scheduler.
> - **Complexity**: each feature makes HW more complex and slower.
>
> The OS builds locks in SW, on small HW atomic primitives.

## 2. Lock Implementation #1: Disabling Interrupts

### 2.1 Why It Works

- Goal: **multi-instruction atomic** operations.
- The dispatcher gets control in two ways:
  1. ==**internal**==: the thread relinquishes the CPU (I/O, `sleep`, yield)
  2. ==**external**==: an interrupt makes the dispatcher take the CPU
- On a **uniprocessor**, avoid context switches by:
  1. avoiding internal events (virtual memory is tricky: any access can page-fault)
  2. preventing external events: **disabling interrupts**

### 2.2 Thread States

- `sleep()`: voluntarily giving up the CPU, **running → waiting/blocked**.

> [!NOTE]
>
> **Q. What are the five states of a process in a computer system? Please describe the relationships of these five process states.** *(past final, Berkeley CS162 Sp26 MT1)*
>
> ```text
>     new ──admitted──► ready ──scheduler dispatch──► running ──exit──► terminated
>                        ▲ ▲                            │ │
>                        │ └───────── interrupt ────────┘ │
>                        │                                │ I/O or event wait
>                        │                                ▼
>                        └─ I/O or event completion ── waiting/blocked
> ```
>
> | State | Meaning |
> |---|---|
> | ==**New**== | being created |
> | ==**Running**== | instructions being executed |
> | ==**Waiting/Blocked**== | waiting for some event to occur |
> | ==**Ready**== | waiting to be assigned to a processor |
> | ==**Terminated**== | finished execution |
>
> - An event's completion only makes a process **ready**. It runs when dispatched.

### 2.3 Naive Lock

> [!NOTE]
>
> **Q. Naïve implementation of locks: `LockAcquire { disable Ints; }` `LockRelease { enable Ints; }`. Problems with this approach?** *(slide question)*
>
> 1. **User code can hang the machine**: `LockAcquire(); while (1) {;}`
> 2. **Real-time systems**: no guarantees on timing
> 3. **Critical sections** might be arbitrarily long
> 4. **I/O and other important events** delayed or missed

### 2.4 Lock Variable and Wait Queue

- Key idea: a **lock variable**, with mutual exclusion **only during operations on that variable**.

```c
int value = FREE;

Acquire() {                             Release() {
    disable interrupts;                     disable interrupts;
    if (value == BUSY) {                    if (anyone on wait queue) {
        put thread on wait queue;               take thread off wait queue;
        go to sleep();                          change thread to READY state;
        // Enable interrupts?               } else {
    } else {                                    value = FREE;
        value = BUSY;                       }
    }                                       enable interrupts;
    enable interrupts;                  }
}
```

- `Release` with a waiter **hands the lock over**: `value` stays BUSY.
  - The waiter returns from `sleep()` owning the lock.

> The slide sets `value = FREE` even when it wakes a waiter. A second thread can then take the lock.

> [!NOTE]
>
> **Q. Why do we need to disable interrupts at all?** *(slide question)*
>
> To avoid an interruption **between checking and setting the lock value**.
>
> Otherwise two threads could both think they have the lock.
>
> Unlike the naive lock, the critical section inside `Acquire()` is **very short**.

### 2.5 Re-enabling Interrupts at Sleep

> [!NOTE]
>
> **Q. What about re-enabling interrupts when going to sleep?**
>
> **Before putting thread on the wait queue? After putting thread on the wait queue? After sleep?** *(slide question, Berkeley CS162 Sp26 MT1, Sp24 MT1, Sp23 MT1)*
>
> Start: B holds the lock, A has seen BUSY and has just re-enabled interrupts. Each row is the state before that thread runs.
>
> **Before queueing**: ==**missed wakeup**==
>
> | Runs | `value` (holder) | Wait queue | Asleep | Next |
> |:-:|:-:|:-:|:-:|---|
> | **A** | BUSY (**B**) | | | interrupt |
> | **B** | BUSY (**B**) | | | `Release` finds no thread on the wait queue<br>interrupt |
> | **A** | FREE | | | |
> | **B** | FREE | **A** | **A** | no one will ever wake **A** |
>
> **After queueing**: **missed wakeup**
>
> | Runs | `value` (holder) | Wait queue | Asleep | Next |
> |:-:|:-:|:-:|:-:|---|
> | **A** | BUSY (**B**) | **A** | | interrupt |
> | **B** | BUSY (**B**) | **A** | | `Release` wakes **A** before it sleeps<br>interrupt |
> | **A** | BUSY (**A**) | | | |
> | **B** | BUSY (**A**) | | **A** | no other thread will wake **A** |
>
> **After `sleep()`**: ✅, in the scheduler
>
> - the **next thread** re-enables interrupts
> - a woken thread returns to `Acquire` and re-enables them
>
> ```text
> Thread A                          Thread B
> disable ints
> sleep ─────── context switch ───► sleep return
>                                   enable ints
>                                   …
>                                   disable ints
> sleep return ◄─ context switch ── sleep
> enable ints
> ```
>
> **What if there is no other thread?** UNIX creates an ==**idle thread**== at boot. It never blocks.
>
> **It is possible for this code to be run in user mode.** ❌: disabling interrupts is prohibited in user mode.

### 2.6 Maskable Interrupts

> [!NOTE]
>
> **Q. In IO, why say interrupt handler is maskable to ignore or delay interrupts?** *(review session)*
>
> The OS must **defer interrupts during critical processing**.
>
> - ==**Maskable**== line: the CPU turns it off before a critical instruction sequence.
>   - a request waits until the CPU unmasks the line
> - ==**Non-maskable**== line: can't be turned off.
>   - reserved for urgent events: unrecoverable memory errors

> [!NOTE]
>
> **Q. Which of the following are true about interrupts?**
>
> **A. The x86 hardware saves the values for the user's stack pointer and program counter before jumping to the interrupt handler.**
>
> B. After interrupting a user thread, interrupts create a new kernel thread to run the interrupt handler.
>
> C. Disabling interrupts is guaranteed to implement mutual exclusion.
>
> **D. Lower priority interrupts may be put on hold by a higher priority interrupt.**
>
> E. None of the above. *(Berkeley CS162 Sp26 MT1)*
>
> - A ✅: x86 HW saves the user's SP and PC, then loads the kernel stack
>   - RISC-V: the HW saves the uPC (`sepc`) and the mode, the handler switches stacks
> - B ❌: the handler runs on the interrupted thread's kernel stack, short and non-blocking, then the thread resumes
> - C ❌: interrupts go off on one CPU only: the other cores keep running
> - D ✅: a handler masks interrupts of its priority and lower, and re-enables higher ones

## 3. Lock Implementation #2: Atomic Read-Modify-Write

- Problems with disabling interrupts:
  1. **can't give the lock implementation to users**: privileged
  2. **doesn't work well on a multiprocessor**: interrupts go off on one CPU only
- Alternative: ==**atomic read-modify-write**== instructions (**atomic instruction sequences**).
  - read a value and write a new value **atomically**
  - **hardware** implements this, on multiprocessors with the **cache coherence** protocol
  - unlike disabling interrupts, works on uniprocessors and multiprocessors

### 3.1 test&set, swap, compare&swap

```c
test&set(&address) {
    result = M[address];               // return result from "address"
    M[address] = 1;                    // and set value at "address" to 1
    return result;
}

swap(&address, register) {
    temp = M[address];                 // swap register's value
    M[address] = register;             // to value at "address"
    register = temp;
}

compare&swap(&address, reg1, reg2) {
    if (reg1 == M[address]) {          // if memory still == reg1,
        M[address] = reg2;             // then put reg2 => memory
        return success;
    } else {                           // otherwise do not change memory
        return failure;
    }
}
```

> [!NOTE]
>
> **Q. Why does an atomic swap exchange a register with a memory word, and not two registers?** *(Stanford CS140 W00)*
>
> - Each thread has **its own registers**: a swap between two is invisible to others.
> - A memory word is **shared**.

> [!NOTE]
>
> **Q. Explain what it means for these operations to be atomic.** *(Berkeley CS162 Sp26 MT1)*
>
> All their steps happen as one unit, or none: no other operation interleaves with them. HW provides them (RISC-V: `amoswap.w`, an `lr.w`/`sc.w` loop).
>
> **Why is this behavior desirable enough that all modern processors after MIPS have some variation of the above operations? Please answer in 3 sentences or less.**
>
> They give synchronization at user level, on any number of cores. Without them:
>
> - loads and stores only (MIPS): Too Much Milk's solution #3, complex, asymmetric, busy-waiting
> - disabling interrupts: privileged, and one CPU only

### 3.2 compare&swap for Queues

```c
add_to_queue(&object) {
    do {                               // repeat until no conflict
        r1 = M[root];                  // get ptr to current head
        M[object] = r1;                // save link in new object
    } until (compare&swap(&root, r1, object));
}
```

```text
before:  root ──► A ──► B ──► …
after:   root ──► object ──► A ──► B ──► …      only if root still holds A
```

> [!NOTE]
>
> **Q. Fill in the blanks, to construct a lock-free implementation of a singly-linked list "push" operation.**
>
> **Hint: We need to retry if someone changes the root point out from under us.** *(Berkeley CS162 Sp24 MT1)*
>
> ```c
>     void push(node_t **rootp, node_t *newnode) {
>         do {
>             node_t *oldfront = *rootp;
>             newnode->next = oldfront;
>         } while (!compare&swap(rootp, oldfront, newnode));   // the blanks
>     }
> ```
>
> `add_to_queue`, renamed: `newnode` goes in only if `*rootp` still holds `oldfront`, else retry.

### 3.3 Spin Lock with test&set

- ==**Spin lock**==: a simple lock whose waiter **busy-waits** (spins in a loop).

```c
int mylock = 0;    // a memory location in userspace, 0 means "unlocked"

acquire(int *thelock) {
    while (test&set(thelock));         // atomic operation!
}

release(int *thelock) {
    *thelock = 0;                      // atomic operation!
}
```

- How it works:
  1. lock free: test&set reads 0, sets 1, returns 0 → the `while` exits
  2. lock busy: test&set reads 1, sets 1 (no change), returns 1 → the loop continues
  3. `release` sets 0 → someone else can get the lock
- ➕
  - the machine can receive **interrupts**
  - **user code** can use it, with no entry into the kernel
  - works on a **multiprocessor**
- ➖
  - **busy-waiting**: the thread consumes cycles waiting
  - takes cycles from the **thread holding the lock**: no one wins
  - multiprocessor: every test&set is a **write** → the value **ping-pongs** between caches
    - uses lots of network bandwidth
  - **no bounded waiting**: whichever test&set comes first wins, a waiter can lose every time
- **Homework/exam solutions should avoid busy-waiting!**

> [!NOTE]
>
> **Q. On a multiprocessor, can it make sense for a spin lock to also disable interrupts during its critical section?** *(Stanford CS140 F02)*
>
> ✅: if a handler takes the same lock:
>
> 1. a thread on CPU 0 holds the lock, an interrupt arrives on CPU 0
> 2. the handler spins on the lock
> 3. the holder can't run until the handler returns → CPU 0 spins forever

> [!NOTE]
>
> **Q. Write each of these with `compare&swap(addr, expected, new)`, which returns success or failure.** *(Berkeley CS162 Fa26 MT1, Sp26 MT1, Sp24 MT1)*
>
> **(a) A spin `acquire` with one `while` loop.**
>
> ```c
>     acquire(int *thelock) {
>         while (!compare&swap(thelock, 0, 1));
>     }
> ```
>
> **(b) `atomic_incr(addr)`: add 1 to `*addr`, safely for several threads.**
>
> ```c
>     atomic_incr(int *addr) {
>         int old;
>         do { old = *addr; } while (!compare&swap(addr, old, old + 1));
>     }
> ```
>
> **(c) `fetch_and_add(addr, amt)`: add `amt` to `*addr` and return the old value.**
>
> ```c
>     fetch_and_add(int *addr, int amt) {
>         int old;
>         do { old = *addr; } while (!compare&swap(addr, old, old + amt));
>         return old;
>     }
> ```
>
> **(d) Spinlocks waste cycles busy-waiting, but in one case they beat blocking locks. When is that? Why can the spin lock of (a) be even better there than one built on test&set?**
>
> - **When**: a **multiprocessor** with fewer active threads than cores
>   - the waiter sees the release at once, with no sleep and wakeup
> - **Why (a)**: a failed compare&swap **writes nothing**, every test&set writes → less cache traffic

### 3.4 Busy-Waiting Only on a Guard

```c
int guard = 0;          // Global Variable!
int mylock = FREE;

acquire(int *thelock) {                      release(int *thelock) {
    // short busy-wait time                      // short busy-wait time
    while (test&set(&guard));                    while (test&set(&guard));
    if (*thelock == BUSY) {                      if (anyone on wait queue) {
        put thread on wait queue;                    take thread off wait queue;
        go to sleep() & guard = 0;                   place on ready queue;
        // guard == 0 on wakeup!                 } else {
    } else {                                         *thelock = FREE;
        *thelock = BUSY;                         }
        guard = 0;                               guard = 0;
    }                                        }
}
```

- Idea: **only busy-wait to atomically check the lock value**.
- `go to sleep() & guard = 0` must be **atomic**:
  - `guard` released before the sleep → **missed wakeup**
  - sleeping with `guard` held → every other thread spins on it

### 3.5 Linux futex

```c
int futex(int *uaddr, int futex_op, int val, const struct timespec *timeout);
```

- ==**futex**== (fast userspace mutex): an **interface to the kernel `sleep()`**.
  - threads put themselves to sleep **conditionally**
  - `uaddr`: points to a 32-bit value in user space
  - `FUTEX_WAIT`: if `*uaddr == val`, sleep till `FUTEX_WAKE`
    - **atomic** check in the kernel → no missed wakeup
  - `FUTEX_WAKE`: wake up **at most `val`** waiting threads
  - `timeout`: ptr to a `timespec` that bounds the wait
- Not exposed in libc: **used within the implementation of pthreads**.
- Can implement locks, semaphores, monitors, etc.

```c
int mylock = FREE;

acquire(int *thelock) {
    while (test&set(thelock)) {
        futex(thelock, FUTEX_WAIT, 1);     // sleep only if *thelock is still 1
    }
}

release(int *thelock) {
    *thelock = 0;                          // unlock
    futex(thelock, FUTEX_WAKE, 1);         // wake up one waiter, if any
}
```

- ➕
  - **no busy-waiting**: a waiter sleeps
  - **no kernel overhead to acquire** a free lock
- ➖
  - **every unlock calls the kernel**, even if no one waits

> [!NOTE]
>
> **Q. The T&S + futex lock, improved.** *(Berkeley CS162 Sp26 MT1, Sp24 MT1, Sp23 MT1)*
>
> **(a) Why does that lock not busy-wait, despite the `while` loop in `acquire`?**
>
> Each pass sleeps in `futex`.
>
> **(b) When is it suboptimal?**
>
> When the lock is mostly uncontended: every `release` still enters the kernel.
>
> **(c) A better lock has 3 states, `UNLOCKED`, `LOCKED` and `CONTESTED`. What does each one mean, and what does the third buy?**
>
> - `UNLOCKED`: no thread holds the lock
> - `LOCKED`: one thread holds it, **no sleeper to wake**
> - `CONTESTED`: one thread holds it, **a thread may sleep**
>
> → `release` enters the kernel only from `CONTESTED`
>
> **(d) Fill in `acquire` and `release`, where `swap(addr, new)` returns the old value.**
>
> ```c
> acquire(int *thelock) {
>     if (compare&swap(thelock, UNLOCKED, LOCKED))    // free: no syscall
>         return;
>     while (swap(thelock, CONTESTED) != UNLOCKED)
>         futex(thelock, FUTEX_WAIT, CONTESTED);
> }
>
> release(int *thelock) {
>     if (swap(thelock, UNLOCKED) == CONTESTED)
>         futex(thelock, FUTEX_WAKE, 1);
> }
> ```
>
> One run. Each row is the state before that thread runs:
>
> | Runs | `*thelock` | Holder | Asleep | Next |
> |---|:-:|:-:|:-:|---|
> | **A** `acquire` | `UNLOCKED` | | | `compare&swap` ✅<br>no syscall |
> | **A** `release` | `LOCKED` | **A** | | `swap` returns `LOCKED`<br>no syscall |
> | **A** `acquire`<br>**B** `acquire` | `UNLOCKED` | | | **A**: `compare&swap` ✅<br>**B**: `compare&swap` ❌<br>**B**: `swap` returns `LOCKED`<br>**B**: `FUTEX_WAIT` |
> | **A** `release` | `CONTESTED` | **A** | **B** | `swap` returns `CONTESTED`<br>`FUTEX_WAKE` |
> | **B** `while` loop | `UNLOCKED` | | | `swap` returns `UNLOCKED` |
> | **B** `release` | `CONTESTED` | **B** | | `swap` returns `CONTESTED`<br>`FUTEX_WAKE`: no one to wake |

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp15 MT1, Sp20 MT1, Sp23 MT1, Sp24 MT1, Sp26 MT1, Fa20 MT1, Fa26 MT1, Su20 Quiz2, Wisconsin CS537 F15)*
>
> **Some situations require disabling interrupts, whatever other primitives exist.** ✅: e.g. the context-switch code.
>
> **With interrupts disabled, another thread can run only after the current one exits.** ❌: internal events still switch threads: I/O, `sleep`, yield.
>
> **test&set is 2 independent steps, read the value and write 1. The loop around it guards against threads interleaving those steps.** ❌: one atomic step. The loop waits for the lock.
>
> **Spin locks always perform worse than blocking locks.** ❌: a short wait costs less than a sleep and a wakeup.
>
> **A lock that only ever runs on one CPU should always block, never spin.** ✅: the holder must get the CPU.
>
> **When a thread returns from `futex` with `FUTEX_WAIT`, the condition it slept on is guaranteed to hold.** ❌: others can run first. Recheck in a loop.
>
> **A successful `pthread_mutex_lock` always makes a syscall.** ❌: a free lock is taken in user space.
>
> **A user-level application can build lock `acquire()` and `release()` from the pthread library's interrupt enable and disable functions.** ❌: user code can never disable interrupts, and pthreads has no such functions.

> [!NOTE]
>
> **Q. A queue-lock version of `acquire()` and `release()` has the following properties:** *(Berkeley CS162 Sp26 MT1)*
>
> 1. **Threads will be granted access to the lock in FIFO order, based on the time that they enter `acquire()`. The order of threads entering simultaneously will be undefined.**
> 2. **Threads that are waiting on the lock will be put to sleep (not spinning). So, there should be no spin waiting at all in this problem!**
>
> **The queue lock is built without calling `malloc()` or `free()`, but rather using stack-allocated local structures that are automatically released when a procedure exits. The head of the FIFO queue is attached to the "anchor" element, and items are added to the tail.**
>
> - **`CAS(&addr, expr1, expr2)`: if `M[addr] == expr1`, stores `expr2` and returns true, else returns false**
> - **`SWAP(&addr, expr)`: stores `expr`, returns the old `M[addr]`**
>
> ```c
>     typedef enum { UNLOCKED, LOCKED } LockState;   // Possible lock states
>
>     typedef struct QueueLock {       // Every lock has one of these
>         LockEntry *tail;
>         LockEntry anchor;
>         LockState lockvar;
>     } QueueLock;
>
>     typedef struct LockEntry {       // Every linked thread has one while it is waiting
>         LockEntry *next;
>         int waitlock;
>         int waitnext;
>     } LockEntry;
>
>     QueueLock ourLock;               // This is our actual queue
> ```
>
> **Ignoring concurrency for a moment, the routines look like this. The acquire version spins on its own local `waitlock` entry, so any shared memory traffic generated by it will not interfere with the spinning of any other threads:**
>
> ```c
>     void acquire(QueueLock *myLock) {
>     1:  LockEntry mylink = {};               // Stack allocated queue link
>         // Get our position in line by enqueuing us at the end of the list
>     2:  LockEntry *oldtail = myLock->tail;
>     3:  myLock->tail = &mylink;
>     4:  oldtail->next = &mylink;
>         // Wait for lock to become free
>     5:  if (myLock->anchor.next != &mylink || myLock->lockvar == LOCKED) {
>     6:      while (!mylink.waitlock);
>     7:  }
>     8:  myLock->lockvar = LOCKED;
>         // Dequeue ourself from the queue. We know we are at head of queue
>     9:  if (myLock->tail == &mylink) {
>     10:     myLock->tail = &(myLock->anchor);
>     11:     myLock->anchor.next = NULL;
>     12:     return;
>     13: }
>     14: myLock->anchor.next = mylink.next;
>     15: return;
>     }
>
>     // Release: either give to next thread in line, or release lock
>     void release(QueueLock *myLock) {
>     17: if (myLock->tail != &(myLock->anchor)) {
>     18:     myLock->anchor.next->waitlock = 1;   // Wake up the thread
>     19: } else {
>     20:     myLock->lockvar = UNLOCKED;
>     21: }
>     }
> ```
>
> **(d) Fill out the following lines to complete the initialization for the queue. Remember: you are trying to initialize this queue as empty. Hint: a structure element of type `struct foo` can be initialized to all zero with `foo = {};`**
>
> ```c
>     void LockInit(QueueLock *myLock) {
>         myLock->tail = &(myLock->anchor);    // empty: the tail is the anchor
>         myLock->anchor = {};                 // anchor.next = NULL
>         myLock->lockvar = UNLOCKED;
>     }
> ```
>
> **(e) Draw a picture of the structure of the queue after 2 items are linked into it. Use a box for each `LockEntry` item, and arrows for pointers.**
>
> ```text
> ┌─ ourLock ──────────┐
> │ tail ──────────────┼─────────────────────────────────────┐
> │ lockvar: LOCKED    │                                     ▼
> │ ┌─ anchor ───────┐ │   ┌─ mylink ───────┐   ┌─ mylink ───────┐
> │ │ next ──────────┼─┼──►│ next ──────────┼──►│ next ──────────┼──► NULL
> │ │ waitlock: 0    │ │   │ waitlock: 0    │   │ waitlock: 0    │
> │ │ waitnext: 0    │ │   │ waitnext: 0    │   │ waitnext: 0    │
> │ └────────────────┘ │   └────────────────┘   └────────────────┘
> └────────────────────┘
> ```
>
> **(f) For each of the following potential context switch points, state whether or not a context switch at that point could cause incorrect behavior. List the potential issues with switching at that point. (Each point may have multiple issues.) Choose from: No Problem, Bad Enqueue, Bad Dequeue, Bad Release. Explain your choice. Points 1–3 lie right after lines 1–3.**
>
> | Switch after | Issue | Why |
> |---|---|---|
> | line 1 | No Problem | no shared state changed yet |
> | line 2 | **Bad Enqueue** | another thread can move `tail` before line 3<br>→ we link to a stale tail |
> | line 3 | **Bad Dequeue**<br>**Bad Release** | we are the tail, but the entry before us doesn't point at us:<br>its owner's line 14 copies NULL<br>line 18 follows `anchor.next` = NULL |
>
> **(g) Make sure that every `acquire()` operation properly enqueues the threads on the FIFO queue, thereby choosing the final order of lock acquisition regardless of the concurrency of the operations (properly serialized). Rewrite lines 1–4 to guarantee proper serialization. Hint: you will use a do/while loop with CAS.**
>
> ```c
>     LockEntry mylink = {};                                 // 1
>     LockEntry *oldtail;                                    // outside the do: the while uses it
>     do {                                                   // A
>         oldtail = myLock->tail;                            // B
>     } while (!CAS(&(myLock->tail), oldtail, &mylink));     // C: retry if tail moved
>     oldtail->next = &mylink;                               // D
> ```
>
> **(h) Why is the dequeue code at lines 9–13 problematic when concurrent threads are trying to `acquire()` the queue lock? Explain the problem and produce an alternative solution that replaces lines 9–13, with TWO semicolons. Hint: make sure to think about concurrent switch points with new `acquire()` requests.**
>
> Things can change after line 9 decides we are last on the queue:
>
> - switch between lines 9 and 10: a new entry enqueues behind us → line 10 deletes it
> - switch between lines 10 and 11: a new entry links to the anchor → line 11 destroys that link
>
> ```c
>     myLock->anchor.next = NULL;                              // E: line 14 fixes it if needed
>     if (CAS(&(myLock->tail), &mylink, &(myLock->anchor)))    // F: still last → queue empty
>         return;                                              // G
> ```
>
> **(i) The `acquire()` code busywaits threads waiting for the lock. Identify the line responsible for busywaiting, and fix the code to remove busywaiting. Hint: be careful because there is a race condition in `release()` as well.**
>
> Line **6**, now sleeping:
>
> ```c
>     while (!mylink.waitlock) futex(&mylink.waitlock, FUTEX_WAIT, 0);    // I
> ```
>
> `release()`'s race: `tail` can point at a newcomer between its lines C and D → `anchor.next` is still NULL at line 18.
>
> ```c
>     void release(QueueLock *myLock) {
>         LockEntry *head = myLock->anchor.next;
>         if (myLock->tail != &(myLock->anchor) && head) {   // a linked waiter: hand it the lock
>             head->waitlock = 1;
>             futex(&head->waitlock, FUTEX_WAKE, 1);
>         } else {
>             myLock->lockvar = UNLOCKED;   // an unlinked newcomer finds it free at line 5
>         }
>     }
> ```
>
> The paper skips the wake when `anchor.next` is NULL: `lockvar` stays LOCKED, and the newcomer sleeps forever.
>
> **(j) The code in lines 14–15 is problematic when concurrent threads are trying to `acquire()` the queue lock. Explain what the problem is and how you need to fix it from a high level. Hint: think about premature freeing of objects on the stack. Your fix will likely involve waiting (notice unused element in `LockEntry`).**
>
> - line 15 frees `mylink` with the stack frame
> - F's CAS failed → a new entry is being linked behind us: its line D may still write `mylink.next`
>
> → wait until `mylink.next != NULL`, signalled through `waitnext`
>
> **(k) Combine everything you have learned to make working code for `acquire()`.**
>
> ```c
>     void acquire(QueueLock *myLock) {
>         LockEntry mylink = {};                                 // 1
>         LockEntry *oldtail;
>         do {                                                   // A–D
>             oldtail = myLock->tail;
>         } while (!CAS(&(myLock->tail), oldtail, &mylink));
>         oldtail->next = &mylink;
>         if (SWAP(&oldtail->waitnext, 2) == 1)                  // 2: linked, 1: its owner sleeps
>             futex(&oldtail->waitnext, FUTEX_WAKE, 1);
>         if (myLock->anchor.next != &mylink || myLock->lockvar == LOCKED) {    // 5
>             while (!mylink.waitlock) futex(&mylink.waitlock, FUTEX_WAIT, 0);  // I
>         }
>         myLock->lockvar = LOCKED;                              // 8
>         myLock->anchor.next = NULL;                            // E–G
>         if (CAS(&(myLock->tail), &mylink, &(myLock->anchor)))
>             return;
>         if (SWAP(&mylink.waitnext, 1) == 0)                    // 0: not linked yet → sleep
>             while (mylink.waitnext == 1) futex(&mylink.waitnext, FUTEX_WAIT, 1);
>         myLock->anchor.next = mylink.next;                     // 14–15
>     }
> ```
>
> - each side's SWAP is one atomic step → no lost wakeup, and no write to `mylink` after we may return
> - the paper's `if (mylink->next) { waitnext = 1; FUTEX_WAIT with 0 }` tests the wrong case and never sleeps ($1 \ne 0$) → line 14 can copy NULL
> - a plain flag with `if (oldtail->waitnext)` loses a wake that lands between our test of `next` and our `futex`
>
> Still, a newcomer that checks line 5 between `release()`'s test and line 20 sleeps on LOCKED, then the lock goes UNLOCKED: `release()` reads the queue and writes `lockvar` in 2 steps.

## 4. Higher-Level Synchronization Primitives

| Layer | Primitives |
|---|---|
| Higher-level API | locks, semaphores, monitors, send/receive |
| Hardware | load/store, disable ints, test&set, compare&swap |

- Everything is **painful** if the only atomic primitives are load and store.
- Need primitives **useful at user level**.
- Goal: **as high-level a primitive as possible** for threads that share memory.

## 5. Producer–Consumer with a Bounded Buffer

> [!NOTE]
>
> **Q. What is the producer-consumer problem?** *(review list)*
>
> ==**Producer–consumer problem**==: producers put things into a **shared buffer**, consumers take them out.
>
> - ==**Unbounded buffer**==: no size limit. Only a consumer may wait.
> - ==**Bounded buffer**==: **fixed size**. The two sides needn't work in **lockstep**.
>
> A bounded buffer needs:
>
> 1. **mutual exclusion** on the buffer
> 2. the producer **waits if full**
> 3. the consumer **waits if empty**
>
> Examples: `cc1 | as` under `gcc -pipe`, a coke machine.

### 5.1 Circular Buffer

```c
typedef struct buf {
    int write_index;
    int read_index;
    <type> *entries[BUFSIZE];
} buf_t;
```

- Insert: write & bump the write index (**enqueue**).
- Remove: read & bump the read index (**dequeue**).
- Indices wrap: `index = (index + 1) % BUFSIZE`.

> [!NOTE]
>
> **Q. How to tell if full (on insert) or empty (on remove)? And what do you do if it is? What needs to be atomic?** *(slide question)*
>
> **Full or empty**: `read_index == write_index` means **empty or full**. Tell them apart by:
>
> 1. a `count`: empty at 0, full at `BUFSIZE`
> 2. or one unused slot: full when `(write_index + 1) % BUFSIZE == read_index`
>
> **If it is, wait**: a producer until a consumer removes, a consumer until a producer inserts.
>
> **Atomic**: the check with the update.
>
> Two producers that see the last free slot would write the same entry.

### 5.2 A Lock Alone Is Not Enough

First cut, the consumer the same with `buffer empty`:

```c
Mutex buf_lock = <initially unlocked>

Producer(item) {
    acquire(&buf_lock);
    while (buffer full) {};  // Wait for a free slot
    enqueue(item);
    release(&buf_lock);
}
```

> [!NOTE]
>
> **Q. Will we ever come out of the wait loop?** *(slide question)*
>
> ❌: the producer spins **holding `buf_lock`** → consumers block in `acquire` → no item is removed.
>
> ==**Deadlock**==: threads wait indefinitely for an event only one of the waiting threads can cause.

Second cut, with a new wait loop:

```c
while (buffer full) { release(&buf_lock); acquire(&buf_lock); }
```

> [!NOTE]
>
> **Q. What happens when one is waiting for the other? Multiple cores? Single core?** *(slide question)*
>
> **Correct, but busy-waiting.** The other thread gets the lock in a gap.
>
> - **Multiple cores**: the other thread runs in parallel, the waiter burns a core.
> - **Single core**: the other thread can't run until the waiter is preempted.

## 6. Semaphores

- ==**Semaphore**==: a **generalized lock** with a **non-negative integer value**:
  1. set the value when you initialize it
  2. ==**Down()**== or ==**P()**==: **atomically** waits for a positive value, then decrements it by 1
  3. ==**Up()**== or ==**V()**==: **atomically** increments the value by 1, waking up a waiting P, if any
- Like integers, except:
  1. **no negative values**
  2. only P and V: **can't read or write the value**, except initially
  3. operations must be **atomic**:
     - two P's together can't decrement the value below zero
     - a thread going to sleep in P won't miss a wakeup from V
- POSIX: `sem_init(&s, 0, value)`, `sem_wait(&s)`, `sem_post(&s)`, `sem_destroy(&s)`.

> [!NOTE]
>
> **Q. How to use `<semaphore.h>` to implement inter-process semaphores?** *(CSCI3150 tutorial)*
>
> Processes have separate address spaces → one process can't reach a `sem_t` in another's memory.
>
> | | ==**Named semaphore**== | ==**Unnamed semaphore**== |
> |---|---|---|
> | Create | `sem_open("/mysem", O_CREAT, 0644, 1)` | `sem_init(&s, 1, 1)` |
> | Other processes reach it | by name: `sem_open("/mysem", 0)` | `s` must sit in **shared memory** |
> | Arguments | name: starts with `/`<br>`O_CREAT`: create it if missing<br>`0644`: permission bits, as for a file<br>value: used only when `O_CREAT` creates it | `pshared`: nonzero → processes, 0 → threads of one process<br>value: the initial value |
> | Remove | `sem_close(sem)`<br>`sem_unlink("/mysem")` | `sem_destroy(&s)` |

> [!NOTE]
>
> **Q. Example: Named Semaphore. We can use `./a & ./b` to run a and b concurrently.**
>
> ```c
>     // a.c: b.c is the same with sem_open("/mysem", 0) and "Process B"
>     sem_t *sem = sem_open("/mysem", O_CREAT, 0644, 1);   // Create a semaphore
>     sem_wait(sem);
>     printf("Process A enters the critical section.\n");
>     sleep(5);
>     printf("Process A leaves the critical section.\n");
>     sem_post(sem);
>     sem_close(sem);
> ```
>
> **But what if we change the initial value of the semaphore to 2? We want both process A and B to enter the critical section.**
>
> **Why didn't our changes take effect?** *(CSCI3150 tutorial)*
>
> Still one at a time:
>
> ```bash
> $ ./a & ./b                                    # a.c recompiled with 2
> Process A enters the critical section.
> Process A leaves the critical section.         # 5 s later
> Process B enters the critical section.         # B waited for A
> Process B leaves the critical section.         # 5 s later
> $ ls /dev/shm
> sem.mysem
> ```
>
> 1. the named semaphore **outlives** the processes: it stays in `/dev/shm` until `sem_unlink` or shutdown
> 2. `sem_open` with `O_CREAT` opens the **existing** `/mysem` and **ignores** the value 2 → it still holds 1
>
> Fix: `sem_unlink("/mysem");` after `sem_close(sem);` in `a.c`.
>
> - 1st run: still the old semaphore, removed at the end
> - from the 2nd run: a new `/mysem` with 2 → A and B are inside at once

### 6.1 Two Uses of Semaphores

- **Mutual exclusion** (initial value = **1**): a ==**binary semaphore**== or "mutex", used like a lock.

```c
semaP(&mysem);
// critical section goes here
semaV(&mysem);
```

- **Scheduling constraints** (initial value = **0**): thread 1 waits for a signal from thread 2.
  - thread 2 **schedules** thread 1 when a given **event** occurs
  - e.g. ThreadJoin must wait for a thread to terminate

```c
// initial value of semaphore = 0
ThreadJoin {
    semaP(&mysem);
}

ThreadFinish {
    semaV(&mysem);
}
```

- Either order works: a V that comes first raises the value to 1, and P passes at once.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp23 MT1, Sp24 MT1, Waterloo CS350 W19)*
>
> **A semaphore at 1 always behaves exactly like a lock that only its holder can release.** ❌: a V with no P raises it to 2. Two threads enter.
>
> **A lock can replace a binary semaphore anywhere.** ❌: P and V can come in either order, from different threads.
>
> **The definition of P rules out busy-waiting.** ❌: a spinning P is correct, though wasteful.
>
> **A semaphore can be initialized to any 32-bit value, $\boldsymbol{-2^{31}}$ to $\boldsymbol{2^{31} - 1}$.** ❌: its value is never negative.
>
> **With a thread asleep on a semaphore, V wakes one sleeper instead of incrementing the value.** ✅ or ❌, by implementation:
>
> - ✅: V hands its unit straight to the woken P → the value never shows it
> - ❌: V increments, then the woken thread competes to decrement it
>
> **Semaphores can't be used for locking.** ❌: at 1, P is `acquire` and V is `release`, if only the holder calls V.
>
> **The pure semaphore interface doesn't allow querying the current value.** ✅: only P and V. A value read could be stale at once.

> [!NOTE]
>
> **Q. There are 5 operations, denoted as A, B, C, D, and E.**
>
> **Operation C must be executed after operations A and B are completed. Operation E must be executed after operations C and D are completed.**
>
> **Please use the `wait()` and `signal()` operations of semaphores to describe the synchronization relationships between these operations and explain the semaphores used and their initial values.**
>
> **You can write pseudo code, and use `finish_X()` to represent the instructions of operation X without the semaphore.** *(CSCI3150 Sp23 midterm)*
>
> One semaphore per arrow, at 0: A → C, B → C, C → E, D → E.
>
> ```c
> semaphore s_ac = 0, s_bc = 0, s_ce = 0, s_de = 0;
>
> A() { finish_A(); signal(&s_ac); }
> B() { finish_B(); signal(&s_bc); }
> D() { finish_D(); signal(&s_de); }
> C() { wait(&s_ac); wait(&s_bc); finish_C(); signal(&s_ce); }
> E() { wait(&s_ce); wait(&s_de); finish_E(); }
> ```
>
> One run. Each row is the state before that thread runs:
>
> | Runs | `s_ac` | `s_bc` | `s_ce` | `s_de` | Asleep | Next |
> |:-:|:-:|:-:|:-:|:-:|---|---|
> | **A** | 0 | 0 | 0 | 0 | | |
> | **C**<br>**E** | 1 | 0 | 0 | 0 | | |
> | **D** | 0 | 0 | 0 | 0 | **C** on `s_bc`<br>**E** on `s_ce` | |
> | **B** | 0 | 0 | 0 | 1 | **C** on `s_bc`<br>**E** on `s_ce` | `signal(&s_bc)` wakes **C**: its `wait` completes |
> | **C** | 0 | 0 | 0 | 1 | **E** on `s_ce` | `signal(&s_ce)` wakes **E**: its `wait` completes |
> | **E** | 0 | 0 | 0 | 1 | | |

### 6.2 Bounded Buffer with Semaphores

- Rule of thumb: **a separate semaphore for each constraint**:
  1. `full_slots` (`full_buffers`): **scheduling constraint**, the consumer waits if none full
  2. `empty_slots` (`empty_buffers`): **scheduling constraint**, the producer waits if all full
  3. `mutex`: **mutual exclusion**, one thread on the queue at a time

```c
Semaphore full_slots = 0;           // Initially, no coke
Semaphore empty_slots = buf_size;   // Initially, num empty slots
Semaphore mutex = 1;                // No one using machine

Producer(item) {
    semaP(&empty_slots);            // Wait until space
    semaP(&mutex);                  // Wait until machine free
    enqueue(item);
    semaV(&mutex);
    semaV(&full_slots);             // Tell consumers there is more coke
}

Consumer() {
    semaP(&full_slots);             // Check if there's a coke
    semaP(&mutex);                  // Wait until machine free
    item = dequeue();
    semaV(&mutex);
    semaV(&empty_slots);            // Tell producer need more
    return item;
}
```

> [!NOTE]
>
> **Q. Discussion about solution: Why asymmetry?**
>
> **Producer does: `semaP(&empty_buffer)`, `semaV(&full_buffer)`.**
>
> **Consumer does: `semaP(&full_buffer)`, `semaV(&empty_buffer)`.** *(slide question)*
>
> Each side waits for what it uses up and signals what it creates:
>
> - producer: uses an empty slot, creates a full one
> - consumer: uses a full slot, creates an empty one
>
> **Does order matter? What if we decrement `mutex` before `full`/`empty_buffer`?**
>
> **Order of P's** ✅: `P(mutex)` first deadlocks on a full buffer. Each row is the state before that thread runs:
>
> | Runs | `mutex` (holder) | `empty_slots` | `full_slots` | Asleep | Next |
> |:-:|:-:|:-:|:-:|---|---|
> | **producer** | 1 | 0 | `buf_size` | | |
> | **consumer** | 0 (**producer**) | 0 | `buf_size` | **producer** on `empty_slots` | |
> | no one | 0 (**producer**) | 0 | `buf_size` | **producer** on `empty_slots`<br>**consumer** on `mutex` | no slot is ever freed |
>
> **Order of V's** ❌: V never blocks.

> [!NOTE]
>
> **Q. If head equals tail, is the queue empty?** *(Project 1 tutorial)*
>
> ❌: it may be **full**. `count` tells them apart.
>
> **If two producers each have a slot permit, can they skip the mutex?**
>
> ❌: they would read the same `tail` and write the same slot.

> [!NOTE]
>
> **Q. Part 2: Bounded Buffer (Producer-Consumer).**
>
> **Conference snacks are managed using a bounded buffer for pickup and real-time inventory monitoring:**
>
> - **Producers (Cooks) prepare food trays and place them into the queue in First-In-First-Out (FIFO) order;**
> - **Consumers (Attendees) take food trays from the queue, enjoy them, and free the memory;**
> - **Floor Monitors (Supervisors) safely query the current number of trays on the buffet table in real time (via `bb_count`).**
>
> **Bounded Buffer: Fixed-size queue (capacity 8) holding food tray pointers.** *(Project 1)*
>
> **1. Complete the `bb_t` Structure (`solution/include/sync_utils.h`). Required fields:**
>
> - **`food_tray_t **buf` (dynamic buffer array to store food tray pointers)**
> - **`int cap` (capacity of the buffer)**
> - **`int head, tail` (circular queue pointers: head for consumers, tail for producers)**
> - **`int count` (current number of food trays in the buffer)**
> - **`sem_t empty` (semaphore counting empty slots, initialized to capacity)**
> - **`sem_t full` (semaphore counting full slots, initialized to 0)**
> - **`pthread_mutex_t m` (mutex to protect updates to head / tail / count).**
>
> ```c
> typedef struct {
>     food_tray_t **buf;
>     int cap;
>     int head, tail;
>     int count;
>     sem_t empty;
>     sem_t full;
>     pthread_mutex_t m;
> } bb_t;
> ```
>
> **2. Implement Bounded Buffer Operations (`solution/src/sync_utils.c`):**
>
> - **`bb_init()` (allocate memory for the buffer array using `calloc(capacity, sizeof(food_tray_t*))`; return 0 on success, `-1` on failure)**
> - **`bb_destroy()`**
> - **`bb_put()` (blocks if the buffer is full)**
> - **`bb_take()` (blocks if the buffer is empty)**
> - **`bb_count()` (returns `-1` if `q == NULL`).**
>
> ```c
> int bb_init(bb_t *q, int capacity) {
>     q->buf = calloc(capacity, sizeof(food_tray_t *));
>     if (q->buf == NULL) return -1;
>     q->cap = capacity;
>     q->head = q->tail = q->count = 0;
>     if (pthread_mutex_init(&q->m, NULL) || sem_init(&q->empty, 0, capacity)
>         || sem_init(&q->full, 0, 0)) {
>         free(q->buf);
>         return -1;
>     }
>     return 0;
> }
>
> void bb_destroy(bb_t *q) {
>     pthread_mutex_destroy(&q->m);
>     sem_destroy(&q->empty);
>     sem_destroy(&q->full);
>     free(q->buf);
> }
>
> void bb_put(bb_t *q, food_tray_t *tray) {
>     sem_wait(&q->empty);
>     pthread_mutex_lock(&q->m);
>     q->buf[q->tail] = tray;
>     q->tail = (q->tail + 1) % q->cap;
>     q->count++;
>     pthread_mutex_unlock(&q->m);
>     sem_post(&q->full);
> }
>
> food_tray_t *bb_take(bb_t *q) {
>     sem_wait(&q->full);
>     pthread_mutex_lock(&q->m);
>     food_tray_t *tray = q->buf[q->head];
>     q->head = (q->head + 1) % q->cap;
>     q->count--;
>     pthread_mutex_unlock(&q->m);
>     sem_post(&q->empty);
>     return tray;
> }
>
> int bb_count(bb_t *q) {
>     if (q == NULL) return -1;
>     pthread_mutex_lock(&q->m);
>     int c = q->count;
>     pthread_mutex_unlock(&q->m);
>     return c;
> }
> ```

> [!NOTE]
>
> **Q. A bounded buffer has size N. Multiple producers call `put(Item)`, and multiple consumers call `get()`.**
>
> **Assume the following semaphore and lock primitives are available:**
>
> - **`wait(s)` and `signal(s)` for semaphores**
> - **`lock(m)` and `unlock(m)` for mutexes**
>
> **You may assume:**
>
> - **semaphore `empty` counts the number of empty slots**
> - **semaphore `full` counts the number of full slots**
> - **mutex `m` protects the shared buffer state**
>
> **The shared data structure is:** *(2026 spring midterm)*
>
> ```c
> Item buf[N];
> int head = 0, tail = 0;
> semaphore empty = N;
> semaphore full = 0;
> mutex m;
> ```
>
> **3.1 Fill in the code for `put(Item)` and `Item get()` using semaphores and a mutex.**
>
> **Your solution must:**
>
> - **correctly block producers when the buffer is full**
> - **correctly block consumers when the buffer is empty**
> - **correctly update `head` and `tail`**
> - **use the synchronization primitives in the correct order**
>
> ```c
> void put(Item x) {
>     wait(empty);
>     lock(m);
>     buf[tail] = x;
>     tail = (tail + 1) % N;
>     unlock(m);
>     signal(full);
> }
>
> Item get() {
>     Item x;
>     wait(full);
>     lock(m);
>     x = buf[head];
>     head = (head + 1) % N;
>     unlock(m);
>     signal(empty);
>     return x;
> }
> ```
>
> **3.2 Suppose a programmer removes the mutex and keeps only `empty` and `full`. Is this correct? Why? if not correct, give a concrete example of what can go wrong.**
>
> ❌: `empty` and `full` only count slots, they don't protect `tail` and `head`.
>
> Example: 2 producers read the same `tail` → both write the same slot → one item is lost.
>
> **3.3 Suppose a programmer swaps the order of `wait(empty)` and `lock(m)` inside `put()`. Will this lead to a problem, and why?**
>
> ✅: deadlock when the buffer is full:
>
> 1. the producer sleeps in `wait(empty)` holding `m`
> 2. consumers block in `lock(m)` → no `signal(empty)`
>
> **3.4 Suppose a programmer writes the following incorrect producer code:**
>
> ```c
> void put(Item x) {
>     wait(empty);
>     buf[tail] = x;
>     tail = (tail + 1) % N;
>     signal(full);
> }
> ```
>
> **Assume there are multiple producers and consumers. Explain what synchronization is missing and give one concrete problem that may occur.**
>
> Missing: `lock(m)` and `unlock(m)` around `buf` and `tail` (mutual exclusion among producers).
>
> Problem: 2 producers write the same slot → one item is lost.

> [!NOTE]
>
> **Q. In your shawarma restaurant, customers must have a seat and then receive service from a waiter before they can begin ordering.**
>
> **When the order is taken, the waiter leaves. When the meal is finished, the customer leaves the seat.**
>
> **This process can be simulated in C syntax (All the necessary header files have already been included).** *(CSCI3150 Sp26 midterm)*
>
> ```c
>     #define NUM_SEATS 6      // Number of available seats
>     #define NUM_WAITERS 4    // Number of available waiters
>     #define NUM_CUSTOMERS 12 // Number of customers
>
>     sem_t seats;    // Semaphore for available seats
>     sem_t waiters;  // Semaphore for available waiters
>
>     void* customer(void* type) {
>         /* TODO 1*/
>         /* TODO 2*/
>
>         order(); // The customer is ordering.
>         /* TODO 3*/
>
>         eat(); // The customer finishes eating.
>         /* TODO 4*/
>
>         pthread_exit(NULL);
>     }
>
>     int main() {
>         pthread_t customers[NUM_CUSTOMERS];
>
>         sem_init(&seats, 0, NUM_SEATS);
>         sem_init(&waiters, 0, NUM_WAITERS);
>
>         for (int i = 0; i < NUM_CUSTOMERS; i++) {
>             pthread_create(&customers[i], NULL, customer, &customer_types[i]);
>         }
>         /* ... */
>     }
> ```
>
> **You are required to fill in the TODOs in the code. Each TODO only need one line of code. Hint – semaphore related POSIX APIs that may be used: `int sem_wait(sem_t *);` `int sem_post(sem_t *);`**
>
> 1. `sem_wait(&seats);`
> 2. `sem_wait(&waiters);`
> 3. `sem_post(&waiters);`
> 4. `sem_post(&seats);`

### 6.3 Semaphores Are Dual Purpose

- Semaphores are a **huge step up** from loads and stores, or even locks.
- Problem: **dual purpose**, used for **both mutual exclusion and scheduling constraints**.
  - e.g. flipping the P's gives deadlock, not obvious → hard to prove correct

> [!NOTE]
>
> **Q. Difference between semaphore and spin lock.** *(review session)*
>
> | | **Spin lock** | **Semaphore** |
> |---|---|---|
> | Value | 0 = free, 1 = busy | a non-negative count |
> | A waiting thread | **busy-waits**, keeps the CPU | **sleeps** on the wait queue |
> | Used for | mutual exclusion | mutual exclusion (1)<br>scheduling constraints (0) |
> | Released by | the holder | any thread |
> | Best for | **very short** waits on a **multiprocessor** | waits of any length |

> [!NOTE]
>
> **Q. Select all true statements about threads in Pintos (choose all that apply):**
>
> **A. An exited thread will free its contents only after a context switch from that thread**
>
> B. When a kernel thread stack overflows, it will allocate more space to dynamically fit extra data.
>
> **C. Semaphores contain an internal queue of threads waiting on the semaphore**
>
> D. A user thread created with the `pthread_create` syscall will share the same kernel thread as its process's main thread
>
> E. None of the above *(Berkeley CS162 Sp26 MT2)*
>
> - A ✅: until the switch it still runs on its own kernel stack
> - B ❌: a kernel stack has a fixed size, under one 4 KB page
> - C ✅: P sleeps on it, V wakes the head
> - D ❌: one-to-one: each user thread has its own kernel thread and kernel stack
> - E ❌: A, C hold

> [!NOTE]
>
> **Q. In Pintos, the code for `thread_unblock()` contains a comment that says "This function does not preempt the running thread".**
>
> **Explain why you should not modify `thread_unblock()` in a way that could cause it to preempt the running thread.** *(Berkeley CS162 Sp26 MT2)*
>
> `thread_unblock()` only makes a blocked thread READY. Its callers assume they keep the CPU after it:
>
> - V (Pintos `sema_up`), with interrupts off: unblocks the head waiter, **then** increments the value
> - preempted in between → the woken P still sees 0, sleeps again → **missed wakeup**
