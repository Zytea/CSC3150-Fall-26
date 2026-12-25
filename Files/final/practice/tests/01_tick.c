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

    for (int level = 0; level < 2; level++) {
        s.level = level;
        s.used = 1;
        policy_wake(&s);
        want(s.level == level && s.used == 1, "policy_wake: level %d, used 1 must stay, got level %d, used %d",
             level, s.level, s.used);
    }

    for (unsigned int e = 0; e <= 200; e++) {
        int ok = e == 50 || e == 100 || e == 150 || e == 200;
        want(policy_boost_due(e) == ok, "policy_boost_due(%u): want %d, got %d", e, ok, policy_boost_due(e));
    }

    for (int level = 0; level < 2; level++) {
        s.level = level;
        s.used = 1;
        policy_boost(&s);
        want(s.level == 0 && s.used == 0, "policy_boost: level %d, used 1: want level 0, used 0, got level %d, used %d",
             level, s.level, s.used);
    }
    return 0;
}
