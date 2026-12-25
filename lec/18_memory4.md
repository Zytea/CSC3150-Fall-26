# Lec 18: Page Replacement

## Exam Facts

- ==**Replacement policy**==: picks the ==**victim**==, the page to evict when no frame is free.
  - goal: keep each process's **working set** in memory
  - a wrong choice **costs a disk access**
- **Page-replacement algorithms**:
  - basic: 1) **FIFO**, 2) **RANDOM**, 3) **MIN**, 4) **LRU**
  - LRU approximations: 1) **clock** (second chance), 2) **Nth chance**
  - counting: 1) **LFU**, 2) **MFU**
  - ==**page buffering**==: a pool of free frames → no wait for a write back

| Basic | Evicts | ➕ | ➖ |
|---|---|---|---|
| ==**FIFO**== | the **oldest** page | fair: every page stays equally long | throws out **heavily used** pages<br>**Bélády's anomaly** |
| ==**RANDOM**== | a random page | simple HW: typical for **TLBs** | unpredictable: hard to make<br>real-time guarantees |
| ==**MIN**== (OPT) | the page that **won't be used<br>for the longest time** | **provably optimal** | needs the future |
| ==**LRU**== | the page **used farthest<br>in the past** | the past predicts the future well | an update on **every** reference |

- **Counting algorithms**: a **reference count** per page, 1 when loaded, +1 per reference.
  - ==**LFU**== (least frequently used) evicts the **smallest**: an actively used page has a large count
    - better than LRU: a busy page, then a scan of pages used once
    - worse than LRU: a page busy only in an old phase
  - ==**MFU**== (most frequently used) evicts the **largest**: the smallest is probably a page just brought in
  - both: costly, approximate MIN poorly → rare
- **LRU performs badly** on a working set of $N + 1$ pages with $N$ frames.
  - it evicts the page needed next → **every reference faults**
- ==**Bélády's anomaly**==: **more frames → more page faults**, possible with FIFO.
  - never with LRU and MIN, by the ==**stack property**==:

    $$
    \text{pages in memory with } X \text{ frames} \subseteq \text{pages with } X + 1 \text{ frames}
    $$

- **Exact LRU**:
  1. **stack**, a linked list: each use moves the page to the head → the LRU page sits at the tail
  2. **counter**: each use copies a clock into the page's entry → evict the smallest
  - both update on **every** reference: **many instructions for each HW access** → LRU is **approximated**
- **PTE bits** that help approximate LRU:
  - ==**use bit**== (A, accessed): **set by HW** on each reference, cleared by SW
    - set in the **TLB** on some HW → copied back to the PTE when the TLB entry is replaced
  - **dirty bit** (D): evicting the page costs a write back
- ==**Clock algorithm**==: physical pages in a **circle**, with a **single clock hand** that moves only on a page fault.
  - use 1 → used recently: **clear** it, advance
  - use 0 → the **victim**: **an** old page, not **the oldest**
    - after the load, the hand stays or moves past the new page, as the question states
  - all use bits set → one loop clears them → **FIFO**
  - the hand moves slowly → **few page faults**, or a page found quickly
  - the hand moves quickly → **lots of page faults** and/or lots of use bits set
- ==**Nth chance**==: the OS counts, per page, the sweeps without a use.
  - use 1 → clear the use bit **and** the counter
  - use 0 → increment the counter, **replace** once it reaches $N$
  - **large $\boldsymbol{N}$**: closer to LRU, really good at $N \approx 1\text{K}$
  - **small $\boldsymbol{N}$**: more efficient, a shorter search
  - a dirty page costs a **write back** → an extra chance:
    - clean pages: $N = 1$
    - dirty pages: $N = 2$, written back when the counter is 1
- **Emulated bits**: page faults replace the HW's, the bits are kept in SW.
  - **dirty** (Clock-Emulated-M): mark all pages **read-only** → a write **faults** → set dirty, writable
    - written back to disk → clear dirty, read-only again
  - **use** (Clock-Emulated-Use-and-M): mark all pages **invalid** → any access **faults** → set use
    - a read → read-only, to catch a later write
    - a write → set dirty, writable
    - the hand passes → clear use, invalid again
