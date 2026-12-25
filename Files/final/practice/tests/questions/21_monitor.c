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
//{
    // 1. lock the mutex
    pthread_mutex_lock(&rw->m);

    // 2. wait while a writer is active,
    //    or writers are waiting and it is the writer phase
    //    (WR counts this reader while it waits)
    «rw->WR++»;
    while («rw->AW > 0» || («rw->WW > 0» && rw->phase == RWM_PHASE_WRITER))
        «pthread_cond_wait(&rw->ok_to_read, &rw->m)»;
    rw->WR--;

    // 3. one more active reader
    «rw->AR++»;

    // 4. reader phase and no reader waiting any more: writers first again
    if (rw->phase == RWM_PHASE_READER && «rw->WR == 0»)
        rw->phase = «RWM_PHASE_WRITER»;

    // 5. unlock the mutex
    pthread_mutex_unlock(&rw->m);
//}
}

void rwm_runlock(rwlock_monitor_t *rw)
{
//{
    // 1. lock the mutex
    pthread_mutex_lock(&rw->m);

    // 2. one active reader less
    «rw->AR--»;

    // 3. the last reader wakes one waiting writer
    if («rw->AR == 0» && rw->WW > 0)
        «pthread_cond_signal(&rw->ok_to_write)»;

    // 4. unlock the mutex
    pthread_mutex_unlock(&rw->m);
//}
}

void rwm_wlock(rwlock_monitor_t *rw)
{
//{
    // 1. lock the mutex
    pthread_mutex_lock(&rw->m);

    // 2. wait while anyone is active,
    //    or readers are waiting and it is the reader phase
    //    (WW counts this writer while it waits)
    rw->WW++;
    while («rw->AR > 0 || rw->AW > 0» ||
           («rw->WR > 0» && rw->phase == RWM_PHASE_READER))
        pthread_cond_wait(«&rw->ok_to_write», &rw->m);
    rw->WW--;

    // 3. one active writer
    «rw->AW++»;

    // 4. readers are waiting: this writer counts for the batch
    if («rw->WR > 0»)
        «rw->writer_batch_count++»;

    // 5. unlock the mutex
    pthread_mutex_unlock(&rw->m);
//}
}

void rwm_wunlock(rwlock_monitor_t *rw)
{
//{
    // 1. lock the mutex
    pthread_mutex_lock(&rw->m);

    // 2. no active writer
    «rw->AW--»;

    // 3. readers are waiting, and the batch is full or no writer waits:
    //    reader phase, batch count back to 0, wake all readers
    if (rw->WR > 0 &&
        («rw->writer_batch_count >= RWM_WRITER_BATCH» || «rw->WW == 0»)) {
        rw->phase = «RWM_PHASE_READER»;
        rw->writer_batch_count = «0»;
        «pthread_cond_broadcast(&rw->ok_to_read)»;
    }

    // 4. else wake the next waiting writer
    else if («rw->WW > 0») {
        «pthread_cond_signal(&rw->ok_to_write)»;
    }

    // 5. unlock the mutex
    pthread_mutex_unlock(&rw->m);
//}
}
