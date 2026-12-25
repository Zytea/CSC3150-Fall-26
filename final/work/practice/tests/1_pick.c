#include "fail.h"
#include "answer.c"

static int right(const struct sched_entry *e, int n)
{
    int best = -1;
    for (int i = 0; i < n; i++)
        if (e[i].runnable && (best < 0 || e[i].level < e[best].level ||
            (e[i].level == e[best].level && e[i].order < e[best].order)))
            best = i;
    return best;
}

static void try(struct sched_entry *e, int n)
{
    int ok = right(e, n), got = policy_pick(e, n);
    if (got == ok)
        return;
    printf("want task %d, got %d, with these tasks:", ok, got);
    for (int i = 0; i < n; i++)
        printf(" [%d] %s Q%d order %llu%s", i, e[i].runnable ? "runnable" : "sleeping",
               e[i].level, e[i].order, i < n - 1 ? "," : "");
    fail("%s", "");
}

int main(void)
{
    struct sched_entry none[1] = {{0, 0, 1}};
    struct sched_entry one[2] = {{0, 0, 1}, {1, 1, 9}};
    struct sched_entry level[2] = {{1, 1, 1}, {1, 0, 9}};
    struct sched_entry level2[2] = {{1, 0, 9}, {1, 1, 1}};
    struct sched_entry order[2] = {{1, 0, 9}, {1, 0, 3}};
    struct sched_entry order2[2] = {{1, 1, 3}, {1, 1, 9}};
    struct sched_entry big[2] = {{1, 0, 5000000001ull}, {1, 0, 5000000000ull}};

    want(policy_pick(none, 0) == -1, "no tasks at all (n = 0): return -1, not %d", policy_pick(none, 0));
    try(none, 1);
    try(one, 2);
    try(level, 2);
    try(level2, 2);
    try(order, 2);
    try(order2, 2);
    try(big, 2);
    struct sched_entry zero[1] = {{1, 0, 0}};                   // order 0 is a valid order
    try(zero, 1);
    struct sched_entry wrap[2] = {{1, 0, 4294967296ull}, {1, 0, 1}};   // 2^32: not 32-bit
    try(wrap, 2);

    srand(1);
    for (int round = 0; round < 3000; round++) {
        struct sched_entry e[4];
        int n = 1 + rand() % 4;
        for (int i = 0; i < n; i++) {
            e[i].runnable = rand() % 4 != 0;
            e[i].level = rand() % 2;
            e[i].order = 1 + rand() % 3 * 4 + i;    // all different
        }
        try(e, n);
    }
    return 0;
}
