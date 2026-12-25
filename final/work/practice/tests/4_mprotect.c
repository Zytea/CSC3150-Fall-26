#include "vm.h"

static struct table table, before, flushed;
static struct proc proc;
static uint64 arg_addr, arg_len;
static int arg_prot, flushes;

struct proc *myproc(void)
{
    return &proc;
}

void argaddr(int i, uint64 *value)
{
    want(i == 0 || i == 1, "%s: argaddr(%d): addr is argument 0, len is 1", now, i);
    *value = i == 0 ? arg_addr : arg_len;
}

void argint(int i, int *value)
{
    want(i == 2, "%s: argint(%d): prot is argument 2", now, i);
    *value = arg_prot;
}

void sfence_vma(void)
{
    flushes++;
    flushed = table;
}

#include "answer.c"

#define RW (PTE_R | PTE_W | PTE_U | PTE_A | PTE_D)

// pages 0 to 5 are mapped, the process ends at sz
static int call(const char *text, uint64 addr, uint64 len, int prot)
{
    now = text;
    arg_addr = addr;
    arg_len = len;
    arg_prot = prot;
    flushes = 0;
    before = table;
    return (int)sys_mprotect();
}

static void setup(void)
{
    fresh();
    memset(&table, 0, sizeof table);
    for (int i = 0; i < 6; i++)
        new_page(&table, i * PGSIZE, i == 2 ? RW | PTE_X : RW);
    table.pte[1] = (table.pte[1] & ~0x3ffULL) | PTE_V | PTE_U | PTE_X | (1ULL << 8);  // X only, no A D
    proc.pagetable = (pagetable_t)&table;
    proc.sz = 6 * PGSIZE;
}

static void refused(const char *text, uint64 addr, uint64 len, int prot)
{
    int r = call(text, addr, len, prot);
    want(memcmp(&before, &table, sizeof table) == 0, "%s: no page may change", now);
    want(r == -1, "%s: want -1, got %d", now, r);
}

static void allowed(const char *text, int first, uint64 len, int npages, int prot, uint64 perm)
{
    setup();
    int r = call(text, first * PGSIZE, len, prot);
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
    allowed("page 1, PROT_READ", 1, PGSIZE, 1, PROT_READ, PTE_R);
    allowed("page 1, PROT_WRITE", 1, PGSIZE, 1, PROT_WRITE, PTE_R | PTE_W);
    allowed("page 1, PROT_EXEC", 1, PGSIZE, 1, PROT_EXEC, PTE_X);
    allowed("page 1, PROT_READ | PROT_EXEC", 1, PGSIZE, 1, PROT_READ | PROT_EXEC, PTE_R | PTE_X);
    allowed("page 1, PROT_READ | PROT_WRITE", 1, PGSIZE, 1, PROT_READ | PROT_WRITE, PTE_R | PTE_W);
    allowed("page 1, prot 0", 1, PGSIZE, 1, 0, 0);
    allowed("page 1, 1 byte", 1, 1, 1, PROT_READ, PTE_R);
    allowed("pages 1 and 2, PGSIZE + 1 bytes", 1, PGSIZE + 1, 2, PROT_READ, PTE_R);
    allowed("page 2, which has R, W and X, to PROT_READ", 2, PGSIZE, 1, PROT_READ, PTE_R);
    allowed("all 6 pages up to p->sz", 0, 6 * PGSIZE, 6, PROT_READ, PTE_R);
    setup();
    proc.sz = 5 * PGSIZE + 1;
    int r = call("page 5 starts below p->sz = 0x5001", 5 * PGSIZE, 1, PROT_READ);
    want(r == 0, "%s: want 0, got %d: a page below p->sz may change", now, r);
    setup();
    proc.sz = 5 * PGSIZE + 1;
    r = call("page 5, len 2, p->sz = 0x5001: the page test, not the byte test", 5 * PGSIZE, 2, PROT_READ);
    want(r == 0, "%s: want 0, got %d: a page below p->sz may change", now, r);

    setup();
    refused("addr is not page-aligned", PGSIZE + 8, 8, PROT_READ);
    refused("len is 0", PGSIZE, 0, PROT_READ);
    refused("addr + len wraps around", (uint64)0 - PGSIZE, 2 * PGSIZE, PROT_READ);
    refused("prot = 8, an unknown bit", PGSIZE, PGSIZE, 8);
    refused("prot = PROT_READ | 8, an unknown bit", PGSIZE, PGSIZE, PROT_READ | 8);
    refused("PROT_WRITE | PROT_EXEC", PGSIZE, PGSIZE, PROT_WRITE | PROT_EXEC);
    refused("PROT_READ | PROT_WRITE | PROT_EXEC", PGSIZE, PGSIZE, PROT_READ | PROT_WRITE | PROT_EXEC);
    refused("prot = 16, an unknown bit", PGSIZE, PGSIZE, 16);
    refused("addr + len wraps to addr itself", PGSIZE, (uint64)-1, PROT_READ);

    proc.sz = 4 * PGSIZE;
    refused("page 4 starts at p->sz", 3 * PGSIZE, 2 * PGSIZE, PROT_READ);
    refused("page 5 is above p->sz", 5 * PGSIZE, PGSIZE, PROT_READ);
    setup();
    table.pte[3] &= ~PTE_V;
    refused("page 3 is not valid (no PTE_V)", PGSIZE, 4 * PGSIZE, PROT_READ);
    setup();
    table.pte[3] &= ~PTE_U;
    refused("page 3 is not a user page (no PTE_U)", PGSIZE, 4 * PGSIZE, PROT_READ);
    setup();
    table.va[3] = 99 * PGSIZE;
    refused("page 3 has no PTE at all (walk returns 0)", PGSIZE, 4 * PGSIZE, PROT_READ);
    return 0;
}
