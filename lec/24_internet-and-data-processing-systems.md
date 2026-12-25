# Lec 24: The Internet, Data Processing and Coordination

## Exam Facts

- ==**Layering**==: intermediate layers provide a **set of abstractions** for network functionality and technologies.
  - ➕
    - a new app or medium is implemented **only once**
  - ➖
    - layer $N$ may **duplicate** layer $N - 1$'s functionality
    - layers may need the **same information**
    - it can **hurt performance**: hides details about what is really going on
    - layers are **not always cleanly separated**
- ==**Hourglass model**==: a single protocol, **IP**, at the **narrow waist** of the layers → **interoperability**.
  - ➕
    - **arbitrary networks interoperate**: any technology that supports IP can exchange packets
    - **apps function on all networks**
    - **simultaneous innovations** above and below IP
  - ➖
    - changing IP itself, e.g. **IPv6**, is very involved
- ==**End-to-end argument**== (E2E): some network functionality can only be correctly implemented **end-to-end**: reliability, security.
  - hosts can't rely on the network's help to meet the requirement → they implement it themselves
  - reliable file transfer:
    1. each step reliable, then concatenated: **incomplete**, the receiver has to do the check anyway
    2. an end-to-end check, try again if necessary: **complete**
  - functionality in the network:
    - ➕
      - can **enhance performance**, e.g. on a very lossy link
    - ➖
      - doesn't always reduce host implementation complexity
      - does increase network complexity
      - **delay and overhead on all apps**, even those that don't need it
  - ==**conservative**==: don't implement a function at a lower level unless it can be **completely** implemented there
  - ==**moderate**==: hosts can do it end to end → in the network **only as a performance enhancement**
- **Big data**: data is growing faster than server speeds → **distribute** it over clusters.
  - message passing between nodes is **really hard** at scale: 1) dividing the problem, 2) failures, 3) ==**stragglers**==
  - a **framework** breaks the computation into **tasks**, distributes them to **workers**, handles scheduling and fault recovery
- ==**MapReduce**==: a programming model on **key-value records**.

  $$
  \begin{aligned}
  \text{map} &: (K_\text{in}, V_\text{in}) \to \text{list}(K_\text{inter}, V_\text{inter})\\
  \text{reduce} &: (K_\text{inter}, \text{list}(V_\text{inter})) \to \text{list}(K_\text{out}, V_\text{out})
  \end{aligned}
  $$

  1. convert files into (key, value) pairs
  2. ==**map**==, applied to all files
  3. ==**shuffle**==: all elements with the same key go to the same reduce
  4. ==**reduce**==, applied to the map results
  - ➖
    - not all apps can easily be expressed with maps and reduces
    - it stores all intermediate state **on disk** → slow

| Failure | Action |
|---|---|
| 1. a **task crashes** | retry it on another node |
| 2. a **worker node crashes** | relaunch its current tasks on other nodes<br>relaunch **any maps it previously ran**: their outputs were on its disk |
| 3. a **straggler**: not failed, but slow | launch a second copy on another node<br>take whichever copy finishes first, kill the other |
| the coordinator crashes | not handled |

- A retry or a second copy must give the same output → user tasks must be **idempotent**: deterministic and side-effect-free.
- ==**Spark**==: generalizes the MapReduce model with 1) **higher-level operators**, 2) intermediate data reliably **in memory**.
  - ==**RDD**== (resilient distributed dataset): an **immutable** collection of objects across a cluster, in memory or on disk
    - built with parallel **transformation** operators: map, filter, …
    - rebuilt after a failure from its ==**lineage**==: the transformations that built it
- ==**Hadoop**==: the open-source MapReduce system: the MapReduce framework, **colocated** with HDFS.
  - the framework runs users' jobs: a map task runs where its input block is
  - ==**HDFS**==: a **single namespace** for the entire cluster
    - files split into **128 MB blocks**, each replicated across several ==**datanodes**==, often **3**
    - the ==**namenode**== stores the metadata: file names, block locations
    - optimized for **large files** and **sequential reads**, files are **append-only**