- **Allocation schemes**, $m$ frames, $n$ processes:
  - ==**fixed allocation**==:
    - **equal**: $\lfloor m/n \rfloor$ frames each, the leftover frames a free-frame pool
    - **proportional** to process size $s_i$:

      $$
      a_i = \frac{s_i}{S} \times m, \qquad S = \sum_{i=1}^{n} s_i
      $$

  - ==**priority allocation**==: proportional to priority instead of size
    - on a fault, take one of its own frames, or a lower-priority process's

| Allocation | The victim comes from | ➕ | ➖ |
|---|---|---|---|
| ==**Global**== | **all frames** | **throughput ↑** | a process's faults depend on the others |
| ==**Local**== | **its own** frames | **consistent** per process | can't use others' idle frames |

- ==**I/O interlock**==: a page under I/O is **locked** in memory, or the transfer would hit the frame's new page.
  - a **lock bit** per frame: a locked frame is never a victim
- ==**Buddy system**==: allocates kernel memory from a fixed-size, **physically contiguous** segment.
  - sizes are **powers of 2**: a request rounds up
  - a block splits into two halves, ==**buddies**==, down to the smallest fit
  - ➕
    - a freed block **coalesces** quickly with its free buddy
  - ➖
    - **internal fragmentation**: 33 KB takes 64 KB
- ==**Slab allocator**==: one cache per kernel data structure, of **slabs** (contiguous pages) filled with its objects.
  - ➕
    - no fragmentation: each object fills its slot exactly
    - fast: objects are created in advance and reused

## 1. Replacement Policies

> [!NOTE]
>
> **Q. What are the algorithms for page replacement?** *(review list)*
>
> - basic: 1) **FIFO**, 2) **RANDOM**, 3) **MIN**, 4) **LRU**
> - LRU approximations: 1) **clock** (second chance), 2) **Nth chance**
> - counting: 1) **LFU**, 2) **MFU**
> - **page buffering**: a pool of free frames → no wait for a write back

3 frames, after each reference:

```text
FIFO   A B C A B D A D B C B
1      A A A A A D D D D C C
2        B B B B B A A A A A
3          C C C C C C B B B
fault  * * *     * *   * *

MIN    A B C A B D A D B C B
1      A A A A A A A A A C C
2        B B B B B B B B B B
3          C C C D D D D D D
fault  * * *     *       *
```

- FIFO: **7 faults**
  - D evicts A, needed right away
- MIN: **5 faults**
  - D evicts C, referenced farthest in the future
- LRU: the same here, but not always.

### 1.1 Counting Algorithms

> [!NOTE]
>
> **Q. What are the counting algorithms?** *(review list)*
>
> A **reference count** per page, 1 when loaded, +1 per reference.
>
> - **LFU** (least frequently used) evicts the **smallest**: an actively used page has a large count
> - **MFU** (most frequently used) evicts the **largest**: the smallest is probably a page just brought in
>
> Both: costly, approximate MIN poorly → rare.

> [!NOTE]
>
> **Q. Discuss situations in which the least frequently used (LFU) page replacement algorithm generates fewer page faults than the least recently used (LRU) page-replacement algorithm.**
>
> **Also discuss under what circumstances the opposite holds.** *(past final)*
>
> **LFU fewer**: a busy page, then a scan of pages used once.
>
> - LRU evicts the busy page as least recent, LFU keeps it
> - A A A B C D A, 3 frames: **LRU 5**, **LFU 4**
>
> **LRU fewer**: a page busy only in an old phase.
>
> - LFU keeps it for its stale count, evicting pages in use
> - A A A A B C B C B C, 2 frames: **LRU 3**, **LFU 7**

## 2. When LRU Performs Badly

> [!NOTE]
>
> **Q. Is LRU guaranteed to perform well? When will LRU perform badly?** *(slide question)*
>
> ❌: a loop over 4 pages on 3 frames:
>
> ```text
> LRU    A B C D A B C D A B C D
> 1      A A A D D D C C C B B B
> 2        B B B A A A D D D C C
> 3          C C C B B B A A A D
> fault  * * * * * * * * * * * *
>
> MIN    A B C D A B C D A B C D
> 1      A A A A A A A A A B B B
> 2        B B B B B C C C C C C
> 3          C D D D D D D D D D
> fault  * * * *     *     *
> ```
>
> - a working set of $N + 1$ pages with $N$ frames: LRU evicts the page needed next → **every reference faults**
> - MIN: **6 faults**

## 3. Bélády's Anomaly

