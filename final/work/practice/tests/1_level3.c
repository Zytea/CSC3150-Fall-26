#include "fail.h"
#include "answer.c"

int main(void)
{
    struct sched_state s;
    int quota[3] = {2, 4, 8};

    want(P2_HIGH == 2 && P2_LOW == 4 && P2_LOWEST == 8, "the budgets are 2, 4 and 8 ticks");

    // every level, every valid used: one more tick
    for (int level = 0; level < 3; level++) {
        for (int used = 0; used < quota[level]; used++) {
            s.level = level;
            s.used = used;
            int got = policy_tick(&s);
            int expire = used + 1 == quota[level];
            int ok_level = expire && level < 2 ? level + 1 : level;
            int ok_used = expire ? 0 : used + 1;
            want(got == expire && s.level == ok_level && s.used == ok_used,
                 "policy_tick: level %d, used %d, one more tick: want return %d, level %d, used %d,"
                 " got %d, level %d, used %d",
                 level, used, expire, ok_level, ok_used, got, s.level, s.used);
        }
    }

    // a new process runs 2 + 4 + 8 + 8 ticks: it expires 4 times and ends in Q2
    s.level = 0;
    s.used = 0;
    int rotations = 0;
    for (int t = 0; t < 22; t++)
        rotations += policy_tick(&s);
    want(rotations == 4 && s.level == 2 && s.used == 0,
         "22 ticks from Q0: want 4 rotations, level 2, used 0, got %d, level %d, used %d",
         rotations, s.level, s.used);
    return 0;
}
