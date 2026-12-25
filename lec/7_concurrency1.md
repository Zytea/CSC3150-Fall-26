# Lec 7: Concurrency and Its Problems

## Exam Facts

- **Threads**:
  - in Linux: `clone(CLONE_VM | CLONE_FS | CLONE_FILES | CLONE_SIGHAND | CLONE_THREAD, new_stack)`
  - shared: 1) code, 2) static data, 3) heap, 4) FDs
  - per thread: 1) CPU registers, 2) stack
  - `pthread_create` → `ecall` → `kernel_clone()` → new TCB, thread READY
- **Race condition**: the result depends on the order threads access shared data.
  - only shared data races
  - a local is shared once another thread holds its address
  - `counter += 1` = **load, add, store**
  - 2 threads of 1000 increments end anywhere from **2 to 2000**
  - threaded programs must work for **all interleavings**
- **Atomic**: runs to completion, or not at all.
  - ✅ word loads and stores
  - ❌ 1) `i = i + 1`, 2) double-precision FP stores on 32-bit machines, 3) whole-array copies
- **pthreads lock**:
  - `pthread_mutex_t m = PTHREAD_MUTEX_INITIALIZER;`
  - `pthread_mutex_lock(&m)`, `pthread_mutex_unlock(&m)`
- **Too much milk**: 1) never more than one person buys, 2) someone buys if needed

| Solution | 1) | 2) | Problem |
|---|:-:|:-:|---|
| #1 note | ❌ | ✅ | too much milk, occasionally |
| #$1\frac{1}{2}$ note first | ✅ | ❌ | no one ever buys |
| #2 labeled notes | ✅ | ❌ | neither may buy |
| #3 asymmetric notes | ✅ | ✅ | needs sequential consistency<br>complex, asymmetric, busy-waiting |
| #4 lock | ✅ | ✅ | none |

| Question | Method |
|---|---|
| possible values of a shared read | keep each thread's own order<br>try the read in every gap of the other thread's writes |
| fix a race | find the shared data<br>`acquire` before its first access, `release` after the last<br>the same lock in every thread |
| does a notes protocol work? | check 1) and 2)<br>split on what comes first: one thread's note or the other's check |

## 1. Threads

- **Process** = address space + $\ge 1$ threads + resources
- **Thread** = execution context: 1) PC, 2) GPRs, 3) execution flags, 4) stack, 5) memory state
- thread = **concurrency**, address space = **protection**
- A thread is a **virtual CPU**.

### 1.1 Implementing Threads

- Threads of one process:
  - **no protection**: they share an address space and I/O state (FDs)
  - **individual execution**: each has its own CPU registers (PC, GPRs, execution flags) and stack
- One crash kills the **whole process**.

| Record | Holds | Shared |
|---|---|:-:|
| **PCB** | pointers to code, static data, heap, FD table | ✅ |
| **TCB**, one per thread, in the PCB | saved CPU registers (SP → its stack), metadata | ❌ |

> [!NOTE]
>
> **Q. Three threads run `foo`, all with the same heap pointer as argument:**
>
> ```c
>     int global;
>
>     void *foo(void *arg) {
>         printf("%p\n", &foo);      // A
>         printf("%p\n", &global);   // B
>         printf("%p\n", &arg);      // C
>         printf("%p\n", arg);       // D
>         return NULL;
>     }
>
>     int main(void) {
>         void *hmem = malloc(1);
>         for (int i = 0; i < 3; i++) {
>             pthread_t tid;
>             pthread_create(&tid, NULL, foo, hmem);
>         }
>         // joins elided
>     }
> ```
>
> **Which lines print the same address in every thread?** *(Berkeley CS162 Sp26 MT1, Sp21 MT1)*
>
> - **A** ✅: one copy of the code
> - **B** ✅: one copy of each global
> - C ❌: each thread has its own `arg`, on its own stack
> - **D** ✅: the value of `arg`, `hmem` in all three
>
> **A thread that touches another thread's stack always gets a segmentation fault.**
>
> ❌: the stack lies in the shared address space.

### 1.2 Threads in Linux

- **Everything is a thread** (`task_struct`).
- The scheduler only schedules `task_struct`s.
- To fork a process, invoke the `clone(…)` syscall.
- To create a thread, invoke `clone` with these flags and `new_stack`:

