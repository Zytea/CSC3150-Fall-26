# Lec 4: System Programming: Processes

## Exam Facts

- Programs must work with **any schedule**.
- **Race condition**: the result depends on the **order** threads access **shared data**.
- **Lock**: only one thread can hold it at a time.
  - `acquire()`: wait until free, then mark busy
  - `release()`: mark free, holder only
  - both **atomic**
- **Shared data structure**: **one lock**, taken by **every** operation.

| Call | Does | Thread analog |
|---|---|---|
| **`exit`** | terminate a process | `pthread_exit` |
| **`fork`** | copy the current process | `pthread_create` |
| **`exec`** | change the program being run by the current process | ❌ |
| **`wait`** | wait for a process to finish | `pthread_join` |
| **`kill`** | send a signal to another process | ❌ |
| **`sigaction`** | set handlers for signals | ❌ |

| State | Child after `fork` | After `exec` |
|---|---|---|
| PID | **new** | **same** |
| address space | a copy (COW) | **replaced** |
| threads | **one**: a copy of the caller | **one** |
| fds | copied: same open files, same positions | **kept** |
| signal handlers | copied | caught ones → **default**: their code is replaced |
| returns | parent: child's PID<br>child: 0 | only on failure |

- **Calls**:
  - `main` returns → the OS library calls `exit`
  - `wait(&status)`: blocks until **any** child ends
    - returns its PID, $-1$ if no children
  - **COW**: a page is copied only when written → `fork` is cheap
- **Shell pattern**: 1) `fork`, 2) the child `exec`s, 3) the parent `wait`s.
- **Zombie**: exited, not yet waited for.
- **Orphan**: its parent exited first → adopted by init (PID 1) or a subreaper.

| Signal | Sent by | Default action | `sigaction` can change it |
|---|---|---|:-:|
| `SIGINT` | Ctrl-C | terminate | ✅ |
| `SIGTERM` | shell command `kill pid` | terminate | ✅ |
| `SIGTSTP` | Ctrl-Z | stop | ✅ |
| `SIGSTOP` | `kill -STOP pid` | stop | ❌ |
| `SIGKILL` | `kill -9 pid` | terminate | ❌ |

| Question | Method |
|---|---|
| race: possible values | keep each thread's own order<br>slide the other thread's statements into every gap |
| `fork`: count processes | every process alive at a `fork` runs it<br>a child starts at the `fork` that created it<br>$n$ `fork`s in a row: $2^n$ processes |
| `fork` loop: count prints | one row per iteration: who forks, who prints, who is alive |
| possible outputs | each process keeps its own order<br>`wait` puts the parent after the child |

## 1. Interleaving and Non-determinism

### 1.1 Thread Abstraction

- **Illusion**: infinite number of processors.
- **Reality**: threads execute with variable "speed".
  - programs must be designed to work with **any schedule**

A thread can be suspended between any two statements:

```c
Programmer's view   Possible execution
x = x + 1;          x = x + 1;
y = y + x;          thread is suspended, other thread(s) run, thread is resumed
z = x + 5y;         y = y + x;
                    z = x + 5y;
```

- Threads may run one after another, in parallel, or interleaved.

### 1.2 Correctness with Concurrent Threads

- ==**Non-determinism**==:
  - the scheduler can run threads in **any order**
  - the scheduler can switch threads at **any time**
  - this makes **testing very difficult**
- ==**Independent threads**==: **no state shared** with other threads.
  - deterministic, reproducible
- ==**Cooperating threads**==: **shared state** between threads.
- Goal: ==**correctness by design**==.

> [!NOTE]
>
> **Q. What is Kernighan's Law?** *(review list)*
>
> ==**Kernighan's Law**==: debugging is **twice as hard** as writing the code.
>
> Code written as cleverly as you can is too clever for you to debug.

### 1.3 Race Conditions

- ==**Race condition**==: the result depends on the **order** threads access **shared data**.

