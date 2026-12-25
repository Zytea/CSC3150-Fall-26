/*
 * 14.1  First-Come First-Served on one CPU                  (Lec 11)
 *
 * p[0..n-1]: the rows of the exam's table, in arrival order.
 * Given: arrival, burst (>= 1), left (= burst). The CPU starts at time 0.
 *
 * fcfs:           fills p[i].finish, the time process i finishes.
 * avg_waiting:    the average of finish - arrival - burst.
 * avg_turnaround: the average of finish - arrival.
 *
 * Solution: 1_sim_fcfs_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 14.1
 */
#define NPROC 8  // most processes in a test

struct proc {
    int arrival;  // given: arrival time
    int burst;    // given: CPU burst length
    int left;     // given = burst: CPU time still needed
    int finish;   // you fill: time it finishes
};

void fcfs(struct proc *p, int n)
{
    // TODO
    int t = 0; 
    int done = 0;
    int best, run;

    while (done < n) {
        best = -1;
        for (int i = 0; i < n; i++) {
            if (p[i].arrival > t || p[i].left == 0)  // not here or finished
                continue;
            if (best == -1 || p[i].arrival < p[best].arrival)  // tie: lower row
                best = i;
        }

        if (best == -1) {                            // nobody ready
            t++;                                     // idle one tick
            continue;
        }

        run = p[best].left;                          // to the end
        t += run;
        p[best].left -= run;

        p[best].finish = t;
        done++;
    }
}

double avg_waiting(struct proc *p, int n)
{
    // TODO
    int sum = 0;
    for (int i = 0; i < n; i++) {
        sum += p[i].finish - p[i].arrival- p[i].burst;
    }
    return (double)sum / n;
}

double avg_turnaround(struct proc *p, int n)
{
    // TODO
    int sum = 0;
    for (int i = 0; i < n; i++) {
        sum += p[i].finish - p[i].arrival;
    }
    return (double)sum / n;
}
