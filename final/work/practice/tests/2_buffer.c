#include "locks.h"
#include <signal.h>
#include <string.h>

static int lock_checked(pthread_mutex_t *m);
static int unlock_checked(pthread_mutex_t *m);
#define pthread_mutex_lock lock_checked
#define pthread_mutex_unlock unlock_checked
#include "answer.c"
#undef pthread_mutex_lock
#undef pthread_mutex_unlock

static bb_t q;
static food_tray_t *slots[2];
static food_tray_t A = {1, "A", 0}, B = {2, "B", 0}, C = {3, "C", 0}, D = {4, "D", 0};
static int slept;
static food_tray_t *seen[3];               // the slots as the last unlock left them

static void see(void)
{
    memcpy(seen, q.buf, q.cap * sizeof *seen);
}

static int lock_checked(pthread_mutex_t *m)
{
    want(memcmp(seen, q.buf, q.cap * sizeof *seen) == 0,
         "%s: a slot was written before the lock: the ring changes only under m", now);
    return pthread_mutex_lock(m);
}

static int unlock_checked(pthread_mutex_t *m)
{
    int r = pthread_mutex_unlock(m);
    see();
    return r;
}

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
    want(q.empty.value == q.cap - count, "%s: empty must be %d, it is %d", now, q.cap - count, q.empty.value);
}

static void posted(sem_t *s)
{
    if (s == &q.full)
        want(q.count >= q.full.value, "%s: post to full, but no tray was added yet", now);
    if (s == &q.empty) {
        want(q.cap - q.count >= q.empty.value, "%s: post to empty, but no slot became free yet", now);
        q.buf[(q.head + q.cap - 1) % q.cap] = NULL;    // a cook reuses the freed slot at once
        see();
    }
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

static void a_written(void)
{
    want(slots[0] == &A, "%s: write the slot before the unlock: the ring changes only under m", now);
}

static void crashed(int sig)
{
    (void)sig;
    fail("%s: crashed: check q == NULL first, return -1", now);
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
    on_unlock = a_written;
    bb_put(&q, &A);
    on_unlock = 0;
    finish();
    want(slots[0] == &A, "%s: A must be in slot 0, there is %s", now, name(slots[0]));
    state(0, 1, 1);

    start("put A, put B (2 slots)");
    bb_put(&q, &B);
    finish();
    want(slots[1] == &B, "%s: B must be in slot 1, there is %s", now, name(slots[1]));
    state(0, 0, 2);
    now = "bb_count, full buffer (head == tail)";
    want(bb_count(&q) == 2, "%s: want 2: return count, not a value from head and tail", now);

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
    now = "bb_count, empty buffer (head == tail)";
    want(bb_count(&q) == 0, "%s: want 0: return count, not a value from head and tail", now);

    food_tray_t *three[3] = {0};
    q.buf = three;
    q.cap = 3;
    sem_init(&q.empty, 0, 3);
    see();
    start("put A, B, C (3 slots)");
    bb_put(&q, &A);
    bb_put(&q, &B);
    bb_put(&q, &C);
    finish();
    want(three[0] == &A && three[1] == &B && three[2] == &C,
         "%s: want A, B, C in slots 0, 1, 2: step with %% cap", now);
    state(0, 0, 3);
    start("take A, B, C (3 slots)");
    want(bb_take(&q) == &A, "%s: want A first", now);
    want(bb_take(&q) == &B, "%s: want B second", now);
    want(bb_take(&q) == &C, "%s: want C third", now);
    finish();
    state(0, 0, 0);

    now = "bb_count(NULL)";
    signal(SIGSEGV, crashed);
    want(bb_count(NULL) == -1, "%s: return -1", now);
    return 0;
}
