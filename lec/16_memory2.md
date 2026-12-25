# Lec 16: Multi-Level Page Tables and Caching

## Exam Facts

- A page table maps the virtual page # (==**VPN**==) to the physical page # (==**PPN**==, or page frame number, **PFN**).
- **Single-level page table**, one PTE per virtual page:
  - ➕
    - simple memory allocation
    - easy to share
  - ➖
    - **space**: a **sparse address space** needs a PTE for **every** virtual page, used or not
    - **time**: every reference costs an extra memory access for the PTE → cache the translations: the **TLB**
- ==**Multi-level paging**==: the VPN splits into one index per level → a **tree** of tables.
  - each entry points to the next level's table, the last level's to the page
  - ➕
    - an invalid upper entry covers a **whole unused region** → table size ~ the pages in use
    - lower tables **can reside on disk** when not in use
    - **sharing** a region: root entries of two processes point to one 2nd-level table
  - ➖
    - **one lookup per level** on every reference → need caching
    - **one pointer per page**
    - each table must be **contiguous** in memory
  - ==**"Magic" 10b-10b-12b**==: $2^{10}$ PTEs $\times$ 4 B = 4 KB, so every table fills exactly **one page**

    → the OS can **page out parts of the page table**
- **Levels and index bits**:

  $$
  \begin{aligned}
  \text{PTEs per table} &= \frac{\text{page size}}{\text{PTE size}}\\
  \text{index bits per level} &= \log_2(\text{PTEs per table})\\
  \text{levels} &= \left\lceil \frac{\text{VPN bits}}{\text{index bits per level}} \right\rceil
  \end{aligned}
  $$

  - index bits don't divide the VPN bits → the **top level** takes the short index: one partly empty table

| RISC-V | Virtual address | PTE | Levels |
|---|---|:-:|:-:|
| Sv32 | 10 + 10 + 12 | 4 B | 2 |
| Sv39 | 9 + 9 + 9 + 12 | 8 B | 3 |
| Sv48 | 9 + 9 + 9 + 9 + 12 | 8 B | 4 |

- **Translation trace**, one load or store:
  1. split the VA by the field widths: 1 hex digit = 4 bits
  2. per level, read the entry, in the byte order the question states:

     $$
     \text{entry address} = \text{table base} + \text{index} \times \text{entry size}
     $$

     - table base: PageTablePtr or the segment's base, then the entry above's $\text{PPN} \times \text{page size}$
  3. check the entry, else the error: valid, the segment's limit, W on a store, U in user mode
     - Sv39: W and U at the leaf only
  4. physical address = PPN, offset: load or store the byte there
- ==**PTE**==: the PPN + permission bits.

| Bit | Meaning |
|---|---|
| **V** | **valid**, checked first |
| R, **W**, X | readable, **writable**, executable<br>all 0 → points to the next-level table |
| U | accessible in user mode |
| G | global: in every address space (the kernel) |
| **A**, **D** | **accessed**, **dirty** (written) since the OS last cleared it |

- **How the OS uses the PTE**: V = 0 → a reference **page-faults**, and the OS handler decides.
  - the region is invalid, or the page is **elsewhere**, on disk: the other bits can hold its disk location
  1. ==**demand paging**==: only active pages in memory, the rest **invalid**, on disk
  2. ==**copy-on-write**==: `fork` copies the page tables and marks the PTEs in both **read-only**
     - a write faults and copies the page
  3. ==**zero fill on demand**==: new data pages **invalid**, the first use gets a zeroed page
     - a new page must carry **no information**
- ==**Paged segmentation**==: a **segment table** on top, a **page table** per segment.
  - **segmentation**: logical units → per-segment protection and sharing, sparse address spaces
  - **paging** inside each segment: no external fragmentation, easy allocation
  - sharing a complete segment: both processes' segment entries hold the **same page-table base**
  - the segment #: the top bits of the address, or from the **instruction** (x86)
- ==**Inverted page table**==: one entry per **physical page**, naming the process and VPN stored there.
  - **one table for the whole system**, a **hash table** (PID, VPN) → PPN
  - ➕
    - table size ~ physical memory, independent of the virtual address space
  - ➖
    - **hash chains** are complex to manage, often in HW
    - **collisions** cost more accesses
    - poor cache locality of the table
    - **sharing** is hard: one entry per frame maps only one virtual address
