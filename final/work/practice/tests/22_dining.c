// dining philosophers in the fake library: one thread runs, the next starts when it waits
#include "22_monitors_x.h"
#include "answer.c"

static void eats(int i)
{
    want(state[i] == EATING, "%s: pickup_forks(%d) returned, but state[%d] is %d, not EATING",
         now, i, i, state[i]);
    want(state[(i + 4) % 5] != EATING && state[(i + 1) % 5] != EATING,
         "%s: philosopher %d eats next to an eating neighbour", now, i);
}

static void pick0(void)
{
    pickup_forks(0);
    eats(0);
}

static void pick2(void)
{
    pickup_forks(2);
    eats(2);
}

static void sleeps_on_own_cv(void *on)  // only philosopher 2 sleeps in these runs
{
    want(on == &cv[2], "%s: philosopher 2 must sleep on cv[2], its own CV", now);
}

static void ret1(void)
{
    return_forks(1);
}

static void ret3(void)
{
    return_forks(3);
}

static void ret4(void)
{
    return_forks(4);
}

static void fresh(int s0, int s1, int s2, int s3, int s4)
{
    held = 0;
    pthread_mutex_init(&m, 0);
    for (int i = 0; i < N; i++)
        pthread_cond_init(&cv[i], 0);
    state[0] = s0;
    state[1] = s1;
    state[2] = s2;
    state[3] = s3;
    state[4] = s4;
    guard(state, sizeof state);
}

static void states(int s0, int s1, int s2, int s3, int s4)
{
    int want_s[N] = {s0, s1, s2, s3, s4};
    const char *name[] = {"THINKING", "HUNGRY", "EATING"};
    for (int i = 0; i < N; i++)
        want(state[i] == want_s[i], "%s: state[%d] must be %s, it is %d",
             now, i, name[want_s[i]], state[i]);
}

int main(void)
{
    fresh(THINKING, THINKING, THINKING, THINKING, THINKING);
    run("pickup_forks(0), everybody thinks", (body_t[]){pick0, 0});
    states(EATING, THINKING, THINKING, THINKING, THINKING);

    fresh(THINKING, EATING, THINKING, THINKING, THINKING);
    run("pickup_forks(0), 1 eats, wakes once too early, then 1 returns",
        (body_t[]){pick0, nobody, ret1, 0});
    states(EATING, THINKING, THINKING, THINKING, THINKING);

    fresh(THINKING, THINKING, THINKING, EATING, THINKING);
    on_sleep = sleeps_on_own_cv;
    run("pickup_forks(2), 3 eats, then 3 returns", (body_t[]){pick2, ret3, 0});
    on_sleep = NULL;
    states(THINKING, THINKING, EATING, THINKING, THINKING);

    fresh(THINKING, THINKING, THINKING, THINKING, EATING);
    run("pickup_forks(0), 4 eats (LEFT(0) is 4), then 4 returns", (body_t[]){pick0, ret4, 0});
    states(EATING, THINKING, THINKING, THINKING, THINKING);

    fresh(HUNGRY, EATING, HUNGRY, THINKING, THINKING);
    run("return_forks(1), 0 and 2 hungry", (body_t[]){ret1, 0});
    states(EATING, THINKING, EATING, THINKING, THINKING);
    want(cv[0].signals + cv[0].broadcasts > 0 && cv[2].signals + cv[2].broadcasts > 0,
         "%s: 0 and 2 now eat: wake both (signal cv[0] and cv[2])", now);

    fresh(HUNGRY, EATING, THINKING, THINKING, EATING);
    run("return_forks(1), 0 hungry but 4 eats, 2 thinks", (body_t[]){ret1, 0});
    states(HUNGRY, THINKING, THINKING, THINKING, EATING);
    want(cv[0].signals + cv[0].broadcasts == 0, "%s: 0 cannot eat yet: do not wake it", now);

    fresh(THINKING, THINKING, THINKING, HUNGRY, EATING);
    run("return_forks(4), 3 hungry", (body_t[]){ret4, 0});
    states(THINKING, THINKING, THINKING, EATING, THINKING);

    fresh(HUNGRY, THINKING, THINKING, THINKING, EATING);
    run("return_forks(4), 0 hungry (RIGHT(4) is 0)", (body_t[]){ret4, 0});
    states(EATING, THINKING, THINKING, THINKING, THINKING);

    fresh(EATING, HUNGRY, HUNGRY, EATING, THINKING);
    run("return_forks(3), 1 and 2 hungry, 0 eats", (body_t[]){ret3, 0});
    states(EATING, HUNGRY, EATING, THINKING, THINKING);
    want(cv[2].signals + cv[2].broadcasts > 0,
         "%s: 2 may eat (a hungry neighbour holds no fork): set EATING, signal cv[2]", now);
    return 0;
}
