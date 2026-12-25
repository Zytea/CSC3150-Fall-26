# More 8: Concurrency, Readers First

- **Project 1, Part 1**: the reader-writer lock where **readers go first**. Core 1 has writers first.
- The monitor spine stays: lock → `while` it cannot go: wait → change the state → wake → unlock.
- **The struct, the 4 counters and the function names are Core 1's.**
- `// changed:` marks what changes:
    - in section 2, against Core 1's lock
    - in section 3, against section 2
- **Files** in `more_08_readers/`: `1_rwlock_readers.c` (check 8.1), `2_rwlock_readers_sem.c` (check 8.2).

## 1. What "First" Changes

| | Writers first: Core 1 | Readers first: here |
|---|---|---|
| a reader waits while | a writer is active **or waiting** | a writer is **active** |
| a writer waits while | anyone is active | anyone is active |
| the last reader out wakes | one writer | one writer |
| a leaving writer wakes | one writer<br>no writer waits: all readers | **all readers**<br>no reader waits: one writer |

- **2 places change**: the reader's `while`, and whom the writer's unlock wakes.
- With readers first a writer **can starve**: while the readers overlap without a gap, it never gets the lock.

**Project 1's `rwlock_t`** names the same 4 counters in words:

| Project 1's name | Here | Holds |
|---|---|---|
| `readers` | `AR` | active readers |
| `readers_waiting` | `WR` | waiting readers |
| `writers_waiting` | `WW` | waiting writers |
| `writer_active` | `AW` | active writers: 0 or 1<br>in Project 1 a `bool` |

- A `bool` changes how the lines of `AW` look:
    - the test: `while (rw->writer_active)`
    - a writer goes in: `rw->writer_active = true;`
    - a writer leaves: `rw->writer_active = false;`
    - `bool`, `true`, `false` come from `<stdbool.h>`

## 2. Writers Sleep on a Condition Variable

```c
typedef struct {
    // protects the 4 counters
    pthread_mutex_t m;
    // waiting readers sleep here
    pthread_cond_t ok_to_read;
    // waiting writers sleep here
    pthread_cond_t ok_to_write;
    // Active / Waiting Readers / Writers
    int AR, WR, AW, WW;
} rwlock_monitor_t;
```

```c
void rwm_rlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->WR++;
    // changed: a reader waits only for an
    // active writer, never for a waiting one
    while (rw->AW > 0)
        pthread_cond_wait(&rw->ok_to_read, &rw->m);
    rw->WR--;
    rw->AR++;
    // the reading itself runs without m
    pthread_mutex_unlock(&rw->m);
}

void rwm_runlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->AR--;
    // boundary: the last reader out
    if (rw->AR == 0 && rw->WW > 0)
        pthread_cond_signal(&rw->ok_to_write);
    pthread_mutex_unlock(&rw->m);
}

void rwm_wlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->WW++;
    // a writer waits for anyone active
    while (rw->AW > 0 || rw->AR > 0)
        pthread_cond_wait(&rw->ok_to_write,
                          &rw->m);
    rw->WW--;
    rw->AW++;
    pthread_mutex_unlock(&rw->m);
}

void rwm_wunlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->AW--;
    // changed: readers first, all of them
    if (rw->WR > 0)
        pthread_cond_broadcast(&rw->ok_to_read);
    // no waiting reader: one writer
    else if (rw->WW > 0)
        pthread_cond_signal(&rw->ok_to_write);
    pthread_mutex_unlock(&rw->m);
}
```

- **`broadcast` for readers**: all of them may read together. **`signal` for a writer**: only one may write.

## 3. Writers Sleep on a Semaphore

- **Project 1's `rwlock_t`** has `sem_t wlock;` and no `ok_to_write`.
- `rwm_rlock` keeps every line. 3 things change:

| Place | With `ok_to_write` | With `wlock` |
|---|---|---|
| a writer sleeps | `pthread_cond_wait`: it unlocks `m` itself | unlock `m`, `sem_wait`, lock `m`: by hand |
| wake one writer, in both unlocks | `pthread_cond_signal(&rw->ok_to_write)` | `sem_post(&rw->wlock)` |
| the start and the end | `pthread_cond_init`, `pthread_cond_destroy` | `sem_init(&rw->wlock, 0, 0)`, `sem_destroy` |

```c
void rwm_runlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->AR--;
    // changed: sem_post, one writer may try again
    if (rw->AR == 0 && rw->WW > 0)
        sem_post(&rw->wlock);
    pthread_mutex_unlock(&rw->m);
}

void rwm_wlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->WW++;
    while (rw->AW > 0 || rw->AR > 0) {
        // changed: 3 lines where the condition
        // variable needs 1
        // still held: sem_wait does not unlock m,
        // so unlock it before sleeping
        pthread_mutex_unlock(&rw->m);
        sem_wait(&rw->wlock);
        // order: lock again, then test again
        pthread_mutex_lock(&rw->m);
    }
    rw->WW--;
    rw->AW++;
    pthread_mutex_unlock(&rw->m);
}

void rwm_wunlock(rwlock_monitor_t *rw)
{
    pthread_mutex_lock(&rw->m);
    rw->AW--;
    if (rw->WR > 0)
        pthread_cond_broadcast(&rw->ok_to_read);
    // changed: sem_post, one writer may try again
    else if (rw->WW > 0)
        sem_post(&rw->wlock);
    pthread_mutex_unlock(&rw->m);
}
```

- A `sem_post` that comes before the writer sleeps is **not lost**: the semaphore keeps it for the next `sem_wait`.

```c
int rwm_init(rwlock_monitor_t *rw)
{
    rw->AR = 0;
    rw->WR = 0;
    rw->AW = 0;
    rw->WW = 0;

    // NULL: default attributes
    pthread_mutex_init(&rw->m, NULL);
    pthread_cond_init(&rw->ok_to_read, NULL);
    // first 0: for the threads of one process
    // second 0: the value it starts with
    sem_init(&rw->wlock, 0, 0);
    return 0;
}

void rwm_destroy(rwlock_monitor_t *rw)
{
    pthread_mutex_destroy(&rw->m);
    pthread_cond_destroy(&rw->ok_to_read);
    sem_destroy(&rw->wlock);
}
```

- **Every init has its destroy**, with the same address.
