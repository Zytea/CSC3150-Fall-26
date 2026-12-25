/*
 * Question 2: MLFQ, pick the next task           (Homework 2)
 *
 * entry[0..n-1] are the tasks. Return the index of the one to run:
 *   - only runnable tasks
 *   - the lower level first (Q0 before Q1)
 *   - on the same level, the smaller order (it came first)
 *   - no runnable task: return -1
 * Change nothing in the array.
 */
struct sched_entry {
    int runnable;                // 0: cannot run
    int level;                   // 0: Q0, 1: Q1
    unsigned long long order;    // smaller: came earlier
};

int policy_pick(const struct sched_entry *entry, int n)
{
    int best = -1;    // index of the best task so far, -1: none yet

    for (int i = 0; i < n; i++) {
        // 1. skip a task that is not runnable
        if (____)
            ____;

        // 2. the first runnable task is the best so far
        if (____) {
            best = i;
            continue;
        }

        // 3. a lower level is better
        if (____)
            best = i;

        // 4. the same level: the smaller order is better
        if (____ &&
            ____)
            best = i;
    }
    return best;
}
