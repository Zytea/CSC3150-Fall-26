# Lec 14: Modern Computer Systems: Scheduling

## Exam Facts

| | Firmament | Gandiva | Synergy |
|---|---|---|---|
| Scope | data center scale | GPU scheduling for DL | resource coupling in DL clusters |
| **Key idea** | **global optimization** (min-cost flow) | **application semantic-aware** | **multi-resource** |
| Old problem | not both good placements and low latency | head-of-line blocking<br>decision fixed at placement | GPU-proportional allocation |
| Mechanisms | best algorithm at all times<br>incremental recomputation | time-slicing → low latency<br>migration, packing → efficiency<br>application-aware profiling → introspection | optimistic profiling<br>Synergy-Tune |
| Result | sub-second common case<br>same optimal placements as Quincy | **4.5×** lower queueing times<br>**5–7×** faster multi-jobs<br>**26%** higher cluster throughput | makespan **1.4×**<br>average JCT **1.5×**<br>99th percentile JCT **2×** |

- **Key lessons**:
  1. scheduling scope keeps expanding
  2. workloads (application semantics) matter
     - **profiling is the basics** for making good scheduling decisions
  3. scheduling is now multi-resource

## 1. Scaling Scheduling to Large Clusters: Firmament

### 1.1 Cluster Scheduling

- A cluster runs 1) interactive data analytics, 2) long-running services, 3) batch jobs.
- A ==**cluster scheduler**== must achieve:
  1. **good task placements**: high utilization, no interference between co-located tasks
  2. **low task scheduling latency**: supports interactive tasks, no idle resources

| Design | Method | Examples | Good placements | Low latency |
|---|---|---|:-:|:-:|
| ==**Centralized**== | sophisticated algorithms | Borg, Quincy, Quasar | ✅ | ❌ |
| ==**Distributed**== | simple heuristics | Sparrow, Tarcil, Yaq-d | ❌ | ✅ |
| ==**Hybrid**== | split workload, provide either | Mercury, Hawk, Eagle | ✅ one part | ✅ the other |

→ **can't get both for the entire workload**

- ==**Firmament**==: **centralized**, good placements, low latency, scales to **10,000+ machines**.

### 1.2 Min-Cost Flow Scheduling

- ==**Quincy**==: a centralized **min-cost flow** scheduler that finds **optimal** task placements.
- ==**Min-cost flow scheduling**== places tasks with **minimum overall cost**:
  - schedules **all tasks at the same time**
  - considers tasks for **migration or preemption**

  → **globally optimal** placement

<img src="assets/lec14-flow-graph.png" alt="Flow graph: tasks T0 to T5, each with flow supply 1, have arcs with costs to machines M0 to M5; every machine has an arc to the sink S, whose flow demand is 6" style="zoom:40%;" />

- Each task: ==**flow supply**== 1.
- Arc task → machine: the **cost** of that placement.
- Arc machine → sink: capacity = tasks the machine can still take.
- Sink S: ==**flow demand**== = number of tasks.
- A task's flow path = its placement.

Here each machine takes 1 task. The header holds each task's arcs, each cell a machine with its cost.

| State | T0<br>M0 3<br>M2 5 | T1<br>M3 6 | T2<br>M1 2 | T3<br>M4 3 | T4<br>M2 6<br>M3 9 | T5<br>M4 5<br>M5 7 | Total | Next |
|---|:-:|:-:|:-:|:-:|:-:|:-:|:-:|---|
| Cheapest arc | **M0** 3 | **M3** 6 | **M1** 2 | **M4** 3 | **M2** 6 | **M4** 5 | 25 | **M4** has 2 tasks<br>**T3** has no other arc |
| Placed | **M0** 3 | **M3** 6 | **M1** 2 | **M4** 3 | **M2** 6 | **M5** 7 | **27** | each machine has 1 task |

→ **the overall cost decides, not each task's cheapest arc**

> [!NOTE]
>
> **Q. How well does the Quincy approach scale?** *(slide question)*
>
> Simulated 12,500 machines: **66 s on average**.
>
> **Too slow**: 30% of tasks wait to be scheduled for over 33% of their runtime.
>
> Goal: **sub-second** latency in the common case.

### 1.3 Architecture

1. User submits tasks, agents report statistics and topology to the **master**.
2. **Scheduling policy** (customizable code) defines the **flow graph**.
3. Scheduler submits it to the **min-cost max-flow solver** → **most time spent here**.
4. Scheduler reads placements from the flow → place, migrate, preempt.

### 1.4 Choosing the Solver

| Algorithm | Worst-case complexity | Result |
|---|---|---|
| ==**Cost scaling**== (Quincy) | $O(V^2 E \log(VC))$ | too slow beyond **1,000** machines |
| ==**Successive shortest path**== | $O(V^2 U \log V)$, **lower** | only scales to **~100** machines |
| ==**Relaxation**== | $O(E^3 C U^2)$, **highest** | **meets the sub-second goal** |

$E$ arcs, $V$ nodes, $U$ largest arc capacity, $C$ largest cost value, $E > V > C \cong U$.

