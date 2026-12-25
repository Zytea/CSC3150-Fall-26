/* 1.1 solution: bounded buffer with a monitor */
#include <pthread.h>

typedef struct {
    int tray_id;
    char *food_name;
    int prepared_by;
} food_tray_t;

typedef struct {
    food_tray_t **buf;            // cap slots, each holds a pointer to a tray
    int cap;
    int head;                     // next slot to take from
    int tail;                     // next slot to put into
    int count;                    // trays in the buffer
    pthread_mutex_t m;            // protects everything above
    pthread_cond_t is_not_full;   // cooks sleep here
    pthread_cond_t is_not_empty;  // attendees sleep here
} bb_t;

void bb_put(bb_t *q, food_tray_t *tray)
{
    pthread_mutex_lock(&q->m);                      // protect the count test
    while (q->count == q->cap)                      // full
        pthread_cond_wait(&q->is_not_full, &q->m);  // unlock, sleep, relock

    q->buf[q->tail] = tray;
    q->tail = (q->tail + 1) % q->cap;               // wrap
    q->count++;

    pthread_cond_signal(&q->is_not_empty);          // wake one attendee
    pthread_mutex_unlock(&q->m);
}

food_tray_t *bb_take(bb_t *q)
{
    food_tray_t *tray;

    pthread_mutex_lock(&q->m);                       // protect the count test
    while (q->count == 0)                            // empty
        pthread_cond_wait(&q->is_not_empty, &q->m);  // unlock, sleep, relock

    tray = q->buf[q->head];                          // oldest tray
    q->head = (q->head + 1) % q->cap;                // wrap
    q->count--;

    pthread_cond_signal(&q->is_not_full);            // wake one cook
    pthread_mutex_unlock(&q->m);
    return tray;
}
