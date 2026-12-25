# Lec 17: Caching and Paging

## Exam Facts

- ==**TLB**== (translation lookaside buffer): a small, fast HW cache of recent translations, VPN → PPN.
  - hit → the physical address **without reading any page table**
  - miss → walk the tables: PTEs are cached like data → memory only when the caches miss too
  - **usage**:
    1. **fast translation**: a hit skips the page walk's memory reads
    2. **protection**: its access bits are checked on every reference
  - **structure**: **fully associative**, 128–512 entries, all tags compared at once
    - entry: VPN (tag), PPN, valid, dirty, use, access rights, ASID
    - ==**wired-down**== entries: never replaced, e.g. key kernel code
    - indexed by the VPN's low bits instead: the first pages of code, data and stack share one entry → **continuous conflicts** (thrashing)
    - indexed by its high bits: mostly unused for small programs
  - a PTE changes → **invalidate** its entry (RISC-V `sfence.vma`)
  - a **context switch** to another process → **flush** all entries
    - one virtual address maps to a different frame in the new process → old entries would mistranslate it
    - with an ==**ASID**== (address-space ID) in each entry: no flush
  - ==**TLB reach**==: the amount of memory accessible from the TLB:

    $$
    \text{TLB reach} = \text{TLB entries} \times \text{page size}
    $$

    - ideally it covers the process's **working set**
    - ↑ by **larger pages**, at the cost of internal fragmentation, or by **several page sizes**
  - **overlaps the cache access**: the page offset needs no translation, and it holds the cache index and byte select
    - complete only if:

      $$
      \frac{\text{cache size}}{\text{associativity}} \le \text{page size}
      $$

    - bigger cache → more ways, or larger pages
- ==**Demand paging**==: main memory as a **cache for disk**, a page loaded only when needed.
  - 1-page blocks, **fully associative**: any virtual page in any frame
  - a page is located by the TLB, then the page walk
  - misses: compulsory, capacity, **policy**, but no conflict misses
  - ➕
    - less I/O and memory, faster response, more processes in memory
    - in-use virtual memory can **exceed physical memory**
  - **write back** → ==**dirty bit**== (modify bit, D): set by the HW on any write to the page
    - on eviction, $D = 1$ → write the page back to disk first
    - $D = 0$ → the disk copy is current → no write
  - ==**lazy swapper**==, a **pager**: never swaps a page into memory unless the page will be needed
  - **optimizing** it: swap I/O beats FS I/O: larger blocks, no file lookups
    1. copy the whole process image to swap at load time, then page in and out of swap
    2. **demand-page the code from the program binary on disk**: a freed code page is **discarded, not paged out**
- ==**Page fault**==: the virtual-to-physical translation fails → a **trap/exception**, synchronous to the instruction, so not an interrupt. With demand paging:
  1. **reference**: the instruction finds its PTE invalid
  2. **trap** to the OS: it checks the reference, **invalid** → **abort**:
     - an address outside the process's address space
     - a protection violation other than a COW write
  3. the page is on the **backing store**: find its block
  4. **bring in the missing page**:
     - a free frame, else the **page-replacement algorithm** picks a **victim frame**
       - $D = 1$ → write it back first
       - invalidate its PTE and TLB entry
     - start the disk read: the process waits, another one runs
  5. **reset the tables**: the PTE valid, pointing at the frame
  6. **restart the instruction**: the TLB entry is loaded as it retries
- **Free frames**: from a **free list**, refilled by a Unix "reaper" when memory gets too full.
  - it writes dirty pages back and zeroes clean ones unused for a while
  - last resort: evict a dirty page
- **Instruction restart problem**: an instruction that modifies several locations (a block move) can fault halfway.
  1. **microcode** first touches both ends of both blocks: any fault comes before any change
  2. **temporary registers** keep the overwritten values, written back before the trap
- ==**Copy-on-write (COW) `fork`**==: the child gets a copy of the page table, not of the pages.
  1. every present page gets one more reference, a writable one becomes **read-only + COW in both tables**
  2. the first write by either process **faults**: the page is present, but read-only
     - **sole owner** (count 1) → clear COW, make it writable, no copy
     - **shared** → copy the frame, map the copy writable, drop one reference to the old frame
- ==**Memory mapping**== (MMP): map something into the address space, reached by loads and stores.
  - ==**memory-mapped I/O**==: device registers at physical addresses
  - ==**memory-mapped file**==: a file's disk blocks mapped to pages → **file I/O as routine memory access**
    1. `mmap` maps the file: PTEs invalid, no data read yet
    2. first access → page fault → **demand paging** reads a page-sized portion of the file
    3. later reads and writes are ordinary loads and stores: **no `read`/`write` syscall, no copy**
    4. `MAP_SHARED`: dirty pages reach the file periodically, or at `msync` / `munmap`
  - ➕
    - **simpler, faster** file access: memory instead of syscalls
    - several processes map one file → they **share its pages**
  - `MAP_SHARED`: a write is seen by the file's other mappers and reaches the file, the frames are shared
  - `MAP_PRIVATE`: neither, the first write copies the page (COW)
  - each mapping holds a reference to the file:
    - **increase**: on `mmap`, and on `fork` (the child inherits the mapping)
    - **decrease**: on the `munmap` that removes the mapping's last page, and when the process exits or `exec`s
