/* 8.2 solution: reader-writer lock, readers first, with a semaphore */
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
    if (rw->AR == 0 && rw->WW > 0)  // last reader out
        sem_post(&rw->wlock);       // one writer
    pthread_mutex_unlock(&rw->m);
}

void rwm_wlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->WW++;
    while (rw->AW > 0 || rw->AR > 0) {  // one writer alone
        pthread_mutex_unlock(&rw->m);   // sem_wait does not release m
        sem_wait(&rw->wlock);
        pthread_mutex_lock(&rw->m);     // recheck under m
    }
    rw->WW--;
    rw->AW++;
    pthread_mutex_unlock(&rw->m);       // write without m
}

void rwm_wunlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->AW--;
    if (rw->WR > 0)                               // readers first
        pthread_cond_broadcast(&rw->ok_to_read);  // all readers
    else if (rw->WW > 0)                          // no waiting readers
        sem_post(&rw->wlock);                     // one writer
    pthread_mutex_unlock(&rw->m);
}

int rwm_init(rwlock_monitor_t *rw)
{
    rw->AR = 0;
    rw->WR = 0;
    rw->AW = 0;
    rw->WW = 0;

    pthread_mutex_init(&rw->m, NULL);          // default attributes
    pthread_cond_init(&rw->ok_to_read, NULL);  // default attributes
    sem_init(&rw->wlock, 0, 0);                // same process, starts at 0
    return 0;
}

void rwm_destroy(rwlock_monitor_t *rw)
{
    pthread_mutex_destroy(&rw->m);
    pthread_cond_destroy(&rw->ok_to_read);
    sem_destroy(&rw->wlock);
}
