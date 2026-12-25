/*
 * Question 3: bounded buffer                     (Homework 1)
 *
 * Cooks put trays in, students take trays out, in the same order.
 * buf is a circle of cap slots: put at tail, take from head.
 *
 * bb_put    waits while the buffer is full.
 * bb_take   waits while the buffer is empty, returns the tray.
 * bb_count  returns the number of trays, read safely.
 */
#include <pthread.h>
#include <semaphore.h>

typedef struct {
    int tray_id;
    char *food_name;
    int prepared_by;
} food_tray_t;

typedef struct {
    food_tray_t **buf;    // cap slots, each holds a pointer to a tray
    int cap;
    int head;             // the next slot to take from
    int tail;             // the next slot to put into
    int count;            // trays in the buffer
    sem_t empty;          // number of free slots
    sem_t full;           // number of trays
    pthread_mutex_t m;    // protects head, tail, count
} bb_t;

void bb_put(bb_t *q, food_tray_t *tray)
{
//{
    // 1. wait on the empty semaphore
    «sem_wait(&q->empty)»;

    // 2. lock the mutex
    «pthread_mutex_lock(&q->m)»;

    // 3. add the tray at the tail
    q->buf[«q->tail»] = tray;

    // 4. move the tail one slot, around the circle
    q->tail = «(q->tail + 1) % q->cap»;

    // 5. one more tray
    «q->count++»;

    // 6. unlock the mutex
    «pthread_mutex_unlock(&q->m)»;

    // 7. post to the full semaphore
    «sem_post(&q->full)»;
//}
}

food_tray_t *bb_take(bb_t *q)
{
//{
    // 1. wait on the full semaphore
    «sem_wait(&q->full)»;

    // 2. lock the mutex
    pthread_mutex_lock(&q->m);

    // 3. get the tray at the head
    food_tray_t *tray = «q->buf[q->head]»;

    // 4. move the head one slot, around the circle
    «q->head = (q->head + 1) % q->cap»;

    // 5. one tray less
    «q->count--»;

    // 6. unlock the mutex
    pthread_mutex_unlock(&q->m);

    // 7. post to the empty semaphore
    «sem_post(&q->empty)»;

    // 8. return the tray
    return tray;
//}
}

int bb_count(bb_t *q)
{
//{
    // 1. lock, copy count, unlock
    pthread_mutex_lock(&q->m);
    int count = «q->count»;
    pthread_mutex_unlock(&q->m);

    // 2. return the copy
    return «count»;
//}
}
