/* 14.2 solution: Round Robin with quantum q */
#define NPROC 8  // most processes in a test

struct proc {
    int arrival;  // given: arrival time
    int burst;    // given: CPU burst length
    int left;     // given = burst: CPU time still needed
    int finish;   // you fill: time it finishes
};

void rr(struct proc *p, int n, int q)
{
    int t = 0;
    int done = 0;
    int best, run;
    int queue[NPROC];                 // row numbers
    int count = 0;                    // empty
    int next = 0;                     // next row to arrive
    int back = -1;                    // no preempted row

    while (done < n) {
        while (next < n && p[next].arrival <= t) {  // arrivals join first
            queue[count] = next;
            count++;
            next++;
        }
        if (back != -1) {             // then the preempted one
            queue[count] = back;
            count++;
            back = -1;                // no preempted row
        }

        if (count == 0) {             // empty
            t++;                      // idle one tick
            continue;
        }

        best = queue[0];              // head
        count--;
        for (int i = 0; i < count; i++)
            queue[i] = queue[i + 1];  // close the gap

        run = p[best].left;           // to the end
        if (run > q)
            run = q;
        t += run;
        p[best].left -= run;

        if (p[best].left == 0) {      // finished
            p[best].finish = t;
            done++;
        } else {
            back = best;              // join after arrivals
        }
    }
}
