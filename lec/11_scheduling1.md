# Lec 11: Scheduling: Concepts and Classic Policies

## Exam Facts

- **The scheduler decides** when a thread:
  1. goes running → waiting
  2. goes running → ready
  3. goes waiting → ready
  4. exits

  **non-preemptive**: only 1, 4; **preemptive**: all 4

$$
\begin{aligned}
\text{turnaround} &= \text{completion} - \text{arrival}\\
\text{waiting} &= \text{turnaround} - \text{CPU time} - \text{I/O time}\\
\text{response time} &= \text{first run} - \text{arrival}
\end{aligned}
$$

| Policy | Runs next | Preemptive | Starvation | ➕ | ➖ |
|---|---|:-:|:-:|---|---|
| **FCFS** | queue head, until it blocks | ❌ | ❌ | simple | convoy effect |
| **RR** | queue head, for one quantum $q$ | ✅ | ❌ | short jobs<br>fair | equal-length jobs all finish late |
| **Priority** | highest priority | ✅ or ❌ | ✅ | important jobs first | starvation<br>priority inversion |
| **SJF** | shortest next CPU burst | ❌ | ✅ | min average waiting, non-preemptive | needs the future |
| **SRTF** | shortest remaining time | ✅ | ✅ | min average waiting, preemptive | needs the future |

- **RR**:
  - each of $n$ jobs gets $\frac{1}{n}$ of the CPU, waits at most $(n-1)q$
  - $q$ too big → response time suffers; $q = \infty$ → FCFS
  - $q$ too small → throughput suffers
- **Overhead**, $c$ = context-switch time:

  $$
  \text{overhead} = \frac{c}{q + c}
  $$

- **Predict the next CPU burst**:

  $$
  \tau_{n+1} = \alpha t_n + (1 - \alpha)\tau_n
  $$

- **Fixes**:
  - starvation → **aging**: raise a waiting job's priority
  - priority inversion → the lock holder runs at the waiter's priority

| Question | Method |
|---|---|
| FCFS chart | arrival order, each until it blocks or ends |
| RR chart | the head runs $\min(q, \text{remaining})$<br>unfinished → tail<br>new job → tail, unless the question says head |
| priority chart | the highest runs, equals alternate every $q$<br>a higher arrival preempts at once |
| SJF chart | when the CPU frees: the shortest burst among **arrived** jobs |
| SRTF chart | at each arrival and completion: the shortest remaining time |
| CPU utilization | $\frac{\text{busy time}}{\text{total time}}$ |

## 1. Scheduling

- ==**Scheduling**==: deciding which threads get the CPU, from moment to moment.
  - also applies to network bandwidth, disk access

> [!NOTE]
>
> **Q. The difference between job and process.** *(review session)*
>
> - **job**: a batch system's unit of work, kept in the job queue
> - **process**: a program in execution
>
> A loaded job becomes a process.

> [!NOTE]
>
> **Q. Thread scheduling.** *(review session)*
>
> With kernel threads, the scheduler picks threads, not processes.
>
> - ==**SCS**== (system-contention scope): the kernel picks among all threads
> - ==**PCS**== (process-contention scope): the thread library picks among one process's threads
> - one-to-one (Linux): SCS only

### 1.1 CPU and I/O Bursts

<img src="assets/lec11-cpu-bursts.png" alt="Left: a program alternating CPU bursts (load, add, store, read from file) with I/O bursts (wait for I/O); right: a histogram of CPU-burst durations peaking below 8 ms, with a long flat tail to 40 ms" style="zoom:40%;" />

> [!NOTE]
>
> **Q. What does CPU burst and IO burst mean.** *(review session)*
>
> Programs alternate ==**CPU bursts**== (computing) and ==**I/O bursts**== (waiting for I/O).
>
> - each decision: who gets the CPU for its next CPU burst
> - most CPU bursts are short
> - ==**I/O-bound**==: many short CPU bursts
> - ==**CPU-bound**==: few long CPU bursts

### 1.2 Preemption and Dispatch

- A decision can happen when a thread:
  1. goes **running → waiting** (I/O, `wait`)
  2. goes **running → ready** (timer)
  3. goes **waiting → ready** (I/O done)
  4. **terminates**
