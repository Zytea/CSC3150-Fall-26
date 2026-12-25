#include "fail.h"
#include "answer.c"

static int right(const struct sched_entry *e, int n)
{
    int best = -1;
    for (int i = 0; i < n; i++)
        if (e[i].runnable && (best < 0 || e[i].left < e[best].left ||
            (e[i].left == e[best].left && e[i].order < e[best].order)))
            best = i;
    return best;
}

static void try(struct sched_entry *e, int n)
{
    struct sched_entry copy[8];
    memcpy(copy, e, n * sizeof e[0]);
    int ok = right(e, n), got = policy_pick(e, n);
    want(memcmp(copy, e, n * sizeof e[0]) == 0, "policy_pick changed the entries");
    if (got == ok)
        return;
    printf("want task %d, got %d, with these tasks:", ok, got);
    for (int i = 0; i < n; i++)
        printf(" [%d] %s, %d left, order %llu%s", i, e[i].runnable ? "runnable" : "sleeping",
               e[i].left, e[i].order, i < n - 1 ? "," : "");
    fail("%s", "");
}

int main(void)
{
    struct sched_entry none[1] = {{0, 0, 1, 5}};
    struct sched_entry left[2] = {{1, 0, 1, 9}, {1, 0, 9, 2}};
    struct sched_entry tie[2] = {{1, 0, 9, 3}, {1, 0, 2, 3}};
    struct sched_entry sleeper[3] = {{1, 0, 5, 7}, {0, 0, 1, 1}, {1, 0, 6, 4}};

    want(policy_pick(none, 0) == -1, "no tasks at all (n = 0): return -1, not %d", policy_pick(none, 0));
    try(none, 1);
    try(left, 2);
    try(tie, 2);
    try(sleeper, 3);

    srand(2);
    for (int round = 0; round < 3000; round++) {
        struct sched_entry e[5];
        int n = 1 + rand() % 5;
        for (int i = 0; i < n; i++) {
            e[i].runnable = rand() % 4 != 0;
            e[i].level = rand() % 2;
            e[i].order = 1 + rand() % 3 * 5 + i;    // all different
            e[i].left = 1 + rand() % 4;             // ties happen
        }
        try(e, n);
    }
    return 0;
}
