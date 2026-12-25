# Lec 9: Synchronization — Semaphores and Monitors

## Exam Facts

- **Monitor** = a **lock** + zero or more **condition variables (CVs)**
  - lock → mutual exclusion
  - CVs → scheduling constraints

| CV operation | Effect |
|---|---|
| `Wait(&lock)` | atomically release the lock and sleep<br>re-acquire it before returning |
| `Signal()` | wake **one** waiter, if any |
| `Broadcast()` | wake **all** waiters |

- **Must hold the lock** for every CV operation.
- A CV has **no value**: a `Signal()` with no waiter is lost → wait on **state variables**.
- **Writing monitor code**: 4 decisions fill one template.
  1. **Waits while**: for each kind of thread, the problem's rule as a condition on shared state
  2. **State**: the variables in 1, plus waiting counts if 4 needs them, all guarded by one lock
  3. **CVs**: one per kind of waiter
  4. **Wake**: after **every** state change, each kind whose condition may now be false:
     - `Signal()` if one can go
     - `Broadcast()` if several can

```c
Enter() {
    acquire(&lock);
    while (WAITS_WHILE) {              // 1, while: Mesa
        waiting++;
        cond_wait(&cv, &lock);         // 3: this kind's CV
        waiting--;
    }
    claim;                             // 2: e.g. AR++
    release(&lock);
}                                      // the work runs without the lock

Exit() {
    acquire(&lock);
    give back;                         // 2: e.g. AR--
    wake;                              // 4
    release(&lock);
}
```

| Problem | Waits while | Wake |
|---|---|---|
| Bounded buffer | producer: full<br>consumer: empty | producer → signal `is_not_empty`<br>consumer → signal `is_not_full` |
| Barrier, reusable | my round not over: `gen == generation` | last arrival: `count = 0`, `generation++` → **broadcast** |
| Semaphore from a monitor | `P()`: `value == 0` | `V()`: `value++` → signal |
| Readers/writers, lecture | reader: `AW + WW > 0`<br>writer: `AW + AR > 0` | last reader out, `WW > 0` → **signal** one writer<br>writer out: `WW > 0` → **signal** one writer, else `WR > 0` → **broadcast** readers |
| Reader priority, Project 1 Part 1 | reader: a writer active<br>writer: a writer active or `readers > 0` | last reader out, writers waiting → post `wlock`<br>writer out: readers waiting → **broadcast**, else writers waiting → post `wlock` |
| Batch, Project 1 Part 3 | reader: `AW > 0`, or `WW > 0` in the writer phase<br>writer: `AR + AW > 0`, or `WR > 0` in the reader phase | last reader out: `WW > 0` → **signal** one writer, else **broadcast** readers<br>writer out: `WR > 0` and ($K$ writers in a row or `WW == 0`) → reader phase, **broadcast** readers, else **signal** one writer |
| Arrival order, `access_db` | newcomer: `num_stalled + num_on_deck > 0`, with `if`<br>on deck: `num_accessing > 0` and a write involved | in → signal `stall_queue`: the next request steps up<br>out → signal `on_deck_queue` |
| Dining philosophers | philosopher `i`: a neighbour eats | after eating → `test` both neighbours |

| | Hoare | Mesa |
|---|---|---|
| Signaler | gives **lock and CPU** to the waiter | **keeps** them |
| Waiter | runs **immediately** | ready queue, no priority |
| Condition on wakeup | still true | **may be false again** |
| Check it with | `if` | **`while`** |

- **Most OSes use Mesa**, pthreads too.
- `while` around a wait is **not busy waiting**: each iteration sleeps.
- After **any** wait, re-check the **whole** condition.
- Different conditions on one CV → **`Broadcast()`**.