- ==**Forward page tables**== (single-, multi-level, segmented): **at least as large as the allocated virtual memory**.
- **Memory accesses per reference**, no TLB or cache:

| Scheme | Accesses | Table size ~ | External fragmentation |
|---|:-:|---|:-:|
| B&B, simple segmentation | **1** | segments, in the CPU | ✅ |
| Single-level paging | **2** | virtual address space | ❌ |
| Multi-level paging,<br>paged segmentation | $\boldsymbol{k + 1}$,<br>$k$ levels | virtual pages in use | ❌ |
| Inverted page table | **2**,<br>more on collisions | physical pages | ❌ |

- **Context switch**, what is saved/restored:
  - single-level: **PageTablePtr and PageTableSize** (pointer and limit)
  - multi-level: **only PageTablePtr** (`satp`)
  - paged segmentation: the top-level **segment registers**, or the pointer to the top-level table
- **Protection**: **translation** per process + **dual mode**.
  - a process **can't alter its own page table**: it could then reach all physical memory
  - only kernel mode changes `satp` and writes the page tables
- ==**MMU**==: translates on **every** instruction fetch, **every** load, **every** store.
  1. the core sends a virtual address
  2. per level, read the PTE through the caches and check it: invalid → a **page fault**
  3. merge the PPN and offset, access through the caches: DRAM only on a miss
  4. a load's data returns to the core
- ==**Caching**==: copy data in use from slower storage into faster storage, temporarily.
  - works because of ==**locality**==:
    - ==**temporal**==: a recently accessed item is accessed again soon → keep it **close to the processor**
    - ==**spatial**==: items near it are accessed soon → move **contiguous blocks** up
- ==**AMAT**== (average memory access time):

  $$
  \begin{aligned}
  \text{AMAT} &= \text{hit rate} \times \text{hit time} + \text{miss rate} \times \text{miss time}\\
  &= \text{hit time} + \text{miss rate} \times \text{miss penalty}\\
  \text{miss penalty}_{L1} &= \text{hit time}_{L2} + \text{miss rate}_{L2} \times \text{miss penalty}_{L2}
  \end{aligned}
  $$

- ==**Cache block**== (block): the minimum unit of caching.
- **Cache address** = tag | index | offset, $N$ ways:
  - **index** selects the **set** of candidates
  - **tag** identifies the copy: no candidate matches → **miss**
  - **offset** picks the byte

  $$
  \begin{aligned}
  \text{offset bits} &= \log_2(\text{block size})\\
  \text{index bits} &= \log_2 \frac{\text{cache size}}{\text{block size} \times N}\\
  \text{tag bits} &= \text{address bits} - \text{index bits} - \text{offset bits}
  \end{aligned}
  $$

| Organization | A block can go | Hit |
|---|---|---|
| ==**Direct mapped**== | one place: block # mod number of sets | 1 tag compared → **fastest** |
| ==**$\boldsymbol{N}$-way set associative**== | $N$ places, in set block # mod number of sets | $N$ tags compared in parallel, the match drives a mux |
| ==**Fully associative**== | anywhere, no index | all tags compared in parallel |

- **Replacement** on a miss: the only candidate if direct mapped, else random or ==**LRU**== (least recently used).
- **Writes**:

| | A write goes to | ➕ | ➖ |
|---|---|---|---|
| ==**Write through**== | the cache **and** memory | read misses never write | the CPU waits on writes, unless buffered |
| ==**Write back**== | the cache only<br>memory on replacement | repeated writes not sent to DRAM<br>the CPU doesn't wait on writes | more complex<br>a read miss may first write back a dirty block |

- **Misses** and their fix:

| Miss | Cause | Fix |
|---|---|---|
| ==**Compulsory**== (cold start, migration) | first access to a block | prefetch |
| ==**Capacity**== | the cache can't hold all blocks in use | bigger cache |
| ==**Conflict**== (collision) | several blocks map to one cache location | bigger cache, more associativity |
| ==**Coherence**== (invalidation) | another processor or I/O updates memory | none |

- **Less associativity** can also mean fewer misses: a loop over $n + 1$ blocks in an $n$-block cache.
  - fully associative, LRU: **every** access misses
  - direct mapped: only blocks 0 and $n$ share a place → **2 misses per loop**

