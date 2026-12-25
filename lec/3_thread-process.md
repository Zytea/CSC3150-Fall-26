# Lec 3: Threads and Processes

## Exam Facts

- **Monolithic kernel** (UNIX): everything in one level.

| Structure | Rule | ➕ | ➖ |
|---|---|---|---|
| **Layered** | each layer uses only the layers below | easy to build and debug | hard to define the layers<br>less efficient |
| **Microkernel** | the kernel keeps only IPC, basic memory management, basic CPU scheduling | easy to extend and port<br>more reliable and secure | message-passing overhead |

| | Mode switch | Context switch |
|---|---|---|
| Happens on | every kernel entry | the scheduler picks **another** process |
| Saved and restored | uPC, mode, CPU registers | + B&B, through the PCBs |

- **Context switch** = **pure overhead**:
  
  - more state → time ↑
  - HW support (several register sets) → time ↓
- **Separate policy (what) from mechanism (how)** → flexibility.
- **Amdahl's law**, $S$ = serial fraction, $N$ = cores:

  $$
  \text{speedup} \le \frac{1}{S + \frac{1 - S}{N}}
  $$

- **pthreads**:
  - `pthread_t *`, `void **`: out-parameters, the return value is the error code
  - `void *`: any type
- **Creating**:
  
  - a thread: TCB + stack
  - a process: PCB + new address space + open-file table

| Question | Method |
|---|---|
| Count threads | main thread + 1 per `pthread_create` |
| Stack trace | each call pushes a frame (args, `ret`)<br>each return pops it, resumes at `ret` |
| What a switch saves | only what lives in the CPU |

## 1. OS Structure

```text
User    │ applications
        │ shells, compilers, system libraries
────────┼─ syscall interface ──────────────
Kernel  │ signals, FS, swapping, drivers
        │ CPU scheduling, virtual memory
────────┼─ kernel interface to the HW ─────
HW      │ device controllers, terminals
        │ disks, physical memory
```

- UNIX has 2 parts:
  1. **system programs**
  2. the **kernel**: everything **in one level** → ==**monolithic kernel**==

> [!NOTE]
>
> **Q. What kind of system programs are there?** *(review list)*
>
> ==**System programs**==: user-mode programs for **program development and execution**.
>
> | Kind | Examples |
> |---|---|
> | File management | `ls`, `cp` |
> | Status information | `ps`, `top` |
> | File modification | text editors, `grep` |
> | Programming-language support | compilers, debuggers |
> | Program loading and execution | loaders, shells |
> | Communications | `ssh`, mail |
> | Background services | daemons, `cron` |

> [!NOTE]
>
> **Q. Why does an operating system design, in general, use layered approach? Please state its advantages and disadvantages.** *(past final, HKUST COMP3511 F15)*
>
> ==**Layered approach**==: layer 0 is the HW, layer $N$ the UI. Each layer uses **only the layers below**.
>
> **Why**: modularity. Each layer is built and tested on its own.
>
> - ➕
>   - **easy to build and debug**: debug layer 0 first, then upward
>   - **information hiding**: a layer knows what lower layers do, not how
> - ➖
>   - **hard to define the layers**: components depend on each other both ways
>   - **less efficient**: a request crosses several layers

> [!NOTE]
>
> **Q. What is the main advantage of the microkernel approach to system design?** *(past final, review list)*
>
> ==**Microkernel**==: the kernel keeps only 1) **IPC**, 2) basic **memory management**, 3) basic **CPU scheduling**.
>
> - ➕
>   - **easier to extend**, the main one: a new service is just a **user process**
>   - **easier to port**: the kernel is small
>   - **more reliable and secure**: less code runs in kernel mode
>
> **How do user programs and system services interact in a microkernel architecture?**
>
> **Message passing** through the microkernel:
>
> ```text
> application ──1 request──► microkernel ──2 request──► file system
> application ◄──4 reply──── microkernel ◄──3 reply──── file system
> user mode                  kernel mode                user mode
> ```
>
> **What are the disadvantages of using the microkernel approach?**
>
> **Message-passing overhead**: each request costs messages, mode switches, copying.

## 2. Switching Between Processes

- ==**PCB**== (process control block): the kernel's record of one process, in kernel memory.
  1. **status**: running, ready, blocked, …
  2. **register state**: CPU registers (PC, GPRs, execution flags), uPC (saved user PC)
  3. **PID**, user, executable, **priority**
  4. **execution time**
  5. **memory space, translation**: its B&B
  6. open files

