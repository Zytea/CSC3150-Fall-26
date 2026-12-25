# Lec 12: Scheduling: Fair Sharing, Lottery Scheduling, EEVDF

## Exam Facts

| MLFQ rule | Slides | 2026 midterm | Project 2 |
|---|---|---|---|
| Quantum | increases per level | 2, 3, FCFS | 2, 4 ticks |
| Quantum used up | down one level | down one level | Q0: to Q1<br>Q1: stays, tail |
| Blocks first | up one level, or to the top | stays | stays |
| After blocking | new quantum | new quantum | **`used` kept** |
| Boost | none | none | at 50, 100, …: all live → Q0 |

- **Weighted fair rate** $f$: flow $i$ gets $\min(r_i, f \cdot w_i)$, where

  $$
  \sum_{i=1}^{n} \min(r_i, f \cdot w_i) = C
  $$

- **Lottery**: job $j$'s share, $N_i$ = tickets of job $i$:

  $$
  \frac{N_j}{\sum_{i=1}^{n} N_i}
  $$

- **Virtual time** and **virtual finishing time**:

  $$
  \frac{\partial V(t)}{\partial t} = \frac{C}{N(t)}
  \qquad
  F_i^{k+1} = \max\left(V(a_i^{k+1}),\ F_i^k\right) + \frac{L_i^{k+1}}{w_i}
  $$

| Discipline | Picks | Deadline miss | Lag | Cost |
|---|---|:-:|:-:|:-:|
| WFQ | smallest $F$ | $q$ | $O(n) \cdot q$ | $O(\log n)$ |
| EEVDF | smallest eligible $F$ | $q$ | $O(1) \cdot q$ | $O(\log n)$ |
| Lottery | random | $O(\sqrt{n}) \cdot q$ | $O(\sqrt{n}) \cdot q$ | $O(1)$ |
| RR | in turn | $q$ | $O(n) \cdot q$ | $O(n)$ |

$n$: flows. $q$: max time quantum.

| Question | Method |
|---|---|
| MLFQ trace | at each time boundary:<br>1. arrivals enter the top queue, I/O completions their own queue<br>2. quantum used up → tail of the next queue down<br>3. the head of the highest non-empty queue runs, preempting a lower one<br>state what a preempted job keeps |
| max-min allocation | $f = \frac{C}{\lvert S \rvert}$<br>each job with $D_i < f$ gets $D_i$ and leaves, $C \leftarrow C - D_i$<br>repeat until nobody is below $f$: everyone left gets $f$ |

## 1. Multi-Level Feedback Scheduling

- Assumptions in many schedulers:
  - apps that **sleep a lot and have short bursts** are **interactive** → **high priority**
  - apps that **compute a lot** → lower priority

### 1.1 Multilevel Queues

- ==**Multilevel queue**==:
  - **multiple queues, each with a different priority**
  - **each queue has its own scheduling algorithm**

> [!NOTE]
>
> **Q. What are the algorithms used in foreground and background modes?** *(review list)*
>
> - **foreground**, the higher-priority queues: RR
> - **background**: FCFS
> - sometimes several RR levels, quantum doubling per level

> [!NOTE]
>
> **Q. How to understand that process permanently in a given queue in mutil-level queue.** *(review session)*
>
> A process gets **one queue when it enters**, by its type, and **never moves**.
>
> - ➕
>   - low scheduling overhead
> - ➖
>   - inflexible, can starve

> [!NOTE]
>
> **Q. What advantage is there in having different time-quantum sizes at different levels of a multilevel queueing system?** *(textbook 6.4, Stanford CS111 Sp22)*
>
> - top: interactive processes, **short quantum** → quick response
> - bottom: CPU-bound processes, **long quantum** → fewer context switches

### 1.2 Feedback

```text
new job ─► RR, quantum 8    highest priority
             ↓ quantum used up
           RR, quantum 16
             ↓ quantum used up
           FCFS             lowest priority
```

- ==**Multilevel feedback queue (MLFQ)**==: adjusts each job's priority by past behavior:
  1. a job **starts in the highest-priority queue**
  2. timeout expires → **drops one level**
  3. timeout doesn't expire → **up one level** (or to the top)
