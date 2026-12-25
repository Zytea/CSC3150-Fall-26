/* 13.2 solution: five philosophers, one fork between each two neighbours */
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
    if (state[i] != HUNGRY)
        return;         // not waiting for forks
    if (state[LEFT(i)] == EATING || state[RIGHT(i)] == EATING)
        return;         // a fork is taken

    state[i] = EATING;  // take both forks at once
    pthread_cond_signal(&cv[i]);  // forks reserved for i
}

void pickup_forks(int i)
{
    pthread_mutex_lock(&m);
    state[i] = HUNGRY;
    test(i);                               // both forks may be free
    while (state[i] != EATING)
        pthread_cond_wait(&cv[i], &m);     // may wake too soon
    pthread_mutex_unlock(&m);
}

void return_forks(int i)
{
    pthread_mutex_lock(&m);
    state[i] = THINKING;  // free both forks before testing
    test(LEFT(i));        // left neighbour may eat
    test(RIGHT(i));       // right neighbour may eat
    pthread_mutex_unlock(&m);
}