- ==**Non-preemptive**==: only 1, 4: a thread keeps the CPU until it blocks or exits.
- ==**Preemptive**==: also 2, 3.
  - shared data then needs synchronization
- ==**Dispatcher**==: gives the CPU to the chosen thread:
  1. context switch
  2. switch to user mode
  3. jump to where the thread resumes

### 1.3 Goals

- **Goals**:
  1. **minimize response time**: what the user sees (keystroke echo, compile)
  2. **maximize throughput**: jobs per second: overhead ↓, resources busy
  3. **fairness**: share the CPU equitably
  4. **predictability**: real-time deadlines met
- **They conflict**:
  - response time ↓ → more context switches than throughput alone needs
  - fairness ↑ → average response time ↑
- Per job:
  - ==**turnaround time**== = completion − arrival
  - ==**waiting time**== = time in the ready queue = turnaround − CPU time − I/O time
  - **response time**: first run − arrival
    - the deck's "SRTF minimizes response time" means a whole job's elapsed time: turnaround

> [!NOTE]
>
> **Q. What are the scheduling criteria for process scheduling?** *(review list)*
>
> | Criterion | Meaning | Goal |
> |---|---|:-:|
> | CPU utilization | fraction of time the CPU is busy | ↑ |
> | Throughput | processes completed per time unit | ↑ |
> | Turnaround time | submission to completion | ↓ |
> | Waiting time | total time in the ready queue | ↓ |
> | Response time | submission to first response | ↓ |

## 2. First-Come, First-Served (FCFS)

- ==**FCFS**== (FIFO, "run until done"): a thread keeps the CPU until it blocks.

Bursts P1 = 24, P2 = 3, P3 = 3, all arriving at 0:

```text
┌────────────────────────┬─────┬─────┐
│           P1           │  P2 │  P3 │
└────────────────────────┴─────┴─────┘
0                        24    27    30

┌─────┬─────┬────────────────────────┐
│  P2 │  P3 │           P1           │
└─────┴─────┴────────────────────────┘
0     3     6                        30
```

| Order | Average waiting | Average completion |
|---|:-:|:-:|
| P1, P2, P3 | $\frac{0 + 24 + 27}{3} = 17$ | $\frac{24 + 27 + 30}{3} = 27$ |
| P2, P3, P1 | $\frac{6 + 0 + 3}{3} = 3$ | $\frac{3 + 6 + 30}{3} = 13$ |

- ➕
  - simple
- ➖
  - short jobs stuck behind long ones

> [!NOTE]
>
> **Q. What is the convoy effect?** *(review list)*
>
> ==**Convoy effect**==: short processes stuck behind a long process.
>
> 1. the CPU-bound job holds the CPU → I/O-bound jobs wait, **devices idle**
> 2. it blocks → the others run short bursts and block → **CPU idle**

> [!NOTE]
>
> **Q. A scheduler that minimizes context-switch overhead also minimizes average completion time.** *(Berkeley CS162 Fa23 MT2, Sp22 MT2)*
>
> ❌: FCFS switches least, yet averages 27 above, against 13 with short jobs first.

## 3. Round Robin (RR)

- ==**Round robin (RR)**==:
  - each process gets one ==**time quantum**== $q$, usually **10–100 ms**
  - then it is preempted and goes to the **end of the ready queue**
- $n$ processes:
  - each gets $\frac{1}{n}$ of the CPU
  - **no process waits more than $\boldsymbol{(n-1)q}$**
- Implementation: FCFS's FIFO queue + a **timer interrupt**.
- ➕
  - better for short jobs
  - fair
- ➖
  - context switches add up for long jobs

Example, $q = 20$, bursts P1 = 53, P2 = 8, P3 = 68, P4 = 24:

Each row is the state at time $t$: the queue head first, each job with its time left.

| $\boldsymbol{t}$ | Queue<br>quantum 20 | Next |
|:-:|---|---|
| 0 | **P1** 53<br>**P2** 8<br>**P3** 68<br>**P4** 24 | **P2** done at 28 |
| 68 | **P1** 33<br>**P3** 48<br>**P4** 4 | |
| 112 | **P1** 13<br>**P3** 28 | **P1** done at 125 |
| 145 | **P3** 8 | **P3** done at 153 |

