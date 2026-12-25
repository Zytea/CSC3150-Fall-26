#include "fail.h"
#include "answer.c"
#include "13_ref.h"

static void load(struct proc *p, int n, const int *arr, const int *burst)
{
    for (int i = 0; i < n; i++) {
        p[i].arrival = arr[i];
        p[i].burst = burst[i];
        p[i].left = burst[i];
        p[i].finish = -1;
    }
}

int main(void)
{
    watchdog("rr");
    // Lec 11 slides 13 and 18: P1 53, P2 8, P3 68, P4 24, all at 0
    // slide 18 prints P4 = 81 for q = 1; by hand it is 80 (4 x 8 + 3 x 16)
    int a0[4] = {0, 0, 0, 0}, b0[4] = {53, 8, 68, 24};
    int qs[5] = {20, 1, 5, 8, 10};
    int comp[5][4] = {{125, 28, 153, 112}, {137, 30, 153, 80}, {135, 28, 153, 82},
                      {133, 16, 153, 80}, {135, 18, 153, 92}};
    struct proc p[NPROC];
    for (int k = 0; k < 5; k++) {
        load(p, 4, a0, b0);
        rr(p, 4, qs[k]);
        for (int i = 0; i < 4; i++)
            want(p[i].finish == comp[k][i], "rr, Lec 11 example, q = %d: P%d finishes at %d, want %d",
                 qs[k], i + 1, p[i].finish, comp[k][i]);
    }

    // tie: B arrives at 2, the moment A is preempted: B joins first
    int a1[2] = {0, 2}, b1[2] = {4, 2};
    load(p, 2, a1, b1);
    rr(p, 2, 2);
    want(p[1].finish == 4 && p[0].finish == 6,
         "rr q = 2, A 0/4, B 2/2: B arrives as A is preempted, joins first: want A 6, B 4, got A %d, B %d",
         p[0].finish, p[1].finish);

    // idle gap, then a late arrival
    int a2[2] = {0, 10}, b2[2] = {3, 3};
    load(p, 2, a2, b2);
    rr(p, 2, 2);
    want(p[1].finish == 13, "rr: CPU idle from 3 to 10; row 1 (10/3) must finish at 13, got %d", p[1].finish);

    srand(13);
    for (int round = 0; round < 3000; round++) {
        int n = 1 + rand() % NPROC, arr[NPROC], burst[NPROC], prio[NPROC], fin[NPROC], first[NPROC];
        int q = 1 + rand() % 4;
        ref_rows(n, arr, burst, prio);
        ref_rr(arr, burst, n, q, 1, 0, fin, first);
        load(p, n, arr, burst);
        rr(p, n, q);
        for (int i = 0; i < n; i++)
            if (p[i].finish != fin[i]) {
                fail("rr, q = %d: row %d finishes at %d, want %d; %s", q, i, p[i].finish, fin[i], rows(arr, burst, n));
            }
        for (int i = 0; i < n; i++)
            want(p[i].burst == burst[i], "rr: row %d's burst became %d, want %d: count down left, never burst", i,
                 p[i].burst, burst[i]);
        for (int i = 0; i < n; i++)
            want(p[i].arrival == arr[i], "rr: row %d's arrival became %d, want %d: the metrics need it, never change it",
                 i, p[i].arrival, arr[i]);
    }
    return 0;
}
