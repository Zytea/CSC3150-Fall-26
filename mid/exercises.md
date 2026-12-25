# Exercises: the 2026 Spring Midterm, the Past Final and Related Courses' Papers

Questions and answers in the order of the papers, Lec 1–14 only; related courses' papers copied from the notes, in lecture order.

## Midterm 2026 Spring

Questions 6, 7.2, 7.3 and 8 are memory, file systems and distributed systems: after the midterm.

### Question 1

#### 1.1

> [!NOTE]
>
> **Q. 1.1 (2 points) Explain the difference between a process and a thread. Give one advantage of threads over processes and one disadvantage.**
>
> - **Thread** = execution context: 1) PC, 2) GPRs, 3) execution flags, 4) stack, 5) memory state
> - **Process** = address space + $\ge 1$ threads + resources
> - thread = **concurrency**, address space = **protection**
> - ➕ threads: cheap to create and switch, share memory directly
> - ➖ threads: no isolation, one crash kills all

#### 1.2

> [!NOTE]
>
> **Q. 1.2 (2 points) What is dual mode in an operating system? What is its purpose?**
>
> - **Dual mode**: a HW mode bit
>   - **kernel mode**: full HW access
>   - **user mode**: privileged instructions fault
> - **Purpose**: protection: a bad app can't harm the OS or other apps

#### 1.3

> [!NOTE]
>
> **Q. 1.3 (2 points) What is a race condition? Give a simple example code.**
>
> **Race condition**: the result depends on the order threads access shared data.
>
> ```c
>     int count = 0;          // shared
>     void *add(void *arg) {  // run by 2 threads
>         count++;            // load, add, store
>         return NULL;
>     }                       // both load 0 → count = 1, not 2
> ```

#### 1.4

> [!NOTE]
>
> **Q. 1.4 (4 points) Consider the following Pthreads interface:**
>
> ```c
>     int pthread_create(pthread_t *thread, const pthread_attr_t *attr,
>                        void *(*start_routine)(void*), void *arg);
>     void pthread_exit(void *value_ptr);
>     int pthread_join(pthread_t thread, void **value_ptr);
> ```
>
> **Ignoring `attr` and `start_routine`, explain the pointer design of the following parameters:**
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

### Question 2

#### 2.1

> [!NOTE]
>
> **Q. A program creates a child process using `fork()`. Immediately after the `fork()`, both parent and child execute the same next line of code.**
>
> **2.1 (3 points) Answer the following questions.**
>
> **What values are returned by `fork()` in the parent and child?**
>
> Parent: the child's PID. Child: 0.
>
> **What memory is logically duplicated?**
>
> The whole address space: code, static data, heap, stack.
>
> **Name one thing that is shared and one thing that is not shared.**
>
> Shared: open files (same file position). Not shared: memory.

#### 2.2

> [!NOTE]
>
> **Q. 2.2 (3 points) A developer wants two unrelated processes on the same machine to communicate. For each of the following IPC mechanisms, say whether it is appropriate; if not, explain why:**
>
> **Pipe**
>
> ❌: no name, its fds reach only related processes, via `fork`.
>
> **Socket**
>
> ✅: UNIX domain socket or `localhost`.
>
> **Shared memory**
>
> ✅: named segment (`shm_open` + `mmap`); the processes sync themselves.

#### 2.3

> [!NOTE]
>
> **Q. 2.3 (2 points) Why does the OS expose files as an abstraction? Name two benefits of the file abstraction from the perspective of application programmers and OS designers.**
>
> Files hide where and how data is stored behind `open`, `read`, `write`, `close`.
>
> - **Application programmers**:
>   1. simple: no blocks, no disk layout
>   2. one interface for disks, terminals, pipes, sockets
> - **OS designers**:
>   1. protection: every access goes through the kernel
>   2. FS, drivers and devices can change without changing apps

### Question 3

> [!NOTE]
>
> **Q. A bounded buffer has size N. Multiple producers call `put(Item)`, and multiple consumers call `get()`. Assume the following semaphore and lock primitives are available:**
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
> **The shared data structure is:**
>
> ```c
> Item buf[N];
> int head = 0, tail = 0;
> semaphore empty = N;
> semaphore full = 0;
> mutex m;
> ```
>
> **3.1 (6 points) Fill in the code for `put(Item)` and `Item get()` using semaphores and a mutex.**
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
> **3.2 (4 points) Suppose a programmer removes the mutex and keeps only `empty` and `full`. Is this correct? Why? if not correct, give a concrete example of what can go wrong.**
>
> ❌: `empty` and `full` only count slots, they don't protect `tail` and `head`.
>
> Example: 2 producers read the same `tail` → both write the same slot → one item is lost.
>
> **3.3 (3 points) Suppose a programmer swaps the order of `wait(empty)` and `lock(m)` inside `put()`. Will this lead to a problem, and why?**
>
> ✅: deadlock when the buffer is full:
>
> 1. the producer sleeps in `wait(empty)` holding `m`
> 2. consumers block in `lock(m)` → no `signal(empty)`
>
> **3.4 (3 points) Suppose a programmer writes the following incorrect producer code:**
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

### Question 4

> [!NOTE]
>
> **Q. Consider a multilevel feedback queue scheduler with the following rules:**
>
> - **There are 3 queues: Q0, Q1, Q2**
> - **New jobs enter Q0**
> - **Q0 has time quantum = 2**
> - **Q1 has time quantum = 3**
> - **Q2 runs FCFS**
> - **If a job uses up its entire quantum in Q0 or Q1, it is demoted one level**
> - **If a job yields the CPU before its quantum expires, it stays at the same level**
> - **Higher-priority queues always run before lower-priority queues (with pre-emption)**
> - **There is no priority boost for the sake of simplicity**
>
> **Now, three jobs arrive at time 0, 1, 2, in the order A, B, C, respectively:**
>
> | Job | CPU behavior |
> |---|---|
> | A | Needs 6 units of CPU, never blocks |
> | B | Needs 3 units of CPU, never blocks |
> | C | Executes 1 unit of CPU, then blocks for I/O for 2 unit of time; then executes 1 unit of CPU, blocks again for 2 unit of time; then executes 1 final unit of CPU and terminates |
>
> **Assume that when C finishes I/O, it returns to the same queue it was in when it blocked.**
>
> **4.1 (9 points) Simulate the execution until all jobs complete. Fill in the following trace.**
>
> Assumption: a preempted job keeps its place and the rest of its quantum.
>
> Each row is the state at the start of the slot: each queue head first, each job with its CPU left.
>
> | Time | Job | Queue | Q0 | Q1 | Q2 | I/O | Next |
> |:-:|:-:|:-:|---|---|---|:-:|---|
> | 0-1 | **A** | Q0 | **A** 6 | | | | **B** arrives at 1 |
> | 1-2 | **A** | Q0 | **A** 5<br>**B** 3 | | | | **A** used 2 → Q1<br>**C** arrives at 2 |
> | 2-3 | **B** | Q0 | **B** 3<br>**C** 1 | **A** 4 | | | |
> | 3-4 | **B** | Q0 | **B** 2<br>**C** 1 | **A** 4 | | | **B** used 2 → Q1 |
> | 4-5 | **C** | Q0 | **C** 1 | **A** 4<br>**B** 1 | | | **C** blocks until 7 |
> | 5-6 | **A** | Q1 | | **A** 4<br>**B** 1 | | **C** | |
> | 6-7 | **A** | Q1 | | **A** 3<br>**B** 1 | | **C** | **C** back at 7, preempts **A**<br>**A** used 2 of 3 |
> | 7-8 | **C** | Q0 | **C** 1 | **A** 2<br>**B** 1 | | | **C** blocks until 10 |
> | 8-9 | **A** | Q1 | | **A** 2<br>**B** 1 | | **C** | **A** used 3 → Q2 |
> | 9-10 | **B** | Q1 | | **B** 1 | **A** 1 | **C** | **B** done<br>**C** back at 10 |
> | 10-11 | **C** | Q0 | **C** 1 | | **A** 1 | | **C** done |
> | 11-12 | **A** | Q2 | | | **A** 1 | | **A** done |
>
> **Then answer:**
>
> **At what times is a job demoted?**
>
> A at 2, B at 4, A at 9.
>
> **At what time does C return from I/O?**
>
> 7 and 10.
>
> **At what time does each job finish?**
>
> B at 10, C at 11, A at 12.
>
> **4.2 (3 points) What is the waiting time for each job?**
>
> $$
> \text{waiting} = \text{finish} - \text{arrival} - \text{CPU} - \text{I/O}
> $$
>
> | Job | Waiting |
> |---|---|
> | A | $12 - 0 - 6 = 6$ |
> | B | $10 - 1 - 3 = 6$ |
> | C | $11 - 2 - 3 - 4 = 2$ |
>
> **4.3 (2 points) What feature of MLFQ is intended to favor interactive jobs?**
>
> A job that yields before its quantum expires stays at its level, so it keeps preempting the CPU-bound jobs below.
>
> **4.4 (2 points) Give one workload or scenario in which MLFQ behaves poorly or unfairly.**
>
> A steady stream of short jobs keeps Q0 busy → jobs in Q2 starve.

### Question 5

> [!NOTE]
>
> **Q. Part A: Single-instance resources**
>
> **A system has:**
>
> - **processes: P1, P2, P3**
> - **resource types: R1, R2, R3**
> - **one instance of each resource**
>
> **Current allocation:**
>
> - **R1 is allocated to P1**
> - **R2 is allocated to P2**
> - **R3 is allocated to P3**
>
> **Current outstanding requests:**
>
> - **P1 requests R2**
> - **P2 requests R3**
> - **P3 requests R1**
>
> **5.1 (4 points) Draw the resource-allocation graph.**
>
> ```text
> (P1) ───────► [R2] ───────► (P2)
>  ▲                           │
>  │                           │
>  │                           ▼
> [R1] ◄─────── (P3) ◄─────── [R3]
> ```
>
> **5.2 (2 points) Is the system deadlocked? Justify your answer using the graph.**
>
> ✅: cycle P1 → R2 → P2 → R3 → P3 → R1 → P1, one instance each.
>
> **5.3 (2 points) If the system is deadlocked, describe one concrete way to resolve it.**
>
> Abort P3 → R3 goes to P2 → P2 finishes → R2 goes to P1.
>
> **Part B: Multiple-instance resources**
>
> **A second system has:**
>
> - **resource type A with 2 instances**
> - **resource type B with 1 instance**
>
> **Its current state is:**
>
> | Process | Allocation | Request |
> |---|---|---|
> | P1 | A=1, B=0 | A=0, B=1 |
> | P2 | A=1, B=0 | A=0, B=1 |
> | P3 | A=0, B=1 | A=1, B=0 |
>
> **5.4 (2 points) Run the deadlock detection algorithm manually and state clearly whether the system is deadlocked.**
>
> Available = total − allocated $= (2, 1) - (2, 1) = (0, 0)$.
>
> | Process | Request | $\le$ (0, 0)? |
> |---|:-:|:-:|
> | P1 | (0, 1) | ❌ |
> | P2 | (0, 1) | ❌ |
> | P3 | (1, 0) | ❌ |
>
> No process can finish → ✅ deadlocked: P1, P2, P3.
>
> **5.5 (2 points) If the system is deadlocked, give one way to resolve it. If the system is not deadlocked, describe one additional request or change of state that would put it into deadlock.**
>
> Abort P3:
>
> | Step | Check | Available after |
> |---|---|:-:|
> | abort P3 | frees B | (0, 1) |
> | P1 finishes | (0, 1) $\le$ (0, 1) ✅ | (1, 1) |
> | P2 finishes | (0, 1) $\le$ (1, 1) ✅ | (2, 1) |

### Question 7

#### 7.1

> [!NOTE]
>
> **Q. 7.1 (4 points) Explain the difference between high-level file I/O and low-level file I/O. Give one advantage of each.**
>
> | | High-level | Low-level |
> |---|---|---|
> | Interface | C library, `FILE *` (`fopen`, `fread`) | syscalls, fd (`open`, `read`) |
> | Buffer | in user space | none: every call is a syscall |
> | ➕ | fewer syscalls, formatted I/O | direct control, works on any fd |

## Past Final

The in-scope questions of `final/CSC3150-Summary (previous questions) - raw.docx`, with its numbers.

### Question 1

> [!NOTE]
>
> **Q. What is an operating system? What are the four major tasks performed by an operating system? Please explain them briefly.**
>
> OS: the layer of software between apps and HW.
>
> - the **referee** role, in the textbook's words:
>   1. a ==**resource allocator**==: decides between conflicting requests → efficient, fair use
>   2. a ==**control program**==: controls program execution → prevents errors and improper use
> - ==**Kernel**==: the one program running at all times
>   - everything else is a system program or an app
>
> It manages the HW resources in **4 tasks**:
>
> | Task | What it does |
> |---|---|
> | **Process management** | create & delete processes<br>schedule on the CPUs<br>suspend & resume<br>synchronization, communication, deadlocks |
> | **Memory management** | track who uses which memory<br>decide what moves in and out<br>allocate & free |
> | **Storage management** | FS: create & delete files and directories<br>FS: primitives to manipulate them<br>FS: map to disk, back up<br>mass storage: free space, allocation, disk scheduling |
> | **I/O management** | buffering, caching, spooling<br>device-driver interface, specific drivers |

### Question 2

> [!NOTE]
>
> **Q. How could a system be designed to allow a choice of operating system from which to boot?**
>
> Each OS sits in its own disk region. The system boots first into a ==**boot manager**== (GRUB).
>
> **What would the bootstrap program need to do?**
>
> 1. at power-on the CPU starts at a fixed address in **ROM**, where the bootstrap program (firmware) sits: RAM is volatile, empty at power-on, while ROM keeps its contents
> 2. the **bootstrap program** initializes CPU registers, device controllers, memory
> 3. it loads the boot manager from a known disk location, transfers control to it
> 4. the **boot manager** shows a menu of the OSes, takes the default if no choice
> 5. it loads the chosen OS's kernel, transfers control to it
> 6. the **kernel** fills the interrupt vector, starts `init` in user mode

### Question 3

> [!NOTE]
>
> **Q. What is the main advantage of the microkernel approach to system design?**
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

### Question 4

> [!NOTE]
>
> **Q. Why does an operating system design, in general, use layered approach? Please state its advantages and disadvantages.**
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

### Question 5

> [!NOTE]
>
> **Q. What is a process? What is a thread? Please compare them.**
>
> - **Process** = address space + $\ge 1$ threads + resources
> - **Thread** = execution context: 1) PC, 2) GPRs, 3) execution flags, 4) stack, 5) memory state
>
> | | Process | Thread |
> |---|---|---|
> | Encapsulates | **protection** | **concurrency** |
> | Address space | own | shared with its process's other threads |
> | Communication | hard: through the OS | easy: shared variables |
> | A bug | stays in its process | can crash all its process's threads |
> | Create, switch | heavy: a new address space | light: CPU registers and a stack |

### Question 6

> [!NOTE]
>
> **Q. What resources are used when a thread is created?**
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

### Question 7

> [!NOTE]
>
> **Q. What are the five states of a process in a computer system? Please describe the relationships of these five process states.**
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

### Question 8

> [!NOTE]
>
> **Q. Describe the actions taken by a kernel to context-switch between processes.**
>
> ==**Context switch**==: save the running process's state into its PCB, load another's from its PCB.
>
> 1. **kernel entry** (HW) on an interrupt (timer), a syscall (I/O request) or a trap/exception
> 2. switch to the process's ==**kernel stack**==
> 3. **save** its CPU registers, uPC and B&B into its PCB, queue it as ready or waiting
> 4. the **scheduler** picks the next process
> 5. **load** that process's state from its PCB, **RTU** (`sret`): `PC = uPC`, user mode

### Question 9

> [!NOTE]
>
> **Q. Why does an operating system have both the user mode and the kernel mode for processes?**
>
> A bad program must not harm the OS or the other programs.
>
> - apps run in user mode, the OS in kernel mode
> - privileged operations in user mode cause an exception
> - apps reach privileged services only through syscalls
>
> **What are the advantages and disadvantages of the design?**
>
> - ➕
>   - **protection & isolation**: a bug or attack stays inside its process → reliability, security ↑
>   - **the OS keeps control**: only kernel mode programs the timer → fairness ↑
> - ➖
>   - **overhead**: a syscall costs far more than a function call
>   - **no direct HW access** for apps, even when faster
>   - **needs HW support**: a mode bit, privilege checks

### Question 10

> [!NOTE]
>
> **Q. Please list and describe three major activities of the operating system with regard to memory management, and three major activities of the operating system with regard to secondary storage management.**
>
> **Memory management**:
>
> 1. track who uses which memory
> 2. decide what moves in and out
> 3. allocate & free
>
> **Secondary storage management**:
>
> 1. manage free space
> 2. allocate storage
> 3. schedule the disk

### Question 15

> [!NOTE]
>
> **Q. What is Interrupt?**
>
> An external, asynchronous event: a device signals the CPU.
>
> The CPU stops the running program, runs a kernel handler.
>
> **When it happens**:
>
> - **timer**: the running process's time slice expires
> - **I/O device**: an operation completes or input arrives
>
> The same kernel entry also starts a **syscall** and a **trap/exception** (NULL dereference).
>
> **How the OS handles it**:
>
> In HW:
>
> 1. the CPU checks for interrupts after each instruction, reads the number $i$
> 2. kernel entry, with further interrupts disabled
>
> In the kernel:
>
> 3. the handler saves the CPU registers
> 4. it finds the source: **vectored** ($i$ selects the handler) or **polling** (it asks each device)
> 5. it services the device, e.g. wakes the waiting process
> 6. the OS may switch to another process
> 7. it restores that process's CPU registers, then `sret`
>
> **What are its usages?**
>
> 1. **I/O**: the CPU runs other work during the transfer
> 2. **timer**: the OS regains the CPU even from an infinite loop → preemption, fairness

### Question 16

> [!NOTE]
>
> **Q. How to use interrupt and polling mechanisms to do process manipulation?**
>
> - **Interrupt**: a device signals an event → the kernel acts at that moment.
>   - **timer**: context switch to another ready process → preemption
>   - **I/O completion**: the waiting process → ready
> - **Polling**: the CPU keeps reading a device's status register.
>   - ➕
>     - no context switch on very short waits
>   - ➖
>     - the CPU **busy-waits**

### Question 17

> [!NOTE]
>
> **Q. Why do we need Direct Memory Access (DMA) mechanism?**
>
> Without it, the CPU copies every byte. That is too costly for bulk data.
>
> ==**DMA**==: the device controller copies the whole block itself, without the CPU.
>
> - ➕
>   - one interrupt when the whole block is done
>   - the CPU runs other work meanwhile
>
> **How does DMA mechanism perform data transfer among memory and I/O devices?**
>
> The textbook's 6 steps, for a disk read of $C$ bytes into the buffer at address $X$:
>
> 1. the device driver is told to transfer disk data to the buffer at $X$
> 2. the driver tells the disk controller to transfer $C$ bytes from disk to the buffer at $X$
> 3. the disk controller initiates the DMA transfer
> 4. the disk controller sends each byte to the DMA controller
> 5. the DMA controller writes the bytes to the buffer: address ↑, $C$ ↓, until $C = 0$
> 6. $C = 0$ → the DMA controller interrupts the CPU: transfer complete
>
> Most device controllers today contain their own DMA controller.

### Question 23

> [!NOTE]
>
> **Q. Describe the Life Cycle of an I/O request.**
>
> A blocking `read` by P1, with P2 ready.
>
> **P1 asks:**
>
> 1. **library**: puts the syscall ID and args in registers, `ecall` → kernel entry
> 2. **kernel**: checks the args
> 3. **driver**: sends the request to the device controller, P1 → waiting
>
> **P2 runs:**
>
> 4. **scheduler**: context switch to P2
> 5. **device controller**: does the transfer, raises an **interrupt**
> 6. **handler**: P1 → ready, P2 resumes
>
> **P1 resumes:**
>
> 7. **scheduler**: context switch to P1
> 8. **kernel**: copies the data to P1's buffer, result in `a0`, `sret`
> 9. **library**: returns the result to the program

## CS162 Midterm 1 2026 Spring

> [!NOTE]
>
> **Q. Kernel mode differs from User mode in what way? (choose all that apply)**
>
> **A. The CPL (current processor level) is 0 in kernel mode and 3 in user mode for Intel processors.**
>
> **B. In Kernel mode, additional instructions become available, such as those that modify page table registers and those that enable/disable interrupts.**
>
> C. Specialized instructions for security-related operations (such as for AI acceleration) are only available from Kernel mode.
>
> **D. Control of I/O devices (such as the timer, or disk controllers) are only available from kernel mode.**
>
> **E. Pages marked as Kernel-mode in the PTEs are only available in kernel mode.** *(Berkeley CS162 Sp26 MT1)*
>
> - A ✅: x86 has 4 rings, 0 the most privileged: the kernel runs in ring 0, user code in ring 3
>   - RISC-V: S-mode, U-mode
> - B ✅: changing the page table pointer (`satp`) and disabling interrupts (`sstatus.SIE`) are privileged
> - C ❌: not part of dual mode: such instructions run in user mode
> - D ✅: direct HW access is privileged: a program could stop the timer, or write any disk block
> - E ✅: a user-mode access to a kernel-only page faults → kernel memory stays protected

> [!NOTE]
>
> **Q. Name three ways in which the processor can transition from user mode to kernel mode.** *(Berkeley CS162 Sp26 MT1)*
>
> 1. **syscall**: requested by the process (`ecall`)
> 2. **interrupt**: from a device (timer, network packet)
> 3. **trap/exception**: an instruction fails (segfault, divide by zero)
>
> **Can the user execute arbitrary code after the transition?**
>
> ❌: kernel entry jumps to a handler the OS put in the interrupt vector, never to an address the process picks.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT1, Sp24 MT1, Fa21 MT1, Fa20 MT1, Su20 Quiz1, Sp18 MT1, Fa17 MT2, Stanford CS111 Sp21 M1)*
>
> **The ISA could just as well split the syscall instruction in 2: one instruction sets the mode, another calls the handler at its kernel address.** ❌: a program could set kernel mode and keep running. `ecall` sets the mode and jumps to `stvec` in one HW step: no program knows a kernel address.
>
> **On a syscall, the processor looks at which syscall it is (`open`, `read`, `write`) to pick the entry of the interrupt vector.** ❌: all syscalls share one entry.
>
> **A syscall gets a pointer to a struct in user memory. The kernel checks the struct there, then copies it into kernel memory.** ❌: copy first. Another thread can change it.
>
> **With no syscalls, a program could never enter the kernel on purpose.** ❌: it can make an instruction fail.
>
> **When a process makes a syscall, the kernel must switch the active page table (`satp`) so the handler can reach kernel memory.** ❌: every page table also maps kernel space, faulting only in user mode → kernel entry alone makes it reachable.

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

> [!NOTE]
>
> **Q. Four threads each run this loop on one shared `int`, with no synchronization. `*v` starts at 0.**
>
> ```c
>     for (int i = 0; i < 10; i++)
>         *v = *v + 1;                 // load, add 1, store
> ```
>
> **What range can its final value take?** *(Berkeley CS162 Sp26 MT1, Sp24 MT1)*
>
> **2 to 40.**
>
> - 40: no increment is lost, $4 \times 10 = 40$
> - below 2 ❌:
>   1. each store writes 1 more than its thread loaded → every store writes at least 1
>   2. the final value is the last store, made by some thread in its last iteration
>   3. that thread's earlier stores precede its last load → the load reads some store's value, at least 1, never the initial 0
>   4. so the last store writes at least 2
>
> A schedule that ends at 2. Each row is the state: `*v`, each thread's iterations left and the value it has loaded.
>
> | `*v` | T1 | T2 | T3 | T4 | Next |
> |:-:|---|---|---|---|---|
> | 0 | **left** 10 | **left** 10 | **left** 10 | **left** 10 | **T1** loads, is switched out |
> | 29 | **left** 10<br>**loaded** 0 | **left** 1 | **left** 0 | **left** 0 | **T1** stores: every increment so far is lost<br>**T2** loads, is switched out |
> | 1 | **left** 9 | **left** 1<br>**loaded** 1 | **left** 0 | **left** 0 | |
> | 10 | **left** 0 | **left** 1<br>**loaded** 1 | **left** 0 | **left** 0 | **T2** stores: **T1**'s 9 increments are lost |
> | **2** | **left** 0 | **left** 0 | **left** 0 | **left** 0 | |

> [!NOTE]
>
> **Q. All `fork`s succeed.**
>
> ```c
>     int main(void) {
>         if (fork() == 0) {
>             fork();
>             exit(0);
>         }
>         if (wait(NULL) == -1) return 1;
>         if (wait(NULL) == -1) return 1;
>         return 0;
>     }
> ```
>
> **This program always returns 0.** *(Berkeley CS162 Sp26 MT1, Sp19 MT1)*
>
> ❌: it returns 1.
>
> | After | 100's children | 101's children | `wait` returns |
> |---|:-:|:-:|:-:|
> | **100** `fork()` | 101 | none | |
> | **101** `fork()` | 101 | 102 | |
> | **100** first `wait` | none | | 101 |
> | **100** second `wait` | none | | $-1$ → `return 1` |
>
> 102 is a grandchild of 100: it doesn't count.

> [!NOTE]
>
> **Q. Signals and termination:** *(Berkeley CS162 Sp26 MT1, Fa24 MT1, Sp19 MT1)*
>
> **(a) A process installs a `SIGINT` handler that doesn't call `exit`. Now it can't be terminated.**
>
> ❌: `SIGKILL` can't be caught.
>
> **(b) Which of these always terminate the running process?**
>
> **Receiving `SIGKILL`** ✅: its action can't be changed.
>
> A segmentation fault (`SIGSEGV`) ❌: a handler can catch it.
>
> An interrupt ❌: the handler returns, and the process resumes.
>
> A syscall ❌: it returns to the process, unless it is `exit`.
>
> **(c) A child sends `SIGKILL` to its parent. What happens to each, and can the parent prevent it?**
>
> The parent dies and can't prevent it. The child runs on as an **orphan**.
>
> **(d) In "Segmentation fault (core dumped)", "core dumped" means a CPU core is removed from the scheduling queue and restarted.**
>
> ❌: "core" is core memory, the RAM of early computers: the process's memory is written to a file on disk.

> [!NOTE]
>
> **Q. Which of the following are true about syscalls in Pintos? (choose all that apply)**
>
> A. User programs directly call the syscall functions in the file `src/userprog/syscall.c`.
>
> **B. Arguments passed into system calls must be validated before they are used.**
>
> C. Syscalls in Pintos are run in user mode.
>
> **D. The `wait` syscall returns the exit code of the child process specified in the argument to the function.**
>
> E. None of the above. *(Berkeley CS162 Sp26 MT1)*
>
> - A ❌: the process doesn't have the kernel function's address: it puts the syscall ID in `a7`, `ecall` traps to the kernel's handler
> - B ✅: the kernel can't trust user code: bad pointers, bad values
> - C ❌: they run in kernel mode
> - D ✅: Pintos's `wait(pid)` returns that child's exit code
>   - POSIX `wait(&status)` returns the PID, the exit code goes in `status`

