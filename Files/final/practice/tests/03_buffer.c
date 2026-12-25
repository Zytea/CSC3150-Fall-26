#include "locks.h"
#include "answer.c"

static bb_t q;
static food_tray_t *slots[2];
static food_tray_t A = {1, "A", 0}, B = {2, "B", 0}, C = {3, "C", 0}, D = {4, "D", 0};
static int slept;

static const char *name(food_tray_t *t)
{
    return t == &A ? "A" : t == &B ? "B" : t == &C ? "C" : t == &D ? "D" : "no tray";
}

static void state(int head, int tail, int count)
{
    want(q.head == head && q.tail == tail && q.count == count,
         "%s: want head %d, tail %d, count %d, got head %d, tail %d, count %d",
         now, head, tail, count, q.head, q.tail, q.count);
    want(q.full.value == count, "%s: full must be %d, it is %d", now, count, q.full.value);
    want(q.empty.value == 2 - count, "%s: empty must be %d, it is %d", now, 2 - count, q.empty.value);
}

static void posted(sem_t *s)
{
    if (s == &q.full)
        want(q.count >= q.full.value, "%s: post to full, but no tray was added yet", now);
    if (s == &q.empty)
        want(2 - q.count >= q.empty.value, "%s: post to empty, but no slot became free yet", now);
}

// another thread, while this one sleeps
static void a_student_takes(void *on)
{
    others = 0;
    slept++;
    want(on == &q.empty, "%s: bb_put must wait on empty", now);
    want(q.count == 2, "%s: nothing may change before the wait", now);
    const char *me = now;
    now = "put A, put B, take";
    food_tray_t *t = bb_take(&q);
    want(t == &A, "%s: want A (first in, first out), got %s", now, name(t));
    now = me;
}

static void a_cook_puts(void *on)
{
    others = 0;
    slept++;
    want(on == &q.full, "%s: bb_take must wait on full", now);
    const char *me = now;
    now = "put D";
    bb_put(&q, &D);
    now = me;
}

static void trash(void)
{
    q.count = 77;
}

int main(void)
{
    food_tray_t *t;

    q.buf = slots;
    q.cap = 2;
    pthread_mutex_init(&q.m, 0);
    sem_init(&q.empty, 0, 2);
    sem_init(&q.full, 0, 0);
    guard(&q.cap, (char *)&q.empty - (char *)&q.cap);
    on_post = posted;

    start("put A (2 slots)");
    bb_put(&q, &A);
    finish();
    want(slots[0] == &A, "%s: A must be in slot 0, there is %s", now, name(slots[0]));
    state(0, 1, 1);

    start("put A, put B (2 slots)");
    bb_put(&q, &B);
    finish();
    want(slots[1] == &B, "%s: B must be in slot 1, there is %s", now, name(slots[1]));
    state(0, 0, 2);

    start("put C into a full buffer");
    others = a_student_takes;
    bb_put(&q, &C);
    finish();
    want(slept == 1, "%s: it must wait for a free slot", now);
    want(slots[0] == &C, "%s: C must be in slot 0, there is %s", now, name(slots[0]));
    state(1, 1, 2);

    start("take the second tray");
    t = bb_take(&q);
    finish();
    want(t == &B, "%s: want B, got %s", now, name(t));
    state(0, 1, 1);

    int before = locks;
    start("bb_count with 1 tray");
    on_unlock = trash;
    int n = bb_count(&q);
    on_unlock = 0;
    q.count = 1;
    want(n != 77, "%s: count is read again after the unlock", now);
    want(n == 1, "%s: want 1, got %d", now, n);
    want(!held, "%s: the mutex is still locked at the end", now);
    want(locks == before + 1, "%s: lock the mutex to read count", now);

    start("take the third tray");
    t = bb_take(&q);
    finish();
    want(t == &C, "%s: want C, got %s", now, name(t));
    state(1, 1, 0);

    start("take from an empty buffer");
    others = a_cook_puts;
    t = bb_take(&q);
    finish();
    want(slept == 2, "%s: it must wait for a tray", now);
    want(t == &D, "%s: want D, got %s", now, name(t));
    state(0, 0, 0);
    return 0;
}