- ==**Working set**==: the pages a process touched recently, its current **locality**.
  - a process migrates from one locality to another, and localities may overlap
  - only the current locality must be in memory → **why demand paging works**
  - $\text{WSS}_i$: the number of distinct pages process $i$ referenced in the last $\Delta$ references, its ==**working-set window**==
- ==**Thrashing**==: a process is **busy swapping pages in and out** instead of executing.
  - cause: the localities together don't fit in memory:

    $$
    \sum_{i=1}^{n} \text{WSS}_i > \text{memory size}
    $$

  - each fault evicts a page needed again soon → CPU utilization ↓
  - the OS raises the degree of multiprogramming → fewer frames each → worse
  - cures:
    1. **working-set model**: total demand above memory size → **suspend or swap out a process**
    2. **page-fault frequency**: rate too high → the process gains a frame, too low → it loses one
    3. **local or priority replacement**: a thrashing process can't take others' frames
    4. more memory
- ==**EAT**== (effective access time): each path's time, weighted by its probability.
  - demand paging, $p$ = page-fault rate:

    $$
    \text{EAT} = \text{hit time} + \text{miss rate} \times \text{miss penalty} = t_{\text{mem}} + p \times t_{\text{fault}}
    $$

  - with a TLB, a one-level table, no cache, $\alpha$ = TLB hit ratio, $\varepsilon$ = TLB lookup, $m$ = memory access:

    $$
    \text{EAT} = \alpha(\varepsilon + m) + (1 - \alpha)(\varepsilon + 2m)
    $$

  - add a data cache, $c$ = cache access, $h$ = cache hit ratio, the PTE read from memory:

    $$
    \text{EAT} = \varepsilon + (1 - \alpha)\, m + c + (1 - h)\, m
    $$

  - a 2-level table in the caches, with faults, $P$ = miss rate, $T$ = access time:

    $$
    \begin{aligned}
    A &= T_{L1} + P_{L1} (T_{L2} + P_{L2} T_M) && \text{(one access)}\\
    \text{EAT} &= T_{TLB} + P_{TLB} \times 2A && \text{(walk)}\\
    &+ (1 - P_{TLB} P_F)\, A && \text{(data)}\\
    &+ P_{TLB} P_F\, (T_{L1} + T_{L2} + T_M + T_D) && \text{(data, fault)}
    \end{aligned}
    $$

## 1. Fast Address Translation

- Unlike a traditional cache, the TLB is **keyed by the VPN**.

> [!NOTE]
>
> **Q. Question is about page locality: does it exist?**
>
> ✅:
>
> 1. instructions: sequential, long on one page
> 2. stack: definite locality
> 3. data: less, but some
>
> **Can we have a TLB hierarchy?** *(slide question)*
>
> ✅: several levels of different sizes and speeds.

> [!NOTE]
>
> **Q. What is TLB? What’s its usage and structure?** *(review list)*
>
> **What is Table Lookaside Buffer (TLB)? How it works?**
>
> **What are the major purposes of Table Lookaside Buffer (TLB)? How it works if the memory hierarchy includes L1, L2 and L3 caches?** *(past final)*
>
> - **TLB**: a small, fast HW cache of recent translations, VPN → PPN
>   - hit → the physical address **without reading any page table**
>   - miss → walk the tables: PTEs are cached like data → memory only when the caches miss too
> - **usage**:
>   1. **fast translation**: a hit skips the page walk's memory reads
>   2. **protection**: its access bits are checked on every reference
> - **structure**: **fully associative**, 128–512 entries, all tags compared at once
>   - entry: VPN (tag), PPN, valid, dirty, use, access rights, ASID
> - **with L1, L2 and L3**: physically indexed → the TLB comes first
>
> ```text
> VPN ─► TLB ── hit ──► PPN ─► L1 ─► L2 ─► L3 ─► memory
>         │
>        miss ─► page walk by the MMU, PTEs via L1 → L2 → L3
>                ├─ valid   ─► refill the TLB, retry ─► hit
>                └─ invalid ─► page fault ─► OS
> ```

### 1.1 Physically vs Virtually Indexed Caches

