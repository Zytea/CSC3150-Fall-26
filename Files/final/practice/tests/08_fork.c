#include "vm.h"

static struct table parent, child;
static int undone;

void uvmunmap(pagetable_t pagetable, uint64 va, uint64 npages, int free)
{
    want(pagetable == (pagetable_t)&child, "%s: undo the child's pages, not the parent's", now);
    want(va % PGSIZE == 0, "%s: uvmunmap needs the start of a page: xv6 panics", now);
    want(npages < 1000, "%s: uvmunmap: npages counts pages, not bytes", now);
    want(free == 1, "%s: free the physical pages too", now);
    undone = 1;
    for (uint64 i = 0; i < npages; i++) {
        pte_t *pte = walk(pagetable, va + i * PGSIZE, 0);
        if (pte == 0 || (*pte & PTE_V) == 0)
            continue;
        kfree((void *)PTE2PA(*pte));
        *pte = 0;
    }
}

#include "answer.c"

#define RWU (PTE_R | PTE_W | PTE_U)

// pages 0, 1, 4, 5 are mapped, page 2 has no PTE, page 3 has no PTE_V
static void setup(uint64 base)
{
    fresh();
    memset(&parent, 0, sizeof parent);
    memset(&child, 0, sizeof child);
    new_page(&parent, base, PTE_R | PTE_X | PTE_U);
    new_page(&parent, base + PGSIZE, RWU);
    put_pte(&parent, base + 3 * PGSIZE, PTE_R | PTE_W | PTE_U);
    new_page(&parent, base + 4 * PGSIZE, RWU);
    new_page(&parent, base + 5 * PGSIZE, RWU);
    for (int i = 0; i < 6; i++) {
        char *page = i == 2 || i == 3 ? 0 : bytes_at(&parent, base + i * PGSIZE);
        for (int k = 0; page && k < PGSIZE; k++)
            page[k] = (char)(i * 31 + k);
    }
    undone = 0;
}

static int run(uint64 base, int npages)
{
    return uvmcopy((pagetable_t)&parent, (pagetable_t)&child, base, base + npages * PGSIZE);
}

static void copies(const char *text, uint64 base)
{
    now = text;
    setup(base);
    struct table old = parent;
    int r = run(base, 5);
    want(r == 0, "%s: want 0, got %d", now, r);
    want(memcmp(&old, &parent, sizeof old) == 0, "%s: the parent's page table must stay", now);
    for (int i = 0; i < 6; i++) {
        uint64 va = base + i * PGSIZE;
        char *from = bytes_at(&parent, va), *to = bytes_at(&child, va);
        if (i == 2 || i == 3) {
            want(!to, "%s: page %d is not mapped in the parent: skip it", now, i);
            continue;
        }
        if (i == 5) {
            want(!to, "%s: page 5 is at end, it is not included", now);
            continue;
        }
        want(to, "%s: page %d is missing in the child", now, i);
        want(to != from, "%s: page %d: the child needs its own physical page", now, i);
        want(memcmp(from, to, PGSIZE) == 0, "%s: page %d: the contents differ", now, i);
        want(PTE_FLAGS(*walk((pagetable_t)&child, va, 0)) == PTE_FLAGS(*walk((pagetable_t)&parent, va, 0)),
             "%s: page %d: the child needs the same flags", now, i);
    }
    want(pages_in_use() == 4 + 3, "%s: 3 new pages are needed, not %d", now, pages_in_use() - 4);
}

int main(void)
{
    copies("copy pages 0 to 4 from address 0", 0);
    copies("copy 5 pages from STACK_LIMIT", STACK_LIMIT);

    for (int k = 1; k <= 3; k++) {
        for (int stack = 0; stack < 2; stack++) {
            uint64 base = stack ? STACK_LIMIT : 0;
            char text[80];
            now = text;
            sprintf(text, "kalloc fails at page number %d of 3", k);
            setup(base);
            kalloc_fails = kallocs + k;
            want(run(base, 5) == -1, "%s: return -1", now);
            want(pages_in_use() == 4, "%s: %d page(s) copied before are not freed", now, pages_in_use() - 4);

            sprintf(text, "mappages fails at page number %d of 3", k);
            setup(base);
            map_fails = maps + k;
            want(run(base, 5) == -1, "%s: return -1", now);
            want(pages_in_use() == 4, "%s: %d page(s) are not freed", now, pages_in_use() - 4);
        }
    }
    return 0;
}
