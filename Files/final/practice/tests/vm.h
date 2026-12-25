// pretend physical memory and page tables behind fake/xv6.h
#include "fail.h"
#include "xv6.h"

static const char *now = "";

#define NPAGES 64
static char memory[NPAGES][PGSIZE] __attribute__((aligned(4096)));
static int in_use[NPAGES];
static int kallocs, kalloc_fails;         // kalloc number kalloc_fails returns 0
static int maps, map_fails;               // mappages number map_fails returns -1

struct table {
    uint64 va[NPAGES];
    pte_t pte[NPAGES];
    int n;
};
#define T(pagetable) ((struct table *)(pagetable))

static int pages_in_use(void)
{
    int n = 0;
    for (int i = 0; i < NPAGES; i++)
        n += in_use[i];
    return n;
}

static void fresh(void)
{
    memset(in_use, 0, sizeof in_use);
    kallocs = kalloc_fails = maps = map_fails = 0;
}

void *kalloc(void)
{
    if (++kallocs == kalloc_fails)
        return 0;
    for (int i = 0; i < NPAGES; i++) {
        if (!in_use[i]) {
            in_use[i] = 1;
            memset(memory[i], 5, PGSIZE);     // garbage, as in xv6
            return memory[i];
        }
    }
    return 0;
}

void kfree(void *mem)
{
    long long i = ((char *)mem - memory[0]) / PGSIZE;
    want(mem && i >= 0 && i < NPAGES && mem == memory[i], "%s: kfree needs the address kalloc returned", now);
    want(in_use[i], "%s: the same page is freed twice", now);
    in_use[i] = 0;
}

pte_t *walk(pagetable_t pagetable, uint64 va, int alloc)
{
    struct table *t = T(pagetable);
    want(va < MAXVA, "%s: walk with an address above MAXVA: xv6 panics", now);
    want(alloc == 0, "%s: walk with alloc = 1 makes new page-table pages. Only look: 0", now);
    for (int i = 0; i < t->n; i++)
        if (t->va[i] == PGROUNDDOWN(va))
            return &t->pte[i];
    return 0;
}

int ismapped(pagetable_t pagetable, uint64 va)
{
    struct table *t = T(pagetable);
    for (int i = 0; i < t->n; i++)
        if (t->va[i] == PGROUNDDOWN(va))
            return (t->pte[i] & PTE_V) != 0;
    return 0;
}

static void put_pte(struct table *t, uint64 va, pte_t pte)
{
    int i = 0;
    while (i < t->n && t->va[i] != va)
        i++;
    if (i == t->n)
        t->n++;
    want(t->n <= NPAGES, "%s: far too many pages are mapped", now);
    t->va[i] = va;
    t->pte[i] = pte;
}

int mappages(pagetable_t pagetable, uint64 va, uint64 size, uint64 mem, int perm)
{
    want(va % PGSIZE == 0, "%s: mappages needs the start of a page: xv6 panics", now);
    want(size == PGSIZE, "%s: map one page: size PGSIZE", now);
    want(mem % PGSIZE == 0 && mem != 0, "%s: mappages needs the address kalloc returned", now);
    want(!ismapped(pagetable, va), "%s: this page is mapped already: xv6 panics (remap)", now);
    if (++maps == map_fails)
        return -1;
    put_pte(T(pagetable), va, PA2PTE(mem) | perm | PTE_V);
    return 0;
}

static void new_page(struct table *t, uint64 va, int perm)
{
    put_pte(t, va, PA2PTE(kalloc()) | perm | PTE_V);
}

static char *bytes_at(struct table *t, uint64 va)
{
    pte_t *pte = walk((pagetable_t)t, va, 0);
    if (pte == 0 || (*pte & PTE_V) == 0)
        return 0;
    return (char *)PTE2PA(*pte) + va % PGSIZE;
}