| | Physically indexed,<br>physically tagged | Virtually indexed,<br>virtually or physically tagged |
|---|---|---|
| Order | CPU → TLB → cache → memory | CPU → cache → TLB → memory |
| Page table | in physical memory → cacheable | in virtual memory → cacheable<br>only its last level points to physical memory |
| ➕ | one cache place per datum<br>cache kept on a context switch | TLB off the critical path → faster |
| ➖ | **TLB on the critical path** | same data in several cache places<br>cache may need a flush on a context switch |

- **The course assumes physically indexed caches.**
  - common today

### 1.2 TLB Organization

- The TLB comes **before** the physically indexed cache, on every access.
  - **its hit time is dictated by the clock cycle** → argues for direct-mapped or low associativity
  - yet **the cost of a conflict (miss time) is high**: a page walk

  → **fully associative**: 128–512 entries afford it
- Too slow → a ==**TLB slice**== in front: a small (4–16 entry) direct-mapped cache.

> [!NOTE]
>
> **Q. What if use low order bits of virtual page number as index into TLB?**
>
> The first pages of code, data and stack share one entry → **continuous conflicts** (thrashing).
>
> → at least 3-way associativity needed
>
> **What if use high order bits as index?** *(slide question)*
>
> The TLB is mostly unused for small programs.

- A PTE changes → its TLB entry is **invalidated**.

> A3 `mprotect`: rewrites R/W/X in each leaf PTE (V, U, A, D and the PPN kept), then `sfence_vma()`: the TLB still caches the old permissions.

> [!NOTE]
>
> **Q. 6c. As discussed in lecture, the Translation Lookaside Buffer (TLB) caches translations between virtual and physical page numbers. Without caching translations, each memory operation would incur the overhead of a multi-level page-table access.**
>
> **For some processor architectures, however, you must occasionally flush (invalidate) all of the TLB entries, even though this will temporarily slow down the processor. Explain when and why we might need to do this:** *(Berkeley CS162 Sp24 MT2)*
>
> - **when**: a **context switch** to another process
> - **why**: one virtual address maps to a different frame in the new process → old entries would mistranslate it
> - with an **ASID** in each entry: no flush

> [!NOTE]
>
> **Q. What is TLB reach?** *(review list)*
>
> **TLB reach**: the amount of memory accessible from the TLB:
>
> $$
> \text{TLB reach} = \text{TLB entries} \times \text{page size}
> $$
>
> - ideally it covers the process's **working set**
> - ↑ by **larger pages**, at the cost of internal fragmentation, or by **several page sizes**

### 1.3 Overlapping TLB Lookup and Cache Access

<img src="assets/lec17-overlap-4k.png" alt="TLB and 4K cache looked up in parallel" style="zoom:45%;" />

The 20-bit VPN goes to the TLB while the 10-bit index picks a 4-byte line.

> [!NOTE]
>
> **Q. Even though most processors use a physical address to address the cache, it is possible to overlap the TLB lookup and cache access in hardware.** *(Berkeley CS162 Sp26 MT2)*
>
> ✅: the page offset needs no translation, and it holds the cache index and byte select.

> [!NOTE]
>
> **Q. What if cache size is increased to 8KB?** *(slide question)*
>
> - direct-mapped:
>
>   $$
>   \frac{8\text{ KB}}{1} > 4\text{ KB} \implies \textbf{overlap not complete}
>   $$
>
>   one index bit comes from the page #
> - bigger cache → more ways: **2-way set associative** (two 4 KB ways), or larger pages

<img src="assets/lec17-translation-cache.png" alt="Virtual address through the TLB or the 2-level page table to a physical address, split into tag, index and byte for the cache" style="zoom:35%;" />

The TLB, or the walk on a miss, gives the PPN → the physical address's tag, index and byte select find the data.

## 2. Demand Paging

### 2.1 Page Faults

- A page fault's causes:
  - the PTE is invalid or missing, a privilege-level or access violation
  - on an instruction fetch or a data access
- RISC-V tells the handler:
  - RISC-V: `scause` 12 / 13 / 15 for an instruction / load / store page fault
  - `stval` = the faulting virtual address, `sepc` = the faulting instruction's address
- **Protection violations typically terminate the process.**
- Other faults: the OS fixes the cause and **retries the instruction**.

  → a **fundamental inversion of the HW/SW boundary**: SW must run so that the HW can proceed

> A3 guard page: mapped below the stack without `PTE_U` → a user store faults with `scause` 15, a load with 13 → killed.

### 2.2 Memory as a Cache for Disk

- Programs need much memory but don't use all of it all the time.
  - ==**90-10 rule**==: programs spend 90% of their time in 10% of their code
- Caches and TLB are **managed in HW**, paging **in SW by the OS**.

> [!NOTE]
>
> **Q. What is modify(dirty) bit? What’s its usage?** *(review list)*
>
> **Dirty bit** (modify bit, D): set by the HW on any write to the page.
>
> - on eviction, $D = 1$ → write the page back to disk first
> - $D = 0$ → the disk copy is current → no write
>
> → evicting a clean page halves the fault's disk I/O

