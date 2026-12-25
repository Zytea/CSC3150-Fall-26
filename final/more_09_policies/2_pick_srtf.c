/*
 * 9.2  shortest remaining time first                (Lec 11)
 *
 * entry[0..n-1]: one entry per process slot. Return the index to run:
 *   - runnable entries only
 *   - the smallest left (ticks of CPU it still needs)
 *   - the same left: the smallest order (first in the ready queue)
 *   - no runnable entry: return -1
 * Do not modify the entries.
 *
 * Solution: 2_pick_srtf_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 9.2
 */
struct sched_entry {
    int runnable;              // 1: RUNNABLE, 0: not
    int level;                 // not used by SRTF
    unsigned long long order;  // FIFO number: smaller came first
    int left;                  // ticks of CPU still needed
};

int policy_pick(const struct sched_entry *entry, int n)
{
    // TODO
    int best = -1;

    for (int i = 0; i < n; i++)
    {
        if(entry[i].runnable != 1) continue;
        if (best == -1 || entry[i].left < entry[best].left) best = i;
        if (entry[i].left == entry[best].left && entry[i].order < entry[best].order) best = i;
    }
    return best;
}
