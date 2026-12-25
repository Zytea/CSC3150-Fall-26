// 13_ref.h: reference simulators for the 13_* drivers, one tick at a time
#ifndef REF13_H
#define REF13_H
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <signal.h>

// a wrong answer may read past an array (a redraw that never ends): one line, not a crash
static const char *ref_crash_item = "13";
static void ref_crash(int sig)
{
    (void)sig;
    printf("%s: crashed: an index past an array, or a division by zero (a %% 0 with nobody ready?)\n",
           ref_crash_item);
    fflush(stdout);
    _Exit(1);
}

// a wrong answer may loop forever: end the test after a few seconds
#ifdef _WIN32
#include <windows.h>
static DWORD WINAPI ref_dog(LPVOID arg)
{
    Sleep(4000);
    printf("%s: no return after 4 s: a process never finishes (lost, or never picked)\n", (char *)arg);
    fflush(stdout);
    ExitProcess(1);
    return 0;
}
static void watchdog(const char *item)
{
    ref_crash_item = item;
    signal(SIGSEGV, ref_crash);
    signal(SIGFPE, ref_crash);
    CreateThread(NULL, 0, ref_dog, (LPVOID)item, 0, NULL);
}
#else
unsigned int alarm(unsigned int seconds);
void _exit(int);
static const char *ref_item;
static void ref_dog(int sig)
{
    (void)sig;
    printf("%s: no return after 4 s: a process never finishes (lost, or never picked)\n", ref_item);
    fflush(stdout);
    _exit(1);
}
static void watchdog(const char *item)
{
    ref_item = item;
    ref_crash_item = item;
    signal(SIGSEGV, ref_crash);
    signal(SIGFPE, ref_crash);
    signal(SIGALRM, ref_dog);
    alarm(4);
}
#endif

// "arrival/burst ..." of n rows, for a one-line message
static const char *rows(const int *arr, const int *burst, int n)
{
    static char buf[512];
    int k = sprintf(buf, "rows (arrival/burst):");
    for (int i = 0; i < n; i++)
        k += sprintf(buf + k, " %d/%d", arr[i], burst[i]);
    return buf;
}

enum { R_FCFS, R_SJF, R_SRTF, R_PRIO, R_PRIONP };

// one CPU; key: FCFS arrival, SJF/SRTF left, PRIO -prio (larger number first); tie: lower index
static void ref_scan(const int *arr, const int *burst, const int *prio, int n, int mode, int *fin)
{
    int left[64], cur = -1, done = 0, t = 0;
    for (int i = 0; i < n; i++)
        left[i] = burst[i];
    while (done < n) {
        int preempt = (mode == R_SRTF || mode == R_PRIO);
        if (cur == -1 || preempt) {
            int best = -1;
            long bk = 0;
            for (int i = 0; i < n; i++) {
                if (arr[i] > t || left[i] == 0)
                    continue;
                long k = mode == R_FCFS ? arr[i] : (mode == R_PRIO || mode == R_PRIONP) ? -prio[i] : left[i];
                if (best == -1 || k < bk) {
                    best = i;
                    bk = k;
                }
            }
            cur = best;
        }
        t++;
        if (cur == -1)
            continue;
        if (--left[cur] == 0) {
            fin[cur] = t;
            done++;
            cur = -1;
        }
    }
}

// RR, quantum q; af: arrivals join before the preempted one; cs: cost of a switch
// between two different processes; first[]: time of the first run
static void ref_rr(const int *arr, const int *burst, int n, int q, int af, int cs, int *fin, int *first)
{
    int qu[1024], h = 0, tl = 0, left[64], cur = -1, used = 0, nxt = 0, done = 0, t = 0, last = -1;
    for (int i = 0; i < n; i++) {
        left[i] = burst[i];
        first[i] = -1;
    }
    while (done < n) {
        int pre = -1;
        if (cur != -1 && (left[cur] == 0 || used == q)) {
            if (left[cur] > 0)
                pre = cur;
            cur = -1;
        }
        if (!af && pre != -1)
            qu[tl++] = pre;
        while (nxt < n && arr[nxt] <= t)
            qu[tl++] = nxt++;
        if (af && pre != -1)
            qu[tl++] = pre;
        if (cur == -1 && h < tl) {
            cur = qu[h++];
            used = 0;
            if (last != -1 && last != cur)
                t += cs;
            if (first[cur] < 0)
                first[cur] = t;
        }
        if (cur == -1) {
            t++;
            continue;
        }
        left[cur]--;
        used++;
        t++;
        last = cur;
        if (left[cur] == 0) {
            fin[cur] = t;
            done++;
        }
    }
}

// n random rows in arrival order
static void ref_rows(int n, int *arr, int *burst, int *prio)
{
    int t = 0;
    for (int i = 0; i < n; i++) {
        t += rand() % 4;
        arr[i] = t;
        burst[i] = 1 + rand() % 9;
        prio[i] = rand() % 5;
    }
}
#endif