```text
┌─────┬─────┬─────┬─────┬─────┬─────┬─────┬─────┬─────┬─────┐
│  P1 │  P2 │  P3 │  P4 │  P1 │  P3 │  P4 │  P1 │  P3 │  P3 │
└─────┴─────┴─────┴─────┴─────┴─────┴─────┴─────┴─────┴─────┘
0     20    28    48    68    88    108   112   125   145   153
```

| | P1 | P2 | P3 | P4 | Average |
|---|:-:|:-:|:-:|:-:|:-:|
| Completion | 125 | 28 | 153 | 112 | 104.5 |
| Burst | 53 | 8 | 68 | 24 | 38.25 |
| Waiting = completion − burst | 72 | 20 | 85 | 88 | 66.25 |

### 3.1 Choosing the Time Quantum

> [!NOTE]
>
> **Q. How do you choose time slice? What if too big? What if infinite (∞)? What if time slice too small?** *(slide question)*
>
> - **too big**: response time suffers
> - **infinite**: FIFO
> - **too small**: throughput suffers (all overhead)
>
> Balance short-job response time against long-job throughput.

- Today: context switch **0.1–1 ms**, quantum **10–100 ms** → about **1%** overhead.
- Rule of thumb: **80% of CPU bursts** shorter than $q$.

$$
\text{overhead} = \frac{c}{q + c}
$$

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

### 3.2 RR vs. FCFS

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

The P1–P4 example under different quanta.

Each row is the state when a job finishes: who and when, then the queue head first, each job with its time left.

| Finish | Best<br>FCFS | $\boldsymbol{q = 1}$ | $\boldsymbol{q = 5}$ | $\boldsymbol{q = 8}$ | $\boldsymbol{q = 10}$ | $\boldsymbol{q = 20}$ | Worst<br>FCFS |
|---|---|---|---|---|---|---|---|
| Start | **P2** 8<br>**P4** 24<br>**P1** 53<br>**P3** 68 | **P1** 53<br>**P2** 8<br>**P3** 68<br>**P4** 24 | **P1** 53<br>**P2** 8<br>**P3** 68<br>**P4** 24 | **P1** 53<br>**P2** 8<br>**P3** 68<br>**P4** 24 | **P1** 53<br>**P2** 8<br>**P3** 68<br>**P4** 24 | **P1** 53<br>**P2** 8<br>**P3** 68<br>**P4** 24 | **P3** 68<br>**P1** 53<br>**P4** 24<br>**P2** 8 |
| 1st | **P2** at 8<br>**P4** 24<br>**P1** 53<br>**P3** 68 | **P2** at 30<br>**P3** 61<br>**P4** 17<br>**P1** 45 | **P2** at 28<br>**P3** 63<br>**P4** 19<br>**P1** 43 | **P2** at 16<br>**P3** 68<br>**P4** 24<br>**P1** 45 | **P2** at 18<br>**P3** 68<br>**P4** 24<br>**P1** 43 | **P2** at 28<br>**P3** 68<br>**P4** 24<br>**P1** 33 | **P3** at 68<br>**P1** 53<br>**P4** 24<br>**P2** 8 |
| 2nd | **P4** at 32<br>**P1** 53<br>**P3** 68 | **P4** at 80<br>**P1** 29<br>**P3** 44 | **P4** at 82<br>**P1** 28<br>**P3** 43 | **P4** at 80<br>**P1** 29<br>**P3** 44 | **P4** at 92<br>**P1** 23<br>**P3** 38 | **P4** at 112<br>**P1** 13<br>**P3** 28 | **P1** at 121<br>**P4** 24<br>**P2** 8 |
| 3rd | **P1** at 85<br>**P3** 68 | **P1** at 137<br>**P3** 16 | **P1** at 135<br>**P3** 18 | **P1** at 133<br>**P3** 20 | **P1** at 135<br>**P3** 18 | **P1** at 125<br>**P3** 28 | **P4** at 145<br>**P2** 8 |
| 4th | **P3** at 153 | **P3** at 153 | **P3** at 153 | **P3** at 153 | **P3** at 153 | **P3** at 153 | **P2** at 153 |
| Average<br>completion | 69.5 | 100 | 99.5 | 95.5 | 99.5 | 104.5 | 121.75 |
| Average<br>waiting | 31.25 | 61.75 | 61.25 | 57.25 | 61.25 | 66.25 | 83.5 |