- **Illusion of infinite memory**: the page table is a **transparent level of indirection**.

  → data location is a **performance issue, not a correctness issue**

> [!NOTE]
>
> **Q. What is lazy swapper?** *(review list)*
>
> A **pager**: never swaps a page into memory unless the page will be needed.

### 2.3 Uses of Virtual Memory

- Page faults put to work:
  1. **extend the stack**: allocate a page and zero it
  2. **extend the heap**: `sbrk` of old, `mmap` today
  3. **`fork`**: COW, so read-only pages stay shared
  4. **`exec`**: bring in only the parts of the binary in active use, on demand
  5. **`mmap`**: explicitly share a region, or access a file as RAM

> A3: `vmfault` maps a zeroed page for a fault below `p->sz` (lazy `sbrk`) or on the guard page right below the stack bottom, inside `[STACK_LIMIT, STACK_TOP)`.
> Any other user fault → killed.

> [!NOTE]
>
> **Q. In this problem, we design a version of Copy-on-Write (COW) `fork()` for Pintos.**
>
> **Recall that in a standard `fork()`, all of the data in the parent’s address space is copied into the child’s address space. With COW, we instead share physical pages between parent and child and only copy a page when one of them tries to write it.**
>
> - **Since we need to track the situation in which the same page is present in multiple translation tables, we are going to use modified versions of the Pintos page-allocation functions that support reference counting for user-pool pages:**
>
> ```c
> // Allocate a page from the user or kernel pool.
> // For user-pool pages (PAL_USER),
> // the frame's reference count => 1
> // Possible flags are PAL_USER, PAL_ZERO, and PAL_ASSERT
> void *palloc_get_page(enum palloc_flags flags);
>
> // Decrement the reference count of a user-pool page.
> // If the reference count reaches 0, the page is freed.
> // For kernel-pool pages, the page is freed immediately.
> void palloc_free_page(void *kpage);
>
> // Increment the reference count of a user-pool page.
> // Used when an additional page table maps
> // an existing frame.
> void palloc_add_page(void *kpage);
>
> // Returns the current reference count
> // of a user-pool page.
> int palloc_get_refcnt(void *kpage);
> ```
>
> - **The following PTE flag definitions are to be used when writing code.**
>
> ```c
> /* PTE flag bits (from threads/pte.h) */
> #define PTE_FLAGS 0x00000fff  /* Flag bits. */
> #define PTE_ADDR  0xfffff000  /* Address bits. */
>
> /* Bits 9-11: available for OS use. */
> #define PTE_AVL 0x00000e00
> #define PTE_P 0x1   /* 1=present, 0=not present. */
> #define PTE_W 0x2   /* 1=read/write, 0=read-only. */
> #define PTE_U 0x4   /* 1=user/kernel, 0=kernel only. */
> #define PTE_A 0x20  /* 1=accessed. */
> #define PTE_D 0x40  /* 1=dirty (PTEs only). */
>
> /* COW marker -- uses bit 9 of the PTE
>    (one of the OS-available bits). */
> #define PTE_COW 0x200
> ```
>
> - **Remember that Intel calls the top-level of a two-level page table a “page directory” and the second level a “page table”. Since, the page directory entries (PDEs) have the same format as PTEs, we will use the same constants, above.**
> - **Pintos provides the following functions for manipulating multi-level page tables: (PD $\equiv$ Page Directory, PDE $\equiv$ Page Directory Entry, PT $\equiv$ Page Table, PTE $\equiv$ Page Table Entry):**
>
> ```c
> /* Page directory (PD) / page table (PT) helpers */
> uintptr_t pd_no(const void *va);   // PD index from VA
> unsigned pt_no(const void *va);    // PT index from VA
> // Get page table from PDE
> uint32_t *pde_get_pt(uint32_t pde);
> void *pte_get_page(uint32_t pte);  // Get kpage from PTE
> // Build a user PTE
> uint32_t pte_create_user(void *page, bool writable);
> uint32_t pde_create(void *pt);     // Build a PDE
>
> /* Page directory operations (from userprog/pagedir.h) */
> // Empty user pagedir with kernel AS filled
> uint32_t *pagedir_create(void);
> void pagedir_destroy(uint32_t *pd);
> bool pagedir_set_page(uint32_t *pd, void *upage,
>                       void *kpage, bool writable);
> void *pagedir_get_page(uint32_t *pd, const void *uaddr);
> void pagedir_clear_page(uint32_t *pd, void *upage);
> void pagedir_activate(uint32_t *pd);  /* Flushes TLB */
>
> /* Address helpers (from threads/vaddr.h) */
> #define PGSIZE 4096
> #define PHYS_BASE ((void *) 0xC0000000)
> bool is_user_vaddr(const void *);
> void *pg_round_down(const void *);
>
> /* other useful function */
> void *memcpy(void *dst, const void *src, size_t n);
> struct thread *thread_current(void);
> ```
>
> **(a) Fill in the missing blanks in the existing Pintos function for freeing a translation table, such as when a process exits. (Hint: we are freeing up the USER portion, and only present pages (`PTE_P`) should be freed):**
>
> ```c
> void pagedir_destroy(uint32_t *pd) {
>     uint32_t *pde;
>     if (pd == NULL)
>         return;
>     for (pde = pd; pde < pd + pd_no(PHYS_BASE); pde++)
>         if (*pde & PTE_P) {                       // 1
>             uint32_t *pt = pde_get_pt(*pde);
>             uint32_t *pte;
>             for (pte = pt;
>                  pte < pt + PGSIZE / sizeof(uint32_t);  // 2
>                  pte++)
>                 if (*pte & PTE_P)                 // 3
>                     palloc_free_page(
>                         pte_get_page(*pte));      // 4
>             palloc_free_page(pt);                 // the PT
>         }
>     palloc_free_page(pd);                         // the PD
> }
> ```
>
> - a table holds $\frac{4096}{4} = 1024$ entries
> - `palloc_free_page` drops one reference: a page still shared after COW survives
>
> **(b) Fill in the blanks to complete `cow_fork_pagedir()`, which creates a new page directory for a child process for copy-on-write.**
>
> **The incoming `parent_pd` is a pointer to the parent’s translation table (i.e. the “page directory” at the top level). You should return a freshly created translation table for the child, in addition to potentially modifying the parent’s translation table.**
>
> **Don’t forget to manage the reference counts on shared pages. Share each PRESENT user page with the child, after marking writeable pages as read-only so that writes invoke COW. Use the bit `PTE_COW` to keep track of the fact that you did this.**
>
> ```c
> uint32_t *cow_fork_pagedir(uint32_t *parent_pd) {
>     uint32_t *child_pd = pagedir_create();        // 1
>     for (uint32_t pdi = 0; pdi < pd_no(PHYS_BASE); pdi++) {
>         if (!(parent_pd[pdi] & PTE_P)) {          // 2
>             child_pd[pdi] = parent_pd[pdi];
>             continue;
>         }
>         uint32_t *parent_pt = pde_get_pt(parent_pd[pdi]);
>         uint32_t *child_pt = palloc_get_page(PAL_ZERO);
>         child_pd[pdi] = pde_create(child_pt);
>         for (uint32_t pti = 0;
>              pti < PGSIZE / sizeof(uint32_t);     // 3
>              pti++) {
>             uint32_t pte = parent_pt[pti];
>             child_pt[pti] = pte;
>             if (!(pte & PTE_P))                   // 4
>                 continue;
>             void *kpage = pte_get_page(pte);      // 5
>             palloc_add_page(kpage);               // 6
>             if (pte & PTE_W) {                    // 7
>                 uint32_t COW_pte =
>                     (pte & ~PTE_W) | PTE_COW;     // 8
>                 child_pt[pti] = COW_pte;          // 9
>                 parent_pt[pti] = COW_pte;         // 10
>             }
>         }
>     }
>     pagedir_activate(child_pd);  // flush TLBs
>     return child_pd;
> }
> ```
>
> Every present page gets one more reference, a writable one becomes **read-only + COW in both tables**.
>
> **(c) Add COW support to page fault handler, below. When a write fault occurs on a PRESENT page, we check whether the page is marked COW.**
>
> **If the current process is the sole owner of the physical frame, we can simply make the page writable again. Otherwise, we must copy the frame and update the PTE. Hint: Don’t forget to manage `PTE_COW` flag and reference counts!** *(Berkeley CS162 Sp26 MT2)*
>
> ```c
> static void handle_page_fault(struct intr_frame *f) {
>     bool not_present, write, user;
>     void *fault_addr = (void *) r_stval();  // x86: cr2
>     intr_enable();
>     not_present = (f->error_code & PF_P) == 0;
>     write = (f->error_code & PF_W) != 0;
>     user = (f->error_code & PF_U) != 0;
>     if (!not_present && write) {                  // 1
>         uint32_t *pd = thread_current()->pcb->pagedir;
>         void *fault_page = pg_round_down(fault_addr);
>         uint32_t *pde = pd + pd_no(fault_page);
>         uint32_t *pt = pde_get_pt(*pde);
>         uint32_t *pte = &pt[pt_no(fault_page)];   // 2
>         if (*pte & PTE_COW) {
>             void *old_kpage = pte_get_page(*pte); // 3
>             if (palloc_get_refcnt(old_kpage) == 1) {  // 4
>                 *pte = (*pte & ~PTE_COW) | PTE_W; // 5
>             } else {
>                 void *new_kpage =
>                     palloc_get_page(PAL_USER);
>                 memcpy(new_kpage, old_kpage, PGSIZE);  // 6
>                 *pte =
>                     pte_create_user(new_kpage, true);  // 7
>                 palloc_free_page(old_kpage);      // 8
>             }
>             pagedir_activate(pd);  // flush TLB
>             return;
>         }
>     }
>     // a normal page fault: Pintos panics
> }
> ```
>
> - the write **faults**: the page is present, but read-only
> - `pte` is a pointer, since the handler updates the PTE
> - **sole owner** (count 1) → clear COW, make it writable, no copy
> - **shared** → copy the frame, map the copy writable, drop one reference to the old frame

