/* 9.4 solution: MLFQ with three levels */
#define P2_HIGH 2
#define P2_LOW 4
#define P2_LOWEST 8

struct sched_state {
    int level;  // 0: Q0, 1: Q1, 2: Q2
    int used;   // ticks charged on this level
};

int policy_tick(struct sched_state *s)
{
    s->used++;         // charge before checking
    if (s->level == 0 && s->used < P2_HIGH)
        return 0;      // budget left
    if (s->level == 1 && s->used < P2_LOW)
        return 0;      // budget left
    if (s->level == 2 && s->used < P2_LOWEST)
        return 0;      // budget left

    if (s->level < 2)  // Q2 stays in Q2
        s->level++;
    s->used = 0;       // fresh budget
    return 1;          // rotate to the queue tail
}