All arrive at 0, average burst 38.25:

$$
\text{average waiting} = \text{average completion} - 38.25
$$

- RR lies between the best and the worst FCFS.
- The averages don't fall steadily with $q$.

> [!NOTE]
>
> **Q. Why the turnaround time graph looks like that.** *(review session)*
>
> Average turnaround of bursts A = 6, B = 3, C = 1, D = 7 under RR, all arriving at 0, so turnaround = finish time.
>
> Each row is the state when a job finishes: who and when, then the queue head first, each job with its time left.
>
> | $\boldsymbol{q}$ | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
> |---|---|---|---|---|---|---|---|
> | 1st | **C** at 3<br>**D** 7<br>**A** 5<br>**B** 2 | **C** at 5<br>**D** 7<br>**A** 4<br>**B** 1 | **B** at 6<br>**C** 1<br>**D** 7<br>**A** 3 | **B** at 7<br>**C** 1<br>**D** 7<br>**A** 2 | **B** at 8<br>**C** 1<br>**D** 7<br>**A** 1 | **A** at 6<br>**B** 3<br>**C** 1<br>**D** 7 | **A** at 6<br>**B** 3<br>**C** 1<br>**D** 7 |
> | 2nd | **B** at 9<br>**D** 5<br>**A** 3 | **B** at 10<br>**D** 5<br>**A** 2 | **C** at 7<br>**D** 7<br>**A** 3 | **C** at 8<br>**D** 7<br>**A** 2 | **C** at 9<br>**D** 7<br>**A** 1 | **B** at 9<br>**C** 1<br>**D** 7 | **B** at 9<br>**C** 1<br>**D** 7 |
> | 3rd | **A** at 15<br>**D** 2 | **A** at 14<br>**D** 3 | **A** at 13<br>**D** 4 | **A** at 14<br>**D** 3 | **A** at 15<br>**D** 2 | **C** at 10<br>**D** 7 | **C** at 10<br>**D** 7 |
> | 4th | **D** at 17 | **D** at 17 | **D** at 17 | **D** at 17 | **D** at 17 | **D** at 17 | **D** at 17 |
> | Turnaround | 11 | 11.5 | 10.75 | 11.5 | 12.25 | 10.5 | 10.5 |
>
> - better when most bursts finish within one quantum
> - worse when a quantum ends just short of a burst: one more round

## 4. Priority and Fairness

### 4.1 Strict Priority Scheduling

```text
Priority 3 │ Job 1 ─► Job 2 ─► Job 3
Priority 2 │ Job 4
Priority 1 │ (empty)
Priority 0 │ Job 5 ─► Job 6 ─► Job 7
```

- ==**Strict priority**==: always run the highest-priority runnable job.
  - RR within a level
- ➖
  - **starvation**: lower-priority jobs never run
  - **priority inversion**
- Fix: ==**dynamic priorities**==: adjust priority by interactivity, locking, burst behavior.

> [!NOTE]
>
> **Q. How to understand the problem of priority inversion and starvation.** *(review session)*
>
> ==**Starvation**==: a low-priority job waits forever behind higher ones. Fix: ==**aging**==: raise its priority as it waits.
>
> ==**Priority inversion**==: a high-priority job waits for lower ones:
>
> 1. L acquires a lock
> 2. H preempts L, blocks on the lock
> 3. M preempts L
> 4. H waits as long as M runs
>
> Fix: L runs at H's priority until it releases.

### 4.2 Fairness

- Strict priority is **unfair**: long jobs may never run.
- **Tradeoff: fairness hurts average response time.**
- How:
  1. give **each queue a fraction of the CPU**
  2. **raise the priority of jobs that don't get service** (aging)
     - ➖ ad hoc: at what rate?
     - ➖ overloaded: every priority rises → interactive jobs suffer

## 5. Shortest Job First

### 5.1 SJF and SRTF

- ==**SJF**== (shortest job first): run the job with the **least computation**. Non-preemptive.
- ==**SRTF**== (shortest remaining time first): preemptive SJF: a shorter arrival **preempts at once**.
- All jobs the same length → SRTF = FCFS.

Example:

