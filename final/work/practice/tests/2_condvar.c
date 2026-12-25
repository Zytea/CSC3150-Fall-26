#include "locks.h"
#include "answer.c"

#define SIZE 4
static bb_t b;
static food_tray_t *slots[SIZE];
static food_tray_t T[SIZE], NEW, LATE;      // T[i]: the trays in the buffer, oldest first
static int slept;

static void fresh(int head, int tail, int count)
{
    memset(&b, 0, sizeof b);
    held = 0;
    b.buf = slots;
    b.cap = SIZE;
    pthread_mutex_init(&b.m, 0);
    pthread_cond_init(&b.is_not_full, 0);
    pthread_cond_init(&b.is_not_empty, 0);
    b.head = head;
    b.tail = tail;
    b.count = count;
    for (int i = 0; i < count; i++)
        slots[(head + i) % SIZE] = &T[i];
    guard(&b, (char *)&b.m - (char *)&b);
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
    want(on == &b.is_not_full, "%s: bb_put sleeps on is_not_full", now);
    want(b.count == SIZE, "%s: nothing may change before the wait", now);
    if (++slept == 2) {               // the first wake-up comes too early
        b.head = (b.head + 1) % SIZE;
        b.count--;
    }
}

static void one_is_put(void *on)
{
    want(on == &b.is_not_empty, "%s: bb_take sleeps on is_not_empty", now);
    want(b.count == 0, "%s: nothing may change before the wait", now);
    if (++slept == 2) {               // the first wake-up comes too early
        b.buf[b.tail] = &LATE;
        b.tail = (b.tail + 1) % SIZE;
        b.count++;
    }
}

int main(void)
{
    food_tray_t *item;

    fresh(0, 0, 0);
    start("bb_put(NEW), the buffer is empty");
    bb_put(&b, &NEW);
    finish();
    want(b.buf[0] == &NEW, "%s: the tray must be in buf[0]", now);
    state(0, 1, 1);
    woken(&b.is_not_empty, &b.is_not_full, "attendee", "is_not_empty");

    fresh(1, SIZE - 1, SIZE - 2);
    start("bb_put(NEW), the tail is at the last slot");
    bb_put(&b, &NEW);
    finish();
    want(b.buf[SIZE - 1] == &NEW, "%s: the tray must be in the last slot", now);
    state(1, 0, SIZE - 1);

    fresh(1, 1, SIZE);
    start("bb_put(NEW), the buffer is full");
    others = one_is_taken;
    bb_put(&b, &NEW);
    finish();
    want(slept > 0, "%s: it must wait", now);
    want(slept > 1, "%s: after a wake-up, check again if the buffer is full (while, not if)", now);
    want(b.buf[1] == &NEW, "%s: the tray must go into the slot that became free", now);
    state(2, 2, SIZE);

    fresh(0, 2, 2);
    start("bb_take, two trays are in the buffer");
    item = bb_take(&b);
    finish();
    want(item == &T[0], "%s: want the oldest tray (the one at head)", now);
    state(1, 2, 1);
    woken(&b.is_not_full, &b.is_not_empty, "cook", "is_not_full");

    fresh(SIZE - 1, 1, 2);
    start("bb_take, the head is at the last slot");
    item = bb_take(&b);
    finish();
    want(item == &T[0], "%s: want the oldest tray (the one at head)", now);
    state(0, 1, 1);

    fresh(2, 2, 0);
    start("bb_take, the buffer is empty");
    others = one_is_put;
    item = bb_take(&b);
    finish();
    want(slept > 0, "%s: it must wait", now);
    want(slept > 1, "%s: after a wake-up, check again if the buffer is empty (while, not if)", now);
    want(item == &LATE, "%s: want the tray that was put while it slept", now);
    state(3, 3, 0);
    return 0;
}
