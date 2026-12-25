# Lec 19: Modern Computer Systems: Memory

## Exam Facts

- ==**AIFM**== (application-integrated far memory): **swap memory using a userspace runtime**, in objects, not pages.
  - ==**far memory**==: the **idle memory of remote servers**, over a fast network
  - existing systems are **based on OS paging** → they waste performance:
    1. ==**semantic gap**==: the OS sees pages, not the app's data structures
       - **page granularity → R/W amplification**
       - **OS lacks app knowledge → hard to prefetch**
    2. ==**high kernel overheads**==: **expensive page faults**, and busy polling for net I/O **burns CPU cycles**
  - result: **hides far memory latency with moderate compute**, **$\boldsymbol{13\times}$** faster than Fastswap

| Challenge | AIFM's solution |
|---|---|
| 1. **semantic gap** | ==**remoteable data structure library**==:<br>knows the **app semantics** → prefetches<br>moves single objects → no amplification |
| 2. **kernel overheads** | ==**userspace runtime**==:<br>a thread waiting for a far object **yields** to another<br>no page fault, no busy poll |
| 3. **memory reclamation**<br>pauses app threads | ==**pauseless evacuator**==:<br>local memory close to full → moves **cold objects** out<br>**app threads keep running** |
| 4. **network BW $\boldsymbol{<}$ DRAM BW** | ==**remote agent**==, on the far-memory server:<br>runs **light operations**, e.g. copy an object<br>→ send the operation, not the data |

- ==**PagedAttention**==: **paging for the KV cache**, keys and values stored in **non-contiguous blocks**.
  - ==**KV cache**==: each token's keys and values, kept so no decoding step recomputes them
    - **trades space for time**, per step with $T$ tokens, embedding size $d$:

      $$
      \begin{aligned}
      \text{time, no cache} &= O(T^2 d)\\
      \text{time, KV cache} &= O(Td)\\
      \text{space, KV cache} &= O(Td)
      \end{aligned}
      $$

  - before: **one contiguous chunk** per request, for its longest output → only 20–40% stores token states
    1. **internal fragmentation**: the **final output length is shorter than expected**
    2. ==**reservation**==: currently unused but **reserved for future use by the same request**
    3. **external fragmentation**: small gaps **between allocations**, from varying sequence lengths
  - ➕
    - **minimal internal fragmentation**: wasted tokens per sequence $<$ **block size**
    - **no external fragmentation**: all blocks have one size
    - wasted KV cache space **$\boldsymbol{< 4\%}$**, **$\boldsymbol{3\textbf{–}5\times}$** better memory utilization
    - **more requests batched** → throughput ↑
  - ➖
    - the **block size** has a substantial impact on performance
    - **GPU kernel** complexity and overhead
    - limited effectiveness for **short sequences**
    - no native support for various models and GPU architectures

| OS paging | PagedAttention |
|---|---|
| process | sequence |
| page | ==**KV block**==: keys and values of a fixed number of tokens |
| virtual page | ==**logical KV block**== |
| physical page | ==**physical KV block**==, in GPU DRAM |
| page table | ==**block table**==, one per sequence |
| pages shared after `fork` | a prefix shared by several outputs of one prompt |
| reference count | the number of logical KV blocks mapped to a physical block |
| copy-on-write | a write at count $> 1$ first copies the block to a new one |

- ==**PF-LLM**==: **offline LLM hints, simple runtime HW** for prefetching.
  - ==**prefetching**==: load data into the cache **before** a load asks for it → **hides the miss**
  - ==**hardware prefetchers**== each learn one access pattern: 1) **stride/stream**, 2) **spatial**, 3) **temporal**, 4) **pointer chaser**
  - before: **on-chip online learning**
    1. **slow convergence** on complex patterns
    2. **limited on-chip logic budget**: the tables need large storage
    3. **code context unaware**
  - **offline**, at compile time: a fine-tuned LLM reads the assembly around **each load instruction**
    - its ==**hint**==, a prefetch policy: 1) prefetcher **selection**, 2) demand request **filter**, 3) prefetch **degree**
    - all hints form the ==**prefetch hint table (PHT)**==, one row per load
  - **online**: a lightweight **hardware ensemble** consumes the hints, no trial-and-error
    - a TLB-like buffer caches PHT rows
  - result: instructions per cycle **+9.8%** over single prefetchers, **+18.9%** over ensembles

- **Trend**: memory management is no longer just OS paging within one machine.
  - from **reactive, transparent page movement**
  - to **proactive**, **semantics-aware**, **workload-aware** memory orchestration

## 1. Exposing Semantics to Far Memory: AIFM

### 1.1 Far Memory

