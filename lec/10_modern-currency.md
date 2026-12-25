# Lec 10: Modern Computer Systems: Concurrency

## Exam Facts

| Bug | Cause | Fix |
|---|---|---|
| **Atomicity violation** | operations that must be atomic get interleaved | one lock around all of them |
| **Order violation** | A must run before B, nothing enforces it | CV + state variable |
| **Deadlock** | threads wait for each other forever | one global lock order |

| Parallelism | A worker holds | It works on | Exchanged |
|---|---|---|---|
| **Data** | a copy of the whole model | its share of the inputs | all gradients (AllReduce) |
| **Model** | a group of layers | each minibatch in turn | activations, gradients |
| **Pipeline** | a stage, or a replica of one | a different minibatch per stage | activations, gradients |
| **Tensor** | a slice of each layer's weights | the same input | partial results (AllReduce) |
| **Expert** | some of each layer's experts | the tokens routed to them | those tokens' activations |

- **PipeDream**, 3 problems → 3 mechanisms:
  1. partitioning → balanced stages, **stage replication**
  2. scheduling → **1F1B**
  3. weight versions → **weight stashing**

| Phase | 1 forward pass over | Bound by | Latency |
|---|---|---|---|
| **Prefill** | the whole prompt | compute | TTFT |
| **Decoding** | each new token, with the KV cache | memory | TPOT |

$$
\begin{aligned}
\text{stage throughput} &= \frac{1}{\text{compute time}} \times \#\text{replicas}\\
\text{Latency} &= \text{TTFT} + \text{TPOT} \times \#\text{tokens}\\
\text{per-GPU goodput} &= \frac{\min(\text{prefill rps},\ \text{decoding rps})}{\#\text{GPUs}}
\end{aligned}
$$

- **Colocated batching** → 1) prefill-decoding interference, 2) resource and parallelism coupling
- **Disaggregation** (DistServe) fixes both. Cost: KV-cache transmission.

## 1. Real-World Concurrency Bugs

- Mainly 3 kinds: 1) **atomicity violation**, 2) **order violation**, 3) **deadlock**.
- The first two are the **majority**, both **race conditions**.

### 1.1 Atomicity Violation

- ==**Atomicity violation**==: operations that must be atomic aren't protected.
  - another thread runs between them
- Fix: **one critical section** around all of them.
  - the **same lock** on every conflicting access

```c
// MySQL
// Thread 1
if (thd->proc_info)             // check
    fputs(thd->proc_info, …);   // use: crash if Thread 2 ran in between

// Thread 2
thd->proc_info = NULL;
```

### 1.2 Order Violation

- ==**Order violation**==: A must run **before** B, but nothing enforces it.
- Fix: B waits on a **condition variable (CV)** until A sets a state variable and signals.
  - `sleep()` only delays B
  - a lock alone lets either go first

```c
// Mozilla
// Thread 1
mThread = PR_CreateThread(mMain, …);   // creates Thread 2
// fix: signal
pthread_mutex_lock(&mtLock);
mtInit = 1;
pthread_cond_signal(&mtCond);
pthread_mutex_unlock(&mtLock);

// Thread 2: mMain
// fix: wait
pthread_mutex_lock(&mtLock);
while (mtInit == 0)
    pthread_cond_wait(&mtCond, &mtLock);
pthread_mutex_unlock(&mtLock);

mState = mThread->State;   // bug: crash if it runs before mThread is set
```

### 1.3 RaceBench

- ==**RaceBench**==: **injects** concurrency bugs into **real** C/C++ programs.
- Each bug is:
  1. ==**triggerable**==: some input + thread interleaving fires it
  2. ==**observable**==: it **aborts** the program when fired
- Each bug runs:
  1. ==**prologue**==: prepares a program state
  2. ==**precondition**==: checks that state
  3. ==**bug core**==: runs an atomicity- or order-violation pattern

### 1.4 Concurrency Bugs in Go

- Goroutines use **shared memory** + locks, or **message passing** over channels.
  - both produce these bugs
  - message passing caused **more blocking bugs** (58%)

## 2. Training a Deep Neural Network (DNN)

