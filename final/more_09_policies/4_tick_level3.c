/*
 * 9.4  MLFQ with three levels                     (Project 2, changed)
 *
 * Q0, Q1, Q2 (level 0, 1, 2) have budgets of P2_HIGH, P2_LOW, P2_LOWEST ticks.
 *
 * policy_tick: charge one tick to the running process.
 *   - budget left: return 0
 *   - budget used up:
 *       - go down one level, Q2 stays in Q2
 *       - used = 0
 *       - return 1 (rotate to the queue tail)
 * policy_pick, policy_wake, policy_boost_due, policy_boost: as in Project 2.
 *
 * Solution: 4_tick_level3_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 9.4
 */
#define P2_HIGH 2
#define P2_LOW 4
#define P2_LOWEST 8

struct sched_state {
    int level;  // 0: Q0, 1: Q1, 2: Q2
    int used;   // ticks charged on this level
};

int policy_tick(struct sched_state *s)
{
    // TODO
    s->used +=1;
    if (s->level == 0 &&  s->used < P2_HIGH) return 0;
    if (s->level == 1 &&  s->used < P2_LOW) return 0;
    if (s->level == 2 &&  s->used < P2_LOWEST) return 0;

    if(s->level < 2) s->level +=1;
    s->used = 0;
    return 1;
    
}