- Result **approximates SRTF**, with no burst prediction:
  - CPU-bound jobs drop like a rock
  - short-running I/O-bound jobs stay near the top
- ➖
  - long jobs run only when the upper queues are empty → **less fair than RR**
  - no boost → new jobs can **starve** the lower queues
- Between the queues:
  1. ==**fixed priority**==: serve all of the highest queue, then the next
  2. ==**time slice**==: each queue gets a share of CPU time, e.g. 70%, 20%, 10%
- ==**Countermeasure**==: a user action that foils the OS designers' intent.
  - MLFQ: put in **meaningless I/O** to keep the job's priority high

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
> **Q. Explain the differences in how much the following scheduling algorithms discriminate in favor of short processes:**
>
> **a. FCFS**
>
> **b. RR**
>
> **c. Multilevel feedback queues** *(textbook 6.24)*
>
> - **FCFS** doesn't: short processes wait behind earlier long ones
> - **RR** does: short processes finish after a few quanta
> - **MLFQ** does most: short processes finish in the top queues, long ones sink

> [!NOTE]
>
> **Q. Many CPU-scheduling algorithms are parameterized. For example, the RR algorithm requires a parameter to indicate the time slice.**
>
> **Multilevel feedback queues require parameters to define the number of queues, the scheduling algorithm for each queue, the criteria used to move processes between queues, and so on.**
>
> **These algorithms are thus really sets of algorithms (for example, the set of RR algorithms for all time slices, and so on).**
>
> **One set of algorithms may include another (for example, the FCFS algorithm is the RR algorithm with an infinite time quantum).**
>
> **What (if any) relation holds between the following pairs of algorithm sets?** *(textbook 6.5)*
>
> **a. Priority and SJF**
>
> SJF ⊂ priority: priority = inverse of the next CPU burst.
>
> **b. Multilevel feedback queues and FCFS**
>
> FCFS ⊂ MLFQ: an MLFQ with a single FCFS queue.
>
> **c. Priority and FCFS**
>
> FCFS ⊂ priority: priority = arrival time, earliest first.
>
> **d. RR and SJF**
>
> None: RR ignores burst lengths.

> [!NOTE]
>
> **Q. CPU scheduling with multi-level feedback queue. Consider a multilevel feedback queue scheduler with the following rules:**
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
> **Assume that when C finishes I/O, it returns to the same queue it was in when it blocked.** *(2026 spring midterm)*
>
> **4.1 Simulate the execution until all jobs complete. Fill in the following trace.** (Rows 0-1 and 1-2 are given: A, Q0.)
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
> **4.2 What is the waiting time for each job?**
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
> **4.3 What feature of MLFQ is intended to favor interactive jobs?**
>
> A job that yields before its quantum expires stays at its level, so it keeps preempting the CPU-bound jobs below.
>
> **4.4 Give one workload or scenario in which MLFQ behaves poorly or unfairly.**
>
> A steady stream of short jobs keeps Q0 busy → jobs in Q2 starve.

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

### 1.3 Project 2: Two-Level MLFQ

