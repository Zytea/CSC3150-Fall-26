/* 9.1 solution: round robin, choose the next process */
struct sched_entry {
    int runnable;              // 1: RUNNABLE, 0: not
    int level;                 // not used by round robin
    unsigned long long order;  // FIFO number: smaller came first
};

int policy_pick(const struct sched_entry *entry, int n)
{
    int best;

    best = -1;  // no runnable entry
    for (int i = 0; i < n; i++) {
        if (!entry[i].runnable)
            continue;
        if (best == -1 || entry[i].order < entry[best].order)  // FIFO
            best = i;
    }
    return best;
}
