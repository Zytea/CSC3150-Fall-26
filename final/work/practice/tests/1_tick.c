#include "fail.h"
#include "answer.c"

int main(void)
{
    struct sched_state s;

    // policy_tick: start at (level, used), the result, the new (level, used)
    int t[][5] = {
        {0, 0, 0, 0, 1}, {0, 1, 1, 1, 0},
        {1, 0, 0, 1, 1}, {1, 1, 0, 1, 2}, {1, 2, 0, 1, 3}, {1, 3, 1, 1, 0},
    };
    for (int i = 0; i < 6; i++) {
        s.level = t[i][0];
        s.used = t[i][1];
        int got = policy_tick(&s);
        want(got == t[i][2], "policy_tick: level %d, used %d, one more tick: return %d, not %d",
             t[i][0], t[i][1], t[i][2], got);
        want(s.level == t[i][3] && s.used == t[i][4],
             "policy_tick: level %d, used %d, one more tick: want level %d, used %d, got level %d, used %d",
             t[i][0], t[i][1], t[i][3], t[i][4], s.level, s.used);
    }

    // a Q1 expiry starts a new budget: the next tick returns 0, used 1
    s.level = 1;
    s.used = 3;
    policy_tick(&s);
    int got = policy_tick(&s);
    want(got == 0 && s.level == 1 && s.used == 1,
         "policy_tick: the tick after a Q1 expiry: want return 0, level 1, used 1, got %d, level %d, used %d",
         got, s.level, s.used);

    // policy_wake: every valid (level, used) stays
    for (int level = 0; level < 2; level++) {
        for (int used = 0; used < (level == 0 ? 2 : 4); used++) {
            s.level = level;
            s.used = used;
            policy_wake(&s);
            want(s.level == level && s.used == used,
                 "policy_wake: level %d, used %d must stay, got level %d, used %d",
                 level, used, s.level, s.used);
        }
    }

    // T9 calls it only at 50, 100, 150, 200: the first call is at 50
    want(policy_boost_due(50) == 1, "policy_boost_due(50) as the first call: want 1, got 0 (count elapsed, not calls)");
    for (unsigned int e = 0; e <= 200; e++) {
        int ok = e == 50 || e == 100 || e == 150 || e == 200;
        want(policy_boost_due(e) == ok, "policy_boost_due(%u): want %d, got %d", e, ok, policy_boost_due(e));
    }

    // policy_boost: every valid (level, used), twice
    for (int level = 0; level < 2; level++) {
        for (int used = 0; used < (level == 0 ? 2 : 4); used++) {
            s.level = level;
            s.used = used;
            for (int k = 1; k <= 2; k++) {
                policy_boost(&s);
                want(s.level == 0 && s.used == 0,
                     "policy_boost %d time(s): level %d, used %d: want level 0, used 0, got level %d, used %d",
                     k, level, used, s.level, s.used);
            }
        }
    }
    return 0;
}
