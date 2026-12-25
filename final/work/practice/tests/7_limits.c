#include "vm.h"

static struct table table, other;
static struct proc proc;
static int fails_now, allocs, deallocs, copyins, frees;
static uint64 seen_from, seen_to, seen_va;
static int seen_perm;
static int unmaps;
static uint64 unmap_va[8], unmap_n[8];
static int unmap_free[8], unmap_before_free[8];

struct proc *myproc(void)
{
    return &proc;
}

uint64 uvmalloc(pagetable_t pagetable, uint64 from, uint64 to, int perm)
{
    allocs++;
    want(pagetable == proc.pagetable, "%s: uvmalloc: use p->pagetable", now);
    seen_from = from;
    seen_to = to;
    seen_perm = perm;
    return fails_now ? 0 : to;
}

uint64 uvmdealloc(pagetable_t pagetable, uint64 oldsz, uint64 newsz)
{
    deallocs++;
    want(pagetable == proc.pagetable, "%s: uvmdealloc: use p->pagetable", now);
    seen_from = oldsz;
    seen_to = newsz;
    if (newsz >= oldsz)                         // xv6: nothing to free
        return oldsz;
    return newsz;
}

int copyin(pagetable_t pagetable, uint64 sz, char *dst, uint64 va, uint64 len)
{
    copyins++;
    want(pagetable == proc.pagetable && sz == proc.sz, "%s: copyin: use p->pagetable and p->sz", now);
    want(len == 8, "%s: copyin must read 8 bytes", now);
    seen_va = va;
    if (fails_now)
        return -1;
    uint64 x = 0x1122334455667788ULL;
    memcpy(dst, &x, 8);
    return 0;
}

void uvmunmap(pagetable_t pagetable, uint64 va, uint64 npages, int free)
{
    want(pagetable == (pagetable_t)&table, "%s: uvmunmap: use the argument pagetable, not myproc()'s", now);
    want(unmaps < 8, "%s: too many uvmunmap calls", now);
    unmap_va[unmaps] = va;
    unmap_n[unmaps] = npages;
    unmap_free[unmaps] = free;
    unmap_before_free[unmaps] = frees == 0;
    unmaps++;
}

void uvmfree(pagetable_t pagetable, uint64 sz)
{
    want(pagetable == (pagetable_t)&table && sz == 7 * PGSIZE, "%s: uvmfree(pagetable, sz)", now);
    frees++;
}

#include "answer.c"

static void reset(const char *text, uint64 sz)
{
    now = text;
    proc.sz = sz;
    fails_now = allocs = deallocs = copyins = frees = unmaps = 0;
}

static void fetch_ok(const char *text, uint64 addr)
{
    uint64 x = 0;
    reset(text, 8 * PGSIZE);
    int r = fetchaddr(addr, &x);
    want(copyins == 1 && seen_va == addr, "%s: copyin 8 bytes from addr", now);
    want(r == 0 && x == 0x1122334455667788ULL, "%s: want 0 and the 8 bytes in *ip", now);
}

static void fetch_bad(const char *text, uint64 addr)
{
    uint64 x = 0;
    reset(text, 8 * PGSIZE);
    int r = fetchaddr(addr, &x);
    want(r == -1 && copyins == 0, "%s: return -1 before copyin", now);
}