- ==**Neural network**==: input layer → hidden layers → output layer.
  - each layer computes with weights $W$ and biases $b$
  - each layer is built from ==**operators**== (matrix multiplications, activations)
- ==**Training**==: find the $W$ that minimizes a loss $f(W)$ by ==**gradient descent**==:

  $$
  W_{i+1} = W_i - \alpha \nabla f(W_i)
  $$

  - $\alpha$: the learning rate
- One iteration on a ==**minibatch**==:
  1. **forward pass**: activations → prediction → loss
  2. **backward pass**: gradients → $\nabla W$
  3. **update** $W$
- **Model training is time- and compute-intensive** → spread it over many workers.

## 3. Data and Model Parallelism

- ==**Data parallelism (DP)**==: $n$ workers hold **copies of the same model**.
  - each trains on its own share of the inputs
  - ==**AllReduce**== sums the gradients and gives every worker the sum:

    $$
    \nabla W = \nabla W_1 + \nabla W_2 + \dots + \nabla W_n
    $$

- ➖
  - **communication overhead high**: up to $\approx 90\%$ of the time
- ==**Model parallelism**==: a **single version of the weights split over workers**.
  - each worker holds a group of layers (a subnet)
  - **activations and gradients** pass between workers, peer-to-peer
- ➖
  - **low HW efficiency**: one worker busy at a time

## 4. Pipeline Parallelism: PipeDream

- ==**Pipeline parallelism**==: **data + model parallelism + pipelining**.
  - the model is split into ==**stages**== on different workers
  - each stage works on a different minibatch
- **Up to 5.3× faster than DP** with the same #GPUs, without sacrificing final accuracy.
  - 4 tasks: image classification, translation, language modeling, video captioning
  - for many models, **an order of magnitude less communication** than DP

### 4.1 Partitioning

- Goals:
  1. stage times $t_1, t_2, t_3$ **as close as possible** → compute resources seldom idle
     - each operator has a different computation time
  2. communication between stages **minimized**
- ==**Stage replication**==: run a stage on several workers (DP inside the stage).
  1. **better load balancing**: compute time 2 on 2 workers → throughput 1
  2. **small data-parallel communication**, for some operators $O$:

     $$
     \sum_{i \in O} W_i < 2a_{\text{int}}
     $$

     - $W_i$: operator $i$'s weights, exchanged if replicated
     - $a_{\text{int}}$: the activation between them, sent with its gradient if cut
- Replication factors can differ: **2-3-2-1** = 4 stages on 2, 3, 2, 1 workers.
- ==**Profiler + optimizer**==:
  1. the **profiler** runs the DNN → a computational graph with profile
  2. the **optimizer** picks the partitioning and replication factors
     - given #accelerators, memory, interconnect
     - it depends on the model: **15-1**, **straight** (no replication), fully data-parallel

### 4.2 1F1B Scheduling

- Training is bidirectional: forward, then backward.
- ==**1F1B**==: workers **alternate** between forward and backward passes.
  1. **workers always utilized**
  2. **gradients used to update the model immediately**
  3. few minibatches in flight → less memory

```text
time      0  1  2  3  4  5  6  7  8  9  10 11 12 13 14 15 16 17 18 19
Worker 1  F1 F2 F3 F4 ·  ·  ·  ·  ·  ·  B1 B1 F5 B2 B2 F6 B3 B3 F7 B4
Worker 2  ·  F1 F2 F3 F4 ·  ·  ·  B1 B1 ·  B2 B2 F5 B3 B3 F6 B4 B4 F7
Worker 3  ·  ·  F1 F2 F3 F4 B1 B1 ·  B2 B2 ·  B3 B3 F5 B4 B4 F6 B5 B5
Worker 4  ·  ·  ·  F1 B1 B1 F2 B2 B2 F3 B3 B3 F4 B4 B4 F5 B5 B5 F6 B6
          |------------ startup -------------|---- steady state ----|
```

F1, B1: forward and backward pass of minibatch 1. ·: idle.

The chart follows 4 rules:

1. F takes 1 slot, then moves **down** one worker.
2. B takes 2 slots, then moves **up** one worker. It starts at Worker 4, right after F.
3. Worker 1 starts a new F only with fewer than 4 minibatches in flight.
4. A worker with both ready **alternates**: the kind it didn't run last.