> [!NOTE]
>
> **Q. What is Belady’s Anomaly?** *(review list, review session)*
>
> **Bélády's anomaly**: **more frames → more page faults**, possible with FIFO.
>
> ```text
> 3 frames  A B C D A B E A B C D E
> 1         A A A D D D E E E E E E
> 2           B B B A A A A A C C C
> 3             C C C B B B B B D D
> fault     * * * * * * *     * *
>
> 4 frames  A B C D A B E A B C D E
> 1         A A A A A A E E E E D D
> 2           B B B B B B A A A A E
> 3             C C C C C C B B B B
> 4               D D D D D D C C C
> fault     * * * *     * * * * * *
> ```
>
> - **9 faults** with 3 frames, **10** with 4
> - after E, 3 frames hold A, B, E but 4 frames hold B, C, D, E → A misses with 4
>
> LRU and MIN never show it, by the **stack property**:
>
> $$
> \text{pages in memory with } X \text{ frames} \subseteq \text{pages with } X + 1 \text{ frames}
> $$
>
> - LRU's $X$ frames hold the $X$ most recently used pages

## 4. Approximating LRU

> [!NOTE]
>
> **Q. How to implement LRU? Problems with this scheme for paging?** *(slide question)*
>
> 1. **stack**, a linked list: each use moves the page to the head → the LRU page sits at the tail
>
>    ```text
>    Head → Page 6 → Page 7 → Page 1 → Page 2 ← Tail (LRU)
>    ```
>
> 2. **counter**: each use copies a clock into the page's entry → evict the smallest
>
> Both update on **every** reference: **many instructions for each HW access**.
>
> → in practice, LRU is **approximated**.

> [!NOTE]
>
> **Q. Which bits of a PTE entry can help us approximate LRU?** *(slide question)*
>
> - the **use bit** (A, accessed): **set by HW** on each reference, cleared by SW
> - the **dirty bit** (D): evicting the page costs a write back

### 4.1 Clock Algorithm

- It approximates LRU, itself an approximation of MIN.
  - a crude split of pages into **young** and **old**

<img src="assets/lec18-clock.png" alt="Clock: frames in a circle, one hand" style="zoom:40%;" />

The figure's frames, clockwise from the hand: page, use bit:

| Step | Hand | 1 | 2 | 3 | 4 | 5 |
|---|:-:|:-:|:-:|:-:|:-:|:-:|
| start | 1 | **A** 1 | **B** 1 | **C** 0 | **D** 1 | free |
| fault on E | 3 | **A** 0 | **B** 0 | **E** 1 | **D** 1 | free |
| access A | 3 | **A** 1 | **B** 0 | **E** 1 | **D** 1 | free |
| fault on F | 5 | **A** 1 | **B** 0 | **E** 0 | **D** 0 | **F** 1 |

Fault on E: the hand clears 1, 2, then evicts C, whose use bit is 0.

> Here the hand stays on the frame it fills → the next fault checks the new page first.

