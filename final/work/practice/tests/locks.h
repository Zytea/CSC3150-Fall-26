// the pretend library behind fake/pthread.h and fake/semaphore.h
#include "fail.h"
#include <pthread.h>
#include <semaphore.h>

static const char *now = "";              // what the test is doing, for messages
static pthread_mutex_t *held;             // the mutex that is locked now
static int locks;                         // how often a mutex was locked
static void (*others)(void *on);          // the other threads run while this one sleeps
static void (*on_post)(sem_t *s);         // runs after each sem_post
static void (*on_unlock)(void);           // runs after each unlock

// the fields that only the holder of the mutex may change
static char *guarded, guarded_copy[256];
static size_t guarded_size;

static void guard(void *from, size_t size)
{
    guarded = from;
    guarded_size = size;
    memcpy(guarded_copy, guarded, size);
}

static int changed(void)
{
    return guarded && memcmp(guarded_copy, guarded, guarded_size) != 0;
}

// call before and after the function under test
static void start(const char *text)
{
    now = text;
    others = 0;
    on_unlock = 0;
    if (guarded)
        memcpy(guarded_copy, guarded, guarded_size);
}

static void finish(void)
{
    want(!held, "%s: the mutex is still locked at the end", now);
    want(!changed(), "%s: a field was changed without holding the mutex", now);
}

int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *attr)
{
    (void)attr;
    m->ok = 1;
    m->locked = 0;
    return 0;
}

int pthread_mutex_destroy(pthread_mutex_t *m)
{
    m->ok = 0;
    return 0;
}

int pthread_mutex_lock(pthread_mutex_t *m)
{
    want(m->ok, "%s: this mutex was never initialized", now);
    want(!m->locked, "%s: the mutex is locked twice, so the thread waits forever", now);
    want(!changed(), "%s: a field was changed before the mutex was locked", now);
    m->locked = 1;
    held = m;
    locks++;
    return 0;
}

int pthread_mutex_unlock(pthread_mutex_t *m)
{
    want(m->locked, "%s: the mutex is unlocked, but it was not locked", now);
    m->locked = 0;
    held = 0;
    if (guarded)
        memcpy(guarded_copy, guarded, guarded_size);
    if (on_unlock)
        on_unlock();
    return 0;
}

// the thread sleeps: the others run, and may change the fields
static void asleep(void *on, const char *call)
{
    static int deep;

    want(others, "%s: the thread waits (%s), but it should go on", now, call);
    want(++deep < 100, "%s: the thread waits forever", now);
    others(on);
    deep--;
    if (guarded)
        memcpy(guarded_copy, guarded, guarded_size);
}

int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *attr)
{
    (void)attr;
    c->ok = 1;
    c->signals = c->broadcasts = 0;
    return 0;
}

int pthread_cond_destroy(pthread_cond_t *c)
{
    c->ok = 0;
    return 0;
}

int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m)
{
    want(m->locked, "%s: pthread_cond_wait without holding the mutex", now);
    m->locked = 0;
    held = 0;
    asleep(c, "pthread_cond_wait");
    m->locked = 1;
    held = m;
    return 0;
}

int pthread_cond_signal(pthread_cond_t *c)
{
    c->signals++;
    return 0;
}

int pthread_cond_broadcast(pthread_cond_t *c)
{
    c->broadcasts++;
    return 0;
}

#ifndef OWN_SEM_INIT
int sem_init(sem_t *s, int pshared, unsigned int value)
{
    (void)pshared;
    s->ok = 1;
    s->value = value;
    s->posts = 0;
    return 0;
}

int sem_destroy(sem_t *s)
{
    s->ok = 0;
    return 0;
}
#endif

int sem_wait(sem_t *s)
{
    want(!held, "%s: sem_wait while holding the mutex: if it sleeps, nobody else can go on", now);
    while (s->value == 0)
        asleep(s, "sem_wait");
    s->value--;
    return 0;
}

int sem_post(sem_t *s)
{
    s->value++;
    s->posts++;
    if (on_post)
        on_post(s);
    return 0;
}
