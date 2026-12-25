/*
 * 14.2  Round Robin with quantum q                            (Lec 11)
 *
 * p[0..n-1]: the rows of the exam's table, in arrival order.
 * Given: arrival, burst (>= 1), left (= burst).
 * The CPU starts at time 0.
 * When a process arrives at the moment another is preempted:
 *   - the arriving process joins the ready queue before the preempted one
 *
 * rr: fills p[i].finish, the time process i finishes.
 *
 * Solution: 2_sim_rr_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 14.2
 */
#define NPROC 8  // most processes in a test

struct proc {
    int arrival;  // given: arrival time
    int burst;    // given: CPU burst length
    int left;     // given = burst: CPU time still needed
    int finish;   // you fill: time it finishes
};

void rr(struct proc *p, int n, int q)
{
    // TODO
    int t = 0; int done = 0;
    int best,run;
    int next = 0;
    int count = 0;
    int back = -1;
    int queue[NPROC];

    while (done < n){
        while (next < n && p[next].arrival <= t){
            queue[count] = next;
            count++; next ++;
        }
        if(back != -1) {
            queue[count] = back;
            count++;
            back = -1;
        }
        if(count == 0) {
            t++;
            continue;
        }

        best = queue[0];
        count--;
        for (int i=0; i < count; i++)
        {
            queue[i]=queue[i+1];
        }
        best = queue[0];
        count--;
        

        run = p[best].left;
        if (run > q) run = q;
        p[best].left -= run;
        t+=run;

        if (p[best].left == 0) {
            p[best].finish = t;
            done++;
        } else {
            back = best;
        }

        
    }

}