```text
P0 (user mode)          kernel mode                P1 (user mode)
executing
interrupt or syscall ─► save state into PCB0       idle
idle                    reload state from PCB1 ──► executing
idle                    save state into PCB1 ◄──── interrupt or syscall
executing ◄──────────── reload state from PCB0     idle
```

> [!NOTE]
>
> **Q. Describe the actions taken by a kernel to context-switch between processes.** *(past final, slide question, review list)*
>
> ==**Context switch**==: save the running process's state into its PCB, load another's from its PCB.
>
> 1. **kernel entry** (HW) on an interrupt (timer), a syscall (I/O request) or a trap/exception
> 2. switch to the process's ==**kernel stack**==
> 3. **save** its CPU registers, uPC and B&B into its PCB, queue it as ready or waiting
> 4. the **scheduler** picks the next process
> 5. **load** that process's state from its PCB, **RTU** (`sret`): `PC = uPC`, user mode

> The deck's "interrupt triggers context switch" means the switch into the kernel.

> [!NOTE]
>
> **Q. Saving state on a switch between two threads:** *(Berkeley CS162 Sp24 MT1, Sp26 MT1, Sp20 MT1, Fa24 MT1)*
>
> **(a) What needs to be saved and restored on a context switch between two threads in the same process?**
>
> **The CPU registers**: PC, GPRs, execution flags, kept in each thread's TCB. The stack and memory state stay in memory.
>
> **(b) What if the two threads are in different processes? Be explicit.**
>
> **The CPU registers** ✅: the next thread overwrites them.
>
> **The page table pointer (`satp`; under B&B, Base and Bound)** ✅: another address space.
>
> The data buffered by `fopen` streams ❌: stays in user memory.
>
> The file descriptor table ❌: stays in kernel memory.
>
> The page table ❌: stays in memory.

## 3. Scheduling

### 3.1 Scheduler and Policies

```c
if ( readyProcesses(PCBs) ) {
    nextPCB = selectProcess(PCBs);
    run( nextPCB );
} else {
    run_idle_process();
}
```

- ==**Scheduling**==: mechanism for deciding which processes/threads get the CPU, **when**, for **how long**.
- **Policies** provide:
  1. **fairness**
  2. **real-time guarantees**
  3. **latency optimization**
- Giving out the CPU, memory and I/O are each a **policy decision**.

> [!NOTE]
>
> **Q. 钟教授上课说过最多的设计原则是什么？** *(review list)*
>
> ==**Separate policy from mechanism**==.
>
> - ==**Mechanism**==: **how**, e.g. the timer, the context switch
> - ==**Policy**==: **what**, e.g. which process runs next
> - **Why**: policies change → a new one needs no new mechanism → **flexibility**

### 3.2 Process Queues and States

> [!NOTE]
>
> **Q. Process scheduling, what does that graph mean?** *(review session)*
>
> The textbook's **queueing diagram**: how processes move between queues.
>
> ```text
> new ─► ready queue ─────────────► CPU ─► exit
> ready queue ◄─ I/O ◄─ I/O queue ◄ I/O request
> ready queue ◄──────────────────── time slice expired
> ready queue ◄─ child executes ◄── fork a child
> ready queue ◄─ interrupt occurs ◄ wait for an interrupt
> ```
>
> - A new process waits in the ready queue until **dispatched** to the CPU.
> - It leaves the CPU for one of the 4 reasons on the right, then returns.
> - Queues:
>   - **job queue**: all processes
>   - **ready queue**: in memory, ready to run
>   - **device queues**: waiting for a device
>
> | Scheduler | Decides | Effect |
> |---|---|---|
> | ==**long-term**== (job) | which new processes enter memory | sets the **degree of multiprogramming** |
> | ==**medium-term**== | **swaps** processes out to disk and back | degree of multiprogramming ↓ |
> | ==**short-term**== (CPU) | which ready process runs next | runs very often → must be fast |

