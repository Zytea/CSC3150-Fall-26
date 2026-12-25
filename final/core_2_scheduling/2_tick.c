/*
 * 2.2  MLFQ budget, wakeup and boost                 (Project 2, Q2-Q4)
 *
 * Q0 (level 0) has a budget of P2_HIGH ticks, Q1 (level 1) of P2_LOW ticks.
 *
 * policy_tick: charge one tick to the running process.
 *   - budget left: return 0
 *   - budget used up:
 *       - Q0 goes to Q1, Q1 stays in Q1
 *       - used = 0
 *       - return 1 (rotate to the queue tail)
 * policy_wake: the process wakes up: keep level and used.
 * policy_boost_due: return 1 at elapsed 50, 100, 150, ..., else 0. Not at 0.
 * policy_boost: one live process: back to Q0, used = 0.
 *
 * Solution: 2_tick_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 2.2
 */
#define P2_HIGH 2
#define P2_LOW 4
#define P2_BOOST 50

struct sched_state {
    int level;  // 0: Q0, 1: Q1
    int used;   // ticks charged on this level
};

int policy_tick(struct sched_state *s)
{
    // TODO
    s->used ++;
    if (s->level == 0 && s->used < P2_HIGH) return 0;
    if (s->level == 1 && s->used < P2_LOW) return 0;
    if (s->level == 0) s->level = 1;
    s->used = 0;
    return 1;
}

void policy_wake(struct sched_state *s)
{
    // TODO
    
}

int policy_boost_due(unsigned int elapsed)
{
    // TODO
    if (elapsed != 0 && elapsed % P2_BOOST == 0) return 1;
    return 0;
}

void policy_boost(struct sched_state *s)
{
    // TODO
    s->level = 0;
    s->used = 0;
}
