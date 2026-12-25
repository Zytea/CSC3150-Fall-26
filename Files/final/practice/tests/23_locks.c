#include "locks.h"
#include "answer.c"

static int calls, others_do;              // others_do: how often another thread comes first
static int lock, number;

int test_and_set(int *addr)
{
    want(addr == &lock, "%s: test_and_set needs the address of the lock: lock", now);
    want(++calls < 50, "%s: the lock is free, but acquire never ends", now);
    int old = *addr;
    *addr = 1;
    if (others_do && --others_do == 0)
        *addr = 0;                        // the holder releases
    return old;
}

int compare_and_swap(int *addr, int expected, int new)
{
    want(addr == &number, "%s: compare_and_swap needs the address of the number: addr", now);
    want(++calls < 50, "%s: the loop never ends: read *addr again each time, stop after a success", now);
    if (others_do > 0) {
        others_do--;
        *addr += 10;                      // another thread was faster
    }
    if (*addr != expected)
        return 0;
    *addr = new;
    return 1;
}

static semaphore s;
static int slept;

static void fresh(int value)
{
    memset(&s, 0, sizeof s);
    pthread_mutex_init(&s.lock, 0);
    pthread_cond_init(&s.not_zero, 0);
    s.value = value;
    guard(&s.value, sizeof s.value);
    slept = 0;
}

static void somebody_posts(void *on)
{
    want(on == &s.not_zero, "%s: wait on not_zero", now);
    want(s.value == 0, "%s: nothing may change before the wait", now);
    if (++slept == 2)                     // the first wake-up comes too early
        s.value = 1;
}

int main(void)
{
    now = "acquire, the lock is free";
    lock = calls = 0;
    acquire(&lock);
    want(calls, "%s: test_and_set is missing", now);
    want(calls == 1 && lock == 1, "%s: the old value was 0, so stop after 1 call, not %d", now, calls);

    now = "acquire, another thread has the lock and releases it later";
    lock = 1;
    calls = 0;
    others_do = 3;
    acquire(&lock);
    want(calls == 4, "%s: it returns after %d calls, but the lock was not free", now, calls);

    now = "release";
    release(&lock);
    want(lock == 0, "%s: the lock must be 0, it is %d", now, lock);

    for (int k = 0; k < 3; k++) {
        now = k ? "atomic_add(addr, 5), another thread changes *addr in between" : "atomic_add(addr, 5), *addr is 7";
        number = 7;
        calls = 0;
        others_do = k;
        atomic_add(&number, 5);
        want(calls, "%s: compare_and_swap is missing", now);
        want(calls == k + 1, "%s: %s", now, calls > k + 1 ? "it was a success, but the loop goes on" :
             "compare_and_swap failed, so try again");
        want(number == 12 + 10 * k, "%s: want %d, got %d", now, 12 + 10 * k, number);
    }

    fresh(2);
    start("P, value is 2");
    P(&s);
    finish();
    want(locks, "%s: the lock is never locked", now);
    want(s.value == 1, "%s: value must be 1 now, it is %d", now, s.value);

    fresh(0);
    start("P, value is 0");
    others = somebody_posts;
    P(&s);
    finish();
    want(slept > 0, "%s: it must wait", now);
    want(slept > 1, "%s: after a wake-up, check value again (while, not if)", now);
    want(s.value == 0, "%s: after one V and this P, value must be 0, it is %d", now, s.value);

    fresh(0);
    start("V, value is 0");
    V(&s);
    finish();
    want(s.value == 1, "%s: value must be 1 now, it is %d", now, s.value);
    want(s.not_zero.signals + s.not_zero.broadcasts > 0, "%s: wake a waiting thread: signal not_zero", now);

    fresh(1);
    start("V, value is 1");
    V(&s);
    finish();
    want(s.value == 2, "%s: value must be 2 now, it is %d", now, s.value);
    return 0;
}