> [!NOTE]
>
> **Q. What is the process actually doing when it is hang up (different from waiting).** *(review session)*
>
> ==**Hung up**==: does **nothing**, **can't be scheduled** until resumed.
>
> **The difference of hang up and blocked.**
>
> | | Blocked (waiting) | Hung up |
> |---|---|---|
> | Cause | its own event: I/O, a lock, a child | from outside: Ctrl-Z, the medium-term scheduler |
> | Ends when | the **event occurs** → ready | someone **resumes** it: `fg`, a swap-in |
>
> **And what is the scheduler dispatched?** **ready → running**: the short-term scheduler picks a process.
>
> **And what is the relationship with waiting and interrupt.** The device's **interrupt** → the handler moves the waiting PCB to the ready queue.

> [!NOTE]
>
> **Q. How to use interrupt and polling mechanisms to do process manipulation?** *(past final)*
>
> - **Interrupt**: a device signals an event → the kernel acts at that moment.
>   - **timer**: context switch to another ready process → preemption
>   - **I/O completion**: the waiting process → ready
> - **Polling**: the CPU keeps reading a device's status register.
>   - ➕
>     - no context switch on very short waits
>   - ➖
>     - the CPU **busy-waits**

> [!NOTE]
>
> **Q. PCB: Process control block. How OS interact with PCB?** *(review session)*
>
> 1. **Creation**: allocate and fill a PCB, put it on the ready queue
> 2. **Context switch**: the scheduler picks a PCB, save the old state, load the new
> 3. **State changes**: update the state, move the PCB between queues
> 4. **Accounting**: add the CPU time used
> 5. **Termination**: free the resources, keep the exit status until the parent reads it

> [!NOTE]
>
> **Q. Running many programs?** *(slide question)*
>
> **How do we decide which user process to run?** The **scheduler**, by a **policy**.
>
> **How do we represent user processes in the OS?** A **PCB** per process.
>
> **How do we pack up the process and set it aside?** Save its state into its PCB, queue the PCB.
>
> **How do we get a stack and heap for the kernel?** In kernel memory: a kernel stack per thread, so one per single-threaded process, and a heap for PCBs.
>
> **Aren't we wasting a lot of memory?** ✅: under B&B, the gap between heap and stack is mostly unused.

## 4. Threads

- **Thread** = execution context: 1) PC, 2) GPRs, 3) execution flags, 4) stack, 5) memory state
  - abstraction: **a single execution sequence that represents a separately schedulable task**
  - the OS **unit of concurrency**, a **virtual CPU core**
- **Process** = address space + $\ge 1$ threads + resources
- thread = **concurrency**, address space = **protection**
  - a ==**protection domain**== (process) can contain one thread or many

### 4.1 Concurrency and Parallelism

- ==**Concurrency**==: handling multiple things at once (overlapping execution).
- ==**Parallelism**==: doing multiple things simultaneously. Needs several CPUs.
- 2 threads on 1 core without hyperthreading: concurrent ✅, parallel ❌.
- Multiple:
  1. ==**multiprocessing**==: CPUs (cores)
  2. **multiprogramming**: processes in memory
  3. ==**multithreading**==: threads per process

```text
Multiprocessing    A ───►
                   B ──────────►
                   C ──►

Multiprogramming   A ───► B ──────────► C ──►                one after another
                   A ─► B ─► C ─► A ─► B ─► C ─► B ───►   time-sliced
```

> [!NOTE]
>
> **Q. What does it mean to run two threads concurrently?** *(slide question)*
>
> - the scheduler is **free to run threads in any order and interleaving**
> - a thread may run to completion, or time-slice in big or small chunks

> [!NOTE]
>
> **Q. What is "hyperthreading"? Does it allow threads to execute "concurrently" or "in parallel"? Explain.** *(Berkeley CS162 Sp24 MT1, Sp26 MT1)*
>
> ==**Hyperthreading**==: one core holds several threads at once, which share its functional units in the same cycles.
>
> - each thread has its own registers, makes progress on its own
>   - the OS sees each as one more CPU
>
> **Both**: the threads run **in parallel**, and every parallel run is also concurrent.

> [!NOTE]****
>
> **Q. What are the advantages of multiprocessors systems?** *(review list)*
>
> - **Increased throughput**: speedup $< N$ for $N$ processors
> - **Economy of scale**: processors share peripherals, storage, power
> - **Increased reliability**: losing one processor slows the system, doesn't stop it

