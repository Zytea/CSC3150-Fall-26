#include "vm.h"
#include "answer.c"

static struct table table;
#define PT ((pagetable_t)&table)
#define SZ (8 * PGSIZE)

// `pages` stack pages are mapped, and page 0 of the heap
static void setup(int pages)
{
    fresh();
    memset(&table, 0, sizeof table);
    new_page(&table, 0, PTE_R | PTE_W | PTE_U);
    for (int i = 1; i <= pages; i++)
        new_page(&table, STACK_TOP - i * PGSIZE, PTE_R | PTE_W | PTE_U);
}

static void adds(const char *text, uint64 va)
{
    now = text;
    int n = table.n, used = pages_in_use();
    uint64 page = PGROUNDDOWN(va);
    uint64 mem = vmfault(PT, SZ, va, 1);

    want(mem != 0, "%s: allowed, but vmfault returns 0", now);
    want(table.n == n + 1 && ismapped(PT, page), "%s: the page of va must be mapped", now);
    want(pages_in_use() == used + 1, "%s: it takes one new page", now);
    pte_t pte = *walk(PT, page, 0);
    want(PTE2PA(pte) == mem, "%s: return the address of the new page", now);
    want(PTE_FLAGS(pte) == (PTE_V | PTE_R | PTE_W | PTE_U), "%s: the page needs R, W and U", now);
    for (int i = 0; i < PGSIZE; i++)
        want(((char *)mem)[i] == 0, "%s: byte %d of the new page is not 0", now, i);
}

static void refuses(const char *text, uint64 va)
{
    now = text;
    int n = table.n, used = pages_in_use();
    uint64 mem = vmfault(PT, SZ, va, 1);
    want(mem == 0, "%s: not allowed, return 0", now);
    want(table.n == n, "%s: nothing may be mapped", now);
    want(pages_in_use() == used, "%s: the new page is lost: give it back with kfree", now);
}

int main(void)
{
    setup(1);
    adds("va in the heap", 3 * PGSIZE + 100);
    adds("va is the last byte of the heap", SZ - 1);
    refuses("va is psz, the first byte above the heap", SZ);
    refuses("va between the heap and the stack", STACK_LIMIT - PGSIZE);
    refuses("va in the heap, mapped already", 100);
    refuses("va in the stack, mapped already", STACK_TOP - 8);
    refuses("va two pages below the only stack page", STACK_TOP - 3 * PGSIZE + 8);
    adds("va right below the only stack page", STACK_TOP - PGSIZE - 8);
    adds("va right below 2 stack pages", STACK_TOP - 3 * PGSIZE);
    refuses("va two pages below 3 stack pages", STACK_TOP - 5 * PGSIZE);
    new_page(&table, STACK_TOP + PGSIZE, PTE_R | PTE_U);
    refuses("va is STACK_TOP, above the stack", STACK_TOP);
    refuses("va above the stack", STACK_TOP + 8);

    setup(15);
    adds("va in the last page of the stack area", STACK_LIMIT);
    refuses("the stack is full, va is right below STACK_LIMIT", STACK_LIMIT - 8);

    setup(1);
    now = "a store (read = 0) right below the only stack page";
    want(vmfault(PT, SZ, STACK_TOP - PGSIZE - 8, 0) != 0, "%s: a store grows the stack too", now);
    now = "a store (read = 0) in the heap";
    want(vmfault(PT, SZ, 3 * PGSIZE, 0) != 0, "%s: a store maps a heap page too", now);

    setup(1);
    kalloc_fails = kallocs + 1;
    refuses("kalloc returns 0", 3 * PGSIZE);
    setup(1);
    map_fails = maps + 1;
    refuses("mappages fails", 3 * PGSIZE);
    return 0;
}
