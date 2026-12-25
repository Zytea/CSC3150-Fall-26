/*
 * 1.3  bounded buffer with semaphores            (Project 1, Part 2)
 *
 * A ring of cap slots shared by many threads. First in, first out.
 *
 * bb_put(q, tray): adds tray. Sleeps while the buffer is full.
 * bb_take(q): removes the oldest tray and returns it. Sleeps while the buffer is empty.
 * bb_count(q): returns the number of trays, read safely. Returns -1 if q is NULL.
 *
 * Solution: 3_buffer_sem_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 1.3
 */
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
    // TODO
    sem_wait(&q->empty);
    pthread_mutex_lock(&q->m);

    q->buf[q->tail] = tray;
    q->tail = (q->tail + 1 ) % q->cap;
    q->count++;

    pthread_mutex_unlock(&q->m);
    sem_post(&q->full);
}

food_tray_t *bb_take(bb_t *q)
{
    // TODO
    sem_wait(&q->full);
    pthread_mutex_lock(&q->m);

    food_tray_t *tray = q->buf[q->head];
    q->head = (q->head + 1 ) % q->cap;
    q->count--;

    pthread_mutex_unlock(&q->m);
    sem_post(&q->empty);
    return tray;
}

int bb_count(bb_t *q)
{
    // TODO
    if (q == NULL) return -1;

    pthread_mutex_lock(&q->m);
    int count = q->count;
    pthread_mutex_unlock(&q->m);
    return count;

}
