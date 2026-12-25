/*
 * 1.1  bounded buffer with a monitor            (Lec 9)
 *
 * A ring of cap slots shared by many threads. First in, first out.
 * One mutex and two condition variables guard it. No semaphores.
 *
 * bb_put(q, tray): adds tray.
 *   - sleeps on is_not_full while the buffer is full
 *   - wakes one attendee
 * bb_take(q): removes the oldest tray and returns it.
 *   - sleeps on is_not_empty while the buffer is empty
 *   - wakes one cook
 *
 * Solution: 1_buffer_monitor_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 1.1
 */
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
    // TODO
    pthread_mutex_lock(&q->m);
    while(q->count == q->cap)
        pthread_cond_wait(&q->is_not_full,&q->m);

    q->buf[q->tail] = tray;
    q->tail = (q->tail + 1) % q->cap;
    q->count++;

    pthread_cond_signal(&q->is_not_empty);
    pthread_mutex_unlock(&q->m);
}

food_tray_t *bb_take(bb_t *q)
{
    // TODO
    pthread_mutex_lock(&q->m);
    while(q->count == 0)
        pthread_cond_wait(&q->is_not_empty,&q->m);

    food_tray_t *tray = q->buf[q->head];
    q->head = (q->head + 1) % q->cap;
    q->count--;

    pthread_cond_signal(&q->is_not_full);
    pthread_mutex_unlock(&q->m);

    return tray;
}