## 1. Page Table Discussion

> [!NOTE]
>
> **Q. (a) What needs to be switched on a context switch?** *(slide question)*
>
> **PageTablePtr and PageTableSize** (pointer and limit).
>
> **(b) What provides protection here?**
>
> **Translation** per process + **dual mode**: a process **can't alter its own page table**.

- A **sparse address space**: UNIX code at 0, the stack at $2^{31} - 1$, with 1K pages → **2 million PTEs**, most unused.

## 2. Two-Level Page Table

<img src="assets/lec16-two-level.png" alt="Two-level page table" style="zoom:40%;" />

Translation with two levels:

1. the P1 index selects a root entry: the 2nd-level table's address
2. the P2 index selects that table's entry: the PPN

- x86 names the root table the ==**page directory**== (PD).

> [!NOTE]
>
> **Q. (a) Explain the idea of multi-level paging.** *(2026 spring midterm)*
>
> **Multi-level paging**: the VPN splits into one index per level → a **tree** of tables.
>
> - each entry points to the next level's table, the last level's to the page
>
> **(b) Why is it preferable to storing one large flat page table for a large sparse virtual address space?**
>
> - a flat table needs a PTE for **every** virtual page, used or not
> - an invalid upper entry covers a **whole unused region** → table size ~ the pages in use
> - lower tables **can reside on disk** when not in use

> [!NOTE]
>
> **Q. Suppose a machine uses the word addressing (A physical address uniquely identify one word in the memory) and two-level paging.**
>
> **The word length of the machine is 32 bits. The page size is 32 bytes, the page directory has 4 entries, and the page table (PT) has 8 entries.** *(CSCI3150 tutorial)*
>
> **a) What is the size of the virtual address space? How many bits does a virtual address have? How many bits should be reserved for the page directory index, page table index and the offset respectively?**
>
> - offset: $\frac{32}{4} = 8$ words per page → **3 bits**
> - page directory index **2 bits**, page table index **3 bits**
> - virtual address: **8 bits** → $2^8$ = **256 words** (1 KB)
>
> **b) For virtual address space defined by the two level page table as shown in Figure1, given the following virtual addresses: 22, 68, 150, 245. Which of the above addresses would be mapped? If the virtual address is mapped, what is its corresponding physical address?**
>
> **Figure 1**, valid entries, index → PFN:
>
> - **Page Directory**: 0 → 10, 2 → 11
> - **PT@PFN=10**: 0 → 5, 2 → 6, 3 → 2, 7 → 3
> - **PT@PFN=11**: 2 → 4, 6 → 0, 7 → 8
>
> | VA | PD, PT, offset → physical |
> |:-:|---|
> | 22 | 00, 010, 110: PD[0] = 10, PT@10[2] = 6 → $6 \times 8 + 6 = 54$ |
> | 68 | 01, 000, 100: PD[1] invalid → not mapped |
> | 150 | 10, 010, 110: PD[2] = 11, PT@11[2] = 4 → $4 \times 8 + 6 = 38$ |
> | 245 | 11, 110, 101: PD[3] invalid → not mapped |

