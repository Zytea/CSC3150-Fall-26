/*
 * 13.2  five philosophers, one fork between each two neighbours
 *
 * test: called holding m.
 *   - if philosopher i is HUNGRY and neither neighbour is EATING:
 *       - i starts EATING
 *       - i is woken
 * pickup_forks: philosopher i becomes HUNGRY; returns when i is EATING.
 * return_forks: philosopher i stops eating (THINKING).
 *   - a neighbour that was waiting for these forks may start EATING
 *
 * Given:
 *   pthread_mutex_lock, pthread_mutex_unlock
 *   pthread_cond_wait(&c, &m)     unlocks m, sleeps, locks m again
 *   pthread_cond_signal(&c)       wakes one thread sleeping on c
 *   pthread_cond_broadcast(&c)    wakes all threads sleeping on c
 *
 * Solution: 2_dining_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 13.2
 */
#include <pthread.h>

#define N 5
#define LEFT(i) (((i) + N - 1) % N)
#define RIGHT(i) (((i) + 1) % N)

enum { THINKING, HUNGRY, EATING };

int state[N];           // THINKING, HUNGRY or EATING
pthread_mutex_t m;      // protects state[]
pthread_cond_t cv[N];   // philosopher i sleeps on cv[i]

void test(int i)
{
    // TODO
    if (state[i] != HUNGRY) return;
    if (state[LEFT(i)] == EATING || state[RIGHT(i)] == EATING) return;
    state[i] = EATING;
    pthread_cond_signal(&cv[i]);

}

void pickup_forks(int i)
{
    // TODO
    pthread_mutex_lock(&m);
    state[i] = HUNGRY;
    test(i);
    while (state[i] != EATING)
        pthread_cond_wait(&cv[i], &m);
    pthread_mutex_unlock(&m);
}

void return_forks(int i)
{
    // TODO
    pthread_mutex_lock(&m);
    state[i] = THINKING;
    test(LEFT(i));
    test(RIGHT(i));
    pthread_mutex_unlock(&m);
}
