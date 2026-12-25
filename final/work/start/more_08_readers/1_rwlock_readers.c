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
