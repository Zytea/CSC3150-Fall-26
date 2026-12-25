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
}

void rwm_runlock(rwlock_monitor_t *rw)
{
    // TODO
}

void rwm_wlock(rwlock_monitor_t *rw)
{
    // TODO
}

void rwm_wunlock(rwlock_monitor_t *rw)
{
    // TODO
}

int rwm_init(rwlock_monitor_t *rw)
{
    // TODO
}

void rwm_destroy(rwlock_monitor_t *rw)
{
    // TODO
}