> [!NOTE]
>
> **Q. Race condition: initially $x = 0$ and $y = 0$. What are the possible values of $x$ below after all threads finish?** *(slide question)*
>
> ```c
>                 Thread A        Thread B
>     example 1   x = 1;          y = 2;
>     example 2   x = y + 1;      y = 2;
>                                 y = y * 2;
> ```
>
> **Example 1: must be 1.** Thread B does not interfere.
>
> **Example 2: 1 or 3 or 5**, non-deterministically:
>
> | A reads $y$ | $y$ | $x$ |
> |---|:-:|:-:|
> | before `y = 2` | 0 | **1** |
> | between `y = 2` and `y = y * 2` | 2 | **3** |
> | after `y = y * 2` | 4 | **5** |
>
> **Race condition: Thread A races against Thread B!**

> [!NOTE]
>
> **Q. What is a race condition? Give a simple example code.** *(2026 spring midterm)*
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

## 2. Synchronization and Locks

- ==**Synchronization**==: coordination among threads around **shared data**.
- ==**Mutual exclusion**==: only one thread does a particular thing at a time.
  - a type of synchronization
- ==**Critical section**==: code exactly one thread can execute at once.
  - the result of mutual exclusion
- ==**Lock**==: an object only one thread can hold at a time.
  - provides mutual exclusion
- Locks provide 2 **atomic** operations:
  - `lock.acquire()`: wait until the lock is free, then mark it busy
    - after it returns, the calling thread **holds** the lock
  - `lock.release()`: mark the lock free
    - only the holder should call it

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
> **Q. Example: shared data structure. Thread A: `Insert(3)`. Thread B: `Insert(4)`, `Get(6)`. How do we make sure this executes correctly?** *(slide question)*
>
> **One lock for the whole tree**, acquired by **every** operation:
>
> ```c
>     Thread A                  Thread B
>     Insert(3):                Insert(4):
>       lock.acquire()            lock.acquire()
>       insert 3                  insert 4
>       lock.release()            lock.release()
>                               Get(6):
>                                 lock.acquire()
>                                 check for membership
>                                 lock.release()
> ```
>
> - no lock → 2 inserts can overwrite one link → one is lost
> - `Get(6)` needs the lock too: an insert can re-link nodes around 6

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa24 MT1, Su19 MT1, Stanford CS140 F06)*
>
> **A thread can't be preempted while it is inside a critical section.** ❌: the timer can still switch it out.
>
> **Four threads share a variable and a lock, and a thread always holds the lock when it touches the variable.**
>
> **Can the variable still be in a race condition?** ✅: the check and the update can be 2 critical sections.

- In pthreads, a lock is a ==**mutex**==:

```c
int pthread_mutex_init(pthread_mutex_t *mutex, const pthread_mutexattr_t *attr);
int pthread_mutex_lock(pthread_mutex_t *mutex);     // acquire
int pthread_mutex_unlock(pthread_mutex_t *mutex);   // release
```

## 3. Process Management API

- **Process** = address space + $\ge 1$ threads + resources (open files).
- Everything outside the kernel runs in a process.

  → **processes are created and managed by… processes!**

### 3.1 exit

- ==**exit**==: **terminate a process**, with all its threads.
- `pthread_exit`: ends **only the calling thread**.

`pid.c`:

```c
int main(int argc, char *argv[]) {
    /* get current process' PID */
    pid_t pid = getpid();
    printf("My pid: %d\n", pid);
    exit(0);
}
```

> [!NOTE]
>
> **Q. What if we let `main` return without ever calling `exit`?** *(slide question)*
>
> **The OS library calls `exit()` for us!**
>
> 1. the **entry point** of the executable is in the OS library
> 2. the OS library calls `main`
> 3. `main` returns → the OS library calls `exit`

### 3.2 fork

- ==**fork**==: **copy the current process**.
  - new process has a **different PID**
  - new process contains a **single thread**
- State of the original process duplicated in **both** parent and child:
  - **address space (memory), file descriptors (fds), etc.**
- Both continue from the **return of `fork`**.

| `pid_t fork()` returns | Running in |
|---|---|
| $> 0$: PID of the new **child** | the original **parent** |
| $= 0$ | the new **child** |
| $< 0$: **error**, must handle it | the original process |

`fork1.c`:

