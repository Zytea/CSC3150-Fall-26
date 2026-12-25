# More 15: Memory, Translation and Page Replacement

- **Lecture mechanisms as code**: one C function plays the **MMU** for one address, one plays the **page-fault handler** for one page reference.
- **Files** in `more_15_paging/`: `1_translate.c` (check 15.1), `2_clock.c` (check 15.2), `3_fifo_lru.c` (check 15.3).

## 1. Translate One Address

```text
va, 32 bits
| vpn: bits 31..12 | offset: bits 11..0 |

PTE, 32 bits
| ppn: bits 31..12 | flags: bits 11..0  |
  flags: bit 0 = V, bit 1 = W
```

- ==**vpn**==: the virtual page number, the **index** into the page table.
- The **offset is copied**, never translated.

```c
#define OFFSET_BITS 12
#define OFFSET_MASK 0xFFF
// bit 0: valid
#define PTE_V (1 << 0)
// bit 1: writable
#define PTE_W (1 << 1)
```

```c
// vpn is past the table
#define FAULT_BOUND -1
// V = 0: a page fault
#define FAULT_INVALID -2
// the access is not allowed
#define FAULT_PERM -3

typedef struct {
    // the table: size PTEs
    uint32_t *ptr;
    uint32_t size;
} pagetable_t;
```

**Spine**: split `va` → `vpn` inside the table? → the PTE → valid? → allowed? → the PTE's bits 31..12, joined with the offset of `va`.

```c
int64_t translate(pagetable_t *pt, uint32_t va,
                  int write)
{
    // 1 split va
    uint32_t vpn = va >> OFFSET_BITS;
    uint32_t offset = va & OFFSET_MASK;
    uint32_t pte;

    // bad input: vpn past the table
    // order: test before the lookup
    if (vpn >= pt->size)
        return FAULT_BOUND;
    // 2 the PTE of this page
    pte = pt->ptr[vpn];

    // nothing there: V is 0, a page fault
    if ((pte & PTE_V) == 0)
        return FAULT_INVALID;
    // bad input: a write to a read-only page
    if (write && (pte & PTE_W) == 0)
        return FAULT_PERM;
    // 3 the PTE's flags go, the offset comes
    return (pte & ~OFFSET_MASK) | offset;
}
```

A table of 4 PTEs: `0x00000000`, `0x00042001`, `0x00050003`, `0x00060002`.

| `va` | Access | `vpn` | PTE | Result |
|---|---|---|---|---|
| `0x00002ABC` | write | 2 | `0x00050003`: V, W | `0x00050ABC` |
| `0x00001ABC` | read | 1 | `0x00042001`: V | `0x00042ABC` |
| `0x00001ABC` | write | 1 | `0x00042001`: V | `FAULT_PERM` |
| `0x00003ABC` | read | 3 | `0x00060002`: W, no V | `FAULT_INVALID` |
| `0x00004ABC` | read | 4 | none: 4 is past the table | `FAULT_BOUND` |

- The result type is **`int64_t`**: it holds every 32-bit address and the negative fault codes.
- **In xv6** the same steps:
    - the PTE: `walk(p->pagetable, va, 0)`, which gives 0 where a table is missing
    - valid, allowed: `PTE_V`, then `PTE_U` and `PTE_R` or `PTE_W`
    - the address: `PTE2PA(*pte) + va % PGSIZE`
- **Use the names, not the bit numbers**: this task has W at bit 1, xv6 has R at bit 1 and W at bit 2.

## 2. Page Replacement: The Frames

```c
#define NFRAMES 3

struct frame {
    // the page in this frame, -1: free
    int page;
    // Clock: the use bit
    int use;
    // LRU: when last used
    int time;
};

struct frame frame[NFRAMES];
// FIFO, Clock: the frame to check next
int hand;
// LRU: the number of the access
int now;
```

**Spine**: the page is in a frame? → **hit**: Clock and LRU note the use, return 1 → **fault**: choose a victim frame → load the page into it → return 0.

