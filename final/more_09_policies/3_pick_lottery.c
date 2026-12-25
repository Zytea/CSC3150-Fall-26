/*
 * 9.3  lottery scheduling with a given winner    (Lec 12)
 *
 * entry[0..n-1]: one entry per process slot. Return the index that wins the draw:
 *   - only runnable entries hold tickets in the draw
 *   - winner is the drawn ticket: 0 <= winner < the sum of their tickets
 *   - count the tickets of the runnable entries in index order
 *   - the first entry at which the running sum becomes greater than winner wins
 *   - no runnable entry: return -1
 * Do not modify the entries.
 *
 * Solution: 3_pick_lottery_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 9.3
 */
struct sched_entry {
    int runnable;              // 1: RUNNABLE, 0: not
    int level;                 // not used by lottery
    unsigned long long order;  // not used by lottery
    int tickets;               // its share of the CPU
};

int policy_pick(const struct sched_entry *entry, int n, int winner)
{
    // TODO
    int sum = 0;

    for (int i = 0; i < n; i++)
    {
        if(entry[i].runnable != 1) continue;
        sum += entry[i].tickets;
        if (winner < sum) {
           return i;
        }

    }
    return -1;
}