- **Distributed protocols are hard** when 1) machines **fail**, 2) networks are **slow** or **unreliable**, 3) proposals **conflict**.
- ==**General's paradox**==: unreliable network → impossible to guarantee two entities act **simultaneously**.
  - never know whether the messenger or the ACK got lost
  - the practical alternative: **agree eventually**, no constraint on time:
    1. **2PC**: agree to commit a transaction: ==**atomic commit**==
    2. **Paxos**: agree on a value or a sequence of values: ==**consensus**==
- ==**Two-phase commit (2PC)**==: determines whether the system should **commit or abort a transaction**.
  1. **coordinator**: sends **VOTE-REQ** to all participants
  2. **participant**: votes YES with **VOTE-COMMIT**, or NO with **VOTE-ABORT** and aborts immediately
  3. **coordinator**: all vote YES → **GLOBAL-COMMIT** to all, otherwise → **GLOBAL-ABORT** to all
  4. **participant**: commits or aborts
  - each process has a **persistent log**: it logs its vote or decision before sending it
  - not subject to the General's paradox: all nodes **eventually** come to the same decision, not necessarily **at the same time**

| Property | Guarantee |
|---|---|
| ==**Agreement**== | all processes that reach a decision reach the same one |
| ==**Finality**== | a process can't reverse its decision after reaching it |
| ==**Consistency**== | no failures and every process votes YES → the decision is commit |
| ==**Termination**== | all failures repaired and no more failures → all processes eventually decide |

- **Failures in 2PC**, waiting for a message that never comes or recovering from a crash:

| Process state | Waits for | On timeout or recovery |
|---|---|---|
| participant in INIT: not voted | VOTE-REQ | **abort** |
| coordinator in WAIT | the votes | **GLOBAL-ABORT** to all |
| participant in READY: voted YES | the decision | **termination protocol** |
| decided COMMIT or ABORT | nothing | keep it: **Finality** |

- ==**Termination protocol**==: wait for the coordinator to recover, or better, ask a friendly participant $p$:
  1. $p$ has decided → it forwards its decision
  2. $p$ has not voted → it votes ABORT → the decision is ABORT
  3. $p$ is in READY → it is stuck too: ask another
- ==**Blocking**==, 2PC's biggest downside: a failed node can prevent the system from making progress.
  - every participant in READY, the coordinator down → all wait until it recovers
  - ==**3PC**== (three-phase commit): one more phase → doesn't have to block if one node fails
  - ==**Paxos**==: no fixed leader, it can choose a new one on the fly
- ==**Malicious**== nodes attempt to compromise the decision making: $f$ of the $n$ parties → eventual agreement needs

  $$
  n \ge 3f + 1
  $$

  - a more hardened decision-making process: ==**Byzantine agreement**== and **blockchains**

## 1. The Internet

- The Internet: the **largest distributed system**, with many apps, many OSes and devices, many network technologies.
- Goal: **reliable communication channels** on which to build distributed apps.

> [!NOTE]
>
> **Q. How do we organize this mess?** *(slide question)*
>
> **Layering** and the **end-to-end principle**.

### 1.1 Layering and the Hourglass

<img src="assets/lec24-hourglass.png" alt="Hourglass: SMTP, HTTP, DNS, NTP over TCP and UDP, all over IP at the waist, over Ethernet, SONET, 802.11 and copper, fiber, radio" style="zoom:40%;" />

Every app, over TCP or UDP, passes through IP, which runs over every link and medium.

> [!NOTE]
>
> **Q. Layers "abstract" away hardware so that upper layers are agnostic to lower layers.**
>
> **=> Sound familiar?** *(slide question)*
>
> The OS: the **syscall interface** is the narrow waist between many apps and many kinds of HW.

- Where layers get in each other's way:
  - duplicated functionality: error recovery to retransmit lost data
  - same information: timestamps, maximum transmission unit size
  - not cleanly separated: dependencies for performance, and in standards (header checksums)

## 2. The End-to-End Argument

```text
           ┌──► disk ─► OS ─► Appl. ─► OS ─┐  Host A
           │                               │
end-to-end │                               │ network
     check │                               │
           └─── disk ◄─ OS ◄─ Appl. ◄─ OS ◄┘  Host B
```

Each arrow is a step that can fail. The end-to-end check compares B's copy with A's file.

