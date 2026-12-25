/*
 * 13.1  three threads take turns, with a condition variable
 *
 * Each thread prints ROUNDS times:
 *   - thread 0 prints A
 *   - thread 1 prints B
 *   - thread 2 prints C
 * The output is always ABCABCABCABC.
 * No semaphores, no spinning.
 *
 * print_letter   the start function of thread id: arg points to id
 * main           given
 *
 * Given:
 *   pthread_mutex_lock, pthread_mutex_unlock
 *   pthread_cond_wait(&c, &m)     unlocks m, sleeps, locks m again
 *   pthread_cond_signal(&c)       wakes one thread sleeping on c
 *   pthread_cond_broadcast(&c)    wakes all threads sleeping on c
 *
 * Solution: 1_turns_cv_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 13.1
 */
#include <pthread.h>
#include <stdio.h>

#define N 3
#define ROUNDS 4

int turn;
pthread_mutex_t m;
pthread_cond_t turn_changed;
int ids[N];  // ids[i] is i: thread i gets &ids[i]

void *print_letter(void *arg)
{
    // TODO
    int id = *(int*)arg;

    for (int round = 0; round < ROUNDS; round++) {
        pthread_mutex_lock(&m);
        while (turn != id)
            pthread_cond_wait(&turn_changed,&m);
        
        printf("%c", 'A' + id);
        turn = (turn+1)%N;

        pthread_cond_broadcast(&turn_changed);

        pthread_mutex_unlock(&m);
    }
    
}

int main(void)
{
    pthread_t threads[N];
    turn = 0;
    pthread_mutex_init(&m, NULL);
    pthread_cond_init(&turn_changed, NULL);
    for (int i = 0; i < N; i++) {
        ids[i] = i;
        pthread_create(&threads[i], NULL, print_letter, &ids[i]);
    }
    for (int i = 0; i < N; i++)
        pthread_join(threads[i], NULL);
    return 0;
}
