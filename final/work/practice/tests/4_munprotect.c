#include "vm.h"

static struct table table, before, flushed;
static struct proc proc;
static uint64 arg_addr, arg_len;
static int flushes;

struct proc *myproc(void)
{
    return &proc;
}

void argaddr(int i, uint64 *value)
{
    *value = i == 0 ? arg_addr : arg_len;
}

void sfence_vma(void)
{
    flushes++;
    flushed = table;
}

#include "answer.c"

#define RW (PTE_R | PTE_W | PTE_U | PTE_A | PTE_D)

// pages 0 to 5 are mapped, the process ends at sz
static int call(const char *text, uint64 addr, uint64 len)
{
    now = text;
    arg_addr = addr;
    arg_len = len;
    flushes = 0;
    before = table;
    return (int)sys_munprotect();
}

static void setup(void)
{
    fresh();
    memset(&table, 0, sizeof table);
    for (int i = 0; i < 6; i++)
        new_page(&table, i * PGSIZE, i == 2 ? RW | PTE_X : RW);
    proc.pagetable = (pagetable_t)&table;
    proc.sz = 6 * PGSIZE;
}

static void refused(const char *text, uint64 addr, uint64 len)
{
    int r = call(text, addr, len);
    want(memcmp(&before, &table, sizeof table) == 0, "%s: no page may change", now);
    want(r == -1, "%s: want -1, got %d", now, r);
}

static void allowed(const char *text, int first, uint64 len, int npages, uint64 perm)
{
    setup();
    int r = call(text, first * PGSIZE, len);
    want(r == 0, "%s: want 0, got %d", now, r);
    for (int i = 0; i < 6; i++) {
        pte_t old = before.pte[i], new = table.pte[i], rwx = PTE_R | PTE_W | PTE_X;
        if (i < first || i >= first + npages) {
            want(old == new, "%s: page %d is not in the range, it must stay", now, i);
            continue;
        }
        want((new & rwx) == perm, "%s: page %d: want %s%s%s, got %s%s%s", now, i,
             perm & PTE_R ? "R" : "-", perm & PTE_W ? "W" : "-", perm & PTE_X ? "X" : "-",
             new & PTE_R ? "R" : "-", new & PTE_W ? "W" : "-", new & PTE_X ? "X" : "-");
        want((old & ~rwx) == (new & ~rwx), "%s: page %d: the other PTE bits must stay", now, i);
    }
    want(flushes > 0, "%s: flush the TLB (sfence_vma)", now);
    want(memcmp(&flushed, &table, sizeof table) == 0, "%s: flush the TLB after the last change", now);
}

int main(void)
{
    uint64 rw = PTE_R | PTE_W;

    allowed("page 1", 1, PGSIZE, 1, rw);
    allowed("page 1, 1 byte", 1, 1, 1, rw);
    allowed("pages 1 and 2, PGSIZE + 1 bytes", 1, PGSIZE + 1, 2, rw);
    allowed("page 2, which has R, W and X: X goes", 2, PGSIZE, 1, rw);
    allowed("all 6 pages up to p->sz", 0, 6 * PGSIZE, 6, rw);

    setup();
    table.pte[1] &= ~(PTE_R | PTE_W);
    before = table;
    now = "page 1 was PROT_NONE";
    want(call(now, PGSIZE, PGSIZE) == 0, "%s: want 0", now);
    want((table.pte[1] & (PTE_R | PTE_W | PTE_X)) == rw, "%s: want RW-", now);

    setup();
    refused("addr is not page-aligned", PGSIZE + 8, 8);
    refused("len is 0", PGSIZE, 0);
    refused("addr + len wraps around", (uint64)0 - PGSIZE, 2 * PGSIZE);

    proc.sz = 4 * PGSIZE;
    refused("page 4 starts at p->sz", 3 * PGSIZE, 2 * PGSIZE);
    refused("page 5 is above p->sz", 5 * PGSIZE, PGSIZE);
    setup();
    table.pte[3] &= ~PTE_V;
    refused("page 3 is not valid (no PTE_V)", PGSIZE, 4 * PGSIZE);
    setup();
    table.pte[3] &= ~PTE_U;
    refused("page 3 is not a user page (no PTE_U)", PGSIZE, 4 * PGSIZE);
    setup();
    table.va[3] = 99 * PGSIZE;
    refused("page 3 has no PTE at all (walk returns 0)", PGSIZE, 4 * PGSIZE);
    return 0;
}
