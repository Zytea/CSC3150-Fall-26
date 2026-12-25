# More 13: Concurrency, Turns, Forks, the Banker

- **Lecture mechanisms as code**: the monitor spine of Core 1 twice more, then the Banker's safety check.
- **Files** in `more_13_threads/`: `1_turns_cv.c` (check 13.1), `2_dining.c` (check 13.2), `3_banker.c` (check 13.3).

## 1. Three Threads Take Turns

**Thread 0 prints A, thread 1 prints B, thread 2 prints C**, strictly in turn, 4 rounds: `ABCABCABCABC`.

```c
#define N 3
#define ROUNDS 4

// whose turn it is
int turn;
pthread_mutex_t m;
pthread_cond_t turn_changed;
// ids[i] is i: thread i gets &ids[i]
int ids[N];
```

**Spine**: lock → `while` it is not my turn: wait → print, pass the turn on → wake all → unlock.

```c
void *print_letter(void *arg)
{
    // arg points to this thread's id
    int id = *(int *)arg;

    for (int round = 0; round < ROUNDS; round++) {
        // 1 lock
        pthread_mutex_lock(&m);
        // 2 not my turn: wait
        while (turn != id)
            pthread_cond_wait(&turn_changed, &m);

        // 3 print my letter
        printf("%c", 'A' + id);
        // 3 pass the turn on
        // boundary: after the last thread,
        // thread 0 again
        turn = (id + 1) % N;
        // 4 wake all: signal could wake a thread
        // whose turn it is not
        pthread_cond_broadcast(&turn_changed);
        // 5 unlock
        pthread_mutex_unlock(&m);
    }
    // a thread function returns a pointer
    return NULL;
}
```

```c
int main(void)
{
    pthread_t threads[N];
    turn = 0;
    pthread_mutex_init(&m, NULL);
    pthread_cond_init(&turn_changed, NULL);
    for (int i = 0; i < N; i++) {
        // &i is the trap: i changes while the
        // thread starts, so each gets its own int
        ids[i] = i;
        pthread_create(&threads[i], NULL,
                       print_letter, &ids[i]);
    }
    // main waits: when main returns,
    // every thread ends with it
    for (int i = 0; i < N; i++)
        pthread_join(threads[i], NULL);
    return 0;
}
```

- A thread function has one shape: **`void *f(void *arg)`**.
- Here `arg` points to an `int`: `*(int *)arg` reads the id.
- `pthread_create(&thread, NULL, f, arg)`: the function's **name**, no parentheses.

## 2. Five Philosophers

**5 philosophers, 1 fork between each 2 neighbours.** A philosopher eats with **both** forks: `pickup_forks(i)`, eat, `return_forks(i)`.

```c
#define N 5
#define LEFT(i) (((i) + N - 1) % N)
#define RIGHT(i) (((i) + 1) % N)

enum { THINKING, HUNGRY, EATING };

// THINKING, HUNGRY or EATING
int state[N];
// protects state[]
pthread_mutex_t m;
// philosopher i sleeps on cv[i]
pthread_cond_t cv[N];
```

- **No fork variables**: a fork is in use exactly when a philosopher beside it is `EATING`.
- `LEFT(0)` is 4: **`+ N` before `% N`**, because `-1 % 5` is `-1` in C.

**Spine of `test(i)`**: hungry? → both neighbours not eating? → `EATING`, wake `i`.

```c
void test(int i)
{
    // not waiting for forks
    if (state[i] != HUNGRY)
        return;
    // a neighbour holds a fork
    if (state[LEFT(i)] == EATING
        || state[RIGHT(i)] == EATING)
        return;

    // both forks in one step
    state[i] = EATING;
    // i may sleep on cv[i]: wake it
    pthread_cond_signal(&cv[i]);
}

void pickup_forks(int i)
{
    // 1 lock
    pthread_mutex_lock(&m);
    state[i] = HUNGRY;
    // both forks may be free right now
    test(i);
    // 2 not eating yet: wait
    while (state[i] != EATING)
        pthread_cond_wait(&cv[i], &m);
    // 5 unlock
    pthread_mutex_unlock(&m);
}

void return_forks(int i)
{
    pthread_mutex_lock(&m);
    // order: give the forks back first,
    // then test the neighbours
    state[i] = THINKING;
    // 4 wake: each neighbour may eat now
    test(LEFT(i));
    test(RIGHT(i));
    pthread_mutex_unlock(&m);
}
```

- **No deadlock**: a philosopher takes both forks or none, so nobody holds one fork and waits for the other.
- `test` is called **with the lock held**: it has no lock call of its own.

## 3. The Banker's Safety Check

| Table | Holds |
|---|---|
| `max[i][j]` | the most thread `i` may hold of resource type `j` |
| `alloc[i][j]` | what thread `i` holds now |
| Need | `max[i][j] - alloc[i][j]`, computed where it is used |
| `work[j]` | free units of type `j`<br>it starts as Available |

- ==**Safe**==: all threads can finish **one after the other**, each one with its whole Need.

**Spine**: N rounds → every thread not finished → its Need fits in `work`? → it finishes: `work` gets what it holds → all finished?

```c
// 5 threads, 3 resource types
#define N 5
#define M 3

int can_finish(int max[M], int alloc[M],
               int work[M])
{
    // Need fits in work, for every type
    for (int j = 0; j < M; j++)
        if (max[j] - alloc[j] > work[j])
            return 0;
    return 1;
}

int is_safe(int max[N][M], int alloc[N][M],
            int work[M])
{
    // nobody finished yet
    int finished[N] = {0};
    int count = 0;

    // 1 N rounds: a thread that did not fit
    // may fit after another one finished
    for (int round = 0; round < N; round++) {
        // 2 every thread not finished
        for (int i = 0; i < N; i++) {
            if (finished[i])
                continue;
            // 3 its Need does not fit: later
            if (!can_finish(max[i], alloc[i], work))
                continue;
            // 4 it finishes: it gives back
            // all it holds
            for (int j = 0; j < M; j++)
                work[j] += alloc[i][j];
            // not twice: skip it from now on
            finished[i] = 1;
            count++;
        }
    }
    // 5 safe: every thread finished
    return count == N;
}
```

- `max[i]` is **row `i`**: `can_finish` gets a pointer to its `M` ints.
- A finished thread gives back **`alloc`**, not `max`: what it holds, not what it may ask.
- When all N finish, the order in which they finished is a **safe order**.

Available = 3 3 2.

| Thread | Max | Allocation | Need |
|---|---|---|---|
| T0 | 7 5 3 | 0 1 0 | 7 4 3 |
| T1 | 3 2 2 | 2 0 0 | 1 2 2 |
| T2 | 9 0 2 | 3 0 2 | 6 0 0 |
| T3 | 2 2 2 | 2 1 1 | 0 1 1 |
| T4 | 4 3 3 | 0 0 2 | 4 3 1 |

| Round | `work` at its start | Finishes → `work` |
|---|---|---|
| 1 | 3 3 2 | T1 → 5 3 2<br>T3 → 7 4 3<br>T4 → 7 4 5 |
| 2 | 7 4 5 | T0 → 7 5 5<br>T2 → 10 5 7 |
| 3 to 5 | 10 5 7 | nobody is left: `count` is 5 → **safe** |
