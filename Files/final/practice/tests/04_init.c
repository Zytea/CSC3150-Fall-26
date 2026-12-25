#define OWN_SEM_INIT
#include "locks.h"

// count what is made and what is undone. step number `broken` fails
static int step, broken, sems, mutexes, blocks;
static size_t asked;

static int works(void)
{
    return ++step != broken;
}

int sem_init(sem_t *s, int pshared, unsigned int value)
{
    (void)pshared;
    if (!works())
        return -1;
    s->ok = 1;
    s->value = value;
    sems++;
    return 0;
}

int sem_destroy(sem_t *s)
{
    want(s->ok == 1, "%s: a semaphore is destroyed that was not initialized", now);
    s->ok = 0;
    sems--;
    return 0;
}

static int t_mutex_init(pthread_mutex_t *m, const pthread_mutexattr_t *attr)
{
    (void)attr;
    if (!works())
        return -1;
    m->ok = 1;
    m->locked = 0;
    mutexes++;
    return 0;
}

static int t_mutex_destroy(pthread_mutex_t *m)
{
    want(m->ok == 1, "%s: a mutex is destroyed that was not initialized", now);
    m->ok = 0;
    mutexes--;
    return 0;
}

static void *t_calloc(size_t n, size_t size)
{
    if (!works())
        return 0;
    asked = n * size;
    blocks++;
    return calloc(n + 1, size + 1);
}

static void *t_malloc(size_t size)
{
    return t_calloc(1, size);
}

static void t_free(void *p)
{
    if (p)
        blocks--;
    free(p);
}

#define pthread_mutex_init t_mutex_init
#define pthread_mutex_destroy t_mutex_destroy
#define calloc t_calloc
#define malloc t_malloc
#define free t_free
#include "answer.c"

int main(void)
{
    bb_t q;
    int r;

    now = "bb_init(q, 3)";
    memset(&q, 0x55, sizeof q);
    r = bb_init(&q, 3);
    want(r == 0, "%s: return 0, not %d", now, r);
    want(blocks == 1 && q.buf, "%s: allocate the slots and keep them in q->buf", now);
    want(asked == 3 * sizeof(void *), "%s: a slot holds a pointer: 3 slots are %d bytes, you asked for %d",
         now, (int)(3 * sizeof(void *)), (int)asked);
    want(q.cap == 3 && q.head == 0 && q.tail == 0 && q.count == 0,
         "%s: want cap 3, head 0, tail 0, count 0, got %d, %d, %d, %d", now, q.cap, q.head, q.tail, q.count);
    want(q.empty.ok == 1 && q.full.ok == 1 && q.m.ok == 1, "%s: initialize empty, full and m", now);
    want(q.empty.value == 3, "%s: empty counts free slots: it starts at 3, not %d", now, q.empty.value);
    want(q.full.value == 0, "%s: full counts trays: it starts at 0, not %d", now, q.full.value);

    now = "bb_destroy";
    bb_destroy(&q);
    want(q.m.ok == 0, "%s: destroy the mutex", now);
    want(q.full.ok == 0, "%s: destroy full", now);
    want(q.empty.ok == 0, "%s: destroy empty", now);
    want(blocks == 0, "%s: free q->buf", now);

    now = "bb_init(q, 1)";
    want(bb_init(&q, 1) == 0, "%s: one slot is fine: return 0", now);
    bb_destroy(&q);

    for (int cap = -1; cap <= 0; cap++) {
        now = cap ? "bb_init(q, -1)" : "bb_init(q, 0)";
        step = 0;
        r = bb_init(&q, cap);
        want(r == -1 && step == 0, "%s: no slots make no sense: return -1 at once", now);
    }
    now = "bb_init(NULL, 3)";
    want(bb_init(NULL, 3) == -1, "%s: return -1", now);

    const char *text[] = {"bb_init, step 1 of 4 fails", "bb_init, step 2 of 4 fails",
                          "bb_init, step 3 of 4 fails", "bb_init, step 4 of 4 fails"};
    for (broken = 1; broken <= 4; broken++) {
        now = text[broken - 1];
        step = 0;
        memset(&q, 0x55, sizeof q);
        r = bb_init(&q, 3);
        want(step >= broken, "%s: calloc, two sem_init and pthread_mutex_init are needed", now);
        want(r == -1, "%s: return -1, not %d", now, r);
        want(step == broken, "%s: stop at the failure", now);
        want(sems == 0, "%s: destroy the semaphore(s) made before", now);
        want(mutexes == 0, "%s: destroy the mutex made before", now);
        want(blocks == 0, "%s: free q->buf", now);
    }
    return 0;
}
