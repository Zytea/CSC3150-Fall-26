/*
 * 9.1  round robin, choose the next process           (Lec 11)
 *
 * entry[0..n-1]: one entry per process slot. Return the index to run:
 *   - runnable entries only
 *   - no levels: the smallest order (the head of the one ready queue)
 *   - no runnable entry: return -1
 * Do not modify the entries.
 *
 * Solution: 1_pick_rr_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 9.1
 */
struct sched_entry {
    int runnable;              // 1: RUNNABLE, 0: not
    int level;                 // not used by round robin
    unsigned long long order;  // FIFO number: smaller came first
};

int policy_pick(const struct sched_entry *entry, int n)
{
    // TODO
}