> [!NOTE]
>
> **Q. Q1. Understand RR (20 points)**
>
> **Compare Round Robin (RR) with a two-level Multi-Level Feedback Queue (MLFQ). Edit only `kernel/policy.c` in the supplied xv6 tree.**
>
> **`python3 run.py` runs `p2check` and these three xv6 commands: `p2demo rr 1`, `p2demo rr 4`, `p2demo mlfq`. Each experiment launches the same three jobs:**
>
> - **Job 0: long CPU job, consumes at least 80 measured CPU ticks.**
> - **Job 1: short CPU job, consumes at least 4 measured CPU ticks.**
> - **Job 2: six rounds of at least 1 CPU tick followed by `pause(3)`, representing an I/O-like workload.**
>
> **Columns, within each job's measurement interval:**
>
> - **run: timer samples in the running state, including kernel execution**
> - **ready: timer samples runnable but not running: CPU waiting time**
> - **sleep: timer samples sleeping; not CPU waiting time**
> - **elapsed: end tick minus start tick: measured workload duration**
> - **dispatches: times selected by the scheduler after measurement starts; maxburst: largest number of charged CPU ticks in one measured dispatch; demotions; boosts**
>
> **For every row, elapsed = run + ready + sleep.**
>
> **Run the two RR configurations before changing the policy. In your report:**
>
> 1. **Include the complete three-job RR-1 output, including P2 DONE.**
> 2. **Include the complete three-job RR-4 output, including P2 DONE.**
> 3. **Define ready waiting versus sleeping (3 points), and verify the accounting identity above using one row with nonzero sleep (2 points).**
> 4. **Quote Job 0's dispatch counts in both runs (2 points), and explain how the quantum causes their difference (3 points). Do not infer a measured context-switch cost from dispatch counts.** *(Project 2)*
>
> **1–2.** Your own `results.txt`.
>
> **3.**
>
> - **ready waiting**: RUNNABLE, waiting for the CPU
> - **sleeping**: blocked on something else, here `pause(3)`
> - each timer sample finds a job in exactly 1 of the 3 states
> - Job 2's row, the only one with nonzero sleep, RR-1: run + ready + sleep $= 6 + 9 + 17 = 32 =$ elapsed
>
> **4.** Job 0 runs 80 ticks in `results.txt`:
>
> - RR-1: each 1-tick quantum ends a dispatch → $\frac{80}{1} = 80$ dispatches
> - RR-4: one dispatch covers up to 4 ticks → $\frac{80}{4} = 20$ dispatches

> [!NOTE]
>
> **Q. Q2. Priority and Q0 budget (20 points)**
>
> **Exact scheduling rules. A tick is one timer interrupt. All budgets and measurements use ticks. A process is RUNNABLE when it can run but is waiting for the CPU. A sleeping process is not runnable.**
>
> 1. **New processes start at Q0, with used=0. Q0 has higher priority than Q1. Select a runnable Q0 process before any runnable Q1 process.**
> 2. **Within one level, select the smallest order, the supplied FIFO ready-queue sequence number. Ignore non-runnable entries. Return −1 if none exist.**
> 3. **Q0 has a cumulative CPU budget of 2 ticks. Charge one tick per call to `policy_tick`. At the second tick, change to Q1, reset used=0, and return 1 to request rotation. Otherwise return 0.**
> 4. **Q1 rotates after 4 CPU ticks. Stay in Q1 and reset used=0 on expiry. There is no third level. Expiry sends the process to the queue tail.**
> 5. **Sleeping does not consume CPU budget. On wakeup, preserve both level and used budget; the framework appends the process to its level's queue tail.**
> 6. **A newly runnable Q0 process preempts a running Q1 process at the next timer scheduling check. The Q1 process retains its budget and queue position.**
> 7. **At elapsed ticks 50, 100, 150, . . . , reset all live processes (running, runnable or sleeping) to Q0 with used=0. Do not boost at tick 0. Charge the current tick first, then boost, then wake sleepers and check preemption. Existing ready order is preserved; the running process rotates to the tail.**
>
> **Complete `policy_pick` and the Q0 part of `policy_tick`. The four independent checks T1–T4 are worth 5 points each:**
>
> - **T1: Priority first; FIFO order within each level.**
> - **T2: Ignore non-runnable entries; return −1 for an empty set.**
> - **T3: First Q0 tick: remain Q0, used becomes 1, return 0.**
> - **T4: Second Q0 tick: enter Q1, reset used, return 1.** *(Project 2)*
>
> ```c
> #include "policy.h"   // P2_HIGH 2, P2_LOW 4, P2_BOOST 50
>
> int
> policy_pick(const struct sched_entry *entry, int n)
> {
>   // Q2: choose highest priority, then earliest ready-queue order.
>   int best = -1;
>   for(int i = 0; i < n; i++)
>     if(entry[i].runnable &&
>        (best < 0 || entry[i].level < entry[best].level ||
>         (entry[i].level == entry[best].level && entry[i].order < entry[best].order)))
>       best = i;
>   return best;
> }
>
> int
> policy_tick(struct sched_state *s)
> {
>   // Q2/Q3: charge one CPU tick; return 1 only when the quota expires.
>   s->used++;
>   if(s->used < (s->level == 0 ? P2_HIGH : P2_LOW))   // quota left
>     return 0;
>   s->level = 1;
>   s->used = 0;
>   return 1;
> }
> ```

