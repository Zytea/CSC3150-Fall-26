# Lec 13: Scheduling: Real-Time, Priority Inversion, Deadlocks

## Exam Facts

- **Real-time**: **predictability**, not fast computing
  - **hard**: meet **all** deadlines
  - **soft**: meet deadlines **with high probability**

| Algorithm | Runs first | Priority |
|---|---|:-:|
| **EDF** | closest absolute deadline | dynamic |
| LLF | least laxity | dynamic |
| **RMS** | shorter period | fixed |
| DM | shorter relative deadline | fixed |

$$
\begin{aligned}
\text{EDF feasible:}\quad & \sum_{i=1}^{n} \frac{C_i}{D_i} \le 1\\
\text{RMS guaranteed:}\quad & U = \sum_{i=1}^{n} \frac{C_i}{P_i} \le n\left(2^{1/n} - 1\right)\\
\text{Little's law:}\quad & n = \lambda \times W
\end{aligned}
$$

| I care about | Choose |
|---|---|
| CPU throughput | **FCFS** |
| average response time, I/O throughput | **SRTF approximation** |
| fairness | **RR, fair sharing, lottery, EEVDF** |
| deadlines | **EDF** |
| important tasks | **priority** |

- **Test&test&set**: spin on a read, `test&set()` only if free → no ping-pong
- **Priority donation**: the lock holder runs at the waiter's priority until `Release()`
  - effective priority = **max** of its own and all donated, never a sum
  - it passes along a chain of locks
- **Deadlock needs all 4 conditions**. Prevention breaks one:

| Condition | Broken by |
|---|---|
| **mutual exclusion** | no sharing of resources |
| **hold and wait** | infinite resources<br>no waiting<br>requesting everything at the beginning |
| **no preemption** | preempting resources |
| **circular wait** | one global request order |

- **Resource-allocation graph**:
  - no cycle → no deadlock
  - cycle, one instance per resource → deadlock
  - cycle, several instances → maybe: run detection

| | **Detection** | **Banker's algorithm** |
|---|---|---|
| Test | $[Request] \le [Avail]$ | $[Max] - [Alloc] \le [Avail]$ |
| Runs on | current state | request pretended granted |
| Threads left | deadlocked | unsafe: the request waits |

| Question | Method |
|---|---|
| EDF chart | at each release and completion: closest absolute deadline runs<br>next deadline: $D_i^{t+1} = D_i^t + P_i$ |
| RMS chart | shorter period = higher priority<br>a release preempts a lower priority at once<br>unfinished at its deadline → missed |
| detection by hand | $[Avail]$ = total − all $[Alloc]$<br>$[Request] \le [Avail]$ → remove it, add its $[Alloc]$ to $[Avail]$<br>a pass with no removal ends it |
| resolve a deadlock | abort one thread on the cycle<br>its resources go to the next one<br>show who then finishes |
| is the state safe? | $[Need] = [Max] - [Alloc]$<br>scan with Need in place of Request<br>all finish → safe, the removal order is a safe sequence |
| grant a request? | 1. request $\le$ Need, else error<br>2. request $\le$ Avail, else it waits<br>3. pretend: subtract from Avail and Need, add to Alloc<br>4. scan: safe → grant, unsafe → undo, it waits |

## 1. Real-Time Scheduling

- ==**Real-time scheduling**==: the goal is **predictability** of performance.
  - predict **worst-case response times** with confidence
  - guarantees are task- or class-centric, often ensured **a priori**
  - conventional systems are throughput-oriented: "wait and see"
- Real-time **does not equal fast computing**.

### 1.1 Hard and Soft Real-Time

> [!NOTE]
>
> **Q. What’s the difference between soft and hard real-time system?** *(review list)*
>
> | | Hard real-time | Soft real-time |
> |---|---|---|
> | For | time-critical, safety-oriented systems | multimedia |
> | Deadlines | meet **all** | meet **with high probability** |
> | Checked in advance | ✅ ideally | ❌ |
> | Algorithms | **EDF**, LLF, RMS, DM | **CBS** |

- **EDF**: earliest deadline first.
- **LLF**: least laxity first.
  - ==**laxity**== = time left to the deadline − remaining computation
- ==**RMS**== (rate-monotonic scheduling): fixed priorities, **shorter period → higher priority**.
- **DM** (deadline-monotonic scheduling): fixed priorities by relative deadline.
- **CBS**: constant bandwidth server.

> [!NOTE]
>
> **Q. Explain why interrupt and dispatch latency times must be bounded in a hard real-time system.** *(textbook 6.32)*
>
> A hard real-time task must run **by its deadline**. Before it runs, the system spends:
>
> 1. **interrupt latency**: from the interrupt to its handler
> 2. **dispatch latency**: from the handler to the task running
>
> Unbounded → no deadline can be promised.

### 1.2 Round Robin Misses Deadlines

- Tasks are **preemptable** and **independent**, with arbitrary arrival (= release) times.
- Tasks have **deadlines** $D$ and known **computation times** $C$.

| Task | Release | $\boldsymbol{C}$ | $\boldsymbol{D}$ |
|---|:-:|:-:|:-:|
| T1 | 5 | 4 | 10 |
| T2 | 3 | 3 | 12 |
| T3 | 2 | 3 | 14 |
| T4 | 0 | 3 | 16 |

```text
RR, quantum 1
┌─────┬──┬──┬──┬──┬──┬──┬──┬──┬──┬─────┐
│  T4 │T3│T4│T2│T3│T1│T2│T3│T1│T2│  T1 │
└─────┴──┴──┴──┴──┴──┴──┴──┴──┴──┴─────┘
0     2  3  4  5  6  7  8  9  10 11    13
```

Each row is the state at time $t$: the ready queue head first, each task with its time left. A released task enters the tail before the expired one.

| $\boldsymbol{t}$ | Ready queue<br>quantum 1 | Next |
|:-:|---|---|
| 0 | **T4** 3 | |
| 2 | **T3** 3<br>**T4** 1 | |
| 3 | **T4** 1<br>**T2** 3<br>**T3** 2 | **T4** done at 4 |
| 5 | **T3** 2<br>**T1** 4<br>**T2** 2 | |
| 8 | **T3** 1<br>**T1** 3<br>**T2** 1 | **T3** done at 9<br>**T1** misses its deadline at 10 |
| 11 | **T1** 2 | **T1** done at 13 |

- **RR doesn't work**: T1 finishes at 13, after its deadline 10.

> Slide 6 draws a fixed turn order instead, with T4 done at 5 and T2 at 10. T1 is late either way.

### 1.3 Earliest Deadline First (EDF)

- Tasks are **periodic**: task $i$ needs computation $C_i$ in each period $P_i$, written $(P_i, C_i)$.
- ==**EDF**==: preemptive, priority-based **dynamic** scheduling.
  - priority = how close the absolute deadline is
  - **the scheduler always runs the active task with the closest absolute deadline**
  - each new deadline is one period later:

    $$
    D_i^{t+1} = D_i^t + P_i
    $$

Example: T1 = (4, 1), T2 = (5, 2), T3 = (7, 2):

```text
┌──┬─────┬─────┬──┬─────┬──┬─────┬─────┬──┬──┬─────┬──┬──┐
│T1│  T2 │  T3 │T1│  T2 │T1│  T3 │  T2 │T1│T3│  T2 │T1│T3│
└──┴─────┴─────┴──┴─────┴──┴─────┴─────┴──┴──┴─────┴──┴──┘
0  1     3     5  6     8  9     11    13 14 15    17 18 19
```

Each row is the state at a release: each task with its time left and absolute deadline.

| $\boldsymbol{t}$ | Ready, closest deadline first<br>T1 = (4, 1)<br>T2 = (5, 2)<br>T3 = (7, 2) | Next |
|:-:|---|---|
| 0 | **T1** 1 by 4<br>**T2** 2 by 5<br>**T3** 2 by 7 | **T1** done at 1<br>**T2** done at 3 |
| 4 | **T3** 1 by 7<br>**T1** 1 by 8 | |
| 5 | **T1** 1 by 8<br>**T2** 2 by 10 | **T1** done at 6 |
| 7 | **T2** 1 by 10<br>**T3** 2 by 14 | |
| 8 | **T1** 1 by 12<br>**T3** 2 by 14 | **T1** done at 9 |
| 10 | **T3** 1 by 14<br>**T2** 2 by 15 | **T3** done at 11 |
| 12 | **T2** 1 by 15<br>**T1** 1 by 16 | **T2** done at 13 |
| 14 | **T3** 2 by 21 | |
| 15 | **T2** 2 by 20<br>**T3** 1 by 21 | tie at 16: running **T2** stays first |
| 16 | **T2** 1 by 20<br>**T1** 1 by 20<br>**T3** 1 by 21 | **T2** done at 17<br>**T1** done at 18<br>**T3** done at 19 |

- **EDF feasibility**: even EDF won't work with too many tasks. A feasible schedule exists if

  $$
  \sum_{i=1}^{n} \frac{C_i}{D_i} \le 1
  $$

### 1.4 RMS vs. EDF

> [!NOTE]
>
> **Q. Consider two processes, P1 and P2, where p1 = 50, t1 = 25, p2 = 75, and t2 = 30.** *(textbook 6.31)*
>
> **a. Can these two processes be scheduled using rate-monotonic scheduling? Illustrate your answer using a Gantt chart such as the ones in Figure 6.16–Figure 6.19.**
>
> ❌: P2 misses its deadline at 75, 5 units short.
>
> ```text
> ┌─────┬─────┬─────┐
> │  P1 │  P2 │  P1 │
> └─────┴─────┴─────┘
> 0     25    50    75
> ```
>
> Each row is the state at a release: each process with its time left and absolute deadline.
>
> | $\boldsymbol{t}$ | Ready, shorter period first<br>P1 = (50, 25)<br>P2 = (75, 30) | Next |
> |:-:|---|---|
> | 0 | **P1** 25 by 50<br>**P2** 30 by 75 | **P1** done at 25 |
> | 50 | **P1** 25 by 100<br>**P2** 5 by 75 | **P1** done at 75<br>**P2** misses its deadline at 75 |
>
> **b. Illustrate the scheduling of these two processes using earliest-deadline-first (EDF) scheduling.**
>
> ```text
> ┌─────┬──────┬─────┬──────┬─────┬────┐
> │  P1 │  P2  │  P1 │  P2  │  P1 │idle│
> └─────┴──────┴─────┴──────┴─────┴────┘
> 0     25     55    80     110   135  150
> ```
>
> | $\boldsymbol{t}$ | Ready, closest deadline first<br>P1 = (50, 25)<br>P2 = (75, 30) | Next |
> |:-:|---|---|
> | 0 | **P1** 25 by 50<br>**P2** 30 by 75 | **P1** done at 25 |
> | 50 | **P2** 5 by 75<br>**P1** 25 by 100 | **P2** done at 55 |
> | 75 | **P1** 5 by 100<br>**P2** 30 by 150 | **P1** done at 80<br>tie at 100: running **P2** stays first |
> | 100 | **P2** 10 by 150<br>**P1** 25 by 150 | **P2** done at 110<br>**P1** done at 135<br>idle until 150 |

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

## 2. Multicore Scheduling

### 2.1 Per-Core Queues and Affinity

- Algorithmically, not a huge difference from single-core scheduling.
- Implementation: **per-core scheduling data structures** avoid cache-coherence traffic.
- ==**Affinity scheduling**==: the OS tries to **reschedule a thread on the same CPU**.
  - → **cache reuse**, branch prediction
- Example, the O(1) scheduler: one set of queues per core, with **background rebalancing**.

> [!NOTE]
>
> **Q. In Chapter 5, we discussed possible race conditions on various kernel data structures. Most scheduling algorithms maintain a run queue, which lists processes eligible to run on a processor.**
>
> **On multicore systems, there are two general options: (1) each processing core has its own run queue, or (2) a single run queue is shared by all processing cores.**
>
> **What are the advantages and disadvantages of each of these approaches?** *(textbook 6.13)*
>
> | Run queue | ➕ | ➖ |
> |---|---|---|
> | (1) per core | no locking between cores<br>**affinity** | **load imbalance** → needs rebalancing |
> | (2) shared | **automatic load balancing** | lock contention<br>cache misses |

### 2.2 Spin Locks

- **Spin lock**, `while (test&set(&value));`: doesn't put the thread to sleep, just busy-waits.
- Preferable when waiting for a limited number of threads at a ==**barrier**==.
  - barrier: every thread must reach it before any continues
  - waking threads inside the kernel would greatly increase the wait
- ➖
  - every `test&set()` is an atomic read **and write** → `value` **ping-pongs** between caches
- ==**Test&test&set**==:
  1. first test **just reads** the lock → no memory contention, **no ping-ponging**
  2. only if free, do the atomic `test&set()`

```c
Acquire() {
  do {
    while (value);               // wait until might be free
  } while (test&set(&value));    // exit if acquire lock
}
```

## 3. Evaluating a Scheduler

### 3.1 Evaluation Methods

> [!NOTE]
>
> **Q. What is the deterministic modeling in algorithm evaluation?** *(review list)*
>
> ==**Deterministic modeling**==: compute each algorithm's performance on a **predetermined workload**.
>
> - ➕ simple, fast, exact numbers
> - ➖ holds only for that workload

- ==**Queueing models**==: a **mathematical** approach for **stochastic** workloads.
- ==**Implementation / simulation**==: run actual algorithms against actual data.
  - **most flexible / general**
  - e.g. a **trace tape** of a real run's CPU and I/O bursts drives each simulation

> [!NOTE]
>
> **Q. What’s Little’s Law? If the average wait time per process is 3 seconds and normally 18 processes in queue, what’s the average arrival rate?** *(review list)*
>
> ==**Little's law**==:
>
> $$
> n = \lambda \times W
> $$
>
> - $n$: average queue length
> - $\lambda$: average arrival rate
> - $W$: average waiting time
>
> $$
> \lambda = \frac{n}{W} = \frac{18}{3} = 6 \text{ processes per second}
> $$

### 3.2 When Scheduling Matters

- Policy details matter **only when there aren't enough resources to go around**.
- Buy a faster computer when it pays for itself in improved response time.
- **Response time → ∞ as utilization → 100%**.

<img src="assets/lec13-response-time-curve.png" alt="Response time against utilization: a slow linear rise at low utilization, then a sharp climb toward infinity as utilization approaches 100%" style="zoom:60%;" />

- Most scheduling algorithms work fine in the "linear" portion, and fail otherwise.

  → buy a faster X at the **"knee"** of the curve

## 4. Priority Inversion

### 4.1 The Problem

Job 1 (low priority) holds a lock. Job 2 is medium. Job 3 (high) calls `Acquire()` on the lock.

> [!NOTE]
>
> **Q. At this point, which job does the scheduler choose?** *(slide question)*
>
> - before `Acquire()`: **Job 3**, the highest priority
> - Job 3 blocked on `Acquire()`: **Job 2**, the medium priority → **priority inversion**

- **Priority inversion**: a high-priority task is **blocked waiting on a low-priority task**.
  - the low-priority one **must** run for the high-priority one to make progress
  - a **medium-priority task can starve** the high-priority one

```c
// Low priority
lock.acquire(…);
…
lock.release(…);

// High priority
while (try_lock) {
  …
}
```

- On one CPU, the high-priority spinner never yields → the holder never releases → no progress.

### 4.2 Priority Donation

- ==**Priority donation**== (priority inheritance):
  1. Job 3 blocks on `Acquire()`
  2. Job 3 temporarily grants Job 1 its high priority → Job 2 can't run first
  3. Job 1 completes its critical section and releases the lock
  4. Job 3 acquires the lock, runs again

> [!NOTE]
>
> **Q. How does the scheduler know?** *(slide question)*
>
> - the lock records its **owner**
> - when Job 3 blocks, the kernel raises the owner's priority
> - `Release()` restores the owner's own priority
> - a semaphore has no owner → no one to boost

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

### 4.3 Case Study: Mars Pathfinder

- Repeated resets of the real-time OS, losing time and progress.
- **Priority inversion**:
  - low: ASI/MET collector grabs a mutex
  - medium: lots of random work
  - high: data distribution task needs the mutex, has a regular deadline
- The **watchdog** detected no forward progress and reset to a safe state.
- Developers had turned off donation, **worried about its performance costs**.
- Fix: turn donation back on.

## 5. Deadlock

### 5.1 Starvation vs. Deadlock

- **Starvation**: a thread waits **indefinitely**.
  - e.g. a low-priority thread waiting for resources constantly used by high-priority threads
- ==**Deadlock**==: **circular waiting for resources**.
  - Thread A owns Res 1, waits for Res 2
  - Thread B owns Res 2, waits for Res 1
  - **⇒ starvation, not vice versa**:
    - starvation **can end** (but doesn't have to)
    - deadlock **can't end without external intervention**

> [!NOTE]
>
> **Q. Can a system detect that some of its processes are starving?**
>
> **If you answer “yes,” explain how it can. If you answer “no,” explain how the system can deal with the starvation problem.** *(textbook 7.7)*
>
> ❌: that needs knowledge of the future.
>
> Dealing with it: **aging** raises a waiting process's priority.

### 5.2 Bridge Crossing

- Each **segment of road** is a resource.
  - a car must **own the segment under it**
  - it must **acquire the segment it is moving into**
- On the bridge, a car must acquire **both halves**, with traffic in one direction at a time.
- **Deadlock**: two cars in opposite directions meet in the middle.
  - resolved if one car **backs up** (preempt resources and roll back)
- **Starvation**, not deadlock: east-going traffic really fast → no one gets to go west.

> [!NOTE]
>
> **Q. List three examples of deadlocks that are not related to a computer-system environment.** *(textbook 7.1)*
>
> 1. two cars from opposite directions on a **single-lane bridge**
> 2. **gridlock**: cars around a city block, each waiting for the car ahead
> 3. two people, one holding the knife, the other the fork, each needing both

### 5.3 Deadlock with Locks

```c
// Thread A    // Thread B
x.Acquire();   y.Acquire();
y.Acquire();   x.Acquire();
…              …
y.Release();   x.Release();
x.Release();   y.Release();
```

- **Non-deterministic deadlock**: sometimes it happens, sometimes it doesn't → really hard to debug.
- **Unlucky** case: A gets x, B gets y, each stalls on the other's lock → deadlock.
- **Lucky** case: A acquires and releases both before B's `y.Acquire()` → no deadlock.

> [!NOTE]
>
> **Q. The program example shown in Figure 7.4 doesn't always lead to deadlock. Describe what role the CPU scheduler plays and how it can contribute to deadlock in this program.** *(textbook 7.13)*
>
> Figure 7.4: thread one locks `first_mutex`, then `second_mutex`. Thread two uses the opposite order.
>
> The scheduler decides the interleaving:
>
> - **deadlock**: it preempts thread one right after `first_mutex` and runs thread two
> - **no deadlock**: thread one takes and releases both before thread two starts

### 5.4 Other Resources

- Threads often block waiting for:
  - **resources**: locks, terminals, printers, CD drives, memory
  - **other threads**: pipes, sockets

  → **you can deadlock on any of these**
- **Deadlock with space**, with only 2 MB:

```c
// Thread A            // Thread B
AllocateOrWait(1 MB);  AllocateOrWait(1 MB);  // each gets 1 MB
AllocateOrWait(1 MB);  AllocateOrWait(1 MB);  // each waits
Free(1 MB);            Free(1 MB);
Free(1 MB);            Free(1 MB);
```

### 5.5 Dining Lawyers

- ==**Dining lawyers**==: five chopsticks, five lawyers.
  - a lawyer grabs any one chopstick they can
  - eating needs **two**
- All grab at the same time → **deadlock**.
- Fix: make one give up a chopstick → eventually everyone eats.
- Prevent: **never let a lawyer take the last chopstick if no hungry lawyer has two afterwards**.

### 5.6 Four Conditions for Deadlock

1. **Mutual exclusion**: only one thread at a time can use a resource.
2. ==**Hold and wait**==: a thread holding at least one resource waits for more, held by other threads.
3. ==**No preemption**==: resources are released only **voluntarily** by the holder, after it finishes.
4. ==**Circular wait**==: a set $\{T_1, \dots, T_n\}$ of waiting threads:
   - $T_1$ waits for a resource held by $T_2$
   - …
   - $T_n$ waits for a resource held by $T_1$

All four are **necessary**. Break any one → no deadlock.

> [!NOTE]
>
> **Q. Consider the following resource-allocation policy. Requests for and releases of resources are allowed at any time.**
>
> **If a request for resources cannot be satisfied because the resources are not available, then we check any processes that are blocked waiting for resources.**
>
> **If a blocked process has the desired resources, then these resources are taken away from it and are given to the requesting process.**
>
> **The vector of resources for which the blocked process is waiting is increased to include the resources that were taken away.**
>
> **For example, a system has three resource types, and the vector Available is initialized to (4,2,2). If process P0 asks for (2,2,1), it gets them. If P1 asks for (1,0,1), it gets them.**
>
> **Then, if P0 asks for (0,0,1), it is blocked (resource not available).**
>
> **If P2 now asks for (2,0,0), it gets the available one (1,0,0), as well as one that was allocated to P0 (since P0 is blocked).**
>
> **P0’s Allocation vector goes down to (1,2,1), and its Need vector goes up to (1,0,1).** *(textbook 7.8)*
>
> **a. Can deadlock occur? If you answer “yes,” give an example. If you answer “no,” specify which necessary condition cannot occur.**
>
> ❌: **no preemption** can't hold: blocked processes lose their resources.
>
> **b. Can indefinite blocking occur? Explain your answer.**
>
> ✅: a blocked process can keep losing its resources → **starvation**.

> [!NOTE]
>
> **Q. Assume a multithreaded application uses only reader–writer locks for synchronization.**
>
> **Applying the four necessary conditions for deadlock, is deadlock still possible if multiple reader–writer locks are used?** *(textbook 7.12)*
>
> ✅: all four can hold:
>
> 1. **mutual exclusion**: a lock held for writing is exclusive
> 2. **hold and wait**: a thread holds one lock, waits for another
> 3. **no preemption**: only holders release
> 4. **circular wait**: T1 write-locks L1, asks for L2. T2 write-locks L2, asks for L1.

### 5.7 Resource-Allocation Graph

- Threads $T_1, \dots, T_n$.
- Resource types $R_1, \dots, R_m$: CPU cycles, memory space, I/O devices.
  - each $R_i$ has $W_i$ instances
  - used by `Request()` / `Use()` / `Release()`
- ==**Resource-allocation graph**==: vertices are threads and resource types.
  - ==**request edge**== $T_i \to R_j$: $T_i$ waits for $R_j$
  - ==**assignment edge**== $R_j \to T_i$: $T_i$ holds an instance of $R_j$
- Thread: **circle**. Resource type: **square, one dot per instance**.

<img src="assets/lec13-rag-examples.png" alt="Three resource-allocation graphs: a simple one without a cycle; one where T3 also requests R3, closing cycles and deadlocking; one with a cycle through the two-instance resources R1 and R2 but no deadlock" style="zoom:50%;" />

- **Simple**: T3 finishes → T2 finishes → T1 finishes.
- **With deadlock**: T3 requests R3, held by T1 and T2 → all three wait.
- **Cycle, no deadlock**: T2 and T4 finish → their instances go to T1 and T3.

### 5.8 Detecting Deadlock

- $[X]$: a vector of quantities, one per resource type.
  - $[FreeResources]$: current free resources
  - $[Request_X]$: current requests from thread X
  - $[Alloc_X]$: current resources held by thread X
- ==**Deadlock detection**==: see if threads can eventually terminate on their own.

```c
[Avail] = [FreeResources]
Add all nodes to UNFINISHED
do {
  done = true
  Foreach node in UNFINISHED {
    if ([Request_node] <= [Avail]) {     // its request can be met
      remove node from UNFINISHED
      [Avail] = [Avail] + [Alloc_node]   // it finishes, frees what it holds
      done = false
    }
  }
} until(done)
```

- **Nodes left in UNFINISHED ⇒ deadlocked**.
- Cost: $O(m \cdot n^2)$.

> [!NOTE]
>
> **Q. Deadlock.**
>
> **Part A: Single-instance resources**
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
> - **P3 requests R1** *(2026 spring midterm)*
>
> **5.1 Draw the resource-allocation graph.**
>
> ```text
> (P1) ───────► [R2] ───────► (P2)
>  ▲                           │
>  │                           │
>  │                           ▼
> [R1] ◄─────── (P3) ◄─────── [R3]
> ```
>
> **5.2 Is the system deadlocked? Justify your answer using the graph.**
>
> ✅: cycle P1 → R2 → P2 → R3 → P3 → R1 → P1, one instance each.
>
> **5.3 If the system is deadlocked, describe one concrete way to resolve it.**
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
> **5.4 Run the deadlock detection algorithm manually and state clearly whether the system is deadlocked.**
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
> **5.5 If the system is deadlocked, give one way to resolve it. If the system is not deadlocked, describe one additional request or change of state that would put it into deadlock.**
>
> Abort P3:
>
> | Step | Check | Available after |
> |---|---|:-:|
> | abort P3 | frees B | (0, 1) |
> | P1 finishes | (0, 1) $\le$ (0, 1) ✅ | (1, 1) |
> | P2 finishes | (0, 1) $\le$ (1, 1) ✅ | (2, 1) |

> [!NOTE]
>
> **Q. What is the optimistic assumption made in the deadlock-detection algorithm? How can this assumption be violated?** *(textbook 7.24)*
>
> - **Assumption**: a thread whose request can be met requests nothing more, finishes and releases all.
> - **Violated**: it later requests more and blocks.

## 6. Handling Deadlock

1. ==**Deadlock prevention**==: write code that isn't prone to deadlock → one condition can never hold.
2. ==**Deadlock recovery**==: let deadlock happen, then figure out how to recover.
3. ==**Deadlock avoidance**==: dynamically delay resource requests → all 4 conditions can still hold.
4. ==**Deadlock denial**==: ignore the possibility of deadlock.

Modern operating systems:

- make sure the **system** isn't involved in any deadlock
- **ignore deadlock in applications**: the ==**ostrich algorithm**==

### 6.1 Prevention

| Technique | Example | ➖ |
|---|---|---|
| **Infinite resources**, or their illusion | bridge with 12,000 lanes<br>virtual memory | not realistic |
| **No sharing of resources** | totally independent threads | not very realistic |
| **Don't allow waiting** | phone network: busy signal<br>Ethernet: on collision, back off and retry | inefficient: keep retrying |
| **Request everything at the beginning** | 2 chopsticks: request both at once | predicting the future is hard<br>threads over-estimate |
| **Request resources in a particular order** | `x.Acquire()`, `y.Acquire()`, `z.Acquire()`<br>disk, then memory<br>clockwise on freeways around SF | every thread must follow the order |

**Request resources atomically**:

```c
// Thread A           // Thread B
Acquire_both(x, y);   Acquire_both(y, x);
```

- breaks **hold and wait**: a thread waits holding nothing.

Or with another lock `z`:

```c
// Thread A    // Thread B
z.Acquire();   z.Acquire();
x.Acquire();   y.Acquire();
y.Acquire();   x.Acquire();
z.Release();   z.Release();
```

- breaks **circular wait**: only the `z` holder can wait for `x` or `y`. Hold and wait remains.

**Acquire resources in a consistent order**:

```c
// Thread A    // Thread B
x.Acquire();   x.Acquire();
y.Acquire();   y.Acquire();
…              …
y.Release();   x.Release();
x.Release();   y.Release();
```

> [!NOTE]
>
> **Q. Does it matter in which order the locks are released?** *(slide question)*
>
> ❌: a release never blocks. Only the **acquisition order** matters.

- **Train example**: each train wants to turn right, but is blocked by others → **circular dependency**.
- Same problem in a multiprocessor ==**wormhole-routed network**==: messages trail like a "worm".
- Fix: **force an ordering of channels** (tracks).
  - protocol: always go east-west first, then north-south
  - ==**dimension ordering**== (X then Y)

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
> **Q. A possible method for preventing deadlocks is to have a single, higher-order resource that must be requested before any other resource.**
>
> **For example, if multiple threads attempt to access the synchronization objects A · · · E, deadlock is possible.**
>
> **(Such synchronization objects may include mutexes, semaphores, condition variables, and the like.)**
>
> **We can prevent the deadlock by adding a sixth object F. Whenever a thread wants to acquire the synchronization lock for any object A · · · E, it must first acquire the lock for object F.**
>
> **This solution is known as containment: the locks for objects A · · · E are contained within the lock for object F.**
>
> **Compare this scheme with the circular-wait scheme of Section 7.4.4.** *(textbook 7.4)*
>
> | Scheme | ➕ | ➖ |
> |---|---|---|
> | Containment | simple: no order to define | F **serializes** all locking → bottleneck |
> | Circular-wait | threads on different objects run **in parallel** | every thread must follow the order |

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

### 6.2 Recovery

| Technique | Example | ➖ |
|---|---|---|
| **Terminate a thread**, force it to give up resources | remove a car from the bridge<br>take a lawyer away | killing a thread holding a mutex leaves the world **inconsistent** |
| **Preempt resources** without killing the thread | take them away temporarily | doesn't always fit the computation's semantics |
| **Roll back** deadlocked threads' actions | make one car roll backwards<br>databases (transactions) | restart the same way → may reenter deadlock |

- Virtual memory: "infinite" space → the 2 MB example won't deadlock.
- Another view: **preempting memory** when paging out, giving it back when paging in.
  - it works: a thread can't use memory when paged out

### 6.3 Avoidance: Safe and Unsafe States

- Idea: the OS checks if a request would result in **deadlock**.
  - if not, it grants the resource right away
  - if so, the thread waits for other threads to release resources
- **Too late**: once A holds x and B holds y, waiting doesn't help.

| State | Meaning |
|---|---|
| ==**Safe**== | the system can delay resource acquisition to prevent deadlock |
| ==**Unsafe**== | no deadlock yet, but threads can request in a pattern that leads to it |
| **Deadlocked** | a deadlock exists<br>**considered "unsafe"** |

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

- **Deadlock avoidance**: prevent the system from reaching an **unsafe state**.
  - the same check, for **an unsafe state**
  - e.g. B's `y.Acquire()` waits until Thread A releases x

> The slide says all request patterns from an unsafe state lead to deadlock. Only some do.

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

### 6.4 Banker's Algorithm

- Toward the right idea:
  - state **maximum resource needs in advance**
  - allow a thread to proceed if (available − #requested) ≥ max remaining needed by **any** thread
- ==**Banker's algorithm**== (avoidance, less conservative):
  - allocate resources **dynamically**
  - grant a request if **some ordering of threads is still deadlock-free afterward**
  - technique: **pretend the request is granted**, then run deadlock detection
  - substitute $[Max] - [Alloc] \le [Avail]$ for $[Request] \le [Avail]$
  - grant if the result is deadlock-free (**conservative!**)
- ==**Need**== = $[Max] - [Alloc]$: the most a thread may still request.
- **$k$-handed lawyers**: don't allow a grab if:
  - it's the last one, and no one would have $k$
  - it's the 2nd to last, and no one would have $k - 1$
  - it's the 3rd to last, and no one would have $k - 2$
  - …

> [!NOTE]
>
> **Q. Consider the following snapshot of a system:**
>
> | | Allocation<br>A B C D | Max<br>A B C D | Available<br>A B C D |
> |---|:-:|:-:|:-:|
> | P0 | 0 0 1 2 | 0 0 1 2 | 1 5 2 0 |
> | P1 | 1 0 0 0 | 1 7 5 0 | |
> | P2 | 1 3 5 4 | 2 3 5 6 | |
> | P3 | 0 6 3 2 | 0 6 5 2 | |
> | P4 | 0 0 1 4 | 0 6 5 6 | |
>
> **Answer the following questions using the banker’s algorithm:** *(textbook 7.3)*
>
> **a. What is the content of the matrix Need?**
>
> $[Need] = [Max] - [Alloc]$:
>
> | | A | B | C | D |
> |---|:-:|:-:|:-:|:-:|
> | P0 | 0 | 0 | 0 | 0 |
> | P1 | 0 | 7 | 5 | 0 |
> | P2 | 1 | 0 | 0 | 2 |
> | P3 | 0 | 0 | 2 | 0 |
> | P4 | 0 | 6 | 4 | 2 |
>
> **b. Is the system in a safe state?**
>
> ✅: safe sequence ⟨P0, P2, P3, P4, P1⟩:
>
> | Process | Need | ≤ Available? | + Allocation | Available after |
> |---|:-:|:-:|:-:|:-:|
> | start | | | | (1, 5, 2, 0) |
> | **P0** | (0, 0, 0, 0) | ✅ | (0, 0, 1, 2) | (1, 5, 3, 2) |
> | **P1** | (0, 7, 5, 0) | ❌: **B** 7 > 5 | | (1, 5, 3, 2) |
> | **P2** | (1, 0, 0, 2) | ✅ | (1, 3, 5, 4) | (2, 8, 8, 6) |
> | **P3** | (0, 0, 2, 0) | ✅ | (0, 6, 3, 2) | (2, 14, 11, 8) |
> | **P4** | (0, 6, 4, 2) | ✅ | (0, 0, 1, 4) | (2, 14, 12, 12) |
> | **P1** | (0, 7, 5, 0) | ✅ | (1, 0, 0, 0) | (3, 14, 12, 12) |
>
> **c. If a request from process P1 arrives for (0,4,2,0), can the request be granted immediately?**
>
> ✅:
>
> 1. (0, 4, 2, 0) ≤ Need (0, 7, 5, 0) and ≤ Available (1, 5, 2, 0)
> 2. pretend:
>    - Available = (1, 5, 2, 0) − (0, 4, 2, 0) = (1, 1, 0, 0)
>    - P1's Allocation = (1, 0, 0, 0) + (0, 4, 2, 0) = (1, 4, 2, 0)
>    - P1's Need = (0, 7, 5, 0) − (0, 4, 2, 0) = (0, 3, 3, 0)
> 3. scan:
>
> | Process | Need | ≤ Available? | + Allocation | Available after |
> |---|:-:|:-:|:-:|:-:|
> | start | | | | (1, 1, 0, 0) |
> | **P0** | (0, 0, 0, 0) | ✅ | (0, 0, 1, 2) | (1, 1, 1, 2) |
> | **P1** | (0, 3, 3, 0) | ❌: **B** 3 > 1 | | (1, 1, 1, 2) |
> | **P2** | (1, 0, 0, 2) | ✅ | (1, 3, 5, 4) | (2, 4, 6, 6) |
> | **P3** | (0, 0, 2, 0) | ✅ | (0, 6, 3, 2) | (2, 10, 9, 8) |
> | **P4** | (0, 6, 4, 2) | ✅ | (0, 0, 1, 4) | (2, 10, 10, 12) |
> | **P1** | (0, 3, 3, 0) | ✅ | (1, 4, 2, 0) | (3, 14, 12, 12) |
>
> ⟨P0, P2, P3, P4, P1⟩ all finish → safe → grant.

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
> **Q. Consider a system consisting of four resources of the same type that are shared by three processes, each of which needs at most two resources.**
>
> **Show that the system is deadlock free.** *(textbook 7.17, Stanford CS140 W03, Princeton COS318 F09)*
>
> Suppose a deadlock: all three wait.
>
> 1. a waiting process holds **at most 1**
> 2. the three hold at most 3 of the 4 → **at least 1 is free**
> 3. a waiting process can take it: a contradiction

> [!NOTE]
>
> **Q. Consider the version of the dining-philosophers problem in which the chopsticks are placed at the center of the table and any two of them can be used by a philosopher.**
>
> **Assume that requests for chopsticks are made one at a time.**
>
> **Describe a simple rule for determining whether a particular request can be satisfied without causing deadlock given the current allocation of chopsticks to philosophers.** *(textbook 7.19)*
>
> Grant it unless it is the **last chopstick** and no philosopher would have two afterwards.

> [!NOTE]
>
> **Q. Consider again the setting in the preceding question. Assume now that each philosopher requires three chopsticks to eat. Resource requests are still issued one at a time.**
>
> **Describe some simple rules for determining whether a particular request can be satisfied without causing deadlock given the current allocation of chopsticks to philosophers.** *(textbook 7.20)*
>
> - 2 or more left after the grant → ✅
> - **second-to-last** chopstick → ✅ only if someone would then hold **2**
> - **last** chopstick → ✅ only if someone would then hold **3**

> [!NOTE]
>
> **Q. Suppose that you have coded the deadlock-avoidance safety algorithm and now have been asked to implement the deadlock-detection algorithm.**
>
> **Can you do so by simply using the safety algorithm code and redefining $\boldsymbol{Max_i = Waiting_i + Allocation_i}$,**
>
> **where $\boldsymbol{Waiting_i}$ is a vector specifying the resources for which process i is waiting and $\boldsymbol{Allocation_i}$ is as defined in Section 7.5?**
>
> **Explain your answer.** *(textbook 7.9)*
>
> ✅: $Need_i = Max_i - Allocation_i = Waiting_i$ → the test becomes $Request_i \le Avail$, the detection test.

> [!NOTE]
>
> **Q. Compare the circular-wait scheme with the various deadlock-avoidance schemes (like the banker’s algorithm) with respect to the following issues:** *(textbook 7.15)*
>
> **a. Runtime overheads**
>
> - circular-wait: almost none
> - avoidance: $O(m \cdot n^2)$ safety check on **every request**
>
> **b. System throughput**
>
> - circular-wait: a thread may acquire a resource earlier than needed → less concurrency
> - avoidance: grants any safe request → usually more concurrency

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