> [!NOTE]
>
> **Q. What is the Amdahl’s Law? (云计算联动)** *(review list)*
>
> ==**Amdahl's law**==: the **serial part** limits the speedup from adding cores.
>
> $$
> \text{speedup} \le \frac{1}{S + \frac{1 - S}{N}}
> $$
>
> - $S$: serial fraction
> - $N$: cores
> - $N \to \infty$: speedup tends to $\frac{1}{S}$
>
> **But does the law take into account contemporary multicore systems?** *(textbook)*
>
> ❌: it ignores the HW enhancements of contemporary multicore designs → some argue it stops applying as core counts grow.
>
> More cores also cost: contention for shared locks, cache ping-pong (Lec 8), load imbalance between per-core queues (Lec 13).

### 4.2 Why Threads

> [!NOTE]
>
> **Q. Imagine the following program: `main() { ComputePI("pi.txt"); PrintClassList("classlist.txt"); }` What is the behavior here?** *(slide question)*
>
> It **never prints the class list**: `ComputePI` never finishes.

```c
main() {
    create_thread(ComputePI, "pi.txt");               // T1
    create_thread(PrintClassList, "classlist.txt");   // T2
}
```

- `create_thread` spawns a new thread running the given procedure, **as if on another CPU**.
- Now the class list prints: T1 and T2 alternate.
- I/O latency: **disk seek 10 ms**, **read 1 MB from disk 20 ms**, **packet CA → Netherlands → CA 150 ms**
- **Handle I/O in a separate thread**, avoiding blocking other progress.

  → ==**threads mask I/O latency**==

```text
no I/O:    T1 ─► T2 ─► T1 ─► T2 ─► T1 ─► T2 ─► time
with I/O:  T1 starts I/O ─► T2 runs ─► T1 I/O completes ─► T1 ─► T2 ─► time
```

> [!NOTE]
>
> **Q. `main() { create_thread(ReadLargeFile, "pi.txt"); create_thread(RenderUserInterface); }` What is the behavior here?** *(slide question)*
>
> It **still responds to user input**. The file is read in the background.

## 5. The OS Library

- A new process starts with **one thread**, in its own address space.

> [!NOTE]
>
> **Q. How can we make a multithreaded process?** *(slide question)*
>
> The process issues **syscalls to create new threads**. They **share its address space**.

- The ==**OS library**== (libc) issues syscalls.
- The language runtime uses OS libraries.

<img src="assets/lec03-narrow-waist.png" alt="Hourglass: many applications and many hardware types meet at the system call interface, with the portable OS library above it and the portable OS kernel below" style="zoom:40%;" />

> [!NOTE]
>
> **Q. Why use APIs rather than system calls?** *(review list)*
>
> **API**: the library functions a program calls. The library makes the syscalls.
>
> - ➕
>   - **Portability**: a program runs on every system with that API (POSIX, the C library)
>   - **Simplicity**: hides the syscall ID in `a7`, the args in `a0`–`a5`, the `ecall`
>   - **Efficiency**: one syscall can serve many calls (many `printf`s → one `write`)

> [!NOTE]
>
> **Q. What kinds of system calls do OS provide?** *(review list)*
>
> | Type | UNIX examples |
> |---|---|
> | Process control | `fork`, `exec`, `exit`, `wait` |
> | File management | `open`, `read`, `write`, `close` |
> | Device management | `ioctl`, `read`, `write` |
> | Information maintenance | `getpid`, `alarm`, `sleep` |
> | Communications | `pipe`, `shm_open`, `mmap` |
> | Protection | `chmod`, `umask`, `chown` |
>
> Even copying a file makes many syscalls, more for each error:
>
> 1. `write` a prompt, `read` the two file names
> 2. `open` the input, `creat` the output
> 3. `read` and `write` in a loop until `read` returns 0
> 4. `close` both, `exit`

## 6. pthreads

- ==**pthreads**==: the OS library's API for threads. **"p" = POSIX**, a standardized API.

| Call | Does |
|---|---|
| `pthread_create` | creates a thread executing `start_routine` with `arg` as its sole argument |
| `pthread_exit` | terminates the thread, makes `value_ptr` available to any successful join |
| `pthread_join` | suspends the calling thread until the target thread terminates |

- Returning from `start_routine` = implicit `pthread_exit`.
- `main` returns → the whole process ends.
- `pthread_exit` in `main` → only `main` ends.
- `attr`: stack size, scheduling policy.
- Data flow:
  - thread ID: `pthread_create` (output) → `pthread_join` (input)
  - value: `pthread_exit` (input) → `pthread_join` (output)