| Process | Arrival | Burst |
|---|:-:|:-:|
| P1 | 0 | 8 |
| P2 | 1 | 4 |
| P3 | 2 | 9 |
| P4 | 3 | 5 |

Each row is the state at time $t$: the ready jobs shortest first, each with its time left.

SRTF:

| $\boldsymbol{t}$ | Ready | Next |
|:-:|---|---|
| 0 | **P1** 8 | **P2** arrives at 1, preempts **P1** |
| 1 | **P2** 4<br>**P1** 7 | **P3** arrives at 2 |
| 2 | **P2** 3<br>**P1** 7<br>**P3** 9 | **P4** arrives at 3 |
| 3 | **P2** 2<br>**P4** 5<br>**P1** 7<br>**P3** 9 | |
| 5 | **P4** 5<br>**P1** 7<br>**P3** 9 | |
| 10 | **P1** 7<br>**P3** 9 | |
| 17 | **P3** 9 | **P3** done at 26 |

SJF:

| $\boldsymbol{t}$ | Ready | Next |
|:-:|---|---|
| 0 | **P1** 8 | **P2** arrives at 1<br>**P3** arrives at 2<br>**P4** arrives at 3 |
| 8 | **P2** 4<br>**P4** 5<br>**P3** 9 | |
| 12 | **P4** 5<br>**P3** 9 | |
| 17 | **P3** 9 | **P3** done at 26 |

```text
SRTF: average waiting (9 + 0 + 15 + 2) / 4 = 6.5
┌─────┬─────┬─────┬───────┬─────────┐
│  P1 │  P2 │  P4 │   P1  │    P3   │
└─────┴─────┴─────┴───────┴─────────┘
0     1     5     10      17        26

SJF: average waiting (0 + 7 + 15 + 9) / 4 = 7.75
┌────────┬─────┬─────┬─────────┐
│   P1   │  P2 │  P4 │    P3   │
└────────┴─────┴─────┴─────────┘
0        8     12    17        26
```

$$
\text{waiting} = \text{completion} - \text{arrival} - \text{burst}
$$

| Waiting | P1 | P2 | P3 | P4 |
|---|:-:|:-:|:-:|:-:|
| SRTF | $17 - 0 - 8 = 9$ | $5 - 1 - 4 = 0$ | $26 - 2 - 9 = 15$ | $10 - 3 - 5 = 2$ |
| SJF | $8 - 0 - 8 = 0$ | $12 - 1 - 4 = 7$ | $26 - 2 - 9 = 15$ | $17 - 3 - 5 = 9$ |

> [!NOTE]
>
> **Q. Which scheduling algorithm gives the shortest average waiting time?** *(review list)*
>
> **SJF** among non-preemptive, **SRTF** among preemptive.
>
> - why: a short job before a long one saves the long burst, costs only the short one
> - SRTF is always at least as good as SJF
> - catch: both need the next CPU burst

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

### 5.2 Example: CPU-Bound and I/O-Bound Jobs

- A, B: **CPU-bound**, each runs for a week.
- C: **I/O-bound**, loops 1 ms CPU, 9 ms disk.
- FCFS: C waits two weeks.

> [!NOTE]
>
> **Q. What about RR or SRTF?** *(slide question)*
>
> | Policy | C's cycle, ms<br>disk busy 9 | Disk utilization |
> |---|---|:-:|
> | RR, 100 ms | **C** 1<br>**A** 100<br>**B** 100 | $\frac{9}{201} \approx$ **4.5%** |
> | RR, 1 ms | **C** 1<br>disk 9<br>C's wait of 1–2, ignored | $\frac{9}{10}$: **~90%**, lots of wakeups |
> | SRTF | **C** 1<br>disk 9 | $\frac{9}{10} =$ **90%** |
>
> SRTF: C's 1 ms burst is the shortest, so C runs as soon as its I/O ends.

> [!NOTE]
>
> **Q. Why is it important for the scheduler to distinguish I/O-bound programs from CPU-bound programs?** *(textbook 6.10)*
>
> I/O-bound programs run short bursts. Running them first keeps CPU and devices both busy.

### 5.3 Limits of SRTF

- **Starvation**: many small jobs → large jobs never run.
- **Needs the future**: some systems ask the user, and kill jobs that run too long.
- Use: a **yardstick** for other policies, since it's optimal.
- ➕
  - optimal average response time
