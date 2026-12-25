# Core 2: Scheduling

- **Project 2**: xv6 runs a **2-queue MLFQ**. You write only its **decisions**, in `kernel/policy.c`.
- The kernel calls you and does the rest: the queues, the locks, the switch.
- **Type** in `core_2_scheduling/`: `1_pick.c` (check 2.1), then `2_tick.c` (check 2.2).

## 1. The Rules and the Data

| Rule | Value |
|---|---|
| Q0 runs before Q1 | Q1 runs only when no Q0 process is runnable |
| inside one queue | FIFO: the smallest `order` |
| Q0 budget | `P2_HIGH` = 2 ticks, then → **Q1** |
| Q1 budget | `P2_LOW` = 4 ticks, then → **tail of Q1** |
| wakeup | level and used ticks **stay** |
| boost | every `P2_BOOST` = 50 ticks: every process → Q0, used 0 |

```c
// one process, as policy_pick sees it
struct sched_entry {
    // 1: RUNNABLE, 0: not
    int runnable;
    // 0: Q0, 1: Q1
    int level;
    // FIFO number: smaller came first
    unsigned long long order;
};

// one process, as tick, wake, boost see it
struct sched_state {
    // 0: Q0, 1: Q1
    int level;
    // ticks charged on this level
    int used;
};
```

- `entry` points to an **array**: `entry[i].level`. `s` points to **one** struct: `s->level`.

## 2. `policy_pick`: Who Runs Next

**Spine**: every entry → skip not runnable → keep the better one → its index.

```c
int policy_pick(const struct sched_entry *entry,
                int n)
{
    int best;

    // nothing there: no runnable entry → -1
    best = -1;
    // 1 every entry
    for (int i = 0; i < n; i++) {
        // 2 skip not runnable
        if (!entry[i].runnable)
            continue;
        // 3 keep the better one: Q0 first
        // boundary: the first runnable entry
        if (best == -1
            || entry[i].level < entry[best].level)
            best = i;
        // 3 same level: FIFO
        else if (entry[i].level
                 == entry[best].level) {
            if (entry[i].order < entry[best].order)
                best = i;
        }
    }
    // 4 its index
    return best;
}
```

- **Compare with `entry[best]`**: one variable, the index `best`, holds the answer.
- The entries are `const`: **read only**, change nothing.

## 3. `policy_tick`: One Tick of the Running Process

**Spine**: charge 1 → budget left: return 0 → level 1, used 0 → return 1.

```c
int policy_tick(struct sched_state *s)
{
    // 1 charge 1 tick
    // order: charge, then check
    s->used++;
    // 2 budget left: it keeps running
    if (s->level == 0 && s->used < P2_HIGH)
        return 0;
    if (s->level == 1 && s->used < P2_LOW)
        return 0;

    // 3 budget used up: Q0 → Q1, Q1 stays Q1
    s->level = 1;
    s->used = 0;
    // 4 the kernel moves it to the queue tail
    return 1;
}
```

- The 2nd tick in Q0 gives `used` = 2: `2 < 2` is false → Q1. **`<`, not `<=`**.

## 4. The 3 Short Ones

```c
void policy_wake(struct sched_state *s)
{
    // not mine: sleeping costs no budget
    // keep level and used
}

int policy_boost_due(unsigned int elapsed)
{
    // boundary: no boost at tick 0
    return elapsed > 0
           && elapsed % P2_BOOST == 0;
}

void policy_boost(struct sched_state *s)
{
    s->level = 0;
    s->used = 0;
}
```

- An **empty body** is a valid answer when the rule says "keep".
- The kernel calls `policy_boost` once **per process**: no loop in it.

## 5. Rule Changes

The spines stay. Each row says what changes.

| The task says | Change | Tested in |
|---|---|---|
| **round robin**, one queue | step 3 loses the level test: an entry wins when it is the first runnable one, or its `order` is smaller | 9.1 |
| **shortest remaining time** | step 3 compares `left` where it compared `level`<br>a tie stays FIFO | 9.2 |
| **priority**, larger number first | step 3 turns `<` into `>` on the priority field | |
| **lottery** with a given `winner` | `int sum = 0;` where `best` was<br>step 3: add the entry's `tickets` to `sum`<br>`sum > winner`: return `i` at once<br>after the loop: `return -1;` | 9.3 |
| **3 levels** | step 2 gets a third line for level 2<br>step 3: `if (s->level < 2) s->level++;` replaces `s->level = 1;` | 9.4 |
| other budgets, another boost period | only the `#define` values | |
| wakeup **resets** the budget | `policy_wake`: `s->used = 0;` | |