| | FIFO | Clock | LRU |
|---|---|---|---|
| a hit changes | nothing | `use = 1` | `time = now` |
| the victim | the frame at `hand` | from `hand`: a frame with `use` 1 gets `use` 0<br>the first frame with `use` 0 is the victim | the frame with the smallest `time` |
| the victim frame gets | the page<br>`hand` moves 1 | the page, `use = 1`<br>`hand` moves 1 | the page, `time = now` |

- LRU counts **every access**: `now++` comes first, before the search.
- A free frame needs **no extra case**: page -1 matches no page, and each victim rule reaches the free frames first.

## 3. Clock

```c
int clock_use(int page)
{
    // 1 a hit: the page is in a frame
    for (int i = 0; i < NFRAMES; i++) {
        if (frame[i].page == page) {
            frame[i].use = 1;
            // a hit never moves the hand
            return 1;
        }
    }

    // 2 a fault: a frame with use 1 gets
    // a second chance, the hand moves on
    while (frame[hand].use == 1) {
        frame[hand].use = 0;
        // boundary: after the last frame, 0
        hand = (hand + 1) % NFRAMES;
    }

    // 3 the first frame with use 0 gets the page
    frame[hand].page = page;
    frame[hand].use = 1;
    // order: the hand moves 1 more
    hand = (hand + 1) % NFRAMES;
    return 0;
}

int count_faults(const int *pages, int n)
{
    int faults = 0;

    for (int i = 0; i < n; i++) {
        // 0 is a fault
        if (clock_use(pages[i]) == 0)
            faults++;
    }
    return faults;
}
```

- The `while` **always ends**: after one full round every `use` is 0.

## 4. FIFO and LRU

```c
int fifo_use(int page)
{
    // 1 a hit: nothing changes
    for (int i = 0; i < NFRAMES; i++) {
        if (frame[i].page == page)
            return 1;
    }

    // 2 a fault: the hand is on a free frame,
    // or on the frame loaded first
    frame[hand].page = page;
    hand = (hand + 1) % NFRAMES;
    return 0;
}

int lru_use(int page)
{
    int best;

    // order: every access counts, a hit too
    now++;
    // 1 a hit: used now
    for (int i = 0; i < NFRAMES; i++) {
        if (frame[i].page == page) {
            frame[i].time = now;
            return 1;
        }
    }

    // 2 a fault: the smallest time
    best = -1;
    for (int i = 0; i < NFRAMES; i++) {
        // boundary: equal times: the first such
        // frame is the victim, so <, not <=
        if (best == -1
            || frame[i].time < frame[best].time)
            best = i;
    }

    // 3 load it, used now
    frame[best].page = page;
    frame[best].time = now;
    return 0;
}
```

- LRU's victim search is **`policy_pick` again**: `best = -1`, keep the smaller one.

## 5. One Stream, Three Policies

Pages 1, 2, 3, 4, 2, 5 on 3 frames. Clock, each frame as page / `use`:

| Page | Result | Frame 0 | Frame 1 | Frame 2 | `hand` after |
|---|---|---|---|---|---|
| 1 | fault | 1 / 1 | free | free | 1 |
| 2 | fault | 1 / 1 | 2 / 1 | free | 2 |
| 3 | fault | 1 / 1 | 2 / 1 | 3 / 1 | 0 |
| 4 | fault | **4 / 1** | 2 / 0 | 3 / 0 | 1 |
| 2 | hit | 4 / 1 | **2 / 1** | 3 / 0 | 1 |
| 5 | fault | 4 / 1 | 2 / 0 | **5 / 1** | 0 |

- Page 4: all 3 frames had `use` 1. One full round clears them, then frame 0 is the victim.
- Page 5: frame 1 has `use` 1 from the hit, so page 2 **stays** and page 3 goes.

The last reference, page 5, with pages 4, 2, 3 in the frames:

| Policy | Victim | Why |
|---|---|---|
| FIFO | page 2 | loaded first of the three<br>the hit on it changed nothing |
| LRU | page 3 | last used at access 3<br>page 4 at access 4, page 2 at access 5 |
| Clock | page 3 | page 2 has `use` 1 |

- All three: **5 faults** on this stream.
