/* 9.2 solution: shortest remaining time first */
struct sched_entry {
    int runnable;              // 1: RUNNABLE, 0: not
    int level;                 // not used by SRTF
    unsigned long long order;  // FIFO number: smaller came first
    int left;                  // ticks of CPU still needed
};

int policy_pick(const struct sched_entry *entry, int n)
{
    int best;

    best = -1;                                       // no runnable entry
    for (int i = 0; i < n; i++) {
        if (!entry[i].runnable)
            continue;
        if (best == -1 || entry[i].left < entry[best].left)
            best = i;
        else if (entry[i].left == entry[best].left) {
            if (entry[i].order < entry[best].order)  // FIFO
                best = i;
        }
    }
    return best;
}
