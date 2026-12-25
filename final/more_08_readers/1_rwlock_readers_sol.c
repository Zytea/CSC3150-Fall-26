/* 8.1 solution: reader-writer lock, readers first */
#include <pthread.h>

typedef struct {
    pthread_mutex_t m;           // protects the 4 counters
    pthread_cond_t ok_to_read;   // waiting readers sleep here
    pthread_cond_t ok_to_write;  // waiting writers sleep here
    int AR, WR, AW, WW;
} rwlock_monitor_t;

void rwm_rlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->WR++;
    while (rw->AW > 0)                               // ignore waiting writers
        pthread_cond_wait(&rw->ok_to_read, &rw->m);  // sleep without m
    rw->WR--;
    rw->AR++;
    pthread_mutex_unlock(&rw->m);                    // read without m
}

void rwm_runlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->AR--;
    if (rw->AR == 0 && rw->WW > 0)              // last reader out
        pthread_cond_signal(&rw->ok_to_write);  // one writer
    pthread_mutex_unlock(&rw->m);
}

void rwm_wlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->WW++;
    while (rw->AW > 0 || rw->AR > 0)                  // one writer alone
        pthread_cond_wait(&rw->ok_to_write, &rw->m);  // sleep without m
    rw->WW--;
    rw->AW++;
    pthread_mutex_unlock(&rw->m);                     // write without m
}

void rwm_wunlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->AW--;
    if (rw->WR > 0)                               // readers first
        pthread_cond_broadcast(&rw->ok_to_read);  // all readers
    else if (rw->WW > 0)                          // no waiting readers
        pthread_cond_signal(&rw->ok_to_write);    // one writer
    pthread_mutex_unlock(&rw->m);
}