<img src="assets/lec14-solver-runtime.png" alt="Average algorithm runtime on a log scale against cluster size from 50 to 12,500 machines: successive shortest path passes 100 s near 1,250 machines, cost scaling crosses the 1 s goal near 1,000 machines and reaches about 50 s, relaxation stays below 300 ms" style="zoom:40%;" />

- **Relaxation** starts from the current assignment, repeatedly looks for better placements.
  - searches for a **negative-cost path** in the scheduling graph
- **Why fast**: most tasks' destinations are uncontested → **single-ish pass flow push**.

  → **worst-case complexity doesn't predict runtime**
- **Edge case**: many tasks prefer one machine with capacity for 1 task.
  - one unit gets through, the rest drains back and reroutes

  → relaxation **cannot push flow in a single pass** any more

> [!NOTE]
>
> **Q. How bad does Relaxation's edge case get?** *(slide question)*
>
> Runtime increases with utilization: close to 0 at 91%, **over 400 s** when oversubscribed.

- Firmament's fixes:
  1. **best algorithm at all times**: runs relaxation and cost scaling, first to finish wins
  2. **incremental recomputation**: cost scaling reuses the previous solution

### 1.5 Evaluation

> [!NOTE]
>
> **Q. Does Firmament choose good placements with low latency?** *(slide question)*
>
> **How do Firmament's placements compare to other schedulers?**
>
> - Sparrow (distributed): unaware of resource utilization, **poor placement for 20% of tasks**
> - Kubernetes, Docker SwarmKit (centralized): still suffer
> - Firmament: **avoids co-location interference**
>
> **How well does Firmament handle challenging workloads?**
>
> Task runtimes scaled down: median 420 s at 1×, 1.7 s at 250×.
>
> - Cost scaling (Quincy): **45 s** on average at 1×
> - Relaxation alone: at 250×, 75th percentile **2 s**, maximum **57 s**
> - Firmament: **sub-second common case, even at 250×**

## 2. Scheduling AI Workloads: Gandiva

### 2.1 Why Generic Schedulers Fail

- ==**Deep learning training (DLT)**== is mostly **trial-and-error**: train a model and measure.
  - lots of trials on expensive **GPUs** → high cost
- **Goal: run DLT jobs efficiently in a cluster of GPUs.**
- Today's schedulers treat DLT jobs as **generic big-data jobs** (Yarn, Kubernetes).
  - a job holds a GPU **exclusively**, **until completion**