- **Writer priority** (lecture's code) → readers can starve.
- **Reader priority** (only an active writer blocks readers) → writers can starve.
- **Batch**: at most $K$ writers in a row, then a batch of readers → neither starves.

| Question | Method |
|---|---|
| Output, Mesa vs. Hoare | Mesa: the signaler runs to its `release`, then the waiter<br>Hoare: the waiter runs at the signal, then the signaler |
| Request order, lecture's code | readers before the first writer run together<br>then every writer, one at a time<br>then all later readers together |
| Fill a monitor skeleton | `while` blank: the waits-while condition<br>after the loop: claim, then wake whoever may go next<br>exit: give back, then wake |

- **Release locks** on **every path** out of a critical section.
  - exceptions: catch, release, re-throw
  - better, tied to scope: C++ `std::lock_guard`, Python `with`, Java `synchronized`

## 1. Monitors

- Semaphores are **dual purpose**: mutual exclusion and scheduling constraints.

  → hard to prove correct: flipping the P's in the bounded buffer gives deadlock

- ==**Monitor**==: a **lock** and zero or more **condition variables**, managing access to shared data.
  - **lock**: **mutual exclusion**, acquired before accessing shared data, released after
  - **condition variables**: **scheduling constraints**
- A **paradigm** for concurrent programming:
  - some languages, like Java, provide monitors natively
  - others use actual lock and CV objects (C: pthreads)

### 1.1 Condition Variables

- ==**Condition variable (CV)**==: a **queue of threads** waiting for a condition **inside a critical section**.
- Key idea: go to sleep inside the critical section by **atomically releasing the lock**.
- Operations:
  - **`Wait(&lock)`**: atomically release the lock and go to sleep. Re-acquire it when returning.
  - **`Signal()`**: wake up **one** waiter, if any exists.
  - **`Broadcast()`**: wake up **all** waiters.
- Rule: **must hold the lock** when doing CV operations.

| | Semaphore | CV |
|---|:-:|:-:|
| Can wait inside a critical section | ❌ | ✅ |
| A wake-up with no waiter is remembered | ✅ | ❌ |
| Wait always sleeps | ❌ | ✅ |
| Needs state variables to decide whether to wait | ❌ | ✅ |

> [!NOTE]
>
> **Q. `int pthread_cond_wait(pthread_cond_t *cond, pthread_mutex_t *mutex);` Why a mutex will be passed into this function?** *(CSCI3150 tutorial)*
>
> Waiting must give the mutex up and take it back:
>
> 1. put the thread on `cond`'s queue
> 2. atomically release `mutex` and sleep
> 3. re-acquire `mutex` before returning
>
> - asleep with the mutex → no thread can signal → deadlock
> - atomic → a signal after the release finds the thread asleep → no missed wakeup

> [!NOTE]
>
> **Q. True or false:** *(Berkeley CS162 Fa26 MT1, Fa20 MT1, Sp24 MT1, UT Austin CS395T F10)*
>
> **With a monitor, a thread must release the lock itself before it sleeps on a CV.** ❌: `cond_wait` releases it.
>
> **After waking, a thread must re-acquire the lock itself.** ❌: `cond_wait` re-acquires it.
>
> **Sleeping inside a critical section needs special HW to avoid deadlock.** ❌: a sleeping thread holds no lock.
>
> **A thread returns from `cond_wait` although no thread called `cond_signal` or `cond_broadcast`: the implementation has a bug.** ❌: spurious wakeups are allowed.

> [!NOTE]
>
> **Q. Which statement is wrong?**
>
> **A. `join()` makes the caller run in parallel with the given thread.**
>
> B. `signal()` on a CV tries to wake at least one waiting thread.
>
> C. `wait()` must be called holding the lock; it atomically releases the lock and suspends the thread until it is signaled.
>
> D. A thread that tries to acquire a mutex held by another thread sleeps until the mutex is free. *(CSCI3150 F24 lab quiz)*
>
> A ❌: `join()` **blocks** the caller until the given thread ends.

### 1.2 Infinite Synchronized Buffer

- Unbounded queue → producers never wait → one CV, for consumers.

```c
lock buf_lock;                           // initially unlocked
condition buf_CV;                        // initially empty
queue queue;

Producer(item) {
    acquire(&buf_lock);
    enqueue(&queue, item);
    cond_signal(&buf_CV);                // signal any waiters
    release(&buf_lock);
}

Consumer() {
    acquire(&buf_lock);
    while (is_empty(&queue)) {
        cond_wait(&buf_CV, &buf_lock);   // if empty, sleep
    }
    item = dequeue(&queue);
    release(&buf_lock);
    return item;
}
```

### 1.3 Mesa vs. Hoare Monitors

- ==**Hoare-style**==:
  - the signaler gives up **lock and CPU** to the waiter
  - the waiter **runs immediately**: the condition is still correct
  - the waiter gives them back when it exits the critical section or waits again
- ==**Mesa-style**==:
  - the signaler **keeps lock and CPU**
  - the waiter goes on the **ready queue**, with no special priority
  - by the time it runs, the condition may be **false again** → re-check with **`while`**
- `while` is correct under both styles, `if` only under Hoare.
- **Most OSes use Mesa**, pthreads too.
- pthreads adds ==**spurious wakeups**==: `pthread_cond_wait` may return without any signal.

> [!NOTE]
>
> **Q. T1 calls `proc1`, then T2 calls `proc2`, on one `lock` and one `cv`. What is the output under Mesa, and under Hoare?** *(Waterloo CS350 F10)*
>
> ```c
>     proc1() {                        proc2() {
>         acquire(&lock);                  acquire(&lock);
>         printf("A ");                    printf("C ");
>         cond_wait(&cv, &lock);           cond_signal(&cv);
>         printf("B ");                    printf("D ");
>         release(&lock);                  release(&lock);
>     }                                }
> ```
>
> Each row is the state before its last column.
>
> Mesa:
>
> | CPU | `lock` | `cv` queue | Ready | Output | Next |
> |:-:|:-:|:-:|:-:|---|---|
> | **T1** | free | | **T2** | | `cond_wait` → sleeps, releases `lock` |
> | **T2** | free | **T1** | | `A` | `cond_signal`, Mesa: signaler keeps `lock` and CPU |
> | **T2** | **T2** | | **T1** | `A C` | **T2** done |
> | **T1** | free | | | `A C D` | re-acquires `lock`<br>**T1** done |
> | none | free | | | `A C D B` | |
>
> Hoare:
>
> | CPU | `lock` | `cv` queue | Ready | Output | Next |
> |:-:|:-:|:-:|:-:|---|---|
> | **T1** | free | | **T2** | | `cond_wait` → sleeps, releases `lock` |
> | **T2** | free | **T1** | | `A` | `cond_signal`, Hoare: signaler gives `lock` and CPU to the waiter |
> | **T1** | **T1** | | **T2** | `A C` | `release`: waiter gives them back |
> | **T2** | **T2** | | **T1** | `A C B` | **T2** done |
> | **T1** | free | | | `A C B D` | **T1** done |
>
> - **Mesa** → `A C D B`: T2 keeps the lock until `release`
> - **Hoare** → `A C B D`: the signal hands the lock and CPU to T1

> [!NOTE]
>
> **Q. Why didn't we do this?** *(slide question, Berkeley CS162 Fa23 MT1, Sp26 MT1, Sp25 MT1)*
>
> ```c
>     if (is_empty(&queue)) {
>         cond_wait(&buf_CV, &buf_lock);   // if empty, sleep
>     }
>     item = dequeue(&queue);              // get next item
> ```
>
> **Again, why the while loop? Is this busy waiting?**
>
> **Why `while`**: it depends on the type of scheduling.
>
> - Hoare: `if` is enough
> - Mesa: a woken thread only goes on the ready queue
>
> Another thread can "sneak in" first, here consumer C2:
>
> 1. C1: queue empty → `cond_wait`
> 2. Producer: enqueue, signal → C1 ready
> 3. C2: gets the lock first, dequeues → queue empty
> 4. C1 re-acquires the lock:
>    - `if`: dequeue on an empty queue ❌
>    - `while`: still empty → waits again ✅
>
> **Busy waiting**: ❌ each iteration sleeps in `cond_wait`.

> [!NOTE]
>
> **Q. Which of the following are true about condition variables? (choose all that apply)**
>
> **A. `cond_wait()` can only be used when holding the lock associated with the condition variable.**
>
> B. In practice, Hoare semantics are used more often than Mesa semantics.
>
> C. Mesa semantics will lead to busy waiting in `cond_wait()`.
>
> **D. Each condition variable has its own wait queue for sleeping threads.**
>
> E. All of the above. *(Berkeley CS162 Sp24 MT1, Sp26 MT1)*
>
> - A ✅: the monitor rule: hold the lock for every CV operation
> - B ❌: most OSes use Mesa, easier to implement: a signal just moves a waiter to the ready queue
> - C ❌: each pass of the `while` loop sleeps in `cond_wait`
> - D ✅: a CV is a queue of waiting threads
> - E ❌: B and C are false

### 1.4 Bounded Buffer with a Monitor

```c
lock buf_lock = <initially unlocked>
condition is_not_empty = <initially empty>     // consumers wait here
condition is_not_full = <initially empty>      // producers wait here

Producer(item) {
    acquire(&buf_lock);
    while (buffer full) { cond_wait(&is_not_full, &buf_lock); }
    enqueue(item);
    cond_signal(&is_not_empty);
    release(&buf_lock);
}

Consumer() {
    acquire(&buf_lock);
    while (buffer empty) { cond_wait(&is_not_empty, &buf_lock); }
    item = dequeue();
    cond_signal(&is_not_full);
    release(&buf_lock);
    return item;
}
```

- One CV per scheduling constraint.
- `cond_wait` releases `buf_lock` → waiting inside the critical section can't deadlock.

> [!NOTE]
>
> **Q. Several producers and consumers share a bounded buffer and one CV, `cv`:** *(Toronto ECE344 2014, CSCI3150 Sp23 midterm)*
>
> ```c
>     Producer(item) {                  Consumer() {
>         acquire(&lock);                   acquire(&lock);
>         while (buffer full) {             while (buffer empty) {
>             cond_wait(&cv, &lock);            cond_wait(&cv, &lock);
>         }                                 }
>         enqueue(item);                    item = dequeue();
>         cond_broadcast(&cv);              cond_broadcast(&cv);
>         release(&lock);                   release(&lock);
>     }                                     return item;
>                                       }
> ```
>
> **(a) Is this correct?**
>
> ✅, but wasteful: every thread wakes and re-checks.
>
> **(b) Every `cond_broadcast` becomes `cond_signal`. Is it still correct?**
>
> ❌: a signal can wake a thread of the same side.
>
> 1-item buffer, producer P and consumers C1, C2 each in a loop, FIFO queue. Each row is the state before its last column, the queue head first.
>
> | CPU | Items<br>max 1 | `cv` queue | Next |
> |:-:|:-:|:-:|---|
> | **C1**<br>**C2** | 0 | | each: empty → waits |
> | **P** | 0 | **C1**<br>**C2** | enqueues, signals → head ready<br>next loop: full → waits |
> | **C1** | 1 | **C2**<br>**P** | wakes, not empty → dequeues, signals → head ready<br>next loop: empty → waits |
> | **C2** | 0 | **P**<br>**C1** | wakes, empty → waits |
> | none | 0 | **P**<br>**C1**<br>**C2** | |
>
> All three sleep, although P could proceed.

### 1.5 The Mesa Monitor Pattern

- Monitors represent the **synchronization logic** of the program:
  - **wait if necessary**
  - **signal when something changes**, to let waiting threads proceed

```c
lock                          ┐
while (need to wait) {        │ check and/or update state variables
    condvar.wait();           │ wait if necessary
}                             │
unlock                        ┘

do something so no need to wait

lock                          ┐
condvar.signal();             │ check and/or update state variables
unlock                        ┘
```

- The 4 decisions behind every monitor answer:
  1. **waits while** → the `while` condition, re-checked after every wakeup
  2. **state**: what 1 reads; waiting counts let the waker choose whom to wake, since a CV can't be asked who waits
  3. **one CV per kind** → a signal always wakes a thread of the kind whose condition changed
  4. **wake**: a CV remembers nothing → a change with no signal leaves a waiter asleep forever
     - `Signal()`: only one can use the change (one free slot, one writer)
     - `Broadcast()`: several can (all readers, a barrier), or kinds share a CV
- After **any** wait, re-check the **whole** condition: other threads ran meanwhile.
- `Broadcast()` for `Signal()`: correct, only wasteful.
- `Signal()` for `Broadcast()`: can leave a thread asleep forever.

> [!NOTE]
>
> **Q. Sellers and buyers of a stock meet in a monitor. A seller queues a sell request, then waits on the CV `sellwait` until its request's `waiting_sell` is 0. A buyer takes shares from the requests in order and broadcasts on `sellwait` when it empties one.**
>
> **Suppose that many sellers show up all at once, before buyers arrive. Then, suppose buyers arrive one at a time. Although still correct, the above solution will incur a lot of scheduler overhead. Explain the problem in three sentences or less and how you would fix it.** *(Berkeley CS162 Sp24 MT1)*
>
> - **Problem**: each emptied request **broadcasts** → **all** sellers wake, all but one find shares left and sleep again
>   - broadcast, not signal: a signal may wake the wrong seller
> - **Fix**: a **CV in each sell request** → the buyer signals only the seller whose request it emptied

> [!NOTE]
>
> **Q. In a barrier synchronization scenario, multiple threads must wait at a specific point until all threads reach that point.**
>
> **Only when all threads have reached the barrier can they all proceed.** *(CSCI3150 tutorial)*
>
> Each thread increments `count`, the last one **broadcasts**:
>
> ```c
>     pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
>     pthread_cond_t cond_barrier = PTHREAD_COND_INITIALIZER;
>     int count = 0;                                      // threads that have arrived
>
>     void *thread_func(void *arg) {                      // run by NUM_THREADS = 5 threads
>         int id = *(int *)arg;
>         printf("Thread %d reached the barrier.\n", id);
>         pthread_mutex_lock(&mutex);
>         count++;
>         if (count == NUM_THREADS)
>             pthread_cond_broadcast(&cond_barrier);      // the last one wakes everyone
>         while (count < NUM_THREADS)
>             pthread_cond_wait(&cond_barrier, &mutex);   // re-check after every wakeup
>         pthread_mutex_unlock(&mutex);
>         printf("Thread %d passed the barrier.\n", id);
>         return NULL;
>     }
> ```
>
> ```bash
> $ ./barrier
> Thread 0 reached the barrier.
> Thread 1 reached the barrier.
> Thread 2 reached the barrier.
> Thread 3 reached the barrier.
> Thread 4 reached the barrier.
> Thread 4 passed the barrier.
> Thread 3 passed the barrier.
> Thread 2 passed the barrier.
> Thread 1 passed the barrier.
> Thread 0 passed the barrier.
> ```
>
> - every `reached` line comes before any `passed` line, in every run
> - `cond_signal` instead → wakes one waiter, the other 3 sleep forever
> - `while`, not the tutorial's `if`: a spurious wakeup would let a thread pass early
>
> **Used in a loop**, the usual case, this barrier fails:
>
> - `count` is never reset → from round 2 on, `count ≥ NUM_THREADS` and nobody waits
> - resetting `count` alone breaks the `while`: woken waiters see `count = 0` and sleep again → deadlock
>
> → the same template, waiting for the **round** to end instead of on the count:
>
> ```c
>     int count = 0, generation = 0;                      // arrived this round, rounds done
>
>     void barrier_wait(void) {
>         pthread_mutex_lock(&mutex);
>         int gen = generation;                           // the round I arrived in
>         count++;                                        // change the state: I arrived
>         if (count == NUM_THREADS) {                     // wake: my arrival ends the round
>             count = 0;                                  // the next round starts empty
>             generation++;
>             pthread_cond_broadcast(&cond_barrier);      // all can go → broadcast
>         }
>         while (gen == generation)                       // waits while: my round not over
>             pthread_cond_wait(&cond_barrier, &mutex);
>         pthread_mutex_unlock(&mutex);
>     }
> ```

> [!NOTE]
>
> **Q. Imagine you run a restaurant specializing in shawarma, a popular street food across the Arab world.**
>
> **You have four workers: a meat supplier, a bread supplier, and two producers who make the shawarma.**
>
> - **The meat supplier only delivers meat when the rotisserie is completely empty, after which the meat volume reaches its maximum capacity.**
> - **The bread supplier continuously provides bread one by one until a specified limit is reached.**
> - **Each producer requires one portion of meat and two pieces of bread to make a shawarma.**
>
> **You are required to fill in the TODOs [1] - [6] in the following simulating code using the Options (A - J) provided below.**
>
> **Each option can be used once, multiple times, or not at all. Write down the Letters (A - J) as your answer.**
>
> **Hint -- condition variable related POSIX APIs that may be used:**
>
> - **`int pthread_cond_wait(pthread_cond_t *cv, pthread_mutex_t *mutex);` -- fall asleep;**
> - **`int pthread_cond_signal(pthread_cond_t *cv);` -- wake up other thread(s).** *(CSCI3150 Sp26 midterm)*
>
> ```c
>     #define MAX_MEAT 5
>     #define MAX_BREAD 10
>
>     pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
>     pthread_cond_t cond_meat = PTHREAD_COND_INITIALIZER;
>     pthread_cond_t cond_bread = PTHREAD_COND_INITIALIZER;
>
>     int meat = 0;
>     int bread = 0;
>     int shawarma = 0;
>
>     void* meat_supplier(void* arg) {
>         while (1) {
>             pthread_mutex_lock(&mutex);
>             if (/*TODO 1*/) {
>                 meat = MAX_MEAT;
>                 printf("Meat supplier refilled the meat.\n");
>                 /*TODO 2*/
>             }
>             pthread_mutex_unlock(&mutex);
>         }
>         return NULL;
>     }
>
>     void* bread_supplier(void* arg) {
>         while (1) {
>             pthread_mutex_lock(&mutex);
>             if (/*TODO 3*/) {
>                 bread++;
>                 printf("Bread supplier added a bread. Total bread: %d\n", bread);
>                 /*TODO 4*/
>             }
>             pthread_mutex_unlock(&mutex);
>         }
>         return NULL;
>     }
>
>     void* producer(void* arg) {
>         while (1) {
>             pthread_mutex_lock(&mutex);
>             while (meat < 1) {
>                 /*TODO 5*/
>             }
>             while (bread < 2) {
>                 /*TODO 6*/
>             }
>             // Produce one shawarma
>             meat--;
>             bread -= 2;
>             printf("Producer made a shawarma.\n");
>             shawarma++;
>             pthread_mutex_unlock(&mutex);
>         }
>         return NULL;
>     }
> ```
>
> | TODO | Option | Code |
> |:-:|:-:|---|
> | 1 | A | `meat == 0` |
> | 2 | E | `pthread_cond_signal(&cond_meat);` |
> | 3 | D | `bread < MAX_BREAD` |
> | 4 | F | `pthread_cond_signal(&cond_bread);` |
> | 5 | G | `pthread_cond_wait(&cond_meat, &mutex);` |
> | 6 | H | `pthread_cond_wait(&cond_bread, &mutex);` |
>
> **The skeleton itself is wrong**: after waiting for bread, a producer doesn't re-check `meat`. Each row is the state before its last column:
>
> | `meat` | `bread` | Asleep on `cond_bread` | Next |
> |:-:|:-:|---|---|
> | 1 | 0 | **P1**<br>**P2** | the bread supplier adds 2 |
> | 1 | 2 | | **P1** makes one |
> | 0 | 0 | **P2** | the bread supplier adds 2 before the meat supplier runs |
> | 0 | 2 | | **P2** wakes, `bread` $\ge 2$ → makes one with no meat |
> | $-1$ | 0 | | refill only at `meat == 0` → both producers wait on `cond_meat` forever |
>
> 5 real runs: `meat` hit $-1$ after 6 to 486 shawarmas, then the output stopped at `Total bread: 10`.
>
> Fix, the TAs' `q3.c`: `while (meat < 1 || bread < 2)` around both loops → after any wait, re-check the **whole** condition.

> [!NOTE]
>
> **Q. Monitors and semaphores can each be built from the other, under Mesa scheduling.** *(Berkeley CS162 Sp19 MT1, Sp24 MT2, Fa26 MT1)*
>
> **(a) Build a semaphore from a lock and a CV.**
>
> ```c
>     P(sem_t *s) {
>         acquire(&s->lock);
>         while (s->value == 0) {
>             cond_wait(&s->cv, &s->lock);
>         }
>         s->value--;
>         release(&s->lock);
>     }
>
>     V(sem_t *s) {
>         acquire(&s->lock);
>         s->value++;
>         cond_signal(&s->cv);
>         release(&s->lock);
>     }
> ```
>
> **(b) Build a lock from a semaphore.**
>
> A semaphore at 1: `acquire` is `P()`, `release` is `V()`.
>
> **(c) Build a CV from a semaphore and that lock, with no lists, queues or arrays.**
>
> ```c
>     // called holding the lock, s starts at 0, n = threads waiting
>     cond_wait(cond_t *cv, lock_t *lock) {
>         cv->n++;
>         release(lock);
>         P(&cv->s);                // a V() after the release is remembered
>         acquire(lock);
>     }
>
>     cond_signal(cond_t *cv) {
>         if (cv->n > 0) {          // no waiter → no V(): the signal is lost
>             cv->n--;
>             V(&cv->s);
>         }
>     }
> ```
>
> `cond_broadcast`: the same with `while` in place of `if`.

> [!NOTE]
>
> **Q. Five philosophers sit around a table with five forks. Each philosopher needs two forks to eat but only one is available on either side.**
>
> **The challenge is to avoid deadlock and ensure all philosophers eventually eat.**
>
> **Implement `test(i)`, `pickup_forks(i)` and `return_forks(i)`: one lock, `state[i]` (`THINKING`, `HUNGRY`, `EATING`) and one CV per philosopher.** *(CSCI3150 tutorial)*
>
> ```c
>     test(i) {                              // called holding the lock
>         if (state[i] == HUNGRY &&
>             state[LEFT(i)] != EATING && state[RIGHT(i)] != EATING) {
>             state[i] = EATING;             // takes both forks in one step
>             cond_signal(&cv[i]);
>         }
>     }
>
>     pickup_forks(i) {
>         acquire(&lock);
>         state[i] = HUNGRY;
>         test(i);
>         while (state[i] != EATING) {
>             cond_wait(&cv[i], &lock);
>         }
>         release(&lock);
>     }
>
>     return_forks(i) {
>         acquire(&lock);
>         state[i] = THINKING;
>         test(LEFT(i));                     // these forks may let a neighbour eat
>         test(RIGHT(i));
>         release(&lock);
>     }
> ```
>
> - both forks in one step → no **hold and wait** → no deadlock
> - a philosopher can still **starve**: its two neighbours keep taking turns

## 2. Readers/Writers Problem

- A shared database, two classes of users:
  - ==**readers**==: never modify the database
  - ==**writers**==: read and modify the database
- Like to have **many readers at the same time**, but **only one writer at a time**.

> [!NOTE]
>
> **Q. Is using a single lock on the whole database sufficient?** *(slide question)*
>
> ❌: correct, but it admits only one reader at a time.

### 2.1 Constraints and State

- Correctness constraints:
  1. readers can access the database when **no writers**
  2. writers can access the database when **no readers or writers**
  3. only **one thread** manipulates state variables at a time
- Basic structure: wait, access the database, check out.
  - `Reader()` check-out wakes up a waiting writer
  - `Writer()` check-out wakes up waiting readers or a writer
- State variables, protected by `lock`, initially 0:

| | Active | Waiting |
|---|:-:|:-:|
| Readers | `AR` | `WR` |
| Writers | `AW` | `WW` |

- CVs: `ok_to_read`, `ok_to_write`.

### 2.2 Reader and Writer Code

```c
Reader() {
    acquire(&lock);                     // check in
    while ((AW + WW) > 0) {             // is it safe to read?
        WR++;
        cond_wait(&ok_to_read, &lock);
        WR--;
    }
    AR++;
    release(&lock);

    access_database(read_only);         // no lock held

    acquire(&lock);                     // check out
    AR--;
    if (AR == 0 && WW > 0)              // no other active readers
        cond_signal(&ok_to_write);      // wake up one writer
    release(&lock);
}

Writer() {
    acquire(&lock);                     // check in
    while ((AW + AR) > 0) {             // is it safe to write?
        WW++;
        cond_wait(&ok_to_write, &lock);
        WW--;
    }
    AW++;
    release(&lock);

    access_database(read_write);        // no lock held

    acquire(&lock);                     // check out
    AW--;
    if (WW > 0)                         // priority to writers
        cond_signal(&ok_to_write);      // wake up one writer
    else if (WR > 0)
        cond_broadcast(&ok_to_read);    // wake up all readers
    release(&lock);
}
```

- Readers wait behind **waiting** writers too → ==**writer priority**==.
- Writers wait only for **active** threads.
- Writer exit:
  - a waiting writer first: **signal**, only one can write
  - else **broadcast**: all waiting readers can read together

> [!NOTE]
>
> **Q. Why release the mutex before reading?** *(Project 1 tutorial)*
>
> So that readers read **together**:
>
> - the mutex guards only the state variables
> - `AR > 0` keeps writers out
> - holding the mutex would admit one reader at a time

### 2.3 Trace: R1, R2, W1, R3

> [!NOTE]
>
> **Q. Use an example to simulate the solution.**
>
> **Consider the following sequence of operators: R1, R2, W1, R3. Initially: `AR = 0`, `WR = 0`, `AW = 0`, `WW = 0`.** *(slide exercise)*
>
> Readers take a while: R1 and R2 still read when W1 and R3 arrive.
>
> Each row is the state before its last column: who, then how many, each queue head first.
>
> | `AR` | `WR`<br>on `ok_to_read` | `AW` | `WW`<br>on `ok_to_write` | Next |
> |---|---|---|---|---|
> | 0 | 0 | 0 | 0 | **R1**, **R2** arrive, `AW + WW = 0` → read |
> | **R1**–**R2** 2 | 0 | 0 | 0 | **W1** arrives, `AW + AR > 0` → sleeps |
> | **R1**–**R2** 2 | 0 | 0 | **W1** 1 | **R3** arrives, `AW + WW > 0` → sleeps |
> | **R1**–**R2** 2 | **R3** 1 | 0 | **W1** 1 | **R2** finishes, `AR > 0` → no signal |
> | **R1** 1 | **R3** 1 | 0 | **W1** 1 | **R1** finishes, `AR = 0`, `WW > 0` → signals `ok_to_write` |
> | 0 | **R3** 1 | 0 | **W1** 1 | **W1** wakes, `AW + AR = 0` → writes |
> | 0 | **R3** 1 | **W1** 1 | 0 | **W1** finishes, `WW = 0`, `WR > 0` → broadcasts `ok_to_read` |
> | 0 | **R3** 1 | 0 | 0 | **R3** wakes, `AW + WW = 0` → reads |
> | **R3** 1 | 0 | 0 | 0 | **R3** finishes, `WW = 0` → no signal |
> | 0 | 0 | 0 | 0 | |

> [!NOTE]
>
> **Q. With the lecture's code and FIFO CV queues, these requests all arrive while R1 and R2 are still reading:**
>
> **R1 R2 R3 W1 W2 R4 W3 R5 R6 W4 R7 W5 W6 R8 R9 R10 W7**
>
> **In what order are they processed? Put requests that run together in braces.** *(Berkeley CS162 Sp26 MT1, Sp22 MT1, Sp20 MT1)*
>
> Each row is the state before its last column: who, then how many, each queue head first.
>
> | `AR` | `WR`<br>on `ok_to_read` | `AW` | `WW`<br>on `ok_to_write` | Next |
> |---|---|---|---|---|
> | 0 | 0 | 0 | 0 | **R1**–**R3** arrive, `AW + WW = 0` → read |
> | **R1**–**R3** 3 | 0 | 0 | 0 | **W1** arrives, `AW + AR > 0` → sleeps |
> | **R1**–**R3** 3 | 0 | 0 | **W1** 1 | **W2**–**W7** arrive, `AW + AR > 0` → sleep<br>**R4**–**R10** arrive, `AW + WW > 0` → sleep |
> | **R1**–**R3** 3 | **R4**–**R10** 7 | 0 | **W1**–**W7** 7 | **R1**–**R3** finish, `AR = 0`, `WW > 0` → signals the head |
> | 0 | **R4**–**R10** 7 | **W1** 1 | **W2**–**W7** 6 | **W1**–**W6** exit in turn, `WW > 0` → each signals the head |
> | 0 | **R4**–**R10** 7 | **W7** 1 | 0 | **W7** exits, `WW = 0`, `WR > 0` → broadcasts |
> | **R4**–**R10** 7 | 0 | 0 | 0 | **R4**–**R10** finish, `WW = 0` → no signal |
>
> `{R1 R2 R3} W1 W2 W3 W4 W5 W6 W7 {R4 R5 R6 R7 R8 R9 R10}`

### 2.4 Starvation and Variations

> [!NOTE]
>
> **Q. Can readers starve? Consider `Reader()` entry code:** *(slide question)*
>
> ```c
>     while ((AW + WW) > 0) {             // is it safe to read?
>         WR++;                           // no: writers exist
>         cond_wait(&ok_to_read, &lock);  // sleep on cond var
>         WR--;                           // no longer waiting
>     }
>     AR++;
> ```
>
> ✅: a steady stream of writers keeps `WW > 0`.
>
> **What if we erase the condition check in Reader exit?**
>
> ```c
>     AR--;                               // no longer active
>     if (AR == 0 && WW > 0)              // ← erased
>         cond_signal(&ok_to_write);      // wake up one writer
> ```
>
> Still correct, but wasteful: a woken writer re-checks and sleeps again.
>
> **Further, what if we turn the `signal()` into `broadcast()`?**
>
> ```c
>     AR--;                               // no longer active
>     cond_broadcast(&ok_to_write);       // wake up sleepers
> ```
>
> Still correct, even more wasteful: every writer wakes, the rest sleep again.
>
> **Finally, what if we use only one condition variable (call it `ok_continue`) instead of two separate ones? Both readers and writers sleep on this variable.**
>
> **Must use `broadcast()` instead of `signal()`**: a signal may wake a thread that can't proceed.
>
> W0 writes, R1 and W1 wait: W0's signal wakes R1, R1 sleeps again, W1 sleeps forever.

### 2.5 Reader Priority and Batch Fairness

- **Writer priority** (the lecture's code) → readers can **starve**.
- ==**Reader priority**==: a reader waits only for an active writer → writers can **starve**.
- ==**Batch policy**==: at most $K$ writers in a row while readers wait, then a batch of readers.

  → $K$ ↑: more writers in a row, longer reader waits

> [!NOTE]
>
> **Q. Part 1: Implement Reader-Writer Lock (30 points).**
>
> **YOU MUST IMPLEMENT a Reader-Priority Reader-Writer Lock that allows:**
>
> - **multiple readers to access shared data simultaneously;**
> - **only one writer to access shared data at a time;**
> - **readers get priority over writers (as long as no writer is active, readers may enter without being blocked by waiting writers).**
>
> **Readers (attendees) check the shared schedule board; writers (organizers) need exclusive access and must wait for all currently reading attendees to leave before writing.** *(Project 1)*
>
> **1. Complete the `rwlock_t` structure (`sync_utils.h`) with:**
>
> - **`pthread_mutex_t m` (protects shared variables)**
> - **`sem_t wlock` (writer lock semaphore, binary: 0 or 1)**
> - **`int readers` (count of active readers)**, **`int readers_waiting` (count of waiting readers)**, **`int writers_waiting` (count of waiting writers)**
> - **`boolean writer_active` (flag indicating if a writer is active)**
> - **`pthread_cond_t ok_to_read` (condition variable for waiting readers).**
>
> The fields as listed: writers sleep on `wlock`, readers on `ok_to_read`.
>
> **2. Implement (`readers_writers.c`)**
>
> - **`rw_rlock()`: block readers only while a writer is active (reader-priority, not blocked by waiting writers); increment reader count; use proper mutex locking/unlocking.**
> - **`rw_runlock()`: decrement reader count; if this is the last reader AND writers are waiting, signal them.**
>
> ```c
>     void rw_rlock(rwlock_t *rw) {
>       pthread_mutex_lock(&rw->m);
>       while (rw->writer_active) {              // only an ACTIVE writer blocks a reader
>         rw->readers_waiting++;
>         pthread_cond_wait(&rw->ok_to_read, &rw->m);
>         rw->readers_waiting--;
>       }
>       rw->readers++;
>       pthread_mutex_unlock(&rw->m);
>     }
>
>     void rw_runlock(rwlock_t *rw) {
>       pthread_mutex_lock(&rw->m);
>       rw->readers--;
>       if (rw->readers == 0 && rw->writers_waiting > 0)
>         sem_post(&rw->wlock);                  // last reader out: wake one writer
>       pthread_mutex_unlock(&rw->m);
>     }
> ```
>
> - **`rw_wlock()`: increment `writers_waiting`; wait in a loop while `writer_active` is true OR `readers > 0`; when you get access, decrement `writers_waiting` and set `writer_active = true`; use proper mutex locking/unlocking and semaphore signaling.**
> - **`rw_wunlock()`: set `writer_active = false`; if readers are waiting, wake all waiting readers first using the condition variable (reader-priority); otherwise, if writers are waiting, signal one using `sem_post(&wlock)`.**
>
> ```c
>     void rw_wlock(rwlock_t *rw) {
>       pthread_mutex_lock(&rw->m);
>       rw->writers_waiting++;
>       while (rw->writer_active || rw->readers > 0) {
>         pthread_mutex_unlock(&rw->m);          // never sleep holding m
>         sem_wait(&rw->wlock);
>         pthread_mutex_lock(&rw->m);            // woken: re-check
>       }
>       rw->writers_waiting--;
>       rw->writer_active = true;
>       pthread_mutex_unlock(&rw->m);
>     }
>
>     void rw_wunlock(rwlock_t *rw) {
>       pthread_mutex_lock(&rw->m);
>       rw->writer_active = false;
>       if (rw->readers_waiting > 0)
>         pthread_cond_broadcast(&rw->ok_to_read);   // reader priority: all readers first
>       else if (rw->writers_waiting > 0)
>         sem_post(&rw->wlock);                      // else one writer
>       pthread_mutex_unlock(&rw->m);
>     }
> ```
>
> **3. Implement `rw_init()` and `rw_destroy()` (`sync_utils.c`): initialize all mutexes, condition variables, and semaphores; set initial counter values; clean up resources on destroy.**
>
> - `rw_init`: counters 0, `writer_active = false`, `sem_init(&rw->wlock, 0, 0)`, mutex and CV init
> - `rw_destroy`: destroy the CV, the semaphore, the mutex
>
> **R1 is reading; W1 arrives and waits. R2 arrives before R1 leaves. May R2 enter?** *(Project 1 tutorial)*
>
> ✅: no writer is active. Overlapping readers can starve W1.
>
> `sem_wait` runs outside `m`:
>
> - the last reader needs `m` to post
> - `wlock` remembers a post sent before `sem_wait`

> [!NOTE]
>
> **Q. Part 3: Monitor-Style Readers-Writers (Phase-Fair / Batch) (30 points).**
>
> **Solve the Readers-Writers problem using a Monitor style implementation with mutex + condition variables (Mesa semantics), and a phase-fair / batch policy.**
>
> **Under the classic reader-priority policy of Part 1, if attendees continuously read the board, organizers may starve indefinitely, preventing urgent schedule changes from being posted.**
>
> **To address this, we introduce a batching policy balancing both sides: when readers are waiting, allow at most $\boldsymbol{K}$ consecutive writers, then must release a batch of readers.**
>
> **We set $\boldsymbol{K = 2}$ for this project.**
>
> **You must add extra state to track the batch/phase (e.g., consecutive writer count and current phase).**
>
> - **Required fields (`sync_utils.h`): `pthread_mutex_t m`, `pthread_cond_t ok_to_read`, `pthread_cond_t ok_to_write`, `int AR, WR, AW, WW`, `int writer_batch_count`, `int phase`.**
> - **Implement the six `rwm_*` functions (`rwlock_monitor.c`): `rwm_init`, `rwm_destroy`, `rwm_rlock`, `rwm_runlock`, `rwm_wlock`, `rwm_wunlock`. The logic should follow Mesa monitor style with a phase/batch decision in `rwm_wunlock()`.**
>
> - **Correctness rules:**
>   - **no busy-waiting: use `pthread_cond_wait`;**
>   - **always use `while` around waits (spurious wakeups);**
>   - **state changes + signaling must occur while holding the mutex;**
>   - **writer priority with bounded waiting: if writers are waiting, new readers must wait until the batch limit is reached.** *(Project 1)*
>
> ```c
>     // given: RWM_WRITER_BATCH 2, RWM_PHASE_WRITER 0, RWM_PHASE_READER 1
>     void rwm_rlock(rwlock_monitor_t *rw) {
>       pthread_mutex_lock(&rw->m);
>       rw->WR++;
>       while (rw->AW > 0 || (rw->WW > 0 && rw->phase == RWM_PHASE_WRITER))
>         pthread_cond_wait(&rw->ok_to_read, &rw->m);
>       rw->WR--;
>       rw->AR++;
>       rw->writer_batch_count = 0;              // a reader got in: restart the count
>       if (rw->phase == RWM_PHASE_READER && rw->WR == 0)
>         rw->phase = RWM_PHASE_WRITER;          // all are in: close the batch
>       pthread_mutex_unlock(&rw->m);
>     }
>
>     void rwm_runlock(rwlock_monitor_t *rw) {
>       pthread_mutex_lock(&rw->m);
>       rw->AR--;
>       if (rw->AR == 0) {                       // last reader out
>         if (rw->WW > 0)
>           pthread_cond_signal(&rw->ok_to_write);
>         else if (rw->WR > 0)
>           pthread_cond_broadcast(&rw->ok_to_read);
>       }
>       pthread_mutex_unlock(&rw->m);
>     }
>
>     void rwm_wlock(rwlock_monitor_t *rw) {
>       pthread_mutex_lock(&rw->m);
>       rw->WW++;
>       while (rw->AR > 0 || rw->AW > 0 || (rw->phase == RWM_PHASE_READER && rw->WR > 0))
>         pthread_cond_wait(&rw->ok_to_write, &rw->m);
>       rw->WW--;
>       rw->AW++;
>       if (rw->WR > 0)
>         rw->writer_batch_count++;              // one more writer ahead of waiting readers
>       pthread_mutex_unlock(&rw->m);
>     }
>
>     void rwm_wunlock(rwlock_monitor_t *rw) {
>       pthread_mutex_lock(&rw->m);
>       rw->AW--;
>       if (rw->WR > 0 && (rw->writer_batch_count >= RWM_WRITER_BATCH || rw->WW == 0)) {
>         rw->phase = RWM_PHASE_READER;          // readers' turn: release the batch
>         rw->writer_batch_count = 0;
>         pthread_cond_broadcast(&rw->ok_to_read);
>       } else if (rw->WW > 0) {
>         pthread_cond_signal(&rw->ok_to_write); // writer priority
>       }
>       pthread_mutex_unlock(&rw->m);
>     }
> ```
>
> - `rwm_init`: counters 0, `phase = RWM_PHASE_WRITER`, mutex and 2 CVs init
> - `rwm_destroy`: destroy the 2 CVs, the mutex
>
> W0 writes, R1–R3 and W1–W4 wait, `count` = `writer_batch_count`. Each row is the state before its last column: who, then how many, each queue head first.
>
> | `AR` | `WR` | `AW` | `WW` | `count`<br>limit 2 | `phase` | Next |
> |---|---|---|---|:-:|:-:|---|
> | 0 | **R1**–**R3** 3 | **W0** 1 | **W1**–**W4** 4 | 0 | WRITER | **W0** exits, `count < 2`, `WW > 0` → signals the head<br>**W1** enters, `WR > 0` → `count++` |
> | 0 | **R1**–**R3** 3 | **W1** 1 | **W2**–**W4** 3 | 1 | WRITER | **W1** exits, `count < 2`, `WW > 0` → signals the head<br>**W2** enters, `WR > 0` → `count++` |
> | 0 | **R1**–**R3** 3 | **W2** 1 | **W3**–**W4** 2 | 2 | WRITER | **W2** exits, `count = 2`, `WR > 0` → readers' turn, broadcasts |
> | 0 | **R1**–**R3** 3 | 0 | **W3**–**W4** 2 | 0 | READER | **R1**–**R3** wake, `AW = 0`, `phase = READER` → read<br>`WR = 0` → closes the batch |
> | **R1**–**R3** 3 | 0 | 0 | **W3**–**W4** 2 | 0 | WRITER | **R1**–**R3** finish, `AR = 0`, `WW > 0` → signals the head<br>**W3** enters, `WR = 0` → no `count++` |
> | 0 | 0 | **W3** 1 | **W4** 1 | 0 | WRITER | **W3** exits, `WR = 0`, `WW > 0` → signals the head |
> | 0 | 0 | **W4** 1 | 0 | 0 | WRITER | **W4** exits, `WR = 0`, `WW = 0` → no signal |
>
> `W1 W2 {R1 R2 R3} W3 W4`
>
> **Can W3 enter before the readers?** *(Project 1 tutorial)*
>
> ❌: in the reader phase with `WR > 0` it waits, then `AR > 0` keeps it out.

### 2.6 Logical Arrival Order

- ==**Logical arrival order**==: the order threads first acquire the lock.
- Adjacent readers may run together: `R1 R2 W1 R3` → `{R1 R2} W1 R3`.

> [!NOTE]
>
> **Q. A modified version of the Readers-Writers example given in class. It uses two condition variables, one for waiting readers and one for waiting writers:**
>
> ```c
>     Reader() {                                Writer() {
>         acquire(&lock);                           acquire(&lock);
>         while (AW > 0) {                          while ((AW + AR + WR) > 0) {
>             WR++;                                     WW++;
>             cond_wait(&ok_to_read, &lock);            cond_wait(&ok_to_write, &lock);
>             WR--;                                     WW--;
>         }                                         }
>         AR++;                                     AW++;
>         release(&lock);                           release(&lock);
>         access_database(read_only);               access_database(read_write);
>         acquire(&lock);                           acquire(&lock);
>         AR--;                                     AW--;
>         if (AR == 0 && WW > 0)                    if (WR > 0)
>             cond_signal(&ok_to_write);                cond_broadcast(&ok_to_read);
>         release(&lock);                           else if (WW > 0)
>     }                                                 cond_signal(&ok_to_write);
>                                                   release(&lock);
>                                               }
> ```
>
> **Suppose that all of the following requests arrive in very short order (while W1 is still executing):**
>
> **W1 R1 R2 R3 W2 W3 R4 R5 R6 W4 R7** *(Berkeley CS162 Sp24 MT2)*
>
> **(a) In what order would the above code process the above requests? If you have a group of requests that are equivalent (unordered), indicate this clearly by surrounding them with braces `{}`. You can assume that the wait queues for condition variables are FIFO in nature (i.e. `signal()` wakes up the oldest thread on the queue).**
>
> Each row is the state before its last column: who, then how many, each queue head first.
>
> | `AR` | `WR`<br>on `ok_to_read` | `AW` | `WW`<br>on `ok_to_write` | Next |
> |---|---|---|---|---|
> | 0 | 0 | **W1** 1 | 0 | **R1**–**R3** arrive, `AW > 0` → sleep<br>**W2**, **W3** arrive, `AW + AR + WR > 0` → sleep<br>**R4**–**R6**, **W4**, **R7** arrive → sleep |
> | 0 | **R1**–**R7** 7 | **W1** 1 | **W2**–**W4** 3 | **W1** exits, `WR > 0` → broadcasts |
> | **R1**–**R7** 7 | 0 | 0 | **W2**–**W4** 3 | **R1**–**R7** finish, the last one: `AR = 0`, `WW > 0` → signals the head |
> | 0 | 0 | **W2** 1 | **W3**–**W4** 2 | **W2**, **W3** exit in turn, `WR = 0`, `WW > 0` → each signals the head |
> | 0 | 0 | **W4** 1 | 0 | **W4** exits, `WR = 0`, `WW = 0` → no signal |
>
> `W1 {R1 R2 R3 R4 R5 R6 R7} W2 W3 W4`
>
> **(b) Let us define the *logical arrival order* by the order in which threads first acquire the monitor lock. Suppose that we wanted the results of reads and writes to the database to be the same as if they were processed one at a time in their logical arrival order;**
>
> **for example, W1 R1 R2 R3 W2 W3 R4 R5 R6 W4 would be processed as W1{R1 R2 R3} W2 W3 {R4 R5 R6} W4 regardless of the speed with which these requests arrive. Explain why the above algorithm does not satisfy this constraint.**
>
> It gives **reads priority** over writes:
>
> - a writer sleeps while any access runs or **any reader waits** (`WR > 0`)
> - writers run only when no reader runs or sleeps → later reads overtake earlier writes, as in (a)

- Design: 2 FIFO CVs.
  - `stall_queue`: all requests, in order
  - `on_deck_queue`: at most 1, the next in line

> [!NOTE]
>
> **Q. Requests must run in logical arrival order, with as many parallel reads as possible.**
>
> **The monitor is Mesa, with FIFO CV queues and only two CVs. A single `access_db(new_type)` serves both classes (0 = read, 1 = write); `lock` protects the state.** *(Berkeley CS162 Sp26 MT1, Sp24 MT2, Sp20 MT1)*
>
> ```c
>     access_db(int new_type) {
>         acquire(&lock);
>         if (num_stalled + num_on_deck > 0) {
>             num_stalled++;
>             cond_wait(&stall_queue, &lock);
>             num_stalled--;
>         }
>         while (num_accessing > 0 && (new_type == 1 || cur_type == 1)) {
>             num_on_deck++;
>             cond_wait(&on_deck_queue, &lock);
>             num_on_deck--;
>         }
>         num_accessing++;
>         cur_type = new_type;
>         cond_signal(&stall_queue);
>         release(&lock);
>
>         access_database(new_type);
>
>         acquire(&lock);
>         num_accessing--;
>         cond_signal(&on_deck_queue);
>         release(&lock);
>     }
> ```
>
> The 4 decisions:
>
> 1. waits while: a newcomer, anyone stalled or on deck (FIFO); the one on deck, `num_accessing > 0` and a write involved
> 2. state: `num_stalled`, `num_on_deck`, `num_accessing`, `cur_type`
> 3. CVs: `stall_queue` = the line, `on_deck_queue` = its head
> 4. wake: in → signal `stall_queue`, the next request steps up; out → signal `on_deck_queue`, the head re-checks
>
> - `if` at the stall: a `while` re-sleeps at the tail → out of order, and no one is left to signal: the line hangs
> - `while` on deck: every exit signals, compatible or not
> - the lecture's code fails: 1 CV per class loses the order between readers and writers

## 3. Language Support for Synchronization

- C: just functions to call, but know **all the code paths out of a critical section**.
  - more locks → harder to track what to release

```c
int Rtn() {
    acquire(&lock);
    …
    if (exception) {
        release(&lock);
        return errReturnCode;
    }
    …
    release(&lock);
    return OK;
}
```

- **Exceptions**: an exception in `DoFoo()` exits `Rtn()` **without releasing the lock**.

  → catch exceptions, release the lock, re-throw

```cpp
void Rtn() {
    lock.acquire();
    try {
        …
        DoFoo();
        …
    } catch (…) {
        lock.release();
        throw;                 // re-throw the exception
    }
    lock.release();
}
```

> The slide's `Rtn()` has no `lock.release()` after the `catch`: a normal return keeps the lock.

- Much better, **C++ lock guards**:

```cpp
int global_i = 0;
std::mutex global_mutex;

void safe_increment() {
    std::lock_guard<std::mutex> lock(global_mutex);
    …
    global_i++;
}   // mutex released in the destructor of "lock"
```

- Python **`with`**, usable to close files, connections:

```python
lock = threading.Lock()
…
with lock:             # automatically calls acquire()
    some_var += 1
    …
# release() called however we leave the "with" block
```

- **Java**: every object has a lock and a **single CV**.
  - the lock is acquired on entry to a **`synchronized`** method, released on exit
  - it is properly released if an exception occurs inside
  - wait: `wait()`, `wait(long timeout)`
  - signal: `notify()`, `notifyAll()`