> [!NOTE]
>
> **Q. Consider the following Pthreads interface:**
>
> ```c
>     int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
>                        void *(*start_routine)(void*), void *arg);
>     void pthread_exit(void *value_ptr);
>     int pthread_join(pthread_t thread, void **value_ptr);
> ```
>
> **Ignoring `attr` and `start_routine`, explain the pointer design of the following parameters:** *(2026 spring midterm)*
>
> **why `thread` in `pthread_create` is a pointer**
>
> Out-parameter: the return value is the error code, so the thread ID is written through the pointer.
>
> **why `arg` in `pthread_create` is a pointer**
>
> `void *` passes any type; several values → the address of a struct.
>
> **why `value_ptr` in `pthread_exit` is a `void *`**
>
> Any result type; it must point outside the thread's stack (heap or static).
>
> **why `value_ptr` in `pthread_join` is a `void **`**
>
> Out-parameter for that `void *`: the return value is the error code, so the result is written through the pointer.

### 6.1 Fork-Join Pattern

- ==**Fork-join pattern**==:
  1. the main thread **creates** (forks) sub-threads, passing them args to work on
  2. it **joins** with them, collecting results

```c
// lec03-pthread.c
int common = 3150;                // global: shared

void *thread_fun(void *thread_id) {
    long tid = (long) thread_id;
    printf("Thread #%lx stack: %lx common: %lx (%d)\n", tid,
        (unsigned long) &tid, (unsigned long) &common, common++);  // no lock
    pthread_exit(NULL);
}

int main(int argc, char *argv[]) {
    long t;
    int nthreads = 2;
    if (argc > 1) {
        nthreads = atoi(argv[1]);
    }
    pthread_t *threads = malloc(nthreads * sizeof(pthread_t));

    for (t = 0; t < nthreads; t++) {
        pthread_create(&threads[t], NULL, thread_fun, (void *)t);  // fork
    }
    for (t = 0; t < nthreads; t++) {
        pthread_join(threads[t], NULL);                            // join
    }
    pthread_exit(NULL);
}
```

```bash
$ ./pthread 4
Thread #1 stack: 7a180edfdeb0 common: 5a0aa02da010 (3150)
Thread #0 stack: 7a180f5feeb0 common: 5a0aa02da010 (3151)
Thread #2 stack: 7a180e5fceb0 common: 5a0aa02da010 (3152)
Thread #3 stack: 7a180ddfbeb0 common: 5a0aa02da010 (3153)
```

> [!NOTE]
>
> **Q. How many threads are in this program?** *(slide question)*
>
> The main thread + `nthreads`: **3** with no argument, **5** with `./pthread 4`.
>
> **What function does each thread run?** The main thread runs `main`, the others `thread_fun`.
>
> **Does the main thread join with the threads in the same order that they were created?** ✅: the loop joins in thread order.
>
> **Do the threads exit in the same order they were created?** ❌: depends on scheduling order.
>
> **Would the result change if run again?** ✅: depends on scheduling order.
>
> **Is this code safe/correct???** ❌: the threads share `common` **without a lock** → **race condition**.
>
> - `common++` is load, add, store → 2 threads can load the same value
> - every thread prints the same `&common` (global), its own `&tid` (stack)

### 6.2 Thread Models

> [!NOTE]
>
> **Q. What are the 3 kinds of thread models? Draw a diagram for each of them. List at least one real-case operating system example for each case.** *(review list)*
>
> - ==**User threads**==: managed by a user-level library, invisible to the kernel.
>   - created and switched in **user mode**
> - ==**Kernel threads**==: scheduled by the kernel.
>   - creating or switching one **enters the kernel**
>
> ```text
> many-to-one      one-to-one      many-to-many
> U ─┐             U ─► K          U ─┐   ┌─► K
> U ─┼─► K         U ─► K          U ─┤   │
> U ─┤             U ─► K          U ─┼───┤
> U ─┘             U ─► K          U ─┘   └─► K
> ```
>
> U: user thread. K: kernel thread.
>
> | Model | ➕ | ➖ | Example |
> |---|---|---|---|
> | **Many-to-one** | switches stay in user space | one blocking syscall blocks all<br>no parallelism | Solaris Green Threads |
> | **One-to-one** | a blocking call blocks only its thread<br>parallelism | each costs a kernel thread | Linux, Windows |
> | **Many-to-many** | as many kernel threads as are useful | hard to implement | Solaris before 9 |