int main(void)
{
    int r;

    proc.pagetable = (pagetable_t)&table;

    reset("growproc(100)", 5 * PGSIZE);
    r = growproc(100);
    want(allocs == 1 && seen_from == 5 * PGSIZE && seen_to == 5 * PGSIZE + 100,
         "%s: uvmalloc from the old end of the heap to the new end", now);
    want(seen_perm == PTE_W, "%s: the pages must be writable (PTE_W)", now);
    want(r == 0 && proc.sz == 5 * PGSIZE + 100, "%s: want 0 and a heap 100 bytes longer", now);
    reset("growproc, uvmalloc fails", 5 * PGSIZE);
    fails_now = 1;
    r = growproc(100);
    want(r == -1 && proc.sz == 5 * PGSIZE, "%s: want -1 and the old p->sz", now);
    reset("growproc exactly to STACK_LIMIT", STACK_LIMIT - 100);
    r = growproc(100);
    want(r == 0 && proc.sz == STACK_LIMIT, "%s: want 0 and p->sz = STACK_LIMIT", now);
    reset("growproc 1 byte beyond STACK_LIMIT", STACK_LIMIT);
    r = growproc(1);
    want(r == -1 && proc.sz == STACK_LIMIT && allocs == 0, "%s: want -1, nothing mapped", now);
    reset("growproc(101) from STACK_LIMIT - 100", STACK_LIMIT - 100);
    r = growproc(101);
    want(r == -1 && proc.sz == STACK_LIMIT - 100 && allocs == 0, "%s: test sz + n, the new end", now);
    reset("growproc(-PGSIZE)", 5 * PGSIZE);
    r = growproc(-PGSIZE);
    want(deallocs == 1 && seen_from == 5 * PGSIZE && seen_to == 4 * PGSIZE,
         "%s: uvmdealloc from p->sz to p->sz + n", now);
    want(r == 0 && proc.sz == 4 * PGSIZE, "%s: want 0 and p->sz = the new end", now);
    reset("growproc(-3 pages) with p->sz 2 pages", 2 * PGSIZE);
    r = growproc(-3 * PGSIZE);
    want(r == 0 && proc.sz == 2 * PGSIZE, "%s: sz + n wraps: p->sz = uvmdealloc's result", now);

    fetch_ok("fetchaddr(0x5000), in the heap", 0x5000);
    fetch_ok("fetchaddr(p->sz - 8), the last 8 bytes of the heap", 8 * PGSIZE - 8);
    fetch_bad("fetchaddr(p->sz - 4): 4 bytes above the heap", 8 * PGSIZE - 4);
    fetch_bad("fetchaddr(p->sz - 7): 1 byte above the heap", 8 * PGSIZE - 7);
    fetch_bad("fetchaddr(p->sz): above the heap", 8 * PGSIZE);
    fetch_bad("fetchaddr(STACK_LIMIT - 8): below the window", STACK_LIMIT - 8);
    fetch_bad("fetchaddr(STACK_LIMIT - 1): 7 bytes below the window", STACK_LIMIT - 1);
    fetch_ok("fetchaddr(STACK_LIMIT)", STACK_LIMIT);
    fetch_ok("fetchaddr(STACK_TOP - 8)", STACK_TOP - 8);
    fetch_bad("fetchaddr(STACK_TOP - 4): 4 bytes above the window", STACK_TOP - 4);
    fetch_bad("fetchaddr(STACK_TOP - 7): 1 byte above the window", STACK_TOP - 7);
    fetch_bad("fetchaddr(STACK_TOP)", STACK_TOP);
    fetch_bad("fetchaddr(USYSCALL)", USYSCALL);
    fetch_bad("fetchaddr(2^64 - 4): addr + 8 wraps around", (uint64)0 - 4);
    reset("fetchaddr, copyin fails", 8 * PGSIZE);
    fails_now = 1;
    uint64 x;
    want(fetchaddr(0x5000, &x) == -1, "%s: return -1", now);

    reset("proc_freepagetable of another process (kwait frees a child)", 7 * PGSIZE);
    proc.pagetable = (pagetable_t)&other;
    proc_freepagetable((pagetable_t)&table, 7 * PGSIZE);
    want(frees == 1, "%s: call uvmfree once", now);
    want(unmaps == 4, "%s: call uvmunmap 4 times, not %d", now, unmaps);
    int stack = 0;
    for (int i = 0; i < unmaps; i++) {
        want(unmap_before_free[i], "%s: uvmunmap before uvmfree: uvmfree frees the page tables", now);
        for (int j = 0; j < i; j++)
            want(unmap_va[i] != unmap_va[j], "%s: the same page unmapped twice: one of the 4 is missing", now);
        if (unmap_va[i] == STACK_LIMIT) {
            stack = 1;
            want(unmap_n[i] == MAX_STACK_PAGES, "%s: unmap MAX_STACK_PAGES pages, not %d", now, (int)unmap_n[i]);
            want(unmap_free[i] == 1, "%s: free the stack pages too (1)", now);
        } else {
            want(unmap_va[i] == USYSCALL || unmap_va[i] == TRAMPOLINE || unmap_va[i] == TRAPFRAME,
                 "%s: unexpected uvmunmap", now);
            want(unmap_n[i] == 1 && unmap_free[i] == 0, "%s: the fixed pages: 1 page, not freed", now);
        }
    }
    want(stack, "%s: unmap the stack window from STACK_LIMIT", now);
    return 0;
}