Each row is the state at time $t$: each worker's passes head first, each with its slots left. One row per 3 slots: Worker 4's F, B, B.

| $\boldsymbol{t}$ | In flight<br>max 4 | Worker 1 | Worker 2 | Worker 3 | Worker 4 | Next |
|:-:|:-:|---|---|---|---|---|
| 0 | 0 | **F1** 1<br>**F2** 1<br>**F3** 1<br>**F4** 1 | | | | |
| 3 | 3 | **F4** 1 | **F3** 1 | **F2** 1 | **F1** 1 | |
| 6 | 4 | | | **B1** 2 | **F2** 1<br>**F3** 1<br>**F4** 1 | Worker 3 idle at 8 |
| 9 | 4 | | **B1** 1 | **B2** 2 | **F3** 1<br>**F4** 1 | Worker 2 idle at 10<br>Worker 3 idle at 11<br>Worker 1: **B1** done at 12 |
| 12 | 3 | **F5** 1 | **B2** 1 | **B3** 2 | **F4** 1 | Worker 1: **B2** done at 15 |
| 15 | 3 | **F6** 1 | **B3** 1 | **B4** 2 | **F5** 1 | Worker 1: **B3** done at 18<br>repeats every 3 slots, no idle |

### 4.3 Weight Stashing

- A backward pass depends on internal state ($W$, activations).
- Naive pipelining → ==**weight version mismatch**==:
  1. input $n$'s forward pass uses $W_n$
  2. other inputs' backward passes update the weights $p$ times
  3. input $n$'s backward pass uses $W_{n+p}$

  → **incorrect gradient computation**
- ==**Weight stashing**==: store **multiple (weight, activation) versions**.
  - ensures the **same weight version in both forward and backward pass**
  - the gradient updates the latest weights
- **Worst-case memory footprint similar to DP**, with $S$ stages:

  $$
  S \cdot \frac{|W| + |A|}{S} = |W| + |A|
  $$

  - $|W|$: all weights, $|A|$: one minibatch's activations

> [!NOTE]
>
> **Q. How does PipeDream implement the concurrency and realize precise control of synchronizations?** *(slide question)*
>
> **Concurrency**:
>
> - each stage replica is a separate worker process on its own GPU
> - each worker: a compute thread + helper threads for blocking `send`/`recv`
>
> **Synchronization**:
>
> 1. data dependencies → producer–consumer queues (monitors)
> 2. order → static 1F1B schedule + FIFO queues
> 3. weights → weight stashing, no lock
> 4. completion → a counter, the compute thread waits for 0

## 5. Tensor and Expert Parallelism

- Two more kinds of **model parallelism**.
- ==**Transformer**==: $N$ stacked blocks, each = **self-attention** + an **MLP**.
- ==**Tensor parallelism**== (intra-layer): **split each layer's weight matrices across GPUs**.
  - MLP on 4 GPUs: split $W$ by columns, $V^T$ by rows, sum the results by **AllReduce**:

    $$
    \text{act}(XW)V^T = \sum_{i=1}^{4} \text{act}(XW_i)\,V_i^T
    $$

    - $\text{act}$: the activation function
- ==**Expert parallelism**==: the experts of a model sit on different GPUs.
  - each layer has several **experts**
  - a **router** sends each token to its top-$k$ experts in that layer

## 6. LLM Serving

### 6.1 Prefill and Decoding

- ==**LLM inference**== generates **one token at a time**:
  1. ==**prefill phase**==: **one forward pass over the whole prompt** → first token + KV cache
  2. ==**decoding phase**==: **one forward pass per new token**, using the KV cache
- ==**KV cache**==: each token's attention keys and values, kept to avoid recomputing them.
- ==**TTFT**== (time to first token): arrival to first output token.
- ==**TPOT**== (time per output token): average time of one decoding step.

### 6.2 Latency Requirements and Goodput

| App | TTFT | TPOT |
|---|:-:|:-:|
| Chat | $< 1$ s | $\sim 100$ ms |
| Search | $\sim 200$ ms | $\sim 100$ ms |
| Program | $\sim 200$ ms | $\sim 50$ ms |

