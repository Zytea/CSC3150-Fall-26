# More 9: Scheduling, Other Policies

- **Project 2 with another policy**: the same 2 decisions, who runs next and what a tick does.
    - **Round robin, SRTF**: the spine of `policy_pick` stays, only **"better"** changes.
    - **Lottery**: the same loop, with a running sum where `best` was.
    - **3 levels**: `policy_tick` gets a third level.
- `// changed:` marks what changes against Core 2.
- **Files** in `more_09_policies/`: `1_pick_rr.c` (check 9.1), `2_pick_srtf.c` (check 9.2), `3_pick_lottery.c` (check 9.3), `4_tick_level3.c` (check 9.4).

## 1. "Better" per Policy

| Policy | An entry is better when | Field |
|---|---|---|
| MLFQ: Core 2 | its `level` is lower<br>same level: its `order` is smaller | `level`, `order` |
| round robin | its `order` is smaller | `order` |
| SRTF | its `left` is smaller<br>same `left`: its `order` is smaller | `left`, `order` |
| lottery | no comparison: it holds ticket number `winner` | `tickets` |

- ==**`order`**==: the FIFO number of the ready queue. Smaller = came first.
- In all of them the kernel does the preempting. The pick function only names who runs next.

## 2. Round Robin

**One ready queue**: the head runs, a preempted process goes to the tail.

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
        // 3 changed: no level test, FIFO only
        if (best == -1
            || entry[i].order < entry[best].order)
            best = i;
    }
    // 4 its index
    return best;
}
```

- Core 2's `else if` is gone: there is **no second field** to compare.

## 3. Shortest Remaining Time First

```c
struct sched_entry {
    // 1: RUNNABLE, 0: not
    int runnable;
    // not used by SRTF
    int level;
    // FIFO number: smaller came first
    unsigned long long order;
    // ticks of CPU still needed
    int left;
};
```

```c
int policy_pick(const struct sched_entry *entry,
                int n)
{
    int best;

    best = -1;
    for (int i = 0; i < n; i++) {
        if (!entry[i].runnable)
            continue;
        // 3 changed: left where Core 2 has level
        if (best == -1
            || entry[i].left < entry[best].left)
            best = i;
        // 3 the same left: FIFO
        else if (entry[i].left
                 == entry[best].left) {
            if (entry[i].order < entry[best].order)
                best = i;
        }
    }
    return best;
}
```

- **Core 2 with one word changed**: `left` for `level`, in both tests.

## 4. Lottery

**Each runnable entry holds `tickets` tickets**, numbered one entry after the other, from 0. The entry that holds ticket `winner` runs.

```c
struct sched_entry {
    // 1: RUNNABLE, 0: not
    int runnable;
    // not used by lottery
    int level;
    // not used by lottery
    unsigned long long order;
    // the number of tickets it holds
    int tickets;
};
```

```c
int policy_pick(const struct sched_entry *entry,
                 int n, int winner)
{
    int sum = 0;

    // 1 the entries, in index order
    for (int i = 0; i < n; i++) {
        // 2 skip not runnable: it is not
        // in the draw
        if (!entry[i].runnable)
            continue;
        // 3 changed: no best, a running sum
        sum += entry[i].tickets;
        // boundary: tickets start at 0,
        // so the test is >, not >=
        if (sum > winner)
            return i;
    }
    // nothing there: no runnable entry
    return -1;
}
```

| Entry | `runnable` | `tickets` | Holds tickets | `sum` after it |
|---|---|---|---|---|
| 0 | 1 | 10 | 0 to 9 | 10 |
| 1 | 0 | 5 | none | 10 |
| 2 | 1 | 20 | 10 to 29 | 30 |

- `winner` = 9: `10 > 9` at entry 0 → **0**.
- `winner` = 10: `10 > 10` is false, `30 > 10` at entry 2 → **2**.

## 5. Three Levels

`policy_pick` needs **no change**: "the lower level first" already serves any number of levels.

```c
#define P2_HIGH 2
#define P2_LOW 4
#define P2_LOWEST 8

struct sched_state {
    // 0: Q0, 1: Q1, 2: Q2
    int level;
    // ticks charged on this level
    int used;
};
```

```c
int policy_tick(struct sched_state *s)
{
    // 1 charge 1 tick
    s->used++;
    // 2 budget left: it keeps running
    if (s->level == 0 && s->used < P2_HIGH)
        return 0;
    if (s->level == 1 && s->used < P2_LOW)
        return 0;
    // 2 changed: a third line, for Q2
    if (s->level == 2 && s->used < P2_LOWEST)
        return 0;

    // 3 changed: one level down
    // boundary: Q2 stays in Q2
    if (s->level < 2)
        s->level++;
    s->used = 0;
    // 4 the kernel moves it to the queue tail
    return 1;
}
```

- Core 2 writes `s->level = 1;`. With 3 levels that would lift a Q2 process **up** to Q1.
