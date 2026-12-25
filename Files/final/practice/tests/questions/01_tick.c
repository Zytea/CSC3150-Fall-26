/*
 * Question 1: MLFQ, one tick                     (Homework 2)
 *
 * A task in Q0 (level 0) may run 2 ticks, a task in Q1 (level 1) 4 ticks.
 *
 * policy_tick       the running task has used one more tick.
 *                   Budget left: return 0.
 *                   Budget used up: go to Q1 (a Q1 task stays in Q1),
 *                   count from 0 again, return 1.
 * policy_wake       the task slept. Sleeping is free: level and used stay.
 * policy_boost_due  return 1 at ticks 50, 100, 150, ..., else 0. Not at 0.
 * policy_boost      the task goes back to Q0 with a full budget.
 */
#define P2_HIGH  2
#define P2_LOW   4
#define P2_BOOST 50

struct sched_state {
    int level;    // 0: Q0, 1: Q1
    int used;     // ticks used on this level
};

int policy_tick(struct sched_state *s)
{
    int budget;

//{
    // 1. the budget of this level
    if («s->level == 0»)
        budget = «P2_HIGH»;
    else
        budget = P2_LOW;

    // 2. count this tick
    «s->used++»;

    // 3. budget left: return 0
    if («s->used < budget»)
        return 0;

    // 4. used up: go to Q1, count from 0 again, return 1
    s->level = «1»;
    s->used = «0»;
    return 1;
//}
}

void policy_wake(struct sched_state *s)
{
//{
    // 1. change nothing, only tell the compiler that s is unused
    (void)s;
//}
}

int policy_boost_due(unsigned int elapsed)
{
//{
    // 1. a multiple of P2_BOOST, but not 0
    if («elapsed > 0» && «elapsed % P2_BOOST == 0»)
        return 1;
    return 0;
//}
}

void policy_boost(struct sched_state *s)
{
//{
    // 1. back to Q0, full budget
    «s->level = 0»;
    «s->used = 0»;
//}
}