> [!NOTE]
>
> **Q. (a) A certain computer has a 32-bit virtual address space, and the page size is 1024 bytes. Each page table entry is 4 bytes long.**
>
> **Since each page table must fit within a page, multi-level page tables are needed. Then:** *(CSCI3150 assignment 3)*
>
> - offset: $1024 = 2^{10}$ B → 10 bits
> - $\frac{1024}{4} = 256$ PTEs per table → 8 index bits per level
> - VPN: $32 - 10 = 22$ bits
>
> **1. How many levels of page tables are required?** ==3== **levels.**
>
> $$
> \left\lceil \frac{22}{8} \right\rceil = 3
> $$
>
> **2. When mapping addresses, how many parts is needed to divide logical address, and how many bits are in each part?**
>
> ==4== **parts.**
>
> - **Part 1 with** ==6== **bits. (if any)**
> - **Part 2 with** ==8== **bits. (if any)**
> - **Part 3 with** ==8== **bits. (if any)**
> - **Part 4 with** ==10== **bits. (if any)**
> - **Part 5 with** ==–== **bits. (if any)**
> - **Part 6 with** ==–== **bits. (if any)**
>
> **(Note that when dividing up the logical address, although there can be many possible solutions, they differ in the utilization of page directory/table entries, since a partially utilized page cannot be addressed/used to save other data.**
>
> **For this reason, the best solution should minimize the total number of entries that cannot be addressed in all levels of the page table, i.e. the overall memory wastage.)**
>
> 3 indices + the offset: $22 = 6 + 8 + 8$, the **top level** takes the short 6-bit index.
>
> - top level: **one** table → $256 - 64 = 192$ entries unused once
> - 6 bits lower down: **every** table at that level leaves 192 entries unused
>
> **(b) In a system where the main memory is byte-addressable and uses paging, the physical page frame size is 8 bytes. Each page table entry occupies 2 bytes. Process P has a logical address space of 64 bytes.**
>
> **The PCB of process P stores the physical page frame number of the outermost page table, which is 8.**
>
> **The diagram below shows the physical page frame numbers where each level of page tables for process P is stored (other contents of the page table entries are omitted). Please answer:**
>
> The diagram, the page frame numbers stored in each page frame, from index 0:
>
> - **page frame 8**: 21, 32
> - **page frame 21**: 12, 4, 10, 9
> - **page frame 32**: 30, 17, 34, 15
>
> Address split:
>
> - offset: $8 = 2^3$ B → 3 bits
> - $\frac{8}{2} = 4$ PTEs per frame → 2 index bits per level
> - VPN: $\log_2 64 - 3 = 3$ bits $= 1 + 2$: the outermost table, frame 8, holds $2^1 = 2$ entries
>
> **1. Into how many levels is process P’s page table divided?** ==2== **levels.**
>
> $$
> \left\lceil \frac{3}{2} \right\rceil = 2
> $$
>
> **2. Calculate the physical address corresponding to logical address 20 generated during the execution of process P.**
>
> **Address:** ==84==
>
> | VA | outer, inner, offset → physical |
> |:-:|---|
> | 20 | 0, 10, 100: frame 8[0] = 21, frame 21[2] = 10 → $10 \times 8 + 4 = 84$ |

## 3. Page Table Entries

- RISC-V Sv39 PTE, 64 bits: the **PPN** (bits 53–10), RSW for the OS (9–8), **permission bits** (7–0).

> The slide's x86: P = V, CR3 = `satp`, PS (4 MB page) = a leaf in a higher level, PWT and PCD (cache control): no Sv39 bit.

> [!NOTE]
>
> **Q. How do we use the PTE?** *(slide question)*
>
> V = 0 → a reference **page-faults**, and the OS handler decides:
>
> 1. **demand paging**: only active pages in memory, the rest **invalid**, on disk
> 2. **copy-on-write**: `fork` copies the page tables and marks the PTEs in both **read-only**
>    - a write faults and copies the page
> 3. **zero fill on demand**: new data pages **invalid**, the first use gets a zeroed page
>    - a new page must carry **no information**

## 4. Segments + Pages

Translation with a page table per segment:

