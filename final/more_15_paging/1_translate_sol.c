/* 15.1 solution: one-level page table, 32-bit addresses, 4 KB pages (Lec 15, 16) */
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
    uint32_t vpn = va >> OFFSET_BITS;      // bits 31..12
    uint32_t offset = va & OFFSET_MASK;    // bits 11..0
    uint32_t pte;

    if (vpn >= pt->size)                   // check before lookup
        return FAULT_BOUND;
    pte = pt->ptr[vpn];

    if ((pte & PTE_V) == 0)                // page fault
        return FAULT_INVALID;
    if (write && (pte & PTE_W) == 0)       // read-only page
        return FAULT_PERM;
    return (pte & ~OFFSET_MASK) | offset;  // replace flags with offset
}