> [!NOTE]
>
> **Q. What are memory-mapped files?** *(review list)*
>
> **What is MMP**
>
> **Map file and mmp io** *(review session)*
>
> **How to use Memory Mapped I/O mechanism to perform file access operations?**
>
> **Explain the role of mmap mechanism.** *(past final)*
>
> **Memory mapping** (MMP): map something into the address space, reached by loads and stores.
>
> - **memory-mapped file**: a file's disk blocks mapped to pages → **file I/O as routine memory access**
> - **memory-mapped I/O**: device registers at physical addresses
>
> File access through `mmap`:
>
> 1. `mmap` maps the file: PTEs invalid, no data read yet
> 2. first access → page fault → **demand paging** reads a page-sized portion of the file
> 3. later reads and writes are ordinary loads and stores: **no `read`/`write` syscall, no copy**
> 4. `MAP_SHARED`: dirty pages reach the file periodically, or at `msync` / `munmap`
>
> ```c
> int fd = open("f.txt", O_RDWR);
> char *p = mmap(NULL, 4096, PROT_READ | PROT_WRITE,
>                MAP_SHARED, fd, 0);  // PTEs invalid
> p[0] = 'j';       // fault: block read in, D = 1
> char c = p[1];    // plain load: no syscall, no copy
> munmap(p, 4096);  // dirty page written to f.txt
> ```
>
> - ➕
>   - **simpler, faster** file access: memory instead of syscalls
>   - several processes map one file → they **share its pages**
>
> **What’s the difference between `MAP_SHARED` and `MAP_PRIVATE`?**
>
> - `MAP_SHARED`: a write is seen by the file's other mappers and reaches the file, the frames are shared
> - `MAP_PRIVATE`: neither, the first write copies the page (COW)
>
> **When should the mechanism increase and decrease the reference counter of a file?** *(past final)*
>
> Each mapping holds a reference to the file:
>
> - **increase**: on `mmap`, and on `fork` (the child inherits the mapping)
> - **decrease**: on the `munmap` that removes the mapping's last page, and when the process exits or `exec`s
>
> `close(fd)` keeps the mapping: the file stays open until the counter reaches 0.