> [!NOTE]
>
> **Q. Q3. Q1 rotation and wakeup (20 points)**
>
> **Complete the Q1 part of `policy_tick` and `policy_wake`. Checks T5–T8 are worth 5 points each. A no-op is valid when required by the rule.**
>
> - **T5: First three Q1 ticks: preserve level, increment used, return 0.**
> - **T6: Fourth Q1 tick: reset used, stay Q1, return 1; next tick starts a new budget.**
> - **T7: Q0 wakeup preserves level and both possible used values.**
> - **T8: Q1 wakeup preserves level and all four possible used values.** *(Project 2)*
>
> The Q1 part is in `policy_tick` above: `s->level = 1` keeps it in Q1.
>
> Rule 5 → `policy_wake` does nothing:
>
> ```c
> void
> policy_wake(struct sched_state *s)
> {
>   // Q3: apply the required wakeup rule.
>   // On wakeup, preserve both level and used budget.
>   (void)s;
> }
> ```

> [!NOTE]
>
> **Q. Q4. Periodic boost (20 points)**
>
> **Complete `policy_boost_due` and `policy_boost`. Checks T9–T12 are worth 5 points each. The framework applies your function to all live processes; you do not need to traverse the process table.**
>
> - **T9: Return 1 at ticks 50, 100, 150 and 200.**
> - **T10: Return 0 at zero and every other tick from 0 through 200.**
> - **T11: A boost resets Q1 to Q0 and clears every valid used value.**
> - **T12: A boost also clears Q0's used budget; repeating it is harmless.** *(Project 2)*
>
> ```c
> int
> policy_boost_due(unsigned int elapsed)
> {
>   // Q4: identify periodic boost boundaries (elapsed starts at 0).
>   return elapsed > 0 && elapsed % P2_BOOST == 0;
> }
>
> void
> policy_boost(struct sched_state *s)
> {
>   // Q4: update one live process at a boost boundary.
>   s->level = 0;
>   s->used = 0;
> }
> ```

