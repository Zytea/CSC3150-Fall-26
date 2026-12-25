#include "fail.h"
#include "xv6.h"

static const char *now = "";
static char memory[16][PGSIZE] __attribute__((aligned(4096)));
static int used, kalloc_fails;

void *kalloc(void)
{
    if (kalloc_fails)
        return 0;
    want(used < 16, "%s: far too many new tables", now);
    memset(memory[used], 5, PGSIZE);      // garbage, as in xv6
    return memory[used++];
}

#include "answer.c"

static int index_of(void *pte, void *table)
{
    long long i = (pte_t *)pte - (pte_t *)table;
    return i >= 0 && i < 512 ? (int)i : -1;
}

static void points_to(void *table, int entry, void *next, const char *level)
{
    pte_t got = ((pte_t *)table)[entry];
    for (int i = 0; i < 512; i++)
        if (i != entry)
            want(((pte_t *)table)[i] == 0, "%s: entry %d of the %s table was changed, want entry %d", now, i, level, entry);
    want(got, "%s: entry %d of the %s table is still 0: it must point to the new table", now, entry, level);
    want(PTE2PA(got) == (uint64)next, "%s: entry %d of the %s table does not point to the new table", now, entry, level);
    want(got & PTE_V, "%s: entry %d of the %s table is not valid: PTE_V", now, entry, level);
    want(PTE_FLAGS(got) == PTE_V, "%s: entry %d of the %s table: the only flag is PTE_V", now, entry, level);
}

int main(void)
{
    pagetable_t root;
    pte_t *pte;
    uint64 va = (3ULL << 30) | (5ULL << 21) | (7ULL << 12) | 0x123;

    now = "walk, the table is empty, alloc = 0";
    root = kalloc();
    memset(root, 0, PGSIZE);
    pte = walk(root, va, 0);
    want(used == 1, "%s: it must not make a new table", now);
    want(pte == 0, "%s: want 0", now);

    now = "walk, the table is empty, alloc = 1";
    pte = walk(root, va, 1);
    want(used == 3, "%s: want 2 new tables (level 1, level 0), got %d", now, used - 1);
    for (int i = 0; i < 512; i++)
        want((i == 5 || ((pte_t *)memory[1])[i] == 0) && ((pte_t *)memory[2])[i] == 0,
             "%s: a new table is full of garbage: memset", now);
    points_to(root, 3, memory[1], "level 2");
    points_to(memory[1], 5, memory[2], "level 1");
    want(pte, "%s: it returns 0", now);
    want(index_of(pte, memory[2]) >= 0, "%s: it must return the address of an entry in the level 0 table", now);
    want(index_of(pte, memory[2]) == 7, "%s: want entry 7 of the level 0 table, got entry %d", now, index_of(pte, memory[2]));

    for (int alloc = 0; alloc < 2; alloc++) {
        now = alloc ? "walk, all tables are there, alloc = 1" : "walk, all tables are there, alloc = 0";
        pte = walk(root, va + PGSIZE, alloc);
        want(used == 3, "%s: no new table is needed", now);
        want(index_of(pte, memory[2]) == 8, "%s: want entry 8 of the level 0 table", now);
    }

    now = "walk, alloc = 1, no page is left";
    kalloc_fails = 1;
    pte = walk(root, va + (1ULL << 30), 1);
    want(pte == 0, "%s: want 0", now);
    want(root[4] == 0, "%s: the PTE must stay empty", now);
    kalloc_fails = 0;

    uint64 page = (uint64)memory[9], got;
    ((pte_t *)memory[2])[7] = PA2PTE(page) | PTE_V | PTE_R | PTE_U;
    now = "translate, the page is there for the user";
    got = translate(root, va);
    want(got != page, "%s: the offset 0x123 is missing: + va %% PGSIZE", now);
    want(got, "%s: want its address, got 0", now);
    want(got == page + 0x123, "%s: want 0x%llx (page + offset), got 0x%llx", now, page + 0x123, got);

    now = "translate, the page is there, but PTE_U is 0";
    ((pte_t *)memory[2])[7] = PA2PTE(page) | PTE_V | PTE_R;
    want(translate(root, va) == 0, "%s: want 0", now);

    now = "translate, PTE_V is 0";
    ((pte_t *)memory[2])[7] = PA2PTE(page) | PTE_R | PTE_U;
    want(translate(root, va) == 0, "%s: want 0", now);

    now = "translate, a table is missing";
    want(translate(root, va + (1ULL << 30)) == 0, "%s: want 0", now);
    want(used == 3, "%s: it must not make new tables: alloc = 0", now);
    return 0;
}