- **Memory is inelastic**: **limited by the server's physical boundary**.
  - apps **cannot overcommit memory**
  - expensive solution: **overprovision memory for peak usage**
- ==**Paging-based far memory**== (Infiniswap, Fastswap): remote memory as the swap disk.
  - **keeps the classic VM abstraction**: apps run unmodified
  - **25%** of the working set local → **70%** of performance wasted

### 1.2 Why Paging Wastes Performance

> [!NOTE]
>
> **Q. Why do existing systems waste performance?** *(slide question)*
>
> They are **based on OS paging**:
>
> 1. **semantic gap**: the OS sees pages, not the app's data structures
>    - **page granularity → R/W amplification**: one small object costs a whole page
>    - **OS lacks app knowledge → hard to prefetch**: a list walk looks random
> 2. **high kernel overheads**, on each access to a far page:
>    1. the app touches a remote object → **expensive page fault**
>    2. trap into the kernel: **1 μs**
>    3. the page fault handler (**8 μs**) swaps in the page over the network (**6 μs**)
>    4. meanwhile it busy-polls for the net I/O → **burns CPU cycles**

Design space:

| Design | Transparency | Performance |
|---|:-:|:-:|
| existing OS paging systems | ✅ | ❌ |
| manually manage objects with RDMA (remote DMA) | ❌ | ✅ |
| **AIFM** | ✅, apps change their data structures | ✅ |

### 1.3 AIFM's Design

<img src="assets/lec19-aifm.png" alt="AIFM architecture across local and far memory" style="zoom:45%;" />

App threads reach every object, local or far, through the library.

Porting: the `std::` containers become **`RemHashTable`**, **`RemArray`**, **`RemList`**.

```cpp
RemHashTable<key_t, int> hashtable;
RemArray<LargeData> arr;

LargeData foo(RemList<key_t> &keys_list) {
    int sum = 0;
    for (auto key : keys_list) {          // prefetch list data
        DerefScope scope;
        sum += hashtable.at(key, scope);  // cache hot objects
    }
    DerefScope scope;
    // avoid polluting local mem
    LargeData ret = arr.at</*don't cache*/ true>(sum, scope);
    return ret;
}
```

- **`DerefScope`**: **ensures the accessed objects will not be moved by the evacuator**.

### 1.4 Hiding Far-Memory Latency

> [!NOTE]
>
> **Q. How does AIFM** *(slide question)*
>
> **(a) …perform on applications with different compute intensities?**
>
> **AIFM hides far memory latency with moderate compute**.
>
> - near ideal from ~1 μs of compute per far-memory access
> - Fastswap **converges to ideal only at ~50 μs**
>
> **(b) …compare to the local-only (ideal) system?**
>
> Close: with 25% of the working set local, it reclaims nearly all of the 70%.
>
> **(c) …compare to the state-of-the-art paging system, Fastswap?**
>
> **$\boldsymbol{13\times}$** end-to-end speedup.

## 2. Reinventing Paging for the KV Cache: PagedAttention

### 2.1 The KV Cache

- ==**Self-attention**== over the tokens so far, one row of $Q$, $K$, $V$ per token:

  $$
  \text{Attention}(Q, K, V) = \text{softmax}\left(\frac{QK^T}{\sqrt{d_k}}\right) V
  $$

  - $d_k$: the length of a key
  - masked: a token attends only to itself and earlier tokens

Decoding step $T$, embedding size $d$, matrices as rows $\times$ columns:

| | $Q$ | $K^T$ | $QK^T$ | $V$ | Time |
|---|:-:|:-:|:-:|:-:|:-:|
| no cache | $T \times d$ | $d \times T$ | $T \times T$ | $T \times d$ | $O(T^2 d)$ |
| KV cache | $1 \times d$ | $d \times T$ | $1 \times T$ | $T \times d$ | $\boldsymbol{O(Td)}$ |

With the cache, only the new token's key and value are computed, the other $T - 1$ are read.

- On an A100 (40 GB): parameters 26 GB (65%), **KV cache $\boldsymbol{> 30\%}$**.

  → **efficient KV-cache management is crucial for high-throughput serving**

### 2.2 Memory Waste: Contiguous Allocation

<img src="assets/lec19-kv-waste.png" alt="Contiguous KV chunk of request A with its waste" style="zoom:45%;" />

Request A: prompt, generated tokens, reserved slots, never-used slots, a gap.

- **Essentially segmentation-style memory management**: one variable-size region per request.

### 2.3 PagedAttention

- A **KV block** is a **fixed-size contiguous chunk** of memory, filled left to right.
  - attention for a new token is computed across all tokens in its blocks
- A block table row: the **physical block #** and **# filled**, per logical block.