> [!NOTE]
>
> **Q. stdout is a terminal, no call fails, and the child's PID is 1234.**
>
> ```c
>     int main(void) {
>         printf("Starting main\n");
>         int file_fd = open("test.txt", O_WRONLY | O_TRUNC | O_CREAT, 0666);
>         int new_fd = dup(STDOUT_FILENO);
>         dup2(file_fd, STDOUT_FILENO);
>         pid_t child_pid = fork();
>         if (child_pid != 0) {
>             wait(NULL);
>             printf("In parent\n");
>         } else {
>             dup2(new_fd, STDOUT_FILENO);
>             printf("In child\n");
>         }
>         printf("Ending main: %d\n", child_pid);
>     }
> ```
>
> **Where does each line go?** *(Berkeley CS162 Sp26 MT1, Sp19 MT1)*
>
> stdout is a terminal → line-buffered: each `\n` flushes to fd 1's target at that moment.
>
> | Step | Parent's<br>fd 1 | Child's<br>fd 1 | fd 3<br>`file_fd` | fd 4<br>`new_fd` | Next |
> |---|:-:|:-:|:-:|:-:|---|
> | `printf("Starting main\n")` | terminal | | | | `Starting main` → terminal |
> | `open(…)` returns 3 | terminal | | `test.txt` | | |
> | `dup(STDOUT_FILENO)` returns 4 | terminal | | `test.txt` | terminal | |
> | `dup2(file_fd, STDOUT_FILENO)` | `test.txt` | | `test.txt` | terminal | |
> | `fork()`: copies the fd table | `test.txt` | `test.txt` | `test.txt` | terminal | stdout's buffer is empty<br>**parent** waits |
> | **child**: `dup2(new_fd, STDOUT_FILENO)` | `test.txt` | terminal | `test.txt` | terminal | |
> | **child**: both `printf`s | `test.txt` | terminal | `test.txt` | terminal | `In child` → terminal<br>`Ending main: 0` → terminal |
> | **parent**: both `printf`s | `test.txt` | | `test.txt` | terminal | `In parent` → `test.txt`<br>`Ending main: 1234` → `test.txt` |
>
> | Terminal | `test.txt` |
> |---|---|
> | `Starting main`<br>`In child`<br>`Ending main: 0` | `In parent`<br>`Ending main: 1234` |

> [!NOTE]
>
> **Q. A thread pool queues tasks; each task `t` has a function `t->fn` and its arg `t->arg`.**
>
> **`get_task()` pops the first task, or returns NULL if the queue is empty.** *(Berkeley CS162 Fa25 MT1, Sp26 MT1)*
>
> **(a) Write the worker, with no busy waiting.**
>
> ```c
>     worker() {
>         while (1) {
>             lock(queue_mutex);
>             t = get_task();
>             while (t == NULL) {
>                 cond_wait(work_available, queue_mutex);
>                 t = get_task();
>             }
>             unlock(queue_mutex);
>             t->fn(t->arg);          // outside the lock: tasks run in parallel
>             free(t);
>         }
>     }
> ```
>
> **(b) Write `submit(t)`.**
>
> ```c
>     submit(t) {
>         lock(queue_mutex);
>         push_back(queue, t);
>         cond_signal(work_available);
>         unlock(queue_mutex);
>     }
> ```
>
> **(c) Tasks are very short and submitted often. What problem do `submit` and the workers have?**
>
> High **contention** on `queue_mutex`: threads spend their time waiting for it.
>
> **(d) A thread pool helps stop an overly popular website from crashing its servers.**
>
> ✅: fixed threads bound memory use, extra requests queue.

> [!NOTE]
>
> **Q. To pipe one program's output into another, process P1 creates a pipe, then forks P2. Which of these are true?** *(Berkeley CS162 Fa26 MT1, Sp26 MT1)*
>
> **The pipe's fds in P1 and P2 have the same numbers and refer to the same open file descriptions.** ✅: `fork` copies the fd table.
>
> P1 can safely keep its write end open while it waits for P2 to exit, if P2 closes its own write end and reads until EOF. ❌: EOF needs P1's write end closed → both hang.
>
> If P1 closes the read end and P2 the write end, P2 can pass data to P1. ❌: P1 writes, P2 reads.
>
> **It is acceptable for neither process to close any fd.** ✅: fine if no reader waits for EOF.

> [!NOTE]
>
> **Q. Why do we switch from the user's stack to a kernel stack when we enter the kernel (e.g. for a system call)?** *(Berkeley CS162 Sp26 MT1)*
>
> The kernel can't trust the user's stack to be valid → it switches to a stack it allocated itself.
>
> **What is the advantage of associating a unique kernel stack for each user thread?**
>
> The kernel can put the thread to sleep mid-syscall: its CPU registers go into its TCB, the TCB onto a wait queue.
>
> Woken, it continues exactly where it left off, its kernel stack intact.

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

> [!NOTE]
>
> **Q. Why didn't we do this?** *(slide question, Berkeley CS162 Fa23 MT1, Sp26 MT1, Sp25 MT1)*
>
> ```c
>     if (is_empty(&queue)) {
>         cond_wait(&buf_CV, &buf_lock);   // if empty, sleep
>     }
>     item = dequeue(&queue);              // get next item
> ```
>
> **Again, why the while loop? Is this busy waiting?**
>
> **Why `while`**: it depends on the type of scheduling.
>
> - Hoare: `if` is enough
> - Mesa: a woken thread only goes on the ready queue
>
> Another thread can "sneak in" first, here consumer C2:
>
> 1. C1: queue empty → `cond_wait`
> 2. Producer: enqueue, signal → C1 ready
> 3. C2: gets the lock first, dequeues → queue empty
> 4. C1 re-acquires the lock:
>    - `if`: dequeue on an empty queue ❌
>    - `while`: still empty → waits again ✅
>
> **Busy waiting**: ❌ each iteration sleeps in `cond_wait`.

> [!NOTE]
>
> **Q. Which of the following are true about condition variables? (choose all that apply)**
>
> **A. `cond_wait()` can only be used when holding the lock associated with the condition variable.**
>
> B. In practice, Hoare semantics are used more often than Mesa semantics.
>
> C. Mesa semantics will lead to busy waiting in `cond_wait()`.
>
> **D. Each condition variable has its own wait queue for sleeping threads.**
>
> E. All of the above. *(Berkeley CS162 Sp24 MT1, Sp26 MT1)*
>
> - A ✅: the monitor rule: hold the lock for every CV operation
> - B ❌: most OSes use Mesa, easier to implement: a signal just moves a waiter to the ready queue
> - C ❌: each pass of the `while` loop sleeps in `cond_wait`
> - D ✅: a CV is a queue of waiting threads
> - E ❌: B and C are false

> [!NOTE]
>
> **Q. With the lecture's code and FIFO CV queues, these requests all arrive while R1 and R2 are still reading:**
>
> **R1 R2 R3 W1 W2 R4 W3 R5 R6 W4 R7 W5 W6 R8 R9 R10 W7**
>
> **In what order are they processed? Put requests that run together in braces.** *(Berkeley CS162 Sp26 MT1, Sp22 MT1, Sp20 MT1)*
>
> Each row is the state before its last column: who, then how many, each queue head first.
>
> | `AR` | `WR`<br>on `ok_to_read` | `AW` | `WW`<br>on `ok_to_write` | Next |
> |---|---|---|---|---|
> | 0 | 0 | 0 | 0 | **R1**–**R3** arrive, `AW + WW = 0` → read |
> | **R1**–**R3** 3 | 0 | 0 | 0 | **W1** arrives, `AW + AR > 0` → sleeps |
> | **R1**–**R3** 3 | 0 | 0 | **W1** 1 | **W2**–**W7** arrive, `AW + AR > 0` → sleep<br>**R4**–**R10** arrive, `AW + WW > 0` → sleep |
> | **R1**–**R3** 3 | **R4**–**R10** 7 | 0 | **W1**–**W7** 7 | **R1**–**R3** finish, `AR = 0`, `WW > 0` → signals the head |
> | 0 | **R4**–**R10** 7 | **W1** 1 | **W2**–**W7** 6 | **W1**–**W6** exit in turn, `WW > 0` → each signals the head |
> | 0 | **R4**–**R10** 7 | **W7** 1 | 0 | **W7** exits, `WW = 0`, `WR > 0` → broadcasts |
> | **R4**–**R10** 7 | 0 | 0 | 0 | **R4**–**R10** finish, `WW = 0` → no signal |
>
> `{R1 R2 R3} W1 W2 W3 W4 W5 W6 W7 {R4 R5 R6 R7 R8 R9 R10}`

> [!NOTE]
>
> **Q. Requests must run in logical arrival order, with as many parallel reads as possible.**
>
> **The monitor is Mesa, with FIFO CV queues and only two CVs. A single `access_db(new_type)` serves both classes (0 = read, 1 = write); `lock` protects the state.** *(Berkeley CS162 Sp26 MT1, Sp24 MT2, Sp20 MT1)*
>
> ```c
>     access_db(int new_type) {
>         acquire(&lock);
>         if (num_stalled + num_on_deck > 0) {
>             num_stalled++;
>             cond_wait(&stall_queue, &lock);
>             num_stalled--;
>         }
>         while (num_accessing > 0 && (new_type == 1 || cur_type == 1)) {
>             num_on_deck++;
>             cond_wait(&on_deck_queue, &lock);
>             num_on_deck--;
>         }
>         num_accessing++;
>         cur_type = new_type;
>         cond_signal(&stall_queue);
>         release(&lock);
>
>         access_database(new_type);
>
>         acquire(&lock);
>         num_accessing--;
>         cond_signal(&on_deck_queue);
>         release(&lock);
>     }
> ```
>
> The 4 decisions:
>
> 1. waits while: a newcomer, anyone stalled or on deck (FIFO); the one on deck, `num_accessing > 0` and a write involved
> 2. state: `num_stalled`, `num_on_deck`, `num_accessing`, `cur_type`
> 3. CVs: `stall_queue` = the line, `on_deck_queue` = its head
> 4. wake: in → signal `stall_queue`, the next request steps up; out → signal `on_deck_queue`, the head re-checks
>
> - `if` at the stall: a `while` re-sleeps at the tail → out of order, and no one is left to signal: the line hangs
> - `while` on deck: every exit signals, compatible or not
> - the lecture's code fails: 1 CV per class loses the order between readers and writers

## CS162 Midterm 2 2026 Spring

> [!NOTE]
>
> **Q. A processor which provides "Precise Exceptions" is one in which (choose one):**
>
> A. Instructions after the one that caused the exception are allowed to progress while the exception is being handled, but they save a precise log of changes so that the operating system can merge updated instruction state with the post-exception state.
>
> B. Important exceptions are synchronous (always occurring at the same place in the instruction stream) as opposed to asynchronous. This helps during restart after the exception is handled.
>
> **C. At the time that an exception handler begins execution, there is a well-defined instruction address in the instruction stream for which all prior instructions have committed their results and no following instructions (including the excepting one) have modified processor state.**
>
> D. Allows the Operating System to disable out-of-order execution during critical sections of the user's program, thereby preventing instructions following an exception from being partially executed.
>
> E. There is never any ambiguity as to which type of exception occurred in the user's program. *(Berkeley CS162 Sp26 MT2)*
>
> C ✅: the definition: the uPC splits finished instructions from untouched ones → fix the cause, rerun the failed instruction.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2, Sp24 MT1, Sp24 MT2, Fa21 MT1, Sp19 MT1, Fa15 MT1)*
>
> **A child can send its parent the address of a stack variable through a pipe, so that both then use it by loads and stores.**
>
> ❌: the address is valid only in the child's address space.
>
> **It is possible for two processes to share information by reading and writing from a shared linked list.** ✅: map one shared page at the same virtual address in both, and keep the nodes and pointers inside it.
>
> **Each process has its own copy of the kernel's memory.** ❌: one kernel, shared by all processes.
>
> **After a child calls `exit(33)`, it stores 33 through the `status` pointer its parent passed to `wait`.** ❌: the kernel fills in `status` during `wait`.
>
> **A shell runs a program and waits for its result like this: it creates a thread, calls `exec` in that thread, and waits in the original thread.**
>
> ❌: `exec` replaces the **whole process**, all threads included.
>
> **Any two processes in a running system have a common ancestor (a process counts as its own ancestor).** ✅: all descend from the kernel's first task at boot, user processes through `init` (PID 1).
>
> **After the main thread calls `exit()`, explicitly or by returning from `main`, the other threads may run to completion before the process ends.**
>
> ❌: `exit` frees all the process's resources, all its threads included.
>
> **A process that calls `execv()` does not need to free any of its heap variables.** ✅: `exec` replaces the whole address space, heap included.
>
> **If a parent has several running threads at `fork()`, the child has several running threads right after.** ❌: the child has one thread, a copy of the one that called `fork`.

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

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2, Sp24 MT2, Stanford CS140 W99)*
>
> **Ten jobs of 100 ticks each never block. Raising RR's quantum from 10 to 20 ticks raises throughput.** ✅: half the switches.
>
> **With context switches that cost time, RR with any quantum has at least FCFS's throughput.** ❌: extra switches, so FCFS is the upper limit.
>
> **As the quantum grows, RR tends to SRTF.** ❌: to FCFS.
>
> **Ignoring the cost of switches, a longer quantum raises I/O utilization.** ❌: CPU-bound jobs hold the CPU longer, devices idle.

> [!NOTE]
>
> **Q. Five jobs are waiting to be run. Their expected running times are 10, 8, 6, 3, 1, and $\boldsymbol{X}$. In what order should they be run to minimize average completion time?**
>
> **State the scheduling algorithm that should be used AND the order in which the jobs should be run. HINT: Your answer will explicitly depend on $\boldsymbol{X}$.** *(Berkeley CS162 Sp26 MT2)*
>
> **SJF** (here = SRTF: all wait from the start): shortest first, $X$ in its place:
>
> | $\boldsymbol{X}$ | Order, by running time |
> |---|---|
> | $X \le 1$ | $X$, 1, 3, 6, 8, 10 |
> | $1 < X \le 3$ | 1, $X$, 3, 6, 8, 10 |
> | $3 < X \le 6$ | 1, 3, $X$, 6, 8, 10 |
> | $6 < X \le 8$ | 1, 3, 6, $X$, 8, 10 |
> | $8 < X \le 10$ | 1, 3, 6, 8, $X$, 10 |
> | $X > 10$ | 1, 3, 6, 8, 10, $X$ |

> [!NOTE]
>
> **Q. SRTF is the best preemptive scheduler an OS can implement, for average completion time.** *(Berkeley CS162 Sp26 MT2, Sp24 MT2, Sp19 MT2)*
>
> ❌: no OS can implement it: it needs future bursts.

> [!NOTE]
>
> **Q. Fill in the running job of each time slot under FCFS, SRTF and RR with $\boldsymbol{q = 1}$.**
>
> **In this RR, a new job enters at the head of the queue; an expired job goes to the tail.** *(Berkeley CS162 Sp26 MT2, Sp24 MT2, Sp20 MT1)*
>
> | Job | Arrival | CPU |
> |---|:-:|:-:|
> | A | 0 | 2 |
> | B | 1 | 5 |
> | C | 3 | 3 |
> | D | 6 | 3 |
> | E | 8 | 3 |
>
> FCFS: arrival order, each runs to its end.
>
> Each row is the state at time $t$, each job with its time left.
>
> SRTF, the ready jobs shortest first:
>
> | $\boldsymbol{t}$ | Ready | Next |
> |:-:|---|---|
> | 0 | **A** 2 | **B** arrives at 1 |
> | 1 | **A** 1<br>**B** 5 | |
> | 2 | **B** 5 | **C** arrives at 3, preempts **B** |
> | 3 | **C** 3<br>**B** 4 | **D** arrives at 6 |
> | 6 | **D** 3<br>**B** 4 | **E** arrives at 8 |
> | 8 | **D** 1<br>**E** 3<br>**B** 4 | |
> | 9 | **E** 3<br>**B** 4 | |
> | 12 | **B** 4 | **B** done at 16 |
>
> RR, the queue head first:
>
> | $\boldsymbol{t}$ | Queue<br>quantum 1 | Next |
> |:-:|---|---|
> | 0 | **A** 2 | **B** arrives at 1 → head |
> | 1 | **B** 5<br>**A** 1 | **C** arrives at 3 → head |
> | 3 | **C** 3<br>**B** 4 | **D** arrives at 6 → head |
> | 6 | **D** 3<br>**B** 3<br>**C** 1 | **E** arrives at 8 → head |
> | 8 | **E** 3<br>**C** 1<br>**D** 2<br>**B** 2 | **C** done at 10 |
> | 12 | **E** 2<br>**D** 1<br>**B** 1 | **D** done at 14 |
> | 15 | **E** 1 | **E** done at 16 |
>
> | Slot | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
> |---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|
> | FCFS | A | A | B | B | B | B | B | C | C | C | D | D | D | E | E | E |
> | SRTF | A | A | B | C | C | C | D | D | D | E | E | E | B | B | B | B |
> | RR | A | B | A | C | B | C | D | B | E | C | D | B | E | D | B | E |

> [!NOTE]
>
> **Q. Consider a system implementing multilevel queue scheduling. What strategy can a computer user employ to maximize the amount of CPU time allocated to the user's process?** *(textbook 6.22, Berkeley CS162 Sp26 MT2, Sp24 MT2)*
>
> **Give up the CPU just before the quantum expires**, e.g. with a meaningless I/O.
>
> It stays in a high queue.

> [!NOTE]
>
> **Q. Which of the following is true about a multi-level feedback queue (MLFQ)? (choose all that apply):**
>
> A. Starvation is never a problem for a MLFQ.
>
> **B. Short-running tasks are given higher priority.**
>
> **C. A MLFQ is an approximation of shortest remaining time first.**
>
> **D. A MLFQ is less fair than round robin, where "fair" is with respect to CPU time.**
>
> **E. One way to keep a job's priority high in a MLFQ is to insert a bunch of short sleep operations.** *(Berkeley CS162 Sp26 MT2)*
>
> - A ❌: new jobs keep the top queue busy → the lower queues starve
> - B ✅: they finish in the top queues
> - C ✅: long jobs sink, short ones stay on top
> - D ✅: long jobs run only when the upper queues are empty
> - E ✅: a countermeasure: the job never uses up its quantum, so it keeps its level

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2)*
>
> **The lottery scheduler prevents CPU starvation by assigning at least one ticket to each scheduled thread.** ✅: each ticket has a chance in every draw.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp24 MT2, Sp26 MT2)*
>
> **Because the CFS scheduler uses the same mechanism to choose the next running thread regardless of whether a thread is interactive or computational, it has poor interactive behavior.** ❌: interactive threads sleep a lot → small `vruntime` → they run first when they wake.
>
> **In Linux CFS, sleeping threads do not accumulate `vruntime`, and as a result will be lower prioritized when they wake up.** ❌: the smallest `vruntime` runs first → they are higher prioritized.

> [!NOTE]
>
> **Q. Earliest Deadline First (EDF) scheduling has an important advantage over other scheduling schemes discussed in class because (choose all that apply):**
>
> **A. The EDF scheduler can be used to provide guaranteed fractions of the CPU to non-real-time tasks while still meeting deadlines for hard real-time tasks.**
>
> **B. It can allocate 100% of processor cycles to real-time periodic tasks while still providing a guarantee of meeting real-time deadlines.**
>
> C. It can operate non-preemptively and is thus simpler than many other scheduling schemes.
>
> D. When combined with out-of-order execution, EDF can guarantee that deadlines are met even if the processor pipeline is overcommitted (more than 100% utilized), unlike the RMS scheduler.
>
> E. None of the above *(Berkeley CS162 Sp26 MT2)*
>
> - A ✅: a task $(P, C)$ is a guaranteed share $\frac{C}{P}$ of the CPU → reserve one for non-real-time work
> - B ✅: every deadline is met up to $\sum_{i=1}^{n} \frac{C_i}{D_i} = 1$
> - C ❌: EDF is preemptive
> - D ❌: no scheduler makes up for over 100% utilization
> - E ❌: A, B hold

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2)*
>
> **The Rate Monotonic Scheduler (RMS) takes deadlines into account at runtime to help provide real-time guarantees.** ❌: fixed priorities by period; the guarantee is checked before running: $U \le n\left(2^{1/n} - 1\right)$.

> [!NOTE]
>
> **Q. Priority donation, with a larger number for a higher priority. A (1) holds lock L1. Then, in order:**
>
> 1. **B (50), which holds lock L2, waits for L1**
> 2. **C (100) waits for L2**
> 3. **D (80) waits for L1**
> 4. **A releases L1**
>
> **Give the effective priorities of A and B after each step.** *(Berkeley CS162 Fa24 MT2, Fa23 MT2, Sp26 MT2)*
>
> Each row is the state after that step: each lock with its holder's own priority, then each waiter's effective priority.
>
> | After | L1 | L2 | A | B | Next |
> |:-:|---|---|:-:|:-:|---|
> | start | **A** 1 | **B** 50 | 1 | 50 | |
> | 1 | **A** 1<br>← **B** 50 | **B** 50 | max(1, 50) = 50 | 50 | chain: **C**'s 100 reaches **A** through **B** |
> | 2 | **A** 1<br>← **B** 100 | **B** 50<br>← **C** 100 | max(1, 100) = 100 | max(50, 100) = 100 | |
> | 3 | **A** 1<br>← **B** 100<br>← **D** 80 | **B** 50<br>← **C** 100 | max(1, 100, 80) = 100 | max(50, 100) = 100 | highest waiter gets L1: **B** 100 > **D** 80 |
> | 4 | **B** 50<br>← **D** 80 | **B** 50<br>← **C** 100 | 1 | max(50, 80, 100) = 100 | |

> [!NOTE]
>
> **Q. Suppose that we have the following resources: A, B, C and threads T1, T2, T3, T4. The total number of each resource is:**
>
> | A | B | C |
> |:-:|:-:|:-:|
> | 12 | 9 | 12 |
>
> **Further, assume that the processes have the following current allocations and maximum requirements:** *(Berkeley CS162 Sp26 MT2)*
>
> | Thread | Allocation<br>A B C | Max<br>A B C |
> |---|:-:|:-:|
> | T1 | 2 1 3 | 4 3 4 |
> | T2 | 1 2 3 | 5 3 3 |
> | T3 | 5 4 3 | 6 4 3 |
> | T4 | 2 1 2 | 4 1 2 |
>
> **(a) Is the system in a *safe* state? In making this conclusion, you must show all your steps, intermediate matrices, etc.**
>
> Available = Total − Allocation $= (12, 9, 12) - (10, 8, 11) = (2, 1, 1)$.
>
> $[Need] = [Max] - [Alloc]$:
>
> | | A | B | C |
> |---|:-:|:-:|:-:|
> | T1 | 2 | 2 | 1 |
> | T2 | 4 | 1 | 0 |
> | T3 | 1 | 0 | 0 |
> | T4 | 2 | 0 | 0 |
>
> ✅: safe sequence ⟨T3, T4, T1, T2⟩:
>
> | Thread | Need | ≤ Available? | + Allocation | Available after |
> |---|:-:|:-:|:-:|:-:|
> | start | | | | (2, 1, 1) |
> | **T1** | (2, 2, 1) | ❌: **B** 2 > 1 | | (2, 1, 1) |
> | **T2** | (4, 1, 0) | ❌: **A** 4 > 2 | | (2, 1, 1) |
> | **T3** | (1, 0, 0) | ✅ | (5, 4, 3) | (7, 5, 4) |
> | **T4** | (2, 0, 0) | ✅ | (2, 1, 2) | (9, 6, 6) |
> | **T1** | (2, 2, 1) | ✅ | (2, 1, 3) | (11, 7, 9) |
> | **T2** | (4, 1, 0) | ✅ | (1, 2, 3) | (12, 9, 12) |
>
> **(b) Assuming the allocations in (a), suppose that T1 asks for 2 more copies of A. Can the system grant this or not? Explain.**
>
> ❌:
>
> 1. (2, 0, 0) ≤ Need (2, 2, 1) and ≤ Available (2, 1, 1)
> 2. pretend:
>    - Available = (2, 1, 1) − (2, 0, 0) = (0, 1, 1)
>    - T1's Allocation = (2, 1, 3) + (2, 0, 0) = (4, 1, 3)
>    - T1's Need = (2, 2, 1) − (2, 0, 0) = (0, 2, 1)
> 3. scan:
>
> | Thread | Need | ≤ Available? | + Allocation | Available after |
> |---|:-:|:-:|:-:|:-:|
> | start | | | | (0, 1, 1) |
> | **T1** | (0, 2, 1) | ❌: **B** 2 > 1 | | (0, 1, 1) |
> | **T2** | (4, 1, 0) | ❌: **A** 4 > 0 | | (0, 1, 1) |
> | **T3** | (1, 0, 0) | ❌: **A** 1 > 0 | | (0, 1, 1) |
> | **T4** | (2, 0, 0) | ❌: **A** 2 > 0 | | (0, 1, 1) |
>
> No thread can finish → unsafe → undo, T1 waits.
>
> **(c) Assuming the allocations in (a), what is the maximum number of additional copies of resources (A, B, and C) that T1 can be granted in a single request without risking deadlock? Explain.**
>
> **(1, 1, 1)**:
>
> - B, C: Available holds only 1 of each
> - A: 2 is unsafe by (b), and more B or C leaves even less
> - (1, 1, 1) is safe: Available = (1, 0, 0), T1's Allocation = (3, 2, 4), T1's Need = (1, 1, 0)
>
> | Thread | Need | ≤ Available? | + Allocation | Available after |
> |---|:-:|:-:|:-:|:-:|
> | start | | | | (1, 0, 0) |
> | **T1** | (1, 1, 0) | ❌: **B** 1 > 0 | | (1, 0, 0) |
> | **T2** | (4, 1, 0) | ❌: **A** 4 > 1 | | (1, 0, 0) |
> | **T3** | (1, 0, 0) | ✅ | (5, 4, 3) | (6, 4, 3) |
> | **T4** | (2, 0, 0) | ✅ | (2, 1, 2) | (8, 5, 5) |
> | **T1** | (1, 1, 0) | ✅ | (3, 2, 4) | (11, 7, 9) |
> | **T2** | (4, 1, 0) | ✅ | (1, 2, 3) | (12, 9, 12) |
>
> **(d) With T1's maximum (4, 9, 4) and T4's (4, 8, 2) instead: is the system in a safe state? If "yes", show a non-blocking sequence of thread executions. Otherwise, provide a proof that the system is unsafe. Show your work and justify each step of your answer.** *(Berkeley CS162 Sp24 MT2)*
>
> Need: T1 (2, 8, 1), T4 (2, 7, 0), T2 and T3 as in (a).
>
> ✅: safe sequence ⟨T3, T2, T4, T1⟩:
>
> | Thread | Need | ≤ Available? | + Allocation | Available after |
> |---|:-:|:-:|:-:|:-:|
> | start | | | | (2, 1, 1) |
> | **T1** | (2, 8, 1) | ❌: **B** 8 > 1 | | (2, 1, 1) |
> | **T2** | (4, 1, 0) | ❌: **A** 4 > 2 | | (2, 1, 1) |
> | **T3** | (1, 0, 0) | ✅ | (5, 4, 3) | (7, 5, 4) |
> | **T4** | (2, 7, 0) | ❌: **B** 7 > 5 | | (7, 5, 4) |
> | **T1** | (2, 8, 1) | ❌: **B** 8 > 5 | | (7, 5, 4) |
> | **T2** | (4, 1, 0) | ✅ | (1, 2, 3) | (8, 7, 7) |
> | **T4** | (2, 7, 0) | ✅ | (2, 1, 2) | (10, 8, 9) |
> | **T1** | (2, 8, 1) | ✅ | (2, 1, 3) | (12, 9, 12) |

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa22 MT2, Sp24 MT2, Su21 MT1, Fa20 MT2, Fa21 MT2, Su20 Quiz2, Sp26 MT2, Sp19 MT2, Waterloo CS350 S14, UT CS372H Sp11)*
>
> **Only two threads exist, H (high) and L (low). H blocks on a lock that L holds, so the system needs priority donation.** ❌: L, the only ready thread, runs and releases.
>
> **A preemptive CPU scheduler eliminates deadlock.** ❌: a preempted thread keeps its locks.
>
> **A thread that avoids hold and wait can never be involved in a deadlock.** ❌: it can block on a deadlocked thread's lock.
>
> **Acquiring mutexes in one fixed order guarantees no deadlock.** ❌: threads can wait on condition variables.
>
> **If the banker's algorithm finds a grant safe, every thread will eventually finish.** ❌: a thread can loop forever.

