#include "fail.h"
#include "answer.c"

static void is(int64_t got, int64_t exp, const char *what)
{
    want(got == exp, "%s: want %lld (0x%llx), got %lld (0x%llx)", what,
         (long long)exp, (long long)exp, (long long)got, (long long)got);
}

static uint32_t mem[64];

static uint32_t va(uint32_t vpn, uint32_t offset)
{
    return (vpn << 12) | offset;
}

int main(void)
{
    // Lec 15 "Summary: paging": vpn -> ppn, here with 4 KB pages
    for (int i = 0; i < 64; i++)
        mem[i] = 0x7700 | PTE_W;        // V = 0, garbage elsewhere
    for (int i = 32; i < 64; i++)
        mem[i] = (60u << 12) | PTE_V | PTE_W;   // beyond the size: never read
    for (uint32_t v = 0; v < 4; v++)
        mem[v] = ((v + 2) << 12) | PTE_V;               // code 0..3 -> 2..5, read-only
    for (uint32_t v = 8; v < 12; v++)
        mem[v] = ((v + 2) << 12) | PTE_V | PTE_W;       // data 8..11 -> 10..13
    for (uint32_t v = 16; v < 19; v++)
        mem[v] = ((v - 2) << 12) | PTE_V | PTE_W;       // heap 16..18 -> 14..16
    mem[28] = (22u << 12) | PTE_V | PTE_W;              // stack 28..31 -> 22, 23, 28, 29
    mem[29] = (23u << 12) | PTE_V | PTE_W;
    mem[30] = (28u << 12) | PTE_V | PTE_W;
    mem[31] = (29u << 12) | PTE_V | PTE_W | PTE_A | PTE_D;
    mem[24] = 0x7000;                                   // V = 0, W = 0
    pagetable_t pt = {mem, 32};

    is(translate(&pt, va(0, 0x123), 0), 0x2123, "read vpn 0 offset 0x123");
    is(translate(&pt, va(3, 0xFFF), 0), 0x5FFF, "read vpn 3 offset 0xFFF");
    is(translate(&pt, va(9, 0x10), 1), 0xB010, "write vpn 9 offset 0x10");
    is(translate(&pt, va(18, 0x800), 1), 0x10800, "write vpn 18 offset 0x800");
    is(translate(&pt, va(31, 0xFF), 1), 0x1D0FF, "write vpn 31 offset 0xFF: ppn = pte >> 12, flags dropped");
    is(translate(&pt, va(31, 0), 1), 0x1D000, "write vpn 31 offset 0: A and D must not reach the address");
    is(translate(&pt, va(30, 0), 0), 0x1C000, "read vpn 30 offset 0");
    is(translate(&pt, va(1, 4), 1), FAULT_PERM, "write vpn 1: code, PTE_W is 0");
    is(translate(&pt, va(5, 0), 0), FAULT_INVALID, "read vpn 5: PTE_V is 0");
    is(translate(&pt, va(20, 0), 1), FAULT_INVALID, "write vpn 20: PTE_V is 0, checked before PTE_W");
    is(translate(&pt, va(32, 0), 0), FAULT_BOUND, "read vpn 32: vpn >= PageTableSize 32");
    is(translate(&pt, va(40, 0x10), 1), FAULT_BOUND, "write vpn 40: vpn >= PageTableSize 32");
    is(translate(&pt, va(1024, 0), 0), FAULT_BOUND, "read vpn 1024: keep all 20 bits of the vpn");
    is(translate(&pt, va(24, 0), 1), FAULT_INVALID, "write vpn 24: V = 0 and W = 0: PTE_V is checked first");
    want(mem[0] == ((2u << 12) | PTE_V), "translate must not change the PTE");
    want(mem[9] == ((11u << 12) | PTE_V | PTE_W), "a write must not change the PTE");
    pagetable_t empty = {0, 0};
    is(translate(&empty, 0, 0), FAULT_BOUND, "size 0, no table: the bound check comes before ptr[vpn]");
    return 0;
}
