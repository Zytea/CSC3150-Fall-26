/* 9.3 solution: lottery scheduling with a given winner */
struct sched_entry {
    int runnable;              // 1: RUNNABLE, 0: not
    int level;                 // not used by lottery
    unsigned long long order;  // not used by lottery
    int tickets;               // its share of the CPU
};

int policy_pick(const struct sched_entry *entry, int n, int winner)
{
    int sum = 0;

    for (int i = 0; i < n; i++) {
        if (!entry[i].runnable)
            continue;
        sum += entry[i].tickets;
        if (sum > winner)  // tickets start at 0
            return i;
    }
    return -1;             // no runnable entry
}