## CS162 Midterm 1 2024 Spring

> [!NOTE]
>
> **Q. Which of the following statements about Base&Bound style address translation are true? (choose all that apply)**
>
> A. Base&Bound cannot protect kernel memory from being read by user programs.
>
> **B. Sharing memory between processes is difficult.**
>
> C. Context switches incur a much higher overhead compared to use of a page table.
>
> **D. Base&Bound will lead to external fragmentation.**
>
> **E. With Base&Bound, each process can have its own version of address "0".** *(Berkeley CS162 Sp24 MT1)*
>
> - A ❌: the HW checks every user-mode address against B&B → kernel memory is out of reach
> - B ✅: regions don't overlap
> - C ❌: a switch reloads Base and Bound, as cheap as reloading `satp`
> - D ✅: regions differ in size → free memory breaks into unusable holes
> - E ✅: translated on the fly, each process's virtual 0 maps to its own Base

> [!NOTE]
>
> **Q. What are some things that can cause a transfer from user mode to kernel mode? (choose all that apply)**
>
> **A. User code divides by zero.**
>
> **B. The user executes a system call.**
>
> **C. A packet is received from the network.**
>
> **D. The application uses `malloc()` to allocate memory from the heap.**
>
> **E. The timer goes off.** *(Berkeley CS162 Sp24 MT1)*
>
> - A ✅: a trap/exception, as the slides count it (RISC-V's `div` returns $-1$ instead)
> - B ✅: a syscall
> - C ✅: the network card's interrupt
> - D ✅: when its heap is full, `malloc` grows it with `sbrk`, a syscall
> - E ✅: the timer interrupt
>
> The same test on other operations:
>
> - `open` ✅: a syscall, on every call
> - NULL dereference ✅: page 0 is unmapped → trap
> - integer overflow ❌: `add` wraps around, no trap
> - `fread` ✅ only when its buffer is empty: then it calls `read`

> [!NOTE]
>
> **Q. What is a system call.** *(review list, Berkeley CS162 Sp24 MT1)*
>
> The process requests a system service it may not perform itself (`read`, `fork`, `exit`).
>
> **How does OS switch between user mode and kernel mode?**
>
> User → kernel:
>
> 1. the program calls the library function, e.g. `read()`, in user mode
> 2. the library marshals the syscall ID in `a7`, the args in `a0`–`a5`
> 3. it executes `ecall`
> 4. kernel entry (HW): uPC → `sepc`, event number → `scause`, S-mode, jump to `stvec`
>
> In the kernel:
>
> 5. the handler saves the CPU registers on the kernel stack
> 6. it indexes the system-call table with `a7`, checks the args, runs the service
> 7. it puts the result in `a0`, adds 4 to `sepc`, restores the other CPU registers
>
> Kernel → user:
>
> 8. `sret` restores the uPC from `sepc`, sets user mode
> 9. the library returns the result to the program

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT1, Sp24 MT1, Fa21 MT1, Fa20 MT1, Su20 Quiz1, Sp18 MT1, Fa17 MT2, Stanford CS111 Sp21 M1)*
>
> **The ISA could just as well split the syscall instruction in 2: one instruction sets the mode, another calls the handler at its kernel address.** ❌: a program could set kernel mode and keep running. `ecall` sets the mode and jumps to `stvec` in one HW step: no program knows a kernel address.
>
> **On a syscall, the processor looks at which syscall it is (`open`, `read`, `write`) to pick the entry of the interrupt vector.** ❌: all syscalls share one entry.
>
> **A syscall gets a pointer to a struct in user memory. The kernel checks the struct there, then copies it into kernel memory.** ❌: copy first. Another thread can change it.
>
> **With no syscalls, a program could never enter the kernel on purpose.** ❌: it can make an instruction fail.
>
> **When a process makes a syscall, the kernel must switch the active page table (`satp`) so the handler can reach kernel memory.** ❌: every page table also maps kernel space, faulting only in user mode → kernel entry alone makes it reachable.

> [!NOTE]
>
> **Q. What is Interrupt?** *(past final, review list, review session, Berkeley CS162 Sp24 MT1)*
>
> An external, asynchronous event: a device signals the CPU.
>
> The CPU stops the running program, runs a kernel handler.
>
> **When it happens**:
>
> - **timer**: the running process's time slice expires
> - **I/O device**: an operation completes or input arrives
>
> The same kernel entry also starts a **syscall** and a **trap/exception** (NULL dereference).
>
> **How the OS handles it**:
>
> In HW:
>
> 1. the CPU checks for interrupts after each instruction, reads the number $i$
> 2. kernel entry, with further interrupts disabled
>
> In the kernel:
>
> 3. the handler saves the CPU registers
> 4. it finds the source: **vectored** ($i$ selects the handler) or **polling** (it asks each device)
> 5. it services the device, e.g. wakes the waiting process
> 6. the OS may switch to another process
> 7. it restores that process's CPU registers, then `sret`
>
> **What are its usages?**
>
> 1. **I/O**: the CPU runs other work during the transfer
> 2. **timer**: the OS regains the CPU even from an infinite loop → preemption, fairness
>
> **What does the interrupt controller do?**
>
> ==**Interrupt controller**== (RISC-V: the PLIC): HW between the devices and the CPU.
>
> 1. lets the OS **enable or disable** each interrupt on its own
> 2. **prioritizes** the enabled ones when several are raised at once → the CPU gets one number $i$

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

> [!NOTE]
>
> **Q. Four threads each run this loop on one shared `int`, with no synchronization. `*v` starts at 0.**
>
> ```c
>     for (int i = 0; i < 10; i++)
>         *v = *v + 1;                 // load, add 1, store
> ```
>
> **What range can its final value take?** *(Berkeley CS162 Sp26 MT1, Sp24 MT1)*
>
> **2 to 40.**
>
> - 40: no increment is lost, $4 \times 10 = 40$
> - below 2 ❌:
>   1. each store writes 1 more than its thread loaded → every store writes at least 1
>   2. the final value is the last store, made by some thread in its last iteration
>   3. that thread's earlier stores precede its last load → the load reads some store's value, at least 1, never the initial 0
>   4. so the last store writes at least 2
>
> A schedule that ends at 2. Each row is the state: `*v`, each thread's iterations left and the value it has loaded.
>
> | `*v` | T1 | T2 | T3 | T4 | Next |
> |:-:|---|---|---|---|---|
> | 0 | **left** 10 | **left** 10 | **left** 10 | **left** 10 | **T1** loads, is switched out |
> | 29 | **left** 10<br>**loaded** 0 | **left** 1 | **left** 0 | **left** 0 | **T1** stores: every increment so far is lost<br>**T2** loads, is switched out |
> | 1 | **left** 9 | **left** 1<br>**loaded** 1 | **left** 0 | **left** 0 | |
> | 10 | **left** 0 | **left** 1<br>**loaded** 1 | **left** 0 | **left** 0 | **T2** stores: **T1**'s 9 increments are lost |
> | **2** | **left** 0 | **left** 0 | **left** 0 | **left** 0 | |

> [!NOTE]
>
> **Q. What is a critical section and what is the role of locking in enforcing correct behavior for a multithreaded program?** *(Berkeley CS162 Sp24 MT1)*
>
> - **Critical section**: code exactly one thread can execute at once.
>   - it must run as a unit: interleaved with another thread, the result can be wrong
> - **Lock**: only one thread can hold it → only one thread inside
>   - `acquire()` on entry, `release()` on exit

> [!NOTE]
>
> **Q. What is Copy-on-Write?** *(review list, Berkeley CS162 Sp24 MT1)*
>
> ==**Copy-on-write (COW)**==: after `fork`, parent and child **share the same physical memory**.
>
> - memory is shared in ==**pages**== (fixed-size blocks), marked read-only
> - a write traps → the OS copies **just that page** for the writer
> - pages never written are never copied
>
> → `fork` is cheap
>
> The page table itself is still copied → `fork`'s time grows with the memory size.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2, Sp24 MT1, Sp24 MT2, Fa21 MT1, Sp19 MT1, Fa15 MT1)*
>
> **A child can send its parent the address of a stack variable through a pipe, so that both then use it by loads and stores.**
>
> ❌: the address is valid only in the child's address space.
>
> **It is possible for two processes to share information by reading and writing from a shared linked list.** ✅: map one shared page at the same virtual address in both, and keep the nodes and pointers inside it.
>
> **Each process has its own copy of the kernel's memory.** ❌: one kernel, shared by all processes.
>
> **After a child calls `exit(33)`, it stores 33 through the `status` pointer its parent passed to `wait`.** ❌: the kernel fills in `status` during `wait`.
>
> **A shell runs a program and waits for its result like this: it creates a thread, calls `exec` in that thread, and waits in the original thread.**
>
> ❌: `exec` replaces the **whole process**, all threads included.
>
> **Any two processes in a running system have a common ancestor (a process counts as its own ancestor).** ✅: all descend from the kernel's first task at boot, user processes through `init` (PID 1).
>
> **After the main thread calls `exit()`, explicitly or by returning from `main`, the other threads may run to completion before the process ends.**
>
> ❌: `exit` frees all the process's resources, all its threads included.
>
> **A process that calls `execv()` does not need to free any of its heap variables.** ✅: `exec` replaces the whole address space, heap included.
>
> **If a parent has several running threads at `fork()`, the child has several running threads right after.** ❌: the child has one thread, a copy of the one that called `fork`.

> [!NOTE]
>
> **Q. Your friend tells you that they can open a file once but read it twice. Although you are skeptical, you decide to give it a try.**
>
> **Without utilizing another call to `open`, finish the following `double_read()` function. This function should read the specified file twice, storing the appended result as a duplicated, null-terminated string in the given buffer `buffer`.**
>
> **Note: You must actually `read()` the file contents twice – do not just copy the data after reading the file once!**
>
> **In the following, assume that all system calls succeed and that the buffer is big enough to hold the result. Read the file in a maximum of `CHUNK_SIZE` bytes at a time.**
>
> **While you do not necessarily need to use every line here, you are also not allowed to add semicolons to existing lines.** *(Berkeley CS162 Sp24 MT1)*
>
> ```c
>     #define CHUNK_SIZE 1024
>     void double_read(char *filename, char *buffer) {
>         int fd = open(filename, O_RDONLY);
>         int offset = 0;
>         int bytesread;
>         for (int pass = 0; pass < 2; pass++) {
>             while (1) {
>                 bytesread = read(fd, buffer + offset, CHUNK_SIZE);
>                 if (bytesread == 0) break;           // EOF
>                 offset += bytesread;                 // a short count is fine
>             }
>             lseek(fd, 0, SEEK_SET);                  // offset back to byte 0
>         }
>         *(buffer + offset) = '\0';                   // read adds no '\0'
>         close(fd);
>     }
> ```

> [!NOTE]
>
> **Q. The "high-level" file I/O interface (i.e `fopen()`, `fclose()`, `fread()`, `fwrite()`, and other associated functions) is often called the "streaming I/O interface" in contrast to the "low-level" interface (i.e. `open()`, `close()`, `read()`, `write()`).**
>
> **Why is this terminology/distinction appropriate? (Hint: start by explaining what a streaming communication pattern might is).** *(Berkeley CS162 Sp24 MT1)*
>
> - **Streaming pattern**: a long **sequential** run of reads or writes through a file, as opposed to random access.
> - The key difference: the high-level interface has a **user-space buffer**.
>   - a stream of small `fread`s or `fwrite`s → a few large `read`s or `write`s → faster
>   - pays off only for a sequential **stream**: random access leaves the buffer unused

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Su20 Quiz1, Fa24 MT1, Sp25 MT1, Sp24 MT1, Fa20 MT1, Fa25 MT1)*
>
> **You read the first 10 bytes of a large file right after opening it. `fread` and `read` copy the data the same number of times on its way to your array.** ❌: `read` copies once, `fread` twice.
>
> **Not every call to `fread` must call `read` to get the file's data.** ✅: `fread` serves from its user-space buffer, calls `read` only when the buffer is empty.
>
> **A process that reads a file through a `FILE *` has the data buffered twice: in the kernel and in its own address space.** ✅: the kernel's and the `FILE`'s.
>
> **One fd number can refer to different files in different threads of a process.** ❌: threads share one fd table.
>
> **After `exec`, a process can still read and write the fds it had open, though its address space was replaced.** ✅: the fd table is kernel state.
>
> **One fd number can refer to different files in different processes.** ✅: each process has its own fd table.
>
> **A user program can't overwrite the reserved fds 0, 1 and 2 (stdin, stdout, stderr).** ❌: `dup2` reassigns them.
>
> **Open file descriptions keep track of the file offset.** ✅: `f_pos`, so successive `read`s walk through the file.
>
> **An `lseek()` in one process can change another process's writing position.** ✅: after `fork`, both fds share one description and its offset.
>
> **Right after `fork()`, the child's fd table points to duplicated open file descriptions.** ❌: the fds are copied, the descriptions aliased.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp20 MT1, Sp24 MT1, Fa26 MT1, Su20 Quiz1, Su21 MT1, Fa15 MT1, Fa20 MT1)*
>
> **One server IP address and port can serve many clients at once, even two browser tabs on one machine, and their streams never mix.** ✅: the tabs differ in **source port**.
>
> **A client talks to the server by `read` and `write` on the fd from `socket`.** ✅: after `connect`.
>
> **A server talks to a client by `read` and `write` on the fd from `socket`.** ❌: use the new fd from `accept`.
>
> **A network server calls `bind` on a socket, then calls `listen` in a loop to wait for new clients.** ❌: `listen` once, `accept` in the loop.

> [!NOTE]
>
> **Q. In UNIX, Pipes are implemented with a buffer in user space.** *(Berkeley CS162 Sp24 MT1)*
>
> ❌: `pipe()` is a syscall, and the buffer is a queue in the kernel.

> [!NOTE]
>
> **Q. In PintOS, every "user thread" has a chunk of memory that serves as a user-level stack and that is matched one-for-one with a corresponding kernel stack in kernel-protected memory.**
>
> **What is true about this arrangement (choose all that apply)**
>
> **A. When a user-thread makes a system call that must block (e.g. a read to a file that must be retrieved from disk), the user thread can be put to sleep at any time by pushing CPU state onto its kernel stack and putting that stack onto an appropriate wait queue inside the kernel.**
>
> B. The kernel stack is often identified in figures as a "kernel thread" because it represents an independent computational entity that can run at the same time as the user thread.
>
> C. The kernel stack can grow to an arbitrary size (on demand) using virtual memory.
>
> **D. The kernel gains safety by the presence of the kernel stack because it does not have to rely on the correctness of the user's stack pointer register for correct behavior.**
>
> E. None of the above. *(Berkeley CS162 Sp24 MT1)*
>
> - A ✅: the kernel stack holds all the thread's state in the kernel → queue it, resume it later where it left off
> - B ❌: one thread, running in user mode or kernel mode, never both at once
> - C ❌: small and fixed, since the kernel never recurses deeply. Pintos: one 4 KB page, TCB included
> - D ✅: the user's SP may be invalid or too small, and other threads could corrupt a stack in user space
> - E ❌: A and D hold

> [!NOTE]
>
> **Q. What was the problem with the Therac-25 radiation therapy machine? Your answer should involve one of the topics of the class.** *(Berkeley CS162 Sp24 MT1)*
>
> - it gave **radiation overdoses** that killed several patients
> - cause: a **race condition**: an operator typing fast at the console interrupted the moving of the parts that set the radiation type and dose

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
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Fa20 MT1, Sp24 MT1, UT Austin CS395T F10)*
>
> **With a monitor, a thread must release the lock itself before it sleeps on a CV.** ❌: `cond_wait` releases it.
>
> **After waking, a thread must re-acquire the lock itself.** ❌: `cond_wait` re-acquires it.
>
> **Sleeping inside a critical section needs special HW to avoid deadlock.** ❌: a sleeping thread holds no lock.
>
> **A thread returns from `cond_wait` although no thread called `cond_signal` or `cond_broadcast`: the implementation has a bug.** ❌: spurious wakeups are allowed.

> [!NOTE]
>
> **Q. Which of the following are true about condition variables? (choose all that apply)**
>
> **A. `cond_wait()` can only be used when holding the lock associated with the condition variable.**
>
> B. In practice, Hoare semantics are used more often than Mesa semantics.
>
> C. Mesa semantics will lead to busy waiting in `cond_wait()`.
>
> **D. Each condition variable has its own wait queue for sleeping threads.**
>
> E. All of the above. *(Berkeley CS162 Sp24 MT1, Sp26 MT1)*
>
> - A ✅: the monitor rule: hold the lock for every CV operation
> - B ❌: most OSes use Mesa, easier to implement: a signal just moves a waiter to the ready queue
> - C ❌: each pass of the `while` loop sleeps in `cond_wait`
> - D ✅: a CV is a queue of waiting threads
> - E ❌: B and C are false

> [!NOTE]
>
> **Q. Sellers and buyers of a stock meet in a monitor. A seller queues a sell request, then waits on the CV `sellwait` until its request's `waiting_sell` is 0. A buyer takes shares from the requests in order and broadcasts on `sellwait` when it empties one.**
>
> **Suppose that many sellers show up all at once, before buyers arrive. Then, suppose buyers arrive one at a time. Although still correct, the above solution will incur a lot of scheduler overhead. Explain the problem in three sentences or less and how you would fix it.** *(Berkeley CS162 Sp24 MT1)*
>
> - **Problem**: each emptied request **broadcasts** → **all** sellers wake, all but one find shares left and sleep again
>   - broadcast, not signal: a signal may wake the wrong seller
> - **Fix**: a **CV in each sell request** → the buyer signals only the seller whose request it emptied

## CS162 Midterm 2 2024 Spring

> [!NOTE]
>
> **Q. Name two differences between interrupts and synchronous exceptions (such as page faults)? Provide only one sentence per difference:** *(Berkeley CS162 Sp24 MT2)*
>
> | | Interrupt | Trap/exception |
> |---|---|---|
> | Event | external, asynchronous: between any two instructions | internal, synchronous: at the same instruction on every run |
> | Can be disabled | ✅: `sstatus.SIE` | ❌ |
> | Resumes at | the next instruction | the failed instruction, if fixed |

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2, Sp24 MT1, Sp24 MT2, Fa21 MT1, Sp19 MT1, Fa15 MT1)*
>
> **A child can send its parent the address of a stack variable through a pipe, so that both then use it by loads and stores.**
>
> ❌: the address is valid only in the child's address space.
>
> **It is possible for two processes to share information by reading and writing from a shared linked list.** ✅: map one shared page at the same virtual address in both, and keep the nodes and pointers inside it.
>
> **Each process has its own copy of the kernel's memory.** ❌: one kernel, shared by all processes.
>
> **After a child calls `exit(33)`, it stores 33 through the `status` pointer its parent passed to `wait`.** ❌: the kernel fills in `status` during `wait`.
>
> **A shell runs a program and waits for its result like this: it creates a thread, calls `exec` in that thread, and waits in the original thread.**
>
> ❌: `exec` replaces the **whole process**, all threads included.
>
> **Any two processes in a running system have a common ancestor (a process counts as its own ancestor).** ✅: all descend from the kernel's first task at boot, user processes through `init` (PID 1).
>
> **After the main thread calls `exit()`, explicitly or by returning from `main`, the other threads may run to completion before the process ends.**
>
> ❌: `exit` frees all the process's resources, all its threads included.
>
> **A process that calls `execv()` does not need to free any of its heap variables.** ✅: `exec` replaces the whole address space, heap included.
>
> **If a parent has several running threads at `fork()`, the child has several running threads right after.** ❌: the child has one thread, a copy of the one that called `fork`.

> [!NOTE]
>
> **Q. Monitors and semaphores can each be built from the other, under Mesa scheduling.** *(Berkeley CS162 Sp19 MT1, Sp24 MT2, Fa26 MT1)*
>
> **(a) Build a semaphore from a lock and a CV.**
>
> ```c
>     P(sem_t *s) {
>         acquire(&s->lock);
>         while (s->value == 0) {
>             cond_wait(&s->cv, &s->lock);
>         }
>         s->value--;
>         release(&s->lock);
>     }
>
>     V(sem_t *s) {
>         acquire(&s->lock);
>         s->value++;
>         cond_signal(&s->cv);
>         release(&s->lock);
>     }
> ```
>
> **(b) Build a lock from a semaphore.**
>
> A semaphore at 1: `acquire` is `P()`, `release` is `V()`.
>
> **(c) Build a CV from a semaphore and that lock, with no lists, queues or arrays.**
>
> ```c
>     // called holding the lock, s starts at 0, n = threads waiting
>     cond_wait(cond_t *cv, lock_t *lock) {
>         cv->n++;
>         release(lock);
>         P(&cv->s);                // a V() after the release is remembered
>         acquire(lock);
>     }
>
>     cond_signal(cond_t *cv) {
>         if (cv->n > 0) {          // no waiter → no V(): the signal is lost
>             cv->n--;
>             V(&cv->s);
>         }
>     }
> ```
>
> `cond_broadcast`: the same with `while` in place of `if`.

> [!NOTE]
>
> **Q. A modified version of the Readers-Writers example given in class. It uses two condition variables, one for waiting readers and one for waiting writers:**
>
> ```c
>     Reader() {                                Writer() {
>         acquire(&lock);                           acquire(&lock);
>         while (AW > 0) {                          while ((AW + AR + WR) > 0) {
>             WR++;                                     WW++;
>             cond_wait(&ok_to_read, &lock);            cond_wait(&ok_to_write, &lock);
>             WR--;                                     WW--;
>         }                                         }
>         AR++;                                     AW++;
>         release(&lock);                           release(&lock);
>         access_database(read_only);               access_database(read_write);
>         acquire(&lock);                           acquire(&lock);
>         AR--;                                     AW--;
>         if (AR == 0 && WW > 0)                    if (WR > 0)
>             cond_signal(&ok_to_write);                cond_broadcast(&ok_to_read);
>         release(&lock);                           else if (WW > 0)
>     }                                                 cond_signal(&ok_to_write);
>                                                   release(&lock);
>                                               }
> ```
>
> **Suppose that all of the following requests arrive in very short order (while W1 is still executing):**
>
> **W1 R1 R2 R3 W2 W3 R4 R5 R6 W4 R7** *(Berkeley CS162 Sp24 MT2)*
>
> **(a) In what order would the above code process the above requests? If you have a group of requests that are equivalent (unordered), indicate this clearly by surrounding them with braces `{}`. You can assume that the wait queues for condition variables are FIFO in nature (i.e. `signal()` wakes up the oldest thread on the queue).**
>
> Each row is the state before its last column: who, then how many, each queue head first.
>
> | `AR` | `WR`<br>on `ok_to_read` | `AW` | `WW`<br>on `ok_to_write` | Next |
> |---|---|---|---|---|
> | 0 | 0 | **W1** 1 | 0 | **R1**–**R3** arrive, `AW > 0` → sleep<br>**W2**, **W3** arrive, `AW + AR + WR > 0` → sleep<br>**R4**–**R6**, **W4**, **R7** arrive → sleep |
> | 0 | **R1**–**R7** 7 | **W1** 1 | **W2**–**W4** 3 | **W1** exits, `WR > 0` → broadcasts |
> | **R1**–**R7** 7 | 0 | 0 | **W2**–**W4** 3 | **R1**–**R7** finish, the last one: `AR = 0`, `WW > 0` → signals the head |
> | 0 | 0 | **W2** 1 | **W3**–**W4** 2 | **W2**, **W3** exit in turn, `WR = 0`, `WW > 0` → each signals the head |
> | 0 | 0 | **W4** 1 | 0 | **W4** exits, `WR = 0`, `WW = 0` → no signal |
>
> `W1 {R1 R2 R3 R4 R5 R6 R7} W2 W3 W4`
>
> **(b) Let us define the *logical arrival order* by the order in which threads first acquire the monitor lock. Suppose that we wanted the results of reads and writes to the database to be the same as if they were processed one at a time in their logical arrival order;**
>
> **for example, W1 R1 R2 R3 W2 W3 R4 R5 R6 W4 would be processed as W1{R1 R2 R3} W2 W3 {R4 R5 R6} W4 regardless of the speed with which these requests arrive. Explain why the above algorithm does not satisfy this constraint.**
>
> It gives **reads priority** over writes:
>
> - a writer sleeps while any access runs or **any reader waits** (`WR > 0`)
> - writers run only when no reader runs or sleeps → later reads overtake earlier writes, as in (a)