- ➖
  - hard to predict the future
  - unfair

> [!NOTE]
>
> **Q. SRTF is the best preemptive scheduler an OS can implement, for average completion time.** *(Berkeley CS162 Sp26 MT2, Sp24 MT2, Sp19 MT2)*
>
> ❌: no OS can implement it: it needs future bursts.

> [!NOTE]
>
> **Q. What is starvation and its solution in process scheduling?** *(review list)*
>
> **Starvation**: a ready process waits indefinitely because others are always chosen first.
>
> Solutions:
>
> 1. **aging**: raise its priority as it waits
> 2. a guaranteed CPU share for each queue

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
> **Q. Discuss how the following pairs of scheduling criteria conflict in certain settings.** *(textbook 6.11)*
>
> **a. CPU utilization and response time**
>
> Fewer switches → utilization ↑, response time ↑.
>
> **b. Average turnaround time and maximum waiting time**
>
> SJF cuts average turnaround, but long jobs may wait indefinitely.
>
> **c. I/O device utilization and CPU utilization**
>
> Running I/O-bound jobs at once keeps devices busy, but many switches → CPU utilization ↓.

## 6. Predicting the Next CPU Burst

- ==**Adaptive**==: changing policy based on past behavior.
  - works because programs behave predictably: I/O-bound in the past → likely I/O-bound in the future

> [!NOTE]
>
> **Q. How to determine the length of next cpu burst.** *(review session)*
>
> Predict it by ==**exponential averaging**==:
>
> $$
> \tau_{n+1} = \alpha t_n + (1 - \alpha)\tau_n, \quad 0 \le \alpha \le 1
> $$
>
> - $t_n$: length of the $n$th burst
> - $\tau_n$: its prediction
> - $\alpha = 0$: recent history doesn't count
> - $\alpha = 1$: only the last burst counts
> - commonly $\alpha = \frac{1}{2}$
>
> With $\alpha = \frac{1}{2}$, $\tau_0 = 10$:
>
> | $\boldsymbol{i}$ | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 |
> |---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|:-:|
> | burst $t_i$ | 6 | 4 | 6 | 4 | 13 | 13 | 13 | … |
> | prediction $\tau_i$ | 10 | **8** | **6** | **6** | **5** | **9** | **11** | **12** |
>
> $$
> \begin{aligned}
> \tau_{n+1} &= \frac{t_n + \tau_n}{2}\\
> \tau_1 &= \frac{6 + 10}{2} = 8\\
> \tau_2 &= \frac{4 + 8}{2} = 6\\
> \tau_3 &= \frac{6 + 6}{2} = 6\\
> \tau_4 &= \frac{4 + 6}{2} = 5\\
> \tau_5 &= \frac{13 + 5}{2} = 9\\
> \tau_6 &= \frac{13 + 9}{2} = 11\\
> \tau_7 &= \frac{13 + 11}{2} = 12
> \end{aligned}
> $$

> [!NOTE]
>
> **Q. Consider the exponential average formula used to predict the length of the next CPU burst.**
>
> **What are the implications of assigning the following values to the parameters used by the algorithm?** *(textbook 6.14)*
>
> **a. $\boldsymbol{\alpha = 0}$ and $\boldsymbol{\tau_0 = 100}$ milliseconds**
>
> Every burst is predicted at 100 ms: actual bursts are ignored.
>
> **b. $\boldsymbol{\alpha = 0.99}$ and $\boldsymbol{\tau_0 = 10}$ milliseconds**
>
> $\tau_{n+1} \approx t_n$: only the last burst counts.

> [!NOTE]
>
> **Q. Consider mix of interactive and high throughput apps: How to best schedule them? How to recognize one from the other? Do you trust app to say that it is "interactive"?**
>
> **Should you schedule the set of apps identically on servers, workstations, pads, and cellphones?**
>
> **For instance, is Burst Time (observed) useful to decide which application gets CPU time? Short Bursts ⇒ Interactivity ⇒ High Priority?** *(slide question)*
>
> - **Schedule**: interactive first, high-throughput in between
> - **Recognize**: ❌ don't trust the app, observe its bursts
> - **Identically**: ❌ servers favor throughput, phones response time and energy
> - **Burst time**: ✅ short bursts ⇒ interactive ⇒ high priority

