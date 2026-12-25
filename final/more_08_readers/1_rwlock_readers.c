/*
 * 8.1  reader-writer lock, readers first     (Project 1, Part 1)
 *
 * Many readers at once, or one writer alone.
 * A reader waits only while a writer is active, never for a waiting writer.
 * The last reader out wakes one waiting writer.
 * A leaving writer wakes all waiting readers; if none waits, one waiting writer.
 *
 *   AR, AW   active readers, active writers
 *   WR, WW   waiting readers, waiting writers
 *
 * Solution: 1_rwlock_readers_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 8.1
 */
#include <pthread.h>

typedef struct {
    pthread_mutex_t m;           // protects the 4 counters
    pthread_cond_t ok_to_read;   // waiting readers sleep here
    pthread_cond_t ok_to_write;  // waiting writers sleep here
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
        pthread_cond_signal(&rw->ok_to_write);
    pthread_mutex_unlock(&rw->m);
}

void rwm_wlock(rwlock_monitor_t *rw)
{
    // TODO
    pthread_mutex_lock(&rw->m);
    rw->WW++;
    while (rw->AW > 0 || rw->AR > 0) {
        pthread_cond_wait(&rw->ok_to_write, &rw->m);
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
    if( rw->WR > 0) {
        pthread_cond_broadcast(&rw->ok_to_read);
    } else if (rw->WW > 0)
        pthread_cond_signal(&rw->ok_to_write);
    pthread_mutex_unlock(&rw->m);
}