> [!NOTE]
>
> **Q. Requests must run in logical arrival order, with as many parallel reads as possible.**
>
> **The monitor is Mesa, with FIFO CV queues and only two CVs. A single `access_db(new_type)` serves both classes (0 = read, 1 = write); `lock` protects the state.** *(Berkeley CS162 Sp26 MT1, Sp24 MT2, Sp20 MT1)*
>
> ```c
>     access_db(int new_type) {
>         acquire(&lock);
>         if (num_stalled + num_on_deck > 0) {
>             num_stalled++;
>             cond_wait(&stall_queue, &lock);
>             num_stalled--;
>         }
>         while (num_accessing > 0 && (new_type == 1 || cur_type == 1)) {
>             num_on_deck++;
>             cond_wait(&on_deck_queue, &lock);
>             num_on_deck--;
>         }
>         num_accessing++;
>         cur_type = new_type;
>         cond_signal(&stall_queue);
>         release(&lock);
>
>         access_database(new_type);
>
>         acquire(&lock);
>         num_accessing--;
>         cond_signal(&on_deck_queue);
>         release(&lock);
>     }
> ```
>
> The 4 decisions:
>
> 1. waits while: a newcomer, anyone stalled or on deck (FIFO); the one on deck, `num_accessing > 0` and a write involved
> 2. state: `num_stalled`, `num_on_deck`, `num_accessing`, `cur_type`
> 3. CVs: `stall_queue` = the line, `on_deck_queue` = its head
> 4. wake: in → signal `stall_queue`, the next request steps up; out → signal `on_deck_queue`, the head re-checks
>
> - `if` at the stall: a `while` re-sleeps at the tail → out of order, and no one is left to signal: the line hangs
> - `while` on deck: every exit signals, compatible or not
> - the lecture's code fails: 1 CV per class loses the order between readers and writers

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2, Sp24 MT2, Stanford CS140 W99)*
>
> **Ten jobs of 100 ticks each never block. Raising RR's quantum from 10 to 20 ticks raises throughput.** ✅: half the switches.
>
> **With context switches that cost time, RR with any quantum has at least FCFS's throughput.** ❌: extra switches, so FCFS is the upper limit.
>
> **As the quantum grows, RR tends to SRTF.** ❌: to FCFS.
>
> **Ignoring the cost of switches, a longer quantum raises I/O utilization.** ❌: CPU-bound jobs hold the CPU longer, devices idle.

> [!NOTE]
>
> **Q. SRTF is the best preemptive scheduler an OS can implement, for average completion time.** *(Berkeley CS162 Sp26 MT2, Sp24 MT2, Sp19 MT2)*
>
> ❌: no OS can implement it: it needs future bursts.

> [!NOTE]
>
> **Q. Fill in the running job of each time slot under FCFS, SRTF and RR with $\boldsymbol{q = 1}$.**
>
> **In this RR, a new job enters at the head of the queue; an expired job goes to the tail.** *(Berkeley CS162 Sp26 MT2, Sp24 MT2, Sp20 MT1)*
>
> | Job | Arrival | CPU |
> |---|:-:|:-:|
> | A | 0 | 2 |
> | B | 1 | 5 |
> | C | 3 | 3 |
> | D | 6 | 3 |
> | E | 8 | 3 |
>
> FCFS: arrival order, each runs to its end.
>
> Each row is the state at time $t$, each job with its time left.
>
> SRTF, the ready jobs shortest first:
>
> | $\boldsymbol{t}$ | Ready | Next |
> |:-:|---|---|
> | 0 | **A** 2 | **B** arrives at 1 |
> | 1 | **A** 1<br>**B** 5 | |
> | 2 | **B** 5 | **C** arrives at 3, preempts **B** |
> | 3 | **C** 3<br>**B** 4 | **D** arrives at 6 |
> | 6 | **D** 3<br>**B** 4 | **E** arrives at 8 |
> | 8 | **D** 1<br>**E** 3<br>**B** 4 | |
> | 9 | **E** 3<br>**B** 4 | |
> | 12 | **B** 4 | **B** done at 16 |
>
> RR, the queue head first:
>
> | $\boldsymbol{t}$ | Queue<br>quantum 1 | Next |
> |:-:|---|---|
> | 0 | **A** 2 | **B** arrives at 1 → head |
> | 1 | **B** 5<br>**A** 1 | **C** arrives at 3 → head |
> | 3 | **C** 3<br>**B** 4 | **D** arrives at 6 → head |
> | 6 | **D** 3<br>**B** 3<br>**C** 1 | **E** arrives at 8 → head |
> | 8 | **E** 3<br>**C** 1<br>**D** 2<br>**B** 2 | **C** done at 10 |
> | 12 | **E** 2<br>**D** 1<br>**B** 1 | **D** done at 14 |
> | 15 | **E** 1 | **E** done at 16 |
>
> | Slot | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
> |---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|
> | FCFS | A | A | B | B | B | B | B | C | C | C | D | D | D | E | E | E |
> | SRTF | A | A | B | C | C | C | D | D | D | E | E | E | B | B | B | B |
> | RR | A | B | A | C | B | C | D | B | E | C | D | B | E | D | B | E |

> [!NOTE]
>
> **Q. Consider a system implementing multilevel queue scheduling. What strategy can a computer user employ to maximize the amount of CPU time allocated to the user's process?** *(textbook 6.22, Berkeley CS162 Sp26 MT2, Sp24 MT2)*
>
> **Give up the CPU just before the quantum expires**, e.g. with a meaningless I/O.
>
> It stays in a high queue.

> [!NOTE]
>
> **Q. How does the Linux CFS ("Completely Fair Scheduler") scheduler decide which thread to run next? What aspect of its behavior is "fair"?**
>
> **(You can ignore the presence of priorities or "nice" values in your answer): [Explain with no more than three sentences.]** *(Berkeley CS162 Sp24 MT2)*
>
> ==**CFS**==: Linux's scheduler before EEVDF.
>
> - **Next**: the ready thread with the smallest ==**virtual runtime**== (`vruntime`): the CPU time it has run so far
>   - kept sorted in a red-black tree → $O(\log n)$
> - **Fair**: each of $n$ runnable threads gets $\frac{1}{n}$ of the CPU

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp24 MT2, Sp26 MT2)*
>
> **Because the CFS scheduler uses the same mechanism to choose the next running thread regardless of whether a thread is interactive or computational, it has poor interactive behavior.** ❌: interactive threads sleep a lot → small `vruntime` → they run first when they wake.
>
> **In Linux CFS, sleeping threads do not accumulate `vruntime`, and as a result will be lower prioritized when they wake up.** ❌: the smallest `vruntime` runs first → they are higher prioritized.

> [!NOTE]
>
> **Q. Which of the following are true about schedulers (choose all that apply):**
>
> **A. SRTF does not suffer from the Convoy effect.**
>
> **B. The CFS scheduler implemented in Linux takes $\boldsymbol{O(\log n)}$ time to pick the next task to run (where "$\boldsymbol{n}$" is the total number of threads on the ready queue).**
>
> C. FCFS provides an optimal (i.e. minimum) total completion time (wall clock time) for any set of tasks.
>
> **D. Multi-level schedulers can provide good interactive responsiveness by modeling future behavior of threads.**
>
> **E. A strict priority scheduler can experience starvation.** *(Berkeley CS162 Sp24 MT2)*
>
> - A ✅: a shorter job preempts the long one at once
> - B ✅: a red-black tree keyed by `vruntime`
> - C: both accepted:
>   - ✅ for the time to finish them all: FCFS switches least
>   - ❌ for the sum of completion times: longest first maximizes it
> - D ✅: MLFQ predicts the next burst by the queue past bursts put the thread in
> - E ✅: higher-priority jobs keep arriving

> [!NOTE]
>
> **Q. How could a strict priority scheduler be used to emulate Earliest Deadline First (EDF) scheduling?**
>
> **How often would you need to compute priorities (assuming that we schedule periodic tasks characterized by period $\boldsymbol{T}$ and computational time of $\boldsymbol{C}$)? [Explain with no more than two sentences per question.]** *(Berkeley CS162 Sp24 MT2)*
>
> **Emulate**: sort the active tasks by absolute deadline, one priority each: earlier deadline → higher priority.
>
> **How often**: whenever the set of deadlines changes, i.e. each time a deadline expires: that task is re-sorted with its next deadline, $T$ later.
>
> - a red-black tree makes each re-sort $O(\log n)$

> [!NOTE]
>
> **Q. Earliest Deadline First (EDF) scheduling has an important advantage over other scheduling schemes discussed in class because (choose one):**
>
> A. It can hand out more total processor cycles to an asynchronously arriving mix of real-time and non-realtime tasks than other scheduling schemes.
>
> **B. It schedules tasks based on deadlines and can thus provide realtime guarantees that other schemes we discussed in class cannot.**
>
> C. It can operate non-preemptively and is thus simpler than many other scheduling schemes.
>
> D. It can provide the lowest average responsiveness to a set of tasks under all circumstances—even in the presence of long-running computations.
>
> E. Because it sorts the ready queue by deadline, it can handle oversubscription of the CPU better than other schemes we discussed in class. *(Berkeley CS162 Sp24 MT2)*
>
> - A ❌: no scheduler hands out more cycles than exist; non-preemptive FCFS even loses fewer to switches
> - B ✅: if $\sum_{i=1}^{n} \frac{C_i}{D_i} \le 1$, every deadline is met
> - C ❌: EDF is preemptive
> - D ❌: it meets deadlines, a different goal from responsiveness
> - E ❌: oversubscribed → no guarantee, deadlines miss in a cascade

> [!NOTE]
>
> **Q. Which of the following are true about priority inversion? (choose all that apply):**
>
> A. Priority inversion could not occur if there were only two possible priorities for threads.
>
> **B. Priority donation is a solution to priority inversion.**
>
> **C. Priority inversion could result in starvation of high priority threads.**
>
> D. Priority inversion is only a problem on a multi-core system.
>
> **E. Priority inversion would not happen in a first come first serve scheduler.** *(Berkeley CS162 Sp24 MT2)*
>
> - A ❌: 2 threads suffice: L holds the lock, H spins on it, L never runs
> - B ✅: the holder runs at the waiter's priority until it releases
> - C ✅: a medium-priority task can starve the high-priority one
> - D ❌: it happens on one core
> - E ✅: FCFS has no priorities

> [!NOTE]
>
> **Q. A 2D mesh of network routers: each router is connected to each of its neighbors by two network links, one in each direction.**
>
> **Messages are routed from a source router to a destination router and can stretch through the network (i.e. consume links along the route from source to destination). Messages can cross inside routers.**
>
> **Assume that no network link can service more than one message at a time, and that each message must consume a continuous set of channels (like a snake). Messages always make progress to the destination and never wrap back on themselves.**
>
> **Assume that each router or link has a very small amount of buffer space and that each message can be arbitrarily long.** *(Berkeley CS162 Sp24 MT2)*
>
> **(a) Show a simple situation (with a drawing) in which messages are deadlocked and can make no further progress. [Explain with no more than two sentences]**
>
> ```text
> R ◄══ 3 ══ R
> ║          ▲
> 4          2
> ▼          ║
> R ══ 1 ══► R
> ```
>
> Four messages in a loop (R: router): message $i$ holds its link and waits to turn onto the link of message $i + 1$ (4 → 1).
>
> → **circular wait**: none can move.
>
> **(b) Define a routing policy that avoids deadlocks in the network of (a). Sketch a proof that deadlocks cannot happen when using this routing policy.**
>
> **Hint: assume that a deadlock occurs and show why that leads to a contradiction in the presence of your new routing policy.**
>
> **Dimension ordering**: every message routes along X first, then along Y.
>
> Proof:
>
> 1. assume a deadlock: a cycle of messages, each waiting for a link the next one holds
> 2. a cycle in the mesh turns from a Y link onto an X link somewhere
> 3. the policy forbids Y → X turns: a contradiction

> [!NOTE]
>
> **Q. Pwnage Games decided to purchase Super Smash Bros. for Wii U -- a popular fighting video game -- in the hope that it would draw customers to the business. However, due to limited resources, the store could only buy one copy of the game.**
>
> **Luckily, the owners know Gill Bates -- a Cal EECS undergrad -- who figured out how to allow multiple consoles to play the game at the same time. Unfortunately, she is forced to impose some conditions on the gameplay:**
>
> - **each console only allows for two players to fight at a time;**
> - **the same character cannot be used by more than one player at a time.**
>
> **The enforcement of these conditions is handled after character selection. That is, all fighters appear available at all times, and the following function loads the fight. Each character has a global `fighter_t*` representing it across consoles.** *(Berkeley CS162 Sp24 MT2)*
>
> ```c
> pthread_mutex_t barracks_lock;          // Global lock, initialized elsewhere
> typedef struct fighter {
>     char *name;
>     pthread_mutex_t lock;
>     ...
> } fighter_t;
>
> void smash(fighter_t* first, fighter_t* second) {
>     pthread_mutex_lock(&first->lock);
>     pthread_mutex_lock(&second->lock);
>     fight(first, second);
>     pthread_mutex_unlock(&second->lock);
>     pthread_mutex_unlock(&first->lock);
> }
> ```
>
> **(c) Despite Gill's effort, her algorithm has an obvious flaw: `smash()` can lead to deadlock! Present an example of how this can happen. Explain with no more than two sentences.**
>
> Two consoles request the same two fighters in opposite orders, `smash(x, y)` and `smash(y, x)`.
>
> Console 1 locks `x`, console 2 locks `y` → each waits for the other's lock forever.
>
> **(d) Adding no more than two lines, redesign the `smash()` function to avoid deadlock. Make sure that multiple game consoles can still play at the same time. You can assume the presence of a global lock, called "`barracks_lock`", that has been initialized.**
>
> **Write your new version, then explain in one sentence how one of the four conditions of deadlock is eliminated by your solution.**
>
> ```c
> void smash(fighter_t* first, fighter_t* second) {
>     pthread_mutex_lock(&barracks_lock);     // added
>     pthread_mutex_lock(&first->lock);
>     pthread_mutex_lock(&second->lock);
>     pthread_mutex_unlock(&barracks_lock);   // added
>     fight(first, second);
>     pthread_mutex_unlock(&second->lock);
>     pthread_mutex_unlock(&first->lock);
> }
> ```
>
> **Circular wait** is gone: a console waits for a fighter's lock only while holding `barracks_lock`, and only one console holds it.
>
> Hold and wait remains: that console keeps one fighter while it waits for the other.
>
> **(e) Assume that fighter's names are unique and that you have access to a string comparison function with the following signature:**
>
> ```c
> // Returns: 0 if s1==s2, -1 if s1 < s2, and 1 if s1 > s2
> int strcmp(char *s1, char *s2);
> ```
>
> **Write a deadlock free version of `smash()` that does not need to use the extra lock of (d).**
>
> Lock in one global order, by name (any unique key works, e.g. the locks' addresses):
>
> ```c
> void smash(fighter_t* first, fighter_t* second) {
>     if (strcmp(first->name, second->name) < 0) {
>         pthread_mutex_lock(&first->lock);
>         pthread_mutex_lock(&second->lock);
>     } else {
>         pthread_mutex_lock(&second->lock);
>         pthread_mutex_lock(&first->lock);
>     }
>     fight(first, second);
>     pthread_mutex_unlock(&second->lock);
>     pthread_mutex_unlock(&first->lock);
> }
> ```
>
> **(f) Which version of your code (i.e. (d) or (e)) behaves better and why? [No more than two sentences]**
>
> **(e)**: a console waits only for a fighter in use.
>
> In (d), a console that wants free fighters can still wait for `barracks_lock`, held by a console waiting for a busy fighter.

> [!NOTE]
>
> **Q. Suppose that we utilize the Banker's algorithm to determine whether or not to grant resource requests to threads. The job of the Banker's algorithm is to keep the system in a "SAFE" state.**
>
> **It denies resource requests by putting the requesting thread to sleep if granting the request would cause the system to enter an "UNSAFE" state, waking it only when the request could be granted safely.**
>
> **What is a SAFE state? [Define in no more than two sentences]** *(Berkeley CS162 Sp24 MT2)*
>
> A ==**safe sequence**== exists: an order in which all threads can finish
>
> - even if each requests up to its **maximum**
> - with no thread giving up what it holds early

> [!NOTE]
>
> **Q. When a process asks the kernel for resources that cannot be granted without risking deadlock (as determined by the Banker's algorithm), the kernel must (choose one):**
>
> A. Preempt the requested resources from another process and give them to the requesting process, thereby avoiding cycles in the resource dependency graph.
>
> **B. Put the requesting process to sleep until the resources become available.**
>
> C. Send a `SIGKILL` to the requesting process to prevent deadlock from occurring.
>
> D. This question does not make sense because the Banker's algorithm is run only when a new process begins execution.
>
> E. Reboot the system, since there is no way to avoid deadlock *(Berkeley CS162 Sp24 MT2)*
>
> - A ❌: taking resources from their holder can break its computation
> - B ✅: an unsafe request waits until granting it is safe
> - C ❌: avoidance lets every thread finish
> - D ❌: it runs on every request
> - E ❌: it acts before deadlock becomes unavoidable

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa22 MT2, Sp24 MT2, Su21 MT1, Fa20 MT2, Fa21 MT2, Su20 Quiz2, Sp26 MT2, Sp19 MT2, Waterloo CS350 S14, UT CS372H Sp11)*
>
> **Only two threads exist, H (high) and L (low). H blocks on a lock that L holds, so the system needs priority donation.** ❌: L, the only ready thread, runs and releases.
>
> **A preemptive CPU scheduler eliminates deadlock.** ❌: a preempted thread keeps its locks.
>
> **A thread that avoids hold and wait can never be involved in a deadlock.** ❌: it can block on a deadlocked thread's lock.
>
> **Acquiring mutexes in one fixed order guarantees no deadlock.** ❌: threads can wait on condition variables.
>
> **If the banker's algorithm finds a grant safe, every thread will eventually finish.** ❌: a thread can loop forever.

## CSCI3150 Midterm 2026 Spring

> [!NOTE]
>
> **Q. Two threads in the same process do not share:**
>
> A. Heap
>
> B. File descriptors
>
> **C. Stack pointer**
>
> D. Global variables *(CSCI3150 Sp26 midterm)*
>
> - A, B, D ❌: one per process, shared by all its threads
> - C ✅: each thread has its own GPRs, SP among them

> [!NOTE]
>
> **Q. Read the following program and answer the questions:** *(CSCI3150 Sp26 midterm)*
>
> ```c
>     #include <stdio.h>
>     #include <unistd.h>
>     void main(){
>         int i;
>         int pid;
>         for(i=0;i<4;i++)
>         {
>             if(i % 2 == 0){
>                 pid = fork();
>                 if(pid == 0){
>                     printf("#\n");
>                 }
>             }
>             else{
>                 printf("!\n");
>             }
>         }
>         return;
>     }
> ```
>
> **a) How many processes are created when we execute this program once in a Shell, including the first process created by the shell. No explanation is needed.**
>
> **4**: `fork` runs at $i = 0, 2$, and each doubles the processes: $1 \to 2 \to 4$.
>
> **b) How many times would # and ! be output?**
>
> **`#` 3 times, `!` 6 times**:
>
> - even `i`: each process forks, the child prints `#`
> - odd `i`: each process prints `!`
>
> Each row is the state at the start of iteration `i`: each process with what it has printed.
>
> | `i` | Alive | `#` so far | `!` so far | Next |
> |:-:|---|:-:|:-:|---|
> | 0 | **P** none | 0 | 0 | **P** forks **C1** |
> | 1 | **P** none<br>**C1** `#` | 1 | 0 | |
> | 2 | **P** `!`<br>**C1** `#!` | 1 | 2 | **P** forks **C2**<br>**C1** forks **C3** |
> | 3 | **P** `!`<br>**C1** `#!`<br>**C2** `#`<br>**C3** `#` | 3 | 2 | |
> | 4 | **P** `!!`<br>**C1** `#!!`<br>**C2** `#!`<br>**C3** `#!` | **3** | **6** | |

> [!NOTE]
>
> **Q. (Multiple choices) Which of the following statements is/are correct about system call and processes?**
>
> **A. When a user process makes a system call, it requires the CPU to switch from user mode to kernel mode.**
>
> B. After calling `exec()`, a process can still access a variable that is stored in the stack before calling `exec()`.
>
> C. After a successful `fork()` system call, the newly created child process will start executing from the very first instruction of the `main()` function.
>
> D. If the standard output of a process is redirected to a file using `dup2()`, then this process can not print anything to standard output in the future. *(CSCI3150 Sp26 midterm)*
>
> - A ✅: system calls run in kernel mode
> - B ❌: `exec` replaces the whole address space
> - C ❌: the child starts at the return of `fork()`
> - D ❌: it still prints to fd 1, now the file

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

> [!NOTE]
>
> **Q. Imagine you run a restaurant specializing in shawarma, a popular street food across the Arab world.**
>
> **You have four workers: a meat supplier, a bread supplier, and two producers who make the shawarma.**
>
> - **The meat supplier only delivers meat when the rotisserie is completely empty, after which the meat volume reaches its maximum capacity.**
> - **The bread supplier continuously provides bread one by one until a specified limit is reached.**
> - **Each producer requires one portion of meat and two pieces of bread to make a shawarma.**
>
> **You are required to fill in the TODOs [1] - [6] in the following simulating code using the Options (A - J) provided below.**
>
> **Each option can be used once, multiple times, or not at all. Write down the Letters (A - J) as your answer.**
>
> **Hint -- condition variable related POSIX APIs that may be used:**
>
> - **`int pthread_cond_wait(pthread_cond_t *cv, pthread_mutex_t *mutex);` -- fall asleep;**
> - **`int pthread_cond_signal(pthread_cond_t *cv);` -- wake up other thread(s).** *(CSCI3150 Sp26 midterm)*
>
> ```c
>     #define MAX_MEAT 5
>     #define MAX_BREAD 10
>
>     pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
>     pthread_cond_t cond_meat = PTHREAD_COND_INITIALIZER;
>     pthread_cond_t cond_bread = PTHREAD_COND_INITIALIZER;
>
>     int meat = 0;
>     int bread = 0;
>     int shawarma = 0;
>
>     void* meat_supplier(void* arg) {
>         while (1) {
>             pthread_mutex_lock(&mutex);
>             if (/*TODO 1*/) {
>                 meat = MAX_MEAT;
>                 printf("Meat supplier refilled the meat.\n");
>                 /*TODO 2*/
>             }
>             pthread_mutex_unlock(&mutex);
>         }
>         return NULL;
>     }
>
>     void* bread_supplier(void* arg) {
>         while (1) {
>             pthread_mutex_lock(&mutex);
>             if (/*TODO 3*/) {
>                 bread++;
>                 printf("Bread supplier added a bread. Total bread: %d\n", bread);
>                 /*TODO 4*/
>             }
>             pthread_mutex_unlock(&mutex);
>         }
>         return NULL;
>     }
>
>     void* producer(void* arg) {
>         while (1) {
>             pthread_mutex_lock(&mutex);
>             while (meat < 1) {
>                 /*TODO 5*/
>             }
>             while (bread < 2) {
>                 /*TODO 6*/
>             }
>             // Produce one shawarma
>             meat--;
>             bread -= 2;
>             printf("Producer made a shawarma.\n");
>             shawarma++;
>             pthread_mutex_unlock(&mutex);
>         }
>         return NULL;
>     }
> ```
>
> | TODO | Option | Code |
> |:-:|:-:|---|
> | 1 | A | `meat == 0` |
> | 2 | E | `pthread_cond_signal(&cond_meat);` |
> | 3 | D | `bread < MAX_BREAD` |
> | 4 | F | `pthread_cond_signal(&cond_bread);` |
> | 5 | G | `pthread_cond_wait(&cond_meat, &mutex);` |
> | 6 | H | `pthread_cond_wait(&cond_bread, &mutex);` |
>
> **The skeleton itself is wrong**: after waiting for bread, a producer doesn't re-check `meat`. Each row is the state before its last column:
>
> | `meat` | `bread` | Asleep on `cond_bread` | Next |
> |:-:|:-:|---|---|
> | 1 | 0 | **P1**<br>**P2** | the bread supplier adds 2 |
> | 1 | 2 | | **P1** makes one |
> | 0 | 0 | **P2** | the bread supplier adds 2 before the meat supplier runs |
> | 0 | 2 | | **P2** wakes, `bread` $\ge 2$ → makes one with no meat |
> | $-1$ | 0 | | refill only at `meat == 0` → both producers wait on `cond_meat` forever |
>
> 5 real runs: `meat` hit $-1$ after 6 to 486 shawarmas, then the output stopped at `Total bread: 10`.
>
> Fix, the TAs' `q3.c`: `while (meat < 1 || bread < 2)` around both loops → after any wait, re-check the **whole** condition.

## CSCI3150 Midterm 2023 Spring

> [!NOTE]
>
> **Q. (Multiple choices) Which of the following is/are always protected instructions/operations?**
>
> A. Load (read from memory)
>
> B. Store (write to memory)
>
> **C. Halt instruction**
>
> **D. Modify the CPU mode bit**
>
> E. Call instruction
>
> **F. Operations within an event handler**
>
> G. None of the above *(CSCI3150 Sp23 midterm)*
>
> - A, B, E ❌: ordinary user instructions
> - C ✅: one program could stop the whole machine
> - D ✅: a program could give itself kernel mode
> - F ✅: the OS's event handlers run in kernel mode

> [!NOTE]
>
> **Q. (Multiple choices) When a user application executes a divide-by-zero instruction, it causes a fault and the application is subsequently terminated.**
>
> **Which of the followings are true:**
>
> A. OS is the first to detect that a divide-by-zero fault has occurred
>
> B. Right before this fault occurs, the CPU has to be in kernel mode
>
> C. The CPU directly terminates the faulting application
>
> **D. None of the above** *(CSCI3150 Sp23 midterm)*
>
> - A ❌: the HW detects it
> - B ❌: the program runs in user mode
> - C ❌: the OS kills the process

> [!NOTE]
>
> **Q. Read the following program and answer the questions:** *(CSCI3150 Sp23 midterm)*
>
> ```c
>     void main() {
>         int i;
>         fork();
>         for (i = 0; i < 5; i++) {
>             int pid = fork();
>             if (pid == 0)
>                 printf("*\n");
>             else
>                 printf("o\n");
>         }
>         return;
>     }
> ```
>
> **a) How many processes are created when we execute this program once in a shell, including the first process created by the shell. No explanation is needed.**
>
> **64** = $2^6$: each of the 6 `fork`s doubles them.
>
> **b) How many times would `*` and `o` be printed?**
>
> **62 each**:
>
> - before the loop: each process forks, no print
> - in the loop: each process forks, the child prints `*`, the parent `o`
>
> Each row is the state at the start of iteration `i`.
>
> | `i` | Alive | `*` so far | `o` so far |
> |:-:|:-:|:-:|:-:|
> | before the loop | 1 | 0 | 0 |
> | 0 | 2 | 0 | 0 |
> | 1 | 4 | 2 | 2 |
> | 2 | 8 | 6 | 6 |
> | 3 | 16 | 14 | 14 |
> | 4 | 32 | 30 | 30 |
> | 5: loop ends | **64** | **62** | **62** |
>
> $$
> \sum_{i=0}^{4} 2^{i+1} = 2 + 4 + 8 + 16 + 32 = 62
> $$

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

