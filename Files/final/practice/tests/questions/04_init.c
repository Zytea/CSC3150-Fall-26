/*
 * Question 4: bounded buffer, start and end      (Homework 1)
 *
 * bb_init      prepares an empty buffer with capacity slots.
 *              Return 0, or -1 on failure. If a step fails, undo the
 *              steps before it.
 * bb_destroy   frees everything bb_init made.
 *
 * Given: calloc, sem_init and pthread_mutex_init. The last two return 0
 * when they work.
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
    food_tray_t **buf;    // cap slots, each holds a pointer to a tray
    int cap;
    int head;             // the next slot to take from
    int tail;             // the next slot to put into
    int count;            // trays in the buffer
    sem_t empty;          // number of free slots
    sem_t full;           // number of trays
    pthread_mutex_t m;    // protects head, tail, count
} bb_t;

int bb_init(bb_t *q, int capacity)
{
//{
    // 1. a bad argument: return -1
    if (q == NULL || «capacity <= 0»)
        return -1;

    // 2. allocate capacity slots, each the size of a tray pointer
    q->buf = calloc(«capacity», «sizeof(food_tray_t *)»);
    if («q->buf == NULL»)
        return -1;

    // 3. an empty buffer
    q->cap = «capacity»;
    q->head = 0;
    q->tail = 0;
    q->count = «0»;

    // 4. empty starts at capacity. Failed: free buf
    if (sem_init(&q->empty, 0, «capacity») != 0) {
        «free(q->buf)»;
        return -1;
    }

    // 5. full starts at 0. Failed: undo 4 and 2
    if (sem_init(&q->full, 0, «0») != 0) {
        «sem_destroy(&q->empty)»;
        free(q->buf);
        return -1;
    }

    // 6. the mutex. Failed: undo 5, 4 and 2
    if («pthread_mutex_init(&q->m, NULL)» != 0) {
        sem_destroy(&q->full);
        sem_destroy(&q->empty);
        free(q->buf);
        return -1;
    }
    return 0;
//}
}

void bb_destroy(bb_t *q)
{
//{
    // 1. destroy the mutex and both semaphores
    «pthread_mutex_destroy(&q->m)»;
    «sem_destroy(&q->full)»;
    «sem_destroy(&q->empty)»;

    // 2. free the slots
    «free(q->buf)»;
//}
}
