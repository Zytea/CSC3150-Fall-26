#include "6_xv6_fake.h"
#include "answer.c"

static int set(int s)
{
    args[0] = s;
    int r = (int)sys_setSeed();
    nolocks();
    return r;
}

static int next(void)
{
    int r = (int)sys_getRandomNumber();
    nolocks();
    return r;
}

int main(void)
{
    fresh("seed 2, next, next (the paper's sample)");
    int r = set(2);
    want(fetched > 0, "not started");
    want(r == 0, "%s: setSeed returns 0, got %d", now, r);
    r = next();
    want(r == 3, "%s: first next: seed + 1 = 3, got %d", now, r);
    r = next();
    want(r == 4, "%s: second next: the seed is kept: want 4, got %d", now, r);

    fresh("seed 12 by one process, next by another: 13, 14");
    cur = &proc[0];
    set(12);
    cur = &proc[1];
    r = next();
    want(r == 13, "%s: one seed for all processes: want 13, got %d", now, r);
    cur = &proc[0];
    r = next();
    want(r == 14, "%s: want 14, got %d", now, r);

    fresh("seed 0, next");
    set(0);
    r = next();
    want(r == 1, "%s: want 1, got %d", now, r);
    return 0;
}