> [!NOTE]
>
> **Q. Several producers and consumers share a bounded buffer and one CV, `cv`:** *(Toronto ECE344 2014, CSCI3150 Sp23 midterm)*
>
> ```c
>     Producer(item) {                  Consumer() {
>         acquire(&lock);                   acquire(&lock);
>         while (buffer full) {             while (buffer empty) {
>             cond_wait(&cv, &lock);            cond_wait(&cv, &lock);
>         }                                 }
>         enqueue(item);                    item = dequeue();
>         cond_broadcast(&cv);              cond_broadcast(&cv);
>         release(&lock);                   release(&lock);
>     }                                     return item;
>                                       }
> ```
>
> **(a) Is this correct?**
>
> ✅, but wasteful: every thread wakes and re-checks.
>
> **(b) Every `cond_broadcast` becomes `cond_signal`. Is it still correct?**
>
> ❌: a signal can wake a thread of the same side.
>
> 1-item buffer, producer P and consumers C1, C2 each in a loop, FIFO queue. Each row is the state before its last column, the queue head first.
>
> | CPU | Items<br>max 1 | `cv` queue | Next |
> |:-:|:-:|:-:|---|
> | **C1**<br>**C2** | 0 | | each: empty → waits |
> | **P** | 0 | **C1**<br>**C2** | enqueues, signals → head ready<br>next loop: full → waits |
> | **C1** | 1 | **C2**<br>**P** | wakes, not empty → dequeues, signals → head ready<br>next loop: empty → waits |
> | **C2** | 0 | **P**<br>**C1** | wakes, empty → waits |
> | none | 0 | **P**<br>**C1**<br>**C2** | |
>
> All three sleep, although P could proceed.

## CSCI3150 Final 2023–24 Term 1

> [!NOTE]
>
> **Q. An MLFQ has three queues, and S = 300:**
>
> | Queue | Time slice | Allotment |
> |---|:-:|:-:|
> | Q3 (top) | 10 | 30 |
> | Q2 | 40 | 80 |
> | Q1 | 60 | 120 |
>
> **Rules:**
>
> 1. **A higher queue runs first; inside a queue, round robin with that queue's slice.**
> 2. **A new job enters the top queue; among jobs arriving together, the earlier letter goes first.**
> 3. **A job that has used up its allotment at a level, over however many turns, moves down one queue, to its tail.**
> 4. **Every S, all jobs move to the top queue: earliest arrival first, then the earlier letter.**
>
> **Jobs:**
>
> | Job | A | B | C | D | E |
> |---|:-:|:-:|:-:|:-:|:-:|
> | Arrival | 10 | 50 | 50 | 80 | 80 |
> | Execution | 130 | 20 | 28 | 100 | 90 |
>
> **Rows (1)–(4) are given, ending with 40–80 for A, and so are rows (25)–(26): 360–370 for D and 370–378 for E, both ending at 0.**
>
> **Fill in each time slot with its job and the remaining time at its end.** *(CSCI3150 final 2023-24 T1, CSCI3150 tutorial)*
>
> An arrival doesn't stop a running slice.
>
> Each row is the state at time $t$: each queue head first, each job with its time left.
>
> | $\boldsymbol{t}$ | Q3<br>slice 10<br>allotment 30 | Q2<br>slice 40<br>allotment 80 | Q1 | Next |
> |:-:|---|---|---|---|
> | 10 | **A** 130 | | | **A** used 30 → Q2 |
> | 40 | | **A** 100 | | **B**, **C** arrive at 50<br>**D**, **E** arrive at 80 |
> | 80 | **B** 20<br>**C** 28<br>**D** 100<br>**E** 90 | **A** 60 | | |
> | 120 | **B** 10<br>**C** 18<br>**D** 90<br>**E** 80 | **A** 60 | | **B** done at 130 |
> | 160 | **C** 8<br>**D** 80<br>**E** 70 | **A** 60 | | **C** done at 168<br>**D**, **E** used 30 → Q2 |
> | 188 | | **A** 60<br>**D** 70<br>**E** 60 | | **A** used 80 → Q1 |
> | 228 | | **D** 70<br>**E** 60 | **A** 20 | |
> | 268 | | **E** 60<br>**D** 30 | **A** 20 | S cuts **E** at 300 |
> | 300 | **A** 20<br>**D** 30<br>**E** 28 | | | S: all back in Q3 |
> | 330 | **A** 10<br>**D** 20<br>**E** 18 | | | **A** done at 340 |
> | 360 | **D** 10<br>**E** 8 | | | **D** done at 370<br>**E** done at 378 |

## CSCI3150 Lab Quiz 2024 Fall

> [!NOTE]
>
> **Q. Which statement about the Unix shell is wrong?**
>
> A. A shell gives users easy access to the OS.
>
> **B. `exec()` in a child overwrites the parent's address space.**
>
> C. `fork()` returns the child's PID in the parent.
>
> D. To send data from parent to child through a pipe, the parent closes the read end and the child closes the write end. *(CSCI3150 F24 lab quiz)*
>
> `exec()` replaces only its caller's address space.

> [!NOTE]
>
> **Q. Which statement is wrong?**
>
> **A. `join()` makes the caller run in parallel with the given thread.**
>
> B. `signal()` on a CV tries to wake at least one waiting thread.
>
> C. `wait()` must be called holding the lock; it atomically releases the lock and suspends the thread until it is signaled.
>
> D. A thread that tries to acquire a mutex held by another thread sleeps until the mutex is free. *(CSCI3150 F24 lab quiz)*
>
> A ❌: `join()` **blocks** the caller until the given thread ends.

## CSCI3150 Tutorials

> [!NOTE]
>
> **Q. Builtin commands: `cd`, `echo`, … External commands: `ls`, `find`, `sleep` …**
>
> **Builtin commands are executed in main process of shell. External commands are executed in a child process of the shell (for bash shell, for single command). Try to think why?**
>
> **Hint: are the authors of "ls" and "wc" command the same? what if a command cause segmentation fault? is shell supposed to be a "manager" or a "doer"?** *(CSCI3150 tutorial)*
>
> **External commands run in a child process**:
>
> 1. **separate programs**: `exec` replaces its caller → the shell must `fork` first
> 2. **fault isolation**: a segfault kills only the child
> 3. **manager**, not doer: the shell starts commands and waits for them
>
> **Builtins run in the shell itself**: they change the **shell's own state**.
>
> - `cd`: the shell's current directory
> - `exit`: ends the shell
> - `echo`: saves a `fork` and an `exec`

> [!NOTE]
>
> **Q. Putting things together: builtin/external commands + pipe.**
>
> **Single command: builtin commands in the main process; external commands in child processes.**
>
> **Multiple commands linked by pipes: all commands linked by pipes are executed in a child process.**
>
> **What happens for "cd .. | ls"? Try to think why?** *(CSCI3150 tutorial)*
>
> `ls` lists the **current** directory, and the shell **doesn't move**.
>
> 1. the shell forks one child per command, and the two run concurrently
> 2. `cd ..` changes only its own child's CWD, then that child exits
> 3. `ls` got the shell's CWD at `fork` → lists the current directory

> [!NOTE]
>
> **Q. How to restore standard output after the `dup2()`?** *(CSCI3150 tutorial)*
>
> `restore.c`:
>
> ```c
>     int fd = open("./test0.txt", O_RDWR);
>     int saved = dup(STDOUT_FILENO);    // before dup2: a 2nd fd for the terminal
>     dup2(fd, STDOUT_FILENO);           // fd 1 → test0.txt
>     printf("------dup test ends------\n");
>     close(fd);
>     fflush(stdout);                    // flush to the file first
>     dup2(saved, STDOUT_FILENO);        // fd 1 → the terminal again
>     close(saved);
> ```
>
> | 阶段 | fd 1 | fd 3 | fd 4 |
> |---|---|---|---|
> | 打开文件并保存 stdout 后 | 终端 | 文件 | 终端 |
> | `dup2(3, 1)` 后 | 文件 | 文件 | 终端 |
> | `close(3)` 后 | 文件 | 已关闭 | 终端 |
> | `dup2(4, 1)` 后 | 终端 | 已关闭 | 终端 |
> | `close(4)` 后 | 终端 | 已关闭 | 已关闭 |
>
> Without `fflush`, the line reaches the terminal at `exit`: stdout is fully buffered here.

> [!NOTE]
>
> **Q. How does the reader know EOF?** *(CSCI3150 tutorial)*
>
> `read` returns **0 (EOF)** once:
>
> 1. **every** fd of the write end is closed, in every process
> 2. the pipe is empty
>
> A reader that keeps its own write end open never sees EOF.

> [!NOTE]
>
> **Q. How to use the above systems calls to achieve inter-process communication, where some processes may run an external binary?** *(CSCI3150 tutorial)*
>
> The shell's `|`: one program's stdout feeds another's stdin.
>
> 1. `pipe()`: create the pipe, before forking
> 2. `fork()`: one child per program, each inherits both ends
> 3. `close()`: each process closes the pipe fds it doesn't use, the parent included
> 4. `dup()` / `dup2()`: put the write end at fd 1, or the read end at fd 0
> 5. `execvp()`: run the binary. It keeps fds 0 and 1.
>
> `pipeline.c` runs `seq 5 | wc -l`:
>
> ```c
> #include <sys/wait.h>
> #include <unistd.h>
>
> int main(void) {
>     char *writer[] = {"seq", "5", NULL};
>     char *reader[] = {"wc", "-l", NULL};
>     int fd[2];
>     pipe(fd);                              // 1. pipe, before fork
>     if (fork() == 0) {                     // 2. fork: child 1 runs seq 5
>         close(fd[0]);                      // 3. close the unused read end
>         dup2(fd[1], STDOUT_FILENO);        // 4. stdout → write end
>         close(fd[1]);
>         execvp(writer[0], writer);         // 5. exec
>         return 1;
>     }
>     if (fork() == 0) {                     // child 2 runs wc -l
>         close(fd[1]);                      // close the unused write end
>         dup2(fd[0], STDIN_FILENO);         // stdin ← read end
>         close(fd[0]);
>         execvp(reader[0], reader);
>         return 1;
>     }
>     close(fd[0]);                          // parent: close both ends,
>     close(fd[1]);                          // or wc never sees EOF
>     while (wait(NULL) > 0)
>         ;
>     return 0;
> }
> ```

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

> [!NOTE]
>
> **Q. `int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex);` Why a mutex will be passed into this function?** *(CSCI3150 tutorial)*
>
> Waiting must give the mutex up and take it back:
>
> 1. put the thread on `cond`'s queue
> 2. atomically release `mutex` and sleep
> 3. re-acquire `mutex` before returning
>
> - asleep with the mutex → no thread can signal → deadlock
> - atomic → a signal after the release finds the thread asleep → no missed wakeup

> [!NOTE]
>
> **Q. In a barrier synchronization scenario, multiple threads must wait at a specific point until all threads reach that point.**
>
> **Only when all threads have reached the barrier can they all proceed.** *(CSCI3150 tutorial)*
>
> Each thread increments `count`, the last one **broadcasts**:
>
> ```c
>     pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
>     pthread_cond_t cond_barrier = PTHREAD_COND_INITIALIZER;
>     int count = 0;                                      // threads that have arrived
>
>     void *thread_func(void *arg) {                      // run by NUM_THREADS = 5 threads
>         int id = *(int *)arg;
>         printf("Thread %d reached the barrier.\n", id);
>         pthread_mutex_lock(&mutex);
>         count++;
>         if (count == NUM_THREADS)
>             pthread_cond_broadcast(&cond_barrier);      // the last one wakes everyone
>         while (count < NUM_THREADS)
>             pthread_cond_wait(&cond_barrier, &mutex);   // re-check after every wakeup
>         pthread_mutex_unlock(&mutex);
>         printf("Thread %d passed the barrier.\n", id);
>         return NULL;
>     }
> ```
>
> ```bash
> $ ./barrier
> Thread 0 reached the barrier.
> Thread 1 reached the barrier.
> Thread 2 reached the barrier.
> Thread 3 reached the barrier.
> Thread 4 reached the barrier.
> Thread 4 passed the barrier.
> Thread 3 passed the barrier.
> Thread 2 passed the barrier.
> Thread 1 passed the barrier.
> Thread 0 passed the barrier.
> ```
>
> - every `reached` line comes before any `passed` line, in every run
> - `cond_signal` instead → wakes one waiter, the other 3 sleep forever
> - `while`, not the tutorial's `if`: a spurious wakeup would let a thread pass early
>
> **Used in a loop**, the usual case, this barrier fails:
>
> - `count` is never reset → from round 2 on, `count ≥ NUM_THREADS` and nobody waits
> - resetting `count` alone breaks the `while`: woken waiters see `count = 0` and sleep again → deadlock
>
> → the same template, waiting for the **round** to end instead of on the count:
>
> ```c
>     int count = 0, generation = 0;                      // arrived this round, rounds done
>
>     void barrier_wait(void) {
>         pthread_mutex_lock(&mutex);
>         int gen = generation;                           // the round I arrived in
>         count++;                                        // change the state: I arrived
>         if (count == NUM_THREADS) {                     // wake: my arrival ends the round
>             count = 0;                                  // the next round starts empty
>             generation++;
>             pthread_cond_broadcast(&cond_barrier);      // all can go → broadcast
>         }
>         while (gen == generation)                       // waits while: my round not over
>             pthread_cond_wait(&cond_barrier, &mutex);
>         pthread_mutex_unlock(&mutex);
>     }
> ```

> [!NOTE]
>
> **Q. Five philosophers sit around a table with five forks. Each philosopher needs two forks to eat but only one is available on either side.**
>
> **The challenge is to avoid deadlock and ensure all philosophers eventually eat.**
>
> **Implement `test(i)`, `pickup_forks(i)` and `return_forks(i)`: one lock, `state[i]` (`THINKING`, `HUNGRY`, `EATING`) and one CV per philosopher.** *(CSCI3150 tutorial)*
>
> ```c
>     test(i) {                              // called holding the lock
>         if (state[i] == HUNGRY &&
>             state[LEFT(i)] != EATING && state[RIGHT(i)] != EATING) {
>             state[i] = EATING;             // takes both forks in one step
>             cond_signal(&cv[i]);
>         }
>     }
>
>     pickup_forks(i) {
>         acquire(&lock);
>         state[i] = HUNGRY;
>         test(i);
>         while (state[i] != EATING) {
>             cond_wait(&cv[i], &lock);
>         }
>         release(&lock);
>     }
>
>     return_forks(i) {
>         acquire(&lock);
>         state[i] = THINKING;
>         test(LEFT(i));                     // these forks may let a neighbour eat
>         test(RIGHT(i));
>         release(&lock);
>     }
> ```
>
> - both forks in one step → no **hold and wait** → no deadlock
> - a philosopher can still **starve**: its two neighbours keep taking turns

> [!NOTE]
>
> **Q. An MLFQ has three queues, and S = 300:**
>
> | Queue | Time slice | Allotment |
> |---|:-:|:-:|
> | Q3 (top) | 10 | 30 |
> | Q2 | 40 | 80 |
> | Q1 | 60 | 120 |
>
> **Rules:**
>
> 1. **A higher queue runs first; inside a queue, round robin with that queue's slice.**
> 2. **A new job enters the top queue; among jobs arriving together, the earlier letter goes first.**
> 3. **A job that has used up its allotment at a level, over however many turns, moves down one queue, to its tail.**
> 4. **Every S, all jobs move to the top queue: earliest arrival first, then the earlier letter.**
>
> **Jobs:**
>
> | Job | A | B | C | D | E |
> |---|:-:|:-:|:-:|:-:|:-:|
> | Arrival | 10 | 50 | 50 | 80 | 80 |
> | Execution | 130 | 20 | 28 | 100 | 90 |
>
> **Rows (1)–(4) are given, ending with 40–80 for A, and so are rows (25)–(26): 360–370 for D and 370–378 for E, both ending at 0.**
>
> **Fill in each time slot with its job and the remaining time at its end.** *(CSCI3150 final 2023-24 T1, CSCI3150 tutorial)*
>
> An arrival doesn't stop a running slice.
>
> Each row is the state at time $t$: each queue head first, each job with its time left.
>
> | $\boldsymbol{t}$ | Q3<br>slice 10<br>allotment 30 | Q2<br>slice 40<br>allotment 80 | Q1 | Next |
> |:-:|---|---|---|---|
> | 10 | **A** 130 | | | **A** used 30 → Q2 |
> | 40 | | **A** 100 | | **B**, **C** arrive at 50<br>**D**, **E** arrive at 80 |
> | 80 | **B** 20<br>**C** 28<br>**D** 100<br>**E** 90 | **A** 60 | | |
> | 120 | **B** 10<br>**C** 18<br>**D** 90<br>**E** 80 | **A** 60 | | **B** done at 130 |
> | 160 | **C** 8<br>**D** 80<br>**E** 70 | **A** 60 | | **C** done at 168<br>**D**, **E** used 30 → Q2 |
> | 188 | | **A** 60<br>**D** 70<br>**E** 60 | | **A** used 80 → Q1 |
> | 228 | | **D** 70<br>**E** 60 | **A** 20 | |
> | 268 | | **E** 60<br>**D** 30 | **A** 20 | S cuts **E** at 300 |
> | 300 | **A** 20<br>**D** 30<br>**E** 28 | | | S: all back in Q3 |
> | 330 | **A** 10<br>**D** 20<br>**E** 18 | | | **A** done at 340 |
> | 360 | **D** 10<br>**E** 8 | | | **D** done at 370<br>**E** done at 378 |

## CS162 Midterm 1 2026 Fall

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Su20 Quiz1, Fa24 MT1, Sp25 MT1, Sp24 MT1, Fa20 MT1, Fa25 MT1)*
>
> **You read the first 10 bytes of a large file right after opening it. `fread` and `read` copy the data the same number of times on its way to your array.** ❌: `read` copies once, `fread` twice.
>
> **Not every call to `fread` must call `read` to get the file's data.** ✅: `fread` serves from its user-space buffer, calls `read` only when the buffer is empty.
>
> **A process that reads a file through a `FILE *` has the data buffered twice: in the kernel and in its own address space.** ✅: the kernel's and the `FILE`'s.
>
> **One fd number can refer to different files in different threads of a process.** ❌: threads share one fd table.
>
> **After `exec`, a process can still read and write the fds it had open, though its address space was replaced.** ✅: the fd table is kernel state.
>
> **One fd number can refer to different files in different processes.** ✅: each process has its own fd table.
>
> **A user program can't overwrite the reserved fds 0, 1 and 2 (stdin, stdout, stderr).** ❌: `dup2` reassigns them.
>
> **Open file descriptions keep track of the file offset.** ✅: `f_pos`, so successive `read`s walk through the file.
>
> **An `lseek()` in one process can change another process's writing position.** ✅: after `fork`, both fds share one description and its offset.
>
> **Right after `fork()`, the child's fd table points to duplicated open file descriptions.** ❌: the fds are copied, the descriptions aliased.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp20 MT1, Sp24 MT1, Fa26 MT1, Su20 Quiz1, Su21 MT1, Fa15 MT1, Fa20 MT1)*
>
> **One server IP address and port can serve many clients at once, even two browser tabs on one machine, and their streams never mix.** ✅: the tabs differ in **source port**.
>
> **A client talks to the server by `read` and `write` on the fd from `socket`.** ✅: after `connect`.
>
> **A server talks to a client by `read` and `write` on the fd from `socket`.** ❌: use the new fd from `accept`.
>
> **A network server calls `bind` on a socket, then calls `listen` in a loop to wait for new clients.** ❌: `listen` once, `accept` in the loop.

> [!NOTE]
>
> **Q. To pipe one program's output into another, process P1 creates a pipe, then forks P2. Which of these are true?** *(Berkeley CS162 Fa26 MT1, Sp26 MT1)*
>
> **The pipe's fds in P1 and P2 have the same numbers and refer to the same open file descriptions.** ✅: `fork` copies the fd table.
>
> P1 can safely keep its write end open while it waits for P2 to exit, if P2 closes its own write end and reads until EOF. ❌: EOF needs P1's write end closed → both hang.
>
> If P1 closes the read end and P2 the write end, P2 can pass data to P1. ❌: P1 writes, P2 reads.
>
> **It is acceptable for neither process to close any fd.** ✅: fine if no reader waits for EOF.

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
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Fa20 MT1, Sp24 MT1, UT Austin CS395T F10)*
>
> **With a monitor, a thread must release the lock itself before it sleeps on a CV.** ❌: `cond_wait` releases it.
>
> **After waking, a thread must re-acquire the lock itself.** ❌: `cond_wait` re-acquires it.
>
> **Sleeping inside a critical section needs special HW to avoid deadlock.** ❌: a sleeping thread holds no lock.
>
> **A thread returns from `cond_wait` although no thread called `cond_signal` or `cond_broadcast`: the implementation has a bug.** ❌: spurious wakeups are allowed.

> [!NOTE]
>
> **Q. Monitors and semaphores can each be built from the other, under Mesa scheduling.** *(Berkeley CS162 Sp19 MT1, Sp24 MT2, Fa26 MT1)*
>
> **(a) Build a semaphore from a lock and a CV.**
>
> ```c
>     P(sem_t *s) {
>         acquire(&s->lock);
>         while (s->value == 0) {
>             cond_wait(&s->cv, &s->lock);
>         }
>         s->value--;
>         release(&s->lock);
>     }
>
>     V(sem_t *s) {
>         acquire(&s->lock);
>         s->value++;
>         cond_signal(&s->cv);
>         release(&s->lock);
>     }
> ```
>
> **(b) Build a lock from a semaphore.**
>
> A semaphore at 1: `acquire` is `P()`, `release` is `V()`.
>
> **(c) Build a CV from a semaphore and that lock, with no lists, queues or arrays.**
>
> ```c
>     // called holding the lock, s starts at 0, n = threads waiting
>     cond_wait(cond_t *cv, lock_t *lock) {
>         cv->n++;
>         release(lock);
>         P(&cv->s);                // a V() after the release is remembered
>         acquire(lock);
>     }
>
>     cond_signal(cond_t *cv) {
>         if (cv->n > 0) {          // no waiter → no V(): the signal is lost
>             cv->n--;
>             V(&cv->s);
>         }
>     }
> ```
>
> `cond_broadcast`: the same with `while` in place of `if`.

## CS162 Midterm 1 2025 Fall

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Su20 Quiz1, Fa24 MT1, Sp25 MT1, Sp24 MT1, Fa20 MT1, Fa25 MT1)*
>
> **You read the first 10 bytes of a large file right after opening it. `fread` and `read` copy the data the same number of times on its way to your array.** ❌: `read` copies once, `fread` twice.
>
> **Not every call to `fread` must call `read` to get the file's data.** ✅: `fread` serves from its user-space buffer, calls `read` only when the buffer is empty.
>
> **A process that reads a file through a `FILE *` has the data buffered twice: in the kernel and in its own address space.** ✅: the kernel's and the `FILE`'s.
>
> **One fd number can refer to different files in different threads of a process.** ❌: threads share one fd table.
>
> **After `exec`, a process can still read and write the fds it had open, though its address space was replaced.** ✅: the fd table is kernel state.
>
> **One fd number can refer to different files in different processes.** ✅: each process has its own fd table.
>
> **A user program can't overwrite the reserved fds 0, 1 and 2 (stdin, stdout, stderr).** ❌: `dup2` reassigns them.
>
> **Open file descriptions keep track of the file offset.** ✅: `f_pos`, so successive `read`s walk through the file.
>
> **An `lseek()` in one process can change another process's writing position.** ✅: after `fork`, both fds share one description and its offset.
>
> **Right after `fork()`, the child's fd table points to duplicated open file descriptions.** ❌: the fds are copied, the descriptions aliased.

> [!NOTE]
>
> **Q. A thread pool queues tasks; each task `t` has a function `t->fn` and its arg `t->arg`.**
>
> **`get_task()` pops the first task, or returns NULL if the queue is empty.** *(Berkeley CS162 Fa25 MT1, Sp26 MT1)*
>
> **(a) Write the worker, with no busy waiting.**
>
> ```c
>     worker() {
>         while (1) {
>             lock(queue_mutex);
>             t = get_task();
>             while (t == NULL) {
>                 cond_wait(work_available, queue_mutex);
>                 t = get_task();
>             }
>             unlock(queue_mutex);
>             t->fn(t->arg);          // outside the lock: tasks run in parallel
>             free(t);
>         }
>     }
> ```
>
> **(b) Write `submit(t)`.**
>
> ```c
>     submit(t) {
>         lock(queue_mutex);
>         push_back(queue, t);
>         cond_signal(work_available);
>         unlock(queue_mutex);
>     }
> ```
>
> **(c) Tasks are very short and submitted often. What problem do `submit` and the workers have?**
>
> High **contention** on `queue_mutex`: threads spend their time waiting for it.
>
> **(d) A thread pool helps stop an overly popular website from crashing its servers.**
>
> ✅: fixed threads bound memory use, extra requests queue.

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

## CS162 Midterm 1 2025 Spring

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Su20 Quiz1, Fa24 MT1, Sp25 MT1, Sp24 MT1, Fa20 MT1, Fa25 MT1)*
>
> **You read the first 10 bytes of a large file right after opening it. `fread` and `read` copy the data the same number of times on its way to your array.** ❌: `read` copies once, `fread` twice.
>
> **Not every call to `fread` must call `read` to get the file's data.** ✅: `fread` serves from its user-space buffer, calls `read` only when the buffer is empty.
>
> **A process that reads a file through a `FILE *` has the data buffered twice: in the kernel and in its own address space.** ✅: the kernel's and the `FILE`'s.
>
> **One fd number can refer to different files in different threads of a process.** ❌: threads share one fd table.
>
> **After `exec`, a process can still read and write the fds it had open, though its address space was replaced.** ✅: the fd table is kernel state.
>
> **One fd number can refer to different files in different processes.** ✅: each process has its own fd table.
>
> **A user program can't overwrite the reserved fds 0, 1 and 2 (stdin, stdout, stderr).** ❌: `dup2` reassigns them.
>
> **Open file descriptions keep track of the file offset.** ✅: `f_pos`, so successive `read`s walk through the file.
>
> **An `lseek()` in one process can change another process's writing position.** ✅: after `fork`, both fds share one description and its offset.
>
> **Right after `fork()`, the child's fd table points to duplicated open file descriptions.** ❌: the fds are copied, the descriptions aliased.

> [!NOTE]
>
> **Q. Why didn't we do this?** *(slide question, Berkeley CS162 Fa23 MT1, Sp26 MT1, Sp25 MT1)*
>
> ```c
>     if (is_empty(&queue)) {
>         cond_wait(&buf_CV, &buf_lock);   // if empty, sleep
>     }
>     item = dequeue(&queue);              // get next item
> ```
>
> **Again, why the while loop? Is this busy waiting?**
>
> **Why `while`**: it depends on the type of scheduling.
>
> - Hoare: `if` is enough
> - Mesa: a woken thread only goes on the ready queue
>
> Another thread can "sneak in" first, here consumer C2:
>
> 1. C1: queue empty → `cond_wait`
> 2. Producer: enqueue, signal → C1 ready
> 3. C2: gets the lock first, dequeues → queue empty
> 4. C1 re-acquires the lock:
>    - `if`: dequeue on an empty queue ❌
>    - `while`: still empty → waits again ✅
>
> **Busy waiting**: ❌ each iteration sleeps in `cond_wait`.