> [!NOTE]
>
> **Q. Example: reliable file transfer.**
>
> **Solution 1: make each step reliable, and then concatenate them.**
>
> **Solution 2: end-to-end check and try again if necessary.**
>
> **(a) What happens if memory is corrupted?**
>
> - Solution 1 is **incomplete**: data corrupted in a host's memory, between two reliable steps, passes every step's check
>
>   → the receiver has to do the check anyway
>
> - Solution 2 is **complete**: full functionality at the application layer, no need for reliability from lower layers
>
> **(b) Is there any need to implement reliability at lower layers?** *(slide question)*
>
> Only for **performance**: it could be more efficient, e.g. on a very lossy link.

> [!NOTE]
>
> **Q. How to interpret E2E argument?** *(slide question)*
>
> | Interpretation | Rule |
> |---|---|
> | **Conservative** | don't implement a function at a lower level<br>unless it can be **completely** implemented there |
> | **Moderate** | think twice before implementing functionality in the network<br>hosts can do it end to end → in the network **only as a performance enhancement**<br>don't put a burden on apps that don't need it |

## 3. Distributed Data Processing

### 3.1 The Big Data Problem

- **Data is growing faster than server speeds**:
  1. growing data sources: web, mobile, scientific, …
  2. cheap storage, doubling every ~18 months
  3. stalling CPU speeds
- 1 TB of disk costs \$20, but reading it from one disk at 100 MB/s takes

  $$
  \frac{1\ \text{TB}}{100\ \text{MB/s}} = 10^4\ \text{s} \approx 3\ \text{hours}
  $$

> [!NOTE]
>
> **Q. Google Cluster: How do we program this thing?** *(slide question)*
>
> - ❌ **traditional network programming**, message passing between nodes, is **really hard** at scale:
>   1. how to divide the problem across nodes?
>   2. how to deal with failures?
>   3. even worse: **stragglers**, nodes that have not failed, but are slow
> - ✅ a **distributed data processing framework**: breaks the computation into **tasks**, distributes them to **workers**, handles scheduling and fault recovery
>   - popularized by **MapReduce** and the open-source **Hadoop**

### 3.2 The MapReduce Model

> [!NOTE]
>
> **Q. Example: word count.**
>
> **How can we count how many times each word occurs in a large dataset using only map and reduce?**
>
> **Files: `0.txt` holds "hello world", `1.txt` "hello edward", `2.txt` "hello rahul hello".** *(slide question)*
>
> 1. convert files into (key, value) pairs: (file name, list of words)
> 2. map, applied to all files: each word → (word, 1)
> 3. shuffle: all elements with the same key go to the same reduce
> 4. reduce, applied to the map results: sum each word's counts
>
> ```c
> map(String key, String value):
>     // key: document name
>     // value: document contents
>     for each word w in value:
>         EmitIntermediate(w, "1");
>
> reduce(String key, Iterator values):
>     // key: a word
>     // values: a list of counts
>     int result = 0;
>     for each v in values:
>         result += ParseInt(v);
>     Emit(AsString(result));
> ```
>
> | Step | Output |
> |---|---|
> | 2: map | `("hello", 1)`, `("world", 1)`<br>`("hello", 1)`, `("edward", 1)`<br>`("hello", 1)`, `("rahul", 1)`, `("hello", 1)` |
> | 3: shuffle | `("hello", [1, 1, 1, 1])`<br>`("world", [1])`<br>`("edward", [1])`<br>`("rahul", [1])` |
> | 4: reduce | `("hello", 4)`<br>`("world", 1)`<br>`("edward", 1)`<br>`("rahul", 1)` |
>
> > The slide's shuffle drops `("world", 1)`, so its output file lacks `world, 1`.

### 3.3 System Components

<img src="assets/lec24-mapreduce.png" alt="MapReduce execution: user program forks coordinator and workers (1), coordinator assigns tasks (2), map workers read splits (3) and write local disks (4), reduce workers read remotely (5) and write output files (6)" style="zoom:40%;" />

MapReduce execution, steps (1)–(6):

1. the user program **forks** the coordinator and the workers
2. the **coordinator** **assigns** map tasks and reduce tasks to workers
3. a map worker **reads** its input split
4. it writes the intermediate pairs to its **local disk**
5. reduce workers **read** them remotely: the shuffle
6. each reduce worker **writes** an output file

### 3.4 Fault Tolerance

- MapReduce assumes:
  - any **individual** machine is unlikely to crash
  - a **large cluster** of machines is likely to experience failures
