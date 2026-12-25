#include "locks.h"
#include "answer.c"

static buffer_t b;
static int slept;

static void fresh(int head, int tail, int count)
{
    memset(&b, 0, sizeof b);
    held = 0;
    pthread_mutex_init(&b.buf_lock, 0);
    pthread_cond_init(&b.is_not_full, 0);
    pthread_cond_init(&b.is_not_empty, 0);
    b.head = head;
    b.tail = tail;
    b.count = count;
    for (int i = 0; i < count; i++)
        b.buf[(head + i) % SIZE] = 10 + i;
    guard(&b, (char *)&b.buf_lock - (char *)&b);
    slept = 0;
}

static void state(int head, int tail, int count)
{
    want(b.head == head && b.tail == tail && b.count == count,
         "%s: want head %d, tail %d, count %d, got head %d, tail %d, count %d",
         now, head, tail, count, b.head, b.tail, b.count);
}

static void woken(pthread_cond_t *right, pthread_cond_t *wrong, const char *who, const char *name)
{
    want(right->signals + right->broadcasts > 0, "%s: wake one %s: signal %s", now, who, name);
    want(wrong->signals + wrong->broadcasts == 0, "%s: wrong condition variable: wake a %s (%s)", now, who, name);
}

static void one_is_taken(void *on)
{
    want(on == &b.is_not_full, "%s: a producer sleeps on is_not_full", now);
    want(b.count == SIZE, "%s: nothing may change before the wait", now);
    if (++slept == 2) {               // the first wake-up comes too early
        b.head = (b.head + 1) % SIZE;
        b.count--;
    }
}

static void one_is_put(void *on)
{
    want(on == &b.is_not_empty, "%s: a consumer sleeps on is_not_empty", now);
    want(b.count == 0, "%s: nothing may change before the wait", now);
    if (++slept == 2) {               // the first wake-up comes too early
        b.buf[b.tail] = 77;
        b.tail = (b.tail + 1) % SIZE;
        b.count++;
    }
}

int main(void)
{
    int item;

    fresh(0, 0, 0);
    start("produce(5), the buffer is empty");
    produce(&b, 5);
    finish();
    want(b.buf[0] == 5, "%s: 5 must be in buf[0]", now);
    state(0, 1, 1);
    woken(&b.is_not_empty, &b.is_not_full, "consumer", "is_not_empty");

    fresh(1, SIZE - 1, SIZE - 2);
    start("produce(5), the tail is at the last slot");
    produce(&b, 5);
    finish();
    want(b.buf[SIZE - 1] == 5, "%s: 5 must be in the last slot", now);
    state(1, 0, SIZE - 1);

    fresh(1, 1, SIZE);
    start("produce(5), the buffer is full");
    others = one_is_taken;
    produce(&b, 5);
    finish();
    want(slept > 0, "%s: it must wait", now);
    want(slept > 1, "%s: after a wake-up, check again if the buffer is full (while, not if)", now);
    want(b.buf[1] == 5, "%s: 5 must go into the slot that became free", now);
    state(2, 2, SIZE);

    fresh(0, 2, 2);
    start("consume, 10 and 11 are in the buffer");
    item = consume(&b);
    finish();
    want(item == 10, "%s: want 10 (the head), got %d", now, item);
    state(1, 2, 1);
    woken(&b.is_not_full, &b.is_not_empty, "producer", "is_not_full");

    fresh(SIZE - 1, 1, 2);
    start("consume, the head is at the last slot");
    item = consume(&b);
    finish();
    want(item == 10, "%s: want 10 (the head), got %d", now, item);
    state(0, 1, 1);

    fresh(2, 2, 0);
    start("consume, the buffer is empty");
    others = one_is_put;
    item = consume(&b);
    finish();
    want(slept > 0, "%s: it must wait", now);
    want(slept > 1, "%s: after a wake-up, check again if the buffer is empty (while, not if)", now);
    want(item == 77, "%s: want the new item, got %d", now, item);
    state(3, 3, 0);
    return 0;
}
