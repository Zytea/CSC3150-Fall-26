/* 2.2 solution: MLFQ budget, wakeup and boost */
#define P2_HIGH 2
#define P2_LOW 4
#define P2_BOOST 50

struct sched_state {
    int level;  // 0: Q0, 1: Q1
    int used;   // ticks charged on this level
};

int policy_tick(struct sched_state *s)
{
    s->used++;     // charge before checking
    if (s->level == 0 && s->used < P2_HIGH)
        return 0;  // budget left
    if (s->level == 1 && s->used < P2_LOW)
        return 0;  // budget left

    s->level = 1;  // both end in Q1
    s->used = 0;   // fresh budget
    return 1;      // rotate to the queue tail
}

void policy_wake(struct sched_state *s)
{
    // keep level and used
}

int policy_boost_due(unsigned int elapsed)
{
    return elapsed > 0 && elapsed % P2_BOOST == 0;  // every 50, except 0
}

void policy_boost(struct sched_state *s)
{
    s->level = 0;  // back to Q0
    s->used = 0;   // fresh budget
}