### 2.4 Backing Store

- The **backing store** (swap file) holds the used virtual pages on disk.
  - usually for resident pages too
- The user page table maps the **entire virtual address space (VAS)**, for every process:
  - resident pages → frames
  - **other pages: the OS records where on disk**, e.g. **in the PTE's spare bits** when $V = 0$

| VAS, high on top | PTE | The page is in |
|---|:-:|---|
| kernel | $V = 1$ | kernel frames, shared by all processes |
| stack | $V = 1$ | a frame |
| unmapped | $V = 0$ | nowhere |
| heap | $V = 0$ | a swap block |
| data | $V = 1$ | a frame |
| code | $V = 0$ | the executable on disk |

- `FindBlock(PID, page#) → disk_block`: like the page table, but purely SW.
  - in memory: compact if the swap space is contiguous, or a hash table

> [!NOTE]
>
> **Q. How to optimize demand page?** *(review list)*
>
> Swap I/O beats FS I/O: larger blocks, no file lookups.
>
> 1. copy the whole process image to swap at load time, then page in and out of swap
> 2. **demand-page the code from the program binary on disk**: a freed code page is **discarded, not paged out**
>    - swap only for anonymous memory (stack, heap) and modified pages

### 2.5 Handling a Page Fault

<img src="assets/lec17-pf-steps.png" alt="The 6 steps of a page fault on load M" style="zoom:40%;" />

A fault on `load M`, steps 1–6.

> [!NOTE]
>
> **Q. When will an abort happen?**
>
> The reference is **invalid**:
>
> - an address outside the process's address space
> - a protection violation other than a COW write
>
> **What are the steps in handling a page fault?**
>
> **What’s the stage of page replacement?** *(review list)*
>
> **What does OS do on a Page Fault?** *(slide question)*
>
> 1. **reference**: `load M` finds its PTE invalid
> 2. **trap** to the OS: it checks the reference, **invalid** → **abort**
> 3. the page is on the **backing store**: find its block
> 4. **bring in the missing page**:
>    - a free frame, else the **page-replacement algorithm** picks a **victim frame**
>      - $D = 1$ → write it back first
>      - invalidate its PTE and TLB entry
>    - start the disk read: the process waits, another one runs
> 5. **reset the tables**: the PTE valid, pointing at the frame
> 6. **restart the instruction**: the TLB entry is loaded as it retries
>
> No free frame and a dirty victim → **2 page transfers**, out and in.

