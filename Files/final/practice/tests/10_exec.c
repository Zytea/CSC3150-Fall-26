#include "vm.h"

static struct table table;
#define PT ((pagetable_t)&table)
static int first_map, alloc_fails, copies, copy_fails;

uint64 uvmalloc(pagetable_t pagetable, uint64 from, uint64 to, int perm)
{
    want(pagetable == PT, "%s: uvmalloc: wrong page table", now);
    want(from == STACK_TOP - PGSIZE && to == STACK_TOP,
         "%s: map exactly the top page: from STACK_TOP - PGSIZE to STACK_TOP", now);
    first_map++;
    if (alloc_fails)
        return 0;
    new_page(&table, from, perm | PTE_R | PTE_U);
    return to;
}

// like xv6: a missing page right below the stack is added
int copyout(pagetable_t pagetable, uint64 sz, uint64 va, char *src, uint64 len)
{
    if (++copies == copy_fails)
        return -1;
    for (uint64 i = 0; i < len; i++) {
        uint64 page = PGROUNDDOWN(va + i);
        if (!ismapped(pagetable, page)) {
            if (page < STACK_LIMIT || page >= STACK_TOP || !ismapped(pagetable, page + PGSIZE))
                return -1;
            new_page(&table, page, PTE_R | PTE_W | PTE_U);
        }
        *bytes_at(&table, va + i) = src[i];
    }
    return 0;
}

#include "answer.c"

static uint64 run(const char *text, char **argv)
{
    now = text;
    fresh();
    memset(&table, 0, sizeof table);
    first_map = copies = 0;
    return build_stack(PT, 8 * PGSIZE, argv);
}

static uint64 number_at(uint64 va)
{
    uint64 x;
    char *from = bytes_at(&table, va);
    want(from, "%s: the array of addresses is not where sp points", now);
    memcpy(&x, from, 8);
    return x;
}

static void good(const char *text, char **argv)
{
    uint64 sp = run(text, argv), limit = STACK_TOP;
    uint64 argc = 0, size = 0;

    want(sp != 0, "%s: it must work, but build_stack returns 0", now);
    want(first_map == 1, "%s: map the top page", now);
    want(sp % 16 == 0, "%s: the final sp is not a multiple of 16", now);
    while (argv[argc])
        argc++;
    for (uint64 i = 0; i < argc; i++) {
        uint64 at = number_at(sp + 8 * i);
        want(at >= sp && at < limit, "%s: ustack[%d] must be the address of the string %d", now, (int)i, (int)i);
        want(at % 16 == 0, "%s: string %d does not start at a multiple of 16", now, (int)i);
        want(at + strlen(argv[i]) + 1 <= limit, "%s: string %d overlaps the one above it", now, (int)i);
        want(limit - at < strlen(argv[i]) + 1 + 16, "%s: there is a gap above string %d", now, (int)i);
        for (uint64 k = 0; k <= strlen(argv[i]); k++)
            want(bytes_at(&table, at + k) && *bytes_at(&table, at + k) == argv[i][k],
                 "%s: string %d is wrong at byte %d", now, (int)i, (int)k);
        limit = at;
    }
    want(number_at(sp + 8 * argc) == 0, "%s: the array must end with 0", now);
    size = (argc + 1) * 8;
    want(sp + size <= limit, "%s: the array overlaps the strings", now);
    want(limit - sp < size + 16, "%s: there is a gap above the array", now);
}

int main(void)
{
    static char three[3001], big[4001], fit[4000];
    char *none[] = {0};
    char *echo[] = {"echo", "hi", 0};
    char *even[] = {"a", "123456789012345", "1234567890123456", "", 0};
    char *pages[] = {three, three, three, "x", 0};
    char *many[32] = {0};

    memset(three, 'a', 3000);
    memset(big, 'b', 4000);
    memset(fit, 'c', 3999);
    good("argv = {\"echo\", \"hi\", 0}", echo);
    good("argv = {0}", none);
    good("strings of 1, 15, 16 and 0 characters", even);
    good("three strings of 3000 characters", pages);

    for (int i = 0; i < 31; i++)
        many[i] = big;
    want(run("31 strings of 4000 characters, more than 16 pages", many) == 0,
         "%s: return 0", now);

    // 16 strings of 4000 bytes and one more: how much is left for the array?
    static char rest[1536];
    char *full[18];
    for (int i = 0; i < 16; i++)
        full[i] = fit;
    full[16] = rest;
    full[17] = 0;
    memset(rest, 'd', 1535);
    want(run("the strings fill the stack, no room for the array", full) == 0, "%s: return 0", now);
    memset(rest, 0, 1536);
    memset(rest, 'd', 1391);
    good("strings and array fill the 16 pages exactly", full);

    alloc_fails = 1;
    want(run("uvmalloc fails", echo) == 0, "%s: return 0", now);
    alloc_fails = 0;
    for (copy_fails = 1; copy_fails <= 3; copy_fails++)
        want(run("copyout fails", echo) == 0, "%s: return 0", now);
    return 0;
}