## 7. Computing Waiting and Turnaround Times

> [!NOTE]
>
> **Q. Consider the following set of processes, with the length of the CPU burst given in milliseconds:**
>
> | Process | Burst Time | Priority |
> |---|:-:|:-:|
> | P1 | 2 | 2 |
> | P2 | 1 | 1 |
> | P3 | 8 | 4 |
> | P4 | 4 | 2 |
> | P5 | 5 | 3 |
>
> **The processes are assumed to have arrived in the order P1, P2, P3, P4, P5, all at time 0.** *(textbook 6.16, review list, review session)*
>
> **a. Draw four Gantt charts that illustrate the execution of these processes using the following scheduling algorithms:**
>
> **FCFS, SJF, nonpreemptive priority (a larger priority number implies a higher priority), and RR (quantum = 2).**
>
> All ready at 0, so SJF and priority are one sort:
>
> | Order | 1st | 2nd | 3rd | 4th | 5th |
> |---|:-:|:-:|:-:|:-:|:-:|
> | SJF: shortest burst first | **P2** 1 | **P1** 2 | **P4** 4 | **P5** 5 | **P3** 8 |
> | Priority: largest first, equals by arrival | **P3** 4 | **P5** 3 | **P1** 2 | **P4** 2 | **P2** 1 |
>
> RR. Each row is the state at time $t$: the queue head first, each job with its time left.
>
> | $\boldsymbol{t}$ | Queue<br>quantum 2 | Next |
> |:-:|---|---|
> | 0 | **P1** 2<br>**P2** 1<br>**P3** 8<br>**P4** 4<br>**P5** 5 | **P1** done at 2<br>**P2** done at 3 |
> | 9 | **P3** 6<br>**P4** 2<br>**P5** 3 | **P4** done at 13 |
> | 15 | **P3** 4<br>**P5** 1 | |
> | 18 | **P3** 2 | **P3** done at 20 |
>
> ```text
> FCFS
> ┌─────┬─────┬────────────────┬────────┬──────────┐
> │  P1 │  P2 │       P3       │   P4   │    P5    │
> └─────┴─────┴────────────────┴────────┴──────────┘
> 0     2     3                11       15         20
>
> SJF
> ┌─────┬─────┬────────┬──────────┬────────────────┐
> │  P2 │  P1 │   P4   │    P5    │       P3       │
> └─────┴─────┴────────┴──────────┴────────────────┘
> 0     1     3        7          12               20
>
> nonpreemptive priority
> ┌────────────────┬──────────┬─────┬────────┬─────┐
> │       P3       │    P5    │  P1 │   P4   │  P2 │
> └────────────────┴──────────┴─────┴────────┴─────┘
> 0                8          13    15       19    20
>
> RR, quantum 2
> ┌─────┬─────┬─────┬─────┬─────┬─────┬─────┬─────┬─────┬─────┬─────┐
> │  P1 │  P2 │  P3 │  P4 │  P5 │  P3 │  P4 │  P5 │  P3 │  P5 │  P3 │
> └─────┴─────┴─────┴─────┴─────┴─────┴─────┴─────┴─────┴─────┴─────┘
> 0     2     3     5     7     9     11    13    15    17    18    20
> ```
>
> **b. What is the turnaround time of each process for each of the scheduling algorithms in part a?**
>
> All arrive at 0, so turnaround = finish time in the charts:
>
> | Turnaround | P1 | P2 | P3 | P4 | P5 | Average |
> |---|:-:|:-:|:-:|:-:|:-:|:-:|
> | FCFS | 2 | 3 | 11 | 15 | 20 | 10.2 |
> | SJF | 3 | 1 | 20 | 7 | 12 | 8.6 |
> | Priority | 15 | 20 | 8 | 19 | 13 | 15 |
> | RR | 2 | 3 | 20 | 13 | 18 | 11.2 |
>
> **c. What is the waiting time of each process for each of these scheduling algorithms?**
>
> Waiting = turnaround − burst:
>
> | Waiting | P1 | P2 | P3 | P4 | P5 | Average |
> |---|:-:|:-:|:-:|:-:|:-:|:-:|
> | FCFS | 0 | 2 | 3 | 11 | 15 | 6.2 |
> | SJF | 1 | 0 | 12 | 3 | 7 | 4.6 |
> | Priority | 13 | 19 | 0 | 15 | 8 | 11 |
> | RR | 0 | 2 | 12 | 9 | 13 | 7.2 |
>
> **d. Which of the algorithms results in the minimum average waiting time (over all processes)?**
>
> **SJF**: 4.6.

