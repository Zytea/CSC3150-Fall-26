/*
 * 15.1  one-level page table, 32-bit addresses, 4 KB pages (Lec 15, 16)
 *
 * va  = | vpn: bits 31..12 | offset: bits 11..0 |
 * PTE = | ppn: bits 31..12 | flags: bits 11..0 |       (the x86 PTE, Lec 16)
 *
 * translate: returns the physical address of va or a fault.
 *   - a read: write == 0
 *   - a write: write == 1
 * Checks in this order:
 *   FAULT_BOUND    vpn >= the table's size
 *   FAULT_INVALID  PTE_V is 0: a page fault
 *   FAULT_PERM     a write and PTE_W is 0
 *
 * Solution: 1_translate_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 15.1
 */
#include <stdint.h>

#define OFFSET_BITS 12
#define OFFSET_MASK 0xFFF
#define PTE_V (1 << 0)  // valid (x86: P, present)
#define PTE_W (1 << 1)  // writable
#define PTE_U (1 << 2)  // user accessible
#define PTE_A (1 << 5)  // accessed
#define PTE_D (1 << 6)  // dirty
#define PTE_PPN(pte) ((pte) >> 12)

#define FAULT_BOUND -1    // "Access Error"
#define FAULT_INVALID -2  // V = 0: page fault
#define FAULT_PERM -3     // the access is not allowed

typedef struct {
    uint32_t *ptr;  // PageTablePtr: size PTEs
    uint32_t size;  // PageTableSize
} pagetable_t;

int64_t translate(pagetable_t *pt, uint32_t va, int write)
{
    // TODO
    uint32_t vpn = va >> OFFSET_BITS;
    uint32_t off = va & OFFSET_MASK;

    if (vpn >= pt->size) return FAULT_BOUND;
    uint32_t pte = pt->ptr[vpn];
    if((pte & PTE_V) ==0) return FAULT_INVALID;
    if(write && ((pte & PTE_W) ==0)) return FAULT_PERM;
    return (pte & ~OFFSET_MASK) | off;


}
