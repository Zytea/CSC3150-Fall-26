#include "fail.h"
#include "answer.c"
#include "13_ref.h"

static void load(struct proc *p, int n, const int *arr, const int *burst)
{
    for (int i = 0; i < n; i++) {
        p[i].arrival = arr[i];
        p[i].burst = burst[i];
        p[i].left = burst[i];
        p[i].finish = i % 2 - 1;                // not given: -1 or 0, never read it
    }
}

static void deck(const char *name, const int *burst, const int *want, double wait, double turn)
{
    int arr[3] = {0, 0, 0};
    struct proc p[3];
    load(p, 3, arr, burst);
    fcfs(p, 3);
    for (int i = 0; i < 3; i++)
        want(p[i].finish == want[i], "fcfs, Lec 11 %s: row %d finishes at %d, want %d",
             name, i, p[i].finish, want[i]);
    double w = avg_waiting(p, 3);
    double c = avg_turnaround(p, 3);
    want(fabs(w - wait) < 1e-9, "avg_waiting, Lec 11 %s: got %g, want %g", name, w, wait);
    want(fabs(c - turn) < 1e-9, "avg_turnaround, Lec 11 %s: got %g, want %g", name, c, turn);
}

int main(void)
{
    watchdog("fcfs");
    int b1[3] = {24, 3, 3}, f1[3] = {24, 27, 30};
    int b2[3] = {3, 3, 24}, f2[3] = {3, 6, 30};
    deck("case 1 (P1, P2, P3)", b1, f1, 17, 27);
    deck("case 2 (P2, P3, P1)", b2, f2, 3, 13);

    int a3[3] = {0, 5, 6}, b3[3] = {2, 3, 1};
    struct proc p[NPROC];
    load(p, 3, a3, b3);
    fcfs(p, 3);
    want(p[1].finish == 8, "fcfs: CPU idle from 2 to 5, row 1 (arrives 5, burst 3) must finish at 8, got %d",
         p[1].finish);
    want(fabs(avg_waiting(p, 3) - 2.0 / 3) < 1e-9,
         "avg_waiting: rows 0/2, 5/3, 6/1 wait 0, 0, 2: want 0.666667, got %g", avg_waiting(p, 3));

    // CS162 Spring 2024 midterm 2, 3d: FCFS A A B B B B B B C D D D D E E E
    int a4[5] = {0, 1, 4, 7, 8}, b4[5] = {2, 6, 1, 4, 3}, f4[5] = {2, 8, 9, 13, 16};
    load(p, 5, a4, b4);
    fcfs(p, 5);
    for (int i = 0; i < 5; i++)
        want(p[i].finish == f4[i], "fcfs, CS162 sp24 A 0/2, B 1/6, C 4/1, D 7/4, E 8/3: %c finishes at %d, want %d",
             'A' + i, p[i].finish, f4[i]);

    srand(13);
    for (int round = 0; round < 3000; round++) {
        int n = 1 + rand() % NPROC, arr[NPROC], burst[NPROC], prio[NPROC], fin[NPROC];
        ref_rows(n, arr, burst, prio);
        ref_scan(arr, burst, prio, n, R_FCFS, fin);
        load(p, n, arr, burst);
        fcfs(p, n);
        double sw = 0, st = 0;
        for (int i = 0; i < n; i++) {
            if (p[i].finish != fin[i]) {
                fail("fcfs: row %d finishes at %d, want %d; %s", i, p[i].finish, fin[i], rows(arr, burst, n));
            }
            want(p[i].burst == burst[i], "fcfs: row %d's burst became %d, want %d: count down left, never burst", i,
                 p[i].burst, burst[i]);
            sw += fin[i] - arr[i] - burst[i];
            st += fin[i] - arr[i];
        }
        want(fabs(avg_waiting(p, n) - sw / n) < 1e-9, "avg_waiting: got %g, want %g", avg_waiting(p, n), sw / n);
        want(fabs(avg_turnaround(p, n) - st / n) < 1e-9, "avg_turnaround: got %g, want %g",
             avg_turnaround(p, n), st / n);
    }
    // metrics after another order: SJF ran B 0/1 first (finish 1), then A 0/3 (finish 4)
    struct proc r[2] = {{0, 3, 0, 4}, {0, 1, 0, 1}};
    want(fabs(avg_waiting(r, 2) - 0.5) < 1e-9,
         "avg_waiting: A 0/3 finish 4, B 0/1 finish 1 (SJF order): waits 1, 0, want 0.5, got %g: use each row's own"
         " finish - arrival - burst", avg_waiting(r, 2));
    want(fabs(avg_turnaround(r, 2) - 2.5) < 1e-9,
         "avg_turnaround: A 0/3 finish 4, B 0/1 finish 1 (SJF order): want 2.5, got %g", avg_turnaround(r, 2));
    return 0;
}