- Goal: **use the fewest #GPUs to serve as many requests as possible**, within those requirements.
- ==**SLO**== (service level objective): a latency target, e.g. P90 TTFT $\le 400$ ms.
  - P90: 90% of requests meet it
- ==**SLO attainment**==: fraction of requests that meet their SLOs.
- ==**Goodput**==: highest request rate (rps) that keeps SLO attainment at target, e.g. 90%.
- Formally: maximize ==**per-GPU goodput**==.

### 6.3 Colocated Batching

- Existing systems maximize **overall throughput**.
  - they **batch prefill and decoding together**
  - high throughput can still break SLOs
- ==**Orca**==:
  - ==**iteration-level scheduling**==: the batch is re-formed after every token step
  - ==**selective batching**==: only some operators are batched
- Problem 1, ==**prefill-decoding interference**==, hurts **both TTFT and TPOT**:
  - decoding steps wait for a long prefill → longer decoding time
  - prefills share the batch with decoding → longer prefill time
- Problem 2, ==**resource and parallelism coupling**==: both phases share one parallel strategy.
  - ==**inter-op parallelism**==: layers split into stages on different GPUs
  - ==**intra-op parallelism**==: each operator split across GPUs
  - **prefill is compute-bound**: all prompt tokens run in parallel
  - **decoding is memory-bound**: each step reads all the weights and the KV cache

  → **overprovisioned resources to meet the more demanding SLO**

### 6.4 Disaggregation: DistServe

- ==**Disaggregation**==: prefill and decoding run on **different GPUs**.
  - prefill instances send each request's **KV cache** to decoding instances
- ➕
  1. **prefill-decoding interference eliminated**
  2. 2 optimizations: prefill instance for **TTFT**, decoding instance for **TPOT**
  3. the most suitable parallelism and resources for each phase

Example with P90 TTFT $\le 400$ ms, P90 TPOT $\le 40$ ms:

| | Prefill rps | Decoding rps | Per-GPU goodput |
|---|:-:|:-:|:-:|
| Colocation, 1 GPU | 3 | 1.6 | $\frac{\min(3,\ 1.6)}{1} = 1.6$ |
| ==**2P1D**==: 2 prefill + 1 decoding, 3 GPUs | $5.6 \times 2 = 11.2$ | 10 | $\frac{\min(11.2,\ 10)}{3} = \frac{10}{3} \approx 3.3$ |

- ➖
  1. **communication overhead** for KV-cache transmission
  2. per-GPU goodput is hard to optimize. It depends on:
     1. workload pattern
     2. SLO requirements
     3. parallelism strategies
     4. resource allocation
     5. network bandwidth

### 6.5 Placement and Online Scheduling

- ==**Placement**==:
  1. **parallelism strategy** of each instance
  2. **number** of each instance
  3. how to **place** them onto the physical cluster
- ==**High node-affinity cluster**==: nodes linked by a high-bandwidth network (InfiniBand).
  1. measure each parallelism config's goodput by **simulation**
  2. take the optimal config for each phase, separately
  3. **replicate** to match the traffic
- ==**Low node-affinity cluster**==: only GPUs inside one node are fast-linked (NVLink).
  - KV-cache transmission happens only between **the same layer**
  - same algorithm + **the same stage of both instances on the same node**
- ==**Online scheduling**==:
  1. reduce pipeline bubbles
  2. combat workload burstiness
  3. replan periodically
- Result: **7.4× more requests or 12.6× tighter SLO**, with $> 90\%$ of requests within limits.
  - KV-cache transmission: $< 0.1\%$ of the latency

## 7. Operating Systems in the Age of AI

- AI demand grows **10× every 18 months**, Moore's law 2× → a gap to fill:
  1. **specialized processors**: not enough alone
  2. **from servers to pods**

  → **more complexity**
- ==**The Bitter Lesson**==:
  1. **human-designed knowledge does not scale**: handcrafted rules plateau
  2. **learning and search scale with computation**: AlphaGo, deep learning, LLMs
  3. **systems unlock that computation**: better scheduling, memory, parallelism, networking
- Takeaway: **more efficient computation creates more room for intelligence**.
- **Everything gets reinvented → this class is more relevant than ever.**
