#ifndef FAKE_SEMAPHORE_H
#define FAKE_SEMAPHORE_H
typedef struct { int ok, value, posts; } sem_t;

int sem_init(sem_t *s, int pshared, unsigned int value);
int sem_destroy(sem_t *s);
int sem_wait(sem_t *s);
int sem_post(sem_t *s);
#endif