| Flag | Shares |
|---|---|
| `CLONE_VM` | address space |
| `CLONE_FS` | file system info |
| `CLONE_FILES` | open files |
| `CLONE_SIGHAND` | signal handlers |
| `CLONE_THREAD` | PID |

- Processes are better viewed as the **containers** in which threads execute.

### 1.3 pthreads

- `pthread_create`: creates a thread that runs `start_routine`.
- `pthread_exit`: terminates the calling thread, returns `value_ptr` to any successful join.
- `pthread_join`: suspends the calling thread until the target thread terminates.
- `pthread_yield`: makes the calling thread yield the CPU to other threads.

> [!NOTE]
>
> **Q. What does this print?** *(slide question)*
>
> ```c
>     void *mythread(void *arg) {
>         printf("%s\n", (char *) arg);
>         return NULL;
>     }
>
>     int main(int argc, char *argv[]) {
>         pthread_t p1, p2;
>         printf("main: begin\n");
>         pthread_create(&p1, NULL, mythread, "A");
>         pthread_create(&p2, NULL, mythread, "B");
>         // join waits for the threads to finish
>         pthread_join(p1, NULL);
>         pthread_join(p2, NULL);
>         printf("main: end\n");
>     }
> ```
>
> - `main: begin` first
> - `A` and `B` in **either order**: the scheduler decides
> - `main: end` last: after both joins

- ==**Fork-join**==: the main thread creates sub-threads, then joins with them, collecting results.

### 1.4 Multithreaded Web Server

```c
// Socket setup code elided...
while (1) {
    // Accept a new client connection, obtaining a new socket
    pthread_t tid;
    int conn_socket = accept(server_socket, NULL, NULL);
    int *arg = (int *) malloc(sizeof(int));   // a fresh heap copy per connection
    *arg = conn_socket;
    pthread_create(&tid, NULL, serve_client, arg);
}
close(server_socket);
```

- **One thread per connection**.

> The slide passes `&arg`: the address of the loop's local, overwritten by the next iteration.

> [!NOTE]
>
> **Q. `main` starts five threads, then joins them in a second loop:**
>
> ```c
>     void *printer(void *arg) {
>         printf("%c", *(char *) arg);
>         return NULL;
>     }
>
>     // in main
>     for (int i = 0; i < 5; i++) {
>         char c = 'a' + i;
>         pthread_create(&p[i], NULL, printer, &c);
>     }
> ```
>
> **Which outputs are possible?** *(Wisconsin CS537 Sp18)*
>
> All threads read **one stack slot**, overwritten by the loop.
>
> T0, …, T4 start once the slot holds `a`, …, `e`, so each reads its own letter or a later one, and prints it any time after.
>
> | Output | T0<br>≥ `a` | T1<br>≥ `b` | T2<br>≥ `c` | T3<br>≥ `d` | T4<br>≥ `e` | Possible? |
> |---|:-:|:-:|:-:|:-:|:-:|---|
> | **`abcde`** | `a` | `b` | `c` | `d` | `e` | ✅: each thread finishes before the next is created |
> | **`edcba`** | `a` | `b` | `c` | `d` | `e` | ✅: each reads its letter, the prints run in reverse |
> | **`cccde`** | `c` | `c` | `c` | `d` | `e` | ✅: the first three read `c` late |
> | **`eeeee`** | `e` | `e` | `e` | `e` | `e` | ✅: no thread reads before the loop ends |
> | `aaaaa` | `a` | `a` ❌ | `a` ❌ | `a` ❌ | `a` ❌ | ❌: only **T0** exists while the slot holds `a` |

### 1.5 Inside pthread_create