> [!NOTE]
>
> **Q. How to solve the instruction restart problem?** *(review list)*
>
> An instruction that modifies several locations (a block move) can fault halfway.
>
> 1. **microcode** first touches both ends of both blocks: any fault comes before any change
> 2. **temporary registers** keep the overwritten values, written back before the trap

> [!NOTE]
>
> **Q. During a page fault, where does the OS get a free frame?**
>
> From a **free list**, refilled by a Unix "reaper" when memory gets too full.
>
> - it writes dirty pages back and zeroes clean ones unused for a while
> - last resort: evict a dirty page
>
> **How many page frames/process?** *(slide question)*
>
> "Schedule" memory like threads: utilization, fairness, priority, disk paging bandwidth.

## 3. Locality and Cost

### 3.1 Working Sets

- A program moves through a sequence of working sets, of varying sizes.

<img src="assets/lec17-working-sets.png" alt="Address ranges in use over time, as blocks of varying size" style="zoom:30%;" />

Each block is a working set: the addresses in use shift over time, and sets may overlap.

- The **working-set window** $\Delta$, a fixed number of page references, e.g. 10,000:
  - too small → misses the locality
  - too large → spans several
  - $\Delta = \infty$ → the whole program

<img src="assets/lec17-ws-hitrate.png" alt="Hit rate against cache size, rising in steps" style="zoom:40%;" />

The hit rate jumps each time a new working set fits: true of any cache, pages included.

> [!NOTE]
>
> **Q. Why does demand paging work?** *(review list)*
>
> The **locality model**:
>
> - a process migrates from one locality to another, and localities may overlap
> - only the current locality must be in memory

> [!NOTE]
>
> **Q. What is a Thrashing?**
>
> A process is **busy swapping pages in and out** instead of executing.
>
> **Why does thrashing occur?** *(review list)*
>
> The localities together don't fit in memory:
>
> $$
> \sum_{i=1}^{n} \text{WSS}_i > \text{memory size}
> $$
>
> - each fault evicts a page needed again soon → CPU utilization ↓
> - the OS raises the degree of multiprogramming → fewer frames each → worse
>
> **How to resolve this problem?** *(past final)*
>
> 1. **working-set model**: total demand above memory size → **suspend or swap out a process**
> 2. **page-fault frequency**: rate too high → the process gains a frame, too low → it loses one
> 3. **local or priority replacement**: a thrashing process can't take others' frames
> 4. more memory

### 3.2 Zipf Locality

- ==**Zipf**==: the likelihood of accessing the item of rank $r$:

  $$
  P(r) \propto \frac{1}{r^a}
  $$

- Items below the top few are rare, but so many → **heavy-tailed**.
  - **substantial value from even a tiny cache**
  - **substantial misses from even a very large cache**

### 3.3 Effective Access Time

- Demand paging is caching → the EAT is its AMAT.
- With a TLB, a one-level table and no cache:
  - TLB hit: the lookup, then the data: $\varepsilon + m$
  - TLB miss: the lookup, the PTE, then the data: $\varepsilon + 2m$

> [!NOTE]
>
> **Q. Suppose the system has the following timing parameters:**
>
> - **TLB lookup time = 10 ns**
> - **Cache access time = 5 ns**
> - **Main memory access time = 100 ns**
> - **TLB hit rate = 90%**
> - **Cache hit rate = 80%**
>
> **Assume:**
>
> - **on a TLB hit, address translation costs one TLB lookup, then the data is accessed through the cache**
> - **on a TLB miss, the system must first access memory to obtain the page-table entry, then access the data through the cache**
> - **if the data is found in cache, no main-memory access is needed for the data ignore page faults**
>
> **Please compute the effective access time for (a) TLB hit + cache hit, (b) TLB hit + cache miss, (c) TLB miss + cache hit, (d) TLB miss + cache miss.** *(2026 spring midterm)*
>
> A miss still pays its lookup: 10 ns TLB, 5 ns cache.
>
> | Case | Time | Probability |
> |---|---|---|
> | **(a)** TLB hit, cache hit | $10 + 5 =$ **15 ns** | $0.9 \times 0.8 = 0.72$ |
> | **(b)** TLB hit, cache miss | $10 + 5 + 100 =$ **115 ns** | $0.9 \times 0.2 = 0.18$ |
> | **(c)** TLB miss, cache hit | $10 + 100 + 5 =$ **115 ns** | $0.1 \times 0.8 = 0.08$ |
> | **(d)** TLB miss, cache miss | $10 + 100 + 5 + 100 =$ **215 ns** | $0.1 \times 0.2 = 0.02$ |
>
> Weighted by the probabilities:
>
> $$
> \text{EAT} = 0.72 \times 15 + 0.18 \times 115 + 0.08 \times 115 + 0.02 \times 215 = \textbf{45 ns}
> $$