```c
int main(int argc, char *argv[]) {
    pid_t cpid, mypid;
    pid_t pid = getpid();                      /* get current process' PID */
    printf("Parent pid: %d\n", pid);
    cpid = fork();                             /* from here on: two processes */
    if (cpid > 0) {                            /* parent process */
        mypid = getpid();
        printf("[%d] parent of [%d]\n", mypid, cpid);
    } else if (cpid == 0) {                    /* child process */
        mypid = getpid();
        printf("[%d] child\n", mypid);
    } else {
        perror("Fork failed");
    }
}
```

```bash
$ ./fork1
Parent pid: 100
[100] parent of [101]
[101] child
```

| Process | `cpid` | Prints | Next |
|---|:-:|---|---|
| **100** | | `Parent pid: 100` | `fork` creates **101** |
| **100** | 101 | `[100] parent of [101]` | |
| **101** | 0 | `[101] child` | |

- The last two lines can come in **either order**: the scheduler decides.
- `fork` copies `printf`'s **unflushed buffer** too:
  - stdout to a terminal: flushed at every `\n`
  - stdout to a file or pipe: flushed at exit, or when full

`printf("A"); fork(); printf("B");` prints `ABAB`:

| After | Parent's buffer | Child's buffer | Printed |
|---|---|---|---|
| `printf("A")` | `A` | | |
| `fork()` | `A` | `A` | |
| `printf("B")` in each | `AB` | `AB` | |
| both exit | empty | empty | `ABAB` |

> [!NOTE]
>
> **Q. Mystery: `fork_race.c`. What does this print? Would adding the calls to `sleep()` matter?** *(slide question)*
>
> ```c
>     int i;
>     pid_t cpid = fork();
>     if (cpid > 0) {
>         for (i = 0; i < 10; i++) {
>             printf("Parent: %d\n", i);
>             // sleep(1);
>         }
>     } else if (cpid == 0) {
>         for (i = 0; i > -10; i--) {
>             printf("Child: %d\n", i);
>             // sleep(1);
>         }
>     }
> ```
>
> | Process | `cpid` | `i` | Prints |
> |---|:-:|:-:|---|
> | **parent** 100 | 101 | $0 \to 9$ | `Parent: 0` … `Parent: 9` |
> | **child** 101 | 0 | $0 \to -9$ | `Child: 0` … `Child: -9` |
>
> **No fixed order** between the two sequences:
>
> - each process has a single thread and **its own `i`**: each sequence stays in order
> - these threads execute **concurrently**: the scheduler picks the interleaving
>
> **With `sleep(1)`**: one line of each per second, but the order is **still not guaranteed**.
>
> A real run starts `Parent: 0`, `Child: 0`, `Child: -1`, `Parent: 1`.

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
> **Q. A program creates a child process using `fork()`. Immediately after the `fork()`, both parent and child execute the same next line of code.** *(2026 spring midterm)*
>
> **2.1 Answer the following questions.**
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

### 3.3 exec and wait

- ==**exec**==: **change the program being run by the current process**.
  - replaces code, static data, heap and **stack**
  - **same PID**
  - open fds **stay open**
- `exec` **doesn't return when it works**.
  - the code after it runs only on failure
- Variants: `execv`, `execvp`, `execve`, ...
  - `l`, `v`: arguments as a list, as an array
  - `p`: search `$PATH`
  - `e`: pass an environment
- ==**wait**==: **wait for a process to finish**.
  - `pid_t wait(int *status)`: blocks until **any** child ends, returns its PID
    - returns **at once** if a child has already exited
    - returns $-1$ if there are no children
  - `pid_t waitpid(pid_t pid, int *status, int options)`: waits for **one** child
    - `WNOHANG`: **don't block**, return 0 if no child has finished
    - `WUNTRACED`: report a stopped child
  - `status` encodes how the child ended:

| If true | The child | Then read |
|---|---|---|
| `WIFEXITED(status)` | exited normally | `WEXITSTATUS(status)`: exit code |
| `WIFSIGNALED(status)` | was killed by a signal | `WTERMSIG(status)`: signal number |
| `WIFSTOPPED(status)` | was stopped | `WSTOPSIG(status)`: stopping signal |