- Retrying is safe: a map had no dependencies, a reduce finds the map outputs on disk.
  - the same task fails repeatedly → fail the job, or ignore that input block
- Stragglers have many causes → handling them is critical for performance in large clusters.
- A task based on time or randomness is not deterministic.

### 3.5 Spark

- Higher-level operators: join, filter, SQL, streaming, built-in libraries, not just map and reduce.
- RDDs are a form of **distributed, reliable virtual memory**.
- Other frameworks: distributed SQL (Hive), graph (PowerGraph), incremental processing (Naiad), streaming (Flink).

Log mining: load the error messages of a log into memory, then search them interactively.

```python
lines = spark.textFile("hdfs://...")       # base RDD
# transformed RDDs
errors = lines.filter(lambda s: s.startswith("ERROR"))
messages = errors.map(lambda s: s.split("\t")[2])
messages.cache()                           # keep in memory
# actions
messages.filter(lambda s: "foo" in s).count()
messages.filter(lambda s: "bar" in s).count()
```

- The **driver** sends tasks to the **workers**, each holding one block of the file, and collects the results.
  - `cache()` → each worker keeps its part of `messages` in memory → later searches skip the disk

  → full-text search of Wikipedia in **1 s**, vs 40 s for on-disk data

The lineage of `counts`:

```python
counts = (
    file.map(lambda record: (record.type, 1))
    .reduceByKey(lambda x, y: x + y)
    .filter(lambda pair: pair[1] > 10)
)
```

<img src="assets/lec24-lineage.png" alt="Lineage of counts: input file blocks to map, map to reduce, reduce to filter partitions; in green, the path that rebuilds one lost filter partition" style="zoom:40%;" />

A lost partition (green) is rebuilt by rerunning only its lineage: reduce over the map partitions, then filter.

## 4. Coordination

### 4.1 Distributed Decisions

- A client asks to persist its data on several machines:
  - each machine flushes it to disk and accepts
  - accept only if **all machines accept** → "your data is persisted!"

### 4.2 The General's Paradox

- Two generals on separate mountains:
  - they communicate only via messengers, who can be **captured**
  - attack at the same time → they win, at different times → they all die

> [!NOTE]
>
> **Q. General's Paradox: scenario 1.**
>
> **Caesar: "Attack at 11 am!" Brutus: "Yes! Attack at 11 am!"**
>
> **(a) Is it safe for both of them to attack?**
>
> ❌: Caesar doesn't know that Brutus received the message.
>
> **(b) Brutus sends an ACK to Caesar. Now is it safe?** *(slide question)*
>
> ❌: the messenger could have been captured.

- Caesar needs to know that Brutus knows that Caesar knows that Brutus knows that they attack at 11 am, and so on.

### 4.3 Two-Phase Commit

- The **participants** are called **workers** in the slide's algorithm, the coordinator also votes.
- Two phases: 1) **voting**, steps 1–2, 2) **decision**, steps 3–4.

```text
Coordinator                Participants P1, P2, P3
     ├─── 1. VOTE-REQ ───────────────►│
     │◄────────────── 2. VOTE-COMMIT ─┤ each votes YES
     ├─── 3. GLOBAL-COMMIT ──────────►│
     │                                │ 4. each commits
```

A failure-free run, steps 1–4.

```text
Coordinator

               ┌──────┐
               │ INIT │
               └──┬───┘
                  │ Recv: START
                  │ Send: VOTE-REQ
               ┌──▼───┐
     ┌─────────┤ WAIT ├───────────┐
     │         └──────┘           │
     │ Recv: VOTE-ABORT           │ Recv: all VOTE-COMMIT
     │   or timeout               │ Send: GLOBAL-COMMIT
     │ Send: GLOBAL-ABORT         │
 ┌───▼───┐                   ┌────▼───┐
 │ ABORT │                   │ COMMIT │
 └───────┘                   └────────┘

Participant

               ┌──────┐
     ┌─────────┤ INIT ├───────────┐
     │         └──────┘           │
     │ Recv: VOTE-REQ             │ Recv: VOTE-REQ
     │   or timeout               │ Send: VOTE-COMMIT
     │ Send: VOTE-ABORT           │
 ┌───▼───┐                    ┌───▼───┐
 │ ABORT │◄───────────────────┤ READY │ timeout:
 └───────┘ Recv: GLOBAL-ABORT └───┬───┘ termination protocol
                                  │ Recv: GLOBAL-COMMIT
                             ┌────▼───┐
                             │ COMMIT │
                             └────────┘
```