> [!NOTE]
>
> **Q. How many LWPs to create?** *(textbook)*
>
> ==**LWP**== (lightweight process): a virtual processor for many-to-many threads.
>
> - backed by one kernel thread
> - the thread library schedules user threads onto LWPs
>
> **Enough that a blocked LWP never stalls the process**:
>
> - ==**scheduler activations**==: the kernel **upcalls** the thread library on events, e.g. a thread about to block
> - the kernel gives the process a new LWP → another user thread runs on it

## 7. Thread State

- ==**TCB**== (thread control block): the record of one thread, kept by whoever schedules it.
  1. saved CPU registers: PC, GPRs, execution flags
  2. metadata: thread ID, state, priority

| Shared by all threads | Private to each thread |
|---|---|
| content of memory: code, global variables, heap | CPU registers, kept in the TCB |
| I/O state: file descriptors, network connections | execution stack |

- Switching threads of one process: B&B stays → faster than switching processes.

> [!NOTE]
>
> **Q. What resources are used when a thread is created?** *(past final)*
>
> Only per-thread resources:
>
> 1. a **TCB**
> 2. a **stack** in the process's address space
>
> Memory state and open files are **shared**, not created.
>
> **Creating a process** needs a PCB with a new address space and open-file table.
>
> → a thread is **much cheaper**

### 7.1 Execution Stack

- ==**Execution stack**==: one frame per active call.
  - holds parameters, temporary variables, return PCs
  - **permits recursive execution**
  - **crucial to modern languages**

```c
        A(int tmp) {
 A:         if (tmp < 2)
 A+1:           B();
 A+2:       printf(tmp);
        }
        B() {
 B:         C();
 B+1:   }
        C() {
 C:         A(2);
 C+1:   }
        A(1);
 exit:
```

```text
┌───────────────────┐ high addresses
│ A: tmp=1 ret=exit │
│ B: ret=A+2        │
│ C: ret=B+1        │
│ A: tmp=2 ret=C+1  │ ← SP, prints 2
└───────────────────┘ low addresses
```

Each row is the state at that PC: each frame with its values, oldest first.

| PC | Stack<br>call: push a frame<br>return: pop it, resume at `ret` | Output<br>so far | Next |
|:-:|---|:-:|---|
| `A(1);` | empty | | |
| `A` | `A: tmp=1 ret=exit` | | `1 < 2` ✅ |
| `A` | `A: tmp=1 ret=exit`<br>`B: ret=A+2`<br>`C: ret=B+1`<br>`A: tmp=2 ret=C+1` | | `2 < 2` ❌ |
| `A+2` | `A: tmp=1 ret=exit` | `2` | |
| `exit` | empty | `2 1` | |

Output: **`2 1`**.

> [!NOTE]
>
> **Q. What is TLS? What’s the difference between TLS and local variables?** *(review list)*
>
> ==**Thread-local storage (TLS)**==: static data with one copy per thread, e.g. `__thread int x;`.
>
> | Kind of data | Copies | Visible | Lifetime |
> |---|---|---|---|
> | Local variable | one per **function call** | in that call | until it returns |
> | TLS | one per **thread** | across all calls of that thread | the thread's life |
> | Global / static | one per **process** | to every thread | the process's life |

### 7.2 Memory Layout with Two Threads

```text
┌──────────────┐ 0xFFF…
│ kernel space │
│ stack 1 ↓    │
│ unmapped     │
│ libraries    │
│ stack 2 ↓    │
│ unmapped     │
│ heap ↑       │
│ static data  │
│ code         │
│ unmapped     │
└──────────────┘ 0x000…
```

> [!NOTE]
>
> **Q. Two sets of CPU registers (where is it?)** *(slide question)*
>
> On one core: the running thread's are **in the CPU**, the other's **in its TCB**.
>
> Two sets of stacks. Issues:
>
> **How do we position stacks relative to each other?** Far apart, each in its own region.
>
> **What maximum size should we choose for the stacks?** Enough for the deepest call chain. Linux default: **8 MiB**.
>
> **What happens if threads violate this?** The stack **silently overwrites** a neighbor's data.
>
> **How might you catch violations?** An unmapped ==**guard page**== at each stack's end → immediate **segfault**.
