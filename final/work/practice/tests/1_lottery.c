#include "fail.h"
#include "answer.c"

static void try(struct sched_entry *e, int n, int winner)
{
    // the right answer: give out the tickets one by one
    int ok = -1, ticket = 0;
    for (int i = 0; i < n && ok < 0; i++)
        for (int k = 0; e[i].runnable && k < e[i].tickets; k++, ticket++)
            if (ticket == winner)
                ok = i;
    struct sched_entry copy[8];
    memcpy(copy, e, n * sizeof e[0]);
    int got = policy_pick(e, n, winner);
    want(memcmp(copy, e, n * sizeof e[0]) == 0, "policy_pick changed the entries");
    if (got == ok)
        return;
    printf("winner %d: want task %d, got %d, with these tasks:", winner, ok, got);
    for (int i = 0; i < n; i++)
        printf(" [%d] %s, %d tickets%s", i, e[i].runnable ? "runnable" : "sleeping",
               e[i].tickets, i < n - 1 ? "," : "");
    fail("%s", "");
}

int main(void)
{
    struct sched_entry none[1] = {{0, 0, 1, 5}};
    struct sched_entry two[2] = {{1, 0, 1, 10}, {1, 0, 2, 1}};
    struct sched_entry sleeper[3] = {{1, 0, 1, 2}, {0, 0, 2, 5}, {1, 0, 3, 3}};
    struct sched_entry zero[3] = {{1, 0, 1, 0}, {1, 0, 2, 2}, {1, 0, 3, 3}};

    want(policy_pick(none, 0, 0) == -1, "no tasks at all (n = 0): return -1, not %d",
         policy_pick(none, 0, 0));
    want(policy_pick(none, 1, 0) == -1, "no runnable task: return -1, not %d",
         policy_pick(none, 1, 0));
    for (int w = 0; w < 11; w++)
        try(two, 2, w);
    for (int w = 0; w < 5; w++)
        try(sleeper, 3, w);
    for (int w = 0; w < 5; w++)
        try(zero, 3, w);

    srand(3);
    for (int round = 0; round < 3000; round++) {
        struct sched_entry e[5];
        int n = 1 + rand() % 5, total = 0;
        for (int i = 0; i < n; i++) {
            e[i].runnable = rand() % 4 != 0;
            e[i].level = rand() % 2;                // every level takes part
            e[i].order = i + 1;
            e[i].tickets = rand() % 6;              // 0 tickets too
            if (e[i].runnable)
                total += e[i].tickets;
        }
        if (total > 0)
            try(e, n, rand() % total);
    }
    return 0;
}