> [!NOTE]
>
> **Q. Assume a demand-paging system with 3 physical frames and the page reference string:**
>
> **A, B, C, A, D, B, A, E, B, A, C** *(2026 spring midterm)*
>
> **6.1 For the reference string above, compute the number of page faults under FIFO and LRU, and MIN respectively.**
>
> **Show the frame contents after each reference and answer the number of page faults.**
>
> ```text
> FIFO   A B C A D B A E B A C
> 1      A A A A D D D D B B B
> 2        B B B B B A A A A C
> 3          C C C C C E E E E
> fault  * * *   *   * * *   *
>
> LRU    A B C A D B A E B A C
> 1      A A A A A A A A A A A
> 2        B B B D D D E E E C
> 3          C C C B B B B B B
> fault  * * *   * *   *     *
>
> MIN    A B C A D B A E B A C
> 1      A A A A A A A A A A C
> 2        B B B B B B B B B B
> 3          C C D D D E E E E
> fault  * * *   *     *     *
> ```
>
> - LRU at D: last uses A 4, B 2, C 3 → evict B
> - MIN at the last C: none is used again → any victim
>
> Faults: **FIFO 8**, **LRU 7**, **MIN 6**.
>
> **6.2 Apply the Clock replacement algorithm to the same reference string.**
>
> **Assume the following Clock-algorithm conventions:**
>
> - **There are 3 physical frames, arranged in a circle.**
> - **Each frame has a reference bit (R bit).**
> - **When a page is referenced and is already in memory, its R bit is set to 1.**
> - **On a page fault, the clock hand examines frames starting from its current position:**
>   - **if the current frame has $\boldsymbol{R = 1}$, set it to 0 and advance the hand to the next frame;**
>   - **if the current frame has $\boldsymbol{R = 0}$, replace that page with the new page.**
> - **After a new page is loaded, its R bit is set to 1, and the clock hand advances to the next frame.**
> - **Initially, all frames are empty, and the clock hand starts at frame 0.**
> - **Count one hand movement each time the clock hand advances by one frame.**
> - **A full cycle means the clock hand makes one complete revolution over all 3 frames.**
>
> **Please fill in the table below and answer questions afterwards:**
>
> Frames 0–2: page, R bit:
>
> | Ref | Fault | 0 | 1 | 2 | Hand | Moves |
> |:-:|:-:|:-:|:-:|:-:|:-:|:-:|
> | A | ✅ | **A** 1 | | | 1 | 1 |
> | B | ✅ | **A** 1 | **B** 1 | | 2 | 2 |
> | C | ✅ | **A** 1 | **B** 1 | **C** 1 | 0 | 3 |
> | A | ❌ | **A** 1 | **B** 1 | **C** 1 | 0 | 3 |
> | D | ✅ | **D** 1 | **B** 0 | **C** 0 | 1 | 7 |
> | B | ❌ | **D** 1 | **B** 1 | **C** 0 | 1 | 7 |
> | A | ✅ | **D** 1 | **B** 0 | **A** 1 | 0 | 9 |
> | E | ✅ | **D** 0 | **E** 1 | **A** 1 | 2 | 11 |
> | B | ✅ | **B** 1 | **E** 1 | **A** 0 | 1 | 13 |
> | A | ❌ | **B** 1 | **E** 1 | **A** 1 | 1 | 13 |
> | C | ✅ | **B** 0 | **C** 1 | **A** 0 | 2 | 17 |
>
> D: the hand clears 0, 1, 2, then replaces A at 0.
>
> **The total page fault number is:** ==8==
>
> **The number of total full cycles that the clock hand has traversed:** ==5==
>
> $$
> \left\lfloor \frac{17 \text{ moves}}{3 \text{ frames}} \right\rfloor = 5
> $$

> [!NOTE]
>
> **Q. (a) Will always find a page or loop forever?** *(slide question)*
>
> Always finds one: all use bits set → one loop clears them → **FIFO**.
>
> **(b) What if hand moving slowly? Good sign or bad sign?**
>
> Good: **few page faults**, or a page found quickly.
>
> **(c) What if hand is moving quickly?**
>
> **Lots of page faults** and/or lots of use bits set.

> [!NOTE]
>
> **Q. Consider the need to access the following addresses in order and there are 5 cache lines in the cache:**
>
> **0x1A2B, 0x3C4D, 0x1A2B, 0x5E6F, 0x7A8B, 0x9A8B, 0x7A9F, 0x7A8B, 0x7CAB, 0x1A2B, 0x3C4D** *(CSCI3150 tutorial, assignment 3)*
>
> A–G = the addresses in order of first use, rows = cache lines 0–4 after each access.
>
> A miss fills an empty line first, else replaces the line the policy picks.
>
> **LFU**
>
> Victim: the smallest count, the first such line on a tie.
>
> Count after each access:
>
> ```text
> LFU    A  B  A  C  D  E  F  D  G  A  B
> 0      A1 A1 A2 A2 A2 A2 A2 A2 A2 A3 A3
> 1         B1 B1 B1 B1 B1 F1 F1 G1 G1 B1
> 2               C1 C1 C1 C1 C1 C1 C1 C1
> 3                  D1 D1 D1 D2 D2 D2 D2
> 4                     E1 E1 E1 E1 E1 E1
> miss   *  *     *  *  *  *     *     *
> ```
>
> **8 misses**
>
> **LRU**
>
> ```text
> LRU    A  B  A  C  D  E  F  D  G  A  B
> 0      A  A  A  A  A  A  A  A  G  G  G
> 1         B  B  B  B  B  F  F  F  F  F
> 2               C  C  C  C  C  C  A  A
> 3                  D  D  D  D  D  D  D
> 4                     E  E  E  E  E  B
> miss   *  *     *  *  *  *     *  *  *
> ```
>
> Victims, last use of each line:
>
> - F: A 3, B 2, C 4, D 5, E 6 → B
> - G: A 3, F 7, C 4, D 8, E 6 → A, needed next
> - A: G 9, F 7, C 4, D 8, E 6 → C
> - B: G 9, F 7, A 10, D 8, E 6 → E
>
> **9 misses**: LFU keeps A for its count 2.
>
> **CLOCK**
>
> - a hit: use 1, the hand stays
> - the new line: use 1, the hand moves to the next line
>
> Use bit after each access, hand = the line it checks next:
>
> ```text
> Clock  A  B  A  C  D  E  F  D  G  A  B
> 0      A1 A1 A1 A1 A1 A1 F1 F1 F1 F1 F1
> 1         B1 B1 B1 B1 B1 B0 B0 G1 G1 G1
> 2               C1 C1 C1 C0 C0 C0 A1 A1
> 3                  D1 D1 D0 D1 D1 D1 D0
> 4                     E1 E0 E0 E0 E0 B1
> hand   1  2  2  3  4  0  1  1  2  3  0
> miss   *  *     *  *  *  *     *  *  *
> ```
>
> - F: the hand clears lines 0–4, wraps, replaces A
> - **9 misses**

