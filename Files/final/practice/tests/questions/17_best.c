/*
 * Question 17: one loop, five algorithms         (Lec 11, 12, 15, 18, 20)
 *
 * Each function returns the index of the best entry, -1 if there is none.
 * The loop is the same as in question 2. Only two rules change: which
 * entries to skip, and which of two entries is better.
 * Two are equally good: the first one wins.
 */
#include <stdlib.h>    // abs(x): x without its sign

struct job {
    int arrival;       // when it arrives
    int left;          // CPU time it still needs, 0: finished
};

// scheduling, SRTF: the shortest time left, of the jobs that can run
int srtf(const struct job *job, int n, int time)
{
    int best = -1;

    for (int i = 0; i < n; i++) {
//{
        // 1. skip a job that arrives later, or is finished
        if («job[i].arrival > time || job[i].left == 0»)
            continue;

        // 2. the first one, or less time left than the best: take it
        if (best == -1 || «job[i].left < job[best].left»)
            best = i;
//}
    }
    return best;
}

struct task {
    double start;       // virtual start
    double deadline;    // virtual deadline
};

// scheduling, EEVDF: the earliest deadline, of the eligible tasks.
// Eligible: its virtual start is not after the virtual time V
int eevdf(const struct task *task, int n, double V)
{
    int best = -1;

    for (int i = 0; i < n; i++) {
//{
        // 1. skip a task that is not eligible
        if («task[i].start > V»)
            «continue»;

        // 2. the first one, or an earlier deadline than the best: take it
        if («best == -1 || task[i].deadline < task[best].deadline»)
            best = i;
//}
    }
    return best;
}

// memory, best fit: the smallest hole that is big enough for size
int best_fit(const int *hole, int n, int size)
{
    int best = -1;

    for (int i = 0; i < n; i++) {
//{
        // 1. skip a hole that is too small
        if («hole[i] < size»)
            continue;

        // 2. the first one, or smaller than the best: take it
        if («best == -1 || hole[i] < hole[best]»)
            best = i;
//}
    }
    return best;
}

// page replacement, LRU: the frame that was not used for the longest time.
// last_use[i] is the time of its last use
int lru(const int *last_use, int n)
{
    int best = -1;

    for (int i = 0; i < n; i++) {
//{
        // 1. the first one, or an earlier last use than the best: take it
        if («best == -1 || last_use[i] < last_use[best]»)
            best = i;
//}
    }
    return best;
}

// disk, SSTF: the request closest to the head
int sstf(const int *track, const int *served, int n, int head)
{
    int best = -1;

    for (int i = 0; i < n; i++) {
//{
        // 1. skip a request that was served already
        if («served[i]»)
            continue;

        // 2. the first one, or closer to the head than the best: take it
        if (best == -1 || «abs(track[i] - head) < abs(track[best] - head)»)
            best = i;
//}
    }
    return best;
}
