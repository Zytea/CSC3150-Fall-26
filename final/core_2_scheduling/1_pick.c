/*
 * 2.1  MLFQ, choose the next process                 (Project 2, Q2)
 *
 * entry[0..n-1]: one entry per process slot. Return the index to run:
 *   - runnable entries only
 *   - Q0 (level 0) before Q1 (level 1)
 *   - on the same level, the smallest order (first in the ready queue)
 *   - no runnable entry: return -1
 * Do not modify the entries.
 *
 * Solution: 1_pick_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 2.1
 */
struct sched_entry {
    int runnable;              // 1: RUNNABLE, 0: not
    int level;                 // 0: Q0, 1: Q1
    unsigned long long order;  // FIFO number: smaller came first
};

int policy_pick(const struct sched_entry *entry, int n)
{
    // TODO
    int best = -1;
    for (int i = 0; i < n; i++) {
        if (!entry[i].runnable) continue;
        if (best == -1 || entry[i].level < entry[best].level) best = i;
        if (entry[i].level == entry[best].level && entry[i].order < entry[best].order)
            best = i;
    }
    return best;
    
}
