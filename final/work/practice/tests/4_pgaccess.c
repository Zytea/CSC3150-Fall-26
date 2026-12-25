#include "vm.h"

static struct table table, before, flushed;
static struct proc proc;
static uint64 arg_base, arg_mask, copied, copied_to;
static int arg_n, flushes, copies;

struct proc *myproc(void)
{
    return &proc;
}

void argaddr(int i, uint64 *value)
{
    want(i == 0 || i == 2, "%s: argaddr(%d): addr is 0, mask is 2", now, i);
    *value = i == 0 ? arg_base : arg_mask;
}

void argint(int i, int *value)
{
    want(i == 1, "%s: argint(%d): n is argument 1", now, i);
    *value = arg_n;
}

void sfence_vma(void)
{
    flushes++;
    flushed = table;
}

int copyout(pagetable_t pagetable, uint64 sz, uint64 va, char *src, uint64 len)
{
    want(pagetable == proc.pagetable && sz == proc.sz, "%s: copyout(p->pagetable, p->sz, ...)", now);
    want(len == sizeof(uint64), "%s: copy the whole uint64 mask: len 8, got %llu", now, len);
    copies++;
    copied_to = va;
    memcpy(&copied, src, sizeof(uint64));
    return 0;
}

#include "answer.c"

#define PERM (PTE_R | PTE_W | PTE_U)

static void call(const char *text, uint64 base, int n, uint64 want_mask)
{
    now = text;
    arg_base = base;
    arg_n = n;
    arg_mask = 0x5000;
    flushes = copies = 0;
    before = table;
    uint64 r = sys_pgaccess();
    want(r == 0, "%s: want 0 (what copyout returns), got %llu", now, r);
    want(copies == 1 && copied_to == 0x5000, "%s: copyout the mask once to argument 2", now);
    want(copied == want_mask, "%s: want mask 0x%llx, got 0x%llx", now, want_mask, copied);
    for (int i = 0; i < table.n; i++) {
        int in = table.va[i] >= base && table.va[i] < base + (uint64)n * PGSIZE;
        pte_t want_pte = in ? before.pte[i] & ~PTE_A : before.pte[i];
        want(table.pte[i] == want_pte, "%s: page at 0x%llx: %s", now, table.va[i],
             in ? "clear PTE_A only" : "not in the range, it must stay");
    }
    want(flushes > 0, "%s: flush the TLB (sfence_vma)", now);
    want(memcmp(&flushed, &table, sizeof table) == 0, "%s: flush after the last change", now);
}

int main(void)
{
    // pages 0 to 5 and 40; A on pages 1, 3, 40; page 4 has no PTE
    fresh();
    for (int i = 0; i < 6; i++)
        new_page(&table, i * PGSIZE, PERM | (i == 1 || i == 3 ? PTE_A | PTE_D : 0));
    new_page(&table, 40 * PGSIZE, PERM | PTE_A);
    table.va[4] = 99 * PGSIZE;
    proc.pagetable = (pagetable_t)&table;
    proc.sz = 41 * PGSIZE;

    call("pages 0 to 5, A on 1 and 3", 0, 6, 0xA);
    call("again: A was cleared", 0, 6, 0);
    table.pte[1] |= PTE_A;
    table.pte[2] |= PTE_A;
    call("base = page 2, n = 1: only page 2, bit 0", 2 * PGSIZE, 1, 0x1);
    call("pages 0 to 40: page 1 is bit 1, page 40 is bit 40", 0, 41, 0x2 | (1ULL << 40));
    return 0;
}
