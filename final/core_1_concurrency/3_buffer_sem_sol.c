/* 1.3 solution: bounded buffer with semaphores */
#include <pthread.h>
#include <semaphore.h>
#include <stdlib.h>

typedef struct {
    int tray_id;
    char *food_name;
    int prepared_by;
} food_tray_t;

typedef struct {
    food_tray_t **buf;  // cap slots, each holds a pointer to a tray
    int cap;
    int head;           // next slot to take from
    int tail;           // next slot to put into
    int count;          // trays in the buffer
    sem_t empty;        // free slots
    sem_t full;         // trays
    pthread_mutex_t m;  // protects buf, head, tail, count
} bb_t;

void bb_put(bb_t *q, food_tray_t *tray)
{
    sem_wait(&q->empty);               // never sleep holding m
    pthread_mutex_lock(&q->m);

    q->buf[q->tail] = tray;
    q->tail = (q->tail + 1) % q->cap;  // wrap
    q->count++;

    pthread_mutex_unlock(&q->m);
    sem_post(&q->full);                // one more tray
}

food_tray_t *bb_take(bb_t *q)
{
    food_tray_t *tray;

    sem_wait(&q->full);                // never sleep holding m
    pthread_mutex_lock(&q->m);

    tray = q->buf[q->head];            // oldest tray
    q->head = (q->head + 1) % q->cap;  // wrap
    q->count--;

    pthread_mutex_unlock(&q->m);
    sem_post(&q->empty);               // one more free slot
    return tray;
}

int bb_count(bb_t *q)
{
    int count;

    if (q == NULL)
        return -1;              // no buffer

    pthread_mutex_lock(&q->m);  // reads need m too
    count = q->count;
    pthread_mutex_unlock(&q->m);
    return count;
}
