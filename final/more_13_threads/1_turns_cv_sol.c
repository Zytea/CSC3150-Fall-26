/* 13.1 solution: three threads take turns, with a condition variable */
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
    int id = *(int *)arg;                          // arg points to id

    for (int round = 0; round < ROUNDS; round++) {
        pthread_mutex_lock(&m);                    // guard the test
        while (turn != id)                         // recheck after waking
            pthread_cond_wait(&turn_changed, &m);  // unlock, sleep, relock

        printf("%c", 'A' + id);                    // thread 0 prints A
        turn = (id + 1) % N;                       // wrap
        pthread_cond_broadcast(&turn_changed);     // signal may wake wrong thread
        pthread_mutex_unlock(&m);
    }
    return NULL;                                   // no thread result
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