- **High latency**: ==**head-of-line blocking**== (FCFS's convoy effect).
  - a short job queues behind a long job of several days → **need time-slicing**
- **Low efficiency**: decision fixed at job-placement time.
  - sensitivity to locality varies across jobs → **need migration**

### 2.2 Intra-Job Predictability

<img src="assets/lec14-gpu-memory.png" alt="GPU memory used over 20 seconds of ResNet50 training on ImageNet: regular spikes up to 23 GB, falling to 0.3 GB between them" style="zoom:40%;" />

- ==**Intra-job predictability**==:
  - each spike is a **minibatch**
  - minibatch times are **identical**
  - **~77×** difference in RAM usage: 23 GB vs 0.3 GB

  → **time-slicing quantum = group of minibatches**
- ==**Gandiva**==: a **domain-specific scheduler** for DLT.
  - **co-design** of cluster scheduler and DL job → rich information, control

### 2.3 Time-Slicing

- ==**Over-subscription**== (more jobs than GPUs) as a first-class feature, similar to an OS.
  - time quantum of **about 1 min** (about 100 minibatches)
  - better than queueing: faster time to **early feedback**
  - faster multi-job execution during hyper-parameter searches
- Suspending a job:
  1. Scheduler: Suspend Job
  2. Job runtime: waits for minibatch completion (useful work)
  3. copies state from GPU to CPU
  4. suspends the job in CPU (steps 3–4: **50–250 ms**)
  5. Suspend done
- Align with the **minibatch boundary** → **~50× cheaper**.
  - GPU memory is at its minimum there

### 2.4 Migration and Packing

- ==**Migration**==: move jobs across GPUs to improve efficiency.
  - generic distributed process migration is unreliable and slow
  - **integration with toolkit checkpointing** makes it fast and robust
- Uses:
  1. de-fragment multi-GPU jobs
  2. exploit heterogeneity: low job parallelism → a cheaper GPU
  3. ==**packing**==: jobs low on GPU and RAM usage run together on one GPU

### 2.5 Application-Aware Profiling

> [!NOTE]
>
> **Q. How do we know migration/packing helped?** *(slide question)*
>
> GPU utilization can't tell. Two jobs packed, 50% → 80%:
>
> 1. 30% more useful work done
> 2. overhead due to interference: could even be a **net loss**
>
> ==**Application-aware profiling**==: **measure useful work directly**.
>
> - the job runtime exports ==**time-per-minibatch**==
> - ==**introspection**==: try migration/packing, measure the benefit, **revert if negative**

| | Traditional | Gandiva |
|---|---|---|
| Decision | **one-time** (job placement), stuck with it | **continuous, introspective**, recovers from mistakes |
| Profiling | **system-level**: CPU/GPU utilization | **application-level**: minibatches per second |

### 2.6 Evaluation

- Time-slicing: **equal time-share**, **low overhead** (total throughput stays the same).
- Packing: time-slicing first, tries packing → higher app throughput → **keeps packing**.

## 3. Multi-Resource Scheduling: Synergy

### 3.1 GPU-Proportional Allocation

- ==**Multi-tenant**== cluster: shared between several users or product groups.
  - a ==**cluster manager**== allocates resources and schedules training jobs
  - policies: FIFO, SRTF, LAS (least attained service), FTF (finish-time fairness)
  - metrics: ==**JCT**== (job completion time), ==**makespan**== (until the last job ends), fairness
- ==**GPU-proportional allocation**==: a job specifies **only its GPU demand**.
  - ==**auxiliary resources**== (CPU, memory) are **proportional to the GPUs requested**
  - 2 of 4 GPUs → 100 of 200 GB DRAM, 8 of 16 CPUs
- DNNs exhibit **varying levels of sensitivity** to CPU and DRAM allocation:

<img src="assets/lec14-cpu-sensitivity.png" alt="Epoch time against the number of CPU cores from 1 to 24. Left, image and speech models: epoch time falls steeply up to 6 to 12 cores. Right, language models: flat. A dashed line marks 3 cores" style="zoom:40%;" />

- image, speech models: speed up past 3 CPUs per GPU (dashed) → short of CPU
- language models: flat → part of their share sits unused

→ exploit the difference across jobs: ==**disproportionate resource allocation**==

- ==**Synergy**==: a **resource-sensitivity aware** scheduler for DNN training, policy agnostic.
  1. finds each job's **best-case** CPU and memory by **optimistic profiling**
  2. packs jobs along **multiple resource dimensions** by a close-to-optimal **heuristic**

  → improves cluster objectives **by up to 3.4×**

### 3.2 Round-Based Scheduling

1. **Profiler**: identifies the best resource allocation → wait queue.
2. **Scheduling policy**: starts round $i$, sorts the jobs, `getPlan(i)`.
3. **Placement policy**: finds the best placement, based on resource constraints → `plan(i)`.
4. **Scheduling policy**: `runPlan(i)`, then `startNextRound()`.

### 3.3 Optimistic Profiling

- The profiler runs **offline**, on a dedicated server identical to the cluster's.
- It measures sensitivity to CPU, memory and data locality.
- Matrix: job performance per (# CPUs, % of dataset cached).
- To fill each point: run the job for a few iterations.
- ==**Optimistic profiling**==:
  - **empirical**: measure only the CPU sensitivity, the 100% cached row
  - **estimated**: memory sensitivity, from 1) cache size, 2) memory bandwidth, 3) storage bandwidth
  - MinIO gives predictable per-epoch I/O

> [!NOTE]
>
> **Q. What is the ideal aux. resource requirement for each job?** *(slide question)*
>
> **The least (CPU + memory) that reaches max performance**, e.g. 12 CPUs, 75% cached.

### 3.4 Placement

> [!NOTE]
>
> **Q. How to pack these jobs with malleable aux. resource demands on a cluster?**
>
> **What is the best placement for a set of jobs in the given round?** *(slide question)*
>
> ==**Multi-dimensional bin packing**==: **NP-hard**.
>
> - **Optimal**: a 2-level linear program (LP), an **upper bound** on cluster throughput
>   1. all resources in one (super)machine
>   2. a feasible allocation across machines
>   - ➖ expensive (2 LPs per round), **fractional GPU allocations**
> - ==**Synergy-Tune**==, a heuristic, for each job of the sorted queue of runnable jobs:
>   1. fits in the cluster → schedule
>   2. else tune it to its GPU-proportional share → fits → schedule
>   3. else find an underutilized server
>   4. switch its top $k$ jobs to GPU-proportional share → schedule
>
> Continue till no more free GPUs (or jobs) in the cluster.

### 3.5 Evaluation

> [!NOTE]
>
> **Q. Evaluation Questions** *(slide question)*
>
> **Can Synergy's optimistic profiling replicate real trends in job throughput?**
>
> ✅: for ResNet18, **within 3%** of empirical results.
>
> **Can Synergy's scheduling mechanism improve overall cluster metrics like Makespan and average JCT?**
>
> ✅: makespan **1.4×**, average JCT **1.5×**, 99th percentile JCT **2×**.
>
> Supports higher load: 11 jobs/hr vs 9 on 128 simulated GPUs.
>
> **How does Synergy's heuristic tuning mechanism compare to optimal solution?**
>
> Close: within about 4% of Optimal.
>
> **How does Synergy react to varying workload compositions?**
>
> More resource-sensitive jobs → less spare CPU and memory → the gain shrinks.
>
> **How well does Synergy's scheduling mechanism scale to larger clusters?**
>
> Tune takes about 1 s per round, 200× faster than Optimal at 128 GPUs, within 10%.
>
> **How does Synergy compare to multi-resource big data scheduling policies like DRF?**
>
> DRF fixes each job's demand. Synergy retunes it every round → up to 7.2× lower average JCT.