> [!NOTE]
>
> **Q. The following processes are being scheduled using a preemptive, round-robin scheduling algorithm.**
>
> **Each process is assigned a numerical priority, with a higher number indicating a higher relative priority.**
>
> **In addition to the processes listed below, the system also has an idle task (which consumes no CPU resources and is identified as Pidle).**
>
> **This task has priority 0 and is scheduled whenever the system has no other available processes to run.**
>
> **The length of a time quantum is 10 units. If a process is preempted by a higher-priority process, the preempted process is placed at the end of the queue.** *(textbook 6.17)*
>
> | Thread | Priority | Burst | Arrival |
> |---|:-:|:-:|:-:|
> | P1 | 40 | 20 | 0 |
> | P2 | 30 | 25 | 25 |
> | P3 | 30 | 25 | 30 |
> | P4 | 35 | 15 | 60 |
> | P5 | 5 | 10 | 100 |
> | P6 | 10 | 10 | 105 |
>
> **a. Show the scheduling order of the processes using a Gantt chart.**
>
> Each row is the state at time $t$: one column per priority, each queue head first, each job with its time left.
>
> | $\boldsymbol{t}$ | 40 | 35 | 30<br>quantum 10 | 10 | 5 | Next |
> |:-:|---|---|---|---|---|---|
> | 0 | **P1** 20 | | | | | **P1** done at 20<br>idle until **P2** arrives at 25 |
> | 25 | | | **P2** 25 | | | **P3** arrives at 30 |
> | 35 | | | **P3** 25<br>**P2** 15 | | | |
> | 55 | | | **P3** 15<br>**P2** 5 | | | **P4** arrives at 60, preempts **P3** |
> | 60 | | **P4** 15 | **P2** 5<br>**P3** 10 | | | |
> | 75 | | | **P2** 5<br>**P3** 10 | | | **P2** done at 80<br>**P3** done at 90<br>idle until **P5** arrives at 100 |
> | 100 | | | | | **P5** 10 | **P6** arrives at 105, preempts **P5** |
> | 105 | | | | **P6** 10 | **P5** 5 | **P6** done at 115<br>**P5** done at 120 |
>
> ```text
> ┌────────┬─────┬─────┬─────┬─────┬─────┬──────┬─────┬─────┬─────┬─────┬─────┬─────┐
> │   P1   │ idle│  P2 │  P3 │  P2 │  P3 │  P4  │  P2 │  P3 │ idle│  P5 │  P6 │  P5 │
> └────────┴─────┴─────┴─────┴─────┴─────┴──────┴─────┴─────┴─────┴─────┴─────┴─────┘
> 0        20    25    35    45    55    60     75    80    90    100   105   115   120
> ```
>
> **b. What is the turnaround time for each process?**
>
> | | P1 | P2 | P3 | P4 | P5 | P6 |
> |---|:-:|:-:|:-:|:-:|:-:|:-:|
> | Completion | 20 | 80 | 90 | 75 | 120 | 115 |
> | Arrival | 0 | 25 | 30 | 60 | 100 | 105 |
> | Turnaround = completion − arrival | 20 | 55 | 60 | 15 | 20 | 10 |
>
> **c. What is the waiting time for each process?**
>
> | | P1 | P2 | P3 | P4 | P5 | P6 |
> |---|:-:|:-:|:-:|:-:|:-:|:-:|
> | Turnaround | 20 | 55 | 60 | 15 | 20 | 10 |
> | Burst | 20 | 25 | 25 | 15 | 10 | 10 |
> | Waiting = turnaround − burst | 0 | 30 | 35 | 0 | 10 | 0 |
>
> **d. What is the CPU utilization rate?**
>
> $$
> \frac{\text{sum of bursts}}{\text{total time}} = \frac{20 + 25 + 25 + 15 + 10 + 10}{120} = \frac{105}{120} = 87.5\%
> $$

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