1. segment entry = table[seg #]: N → access error
2. $\text{page}\ \# \ge \text{limit}$ (the page table's length) → access error
3. PTE = page table[page #]: invalid or no permission → access error
4. physical address = PPN, offset

<img src="assets/lec16-paged-segmentation.png" alt="Paged segmentation: Seg # selects a segment entry, its limit checks the page #, its page table gives the PPN and permissions" style="zoom:40%;" />

Seg # 2 → Base2, Limit2 → page #2 (V, R, W) → (PPN, offset).

- Lowest level paged → memory still allocated with a **bitmap**, higher levels often segmented.

> [!NOTE]
>
> **Q. What must be saved/restored on context switch?** *(slide question)*
>
> The top-level **segment registers**, or the pointer to the top-level table.

> [!NOTE]
>
> **Q. Can the segmentation and paging mechanisms cooperate with each other? Please give your reasons.** *(past final)*
>
> ✅: **paged segmentation**, a segment table on top, a page table per segment.
>
> - **segmentation**: logical units → per-segment protection and sharing, sparse address spaces
> - **paging** inside each segment: no external fragmentation, easy allocation

> [!NOTE]
>
> **Q. 6a. In class, we discussed the “magic” address format for a multi-level page table on a 32-bit machine, namely one that divided the address as follows:**
>
> **Virtual Page # (10 bits) │ Virtual Page # (10 bits) │ Offset (12 bits)**
>
> **You can assume that Page Table Entries (PTEs) are 32-bits in size in the following format:**
>
> **Physical Page # (20 bits) │ OS Defined (3 bits) │ 0 │ Large Page │ Dirty │ Accessed │ Nocache │ Write Through │ User │ Writeable │ Valid**
>
> **What is particularly “magic” about this configuration? Make sure that your answer explains why this configuration is helpful for an operating system attempting to deal with limited physical memory.** *(Berkeley CS162 Sp24 MT2)*
>
> $$
> 2^{10} \text{ PTEs} \times 4 \text{ B} = 4 \text{ KB} = \text{one page}
> $$
>
> Every table fills exactly **one page**.
>
> → the OS can **page out parts of the page table**
>
> **6b. Suppose you were interested in supporting more than 4GB (i.e $\boldsymbol{2^{32}}$ bytes) of physical memory, while still supporting a 32-bit virtual address space.**
>
> **Further, suppose that you wanted to stick with 4-byte PTEs with the same hardware-defined page control and status bits as defined above. What is the maximum amount of physical memory you could easily support? Explain.**
>
> - the 8 HW-defined bits stay
> - the 3 OS-defined bits and the 0 → 4 more PPN bits: 24
>
> $$
> 2^{24} \times 2^{12} \text{ B} = 2^{36} \text{ B} = \textbf{64 GB}
> $$
>
> **6d. Consider a multi-level memory management scheme using the following format for virtual addresses, including 2 bits worth of segment ID and an 8-bit virtual page number:**
>
> **Virtual seg # (2 bits) │ Virtual Page # (8 bits) │ Offset (8 bits)**
>
> **Virtual addresses are translated into 16-bit physical addresses of the following form:**
>
> **Physical Page # (8 bits) │ Offset (8 bits)**
>
> **Page table entries (PTE) are 16 bits in the following format, stored in big-endian form in memory (i.e. the MSB is first byte in memory):**
>
> **Physical Page # (8 bits) │ Kernel │ Nocache │ 0 │ 0 │ Dirty │ Use │ Writeable │ Valid**
>
> **How big is a page in the above scheme? Explain.**
>
> 8-bit offset → $2^8$ = **256 bytes**.
>
> **6e. In the above scheme, the top two bits of the address are used to select a segment. If we were using an x86 processor, instead, where would the segment identifier come from?**
>
> From the **instruction**, which selects a segment register.
>
> **6f. Using the scheme from (6d) and the Segment Table and Physical Memory table, state what will happen with the following loads and stores.**
>
> **Addresses below are virtual, while base addresses in the segment table are physical.**
>
> **The return value for a load is an 8-bit data value or an error, while the return value for a store is either “ok” or an error. If there is an error, say which error.**
>
> **Possibilities are: “bad segment” (invalid segment), “segment overflow” (address outside segment), or “access violation” (page invalid/attempt to write a read only page). A few answers are given:**
>
> - **Load [0x30115] → 0x3115, 0x57**
> - **Store [0x10345] → 0x3145, Access violation**
>
> | Seg # | Page Table Base | Max Pages in Segment | Segment State |
> |:-:|:-:|:-:|:-:|
> | 0 | 0x2030 | 0x20 | Valid |
> | 1 | 0x1020 | 0x10 | Valid |
> | 2 | 0xF040 | 0x40 | Invalid |
> | 3 | 0x4000 | 0x20 | Valid |
>
> ```text
> Address  +0 +1 +2 +3 +4 +5 +6 +7
> 0x2050   10 00 31 01 F0 03 F0 01
> 0x4008   34 01 35 07 43 38 32 79
> 0x4020   23 03 20 03 E0 01 E1 08
> 0xE000   AA 55 AA 55 AA 55 AA 55
> 0xF010   11 22 33 44 55 66 77 88
> ```
>
> Physical memory, 8-byte groups read.
>
> - PTE at $\text{base} + 2 \times \text{page}\ \#$: the PPN byte, then the flags
> - flags 0x01 = V only, 0x07 = V, W, Use
>
> | Instruction | Seg, page, offset → PTE | Physical Address | Result |
> |---|---|---|---|
> | Store [0x30557] | 3, 05, 57 → 0x400A: 35 07 | 0x3557 | **ok** |
> | Test&Set [0x11213] | 1, 12, 13: $\text{page 0x12} \ge \text{0x10}$ | N/A | **segment overflow** |
> | Load [0x31202] | 3, 12, 02 → 0x4024: E0 01 | 0xE002 | **0xAA** |
> | Store [0x31231] | 3, 12, 31 → 0x4024: E0 01 | 0xE031 | **access violation** |
> | Load [0x01315] | 0, 13, 15 → 0x2056: F0 01 | 0xF015 | **0x66** |

## 5. Many Levels: RISC-V Sv39

- 64-bit spaces take **more levels**: Sv39 has 3, Sv48 has 4.
  - every table still fills one 4 KB page: 512 PTEs of 8 B

```c
a = satp.PPN * 4096;               // root table
for (i = 2; i >= 0; i--) {
    // VPN[i]: 9 bits, above the 12-bit offset
    vpn = (va >> (12 + 9 * i)) & 0x1FF;
    pte = mem[a + vpn * 8];
    if (!pte.V) page_fault();
    if (pte.R || pte.X) break;     // leaf
    if (i == 0) page_fault();      // no leaf
    a = pte.PPN * 4096;            // next-level table
}
// leaf at i > 0: a superpage, VPN[i-1:0] join the offset
pa = pte.PPN * 4096 + offset;      // 4 KB leaf, if permitted
```

## 6. Hashed and Inverted Page Tables

- ==**Hashed page table**==, common above 32-bit addresses: the VPN hashes into a table of chains.
  - an element: 1) the VPN, 2) its PPN, 3) the next element
  - search the chain for the VPN → its PPN
  - ==**clustered page table**== (64-bit): an element maps several pages, e.g. 16 → sparse address spaces