> [!NOTE]
>
> **Q. Q5. Compare MLFQ with RR (20 points)**
>
> **After implementing the policy, run all three configurations again.**
>
> 1. **Include the complete three-job MLFQ output and P2 DONE.**
> 2. **Make a table of ready and elapsed for all three jobs under all three configurations (3 points for all nine job/configuration entries; 2 points for values matching your logs).**
> 3. **Quote Job 0's MLFQ demotion and boost counts (2 points), and explain why a long CPU job can be demoted again after a boost (3 points).**
> 4. **Quote Job 2's ready waiting under RR-4 and MLFQ (2 points), and explain why sleeping does not guarantee that it stays in Q0: used CPU budget accumulates across wakeups (3 points). Discuss the actual result; an improvement is not required.** *(Project 2)*
>
> **1–2.** Your own `results.txt`:
>
> | Job | RR-1<br>ready | RR-1<br>elapsed | RR-4<br>ready | RR-4<br>elapsed | MLFQ<br>ready | MLFQ<br>elapsed |
> |:-:|:-:|:-:|:-:|:-:|:-:|:-:|
> | **J0** | 10 | 90 | 10 | 90 | 10 | 90 |
> | **J1** | 6 | 10 | 5 | 9 | 6 | 10 |
> | **J2** | 9 | 32 | 22 | 34 | 22 | 36 |
>
> How MLFQ gets these numbers, by the rules in Q2:
>
> - a job's measurement starts at its first run
> - a job demoted or rotated as its burst ends calls `pause(3)` only when selected again
> - xv6 wakes a sleeper every tick: in Q0 it preempts, rechecks `pause(3)`, sleeps again; in Q1 it stays ready behind the running job
>
> Each row is the state at tick $t$: each queue head first, each job with its CPU left / `used`.
>
> | $\boldsymbol{t}$ | Q0<br>budget 2 | Q1<br>budget 4 | **J2**<br>ready | Next |
> |:-:|---|---|:-:|---|
> | 0 | **J0** 80 / 0<br>**J1** 4 / 0<br>**J2** 6 / 0 | | | **J0**, **J1** used 2 → Q1 |
> | 4 | **J2** 6 / 0 | **J0** 78 / 0<br>**J1** 2 / 0 | 0 | **J2** sleeps at 5, back at 8 |
> | 8 | **J2** 5 / 1 | **J0** 75 / 3<br>**J1** 2 / 0 | 0 | **J2** preempts **J0**<br>**J2** used 2 → Q1 at 9<br>**J0** used 4 → tail at 10 |
> | 10 | | **J1** 2 / 0<br>**J2** 4 / 0<br>**J0** 74 / 0 | 1 | **J1** done at 12, elapsed $12 - 2 = 10$<br>**J2** sleeps at 12, back at 13<br>**J0** used 4 → tail at 16 |
> | 16 | | **J2** 4 / 0<br>**J0** 70 / 0 | 6 | **J2** sleeps at 17, back at 18<br>**J0** used 4 → tail at 21 |
> | 21 | | **J2** 3 / 1<br>**J0** 66 / 0 | 9 | **J2** sleeps at 22, back at 23<br>**J0** used 4 → tail at 26 |
> | 26 | | **J2** 2 / 2<br>**J0** 62 / 0 | 12 | **J2** sleeps at 27, back at 28<br>**J0** used 4 → tail at 31 |
> | 31 | | **J2** 1 / 3<br>**J0** 58 / 0 | 15 | **J2** used 4 → tail at 32<br>**J0** used 4 → tail at 36 |
> | 36 | | **J2** 0 / 0<br>**J0** 54 / 0 | 19 | **J2** sleeps at 36, back at 37<br>**J0** used 4 → tail at 40<br>**J2** done at 40, elapsed $40 - 4 = 36$ |
> | 40 | | **J0** 50 / 0 | 22 | Boost at 50: all live → Q0, `used` 0 |
> | 50 | **J0** 40 / 0 | | | **J0** used 2 → Q1 |
> | 52 | | **J0** 38 / 0 | | **J0** done at 90, before the boost at 100 |
>
> **3.** Job 0: **2 demotions**, at 2 and 52, and **1 boost**, at 50. A boost resets Job 0 to Q0, `used = 0`. It still needs CPU → 2 more ticks demote it.
>
> **4.** Job 2's ready: **22** under RR-4, **22** under MLFQ.
>
> - `used` survives each `pause(3)` → at round 2, Job 2 is **demoted** to Q1
> - in Q1 it waits behind Job 0's 4-tick quanta, as under RR-4
> - 0 boosts: it ends at 40, before the boost at 50
> - no improvement: ready equal, elapsed 36 against 34

## 2. Case Study: Linux O(1) Scheduler

- **140 priorities**, a lower value = a higher priority:
  - 0–99: real-time/kernel tasks
  - 100–139: user tasks, set by `nice` (−20 → 100, +19 → 139)
- **All algorithms $\boldsymbol{O(1)}$**:
  - timeslices, priorities, credits: computed when a job finishes its timeslice
  - **140-bit mask**: marks the levels that hold a job
- Two priority queues, **active** and **expired**:
  - tasks that use up their timeslices go to expired
  - active empty → **swap**
- **Timeslice depends on priority**, linearly.
  - **like a multilevel queue (one queue per priority), with a different timeslice at each level**
- Heuristics:
  - **user-task priority ±5**: higher `sleep_avg` → more I/O-bound → more reward

    $$
    \text{sleep\_avg} = \text{sleep time} - \text{run time}
    $$

  - ==**Interactive credit**==: earned by long sleeps, spent by long runs.
    - hysteresis: a temporary change doesn't flip interactivity
  - **interactive tasks** go back to **active**, unless another task has starved too long