## CS162 Midterm 1 2024 Fall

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

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa24 MT1, Su19 MT1, Stanford CS140 F06)*
>
> **A thread can't be preempted while it is inside a critical section.** ❌: the timer can still switch it out.
>
> **Four threads share a variable and a lock, and a thread always holds the lock when it touches the variable.**
>
> **Can the variable still be in a race condition?** ✅: the check and the update can be 2 critical sections.

> [!NOTE]
>
> **Q. Signals and termination:** *(Berkeley CS162 Sp26 MT1, Fa24 MT1, Sp19 MT1)*
>
> **(a) A process installs a `SIGINT` handler that doesn't call `exit`. Now it can't be terminated.**
>
> ❌: `SIGKILL` can't be caught.
>
> **(b) Which of these always terminate the running process?**
>
> **Receiving `SIGKILL`** ✅: its action can't be changed.
>
> A segmentation fault (`SIGSEGV`) ❌: a handler can catch it.
>
> An interrupt ❌: the handler returns, and the process resumes.
>
> A syscall ❌: it returns to the process, unless it is `exit`.
>
> **(c) A child sends `SIGKILL` to its parent. What happens to each, and can the parent prevent it?**
>
> The parent dies and can't prevent it. The child runs on as an **orphan**.
>
> **(d) In "Segmentation fault (core dumped)", "core dumped" means a CPU core is removed from the scheduling queue and restarted.**
>
> ❌: "core" is core memory, the RAM of early computers: the process's memory is written to a file on disk.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Su20 Quiz1, Fa24 MT1, Sp25 MT1, Sp24 MT1, Fa20 MT1, Fa25 MT1)*
>
> **You read the first 10 bytes of a large file right after opening it. `fread` and `read` copy the data the same number of times on its way to your array.** ❌: `read` copies once, `fread` twice.
>
> **Not every call to `fread` must call `read` to get the file's data.** ✅: `fread` serves from its user-space buffer, calls `read` only when the buffer is empty.
>
> **A process that reads a file through a `FILE *` has the data buffered twice: in the kernel and in its own address space.** ✅: the kernel's and the `FILE`'s.
>
> **One fd number can refer to different files in different threads of a process.** ❌: threads share one fd table.
>
> **After `exec`, a process can still read and write the fds it had open, though its address space was replaced.** ✅: the fd table is kernel state.
>
> **One fd number can refer to different files in different processes.** ✅: each process has its own fd table.
>
> **A user program can't overwrite the reserved fds 0, 1 and 2 (stdin, stdout, stderr).** ❌: `dup2` reassigns them.
>
> **Open file descriptions keep track of the file offset.** ✅: `f_pos`, so successive `read`s walk through the file.
>
> **An `lseek()` in one process can change another process's writing position.** ✅: after `fork`, both fds share one description and its offset.
>
> **Right after `fork()`, the child's fd table points to duplicated open file descriptions.** ❌: the fds are copied, the descriptions aliased.

## CS162 Midterm 2 2024 Fall

> [!NOTE]
>
> **Q. Priority donation, with a larger number for a higher priority. A (1) holds lock L1. Then, in order:**
>
> 1. **B (50), which holds lock L2, waits for L1**
> 2. **C (100) waits for L2**
> 3. **D (80) waits for L1**
> 4. **A releases L1**
>
> **Give the effective priorities of A and B after each step.** *(Berkeley CS162 Fa24 MT2, Fa23 MT2, Sp26 MT2)*
>
> Each row is the state after that step: each lock with its holder's own priority, then each waiter's effective priority.
>
> | After | L1 | L2 | A | B | Next |
> |:-:|---|---|:-:|:-:|---|
> | start | **A** 1 | **B** 50 | 1 | 50 | |
> | 1 | **A** 1<br>← **B** 50 | **B** 50 | max(1, 50) = 50 | 50 | chain: **C**'s 100 reaches **A** through **B** |
> | 2 | **A** 1<br>← **B** 100 | **B** 50<br>← **C** 100 | max(1, 100) = 100 | max(50, 100) = 100 | |
> | 3 | **A** 1<br>← **B** 100<br>← **D** 80 | **B** 50<br>← **C** 100 | max(1, 100, 80) = 100 | max(50, 100) = 100 | highest waiter gets L1: **B** 100 > **D** 80 |
> | 4 | **B** 50<br>← **D** 80 | **B** 50<br>← **C** 100 | 1 | max(50, 80, 100) = 100 | |

## CS162 Midterm 1 2023 Fall

> [!NOTE]
>
> **Q. Why didn't we do this?** *(slide question, Berkeley CS162 Fa23 MT1, Sp26 MT1, Sp25 MT1)*
>
> ```c
>     if (is_empty(&queue)) {
>         cond_wait(&buf_CV, &buf_lock);   // if empty, sleep
>     }
>     item = dequeue(&queue);              // get next item
> ```
>
> **Again, why the while loop? Is this busy waiting?**
>
> **Why `while`**: it depends on the type of scheduling.
>
> - Hoare: `if` is enough
> - Mesa: a woken thread only goes on the ready queue
>
> Another thread can "sneak in" first, here consumer C2:
>
> 1. C1: queue empty → `cond_wait`
> 2. Producer: enqueue, signal → C1 ready
> 3. C2: gets the lock first, dequeues → queue empty
> 4. C1 re-acquires the lock:
>    - `if`: dequeue on an empty queue ❌
>    - `while`: still empty → waits again ✅
>
> **Busy waiting**: ❌ each iteration sleeps in `cond_wait`.

## CS162 Midterm 2 2023 Fall

> [!NOTE]
>
> **Q. A scheduler that minimizes context-switch overhead also minimizes average completion time.** *(Berkeley CS162 Fa23 MT2, Sp22 MT2)*
>
> ❌: FCFS switches least, yet averages 27 above, against 13 with short jobs first.

> [!NOTE]
>
> **Q. Priority donation, with a larger number for a higher priority. A (1) holds lock L1. Then, in order:**
>
> 1. **B (50), which holds lock L2, waits for L1**
> 2. **C (100) waits for L2**
> 3. **D (80) waits for L1**
> 4. **A releases L1**
>
> **Give the effective priorities of A and B after each step.** *(Berkeley CS162 Fa24 MT2, Fa23 MT2, Sp26 MT2)*
>
> Each row is the state after that step: each lock with its holder's own priority, then each waiter's effective priority.
>
> | After | L1 | L2 | A | B | Next |
> |:-:|---|---|:-:|:-:|---|
> | start | **A** 1 | **B** 50 | 1 | 50 | |
> | 1 | **A** 1<br>← **B** 50 | **B** 50 | max(1, 50) = 50 | 50 | chain: **C**'s 100 reaches **A** through **B** |
> | 2 | **A** 1<br>← **B** 100 | **B** 50<br>← **C** 100 | max(1, 100) = 100 | max(50, 100) = 100 | |
> | 3 | **A** 1<br>← **B** 100<br>← **D** 80 | **B** 50<br>← **C** 100 | max(1, 100, 80) = 100 | max(50, 100) = 100 | highest waiter gets L1: **B** 100 > **D** 80 |
> | 4 | **B** 50<br>← **D** 80 | **B** 50<br>← **C** 100 | 1 | max(50, 80, 100) = 100 | |

## CS162 Midterm 1 2023 Spring

> [!NOTE]
>
> **Q. Explain the difference between high-level file I/O and low-level file I/O. Give one advantage of each.** *(2026 spring midterm, Berkeley CS162 Sp23 MT1, Sp22 MT1)*
>
> | | High-level | Low-level |
> |---|---|---|
> | Interface | C library, `FILE *` (`fopen`, `fread`) | syscalls, fd (`open`, `read`) |
> | Buffer | in user space | none: every call is a syscall |
> | ➕ | fewer syscalls, formatted I/O | direct control, works on any fd |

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

## CS162 Midterm 1 2022 Fall

> [!NOTE]
>
> **Q. True or false, for a server that makes one thread per connection:** *(Berkeley CS162 Fa22 MT1, Fa20 MT1, Su20 Quiz1)*
>
> **Both the main thread and the new thread must close the connection socket, or the fd leaks.** ❌: one fd table, one `close` is enough.
>
> **When it is done, the new thread should also close the server socket.** ❌: the main thread could no longer `accept`.

## CS162 Midterm 2 2022 Fall

> [!NOTE]
>
> **Q. Assuming zero-cost context-switching time, is RR always better than FCFS?** *(slide question, Berkeley CS162 Sp22 MT2, Fa22 MT2, Princeton COS318 F11)*
>
> ❌: bad when all jobs have the same length. 10 jobs of 100 s, quantum 1 s:
>
> | Job | FIFO completion | RR completion |
> |:-:|:-:|:-:|
> | 1 | 100 | 991 |
> | 2 | 200 | 992 |
> | $k$ | $100k$ | $990 + k$ |
> | 10 | 1000 | 1000 |
>
> RR: 99 rounds of 10 s reach 990 with 1 s left each, then job $k$ finishes $k$ s later.
>
> $$
> \begin{aligned}
> \text{FIFO average} &= \frac{100 + 200 + \dots + 1000}{10} = \boldsymbol{550}\\
> \text{RR average} &= 990 + \frac{1 + 2 + \dots + 10}{10} = \boldsymbol{995.5}
> \end{aligned}
> $$

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa22 MT2, Sp24 MT2, Su21 MT1, Fa20 MT2, Fa21 MT2, Su20 Quiz2, Sp26 MT2, Sp19 MT2, Waterloo CS350 S14, UT CS372H Sp11)*
>
> **Only two threads exist, H (high) and L (low). H blocks on a lock that L holds, so the system needs priority donation.** ❌: L, the only ready thread, runs and releases.
>
> **A preemptive CPU scheduler eliminates deadlock.** ❌: a preempted thread keeps its locks.
>
> **A thread that avoids hold and wait can never be involved in a deadlock.** ❌: it can block on a deadlocked thread's lock.
>
> **Acquiring mutexes in one fixed order guarantees no deadlock.** ❌: threads can wait on condition variables.
>
> **If the banker's algorithm finds a grant safe, every thread will eventually finish.** ❌: a thread can loop forever.

## CS162 Midterm 1 2022 Spring

> [!NOTE]
>
> **Q. Explain the difference between high-level file I/O and low-level file I/O. Give one advantage of each.** *(2026 spring midterm, Berkeley CS162 Sp23 MT1, Sp22 MT1)*
>
> | | High-level | Low-level |
> |---|---|---|
> | Interface | C library, `FILE *` (`fopen`, `fread`) | syscalls, fd (`open`, `read`) |
> | Buffer | in user space | none: every call is a syscall |
> | ➕ | fewer syscalls, formatted I/O | direct control, works on any fd |

> [!NOTE]
>
> **Q. With the lecture's code and FIFO CV queues, these requests all arrive while R1 and R2 are still reading:**
>
> **R1 R2 R3 W1 W2 R4 W3 R5 R6 W4 R7 W5 W6 R8 R9 R10 W7**
>
> **In what order are they processed? Put requests that run together in braces.** *(Berkeley CS162 Sp26 MT1, Sp22 MT1, Sp20 MT1)*
>
> Each row is the state before its last column: who, then how many, each queue head first.
>
> | `AR` | `WR`<br>on `ok_to_read` | `AW` | `WW`<br>on `ok_to_write` | Next |
> |---|---|---|---|---|
> | 0 | 0 | 0 | 0 | **R1**–**R3** arrive, `AW + WW = 0` → read |
> | **R1**–**R3** 3 | 0 | 0 | 0 | **W1** arrives, `AW + AR > 0` → sleeps |
> | **R1**–**R3** 3 | 0 | 0 | **W1** 1 | **W2**–**W7** arrive, `AW + AR > 0` → sleep<br>**R4**–**R10** arrive, `AW + WW > 0` → sleep |
> | **R1**–**R3** 3 | **R4**–**R10** 7 | 0 | **W1**–**W7** 7 | **R1**–**R3** finish, `AR = 0`, `WW > 0` → signals the head |
> | 0 | **R4**–**R10** 7 | **W1** 1 | **W2**–**W7** 6 | **W1**–**W6** exit in turn, `WW > 0` → each signals the head |
> | 0 | **R4**–**R10** 7 | **W7** 1 | 0 | **W7** exits, `WW = 0`, `WR > 0` → broadcasts |
> | **R4**–**R10** 7 | 0 | 0 | 0 | **R4**–**R10** finish, `WW = 0` → no signal |
>
> `{R1 R2 R3} W1 W2 W3 W4 W5 W6 W7 {R4 R5 R6 R7 R8 R9 R10}`

## CS162 Midterm 2 2022 Spring

> [!NOTE]
>
> **Q. A scheduler that minimizes context-switch overhead also minimizes average completion time.** *(Berkeley CS162 Fa23 MT2, Sp22 MT2)*
>
> ❌: FCFS switches least, yet averages 27 above, against 13 with short jobs first.

> [!NOTE]
>
> **Q. Assuming zero-cost context-switching time, is RR always better than FCFS?** *(slide question, Berkeley CS162 Sp22 MT2, Fa22 MT2, Princeton COS318 F11)*
>
> ❌: bad when all jobs have the same length. 10 jobs of 100 s, quantum 1 s:
>
> | Job | FIFO completion | RR completion |
> |:-:|:-:|:-:|
> | 1 | 100 | 991 |
> | 2 | 200 | 992 |
> | $k$ | $100k$ | $990 + k$ |
> | 10 | 1000 | 1000 |
>
> RR: 99 rounds of 10 s reach 990 with 1 s left each, then job $k$ finishes $k$ s later.
>
> $$
> \begin{aligned}
> \text{FIFO average} &= \frac{100 + 200 + \dots + 1000}{10} = \boldsymbol{550}\\
> \text{RR average} &= 990 + \frac{1 + 2 + \dots + 10}{10} = \boldsymbol{995.5}
> \end{aligned}
> $$

## CS162 Midterm 1 2021 Fall

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT1, Sp24 MT1, Fa21 MT1, Fa20 MT1, Su20 Quiz1, Sp18 MT1, Fa17 MT2, Stanford CS111 Sp21 M1)*
>
> **The ISA could just as well split the syscall instruction in 2: one instruction sets the mode, another calls the handler at its kernel address.** ❌: a program could set kernel mode and keep running. `ecall` sets the mode and jumps to `stvec` in one HW step: no program knows a kernel address.
>
> **On a syscall, the processor looks at which syscall it is (`open`, `read`, `write`) to pick the entry of the interrupt vector.** ❌: all syscalls share one entry.
>
> **A syscall gets a pointer to a struct in user memory. The kernel checks the struct there, then copies it into kernel memory.** ❌: copy first. Another thread can change it.
>
> **With no syscalls, a program could never enter the kernel on purpose.** ❌: it can make an instruction fail.
>
> **When a process makes a syscall, the kernel must switch the active page table (`satp`) so the handler can reach kernel memory.** ❌: every page table also maps kernel space, faulting only in user mode → kernel entry alone makes it reachable.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2, Sp24 MT1, Sp24 MT2, Fa21 MT1, Sp19 MT1, Fa15 MT1)*
>
> **A child can send its parent the address of a stack variable through a pipe, so that both then use it by loads and stores.**
>
> ❌: the address is valid only in the child's address space.
>
> **It is possible for two processes to share information by reading and writing from a shared linked list.** ✅: map one shared page at the same virtual address in both, and keep the nodes and pointers inside it.
>
> **Each process has its own copy of the kernel's memory.** ❌: one kernel, shared by all processes.
>
> **After a child calls `exit(33)`, it stores 33 through the `status` pointer its parent passed to `wait`.** ❌: the kernel fills in `status` during `wait`.
>
> **A shell runs a program and waits for its result like this: it creates a thread, calls `exec` in that thread, and waits in the original thread.**
>
> ❌: `exec` replaces the **whole process**, all threads included.
>
> **Any two processes in a running system have a common ancestor (a process counts as its own ancestor).** ✅: all descend from the kernel's first task at boot, user processes through `init` (PID 1).
>
> **After the main thread calls `exit()`, explicitly or by returning from `main`, the other threads may run to completion before the process ends.**
>
> ❌: `exit` frees all the process's resources, all its threads included.
>
> **A process that calls `execv()` does not need to free any of its heap variables.** ✅: `exec` replaces the whole address space, heap included.
>
> **If a parent has several running threads at `fork()`, the child has several running threads right after.** ❌: the child has one thread, a copy of the one that called `fork`.

## CS162 Midterm 2 2021 Fall

> [!NOTE]
>
> **Q. Suppose that a system is in an unsafe state.**
>
> **Show that it is possible for the processes to complete their execution without entering a deadlocked state.** *(textbook 7.2, Berkeley CS162 Fa21 MT2, Su19 MT1, Su21 MT1)*
>
> A process may finish without asking for its maximum.
>
> Example: 12 instances, 2 available:
>
> | Process | Max | Holds | Need |
> |---|:-:|:-:|:-:|
> | P0 | 10 | 5 | 5 |
> | P1 | 4 | 2 | 2 |
> | P2 | 9 | 3 | 6 |
>
> **Unsafe**:
>
> | Process | Need ≤ Available? | Available after |
> |---|:-:|:-:|
> | start | | 12 − (5 + 2 + 3) = 2 |
> | **P0** | 5 ≤ 2 ❌ | 2 |
> | **P1** | 2 ≤ 2 ✅ | 2 + 2 = 4 |
> | **P2** | 6 ≤ 4 ❌ | 4 |
> | **P0** | 5 ≤ 4 ❌ | 4 |
>
> P0 and P2 are left → unsafe.
>
> **No deadlock**, when P2 finishes asking for no more:
>
> | Process | Asks for ≤ Available? | Available after |
> |---|:-:|:-:|
> | **P1** | 2 ≤ 2 ✅ | 2 + 2 = 4 |
> | **P2** | 0 ≤ 4 ✅ | 4 + 3 = 7 |
> | **P0** | 5 ≤ 7 ✅ | 7 + 5 = 12 |

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa22 MT2, Sp24 MT2, Su21 MT1, Fa20 MT2, Fa21 MT2, Su20 Quiz2, Sp26 MT2, Sp19 MT2, Waterloo CS350 S14, UT CS372H Sp11)*
>
> **Only two threads exist, H (high) and L (low). H blocks on a lock that L holds, so the system needs priority donation.** ❌: L, the only ready thread, runs and releases.
>
> **A preemptive CPU scheduler eliminates deadlock.** ❌: a preempted thread keeps its locks.
>
> **A thread that avoids hold and wait can never be involved in a deadlock.** ❌: it can block on a deadlocked thread's lock.
>
> **Acquiring mutexes in one fixed order guarantees no deadlock.** ❌: threads can wait on condition variables.
>
> **If the banker's algorithm finds a grant safe, every thread will eventually finish.** ❌: a thread can loop forever.

## CS162 Midterm 1 2021 Summer

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp20 MT1, Sp24 MT1, Fa26 MT1, Su20 Quiz1, Su21 MT1, Fa15 MT1, Fa20 MT1)*
>
> **One server IP address and port can serve many clients at once, even two browser tabs on one machine, and their streams never mix.** ✅: the tabs differ in **source port**.
>
> **A client talks to the server by `read` and `write` on the fd from `socket`.** ✅: after `connect`.
>
> **A server talks to a client by `read` and `write` on the fd from `socket`.** ❌: use the new fd from `accept`.
>
> **A network server calls `bind` on a socket, then calls `listen` in a loop to wait for new clients.** ❌: `listen` once, `accept` in the loop.

> [!NOTE]
>
> **Q. Suppose that a system is in an unsafe state.**
>
> **Show that it is possible for the processes to complete their execution without entering a deadlocked state.** *(textbook 7.2, Berkeley CS162 Fa21 MT2, Su19 MT1, Su21 MT1)*
>
> A process may finish without asking for its maximum.
>
> Example: 12 instances, 2 available:
>
> | Process | Max | Holds | Need |
> |---|:-:|:-:|:-:|
> | P0 | 10 | 5 | 5 |
> | P1 | 4 | 2 | 2 |
> | P2 | 9 | 3 | 6 |
>
> **Unsafe**:
>
> | Process | Need ≤ Available? | Available after |
> |---|:-:|:-:|
> | start | | 12 − (5 + 2 + 3) = 2 |
> | **P0** | 5 ≤ 2 ❌ | 2 |
> | **P1** | 2 ≤ 2 ✅ | 2 + 2 = 4 |
> | **P2** | 6 ≤ 4 ❌ | 4 |
> | **P0** | 5 ≤ 4 ❌ | 4 |
>
> P0 and P2 are left → unsafe.
>
> **No deadlock**, when P2 finishes asking for no more:
>
> | Process | Asks for ≤ Available? | Available after |
> |---|:-:|:-:|
> | **P1** | 2 ≤ 2 ✅ | 2 + 2 = 4 |
> | **P2** | 0 ≤ 4 ✅ | 4 + 3 = 7 |
> | **P0** | 5 ≤ 7 ✅ | 7 + 5 = 12 |

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa22 MT2, Sp24 MT2, Su21 MT1, Fa20 MT2, Fa21 MT2, Su20 Quiz2, Sp26 MT2, Sp19 MT2, Waterloo CS350 S14, UT CS372H Sp11)*
>
> **Only two threads exist, H (high) and L (low). H blocks on a lock that L holds, so the system needs priority donation.** ❌: L, the only ready thread, runs and releases.
>
> **A preemptive CPU scheduler eliminates deadlock.** ❌: a preempted thread keeps its locks.
>
> **A thread that avoids hold and wait can never be involved in a deadlock.** ❌: it can block on a deadlocked thread's lock.
>
> **Acquiring mutexes in one fixed order guarantees no deadlock.** ❌: threads can wait on condition variables.
>
> **If the banker's algorithm finds a grant safe, every thread will eventually finish.** ❌: a thread can loop forever.

## CS162 Midterm 1 2021 Spring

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

## CS162 Midterm 2 2021 Spring

> [!NOTE]
>
> **Q. Which of the following scheduling algorithms could result in starvation?**
>
> a. First-come, first-served
>
> **b. Shortest job first**
>
> c. Round robin
>
> **d. Priority** *(textbook 6.19, Berkeley CS162 Sp20 MT1, Sp21 MT2)*
>
> - a ❌: every process reaches the head
> - b ✅: shorter jobs keep arriving
> - c ❌: waits at most $(n-1)q$
> - d ✅: higher-priority jobs keep arriving

## CS162 Midterm 1 2020 Fall

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT1, Sp24 MT1, Fa21 MT1, Fa20 MT1, Su20 Quiz1, Sp18 MT1, Fa17 MT2, Stanford CS111 Sp21 M1)*
>
> **The ISA could just as well split the syscall instruction in 2: one instruction sets the mode, another calls the handler at its kernel address.** ❌: a program could set kernel mode and keep running. `ecall` sets the mode and jumps to `stvec` in one HW step: no program knows a kernel address.
>
> **On a syscall, the processor looks at which syscall it is (`open`, `read`, `write`) to pick the entry of the interrupt vector.** ❌: all syscalls share one entry.
>
> **A syscall gets a pointer to a struct in user memory. The kernel checks the struct there, then copies it into kernel memory.** ❌: copy first. Another thread can change it.
>
> **With no syscalls, a program could never enter the kernel on purpose.** ❌: it can make an instruction fail.
>
> **When a process makes a syscall, the kernel must switch the active page table (`satp`) so the handler can reach kernel memory.** ❌: every page table also maps kernel space, faulting only in user mode → kernel entry alone makes it reachable.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Su20 Quiz1, Fa24 MT1, Sp25 MT1, Sp24 MT1, Fa20 MT1, Fa25 MT1)*
>
> **You read the first 10 bytes of a large file right after opening it. `fread` and `read` copy the data the same number of times on its way to your array.** ❌: `read` copies once, `fread` twice.
>
> **Not every call to `fread` must call `read` to get the file's data.** ✅: `fread` serves from its user-space buffer, calls `read` only when the buffer is empty.
>
> **A process that reads a file through a `FILE *` has the data buffered twice: in the kernel and in its own address space.** ✅: the kernel's and the `FILE`'s.
>
> **One fd number can refer to different files in different threads of a process.** ❌: threads share one fd table.
>
> **After `exec`, a process can still read and write the fds it had open, though its address space was replaced.** ✅: the fd table is kernel state.
>
> **One fd number can refer to different files in different processes.** ✅: each process has its own fd table.
>
> **A user program can't overwrite the reserved fds 0, 1 and 2 (stdin, stdout, stderr).** ❌: `dup2` reassigns them.
>
> **Open file descriptions keep track of the file offset.** ✅: `f_pos`, so successive `read`s walk through the file.
>
> **An `lseek()` in one process can change another process's writing position.** ✅: after `fork`, both fds share one description and its offset.
>
> **Right after `fork()`, the child's fd table points to duplicated open file descriptions.** ❌: the fds are copied, the descriptions aliased.

> [!NOTE]
>
> **Q. `montymole.txt` exists and is empty. All calls succeed.**
>
> ```c
>     int fd1 = open("montymole.txt", O_WRONLY);
>     int fd2 = open("montymole.txt", O_WRONLY);
>     write(fd1, "mole", 4);
>     write(fd2, "whack", 5);
>     write(fd2, "mole", 4);
>     write(fd1, "mole", 4);
>     write(fd1, "mole", 4);
> ```
>
> **What does the file hold afterwards?** *(Berkeley CS162 Fa20 MT1)*
>
> Two `open` calls → 2 descriptions → independent positions.
>
> | Step | fd1's position | fd2's position | File |
> |---|:-:|:-:|---|
> | both `open`s | 0 | 0 | empty |
> | `write(fd1, "mole", 4)` | 4 | 0 | `mole` |
> | `write(fd2, "whack", 5)` | 4 | 5 | `whack` |
> | `write(fd2, "mole", 4)` | 4 | 9 | `whackmole` |
> | `write(fd1, "mole", 4)` | 8 | 9 | `whacmolee` |
> | `write(fd1, "mole", 4)` | 12 | 9 | `whacmolemole` |
>
> **`whacmolemole`**

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp20 MT1, Sp24 MT1, Fa26 MT1, Su20 Quiz1, Su21 MT1, Fa15 MT1, Fa20 MT1)*
>
> **One server IP address and port can serve many clients at once, even two browser tabs on one machine, and their streams never mix.** ✅: the tabs differ in **source port**.
>
> **A client talks to the server by `read` and `write` on the fd from `socket`.** ✅: after `connect`.
>
> **A server talks to a client by `read` and `write` on the fd from `socket`.** ❌: use the new fd from `accept`.
>
> **A network server calls `bind` on a socket, then calls `listen` in a loop to wait for new clients.** ❌: `listen` once, `accept` in the loop.

