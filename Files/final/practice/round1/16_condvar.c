/*
 * Question 16: bounded buffer with a monitor     (Lec 9)
 *
 * The buffer of question 3 again, now with one lock and two condition
 * variables. A thread holds the lock all the time, only
 * pthread_cond_wait lets it go while the thread sleeps.
 *
 * produce   waits while the buffer is full, then puts item in.
 * consume   waits while the buffer is empty, then takes an item out.
 */
#include <pthread.h>

#define SIZE 4

typedef struct {
    int buf[SIZE];                  // a circle: put at tail, take from head
    int head;
    int tail;
    int count;                      // items in the buffer
    pthread_mutex_t buf_lock;       // protects the fields above
    pthread_cond_t is_not_full;     // producers wait here
    pthread_cond_t is_not_empty;    // consumers wait here
} buffer_t;

void produce(buffer_t *b, int item)
{
    // 1. lock
    ____;

    // 2. wait while the buffer is full
    while (____)
        ____;

    // 3. put item at the tail, move the tail around the circle, count it
    ____;
    ____;
    b->count++;

    // 4. wake one consumer
    ____;

    // 5. unlock
    pthread_mutex_unlock(&b->buf_lock);
}

int consume(buffer_t *b)
{
    // 1. lock
    pthread_mutex_lock(&b->buf_lock);

    // 2. wait while the buffer is empty
    ____
        ____;

    // 3. take the item at the head, move the head, count it
    int item = ____;
    ____;
    ____;

    // 4. wake one producer
    ____;

    // 5. unlock, return the item
    pthread_mutex_unlock(&b->buf_lock);
    return item;
}
