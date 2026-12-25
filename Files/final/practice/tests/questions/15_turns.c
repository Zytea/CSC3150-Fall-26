/*
 * Question 15: three threads take turns          (Lec 3, 7, 8)
 *
 * Thread 0 prints A, thread 1 prints B, thread 2 prints C, each ROUNDS
 * times. The output is always ABCABCABCABC.
 *
 * turn[i] is a semaphore: 1 when it is the turn of thread i, else 0.
 *
 * Given:
 *   int sem_init(sem_t *s, int shared, int value);      shared: 0
 *   int sem_wait(sem_t *s);
 *                        sleep while s is 0, then make it 1 smaller
 *   int sem_post(sem_t *s);
 *                        make s 1 bigger
 *   int pthread_create(pthread_t *thread, NULL, start, void *arg);
 *                        a new thread runs start(arg).
 *                        A long i goes in as (void *)i
 *   int pthread_join(pthread_t thread, NULL);
 *                        wait until this thread ends
 */
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>

#define N 3
#define ROUNDS 4

sem_t turn[N];

void *print_letter(void *arg)
{
    int id = (int)(long)arg;    // 0, 1 or 2

    for (int round = 0; round < ROUNDS; round++) {
//{
        // 1. wait for the turn of this thread
        «sem_wait(&turn[id])»;

        // 2. print its letter: 'A' + 0 is A, 'A' + 1 is B
        printf("%c", «'A' + id»);

        // 3. now it is the turn of the next thread, around the circle
        «sem_post(&turn[(id + 1) % N])»;
//}
    }
    return NULL;
}

int main(void)
{
    pthread_t threads[N];

//{
    // 1. the semaphores: thread 0 begins, so turn[0] is 1, the others 0
    «sem_init(&turn[0], 0, 1)»;
    for (int i = 1; i < N; i++)
        «sem_init(&turn[i], 0, 0)»;

    // 2. start the threads. Thread i gets the number i as arg
    for (long i = 0; i < N; i++)
        pthread_create(«&threads[i]», NULL, «print_letter», «(void *)i»);

    // 3. wait for all of them
    for (int i = 0; i < N; i++)
        «pthread_join(threads[i], NULL)»;
//}
    return 0;
}