> [!NOTE]
>
> **Q. True or false, for a server that makes one thread per connection:** *(Berkeley CS162 Fa22 MT1, Fa20 MT1, Su20 Quiz1)*
>
> **Both the main thread and the new thread must close the connection socket, or the fd leaks.** ❌: one fd table, one `close` is enough.
>
> **When it is done, the new thread should also close the server socket.** ❌: the main thread could no longer `accept`.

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
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Fa20 MT1, Sp24 MT1, UT Austin CS395T F10)*
>
> **With a monitor, a thread must release the lock itself before it sleeps on a CV.** ❌: `cond_wait` releases it.
>
> **After waking, a thread must re-acquire the lock itself.** ❌: `cond_wait` re-acquires it.
>
> **Sleeping inside a critical section needs special HW to avoid deadlock.** ❌: a sleeping thread holds no lock.
>
> **A thread returns from `cond_wait` although no thread called `cond_signal` or `cond_broadcast`: the implementation has a bug.** ❌: spurious wakeups are allowed.

## CS162 Midterm 2 2020 Fall

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa22 MT2, Sp24 MT2, Su21 MT1, Fa20 MT2, Fa21 MT2, Su20 Quiz2, Sp26 MT2, Sp19 MT2, Waterloo CS350 S14, UT CS372H Sp11)*
>
> **Only two threads exist, H (high) and L (low). H blocks on a lock that L holds, so the system needs priority donation.** ❌: L, the only ready thread, runs and releases.
>
> **A preemptive CPU scheduler eliminates deadlock.** ❌: a preempted thread keeps its locks.
>
> **A thread that avoids hold and wait can never be involved in a deadlock.** ❌: it can block on a deadlocked thread's lock.
>
> **Acquiring mutexes in one fixed order guarantees no deadlock.** ❌: threads can wait on condition variables.
>
> **If the banker's algorithm finds a grant safe, every thread will eventually finish.** ❌: a thread can loop forever.

## CS162 Quiz 1 2020 Summer

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT1, Sp24 MT1, Fa21 MT1, Fa20 MT1, Su20 Quiz1, Sp18 MT1, Fa17 MT2, Stanford CS111 Sp21 M1)*
>
> **The ISA could just as well split the syscall instruction in 2: one instruction sets the mode, another calls the handler at its kernel address.** ❌: a program could set kernel mode and keep running. `ecall` sets the mode and jumps to `stvec` in one HW step: no program knows a kernel address.
>
> **On a syscall, the processor looks at which syscall it is (`open`, `read`, `write`) to pick the entry of the interrupt vector.** ❌: all syscalls share one entry.
>
> **A syscall gets a pointer to a struct in user memory. The kernel checks the struct there, then copies it into kernel memory.** ❌: copy first. Another thread can change it.
>
> **With no syscalls, a program could never enter the kernel on purpose.** ❌: it can make an instruction fail.
>
> **When a process makes a syscall, the kernel must switch the active page table (`satp`) so the handler can reach kernel memory.** ❌: every page table also maps kernel space, faulting only in user mode → kernel entry alone makes it reachable.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Su20 Quiz1, Fa24 MT1, Sp25 MT1, Sp24 MT1, Fa20 MT1, Fa25 MT1)*
>
> **You read the first 10 bytes of a large file right after opening it. `fread` and `read` copy the data the same number of times on its way to your array.** ❌: `read` copies once, `fread` twice.
>
> **Not every call to `fread` must call `read` to get the file's data.** ✅: `fread` serves from its user-space buffer, calls `read` only when the buffer is empty.
>
> **A process that reads a file through a `FILE *` has the data buffered twice: in the kernel and in its own address space.** ✅: the kernel's and the `FILE`'s.
>
> **One fd number can refer to different files in different threads of a process.** ❌: threads share one fd table.
>
> **After `exec`, a process can still read and write the fds it had open, though its address space was replaced.** ✅: the fd table is kernel state.
>
> **One fd number can refer to different files in different processes.** ✅: each process has its own fd table.
>
> **A user program can't overwrite the reserved fds 0, 1 and 2 (stdin, stdout, stderr).** ❌: `dup2` reassigns them.
>
> **Open file descriptions keep track of the file offset.** ✅: `f_pos`, so successive `read`s walk through the file.
>
> **An `lseek()` in one process can change another process's writing position.** ✅: after `fork`, both fds share one description and its offset.
>
> **Right after `fork()`, the child's fd table points to duplicated open file descriptions.** ❌: the fds are copied, the descriptions aliased.

> [!NOTE]
>
> **Q. `f1.txt` starts empty. How many lines does each program print?** *(UTK CS360 Sp23, Berkeley CS162 Su20 Quiz1)*
>
> ```c
>     // (1)
>     int fd = open("f1.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);
>     write(fd, "Hi\n", 3);
>     int p = fork();
>     write(fd, "Hi\n", 3);
>     close(fd);
>
>     // (2)
>     FILE *f = fopen("f1.txt", "w");
>     fprintf(f, "Hi\n");
>     int p = fork();
>     fprintf(f, "Hi\n");
>     fclose(f);
>
>     // both end with
>     if (p > 0) {
>         sleep(1);
>         execlp("cat", "cat", "f1.txt", NULL);
>     }
> ```
>
> | Program (1) | Position<br>`Hi\n`: 3 bytes | `f1.txt` |
> |---|:-:|:-:|
> | `open` | 0 | empty |
> | `write` | 3 | 1 line |
> | `fork`: shares the position<br>**each process**: `write` | 9 | 3 lines |
>
> | Program (2) | Parent's buffer | Child's buffer | Position<br>`Hi\n`: 3 bytes | `f1.txt` |
> |---|:-:|:-:|:-:|:-:|
> | `fopen` | empty | | 0 | empty |
> | `fprintf` | 1 line | | 0 | empty |
> | `fork`: copies the buffer<br>shares the position | 1 line | 1 line | 0 | empty |
> | **each process**: `fprintf` | 2 lines | 2 lines | 0 | empty |
> | **each process**: `fclose` | empty | empty | 12 | 4 lines |
>
> **(1) prints 3 lines, (2) prints 4.**

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp20 MT1, Sp24 MT1, Fa26 MT1, Su20 Quiz1, Su21 MT1, Fa15 MT1, Fa20 MT1)*
>
> **One server IP address and port can serve many clients at once, even two browser tabs on one machine, and their streams never mix.** ✅: the tabs differ in **source port**.
>
> **A client talks to the server by `read` and `write` on the fd from `socket`.** ✅: after `connect`.
>
> **A server talks to a client by `read` and `write` on the fd from `socket`.** ❌: use the new fd from `accept`.
>
> **A network server calls `bind` on a socket, then calls `listen` in a loop to wait for new clients.** ❌: `listen` once, `accept` in the loop.

> [!NOTE]
>
> **Q. This server creates a new process for each client.** *(Berkeley CS162 Sp15 MT1, Su20 Quiz1)*
>
> ```c
>     for (;;) {
>         int conn_socket = accept(server_socket, NULL, NULL);
>         if (fork() == 0) {
>             close(server_socket);
>             serve_client(conn_socket);
>             exit(0);
>         } else {
>             close(conn_socket);
>         }
>     }
> ```
>
> **(a) Only the child should close the connection socket, since the parent can't know when the child is done with it.**
>
> ❌: each has its own fd and closes that.
>
> **(b) After serving $\boldsymbol{n}$ clients, how many times has the server called `socket`, `bind`, `listen`, `connect` and `accept`?**
>
> | When | `socket` | `bind` | `listen` | `connect` | `accept` | Next |
> |---|:-:|:-:|:-:|:-:|:-:|---|
> | start | 0 | 0 | 0 | 0 | 0 | setup, before the loop: `socket`, `bind`, `listen` once each |
> | setup done | 1 | 1 | 1 | 0 | 0 | each client: one pass of the loop, `accept` + 1. `connect` runs only in the client |
> | $n$ clients served | 1 | 1 | 1 | 0 | $n$ | |
>
> **(c) Is deleting `close(server_socket)` a resource leak?**
>
> ❌: the child exits soon, and the OS closes its fds.
>
> **(d) Is deleting the parent's `close(conn_socket)` a resource leak?**
>
> ✅: the parent never exits → one more open fd per connection.

> [!NOTE]
>
> **Q. True or false, for a server that makes one thread per connection:** *(Berkeley CS162 Fa22 MT1, Fa20 MT1, Su20 Quiz1)*
>
> **Both the main thread and the new thread must close the connection socket, or the fd leaks.** ❌: one fd table, one `close` is enough.
>
> **When it is done, the new thread should also close the server socket.** ❌: the main thread could no longer `accept`.

## CS162 Quiz 2 2020 Summer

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
> **Q. True or false:** *(Berkeley CS162 Fa22 MT2, Sp24 MT2, Su21 MT1, Fa20 MT2, Fa21 MT2, Su20 Quiz2, Sp26 MT2, Sp19 MT2, Waterloo CS350 S14, UT CS372H Sp11)*
>
> **Only two threads exist, H (high) and L (low). H blocks on a lock that L holds, so the system needs priority donation.** ❌: L, the only ready thread, runs and releases.
>
> **A preemptive CPU scheduler eliminates deadlock.** ❌: a preempted thread keeps its locks.
>
> **A thread that avoids hold and wait can never be involved in a deadlock.** ❌: it can block on a deadlocked thread's lock.
>
> **Acquiring mutexes in one fixed order guarantees no deadlock.** ❌: threads can wait on condition variables.
>
> **If the banker's algorithm finds a grant safe, every thread will eventually finish.** ❌: a thread can loop forever.

## CS162 Midterm 1 2020 Spring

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

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp20 MT1, Sp24 MT1, Fa26 MT1, Su20 Quiz1, Su21 MT1, Fa15 MT1, Fa20 MT1)*
>
> **One server IP address and port can serve many clients at once, even two browser tabs on one machine, and their streams never mix.** ✅: the tabs differ in **source port**.
>
> **A client talks to the server by `read` and `write` on the fd from `socket`.** ✅: after `connect`.
>
> **A server talks to a client by `read` and `write` on the fd from `socket`.** ❌: use the new fd from `accept`.
>
> **A network server calls `bind` on a socket, then calls `listen` in a loop to wait for new clients.** ❌: `listen` once, `accept` in the loop.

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
> **Q. With the lecture's code and FIFO CV queues, these requests all arrive while R1 and R2 are still reading:**
>
> **R1 R2 R3 W1 W2 R4 W3 R5 R6 W4 R7 W5 W6 R8 R9 R10 W7**
>
> **In what order are they processed? Put requests that run together in braces.** *(Berkeley CS162 Sp26 MT1, Sp22 MT1, Sp20 MT1)*
>
> Each row is the state before its last column: who, then how many, each queue head first.
>
> | `AR` | `WR`<br>on `ok_to_read` | `AW` | `WW`<br>on `ok_to_write` | Next |
> |---|---|---|---|---|
> | 0 | 0 | 0 | 0 | **R1**–**R3** arrive, `AW + WW = 0` → read |
> | **R1**–**R3** 3 | 0 | 0 | 0 | **W1** arrives, `AW + AR > 0` → sleeps |
> | **R1**–**R3** 3 | 0 | 0 | **W1** 1 | **W2**–**W7** arrive, `AW + AR > 0` → sleep<br>**R4**–**R10** arrive, `AW + WW > 0` → sleep |
> | **R1**–**R3** 3 | **R4**–**R10** 7 | 0 | **W1**–**W7** 7 | **R1**–**R3** finish, `AR = 0`, `WW > 0` → signals the head |
> | 0 | **R4**–**R10** 7 | **W1** 1 | **W2**–**W7** 6 | **W1**–**W6** exit in turn, `WW > 0` → each signals the head |
> | 0 | **R4**–**R10** 7 | **W7** 1 | 0 | **W7** exits, `WW = 0`, `WR > 0` → broadcasts |
> | **R4**–**R10** 7 | 0 | 0 | 0 | **R4**–**R10** finish, `WW = 0` → no signal |
>
> `{R1 R2 R3} W1 W2 W3 W4 W5 W6 W7 {R4 R5 R6 R7 R8 R9 R10}`

> [!NOTE]
>
> **Q. Requests must run in logical arrival order, with as many parallel reads as possible.**
>
> **The monitor is Mesa, with FIFO CV queues and only two CVs. A single `access_db(new_type)` serves both classes (0 = read, 1 = write); `lock` protects the state.** *(Berkeley CS162 Sp26 MT1, Sp24 MT2, Sp20 MT1)*
>
> ```c
>     access_db(int new_type) {
>         acquire(&lock);
>         if (num_stalled + num_on_deck > 0) {
>             num_stalled++;
>             cond_wait(&stall_queue, &lock);
>             num_stalled--;
>         }
>         while (num_accessing > 0 && (new_type == 1 || cur_type == 1)) {
>             num_on_deck++;
>             cond_wait(&on_deck_queue, &lock);
>             num_on_deck--;
>         }
>         num_accessing++;
>         cur_type = new_type;
>         cond_signal(&stall_queue);
>         release(&lock);
>
>         access_database(new_type);
>
>         acquire(&lock);
>         num_accessing--;
>         cond_signal(&on_deck_queue);
>         release(&lock);
>     }
> ```
>
> The 4 decisions:
>
> 1. waits while: a newcomer, anyone stalled or on deck (FIFO); the one on deck, `num_accessing > 0` and a write involved
> 2. state: `num_stalled`, `num_on_deck`, `num_accessing`, `cur_type`
> 3. CVs: `stall_queue` = the line, `on_deck_queue` = its head
> 4. wake: in → signal `stall_queue`, the next request steps up; out → signal `on_deck_queue`, the head re-checks
>
> - `if` at the stall: a `while` re-sleeps at the tail → out of order, and no one is left to signal: the line hangs
> - `while` on deck: every exit signals, compatible or not
> - the lecture's code fails: 1 CV per class loses the order between readers and writers

> [!NOTE]
>
> **Q. Which of the following scheduling algorithms could result in starvation?**
>
> a. First-come, first-served
>
> **b. Shortest job first**
>
> c. Round robin
>
> **d. Priority** *(textbook 6.19, Berkeley CS162 Sp20 MT1, Sp21 MT2)*
>
> - a ❌: every process reaches the head
> - b ✅: shorter jobs keep arriving
> - c ❌: waits at most $(n-1)q$
> - d ✅: higher-priority jobs keep arriving

> [!NOTE]
>
> **Q. Fill in the running job of each time slot under FCFS, SRTF and RR with $\boldsymbol{q = 1}$.**
>
> **In this RR, a new job enters at the head of the queue; an expired job goes to the tail.** *(Berkeley CS162 Sp26 MT2, Sp24 MT2, Sp20 MT1)*
>
> | Job | Arrival | CPU |
> |---|:-:|:-:|
> | A | 0 | 2 |
> | B | 1 | 5 |
> | C | 3 | 3 |
> | D | 6 | 3 |
> | E | 8 | 3 |
>
> FCFS: arrival order, each runs to its end.
>
> Each row is the state at time $t$, each job with its time left.
>
> SRTF, the ready jobs shortest first:
>
> | $\boldsymbol{t}$ | Ready | Next |
> |:-:|---|---|
> | 0 | **A** 2 | **B** arrives at 1 |
> | 1 | **A** 1<br>**B** 5 | |
> | 2 | **B** 5 | **C** arrives at 3, preempts **B** |
> | 3 | **C** 3<br>**B** 4 | **D** arrives at 6 |
> | 6 | **D** 3<br>**B** 4 | **E** arrives at 8 |
> | 8 | **D** 1<br>**E** 3<br>**B** 4 | |
> | 9 | **E** 3<br>**B** 4 | |
> | 12 | **B** 4 | **B** done at 16 |
>
> RR, the queue head first:
>
> | $\boldsymbol{t}$ | Queue<br>quantum 1 | Next |
> |:-:|---|---|
> | 0 | **A** 2 | **B** arrives at 1 → head |
> | 1 | **B** 5<br>**A** 1 | **C** arrives at 3 → head |
> | 3 | **C** 3<br>**B** 4 | **D** arrives at 6 → head |
> | 6 | **D** 3<br>**B** 3<br>**C** 1 | **E** arrives at 8 → head |
> | 8 | **E** 3<br>**C** 1<br>**D** 2<br>**B** 2 | **C** done at 10 |
> | 12 | **E** 2<br>**D** 1<br>**B** 1 | **D** done at 14 |
> | 15 | **E** 1 | **E** done at 16 |
>
> | Slot | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 | 14 | 15 |
> |---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|
> | FCFS | A | A | B | B | B | B | B | C | C | C | D | D | D | E | E | E |
> | SRTF | A | A | B | C | C | C | D | D | D | E | E | E | B | B | B | B |
> | RR | A | B | A | C | B | C | D | B | E | C | D | B | E | D | B | E |

## CS162 Midterm 1 2019 Summer

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa24 MT1, Su19 MT1, Stanford CS140 F06)*
>
> **A thread can't be preempted while it is inside a critical section.** ❌: the timer can still switch it out.
>
> **Four threads share a variable and a lock, and a thread always holds the lock when it touches the variable.**
>
> **Can the variable still be in a race condition?** ✅: the check and the update can be 2 critical sections.

> [!NOTE]
>
> **Q. Suppose that a system is in an unsafe state.**
>
> **Show that it is possible for the processes to complete their execution without entering a deadlocked state.** *(textbook 7.2, Berkeley CS162 Fa21 MT2, Su19 MT1, Su21 MT1)*
>
> A process may finish without asking for its maximum.
>
> Example: 12 instances, 2 available:
>
> | Process | Max | Holds | Need |
> |---|:-:|:-:|:-:|
> | P0 | 10 | 5 | 5 |
> | P1 | 4 | 2 | 2 |
> | P2 | 9 | 3 | 6 |
>
> **Unsafe**:
>
> | Process | Need ≤ Available? | Available after |
> |---|:-:|:-:|
> | start | | 12 − (5 + 2 + 3) = 2 |
> | **P0** | 5 ≤ 2 ❌ | 2 |
> | **P1** | 2 ≤ 2 ✅ | 2 + 2 = 4 |
> | **P2** | 6 ≤ 4 ❌ | 4 |
> | **P0** | 5 ≤ 4 ❌ | 4 |
>
> P0 and P2 are left → unsafe.
>
> **No deadlock**, when P2 finishes asking for no more:
>
> | Process | Asks for ≤ Available? | Available after |
> |---|:-:|:-:|
> | **P1** | 2 ≤ 2 ✅ | 2 + 2 = 4 |
> | **P2** | 0 ≤ 4 ✅ | 4 + 3 = 7 |
> | **P0** | 5 ≤ 7 ✅ | 7 + 5 = 12 |

## CS162 Midterm 1 2019 Spring

> [!NOTE]
>
> **Q. All `fork`s succeed.**
>
> ```c
>     int main(void) {
>         if (fork() == 0) {
>             fork();
>             exit(0);
>         }
>         if (wait(NULL) == -1) return 1;
>         if (wait(NULL) == -1) return 1;
>         return 0;
>     }
> ```
>
> **This program always returns 0.** *(Berkeley CS162 Sp26 MT1, Sp19 MT1)*
>
> ❌: it returns 1.
>
> | After | 100's children | 101's children | `wait` returns |
> |---|:-:|:-:|:-:|
> | **100** `fork()` | 101 | none | |
> | **101** `fork()` | 101 | 102 | |
> | **100** first `wait` | none | | 101 |
> | **100** second `wait` | none | | $-1$ → `return 1` |
>
> 102 is a grandchild of 100: it doesn't count.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2, Sp24 MT1, Sp24 MT2, Fa21 MT1, Sp19 MT1, Fa15 MT1)*
>
> **A child can send its parent the address of a stack variable through a pipe, so that both then use it by loads and stores.**
>
> ❌: the address is valid only in the child's address space.
>
> **It is possible for two processes to share information by reading and writing from a shared linked list.** ✅: map one shared page at the same virtual address in both, and keep the nodes and pointers inside it.
>
> **Each process has its own copy of the kernel's memory.** ❌: one kernel, shared by all processes.
>
> **After a child calls `exit(33)`, it stores 33 through the `status` pointer its parent passed to `wait`.** ❌: the kernel fills in `status` during `wait`.
>
> **A shell runs a program and waits for its result like this: it creates a thread, calls `exec` in that thread, and waits in the original thread.**
>
> ❌: `exec` replaces the **whole process**, all threads included.
>
> **Any two processes in a running system have a common ancestor (a process counts as its own ancestor).** ✅: all descend from the kernel's first task at boot, user processes through `init` (PID 1).
>
> **After the main thread calls `exit()`, explicitly or by returning from `main`, the other threads may run to completion before the process ends.**
>
> ❌: `exit` frees all the process's resources, all its threads included.
>
> **A process that calls `execv()` does not need to free any of its heap variables.** ✅: `exec` replaces the whole address space, heap included.
>
> **If a parent has several running threads at `fork()`, the child has several running threads right after.** ❌: the child has one thread, a copy of the one that called `fork`.

> [!NOTE]
>
> **Q. Signals and termination:** *(Berkeley CS162 Sp26 MT1, Fa24 MT1, Sp19 MT1)*
>
> **(a) A process installs a `SIGINT` handler that doesn't call `exit`. Now it can't be terminated.**
>
> ❌: `SIGKILL` can't be caught.
>
> **(b) Which of these always terminate the running process?**
>
> **Receiving `SIGKILL`** ✅: its action can't be changed.
>
> A segmentation fault (`SIGSEGV`) ❌: a handler can catch it.
>
> An interrupt ❌: the handler returns, and the process resumes.
>
> A syscall ❌: it returns to the process, unless it is `exit`.
>
> **(c) A child sends `SIGKILL` to its parent. What happens to each, and can the parent prevent it?**
>
> The parent dies and can't prevent it. The child runs on as an **orphan**.
>
> **(d) In "Segmentation fault (core dumped)", "core dumped" means a CPU core is removed from the scheduling queue and restarted.**
>
> ❌: "core" is core memory, the RAM of early computers: the process's memory is written to a file on disk.

> [!NOTE]
>
> **Q. stdout is a terminal, no call fails, and the child's PID is 1234.**
>
> ```c
>     int main(void) {
>         printf("Starting main\n");
>         int file_fd = open("test.txt", O_WRONLY | O_TRUNC | O_CREAT, 0666);
>         int new_fd = dup(STDOUT_FILENO);
>         dup2(file_fd, STDOUT_FILENO);
>         pid_t child_pid = fork();
>         if (child_pid != 0) {
>             wait(NULL);
>             printf("In parent\n");
>         } else {
>             dup2(new_fd, STDOUT_FILENO);
>             printf("In child\n");
>         }
>         printf("Ending main: %d\n", child_pid);
>     }
> ```
>
> **Where does each line go?** *(Berkeley CS162 Sp26 MT1, Sp19 MT1)*
>
> stdout is a terminal → line-buffered: each `\n` flushes to fd 1's target at that moment.
>
> | Step | Parent's<br>fd 1 | Child's<br>fd 1 | fd 3<br>`file_fd` | fd 4<br>`new_fd` | Next |
> |---|:-:|:-:|:-:|:-:|---|
> | `printf("Starting main\n")` | terminal | | | | `Starting main` → terminal |
> | `open(…)` returns 3 | terminal | | `test.txt` | | |
> | `dup(STDOUT_FILENO)` returns 4 | terminal | | `test.txt` | terminal | |
> | `dup2(file_fd, STDOUT_FILENO)` | `test.txt` | | `test.txt` | terminal | |
> | `fork()`: copies the fd table | `test.txt` | `test.txt` | `test.txt` | terminal | stdout's buffer is empty<br>**parent** waits |
> | **child**: `dup2(new_fd, STDOUT_FILENO)` | `test.txt` | terminal | `test.txt` | terminal | |
> | **child**: both `printf`s | `test.txt` | terminal | `test.txt` | terminal | `In child` → terminal<br>`Ending main: 0` → terminal |
> | **parent**: both `printf`s | `test.txt` | | `test.txt` | terminal | `In parent` → `test.txt`<br>`Ending main: 1234` → `test.txt` |
>
> | Terminal | `test.txt` |
> |---|---|
> | `Starting main`<br>`In child`<br>`Ending main: 0` | `In parent`<br>`Ending main: 1234` |

> [!NOTE]
>
> **Q. Monitors and semaphores can each be built from the other, under Mesa scheduling.** *(Berkeley CS162 Sp19 MT1, Sp24 MT2, Fa26 MT1)*
>
> **(a) Build a semaphore from a lock and a CV.**
>
> ```c
>     P(sem_t *s) {
>         acquire(&s->lock);
>         while (s->value == 0) {
>             cond_wait(&s->cv, &s->lock);
>         }
>         s->value--;
>         release(&s->lock);
>     }
>
>     V(sem_t *s) {
>         acquire(&s->lock);
>         s->value++;
>         cond_signal(&s->cv);
>         release(&s->lock);
>     }
> ```
>
> **(b) Build a lock from a semaphore.**
>
> A semaphore at 1: `acquire` is `P()`, `release` is `V()`.
>
> **(c) Build a CV from a semaphore and that lock, with no lists, queues or arrays.**
>
> ```c
>     // called holding the lock, s starts at 0, n = threads waiting
>     cond_wait(cond_t *cv, lock_t *lock) {
>         cv->n++;
>         release(lock);
>         P(&cv->s);                // a V() after the release is remembered
>         acquire(lock);
>     }
>
>     cond_signal(cond_t *cv) {
>         if (cv->n > 0) {          // no waiter → no V(): the signal is lost
>             cv->n--;
>             V(&cv->s);
>         }
>     }
> ```
>
> `cond_broadcast`: the same with `while` in place of `if`.

## CS162 Midterm 2 2019 Spring

> [!NOTE]
>
> **Q. SRTF is the best preemptive scheduler an OS can implement, for average completion time.** *(Berkeley CS162 Sp26 MT2, Sp24 MT2, Sp19 MT2)*
>
> ❌: no OS can implement it: it needs future bursts.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa22 MT2, Sp24 MT2, Su21 MT1, Fa20 MT2, Fa21 MT2, Su20 Quiz2, Sp26 MT2, Sp19 MT2, Waterloo CS350 S14, UT CS372H Sp11)*
>
> **Only two threads exist, H (high) and L (low). H blocks on a lock that L holds, so the system needs priority donation.** ❌: L, the only ready thread, runs and releases.
>
> **A preemptive CPU scheduler eliminates deadlock.** ❌: a preempted thread keeps its locks.
>
> **A thread that avoids hold and wait can never be involved in a deadlock.** ❌: it can block on a deadlocked thread's lock.
>
> **Acquiring mutexes in one fixed order guarantees no deadlock.** ❌: threads can wait on condition variables.
>
> **If the banker's algorithm finds a grant safe, every thread will eventually finish.** ❌: a thread can loop forever.