`fork2.c`, the parent waits for the child to finish:

```c
int status;
pid_t tcpid;
...
cpid = fork();
if (cpid > 0) {                                /* parent process */
    mypid = getpid();
    printf("[%d] parent of [%d]\n", mypid, cpid);
    tcpid = wait(&status);                     /* blocks until the child exits */
    printf("[%d] bye %d(%d)\n", mypid, tcpid, status);
} else if (cpid == 0) {                        /* child process */
    mypid = getpid();
    printf("[%d] child\n", mypid);
    char *args[] = {"ls", "-l", NULL};         /* argv[0] = program name */
    execv("/bin/ls", args);
    /* execv doesn't return when it works.
       So, if we got here, it failed! */
    perror("execv");
    exit(1);
}
...
```

```bash
$ ./fork2                      # in an empty directory
Parent pid: 100
[100] parent of [101]
[101] child
total 0
[100] bye 101(0)
```

| Process | `cpid` | `tcpid` | `status` | Prints | Next |
|---|:-:|:-:|:-:|---|---|
| **100** | | | | `Parent pid: 100` | `fork` creates **101** |
| **100** | 101 | | | `[100] parent of [101]` | `wait` blocks |
| **101** | 0 | | | `[101] child` | `execv`: `ls -l`, same PID |
| **101** | | | | `total 0` | exits with 0 |
| **100** | 101 | 101 | 0 | `[100] bye 101(0)` | |

- `execv` fails → `exit(1)` → `bye 101(256)`: the exit code sits in bits 8–15, $1 \times 2^8 = 256$.

> [!NOTE]
>
> **Q. What are the zombie and orphans in the process?** *(review list)*
>
> | | ==**Zombie**== | ==**Orphan**== |
> |---|---|---|
> | What happened | the child **exited**, its parent hasn't called `wait` | the **parent exited** first, the child still runs |
> | What remains | its process-table entry (PID, exit status) | a normal running process |
> | How it ends | the parent calls `wait` and **reaps** it | **init** (PID 1) or a subreaper adopts and reaps it |
>
> - a parent that never calls `wait` piles up zombies → the process table fills
> - `SIGKILL` can't remove a zombie
> - its parent exits → **init** or a subreaper adopts it and reaps it

> [!NOTE]
>
> **Q. Parent and Child Process 2: Why?** *(Tutorial 1)*
>
> ```c
>     printf("Process start to fork\n");
>     pid = fork();
>     if (pid == -1) {
>         perror("fork");
>         exit(1);
>     } else {
>         if (pid == 0) {                      // child process
>             printf("I'm the Child Process, my pid = %d, my ppid = %d\n", getpid(), getppid());
>             exit(0);
>         } else {                             // parent process
>             //sleep(3);
>             printf("I'm the Parent Process, my pid = %d\n", getpid());
>             exit(0);
>         }
>     }
> ```
>
> ```bash
> $ ./ParentAndChild_2
> Process start to fork
> I'm the Parent Process, my pid = 100
> I'm the Child Process, my pid = 101, my ppid = 50
> ```
>
> With `sleep(3);` active, the child printed first, with `my ppid = 100`, its parent's PID.
>
> **The parent terminated first**: the child became an **orphan** and was re-parented.
>
> - 50 is the adopter: the nearest ==**subreaper**==, an ancestor that adopts orphans
> - with no subreaper, init (PID 1) adopts it
> - with `sleep(3)`, the parent is still alive when the child asks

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

### 3.4 The Shell Pattern

```c
pid = fork();
if (pid == 0)
    exec(…);        // child
else
    wait(&stat);    // parent
```

```text
shell ─1 fork─┬─► child:  exec(…) ─2 exec─► main() { … } ─┐
              │                                           │ 3 exit
              └─► parent: wait(&stat); ◄──────────────────┘
```

1. **fork**: the child is a copy of the shell, with `pid == 0`.
2. **exec**: the child replaces the shell's code with the command's program.
3. **exit**: the command ends, and the parent's `wait` returns its status.