> [!NOTE]
>
> **Q. Memory access time = 200 nanoseconds, average page-fault service time = 8 milliseconds, $p$ = probability of miss.**
>
> **(a) Compute EAT.**
>
> $$
> \text{EAT} = 200\text{ ns} + p \times 8\,000\,000\text{ ns}
> $$
>
> **(b) If one access out of 1,000 causes a page fault?**
>
> $$
> p = 10^{-3}: \quad \text{EAT} = 200 + 8000 = 8200\text{ ns} = 41 \times 200\text{ ns}
> $$
>
> **(c) What if want slowdown by less than 10%?** *(slide question)*
>
> $$
> \text{EAT} < 1.1 \times 200\text{ ns} \iff p < \frac{20}{8\,000\,000} = 2.5 \times 10^{-6}
> $$
>
> Under 10%: fewer than **1 fault in 400,000**.

> [!NOTE]
>
> **Q. Consider a computer system with the following parameters:**
>
> | Variable | Measurement | Value |
> |---|---|---|
> | $P_{TLB}$ | Probability of TLB miss | 0.1 |
> | $P_F$ | Probability of a page fault when a TLB miss occurs on user pages (assume page faults do not occur on page tables). | 0.0002 |
> | $P_{L1}$ | Probability of a first-level cache miss for all accesses | 0.1 |
> | $T_{TLB}$ | Time to access TLB (hit) | 1 ns |
> | $T_{L1}$ | Time to access L1 cache (hit) | 5 ns |
> | $T_M$ | Time to access DRAM | 100 ns |
> | $T_D$ | Time to transfer a page to/from disk | 10 ms = 10,000,000 ns |
>
> **You can assume that TLB lookup does not occur in parallel with cache access. You can also assume that the TLB is refilled automatically by the hardware on a miss. The 2-level page tables are kept in physical memory and are cached like other accesses. Assume that the costs of the page replacement algorithm and updates to the page table are included in the $T_D$ measurement. Also assume that no dirty pages are replaced and that pages mapped on a page fault are not cached.**
>
> **What is the effective access time (the time for an application program to do one memory reference) on this computer? Assume physical memory is 100% utilized and ignore any software overheads in the kernel. (choose one):** *(Berkeley CS162 Sp24 MT2, Sp26 MT2)*
>
> A: $T_{L1} + P_{L1} T_M + P_{TLB}(T_{TLB} + P_F T_D)$
>
> B: $T_{TLB} + (T_{L1} + P_{L1} T_M) + P_{TLB}\{2(T_{L1} + P_{L1} T_M) + P_F T_D\}$
>
> **C: $\boldsymbol{T_{TLB} + (1 - P_{TLB})(T_{L1} + P_{L1} T_M)\ +}$**
>
> **$\boldsymbol{P_{TLB}\{2(T_{L1} + P_{L1} T_M) + (1 - P_F)(T_{L1} + P_{L1} T_M) + P_F(T_{L1} + T_M + T_D)\}}$**
>
> D: $T_{TLB} + (T_{L1} + P_{L1} T_M) + P_{TLB}(2T_M + P_F T_D)$
>
> E: $(1 - P_{TLB})(T_{L1} + P_{L1} T_M) + P_{TLB} \cdot 2T_M + P_F T_D$
>
> C ✅, with $A = T_{L1} + P_{L1} T_M$:
>
> 1. one $T_{TLB}$, plus a 2-level walk $2A$ on a TLB miss
> 2. the data: $A$, or from disk past the cache on a fault
>
> - A ❌: no $T_{TLB}$ on a hit, no walk
> - B ❌: a faulted page counted as cached
> - D ❌: page tables uncached
> - E ❌: no $T_{TLB}$, a fault without a TLB miss
>
> Sp26 MT2 adds an L2: answer E, the same with $A = T_{L1} + P_{L1}(T_{L2} + P_{L2} T_M)$ and $T_{L2}$ on a fault's path.

### 3.4 Page-Cache Misses

| Miss | Cause | Fix |
|---|---|---|
| **Compulsory** | page never paged in before | **prefetching**, which must predict the future |
| **Capacity** | not enough memory | more DRAM<br>re-split memory among the processes |
| **Conflict** | none: virtual memory is fully associative | none needed |
| ==**Policy miss**== | page evicted too early by the replacement policy | **better replacement policy** |