A participant in READY has voted YES and waits for the decision: it can no longer abort on its own.

### 4.4 Failures and the Termination Protocol

> [!NOTE]
>
> **Q. What about failures?**
>
> **1) What happens when waiting for a message that never comes?**
>
> | Step | Process state | Waits for | On timeout |
> |---|---|---|---|
> | 2 | participant in INIT: not voted | VOTE-REQ | **abort** |
> | 3 | coordinator in WAIT | the votes | **GLOBAL-ABORT** to all: it can always vote abort itself |
> | 4 | participant in READY: voted YES | the decision | **termination protocol**: it can't decide alone |
>
> **2) What happens during when participant recovers from a failure?** *(slide question)*
>
> It reads its state from its log:
>
> | State in its log | On recovery |
> |---|---|
> | INIT: not voted | **abort** |
> | READY: voted YES | **termination protocol** |
> | decided COMMIT or ABORT | keep it: **Finality** |
>
> A recovering coordinator: no decision logged → GLOBAL-ABORT, a decision logged → resend it.

- The participant in READY that asks $p$ is the slide's **initiator**.

> The slide's case 2 reads "$p$ has not decided": it means not voted, since a $p$ in READY is case 3.

Coordinator failure #1: the VOTE-REQ never arrives.

```text
Coordinator                Participants P1, P2, P3
     ├─── 1. VOTE-REQ ───×            │
     ×  crash                         │ no VOTE-REQ arrives
     ┆                                │ 2. timeout in INIT
     ┆◄─────────────── 3. VOTE-ABORT ─┤ abort
```

Coordinator failure #2: it crashes after collecting the votes.

```text
Coordinator                Participants P1, P2, P3
     ├─── 1. VOTE-REQ ───────────────►│
     │◄────────────── 2. VOTE-COMMIT ─┤ READY
     ×  crash, no decision logged     │ 3. block waiting for
     ┆                                │    the coordinator
     │  4. restarted                  │
     ├─── 5. GLOBAL-ABORT ───────────►│ 6. abort
```

> [!NOTE]
>
> **Q. Consider two-phase commit (2PC) with one coordinator and several participants.**
>
> **For each of the following failure scenarios, state what happens and whether any process may become blocked.**
>
> **(a) The coordinator crashes before sending VOTE-REQ to all participants.**
>
> - participants without VOTE-REQ time out in INIT → **abort**: they haven't voted
> - a participant that voted YES → termination protocol → learns ABORT from one that never voted
> - Blocked: ❌
>
> **(b) All participants vote YES, but the coordinator crashes before sending the final decision.**
>
> - every participant is in READY: it voted YES, so it can't decide alone
> - termination protocol: every participant voted YES → case 3, all stuck
> - Blocked: ✅ all participants, until the coordinator recovers and sends its logged decision, or GLOBAL-ABORT if none
>
> **(c) A participant has already received GLOBAL-COMMIT, while another participant is still waiting when the coordinator crashes.** *(2026 spring midterm)*
>
> - GLOBAL-COMMIT was sent → every participant voted YES → the waiting one is in READY
> - it times out → termination protocol → the committed participant forwards COMMIT: case 1 → both commit
> - Blocked: ❌

> [!NOTE]
>
> **Q. Why is 2PC not subject to the General's paradox?** *(slide question)*
>
> - all nodes **eventually** come to the same decision, not necessarily **at the same time**
> - rebooting and continuing allows time for collecting and collating decisions

- 2PC is still one of the most popular coordination algorithms today.

### 4.5 Alternatives to 2PC

- Paxos is often extended to agree on a sequence of values: a **log**.

> [!NOTE]
>
> **Q. What happens if one or more of the nodes is malicious?** *(slide question)*
>
> **Malicious**: attempting to compromise the decision making.
>
> - $n$ parties, $f$ of them malicious: eventual agreement needs
>
>   $$
>   n \ge 3f + 1
>   $$
>
> - use a more hardened decision-making process: **Byzantine agreement** and **blockchains**
