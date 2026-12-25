/*
 * Question 5: reader-priority lock               (Homework 1)
 *
 * Many readers at once, or one writer alone.
 * A reader waits only for an active writer, never for a waiting one.
 *
 * Waiting readers sleep on ok_to_read (a condition variable).
 * Waiting writers sleep on wlock (a semaphore that starts at 0).
 */
#include <pthread.h>
#include <semaphore.h>
#include <stdbool.h>

typedef struct {
    pthread_mutex_t m;            // protects the fields below
    int readers;                  // active readers
    int readers_waiting;
    int writers_waiting;
    bool writer_active;
    pthread_cond_t ok_to_read;    // waiting readers sleep here
    sem_t wlock;                  // waiting writers sleep here
} rwlock_t;

void rw_rlock(rwlock_t *rw)
{
//{
    // 1. lock the mutex
    pthread_mutex_lock(&rw->m);

    // 2. wait while a writer is active
    //    (readers_waiting counts this reader while it waits)
    rw->readers_waiting++;
    while («rw->writer_active»)
        «pthread_cond_wait(&rw->ok_to_read, &rw->m)»;
    «rw->readers_waiting--»;

    // 3. one more active reader
    «rw->readers++»;

    // 4. unlock the mutex
    pthread_mutex_unlock(&rw->m);
//}
}

void rw_runlock(rwlock_t *rw)
{
//{
    // 1. lock the mutex
    pthread_mutex_lock(&rw->m);

    // 2. one active reader less
    «rw->readers--»;

    // 3. the last reader wakes a waiting writer
    if («rw->readers == 0» && «rw->writers_waiting > 0»)
        «sem_post(&rw->wlock)»;

    // 4. unlock the mutex
    pthread_mutex_unlock(&rw->m);
//}
}

void rw_wlock(rwlock_t *rw)
{
//{
    // 1. lock the mutex
    pthread_mutex_lock(&rw->m);

    // 2. wait while a writer or a reader is active
    //    (writers_waiting counts this writer while it waits,
    //    and the mutex is free while it sleeps on wlock)
    rw->writers_waiting++;
    while («rw->writer_active || rw->readers > 0») {
        «pthread_mutex_unlock(&rw->m)»;
        «sem_wait(&rw->wlock)»;
        «pthread_mutex_lock(&rw->m)»;
    }
    rw->writers_waiting--;

    // 3. the writer is active
    «rw->writer_active = true»;

    // 4. unlock the mutex
    pthread_mutex_unlock(&rw->m);
//}
}

void rw_wunlock(rwlock_t *rw)
{
//{
    // 1. lock the mutex
    pthread_mutex_lock(&rw->m);

    // 2. the writer is no longer active
    rw->writer_active = «false»;

    // 3. readers waiting: wake them all. Else wake one waiting writer.
    if («rw->readers_waiting > 0»)
        «pthread_cond_broadcast(&rw->ok_to_read)»;
    else if («rw->writers_waiting > 0»)
        sem_post(&rw->wlock);

    // 4. unlock the mutex
    pthread_mutex_unlock(&rw->m);
//}
}
