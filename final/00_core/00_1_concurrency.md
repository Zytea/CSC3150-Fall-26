# Core 1: Concurrency

- **Project 1**: a **bounded buffer** and a **reader-writer lock**, written with pthreads.
- One pattern serves both: a ==**monitor**== = 1 mutex + condition variables + plain counters.
- **Type** in `core_1_concurrency/`: `1_buffer_monitor.c` (check 1.1), `2_rwlock_writers.c` (check 1.2), `3_buffer_sem.c` (check 1.3).

## 1. The Calls

| Call | Does |
|---|---|
| `pthread_mutex_lock(&m)`, `pthread_mutex_unlock(&m)` | only one thread **holds** `m` at a time |
| `pthread_cond_wait(&c, &m)` | unlocks `m`, sleeps, **locks `m` again** before it returns |
| `pthread_cond_signal(&c)` | wakes **one** sleeper of `c` |
| `pthread_cond_broadcast(&c)` | wakes **all** sleepers of `c` |
| `sem_wait(&s)` | value − 1<br>at 0 it sleeps first |
| `sem_post(&s)` | value + 1<br>wakes one sleeper |

- Every call takes an **address**: `&q->m`, where `q` is a pointer to the struct.

## 2. The Monitor Pattern

**Spine**: lock → `while` it cannot go: wait → change the state → wake who can go now → unlock.

| Edge question | In a monitor |
|---|---|
| order | **test under the lock**: lock first, then the `while` |
| order | **`while`, never `if`**: before the woken thread runs, another thread may have taken the slot, so it tests again |
| still held | **unlock** before every `return` |
| boundary | the ring index **wraps**: `(i + 1) % cap` |

- **Whom to wake**:
    - `signal`: **any one** sleeper of that condition variable may go
    - `broadcast`: **all** may go, or only a **particular** one may go

## 3. Bounded Buffer

```c
typedef struct {
    // cap slots, each a pointer to a tray
    food_tray_t **buf;
    int cap;
    // next slot to take from
    int head;
    // next slot to put into
    int tail;
    // trays in the buffer
    int count;
    // protects everything above
    pthread_mutex_t m;
    // cooks sleep here
    pthread_cond_t is_not_full;
    // attendees sleep here
    pthread_cond_t is_not_empty;
} bb_t;
```

```c
void bb_put(bb_t *q, food_tray_t *tray)
{
    // 1 lock
    pthread_mutex_lock(&q->m);
    // 2 full: wait
    while (q->count == q->cap)
        pthread_cond_wait(&q->is_not_full, &q->m);

    // 3 change the state
    q->buf[q->tail] = tray;
    // boundary: wrap
    q->tail = (q->tail + 1) % q->cap;
    q->count++;

    // 4 one attendee can go now
    pthread_cond_signal(&q->is_not_empty);
    // 5 unlock
    pthread_mutex_unlock(&q->m);
}

food_tray_t *bb_take(bb_t *q)
{
    food_tray_t *tray;

    // 1 lock
    pthread_mutex_lock(&q->m);
    // 2 empty: wait
    while (q->count == 0)
        pthread_cond_wait(&q->is_not_empty, &q->m);

    // 3 change the state: the oldest tray
    tray = q->buf[q->head];
    // boundary: wrap
    q->head = (q->head + 1) % q->cap;
    q->count--;

    // 4 one cook can go now
    pthread_cond_signal(&q->is_not_full);
    // 5 unlock
    pthread_mutex_unlock(&q->m);
    return tray;
}
```

- `bb_take` is **`bb_put` mirrored**: `head` for `tail`, `--` for `++`, the two conditions swapped.
- Save the tray in a local **before** the unlock, return it **after**.

## 4. Reader-Writer Lock

- **Rule**: many readers together, **or** one writer alone. Here **writers go first**.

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
    // a reader waits for every writer,
    // active or waiting: writers first
    while (rw->AW > 0 || rw->WW > 0)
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
    // writers first: one writer
    if (rw->WW > 0)
        pthread_cond_signal(&rw->ok_to_write);
    // no waiting writer: all readers
    else if (rw->WR > 0)
        pthread_cond_broadcast(&rw->ok_to_read);
    pthread_mutex_unlock(&rw->m);
}
```

- A lock function = the spine **without a wake**: **waiting++ before** the `while`, **waiting--, active++ after** it.
- An unlock function = the spine **without a wait**: **active--**, then wake who can go now.

## 5. Bounded Buffer with Semaphores

Project 1's own form: 2 counting semaphores do the waiting, the mutex only protects the ring.

| Semaphore | Counts | Starts at |
|---|---|---|
| `empty` | free slots | `cap`: `sem_init(&q->empty, 0, capacity);` |
| `full` | trays | 0: `sem_init(&q->full, 0, 0);` |

```c
void bb_put(bb_t *q, food_tray_t *tray)
{
    // order: wait first, lock second:
    // a sleeper that holds m blocks everyone
    sem_wait(&q->empty);
    pthread_mutex_lock(&q->m);

    q->buf[q->tail] = tray;
    q->tail = (q->tail + 1) % q->cap;
    q->count++;

    pthread_mutex_unlock(&q->m);
    // one more tray
    sem_post(&q->full);
}

food_tray_t *bb_take(bb_t *q)
{
    food_tray_t *tray;

    // order: wait first, lock second
    sem_wait(&q->full);
    pthread_mutex_lock(&q->m);

    // the oldest tray
    tray = q->buf[q->head];
    q->head = (q->head + 1) % q->cap;
    q->count--;

    pthread_mutex_unlock(&q->m);
    // one more free slot
    sem_post(&q->empty);
    return tray;
}

int bb_count(bb_t *q)
{
    int count;

    // bad input: no buffer
    if (q == NULL)
        return -1;

    // order: a read of count needs m too
    pthread_mutex_lock(&q->m);
    count = q->count;
    pthread_mutex_unlock(&q->m);
    return count;
}
```

- `bb_take` is **`bb_put` mirrored**: `full` and `empty` swapped, `head` for `tail`, `--` for `++`.
- **No `while`**: the semaphore's value is the test.
- `bb_count` locks `m` even to **read** `count`: another thread may be changing it.

## 6. Rule Changes

| The task says | Change | Tested in |
|---|---|---|
| **readers first** | a reader waits only while a writer is **active**<br>the writer's unlock wakes **all waiting readers**<br>no reader waits: one writer | 8.1, 8.2 |
| a buffer of **ints** | `int *buf`<br>the same 3 ring lines | |
| `put` **fails** when full, no waiting | no `while`: `if (q->count == q->cap)` → unlock, `return -1` | |
| **3 threads take turns** | one shared `turn`<br>`while (turn != me) wait`<br>`turn = next`<br>**broadcast** | 13.1 |
| a **barrier** for N threads | count arrivals<br>the Nth one broadcasts, the others wait | |
