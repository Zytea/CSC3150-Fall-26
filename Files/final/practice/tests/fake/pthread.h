// a pretend pthread library: one real thread, every call is checked
#ifndef FAKE_PTHREAD_H
#define FAKE_PTHREAD_H
#include <stdlib.h>         // on Linux it brings the real types: rename ours
#include <sys/types.h>
typedef struct { int ok, locked; } fake_mutex_t;
typedef struct { int ok, signals, broadcasts; } fake_cond_t;
typedef struct { int unused; } fake_attr_t;
#define pthread_mutex_t fake_mutex_t
#define pthread_cond_t fake_cond_t
#define pthread_mutexattr_t fake_attr_t
#define pthread_condattr_t fake_attr_t
#define pthread_attr_t fake_attr_t
#define pthread_t fake_thread_t
typedef int fake_thread_t;

int pthread_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *attr);
int pthread_mutex_destroy(pthread_mutex_t *m);
int pthread_mutex_lock(pthread_mutex_t *m);
int pthread_mutex_unlock(pthread_mutex_t *m);
int pthread_cond_init(pthread_cond_t *c, const pthread_condattr_t *attr);
int pthread_cond_destroy(pthread_cond_t *c);
int pthread_cond_wait(pthread_cond_t *c, pthread_mutex_t *m);
int pthread_cond_signal(pthread_cond_t *c);
int pthread_cond_broadcast(pthread_cond_t *c);
int pthread_create(pthread_t *thread, const pthread_attr_t *attr, void *(*start)(void *), void *arg);
int pthread_join(pthread_t thread, void **result);
#endif
