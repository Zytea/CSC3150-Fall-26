/*
 * 8.2  reader-writer lock, readers first, with a semaphore   (Project 1, Part 1)
 *
 * Many readers at once, or one writer alone.
 * A reader waits only while a writer is active, never for a waiting writer.
 * The last reader out wakes one waiting writer.
 * A leaving writer wakes all waiting readers; if none waits, one waiting writer.
 * Waiting readers sleep on ok_to_read, waiting writers on the semaphore wlock.
 *
 *   AR, AW   active readers, active writers
 *   WR, WW   waiting readers, waiting writers
 *
 * rwm_init: sets the 4 counters to 0 and makes m, ok_to_read and wlock ready. Returns 0.
 * rwm_destroy: destroys m, ok_to_read and wlock.
 *
 * Solution: 2_rwlock_readers_sem_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 8.2
 */
#include <pthread.h>
#include <semaphore.h>

typedef struct {
    pthread_mutex_t m;          // protects the 4 counters
    pthread_cond_t ok_to_read;  // waiting readers sleep here
    sem_t wlock;                // waiting writers sleep here, starts at 0
    int AR, WR, AW, WW;
} rwlock_monitor_t;

void rwm_rlock(rwlock_monitor_t *rw)
{
    // TODO
    pthread_mutex_lock(&rw->m);
    rw->WR++;
    while (rw->AW > 0) {
        pthread_cond_wait(&rw->ok_to_read, &rw->m);
    }
    rw->WR--;
    rw->AR++;
    pthread_mutex_unlock(&rw->m);
}

void rwm_runlock(rwlock_monitor_t *rw)
{
    // TODO
    pthread_mutex_lock(&rw->m);
    rw->AR--;
    if( rw->AR == 0 && rw->WW > 0)
        // pthread_cond_signal(&rw->ok_to_write);
        sem_post(&rw->wlock);
    pthread_mutex_unlock(&rw->m);
}

void rwm_wlock(rwlock_monitor_t *rw)
{
    // TODO
    pthread_mutex_lock(&rw->m);
    rw->WW++;
    while (rw->AW > 0 || rw->AR > 0) {
        // pthread_cond_wait(&rw->ok_to_write, &rw->m);
        pthread_mutex_unlock(&rw->m);
        sem_wait(&rw->wlock);
        pthread_mutex_lock(&rw->m);
    }
    rw->WW--;
    rw->AW++;
    pthread_mutex_unlock(&rw->m);
}

void rwm_wunlock(rwlock_monitor_t *rw)
{
    // TODO
    pthread_mutex_lock(&rw->m);
    rw->AW--;
    if(rw->WR > 0) {
        pthread_cond_broadcast(&rw->ok_to_read);
    } else if (rw->WW > 0 )
        // pthread_cond_signal(&rw->ok_to_write);
        sem_post(&rw->wlock);
    pthread_mutex_unlock(&rw->m);
}

int rwm_init(rwlock_monitor_t *rw)
{
    // TODO
    pthread_mutex_init(&rw->m, NULL);
    pthread_cond_init(&rw->ok_to_read, NULL);
    sem_init(&rw->wlock,0,0);
    rw->AR = rw->WR = rw->AW = rw->WW = 0;
    return 0;
}

void rwm_destroy(rwlock_monitor_t *rw)
{
    // TODO
    pthread_mutex_destroy(&rw->m);
    pthread_cond_destroy(&rw->ok_to_read);
    sem_destroy(&rw->wlock);
}