| Runs in | Steps |
|---|---|
| **OS library** | do some work like a normal function<br>place the syscall number into `a7`<br>put the args into `a0`–`a5`<br>execute `ecall` |
| **CPU** | switch to kernel mode<br>save the uPC in `sepc`, the cause in `scause`<br>jump to the kernel entry in `stvec` |
| **Kernel** | switch to the kernel stack, save the user registers (the recovery state)<br>use `a7` to index the system call dispatch table<br>invoke `kernel_clone()` (the slide's `do_fork()`)<br>initialize a new TCB, mark the thread READY<br>put the return value into `a0`, add 4 to `sepc`<br>restore the recovery state |
| **CPU** | `sret`: back to user mode, `PC = sepc` |
| **OS library** | get the return value from `a0`<br>do some more work like a normal function |

> [!NOTE]
>
> **Q. True or false:** *(Princeton COS318 F09, UT Austin CS439 Sp13, Berkeley CS162 Fa20 MT1)*
>
> **Without kernel support, one user-level thread that blocks stops every thread of its process.** ✅: the kernel sees one schedulable unit.
>
> **User-level threads can be scheduled preemptively.** ✅: the library uses a periodic timer signal.
>
> **Multithreading needs one kernel-level thread per user-level thread.** ❌: a library can multiplex many on one.

> [!NOTE]
>
> **Q. User-level threads and thread models.** *(Berkeley CS162 Fa15 MT1, Sp26 MT2)*
>
> **(a) Give 2 advantages and 1 disadvantage of a user-level thread package, compared with scheduling threads in the kernel.**
>
> - ➕
>   - very fast switch: no syscall
>   - very cheap creation
> - ➖
>   - one thread that blocks in the kernel puts all to sleep
>
> **(b) One-to-one gives each user thread a user stack and a kernel stack.**
>
> **Many-to-one gives them a user stack each, but one shared kernel stack. What does one-to-one gain?**
>
> Each thread can **run** and **sleep** in the kernel independently.

## 2. Concurrency Problems

### 2.1 The Shared Counter

> [!NOTE]
>
> **Q. What will be the final answer?** *(slide question)*
>
> ```c
>     pthread_t tid[2];
>     int counter = 0;
>
>     void *do_something(void *arg) {
>         for (int i = 0; i < 1000; i++) {
>             counter += 1;
>         }
>         return NULL;
>     }
>
>     int main(void) {
>         pthread_create(&(tid[0]), NULL, &do_something, NULL);
>         pthread_create(&(tid[1]), NULL, &do_something, NULL);
>         pthread_join(tid[0], NULL);
>         pthread_join(tid[1], NULL);
>         printf("Counter %d\n", counter);
>         return 0;
>     }
> ```
>
> ```bash
> $ ./concurrency
> Counter 2000
> $ ./concurrency
> Counter 1937
> $ ./concurrency
> Counter 1899
> ```
>
> **Not determined: anywhere from 2 to 2000.**
>
> - `counter += 1` is three instructions: **load, add, store**
> - protection is at the process level → both threads update one `counter`
> - the interleaving is non-deterministic, e.g. `T1 T1 T1 T2 T2 T2`, `T1 T2 T2 T1 T1 T2`
> - the later store overwrites the other thread's update → increments are lost
>
> `T1 T2 T2 T1 T1 T2`, one increment each. Each row is the state after the step, `r` is a thread's register:
>
> | T1 | T2 | `counter` | T1 `r` | T2 `r` | Next |
> |---|---|:-:|:-:|:-:|---|
> | load | | 0 | 0 | – | |
> | | load | 0 | 0 | 0 | |
> | | add | 0 | 0 | 1 | |
> | add | | 0 | 1 | 1 | |
> | store | | 1 | – | 1 | |
> | | store | **1** | – | – | **T1**'s update lost |
>
> **2000**: no two increments overlap.
>
> **2**:
>
> | T1 | T2 | `counter` | T1 `r` | T2 `r` | Next |
> |---|---|:-:|:-:|:-:|---|
> | load, add | | 0 | 1 | – | |
> | | 999 increments | 999 | 1 | – | |
> | store | | 1 | – | – | **T2**'s 999 lost |
> | | load, add | 1 | – | 2 | |
> | other 999 increments | | 1000 | – | 2 | |
> | | store | **2** | – | – | **T1**'s 999 lost |
>
> **Not below 2**: every store writes ≥ 1, so a thread's 1000th load reads ≥ 1 and its store writes ≥ 2. The last store overall is such a store.

> [!NOTE]
>
> **Q. Two threads run `helper` on one shared struct, with `counter` = 0 and `limit` = 5 at the start:** *(Berkeley CS162 Fa25 MT1)*
>
> ```c
>     void *helper(void *arg) {
>         shared_t *shared = (shared_t *) arg;
>         while (1) {
>             int val = shared->counter;
>             if (val >= shared->limit)
>                 break;
>             shared->counter += 1;
>             printf("incremented!");
>         }
>         return NULL;
>     }
> ```
>
> **(a) At most how many times is `incremented!` printed?**
>
> **20**. Each late T2 store rolls `counter` back, then T1 adds more.
>
> One row per round, left to right. T1 stops before it reads `val` = 5, and each add prints once.
>
> | T2 | T1 | `counter` | T2 holds | T1 printed | T2 printed | Next |
> |---|---|:-:|:-:|:-:|:-:|---|
> | load 0, stop | add 5 | 5 | **`r`** 0 | 5 | 0 | |
> | store 1, load 1, stop | add 4 | 5 | **`r`** 1 | 9 | 1 | |
> | store 2, load 2, stop | add 3 | 5 | **`r`** 2 | 12 | 2 | |
> | store 3, load 3, stop | add 2 | 5 | **`r`** 3 | 14 | 3 | |
> | store 4, read `val` = 4, stop | add 1 | 5 | **`val`** 4 | 15 | 4 | |
> | load 5, store 6 | | 6 | – | 15 | 5 | both read `val` = 6, `break` |
>
> $$
> \underbrace{5 + 4 + 3 + 2 + 1}_{\text{T1}} + \underbrace{5}_{\text{T2}} = 20
> $$
>
> **(b) What is the largest value `counter` can reach?**
>
> **6**: both threads pass the test with `val` = 4, then both add 1.

### 2.2 Race Condition

- ==**Race condition**==: the result depends on the order threads access shared data.
- **Goal**: regulate access to shared data across threads.
- Three "multi" terms:
  1. **multiprocessing** → multiple CPUs
  2. **multiprogramming** → multiple processes in memory
  3. **multithreading** → multiple threads per process
- **Concurrently**: the scheduler runs threads in any order.
  - each to completion, or time-sliced in big or small chunks

## 3. Example: ATM Bank Server

- Goals:
  1. service a set of requests
  2. do so without corrupting the database
  3. don't hand out too much money

```c
BankServer() {
    while (TRUE) {
        receive_request(&op, &acct_id, &amount);
        process_request(op, acct_id, amount);
    }
}

deposit(acctId, amount) {
    acct = get_account(acct_id);   /* may use disk I/O */
    acct->balance += amount;
    store_account(acct);           /* requires disk I/O */
}
```

- Without threads, overlapping I/O with computation on one CPU needs ==**event-driven**== style:

```c
BankServer() {
    while (TRUE) {
        event = wait_for_next_event();
        if (event == ATMRequest)
            start_on_request();
        else if (event == AcctAvail)
            continue_request();
        else if (event == AcctStored)
            finish_request();
    }
}
```

- **Threads** yield overlapped I/O and computation:
  - no "deconstructing" code into non-blocking fragments
  - one thread per request: `START_THREAD(process_request(op, acct_id, amount));`
  - requests proceed to completion, blocking as required
- **But shared state can get corrupted**, e.g. with `acct->balance` = 100, `amount1` = 10, `amount2` = 20:

| Thread 1 | Thread 2 | `acct->balance` | Thread 1 `r1` | Thread 2 `r1` | Next |
|---|---|:-:|:-:|:-:|---|
| `load r1, acct->balance` | | 100 | 100 | – | |
| | `load r1, acct->balance` | 100 | 100 | 100 | |
| | `add r1, amount2` | 100 | 100 | 120 | |
| | `store r1, acct->balance` | 120 | 100 | – | |
| `add r1, amount1` | | 120 | 110 | – | |
| `store r1, acct->balance` | | **110** | – | – | overwrites **Thread 2**'s deposit |

## 4. Atomic Operations

- The problem is at the **lowest level**: individual loads and stores of shared data.
- Most of the time, threads work on separate data → scheduling doesn't matter.

> [!NOTE]
>
> **Q. However, what about (initially, $\boldsymbol{y = 12}$):** *(slide question)*
>
> ```c
> // Thread 1          // Thread 2
> x = 1;               y = 2;
> x = y + 1;           y = y * 2;
> ```
>
> | Thread 2 | $\boldsymbol{y}$ | If Thread 1 reads $\boldsymbol{y}$ now |
> |---|:-:|---|
> | before `y = 2` | 12 | $x = 12 + 1 =$ **13** |
> | `y = 2` | 2 | $x = 2 + 1 =$ **3** |
> | `y = y * 2` | $2 \times 2 = 4$ | $x = 4 + 1 =$ **5** |
>
> **What if two threads are both writing to $\boldsymbol{x}$?**
>
> - the last store wins
> - $x$ holds one whole written value: word stores are atomic

- ==**Atomic operation**==: an operation that **always runs to completion, or not at all**.
  - **indivisible**: it can't be stopped in the middle
  - its state can't be modified by someone else in the middle
  - **fundamental building block**: no atomic operations, no way for threads to work together
- On most machines, **loads and stores of aligned words** are atomic.

  → weird examples with partial writes to ints can't happen

- Many instructions are **not** atomic:
  - double-precision floating-point store on 32-bit machines
  - the VAX and IBM 360 instruction that copies a whole array

> [!NOTE]
>
> **Q. Two threads, A and B, compete with each other.**
>
> **Assume that memory loads and stores are atomic, but incrementing and decrementing are not atomic.**
>
> **What happens?** *(slide question)*
>
> ```c
>     // Thread 1 (A)               // Thread 2 (B)
>     i = 0;                        i = 0;
>     while (i < 10)                while (i > -10)
>         i = i + 1;                    i = i - 1;
>     printf("A wins!");            printf("B wins!");
> ```
>
> **Unpredictable**: it depends on how the loads and stores of `i` interleave.
>
> - either can win: alone, T1 takes `i` from 0 to 10, T2 from 0 to $-10$
> - no one is guaranteed to win: one thread's store can overwrite the other's update
> - nor is it guaranteed to go on forever
>
> No one wins here, `r` is a thread's register:
>
> | T1 | T2 | `i` | T1 `r` | T2 `r` | Next |
> |---|---|:-:|:-:|:-:|---|
> | load | load | 0 | 0 | 0 | |
> | store $0 + 1$ | | 1 | – | 0 | |
> | | store $0 - 1$ | $-1$ | – | – | **T1**'s update lost |
> | load | load | $-1$ | $-1$ | $-1$ | |
> | | store $-1 - 1$ | $-2$ | $-1$ | – | |
> | store $-1 + 1$ | | 0 | – | – | **T2**'s update lost<br>`i` = 0 again: repeats forever |

## 5. Synchronization and Locks

- ==**Synchronization**==: coordination among threads around shared data, using atomic operations.
- ==**Mutual exclusion**==: only one thread does a particular thing at a time.
- ==**Critical section**==: code only one thread can execute at once.
- Locks need to be **allocated and initialized**:

```c
pthread_mutex_t mylock = PTHREAD_MUTEX_INITIALIZER;
// or
pthread_mutex_t mylock;
pthread_mutex_init(&mylock, NULL);
```

- Locks provide two **atomic** operations:
  - `acquire(&mylock)` (`pthread_mutex_lock`): wait until the lock is free, then mark it as busy
  - `release(&mylock)` (`pthread_mutex_unlock`): mark the lock as free
    - only the thread holding the lock calls it

> [!NOTE]
>
> **Q. How would you fix the ATM problem?** *(slide question)*
>
> Identify the **critical section** and add locking:
>
> ```c
>     deposit(acctId, amount) {
>         acquire(&mylock);               // wait if someone else is inside
>         acct = get_account(acct_id);
>         acct->balance += amount;
>         store_account(acct);
>         release(&mylock);               // release someone into the critical section
>     }
> ```
>
> - threads are **serialized** by the lock through the critical section
> - only one thread at a time
> - every thread uses the same lock

> [!NOTE]
>
> **Q. Simple mutex lock implementation (2 threads), `example1.c`:**
>
> ```c
>     int counter = 0;
>     pthread_mutex_t lock;                        // initialized in main
>
>     void *increment(void *arg) {                 // run by 2 threads, joined in main
>         pthread_mutex_lock(&lock);
>         for (int i = 0; i < 1000000; i++) {
>             counter++;
>         }
>         pthread_mutex_unlock(&lock);
>         return NULL;
>     }
> ```
>
> **Compare the run results with `example2.c` which removes lock.** *(CSCI3150 tutorial)*
>
> ```bash
> $ ./example1
> Final value of shared resource counter: 2000000
> $ ./example2
> Final value of shared resource counter: 1138842
> $ ./example2
> Final value of shared resource counter: 1533346
> ```
>
> - `example1.c`: always **2000000**
>   - the whole loop is the critical section → the threads run it **one after the other**
> - `example2.c`: **varies**, anywhere from 2 to 2000000
>   - `counter++` is load, add, store → increments are lost
> - `example3.c`, the same with 10 threads: always **10000000**

> [!NOTE]
>
> **Q. Does this program print `Hello World`?** *(Berkeley CS162 Sp21 MT1)*
>
> ```c
>     void func_name(int special_int) {
>         if (special_int == 1)
>             pthread_exit(NULL);
>     }
>
>     void *run(void *arg) {
>         pthread_mutex_t *mutex_ptr = (pthread_mutex_t *) arg;
>         pthread_mutex_lock(mutex_ptr);
>         func_name(1);
>         pthread_mutex_unlock(mutex_ptr);
>         return NULL;
>     }
>
>     int main(void) {
>         pthread_mutex_t mutex;
>         pthread_t thread;
>         pthread_mutex_init(&mutex, NULL);
>         pthread_create(&thread, NULL, run, &mutex);
>         pthread_join(thread, NULL);
>         pthread_mutex_lock(&mutex);
>         printf("Hello World");
>         pthread_mutex_unlock(&mutex);
>     }
> ```
>
> ❌: it **hangs**.
>
> | `run` | `main` | `mutex` held by | Next |
> |---|---|:-:|---|
> | `pthread_mutex_lock` | waits in `pthread_join` | `run` | |
> | `func_name(1)`: `pthread_exit` | waits in `pthread_join` | `run` | **`run`** ends before the unlock |
> | | `pthread_join` returns<br>`pthread_mutex_lock` blocks | `run` | no thread can unlock → **`main`** blocks forever |

- **Correctness requirements**:
  - threaded programs must work for **all interleavings**
  - cooperating threads are **non-deterministic** and **non-reproducible**
  - **really hard to debug unless carefully designed**

> [!NOTE]
>
> **Q. What was the problem with the Therac-25 radiation therapy machine? Your answer should involve one of the topics of the class.** *(Berkeley CS162 Sp24 MT1)*
>
> - it gave **radiation overdoses** that killed several patients
> - cause: a **race condition**: an operator typing fast at the console interrupted the moving of the parts that set the radiation type and dose

## 6. Too Much Milk

- **Too much milk**:
  1. A looks in the fridge: out of milk, leaves for the store
  2. B looks in the fridge: out of milk, leaves for the store
  3. both buy milk
- A **lock** prevents someone from doing something:
  - lock before entering the critical section
  - unlock when leaving
  - wait if locked
- **Key on the refrigerator**: lock it and take the key if you go to buy milk.
  - fixes too much: a roommate who only wants orange juice is locked out
- **Think first, then code**: write down the desired behavior first.

> [!NOTE]
>
> **Q. What are the correctness properties for the "Too much milk" problem???** *(slide question)*
>
> 1. **never more than one person buys** (mutual exclusion)
> 2. **someone buys if needed** (==**progress**==)
>
> ==**Bounded waiting**== (textbook): a thread asking to enter waits for a bounded number of entries.

- **First attempt**: only atomic load and store operations as building blocks.

### 6.1 Solution #1: Leave a Note

- Leave a note before buying (kind of "lock").
- Remove the note after buying (kind of "unlock").
- Don't buy if there is a note (wait).

```c
if (no_milk) {
    if (no_note) {
        leave note;
        buy milk;
        remove note;
    }
}
```

| Thread 1 | Thread 2 | Milk | Note |
|---|---|:-:|:-:|
| `if (no_milk)` true | | 0 | ❌ |
| | `if (no_milk)` true<br>`if (no_note)` true | 0 | ❌ |
| `if (no_note)` true<br>leave note<br>buy milk<br>remove note | | 1 | ❌ |
| | leave note<br>buy milk<br>remove note | **2** | ❌ |

- **Still too much milk, but only occasionally**:
  - a thread can get context-switched after checking milk and note, before buying
- **Fails intermittently** → really hard to debug.
- The code must work despite what the scheduler does.

### 6.2 Solution #$1\frac{1}{2}$: Note First

```c
leave note;
if (no_milk) {
    if (no_note) {
        buy milk;
    }
}
remove note;
```

> [!NOTE]
>
> **Q. What happens here?** *(slide question)*
>
> - with a human: probably nothing bad
> - with a computer: **no one ever buys milk**
>   - each thread finds its own note

### 6.3 Solution #2: Labeled Notes

Now we can leave a note **before** checking.

```c
// Thread 1                  // Thread 2
leave note_A;                leave note_B;
if (no_note_B) {             if (no_note_A) {
    if (no_milk) {               if (no_milk) {
        buy milk;                    buy milk;
    }                            }
}                            }
remove note_A;               remove note_B;
```

**Possible for neither thread to buy**:

| Thread 1 | Thread 2 | `note_A` | `note_B` | Milk |
|---|---|:-:|:-:|:-:|
| leave note_A | leave note_B | ✅ | ✅ | 0 |
| `if (no_note_B)` false: skip | `if (no_note_A)` false: skip | ✅ | ✅ | 0 |
| remove note_A | remove note_B | ❌ | ❌ | **0** |

- Context switches at exactly the wrong times lead each to think the other is going to buy.
- **Really insidious**: extremely unlikely, but it will happen at the worst possible time.

> The slide calls this lockup "starvation". No one waits: it breaks **progress**.

### 6.4 Solution #3: Asymmetric Notes

```c
// Thread 1                  // Thread 2
leave note_A;                leave note_B;
while (note_B) {   // X      if (no_note_A) {   // Y
    do nothing;                  if (no_milk) {
}                                    buy milk;
if (no_milk) {                   }
    buy milk;                }
}                            remove note_B;
remove note_A;
```

- Both can guarantee: **it is safe to buy**, or **the other will buy**, ok to quit.

| Check | No note | Otherwise |
|---|---|---|
| **X** | safe for A to buy | wait to find out what will happen |
| **Y** | safe for B to buy | A is either buying or waiting for B to quit |

- ==**Memory model**==: what we can assume about a series of loads and stores by our threads.
- ==**Sequential consistency**==:
  - **a single, global order of loads and stores**
  - **the operations issued by each thread are processed in program order**
  - e.g. A buys milk, then removes note_A → B sees the milk before it sees note_A is gone

**Case 1**: `leave note_A` happens before `if (no_note_A)`.

| A | B | `note_A` | `note_B` | Milk |
|---|---|:-:|:-:|:-:|
| `leave note_A;` | `leave note_B;` | ✅ | ✅ | 0 |
| `while (note_B)` waits for note_B to be removed | `if (no_note_A)` false → **B** won't buy<br>`remove note_B;` | ✅ | ❌ | 0 |
| `if (no_milk) buy milk;` → **A buys**<br>`remove note_A;` | | ❌ | ❌ | **1** |

**Case 2**: `if (no_note_A)` happens before `leave note_A`.

| A | B | `note_A` | `note_B` | Milk |
|---|---|:-:|:-:|:-:|
| | `leave note_B;`<br>`if (no_note_A)` true<br>`if (no_milk) buy milk;` → **B buys** | ❌ | ✅ | 1 |
| `leave note_A;`<br>`while (note_B)` waits for note_B to be removed | `remove note_B;` | ✅ | ❌ | 1 |
| `if (no_milk)` false → **A** doesn't buy<br>`remove note_A;` | | ❌ | ❌ | **1** |

### 6.5 Why Solution #3 Is Unsatisfactory

- It generalizes to $n$ threads: the ==**Bakery algorithm**==.
- It works, but it's **really unsatisfactory**:
  1. **really complex**, even for this simple an example: hard to convince yourself it works
  2. **asymmetric**: A's code differs from B's, lots of threads → different code for each
  3. ==**busy-waiting**==: A consumes CPU time waiting

### 6.6 Solution #4: A Lock

- Target lock interface:
  - `acquire(&milk_lock)`: wait until the lock is free, then grab it
  - `release(&milk_lock)`: unlock, waking up anyone waiting

  → both are **atomic**: if two threads see the lock free, only one succeeds to grab it

```c
acquire(&milk_lock);
if (no_milk)
    buy milk;
release(&milk_lock);
```

The check and the purchase form one critical section.

## 7. Building Synchronization

Implement higher-level synchronization primitives using **atomic operations**.

| Layer | Primitives |
|---|---|
| **Programs** | shared programs |
| **Higher-level API** | locks, semaphores, monitors, send/receive |
| **Hardware** | load/store, disable interrupts, test&set, compare&swap |