## CS162 Midterm 1 2018 Spring

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT1, Sp24 MT1, Fa21 MT1, Fa20 MT1, Su20 Quiz1, Sp18 MT1, Fa17 MT2, Stanford CS111 Sp21 M1)*
>
> **The ISA could just as well split the syscall instruction in 2: one instruction sets the mode, another calls the handler at its kernel address.** ❌: a program could set kernel mode and keep running. `ecall` sets the mode and jumps to `stvec` in one HW step: no program knows a kernel address.
>
> **On a syscall, the processor looks at which syscall it is (`open`, `read`, `write`) to pick the entry of the interrupt vector.** ❌: all syscalls share one entry.
>
> **A syscall gets a pointer to a struct in user memory. The kernel checks the struct there, then copies it into kernel memory.** ❌: copy first. Another thread can change it.
>
> **With no syscalls, a program could never enter the kernel on purpose.** ❌: it can make an instruction fail.
>
> **When a process makes a syscall, the kernel must switch the active page table (`satp`) so the handler can reach kernel memory.** ❌: every page table also maps kernel space, faulting only in user mode → kernel entry alone makes it reachable.

## CS162 Midterm 2 2017 Fall

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT1, Sp24 MT1, Fa21 MT1, Fa20 MT1, Su20 Quiz1, Sp18 MT1, Fa17 MT2, Stanford CS111 Sp21 M1)*
>
> **The ISA could just as well split the syscall instruction in 2: one instruction sets the mode, another calls the handler at its kernel address.** ❌: a program could set kernel mode and keep running. `ecall` sets the mode and jumps to `stvec` in one HW step: no program knows a kernel address.
>
> **On a syscall, the processor looks at which syscall it is (`open`, `read`, `write`) to pick the entry of the interrupt vector.** ❌: all syscalls share one entry.
>
> **A syscall gets a pointer to a struct in user memory. The kernel checks the struct there, then copies it into kernel memory.** ❌: copy first. Another thread can change it.
>
> **With no syscalls, a program could never enter the kernel on purpose.** ❌: it can make an instruction fail.
>
> **When a process makes a syscall, the kernel must switch the active page table (`satp`) so the handler can reach kernel memory.** ❌: every page table also maps kernel space, faulting only in user mode → kernel entry alone makes it reachable.

## CS162 Midterm 1 2017 Spring

> [!NOTE]
>
> **Q. This server reads data from a client and echoes it back on the same socket.** *(Berkeley CS162 Sp17 MT1)*
>
> ```c
>     void server(int consockfd) {
>         char reqbuf[MAXREQ];
>         int n;
>         while (1) {
>             n = read(consockfd, reqbuf, MAXREQ);           // recv
>             n = write(consockfd, reqbuf, strlen(reqbuf));  // echo
>         }
>     }
> ```
>
> **(a) Clients send only `'\0'`-terminated strings. What can go wrong?**
>
> A **short count** can cut off the `'\0'`, and `read` adds none → `strlen` runs past the data.
>
> **(b) The data may contain `'\0'` bytes. What can go wrong?**
>
> `strlen` stops at the first one → the rest is never echoed.
>
> **(c) What fixes both?**
>
> Echo the count `read` returned: `n = write(consockfd, reqbuf, n);`

## CS162 Midterm 1 2015 Fall

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2, Sp24 MT1, Sp24 MT2, Fa21 MT1, Sp19 MT1, Fa15 MT1)*
>
> **A child can send its parent the address of a stack variable through a pipe, so that both then use it by loads and stores.**
>
> ❌: the address is valid only in the child's address space.
>
> **It is possible for two processes to share information by reading and writing from a shared linked list.** ✅: map one shared page at the same virtual address in both, and keep the nodes and pointers inside it.
>
> **Each process has its own copy of the kernel's memory.** ❌: one kernel, shared by all processes.
>
> **After a child calls `exit(33)`, it stores 33 through the `status` pointer its parent passed to `wait`.** ❌: the kernel fills in `status` during `wait`.
>
> **A shell runs a program and waits for its result like this: it creates a thread, calls `exec` in that thread, and waits in the original thread.**
>
> ❌: `exec` replaces the **whole process**, all threads included.
>
> **Any two processes in a running system have a common ancestor (a process counts as its own ancestor).** ✅: all descend from the kernel's first task at boot, user processes through `init` (PID 1).
>
> **After the main thread calls `exit()`, explicitly or by returning from `main`, the other threads may run to completion before the process ends.**
>
> ❌: `exit` frees all the process's resources, all its threads included.
>
> **A process that calls `execv()` does not need to free any of its heap variables.** ✅: `exec` replaces the whole address space, heap included.
>
> **If a parent has several running threads at `fork()`, the child has several running threads right after.** ❌: the child has one thread, a copy of the one that called `fork`.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp20 MT1, Sp24 MT1, Fa26 MT1, Su20 Quiz1, Su21 MT1, Fa15 MT1, Fa20 MT1)*
>
> **One server IP address and port can serve many clients at once, even two browser tabs on one machine, and their streams never mix.** ✅: the tabs differ in **source port**.
>
> **A client talks to the server by `read` and `write` on the fd from `socket`.** ✅: after `connect`.
>
> **A server talks to a client by `read` and `write` on the fd from `socket`.** ❌: use the new fd from `accept`.
>
> **A network server calls `bind` on a socket, then calls `listen` in a loop to wait for new clients.** ❌: `listen` once, `accept` in the loop.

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

## CS162 Midterm 1 2015 Spring

> [!NOTE]
>
> **Q. This server creates a new process for each client.** *(Berkeley CS162 Sp15 MT1, Su20 Quiz1)*
>
> ```c
>     for (;;) {
>         int conn_socket = accept(server_socket, NULL, NULL);
>         if (fork() == 0) {
>             close(server_socket);
>             serve_client(conn_socket);
>             exit(0);
>         } else {
>             close(conn_socket);
>         }
>     }
> ```
>
> **(a) Only the child should close the connection socket, since the parent can't know when the child is done with it.**
>
> ❌: each has its own fd and closes that.
>
> **(b) After serving $\boldsymbol{n}$ clients, how many times has the server called `socket`, `bind`, `listen`, `connect` and `accept`?**
>
> | When | `socket` | `bind` | `listen` | `connect` | `accept` | Next |
> |---|:-:|:-:|:-:|:-:|:-:|---|
> | start | 0 | 0 | 0 | 0 | 0 | setup, before the loop: `socket`, `bind`, `listen` once each |
> | setup done | 1 | 1 | 1 | 0 | 0 | each client: one pass of the loop, `accept` + 1. `connect` runs only in the client |
> | $n$ clients served | 1 | 1 | 1 | 0 | $n$ | |
>
> **(c) Is deleting `close(server_socket)` a resource leak?**
>
> ❌: the child exits soon, and the OS closes its fds.
>
> **(d) Is deleting the parent's `close(conn_socket)` a resource leak?**
>
> ✅: the parent never exits → one more open fd per connection.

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

## CMU 15-213 2009 Fall

> [!NOTE]
>
> **Q. `file.txt` holds `15213`. All calls succeed.**
>
> ```c
>     char buf[3] = "ab";
>     int r = open("file.txt", O_RDONLY);
>     int r1 = dup(r);
>     int pid;
>     read(r, buf, 1);
>     if ((pid = fork()) == 0)
>         r1 = open("file.txt", O_RDONLY);
>     else
>         waitpid(pid, NULL, 0);
>     read(r1, buf + 1, 1);
>     printf("%s", buf);
> ```
>
> **What does this print?** *(CMU 15-213 F09)*
>
> | Step | Parent<br>`r1` | Parent<br>`buf` | Child<br>`r1` | Child<br>`buf` | Positions | Next |
> |---|:-:|:-:|:-:|:-:|:-:|---|
> | `open`: `r` → new description **X**<br>`dup`: `r1` → **X** | **X** | `ab` | | | **X** 0 | |
> | `read(r, buf, 1)` | **X** | `1b` | | | **X** 1 | |
> | `fork`: copies the fds and `buf` | **X** | `1b` | **X** | `1b` | **X** 1 | **parent** waits |
> | **child**: `r1 = open(…)`: new description **Y** | **X** | `1b` | **Y** | `1b` | **X** 1<br>**Y** 0 | |
> | **child**: `read(r1, buf + 1, 1)` | **X** | `1b` | **Y** | `11` | **X** 1<br>**Y** 1 | prints `11` |
> | **parent**: `read(r1, buf + 1, 1)` | **X** | `15` | | | **X** 2 | prints `15` |
>
> **`1115`**

> [!NOTE]
>
> **Q. Why is this server code potentially harmful? Hint: think about the stack.** *(CMU 15-213 F09)*
>
> ```c
>     int fd = accept(server, &clientAddr, &clientlen);
>     pthread_create(&tid, NULL, handle_request, (void *)&fd);
> ```
>
> The new thread gets the **address** of `fd`, on the main thread's stack.
>
> The next `accept` overwrites `fd`, maybe before the thread reads it → two threads serve one client.

## Cambridge 2000

> [!NOTE]
>
> **Q. Under what circumstances is rate-monotonic scheduling inferior to earliest-deadline-first scheduling in meeting the deadlines associated with processes?** *(textbook 6.30, Cambridge 2000)*
>
> When the CPU utilization $U$ lies **between RMS's bound and 100%**:
>
> $$
> n\left(2^{1/n} - 1\right) < U \le 1
> $$
>
> - EDF meets every deadline
> - RMS may miss one: P2 above, $U = 0.9$, bound $\approx 0.83$

## HKUST COMP3511 2015 Fall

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

## Princeton COS 461 Midterm

> [!NOTE]
>
> **Q. This question concerns the relationship between socket calls at the application layer and the behavior of the transport layer.**
>
> **Consider a reliable stream (i.e., TCP) socket between application processes A and B running on two different hosts.** *(Princeton COS 461 midterm)*
>
> **(a) Suppose process A calls `send()` to send 10,000 bytes of data, and the operating system begins sending the data as a sequence of packets destined to B.**
>
> **If process A calls `close()` on the socket before the operating system finishes transmitting the data, will the remaining data be sent to B? Why or why not?**
>
> ✅: `close` only says A has **no more data to send**.
>
> - `send` returned once the bytes were in the kernel's **send buffer**
> - the OS keeps sending them, then ends the stream
>
> **(b) Suppose process A calls `close()` after the operating system has transmitted all of the outstanding data.**
>
> **What kind of packet does the operating system send in response to A’s call to `close()`?**
>
> A TCP **FIN** packet.
>
> **(c) Explain why B may need to perform multiple calls to `recv()` to receive all 10,000 bytes of data from A.**
>
> - the bytes arrive as **many packets**, at different times
> - `recv` returns **whatever has arrived**
>
> → **loop** until all 10,000 bytes are in.
>
> **(d) Suppose B’s operating system has learned that A has closed its end of the connection. Once process B has read all of the data from A, what does B’s next call to `recv()` return?**
>
> **0**: end of stream (EOF).

## Princeton COS318 2009 Fall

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
> **Q. Suppose that the following processes arrive for execution at the times indicated. Each process will run for the amount of time listed.**
>
> **In answering the questions, use nonpreemptive scheduling, and base all decisions on the information you have at the time the decision must be made.** *(textbook 6.3, Princeton COS318 F09)*
>
> | Process | Arrival Time | Burst Time |
> |---|:-:|:-:|
> | P1 | 0.0 | 8 |
> | P2 | 0.4 | 4 |
> | P3 | 1.0 | 1 |
>
> **a. What is the average turnaround time for these processes with the FCFS scheduling algorithm?**
>
> Order P1, P2, P3, finishing at 8, 12, 13:
>
> $$
> \frac{(8 - 0) + (12 - 0.4) + (13 - 1)}{3} = \frac{8 + 11.6 + 12}{3} \approx 10.53
> $$
>
> **b. What is the average turnaround time for these processes with the SJF scheduling algorithm?**
>
> Each row is the state at time $t$: the ready jobs shortest first, each with its time left.
>
> | $\boldsymbol{t}$ | Ready | Next |
> |:-:|---|---|
> | 0 | **P1** 8 | **P2** arrives at 0.4<br>**P3** arrives at 1 |
> | 8 | **P3** 1<br>**P2** 4 | |
> | 9 | **P2** 4 | **P2** done at 13 |
>
> $$
> \frac{(8 - 0) + (13 - 0.4) + (9 - 1)}{3} = \frac{8 + 12.6 + 8}{3} \approx 9.53
> $$
>
> **c. The SJF algorithm is supposed to improve performance, but notice that we chose to run process P1 at time 0 because we did not know that two shorter processes would arrive soon.**
>
> **Compute what the average turnaround time will be if the CPU is left idle for the first 1 unit and then SJF scheduling is used.**
>
> **Remember that processes P1 and P2 are waiting during this idle time, so their waiting time may increase. This algorithm could be called future-knowledge scheduling.**
>
> | $\boldsymbol{t}$ | Ready | Next |
> |:-:|---|---|
> | 0 | **P1** 8 | idle until 1<br>**P2** arrives at 0.4<br>**P3** arrives at 1 |
> | 1 | **P3** 1<br>**P2** 4<br>**P1** 8 | |
> | 2 | **P2** 4<br>**P1** 8 | |
> | 6 | **P1** 8 | **P1** done at 14 |
>
> $$
> \frac{(14 - 0) + (6 - 0.4) + (2 - 1)}{3} = \frac{14 + 5.6 + 1}{3} \approx 6.87
> $$

> [!NOTE]
>
> **Q. Consider a system consisting of four resources of the same type that are shared by three processes, each of which needs at most two resources.**
>
> **Show that the system is deadlock free.** *(textbook 7.17, Stanford CS140 W03, Princeton COS318 F09)*
>
> Suppose a deadlock: all three wait.
>
> 1. a waiting process holds **at most 1**
> 2. the three hold at most 3 of the 4 → **at least 1 is free**
> 3. a waiting process can take it: a contradiction

## Princeton COS318 2011 Fall

> [!NOTE]
>
> **Q. Assuming zero-cost context-switching time, is RR always better than FCFS?** *(slide question, Berkeley CS162 Sp22 MT2, Fa22 MT2, Princeton COS318 F11)*
>
> ❌: bad when all jobs have the same length. 10 jobs of 100 s, quantum 1 s:
>
> | Job | FIFO completion | RR completion |
> |:-:|:-:|:-:|
> | 1 | 100 | 991 |
> | 2 | 200 | 992 |
> | $k$ | $100k$ | $990 + k$ |
> | 10 | 1000 | 1000 |
>
> RR: 99 rounds of 10 s reach 990 with 1 s left each, then job $k$ finishes $k$ s later.
>
> $$
> \begin{aligned}
> \text{FIFO average} &= \frac{100 + 200 + \dots + 1000}{10} = \boldsymbol{550}\\
> \text{RR average} &= 990 + \frac{1 + 2 + \dots + 10}{10} = \boldsymbol{995.5}
> \end{aligned}
> $$

## Stanford CS111 Midterm 1 2021 Spring

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT1, Sp24 MT1, Fa21 MT1, Fa20 MT1, Su20 Quiz1, Sp18 MT1, Fa17 MT2, Stanford CS111 Sp21 M1)*
>
> **The ISA could just as well split the syscall instruction in 2: one instruction sets the mode, another calls the handler at its kernel address.** ❌: a program could set kernel mode and keep running. `ecall` sets the mode and jumps to `stvec` in one HW step: no program knows a kernel address.
>
> **On a syscall, the processor looks at which syscall it is (`open`, `read`, `write`) to pick the entry of the interrupt vector.** ❌: all syscalls share one entry.
>
> **A syscall gets a pointer to a struct in user memory. The kernel checks the struct there, then copies it into kernel memory.** ❌: copy first. Another thread can change it.
>
> **With no syscalls, a program could never enter the kernel on purpose.** ❌: it can make an instruction fail.
>
> **When a process makes a syscall, the kernel must switch the active page table (`satp`) so the handler can reach kernel memory.** ❌: every page table also maps kernel space, faulting only in user mode → kernel entry alone makes it reachable.

## Stanford CS111 2022 Spring

> [!NOTE]
>
> **Q. What advantage is there in having different time-quantum sizes at different levels of a multilevel queueing system?** *(textbook 6.4, Stanford CS111 Sp22)*
>
> - top: interactive processes, **short quantum** → quick response
> - bottom: CPU-bound processes, **long quantum** → fewer context switches

## Stanford CS140 2002 Fall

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
> **Q. Discuss ways in which the priority inversion problem could be addressed in a real-time system.**
>
> **Also discuss whether the solutions could be implemented within the context of a proportional share scheduler.** *(textbook 6.29, Stanford CS140 F02)*
>
> Real-time system:
>
> 1. **priority inheritance**: the holder runs at the waiter's priority until it releases
> 2. **priority ceiling**: the holder runs at the highest priority of any possible user
>
> Proportional share ✅: a blocked process **transfers its shares** to the holder until it releases.

## Stanford CS140 2006 Fall

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa24 MT1, Su19 MT1, Stanford CS140 F06)*
>
> **A thread can't be preempted while it is inside a critical section.** ❌: the timer can still switch it out.
>
> **Four threads share a variable and a lock, and a thread always holds the lock when it touches the variable.**
>
> **Can the variable still be in a race condition?** ✅: the check and the update can be 2 critical sections.

## Stanford CS140 2000 Winter

> [!NOTE]
>
> **Q. Why does an atomic swap exchange a register with a memory word, and not two registers?** *(Stanford CS140 W00)*
>
> - Each thread has **its own registers**: a swap between two is invisible to others.
> - A memory word is **shared**.

## Stanford CS140 2003 Winter

> [!NOTE]
>
> **Q. Consider a system consisting of four resources of the same type that are shared by three processes, each of which needs at most two resources.**
>
> **Show that the system is deadlock free.** *(textbook 7.17, Stanford CS140 W03, Princeton COS318 F09)*
>
> Suppose a deadlock: all three wait.
>
> 1. a waiting process holds **at most 1**
> 2. the three hold at most 3 of the 4 → **at least 1 is free**
> 3. a waiting process can take it: a contradiction

## Stanford CS140 1999 Winter

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2, Sp24 MT2, Stanford CS140 W99)*
>
> **Ten jobs of 100 ticks each never block. Raising RR's quantum from 10 to 20 ticks raises throughput.** ✅: half the switches.
>
> **With context switches that cost time, RR with any quantum has at least FCFS's throughput.** ❌: extra switches, so FCFS is the upper limit.
>
> **As the quantum grows, RR tends to SRTF.** ❌: to FCFS.
>
> **Ignoring the cost of switches, a longer quantum raises I/O utilization.** ❌: CPU-bound jobs hold the CPU longer, devices idle.

## Toronto ECE344 2014

> [!NOTE]
>
> **Q. Several producers and consumers share a bounded buffer and one CV, `cv`:** *(Toronto ECE344 2014, CSCI3150 Sp23 midterm)*
>
> ```c
>     Producer(item) {                  Consumer() {
>         acquire(&lock);                   acquire(&lock);
>         while (buffer full) {             while (buffer empty) {
>             cond_wait(&cv, &lock);            cond_wait(&cv, &lock);
>         }                                 }
>         enqueue(item);                    item = dequeue();
>         cond_broadcast(&cv);              cond_broadcast(&cv);
>         release(&lock);                   release(&lock);
>     }                                     return item;
>                                       }
> ```
>
> **(a) Is this correct?**
>
> ✅, but wasteful: every thread wakes and re-checks.
>
> **(b) Every `cond_broadcast` becomes `cond_signal`. Is it still correct?**
>
> ❌: a signal can wake a thread of the same side.
>
> 1-item buffer, producer P and consumers C1, C2 each in a loop, FIFO queue. Each row is the state before its last column, the queue head first.
>
> | CPU | Items<br>max 1 | `cv` queue | Next |
> |:-:|:-:|:-:|---|
> | **C1**<br>**C2** | 0 | | each: empty → waits |
> | **P** | 0 | **C1**<br>**C2** | enqueues, signals → head ready<br>next loop: full → waits |
> | **C1** | 1 | **C2**<br>**P** | wakes, not empty → dequeues, signals → head ready<br>next loop: empty → waits |
> | **C2** | 0 | **P**<br>**C1** | wakes, empty → waits |
> | none | 0 | **P**<br>**C1**<br>**C2** | |
>
> All three sleep, although P could proceed.

## UT Austin CS395T 2010 Fall

> [!NOTE]
>
> **Q. Why have `fork()` and `exec()` system calls for processes, but just a `pthread_create()` function for threads?** *(slide question, UT Austin CS395T F10)*
>
> - **Convenient to `fork` without `exec`**: code for parent and child in one executable
> - **Programmatic control of the child's state**: it runs code before `exec`
>   - `ls > out.txt`: the child points stdout to `out.txt`, then `exec`s `ls`
> - **Windows**: `CreateProcess()`, a more complicated interface
> - A thread runs a function in the same address space: one call creates it

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Fa20 MT1, Sp24 MT1, UT Austin CS395T F10)*
>
> **With a monitor, a thread must release the lock itself before it sleeps on a CV.** ❌: `cond_wait` releases it.
>
> **After waking, a thread must re-acquire the lock itself.** ❌: `cond_wait` re-acquires it.
>
> **Sleeping inside a critical section needs special HW to avoid deadlock.** ❌: a sleeping thread holds no lock.
>
> **A thread returns from `cond_wait` although no thread called `cond_signal` or `cond_broadcast`: the implementation has a bug.** ❌: spurious wakeups are allowed.

## UT Austin CS439 2013 Spring

> [!NOTE]
>
> **Q. True or false:** *(Princeton COS318 F09, UT Austin CS439 Sp13, Berkeley CS162 Fa20 MT1)*
>
> **Without kernel support, one user-level thread that blocks stops every thread of its process.** ✅: the kernel sees one schedulable unit.
>
> **User-level threads can be scheduled preemptively.** ✅: the library uses a periodic timer signal.
>
> **Multithreading needs one kernel-level thread per user-level thread.** ❌: a library can multiplex many on one.

## UT CS372H 2011 Spring

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa22 MT2, Sp24 MT2, Su21 MT1, Fa20 MT2, Fa21 MT2, Su20 Quiz2, Sp26 MT2, Sp19 MT2, Waterloo CS350 S14, UT CS372H Sp11)*
>
> **Only two threads exist, H (high) and L (low). H blocks on a lock that L holds, so the system needs priority donation.** ❌: L, the only ready thread, runs and releases.
>
> **A preemptive CPU scheduler eliminates deadlock.** ❌: a preempted thread keeps its locks.
>
> **A thread that avoids hold and wait can never be involved in a deadlock.** ❌: it can block on a deadlocked thread's lock.
>
> **Acquiring mutexes in one fixed order guarantees no deadlock.** ❌: threads can wait on condition variables.
>
> **If the banker's algorithm finds a grant safe, every thread will eventually finish.** ❌: a thread can loop forever.

## UTK CS360 2023 Spring

> [!NOTE]
>
> **Q. `f1.txt` starts empty. How many lines does each program print?** *(UTK CS360 Sp23, Berkeley CS162 Su20 Quiz1)*
>
> ```c
>     // (1)
>     int fd = open("f1.txt", O_WRONLY | O_CREAT | O_TRUNC, 0666);
>     write(fd, "Hi\n", 3);
>     int p = fork();
>     write(fd, "Hi\n", 3);
>     close(fd);
>
>     // (2)
>     FILE *f = fopen("f1.txt", "w");
>     fprintf(f, "Hi\n");
>     int p = fork();
>     fprintf(f, "Hi\n");
>     fclose(f);
>
>     // both end with
>     if (p > 0) {
>         sleep(1);
>         execlp("cat", "cat", "f1.txt", NULL);
>     }
> ```
>
> | Program (1) | Position<br>`Hi\n`: 3 bytes | `f1.txt` |
> |---|:-:|:-:|
> | `open` | 0 | empty |
> | `write` | 3 | 1 line |
> | `fork`: shares the position<br>**each process**: `write` | 9 | 3 lines |
>
> | Program (2) | Parent's buffer | Child's buffer | Position<br>`Hi\n`: 3 bytes | `f1.txt` |
> |---|:-:|:-:|:-:|:-:|
> | `fopen` | empty | | 0 | empty |
> | `fprintf` | 1 line | | 0 | empty |
> | `fork`: copies the buffer<br>shares the position | 1 line | 1 line | 0 | empty |
> | **each process**: `fprintf` | 2 lines | 2 lines | 0 | empty |
> | **each process**: `fclose` | empty | empty | 12 | 4 lines |
>
> **(1) prints 3 lines, (2) prints 4.**

## Waterloo CS350 2010 Fall

> [!NOTE]
>
> **Q. T1 calls `proc1`, then T2 calls `proc2`, on one `lock` and one `cv`. What is the output under Mesa, and under Hoare?** *(Waterloo CS350 F10)*
>
> ```c
>     proc1() {                        proc2() {
>         acquire(&lock);                  acquire(&lock);
>         printf("A ");                    printf("C ");
>         cond_wait(&cv, &lock);           cond_signal(&cv);
>         printf("B ");                    printf("D ");
>         release(&lock);                  release(&lock);
>     }                                }
> ```
>
> Each row is the state before its last column.
>
> Mesa:
>
> | CPU | `lock` | `cv` queue | Ready | Output | Next |
> |:-:|:-:|:-:|:-:|---|---|
> | **T1** | free | | **T2** | | `cond_wait` → sleeps, releases `lock` |
> | **T2** | free | **T1** | | `A` | `cond_signal`, Mesa: signaler keeps `lock` and CPU |
> | **T2** | **T2** | | **T1** | `A C` | **T2** done |
> | **T1** | free | | | `A C D` | re-acquires `lock`<br>**T1** done |
> | none | free | | | `A C D B` | |
>
> Hoare:
>
> | CPU | `lock` | `cv` queue | Ready | Output | Next |
> |:-:|:-:|:-:|:-:|---|---|
> | **T1** | free | | **T2** | | `cond_wait` → sleeps, releases `lock` |
> | **T2** | free | **T1** | | `A` | `cond_signal`, Hoare: signaler gives `lock` and CPU to the waiter |
> | **T1** | **T1** | | **T2** | `A C` | `release`: waiter gives them back |
> | **T2** | **T2** | | **T1** | `A C B` | **T2** done |
> | **T1** | free | | | `A C B D` | **T1** done |
>
> - **Mesa** → `A C D B`: T2 keeps the lock until `release`
> - **Hoare** → `A C B D`: the signal hands the lock and CPU to T1

## Waterloo CS350 2014 Spring

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa22 MT2, Sp24 MT2, Su21 MT1, Fa20 MT2, Fa21 MT2, Su20 Quiz2, Sp26 MT2, Sp19 MT2, Waterloo CS350 S14, UT CS372H Sp11)*
>
> **Only two threads exist, H (high) and L (low). H blocks on a lock that L holds, so the system needs priority donation.** ❌: L, the only ready thread, runs and releases.
>
> **A preemptive CPU scheduler eliminates deadlock.** ❌: a preempted thread keeps its locks.
>
> **A thread that avoids hold and wait can never be involved in a deadlock.** ❌: it can block on a deadlocked thread's lock.
>
> **Acquiring mutexes in one fixed order guarantees no deadlock.** ❌: threads can wait on condition variables.
>
> **If the banker's algorithm finds a grant safe, every thread will eventually finish.** ❌: a thread can loop forever.

## Waterloo CS350 2019 Winter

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

## Wisconsin CS537 2015 Fall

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

## Wisconsin CS537 2018 Spring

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
