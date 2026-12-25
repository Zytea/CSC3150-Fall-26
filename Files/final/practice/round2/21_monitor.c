/*
 * Question 21: writer-priority lock with batches (Homework 1)
 *
 * Many readers at once, or one writer alone. Writers go first, but while
 * readers wait, at most RWM_WRITER_BATCH writers go in a row. Then all
 * waiting readers go, then writers are first again.
 *
 *   AR, AW   readers and writers inside       (A: active)
 *   WR, WW   readers and writers waiting      (W: waiting)
 *   phase    who goes first now
 *   writer_batch_count   writers let in while readers were waiting
 */
#include <pthread.h>

#define RWM_WRITER_BATCH 2
#define RWM_PHASE_WRITER 0
#define RWM_PHASE_READER 1

typedef struct {
    pthread_mutex_t m;
    pthread_cond_t ok_to_read;     // waiting readers sleep here
    pthread_cond_t ok_to_write;    // waiting writers sleep here
    int AR, WR, AW, WW;
    int writer_batch_count;
    int phase;
} rwlock_monitor_t;

void rwm_rlock(rwlock_monitor_t *rw)
{
    // 1. lock the mutex

    // 2. wait while a writer is active,
    //    or writers are waiting and it is the writer phase
    //    (WR counts this reader while it waits)

    // 3. one more active reader

    // 4. reader phase and no reader waiting any more: writers first again

    // 5. unlock the mutex

}

void rwm_runlock(rwlock_monitor_t *rw)
{
    // 1. lock the mutex

    // 2. one active reader less

    // 3. the last reader wakes one waiting writer

    // 4. unlock the mutex

}

void rwm_wlock(rwlock_monitor_t *rw)
{
    // 1. lock the mutex

    // 2. wait while anyone is active,
    //    or readers are waiting and it is the reader phase
    //    (WW counts this writer while it waits)

    // 3. one active writer

    // 4. readers are waiting: this writer counts for the batch

    // 5. unlock the mutex

}

void rwm_wunlock(rwlock_monitor_t *rw)
{
    // 1. lock the mutex

    // 2. no active writer

    // 3. readers are waiting, and the batch is full or no writer waits:
    //    reader phase, batch count back to 0, wake all readers

    // 4. else wake the next waiting writer

    // 5. unlock the mutex

}
