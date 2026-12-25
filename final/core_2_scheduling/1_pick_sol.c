/* 2.1 solution: MLFQ, choose the next process */
struct sched_entry {
    int runnable;              // 1: RUNNABLE, 0: not
    int level;                 // 0: Q0, 1: Q1
    unsigned long long order;  // FIFO number: smaller came first
};

int policy_pick(const struct sched_entry *entry, int n)
{
    int best;

    best = -1;                                       // no runnable entry
    for (int i = 0; i < n; i++) {
        if (!entry[i].runnable)
            continue;
        if (best == -1 || entry[i].level < entry[best].level)  // Q0 first
            best = i;
        else if (entry[i].level == entry[best].level) {
            if (entry[i].order < entry[best].order)  // FIFO
                best = i;
        }
    }
    return best;
}
