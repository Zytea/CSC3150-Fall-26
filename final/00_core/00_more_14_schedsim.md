# More 14: Scheduling, Fill the Table

- **Lecture mechanism as code**: the exam's table of arrival and burst times, and a C loop that **plays the CPU**.
- You write **one function per policy**: it fills `finish`. The averages follow from `finish`.
- **Files** in `more_14_schedsim/`: `1_sim_fcfs.c` (check 14.1), `2_sim_rr.c` (check 14.2).

## 1. The Table and the Time Loop

```c
// one row of the table, p[0..n-1],
// in arrival order
struct proc {
    // given: arrival time
    int arrival;
    // given: CPU burst length
    int burst;
    // given = burst: CPU time still needed
    int left;
    // you fill: the time it finishes
    int finish;
};
```

**Spine**: `while` not all done: pick one of those who are here → nobody is: idle 1 tick, start again → run it, `t` moves on → finished: `finish = t`.

| Policy | Pick | Run |
|---|---|---|
| FCFS | the smallest `arrival` | to the end |
| SJF | the smallest `left` | to the end |
| SRTF | the smallest `left` | **1 tick**, then pick again |
| RR | the **head** of the ready queue | `q` ticks, or `left` if that is less |

- ==**Turnaround**== = finish − arrival.
- ==**Waiting**== = turnaround − burst.

## 2. First-Come First-Served

```c
void fcfs(struct proc *p, int n)
{
    int t = 0;
    int done = 0;
    int best, run;

    while (done < n) {
        // 1 pick: nobody yet
        best = -1;
        for (int i = 0; i < n; i++) {
            // skip: not here yet, or finished
            if (p[i].arrival > t || p[i].left == 0)
                continue;
            // the earliest arrival
            // boundary: equal arrivals: the row
            // found first is picked: <, not <=
            if (best == -1
                || p[i].arrival < p[best].arrival)
                best = i;
        }

        // nothing there: nobody is here
        if (best == -1) {
            // the CPU idles 1 tick
            t++;
            continue;
        }

        // 2 run it to the end
        run = p[best].left;
        t += run;
        p[best].left -= run;

        // 3 it finishes now
        p[best].finish = t;
        done++;
    }
}
```

- **The pick is `policy_pick` again**: `best = -1`, skip, keep the better one.
- Without the idle tick the loop **never ends** when the CPU has a gap before the next arrival.

```c
double avg_waiting(struct proc *p, int n)
{
    int sum = 0;

    // waiting = turnaround - burst
    for (int i = 0; i < n; i++)
        sum += p[i].finish - p[i].arrival
               - p[i].burst;
    // int / int drops the fraction:
    // cast one side first
    return (double)sum / n;
}

double avg_turnaround(struct proc *p, int n)
{
    int sum = 0;

    for (int i = 0; i < n; i++)
        sum += p[i].finish - p[i].arrival;
    return (double)sum / n;
}
```

| Row | Arrival | Burst | Finish | Turnaround | Waiting |
|---|---|---|---|---|---|
| A | 0 | 5 | 5 | 5 | 0 |
| B | 1 | 3 | 8 | 7 | 4 |
| C | 2 | 1 | 9 | 7 | 6 |

- Waiting: 0 + 4 + 6 = 10, average **3.33**.
- Turnaround: 5 + 7 + 7 = 19, average **6.33**.

## 3. Round Robin with Quantum `q`

- The ready queue is an **array of row numbers**: `queue[0]` is the head, `count` its length.
- **The rule that decides the order**: a process that arrives at the moment another is preempted joins **before** the preempted one.

```c
void rr(struct proc *p, int n, int q)
{
    int t = 0;
    int done = 0;
    int best, run;
    // the ready queue: row numbers
    // NPROC = 8: the most rows of a table
    int queue[NPROC];
    int count = 0;
    // the next row to arrive
    int next = 0;
    // the row preempted last, -1: none
    int back = -1;

    while (done < n) {
        // 1 order: arrivals join first
        while (next < n && p[next].arrival <= t) {
            queue[count] = next;
            count++;
            next++;
        }
        // 1 order: then the preempted one
        if (back != -1) {
            queue[count] = back;
            count++;
            back = -1;
        }

        // nothing there: an empty queue,
        // the CPU idles 1 tick
        if (count == 0) {
            t++;
            continue;
        }

        // 2 pick the head, close the gap
        best = queue[0];
        count--;
        for (int i = 0; i < count; i++)
            queue[i] = queue[i + 1];

        // 3 run q ticks
        // boundary: less is left: only that
        run = p[best].left;
        if (run > q)
            run = q;
        t += run;
        p[best].left -= run;

        // 4 finished, or preempted
        if (p[best].left == 0) {
            p[best].finish = t;
            done++;
        } else {
            // it joins at the next round's
            // step 1, after the arrivals
            back = best;
        }
    }
}
```

- A row enters the queue in **2 ways**:
    - new: **once**, by `next`, at the first pass of the loop with `arrival <= t`
    - preempted: by `back`, after the new rows
- `count--` comes **before** the shift loop: the loop then moves exactly the entries that stay.

`q` = 2, the same 3 rows:

| `t` | Queue | Runs | Until | `left` after |
|---|---|---|---|---|
| 0 | A | A | 2 | 3 |
| 2 | B, C, A | B | 4 | 1 |
| 4 | C, A, B | C | 5 | 0 → C finishes at 5 |
| 5 | A, B | A | 7 | 1 |
| 7 | B, A | B | 8 | 0 → B finishes at 8 |
| 8 | A | A | 9 | 0 → A finishes at 9 |

- At `t` = 2, C arrives as A is preempted: the queue is **B, C, A**, not B, A, C.
