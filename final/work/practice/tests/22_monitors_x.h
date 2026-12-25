// threads for the fake library: a list of thread bodies, run one after the other;
// when a thread waits, the next one in the list starts (its own waits nest the same way)
#ifndef MONITORS_X_H
#define MONITORS_X_H
#include "locks.h"

// a wrong answer may loop forever without waiting: end the test after 4 s, one line
#ifdef _WIN32
#include <windows.h>
static DWORD WINAPI monitors_dog(LPVOID arg)
{
    (void)arg;
    Sleep(4000);
    printf("%s: no return after 4 s: a loop that never ends (a request never unlinked?)\n", now);
    fflush(stdout);
    ExitProcess(1);
    return 0;
}
__attribute__((constructor)) static void monitors_watchdog(void)
{
    CreateThread(NULL, 0, monitors_dog, NULL, 0, NULL);
}
#endif

typedef void (*body_t)(void);
static body_t queue[32];
static int queued, started;
static void (*on_sleep)(void *on);      // optional: checks what a thread sleeps on

static void nobody(void)                // a wake-up with nothing changed
{
}

static int depth;                       // how deep the running thread is nested
static int unwoken[40];                 // the thread at this depth slept, and its last waker
                                        // did not signal or post what it sleeps on

static void last_wake_ok(int d)         // the thread at depth d has finished
{
    want(!unwoken[d], "%s: a thread sleeps on a CV or semaphore that its waker never"
         " signals or posts: sleep on the one the waker wakes", now);
}

static void start_next(void *on)
{
    int d = depth;
    unwoken[d] = 0;                     // it sleeps again: the last wake-up was not its last
    want(*(int *)on, "%s: a thread sleeps on a condition variable or semaphore that was"
         " never initialized", now);         // both fake types start with ok
    if (on_sleep)
        on_sleep(on);
    want(started < queued, "%s: a thread waits, but no thread is left that could wake it", now);
    if (guarded)                        // the sleeper changed them while it held the mutex
        memcpy(guarded_copy, guarded, guarded_size);
    body_t next = queue[started++];
    int *f = (int *)on;                 // cond: ok, signals, broadcasts; sem: ok, value, posts
    int wakes = f[1] + f[2];
    depth = d + 1;
    unwoken[depth] = 0;
    next();
    last_wake_ok(depth);
    depth = d;
    unwoken[d] = next != nobody && f[1] + f[2] == wakes;
}

// threads: a NULL-ended list; the first one runs first
static void run(const char *text, body_t *threads)
{
    start(text);
    queued = 0;
    started = 0;
    while (threads[queued]) {
        queue[queued] = threads[queued];
        queued++;
    }
    others = start_next;
    depth = 0;
    while (started < queued) {
        unwoken[0] = 0;
        queue[started++]();
        last_wake_ok(0);
    }
    finish();
}
#endif