- **Inverted page tables** suit 64-bit spaces, where physical memory is much smaller: **PowerPC, UltraSPARC, IA64**.

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Sp24 MT2, Sp26 MT2)*
>
> **The size of an inverted page table grows with the size of the virtual address space that it is supporting.** ❌: table size ~ physical memory.
>
> **In general, on systems that support inverted page tables, the size of the table is proportional to the amount of DRAM in the system.** ✅: one entry per **physical page**.

> [!NOTE]
>
> **Q. Assume we make a single memory access on a processor which has no caches and no TLB. All else being equal, which of the following are true? (choose all that apply):**
>
> **A: Base-and-bound (with translation) will, on average, be faster than a single-level page table.**
>
> B: An inverted page table will, on average, be faster than a single-level page table.
>
> **C: A single-level page table will, on average, be faster than a multi-level page table.**
>
> D: A multi-level page table will, on average, be faster than an inverted page table.
>
> E: None of the above *(Berkeley CS162 Sp24 MT2)*
>
> - A ✅: **1** access against **2**
> - B ❌: **2**, more on collisions, against **2**
> - C ✅: **2** accesses against $\boldsymbol{k + 1}$
> - D ❌: $\boldsymbol{k + 1}$, at least 3, against **2**, more on collisions

## 7. Translation in Hardware

```text
core ◄─1, 4─► MMU, satp ◄─2, 3─► caches ◄─2, 3─► memory
```

> [!NOTE]
>
> **Q. What does the MMU need to do to translate an address?** *(slide question)*
>
> On **every** instruction fetch, **every** load, **every** store:
>
> 1. the core sends a virtual address
> 2. per level, read the PTE through the caches and check it: invalid → a **page fault**
> 3. merge the PPN and offset, access through the caches: DRAM only on a miss
> 4. a load's data returns to the core

