#include "6_xv6_fake.h"
#include "answer.c"

static int *ud = (int *)umem;               // the user's array, at UBASE

static int desc(int pid)
{
    args[0] = pid;
    args[1] = 64;
    args[2] = UBASE;
    memset(umem, 0, sizeof(umem));
    int r = (int)sys_getDescendants();
    nolocks();
    return r;
}

static int listed(int n, int pid)
{
    for (int i = 0; i < n; i++)
        if (ud[i] == pid)
            return 1;
    return 0;
}

static void expect(int pid, int total, const int *want_pids, const char *rule)
{
    int r = desc(pid);
    want(r == total, "%s: getDescendants(%d): %s: want %d, got %d", now, pid, rule, total, r);
    for (int i = 0; i < total; i++)
        want(listed(total, want_pids[i]), "%s: getDescendants(%d): pid %d not in descendants[0 .. %d]", now, pid, want_pids[i], total - 1);
}

int main(void)
{
    fresh("testcase 1, 2: the caller (pid 2) has 3 children 3, 4, 5");
    mk(2, 3, &proc[1], SLEEPING);
    mk(3, 4, &proc[1], RUNNABLE);
    mk(4, 5, &proc[1], ZOMBIE);
    mk(5, 6, &proc[0], SLEEPING);           // a child of init, not of pid 2
    int r = desc(2);
    want(fetched > 0, "not started");
    int w1[] = {2, 3, 4, 5};
    expect(2, 4, w1, "rule 1: itself + 3 children");
    int w2[] = {4};
    expect(4, 1, w2, "rule 1: a leaf has 1, itself");

    fresh("testcase 3: A (2) -> B (3), C (4); B -> D (5), E (6)");
    mk(5, 3, &proc[1], SLEEPING);           // slots out of order on purpose
    mk(2, 4, &proc[1], SLEEPING);
    mk(4, 5, &proc[5], SLEEPING);
    mk(3, 6, &proc[5], RUNNING);
    int w3[] = {2, 3, 4, 5, 6};
    expect(2, 5, w3, "rule 1: grandchildren too");
    int w4[] = {3, 5, 6};
    expect(3, 3, w4, "rule 1: of the given pid, not of the caller");
    int w5[] = {1, 2, 3, 4, 5, 6};
    expect(1, 6, w5, "init: every process");

    fresh("no process 99");
    r = desc(99);
    want(r == -1, "%s: rule 3: no such pid: want -1, got %d", now, r);
    r = desc(0);
    want(r == -1, "%s: rule 3: pid 0 (free slots have pid 0): want -1, got %d", now, r);
    return 0;
}
