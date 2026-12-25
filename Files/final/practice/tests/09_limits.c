#include "vm.h"

static struct table table;
static struct proc proc;
static uint64 sp;
static int fails_now, calls;
static uint64 seen_from, seen_to;
static pagetable_t seen_table;
static int seen_perm;

struct proc *myproc(void)
{
    return &proc;
}

uint64 r_sp(void)
{
    return sp;
}

uint64 uvmalloc(pagetable_t pagetable, uint64 from, uint64 to, int perm)
{
    calls++;
    seen_table = pagetable;
    seen_from = from;
    seen_to = to;
    seen_perm = perm;
    return fails_now ? 0 : to;
}

int copyin(pagetable_t pagetable, uint64 sz, char *dst, uint64 va, uint64 len)
{
    calls++;
    want(pagetable == proc.pagetable && sz == proc.sz, "%s: copyin: use p->pagetable and p->sz", now);
    want(va == 0x5000, "%s: copyin must read from addr", now);
    want(len == 8, "%s: copyin must read 8 bytes", now);
    if (fails_now)
        return -1;
    uint64 x = 0x1122334455667788ULL;
    memcpy(dst, &x, 8);
    return 0;
}

void uvmunmap(pagetable_t pagetable, uint64 va, uint64 npages, int free)
{
    calls++;
    want(pagetable == proc.pagetable, "%s: use pagetable", now);
    want(va == STACK_LIMIT, "%s: start at STACK_LIMIT", now);
    want(npages == MAX_STACK_PAGES, "%s: unmap MAX_STACK_PAGES pages, not %d", now, (int)npages);
    want(free == 1, "%s: free the physical pages too (1)", now);
}

#include "answer.c"

int main(void)
{
    uint64 x = 0;
    int r;

    proc.pagetable = (pagetable_t)&table;

    now = "grow_lazy, 100 bytes";
    proc.sz = 5 * PGSIZE;
    r = grow_lazy(&proc, 100);
    want(r == 0 && proc.sz == 5 * PGSIZE + 100, "%s: want 0 and a heap 100 bytes longer", now);
    want(calls == 0, "%s: lazy: map nothing", now);
    now = "grow_lazy exactly to STACK_LIMIT";
    proc.sz = STACK_LIMIT - 100;
    r = grow_lazy(&proc, 100);
    want(r == 0 && proc.sz == STACK_LIMIT, "%s: want 0 and p->sz = STACK_LIMIT", now);
    now = "grow_lazy 1 byte beyond STACK_LIMIT";
    r = grow_lazy(&proc, 1);
    want(r == -1 && proc.sz == STACK_LIMIT, "%s: want -1 and the old p->sz", now);

    now = "grow_eager, 100 bytes";
    proc.sz = 5 * PGSIZE;
    r = grow_eager(&proc, 100);
    want(calls == 1 && seen_table == proc.pagetable, "%s: call uvmalloc on p->pagetable", now);
    want(seen_from == 5 * PGSIZE && seen_to == 5 * PGSIZE + 100,
         "%s: map from the old end of the heap to the new end", now);
    want(seen_perm == PTE_W, "%s: the pages must be writable (PTE_W)", now);
    want(r == 0 && proc.sz == 5 * PGSIZE + 100, "%s: want 0 and a heap 100 bytes longer", now);
    now = "grow_eager, uvmalloc fails";
    fails_now = 1;
    r = grow_eager(&proc, 100);
    want(r == -1 && proc.sz == 5 * PGSIZE + 100, "%s: want -1 and the old p->sz", now);
    fails_now = 0;
    now = "grow_eager exactly to STACK_LIMIT";
    proc.sz = STACK_LIMIT - 100;
    r = grow_eager(&proc, 100);
    want(r == 0 && proc.sz == STACK_LIMIT, "%s: want 0 and p->sz = STACK_LIMIT", now);
    now = "grow_eager 1 byte beyond STACK_LIMIT";
    calls = 0;
    r = grow_eager(&proc, 1);
    want(r == -1 && proc.sz == STACK_LIMIT && calls == 0, "%s: want -1, nothing mapped", now);

    now = "fetchaddr(0x5000)";
    calls = 0;
    r = fetchaddr(0x5000, &x);
    want(calls == 1, "%s: call copyin", now);
    want(r == 0 && x == 0x1122334455667788ULL, "%s: want 0 and the 8 bytes in *ip", now);
    now = "fetchaddr, copyin fails";
    fails_now = 1;
    want(fetchaddr(0x5000, &x) == -1, "%s: return -1", now);
    fails_now = 0;
    now = "fetchaddr(2^64 - 4): addr + 8 wraps around";
    calls = 0;
    r = fetchaddr((uint64)0 - 4, &x);
    want(r == -1 && calls == 0, "%s: return -1 before copyin", now);

    for (int n = 0; n <= 16; n++) {
        char text[60];
        sprintf(text, "stack_bottom, %d stack page(s) mapped", n);
        now = text;
        fresh();
        memset(&table, 0, sizeof table);
        new_page(&table, STACK_LIMIT - PGSIZE, PTE_R);     // not a stack page
        for (int i = 1; i <= n; i++)
            new_page(&table, STACK_TOP - i * PGSIZE, PTE_R | PTE_W | PTE_U);
        uint64 bottom = stack_bottom(proc.pagetable);
        want(bottom <= STACK_TOP && (STACK_TOP - bottom) / PGSIZE == n && bottom % PGSIZE == 0,
             "%s: want STACK_TOP - %d pages, got STACK_TOP - %d pages", now, n,
             (int)((long long)(STACK_TOP - bottom) / PGSIZE));
    }

    now = "free_stack";
    calls = 0;
    free_stack(proc.pagetable);
    want(calls == 1, "%s: call uvmunmap once", now);

    now = "touch_guard";
    memset(memory, 0x5A, sizeof memory);
    sp = (uint64)&memory[7][1000];
    touch_guard();
    want(memcmp(memory[7], memory[8], PGSIZE) == 0, "%s: the write goes to the stack page itself", now);
    want(memcmp(memory[6], memory[8], PGSIZE) != 0, "%s: write one byte to the page below the stack page", now);
    want(memcmp(memory[5], memory[8], PGSIZE) == 0, "%s: the write goes one page too low", now);
    return 0;
}