> [!NOTE]
>
> **Q. Suppose that a scheduling algorithm (at the level of short-term CPU scheduling) favors those processes that have used the least processor time in the recent past.**
>
> **Why will this algorithm favor I/O-bound programs and yet not permanently starve CPU-bound programs?** *(textbook 6.6)*
>
> - **I/O-bound**: little recent CPU time → favored
> - **CPU-bound**:
>   - I/O-bound programs block often, leaving the CPU free
>   - not run lately → little recent CPU time → favored again

> [!NOTE]
>
> **Q. The `nice` command is used to set the nice value of a process on Linux, as well as on other UNIX systems.**
>
> **Explain why some systems may allow any user to assign a process a nice value >= 0 yet allow only the root user to assign nice values < 0.** *(textbook 6.18)*
>
> - nice ≥ 0 **lowers** priority: gives CPU away → any user
> - nice < 0 **raises** priority: takes CPU from others → root only

## 3. Fair Sharing

- Two identical processes should get the **same service** and the **same performance**.
- ==**Work-conserving scheduler**==: doesn't leave the CPU idle when there is work to do.
- **Fairness avoids starvation**, e.g. RR.

### 3.1 Max-Min Fairness

> [!NOTE]
>
> **Q. Resource with capacity, C = 10. How much should each job get?** *(slide exercise)*
>
> **1. Two jobs with demands D[1] = 8, D[2] = 6**
>
> 5, 5: both want more than 5.
>
> **2. Two jobs with demands D[1] = 8, D[2] = 4**
>
> | $C$ | Demands left | $f = \frac{C}{\lvert S \rvert}$ | $A$ | Next |
> |:-:|---|:-:|---|---|
> | 10 | **D[1]** 8<br>**D[2]** 4 | 5 | | $4 < 5$: **D[2]** leaves |
> | 6 | **D[1]** 8 | 6 | **A[2]** 4 | nobody below $f$ |
> | 0 | | | **A[1]** 6<br>**A[2]** 4 | |
>
> **3. Three jobs with demands D[1] = 8, D[2] = 6, D[3] = 2**
>
> | $C$ | Demands left | $f = \frac{C}{\lvert S \rvert}$ | $A$ | Next |
> |:-:|---|:-:|---|---|
> | 10 | **D[1]** 8<br>**D[2]** 6<br>**D[3]** 2 | $\frac{10}{3}$ | | $2 < \frac{10}{3}$: **D[3]** leaves |
> | 8 | **D[1]** 8<br>**D[2]** 6 | 4 | **A[3]** 2 | nobody below $f$ |
> | 0 | | | **A[1]** 4<br>**A[2]** 4<br>**A[3]** 2 | |

- $n$ jobs → each gets $\frac{1}{n}$.
- ==**Max-min fairness**==: a job that wants less than its fair share gets its demand.
  - the others split the rest
  - job 1 wants no more than 20% → 20%, 40%, 40%
- ==**Weighted max-min fairness**==: **weights** by importance.
  - job 1 weight 1, job 2 weight 2 → $\frac{1}{3}$, $\frac{2}{3}$
  - a positive weight always gets service → no starvation
- Why max-min fairness:
  - **proportional shares**: weights 2, 1
  - **priorities**: weights 1000, 1
  - **reservations**: weight 10, sum of weights $\le 100$ → 10%
  - **deadline-based scheduling**: weight from demand and deadline
  - **isolation**: users cannot affect others beyond their share

## 4. Lottery Scheduling

- ==**Lottery scheduling**==: an approximation of **weighted fair sharing**.
  - weight → **number of tickets**
  - each slot goes to a process with probability proportional to its weight
- Mechanism:
  1. $N_{\text{ticket}} = \sum_{i=1}^{n} N_i$
  2. pick a random "dart" $d$ in $1..N_{\text{ticket}}$
  3. order the jobs by $N_i$
  4. select the first $j$ with $N_1 + \dots + N_j \ge d$

> The slide says "exceeds": with $d = N_{\text{ticket}}$ that selects no job.

Short jobs get 10 tickets, long jobs 1:

| # short / # long | Total tickets | Each short job | Each long job |
|:-:|:-:|:-:|:-:|
| 1 / 1 | $1 \cdot 10 + 1 \cdot 1 = 11$ | $\frac{10}{11} = 91\%$ | $\frac{1}{11} = 9\%$ |
| 10 / 1 | $10 \cdot 10 + 1 \cdot 1 = 101$ | $\frac{10}{101} = 9.9\%$ | $\frac{1}{101} = 0.99\%$ |
| 1 / 10 | $1 \cdot 10 + 10 \cdot 1 = 20$ | $\frac{10}{20} = 50\%$ | $\frac{1}{20} = 5\%$ |

- Every ticket has a chance in each draw → **no starvation**.
- Shares hold only **in expectation** → no strict priorities, no deadlines.

> [!NOTE]
>
> **Q. What if too many short jobs to give reasonable response time?** *(slide question)*
>
> - load average 100 → every job gets about 1%, hard to make progress
> - one approach: log some users out

> [!NOTE]
>
> **Q. One technique for implementing lottery scheduling works by assigning processes lottery tickets, which are used for allocating CPU time.**
>
> **Whenever a scheduling decision has to be made, a lottery ticket is chosen at random, and the process holding that ticket gets the CPU.**
>
> **The BTV operating system implements lottery scheduling by holding a lottery 50 times each second, with each lottery winner getting 20 milliseconds of CPU time (20 milliseconds × 50 = 1 second).**
>
> **Describe how the BTV scheduler can ensure that higher-priority threads receive more attention from the CPU than lower-priority threads.** *(textbook 6.12)*
>
> Give higher-priority threads more tickets.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp26 MT2)*
>
> **The lottery scheduler prevents CPU starvation by assigning at least one ticket to each scheduled thread.** ✅: each ticket has a chance in every draw.

## 5. Weighted Fair Queueing

### 5.1 Fair Rates

- ==**Fluid flow system**==: link allocated in arbitrarily small quanta.
- ==**Weighted fair queueing (WFQ)**==: a weight $w_i$ per flow.
- Link congested → compute the **fair rate** $f$ from the arrival rates $r_i$.

| $C = 10$, rates 8, 6, 2 | $f$ | Flows get |
|---|:-:|:-:|
| no weights: the max-min result | 4 | 4, 4, 2 |
| weights 3, 1, 1 | 2 | 6, 2, 2 |

$$
\begin{aligned}
\text{no weights, } f = 4: \quad & \min(8, 4) + \min(6, 4) + \min(2, 4) = 4 + 4 + 2 = 10 \\
\text{weights, } f = \frac{10}{3 + 1 + 1} = 2: \quad & \min(8, 2 \cdot 3) + \min(6, 2 \cdot 1) + \min(2, 2 \cdot 1) = 6 + 2 + 2 = 10
\end{aligned}
$$

- ==**GPS**== (Generalized Processor Sharing): **bit-by-bit weighted round robin**.
  - each round, each flow with data sends bits equal to its weight

### 5.2 Packet Approximation

Example, link capacity 1, packet size 1, one round $= 5 + 5 \cdot 1 = 10$ bits:

| Flow | Weight | Backlogged | Rate | Time per packet | GPS finish |
|---|:-:|:-:|:-:|:-:|:-:|
| red | 5 | 0 to 10 | $\frac{5}{10} = \frac{1}{2}$ | 2 | 2, 4, 6, 8, 10 |
| 5 others | 1 | always | $\frac{1}{10}$ | 10 | first packets: 10 |

**WFQ** on a real link: send the packet that **finishes first in GPS, assuming no future arrivals**.

### 5.3 Virtual Time

- A new packet changes finish times, **but not the order in which packets finish**.
  - **only the order matters for scheduling**
- ==**Virtual finishing time**==: the number of rounds to send the packet's remaining bits.
  - doesn't change when a packet arrives
- ==**System virtual time**== $V(t)$: the index of the round in bit-by-bit round robin.
  - measures service, not time
  - slope: **normalized rate at which every backlogged flow receives service** in the fluid system
  - $N(t)$: total weight of flows backlogged in the fluid system
  - new slope at each change of that backlog
  - two flows of weight 1: slope $C$ with one backlogged, $\frac{C}{2}$ with both