### 4.2 Nth Chance

> [!NOTE]
>
> **Q. (a) How do we pick $\boldsymbol{N}$?** *(slide question)*
>
> - **large $\boldsymbol{N}$**: closer to LRU, really good at $N \approx 1\text{K}$
> - **small $\boldsymbol{N}$**: more efficient, a shorter search
>
> **(b) What about “modified” (or “dirty”) pages?**
>
> A dirty page costs a **write back** → an extra chance:
>
> - clean pages: $N = 1$
> - dirty pages: $N = 2$, written back when the counter is 1

### 4.3 Emulating the Bits

> [!NOTE]
>
> **Q. (a) Do we really need hardware-supported “modified” (“dirty”) bit?** *(slide question)*
>
> ❌: emulated by page faults (**Clock-Emulated-M**), the bit is kept in SW:
>
> - mark all pages **read-only** ($W = 0$) → a write **faults** → set dirty, writable
>   - a SW table tells which pages may be written
> - written back to disk → clear dirty, read-only again
>
> **(b) Do we really need a hardware-supported “use” bit?**
>
> ❌: emulated the same way (**Clock-Emulated-Use-and-M**):
>
> - mark all pages **invalid** ($V = 0$) → any access **faults** → set use
>   - a read → read-only, to catch a later write
>   - a write → set dirty, writable
> - the hand passes → clear use, invalid again

## 5. Frame Allocation

> [!NOTE]
>
> **Q. What are the allocation schemes?** *(review list)*
>
> - **Fixed allocation**, $m$ frames, $n$ processes:
>   - **equal**: $\lfloor m/n \rfloor$ frames each, the leftover frames a free-frame pool
>   - **proportional** to process size $s_i$:
>
>     $$
>     a_i = \frac{s_i}{S} \times m, \qquad S = \sum_{i=1}^{n} s_i
>     $$
>
> - **Priority allocation**: proportional to priority instead of size
>   - on a fault, take one of its own frames, or a lower-priority process's

> [!NOTE]
>
> **Q. What are the difference between global and local allocation?** *(review list)*
>
> | Allocation | The victim comes from | ➕ | ➖ |
> |---|---|---|---|
> | **Global** | **all frames** | **throughput ↑** | a process's faults depend on the others |
> | **Local** | **its own** frames | **consistent** per process | can't use others' idle frames |

> [!NOTE]
>
> **Q. What is I/O Interlock?** *(review list)*
>
> A page under I/O is **locked** in memory, or the transfer would hit the frame's new page.
>
> - a **lock bit** per frame: a locked frame is never a victim

## 6. Kernel Memory Allocation

- Kernel memory comes from its own free-memory pool: its structures vary in size, and some must be **physically contiguous**.

> [!NOTE]
>
> **Q. What is buddy system?** *(review list)*
>
> Allocates kernel memory from a fixed-size, **physically contiguous** segment.
>
> - sizes are **powers of 2**: a request rounds up
> - a block splits into two halves, **buddies**, down to the smallest fit
>
>   > 21 KB from 256 KB: 256 → 128 → 64 → 32 KB
>
> - ➕
>   - a freed block **coalesces** quickly with its free buddy
> - ➖
>   - **internal fragmentation**: 33 KB takes 64 KB
