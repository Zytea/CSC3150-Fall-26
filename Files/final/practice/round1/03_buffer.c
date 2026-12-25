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
    // 1. wait on the empty semaphore
    ____;

    // 2. lock the mutex
    ____;

    // 3. add the tray at the tail
    q->buf[____] = tray;

    // 4. move the tail one slot, around the circle
    q->tail = ____;

    // 5. one more tray
    ____;

    // 6. unlock the mutex
    ____;

    // 7. post to the full semaphore
    ____;
}

food_tray_t *bb_take(bb_t *q)
{
    // 1. wait on the full semaphore
    ____;

    // 2. lock the mutex
    pthread_mutex_lock(&q->m);

    // 3. get the tray at the head
    food_tray_t *tray = ____;

    // 4. move the head one slot, around the circle
    ____;

    // 5. one tray less
    ____;

    // 6. unlock the mutex
    pthread_mutex_unlock(&q->m);

    // 7. post to the empty semaphore
    ____;

    // 8. return the tray
    return tray;
}

int bb_count(bb_t *q)
{
    // 1. lock, copy count, unlock
    pthread_mutex_lock(&q->m);
    int count = ____;
    pthread_mutex_unlock(&q->m);

    // 2. return the copy
    return ____;
}