<img src="assets/lec19-block-table.png" alt="Block table mapping logical to physical KV blocks" style="zoom:45%;" />

Block size 4, steps as circled:

1. prefill: the 7 prompt tokens fill logical blocks 0, 1 → physical blocks 7, 1
2. "fathers" fills the last slot of logical block 1: # filled 3 → 4
3. "brought": block 1 is full → a new physical block, 3, for logical block 2

- Several requests: one block table each, their blocks interleave in GPU DRAM.

### 2.4 Sharing KV Blocks

- Decoding scenarios that share a prefix:
  - ==**parallel sampling**==: several outputs for one prompt
  - beam search: several candidates, extended step by step
- **Dynamic block mapping enables sharing of KV blocks** → a shared prefix is stored once.

<img src="assets/lec19-cow.png" alt="Copy-on-write of a shared KV block" style="zoom:45%;" />

Two samples of one prompt:

1. A1 and A2 share physical blocks 7, 1: ref count 2
2. A1 writes "fathers" into block 1: ref count $2 > 1$ → A1 gets a copy, block 3
   - block 1's ref count 2 → 1
3. A2 writes "mothers": ref count 1 → in place

## 3. Predicting Accesses Before Misses: PF-LLM

### 3.1 Hardware Prefetchers

- Prefetching is **essential for single-core instructions per cycle**.
  - beats spending die area on larger caches
  - enables wide-issue scaling

> The deck's figures label instructions per cycle "IPC".

- The pattern each prefetcher learns **online**, in an on-chip table:
  1. **stride/stream**: a constant step, 100, 102, 104 → 106
  2. **spatial**: the blocks used together around an access
  3. **temporal**: a sequence that repeats, 100, 107, 104, 102, …
  4. **pointer chaser**: the next address is a pointer loaded from the data
- ==**Prefetcher ensemble**==: a **router** feeds ==**demand requests**==, sent by loads, to several prefetchers.
  - a **mux** issues their prefetch requests

### 3.2 Offline Hints for Online Hardware

> [!NOTE]
>
> **Q. Can we move the hard decision of what, when and how to prefetch from runtime hardware to an offline LLM-based analysis?** *(slide question)*
>
> ✅: **PF-LLM**.
>
> | | Offline | Online |
> |---|---|---|
> | Who | **PF-LLM**, a fine-tuned LLM | a lightweight **hardware ensemble** |
> | Does | predicts the **best prefetching policy** per load | **consumes offline-generated** hints for **runtime decisions** |
> | Why | expensive reasoning is allowed | simple, fast, no trial-and-error |

> [!NOTE]
>
> **Q. Human developers know how to prefetch. So do LLMs?** *(slide question)*
>
> ✅: the code shows each load's pattern, and a code-trained LLM reads it too.
>
> - `people[i].age` for each $i$: **stride**
> - the string `people[i].name`: **stream**
> - several fields of `people[i]`: **spatial**
>
> ```c
> typedef struct {
>     uint8_t age;
>     char *name;
>     uint32_t country_code;
> } Person;
>
> Person people[N] = …;
>
> for (int i = 0; i < N; ++i) {
>     if (people[i].age > 20)
>         printf("%d,%s,%d", people[i].age,
>                people[i].name,
>                people[i].country_code);
> }
> ```

### 3.3 Training

- **Input**: a prompt with the assembly, 128 lines on each side of the load.
- **Labels**: simulate every policy, record each load's AMAT (average memory access time).
  - **best policy** → selection, degree
  - **worst policy** → filter

> [!NOTE]
>
> **Q. Why bother?** *(slide question)*
>
> The prompt **leverages pre-trained code-comprehension knowledge in foundation models**.

### 3.4 Compile-Time Hints, Runtime Hardware

<img src="assets/lec19-pf-runtime.png" alt="Hint-routed prefetcher ensemble at runtime" style="zoom:45%;" />

The hints steer the prefetchers between the core and the caches.

- A load's hint sets 1) the **selection** at the mux, 2) the **filter** at the router, 3) the **degree**: how aggressively.

### 3.5 Instructions-per-Cycle Gains and Overhead

- Training: **95% all-match accuracy**, all 3 policy fields right.
- **+9.8%** on SPEC 2017: about a full generation's gain.
- Hinting: a small 0.5B model, as fast on 8 H20 GPUs as a 16-core compilation system.

  → **state-of-the-art instructions per cycle, negligible on-chip overhead**
- Insight: **offload hard online decision problems to offline LLM-generated hints**.
  - other **micro-architectural decisions** could follow:
    1. cache policy
    2. multi-core scheduling
    3. pipeline scheduling
    4. branch prediction
    5. value prediction
