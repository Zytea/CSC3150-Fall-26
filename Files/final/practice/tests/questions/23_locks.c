/*
 * Question 23: build a lock, build a semaphore   (Lec 8, 9)
 *
 * Two atomic instructions. Nothing can happen in the middle of them:
 *   int test_and_set(int *addr);
 *                        sets *addr to 1, returns the old value
 *   int compare_and_swap(int *addr, int expected, int new);
 *                        if *addr is expected: sets it to new, returns 1.
 *                        Else it changes nothing, returns 0
 *
 * acquire, release   a spin lock. *lock is 0: free, 1: taken
 * atomic_add         adds n to *addr without a lock
 * P, V               wait and post of a semaphore, made from a mutex and a
 *                    condition variable
 */
#include <pthread.h>

int test_and_set(int *addr);
int compare_and_swap(int *addr, int expected, int new);

void acquire(int *lock)
{
//{
    // 1. set it again and again, until the old value was 0: it was free
    while («test_and_set(lock)»)
        ;
//}
}

void release(int *lock)
{
//{
    // 1. it is free
    «*lock = 0»;
//}
}

void atomic_add(int *addr, int n)
{
    int old;

//{
    // 1. read the old value, swap in old + n.
    //    Somebody changed *addr in between: do it again
    do {
        «old = *addr»;
    } while («!compare_and_swap(addr, old, old + n)»);
//}
}

typedef struct {
    int value;
    pthread_mutex_t lock;        // protects value
    pthread_cond_t not_zero;     // threads wait here while value is 0
} semaphore;

void P(semaphore *s)
{
//{
    // 1. lock
    «pthread_mutex_lock(&s->lock)»;

    // 2. wait while value is 0, then take one
    while («s->value == 0»)
        «pthread_cond_wait(&s->not_zero, &s->lock)»;
    «s->value--»;

    // 3. unlock
    «pthread_mutex_unlock(&s->lock)»;
//}
}

void V(semaphore *s)
{
//{
    // 1. lock
    pthread_mutex_lock(&s->lock);

    // 2. one more, wake one waiting thread
    «s->value++»;
    «pthread_cond_signal(&s->not_zero)»;

    // 3. unlock
    pthread_mutex_unlock(&s->lock);
//}
}