- In $F_i^{k+1}$, for packet $k+1$ of flow $i$:
  - $V(a_i^{k+1})$: current round, at arrival
  - $F_i^k$: round when flow $i$'s last packet finishes
  - $\frac{L_i^{k+1}}{w_i}$: rounds to serve this packet, of length $L_i^{k+1}$
- WFQ: a priority queue ordered by $F$.

## 6. Early Eligible Virtual Deadline First (EEVDF)

- ==**Lag**==: service in the fluid (ideal) system − service in the real system.
- WFQ's problem, at time 5:
  - red got $5 \cdot \frac{1}{2} = 2.5$ in the fluid system, 5 in the real one → lag $2.5 - 5 = -2.5$, worst case $O(n)$
  - **red has half of the capacity, but can be denied service for $\boldsymbol{n}$ slots**
- Wanted: red gets **every other quantum** → **lag ≤ 0.5, independent of the number of flows**.
- ==**EEVDF**== (Linux since kernel 6.6) **minimizes lag**:
  1. schedule only **eligible** packets: **virtual start $\boldsymbol{\le V(t)}$**
  2. among them, pick the **earliest virtual deadline** (virtual finishing time)
- Virtual start = the $\max$ term of $F_i^{k+1}$.

| Slot | 0 | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 |
|---|---|---|---|---|---|---|---|---|---|---|
| WFQ | red | red | red | red | red | black | yellow | blue | green | navy |
| EEVDF | red | black | red | yellow | red | blue | red | green | red | navy |

- $V(t) = \frac{C}{N(t)} \cdot t = \frac{t}{10}$
- Red packet $k$: start $\frac{k-1}{5}$, deadline $\frac{k-1}{5} + \frac{1}{5} = \frac{k}{5}$.
- Others: start 0, deadline $0 + \frac{1}{1} = 1$.
- Red's service at $t$: fluid $\frac{t}{2}$, real = its packets sent.

**WFQ**, each row is the state at slot $t$: packets head first, each with its deadline.

| $\boldsymbol{t}$ | Packets | Red's service<br>fluid / real | Next |
|:-:|---|:-:|---|
| 0 | **red** 0.2<br>**red** 0.4<br>**red** 0.6<br>**red** 0.8<br>**red** 1<br>**black** 1<br>**yellow** 1<br>**blue** 1<br>**green** 1<br>**navy** 1 | 0 / 0 | tie at deadline 1: **red** first |
| 5 | **black** 1<br>**yellow** 1<br>**blue** 1<br>**green** 1<br>**navy** 1 | 2.5 / 5 | lag $2.5 - 5 = -2.5$ |

**EEVDF**, one row per 2 slots, each row is the state at slot $t$: eligible packets head first, each with its deadline.

| $\boldsymbol{t}$ | $V(t)$ | Eligible | Red's service<br>fluid / real | Next |
|:-:|:-:|---|:-:|---|
| 0 | 0 | **red** 0.2<br>**black** 1<br>**yellow** 1<br>**blue** 1<br>**green** 1<br>**navy** 1 | 0 / 0 | at 1: **red** start $0.2 > V = 0.1$ ❌<br>lag at 1: $0.5 - 1 = -0.5$ |
| 2 | 0.2 | **red** 0.4<br>**yellow** 1<br>**blue** 1<br>**green** 1<br>**navy** 1 | 1 / 1 | at 3: **red** start $0.4 > V = 0.3$ ❌<br>lag at 3: $1.5 - 2 = -0.5$ |
| 4 | 0.4 | **red** 0.6<br>**blue** 1<br>**green** 1<br>**navy** 1 | 2 / 2 | at 5: **red** start $0.6 > V = 0.5$ ❌<br>lag at 5: $2.5 - 3 = -0.5$ |
| 6 | 0.6 | **red** 0.8<br>**green** 1<br>**navy** 1 | 3 / 3 | at 7: **red** start $0.8 > V = 0.7$ ❌<br>lag at 7: $3.5 - 4 = -0.5$ |
| 8 | 0.8 | **red** 1<br>**navy** 1 | 4 / 4 | tie at deadline 1: **red** first<br>at 9: no **red** left<br>lag at 9: $4.5 - 5 = -0.5$ |

RR's $O(n)$: it checks every empty queue.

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