> [!NOTE]
>
> **Q. What does the three options on sharing resources? And what does `exec()` function do** *(review session)*
>
> | When a parent creates a child | Options | UNIX |
> |---|---|---|
> | **Resource sharing** | 1) **all** resources<br>2) a **subset**<br>3) **none** | a subset: open files |
> | **Execution** | 1) **concurrently**<br>2) the parent **waits** | 1) by default<br>2) with `wait` |
> | **Address space** | 1) a **duplicate** of the parent<br>2) a **new program** loaded | 1) `fork`<br>2) `exec` |
>
> **`exec()`**: changes the program being run by the current process.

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

### 3.5 Signals

- ==**Signal**==: an **interrupt-like notification** sent to a process.
  - `kill(pid, sig)`: **send a signal** to another process
  - `sigaction(sig, &sa, NULL)`: **set the handler** for a signal
  - each signal has a ==**default handler**== defined by the system

`inf_loop.c`:

```c
void signal_callback_handler(int signum) {     /* our handler */
    printf("Caught signal!\n");
    exit(1);
}

int main() {
    struct sigaction sa;
    sa.sa_flags = 0;
    sigemptyset(&sa.sa_mask);
    sa.sa_handler = signal_callback_handler;   /* point sa at the handler */
    sigaction(SIGINT, &sa, NULL);              /* install it for SIGINT */
    while (1) {}
}
```

> [!NOTE]
>
> **Q. What would happen if the process receives a `SIGINT` signal, but does not register a signal handler?** *(slide question)*
>
> **The process dies!** The **default handler** for `SIGINT` terminates it.

> The slide pairs Ctrl-Z with `SIGSTOP`. Ctrl-Z sends `SIGTSTP`.

> [!NOTE]
>
> **Q. `SIGKILL`, `SIGSTOP` can't be changed with `sigaction`. Why?** *(slide question)*
>
> So the OS and the user always keep a way to **terminate** or **stop** a process.
>
> Otherwise a buggy or malicious program could ignore every signal.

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
> **Q. Where should a signal be delivered for multi-threaded?** *(textbook)*
>
> 1. to the thread to which the signal applies
>    - a **synchronous** signal (`SIGSEGV`) goes to the thread that caused it
> 2. to every thread in the process
> 3. to certain threads in the process
> 4. to one thread assigned to receive all signals for the process
>
> POSIX: a signal sent to the process (`kill`) goes to any one thread that doesn't block it.

## 4. Processes vs. Threads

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
> **Q. Topic: processes vs. threads.**
>
> **If we have two tasks to run concurrently, do we run them in separate threads, or do we run them in separate processes? What are the pros and cons?** *(slide question, review list)*
>
> Trade-off between **protection** and **efficiency**:
>
> | | Separate threads | Separate processes |
> |---|:-:|:-:|
> | share data directly through memory | ✅ | ❌ |
> | cheap to create and switch | ✅ | ❌ |
> | fault isolation | ❌ | ✅ |
> | can run different programs | ❌ | ✅ |
>
> Threads win on **overhead** and **performance**, processes on **reliability** and **security**.

> [!NOTE]
>
> **Q. Explain the difference between a process and a thread. Give one advantage of threads over processes and one disadvantage.** *(2026 spring midterm)*
>
> - **Thread** = execution context: 1) PC, 2) GPRs, 3) execution flags, 4) stack, 5) memory state
> - **Process** = address space + $\ge 1$ threads + resources
> - thread = **concurrency**, address space = **protection**
> - ➕ threads: cheap to create and switch, share memory directly
> - ➖ threads: no isolation, one crash kills all

### 4.1 Runtime-Managed Concurrency

- Languages like Go add ==**goroutines**==: an illusion of threads.
  - a **runtime layer** sits between your code and OS threads
  - it controls **scheduling and switching**, not the OS
  - trade-off: **simplicity and scale** in exchange for **direct OS control**
- ==**Implicit threading**==: compilers and runtime libraries create and manage the threads for the programmer.
  - e.g. goroutines, thread pools

## 5. Syscall Interface

- The syscall interface is the ==**narrow waist**== between user programs and the kernel.
- Must enter the kernel **atomically**:
  - the PC is set to the kernel routine at the same time the CPU enters kernel mode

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
