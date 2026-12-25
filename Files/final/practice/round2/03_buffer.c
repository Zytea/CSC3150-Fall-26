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

    // 2. lock the mutex

    // 3. add the tray at the tail

    // 4. move the tail one slot, around the circle

    // 5. one more tray

    // 6. unlock the mutex

    // 7. post to the full semaphore

}

food_tray_t *bb_take(bb_t *q)
{
    // 1. wait on the full semaphore

    // 2. lock the mutex

    // 3. get the tray at the head

    // 4. move the head one slot, around the circle

    // 5. one tray less

    // 6. unlock the mutex

    // 7. post to the empty semaphore

    // 8. return the tray

}

int bb_count(bb_t *q)
{
    // 1. lock, copy count, unlock

    // 2. return the copy

}