> [!NOTE]
>
> **Q. Consider the x86 multi-level memory management scheme for 32-bit mode. The top-level of the translation table is called a “page directory” (PD) and the second level is a “page table” (PT). Virtual addresses are formatted as:**
>
> **Directory (10 bits) │ Page Table (10 bits) │ Offset (12 bits)**
>
> **Virtual addresses are translated into physical addresses of the following form:**
>
> **Physical Page # (20 bits) │ Offset (12 bits)**
>
> **The table-entries at the top level (Page Directory Entries or PDEs) and second level (Page Table Entries or PTEs) are formatted identically. They are 32-bits, stored in big-endian form in memory (i.e. the MSB is first byte in memory), interpreted as follows:**
>
> **Physical Page # (20 bits) │ OS Defined (3 bits) │ 0 │ 0 │ Dirty │ Accessed │ Nocache │ Write Through │ User │ Writeable │ Valid**
>
> **Here, “Valid” means that a translation is valid, “Writeable” means that the page is writeable, “User” means that the page is accessible by the User (rather than only by the Kernel).** *(Berkeley CS162 Sp26 MT2)*
>
> **5a. Draw a picture to illustrate the process of walking a page in the x86 translation table. Make sure to include the CR3 register, at least one page directory and at least one page table, involved in translating a particular address. (i.e. Show where the information in the physical address comes from).**
>
> ```text
> VA   │ Dir (10) │ Table (10) │ Offset (12) │
> CR3 ──► PD ──[Dir]──► PDE: V, U, W ok ──► PT
> PT ────[Table]──────► PTE: V, U, W ok ──► page's PPN
> PA   │ PPN (20), from the PTE │ Offset (12) │ from the VA
> ```
>
> **5b. What is the total size of the translation table (in bytes) that maps two pages at the top of the virtual address space and two pages at the bottom of the virtual address space? Explain. We want the size of the complete data structure that maps virtual addresses to physical addresses.**
>
> Each PT maps $2^{10}$ pages: one PT at each end, plus the PD:
>
> $$
> 3 \times 4096 = \textbf{12,288 bytes}
> $$
>
> **5c. What is the maximum number of DRAM accesses that might be involved in accessing data using a virtual address in the x86 32-bit mode? What mechanisms would be involved in reducing the access time of a virtual address to a single first-level cache access time? Explain.**
>
> - **3**: the PDE, the PTE, then the data
> - a **TLB hit** skips the walk
>   - the TLB lookup **overlaps the first-level cache lookup** → adds no time
> - a **first-level cache hit** skips DRAM for the data
>
> → TLB hit + first-level cache hit: a single first-level cache access time
>
> **5d. Assuming the memory translation scheme given above (5a). Suppose that the base table pointer for the current user level process (i.e. in CR3) points at `0x00200000`. Using the memory contents shown, predict results for the following instructions.**
>
> **Addresses in braces “[]” are virtual and are in hexadecimal. The return value for a load is an 8-bit data value or an error, while the return value for a store is either “ok” or an error.**
>
> **Possible errors are: invalid, read-only, kernel-only. (Hint: Don’t forget that hexadecimal digits contain 4 bits!) We have given you 3 results to start with:**
>
> - **Load [0x00001047] → 0x04**
> - **Store [0x0000145F] → ERROR: read-only**
> - **Store [0x018015FF] → ok**
>
> ```text
> Address   +0 +1 +2 +3 +4 +5 +6 +7
> 00001030  00 11 22 33 44 55 66 77
> 00002040  02 20 03 30 04 40 05 50
> 00100000  00 00 10 65 00 00 20 67
> 00100010  00 00 50 03 00 00 00 00
> 001FE000  00 00 10 67 48 59 70 7B
> 001FFFF8  00 00 20 67 00 00 40 65
> 00200018  00 10 00 07 00 10 70 07
> 00200020  00 10 00 07 00 10 00 07
> 00200FF8  00 1F E0 07 00 1F F0 07
> ```
>
> Physical memory, 8-byte groups read.
>
> - PDE at $\text{CR3} + 4 \times \text{Directory}$, PTE at $\text{PDE's PPN} \times 4096 + 4 \times \text{Table}$
> - low 12 bits 0x007, 0x067 = V, W, U
> - 0x065 = V, U, no W
>
> | Instruction<br>Dir, Table, Offset | PDE<br>PTE | Result |
> |---|---|---|
> | Load [0x01801047]<br>006, 001, 047 | 00100007<br>00002067 | 00002047<br>**0x50** |
> | Test-And-Set [0x02005047]<br>008, 005, 047 | 00100007<br>00000000 | V = 0<br>**ERROR: invalid** |
> | Load [0xFF800032]<br>3FE, 000, 032 | 001FE007<br>00001067 | 00001032<br>**0x22** |
> | Load [0xFFFFE042]<br>3FF, 3FE, 042 | 001FF007<br>00002067 | 00002042<br>**0x03** |
> | Store [0xFFFFE043]<br>3FF, 3FE, 043 | 001FF007<br>00002067 | 00002043<br>**ok** |

## 8. Caching

- Makes the **frequent case fast** and the infrequent case less dominant.
  - only if the frequent case is frequent enough and the infrequent case not too expensive
- Many OS concepts boil down to caching: pages, files, address translations, IP addresses.

<img src="assets/lec16-hierarchy.png" alt="Memory hierarchy" style="zoom:45%;" />

Translation happens **at the core, before the L1 tag match**, while the page table **lives in DRAM**, perhaps cached.

- ==**Memory hierarchy**==: thanks to locality, the **size** of the cheapest technology at the **speed** of the fastest.

> [!NOTE]
>
> **Q. 3d. Compute AMAT for a cache with a 90% hit rate, 10ns access time, and 100ns DRAM access time.** *(Berkeley CS162 Sp26 MT2)*
>
> $$
> \text{AMAT} = 10 + 0.1 \times 100 = \textbf{20 ns}
> $$
>
> **3e. In our simple cache model, when we have a cache miss, we pay the DRAM fetch penalty and then move it into the cache, stalling the processor pipeline while we fetch from the DRAM. We then assume that any future accesses to that element will be cache hits.**
>
> **In reality, modern processors (with out-of-order execution) can make progress during a cache miss. In that case, what happens if we have a first cache miss, and during the 100ns delay to bring in the data from DRAM we have a second cache miss to the same cache line?**
>
> **This is called a delayed hit. We don’t need to pay the full 100ns miss time, but we also don’t get to count a 10ns hit time.**
>
> **Let’s calculate the AMAT if 20% of all accesses are delayed hits and we now only have a 70% hit rate. Assume that delayed hits are uniformly distributed over the DRAM fetch window.**
>
> - every access pays the 10 ns lookup
> - a delayed hit waits 50 ns more on average
>
> $$
> \text{AMAT} = 10 + 0.1 \times 100 + 0.2 \times 50 = \textbf{30 ns}
> $$

## 9. Finding a Block

- Direct mapped, 1 KB, 32 B blocks, 32-bit addresses:

  $$
  \begin{aligned}
  \text{offset} &= \log_2 32 = 5 \text{ bits} && \text{(4–0)}\\
  \text{index} &= \log_2 \frac{1024}{32} = 5 \text{ bits} && \text{(9–5)}\\
  \text{tag} &= 32 - 5 - 5 = 22 \text{ bits} && \text{(31–10)}
  \end{aligned}
  $$

<img src="assets/lec16-set-associative.png" alt="Two-way set-associative cache: the index reads one set, each way's tag is compared with the address's, the match selects the block through a mux" style="zoom:40%;" />

Two-way: valid AND tag match per way, their OR = Hit.

Where block 12 of memory can go in an 8-block cache:

| Organization | Block 12 goes |
|---|---|
| direct mapped | only block $4 = 12 \bmod 8$ |
| 2-way set associative, 4 sets | anywhere in set $0 = 12 \bmod 4$ |
| fully associative | anywhere |

> [!NOTE]
>
> **Q. A 2-way set-associative cache has a faster hit time than a direct-mapped cache.** *(Berkeley CS162 Sp24 MT2)*
>
> ❌: direct mapped is the **fastest**, 1 tag compared. Here 2 tags are compared in parallel and the match drives a mux.

## 10. Writes and Misses

- Write back keeps a **dirty** bit per block: only dirty blocks are written to memory on replacement.
- LRU misses slightly less than random, a gap that shrinks as the cache grows.
- Compulsory misses are **insignificant** over billions of instructions.

> [!NOTE]
>
> **Q. Which of the following are potential ways to avoid cache misses? (choose all that apply):**
>
> **A: Increase cache size.**
>
> **B: Increase cache associativity.**
>
> **C: Decrease cache associativity.**
>
> **D: Prefetching.**
>
> **E: Rearrange the layout of data structures.** *(Berkeley CS162 Sp26 MT2)*
>
> - A ✅: **capacity** and **conflict** misses ↓
> - B ✅: **conflict** misses ↓
> - C ✅: fewer misses in a loop over $n + 1$ blocks in an $n$-block cache
> - D ✅: **compulsory** misses ↓
> - E ✅: blocks used together stop mapping to one place → **conflict** misses ↓
