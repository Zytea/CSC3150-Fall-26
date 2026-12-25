#include "6_xv6_fake.h"
#include "answer.c"

static int heap(uint64 sz)
{
    proc[1].heapbase = 0x4000;              // exec ended with p->sz = 0x4000
    proc[1].sz = sz;                        // sbrk changes p->sz by exactly n
    int r = (int)sys_heapSize();
    nolocks();
    return r;
}

int main(void)
{
    fresh("q3testcase1: no sbrk call after exec");
    int r = heap(0x4000);
    want(fetched > 0, "not started");
    want(r == 0, "%s: rule 1: want 0, got %d", now, r);

    fresh("q3testcase2: sbrk(1024)");
    r = heap(0x4000 + 1024);
    want(r == 1024, "%s: bytes as passed to sbrk, not pages: want 1024, got %d", now, r);

    fresh("q3testcase3: sbrk(1024), sbrk(4096), sbrk(0)");
    r = heap(0x4000 + 5120);
    want(r == 5120, "%s: want 5120, got %d", now, r);

    fresh("q3testcase4: then sbrk(-1024), sbrk(-2048)");
    r = heap(0x4000 + 4096);
    want(r == 4096, "%s: a shrink counts: want 4096, got %d", now, r);
    r = heap(0x4000 + 2048);
    want(r == 2048, "%s: want 2048, got %d", now, r);

    fresh("a forked child: its own heapbase 0x3000, sz 0x6000");
    proc[2] = proc[1];
    proc[2].pid = 3;
    proc[2].parent = &proc[1];
    proc[2].heapbase = 0x3000;
    proc[2].sz = 0x6000;
    cur = &proc[2];
    r = (int)sys_heapSize();
    want(r == 0x3000, "%s: the caller's own p->sz - p->heapbase: want 12288, got %d", now, r);
    return 0;
}
