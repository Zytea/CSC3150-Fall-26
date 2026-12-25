#include "fail.h"
#include "answer.c"

static char text[400];

static void add(const char *format, int a, int b, int c)
{
    size_t n = strlen(text);
    snprintf(text + n, sizeof text - n, format, a, b, c);
}

static void judge(const char *name, int got, int ok)
{
    want(got == ok, "%s: want %d, got %d, with %s", name, ok, got, text);
}

static void try_srtf(struct job *job, int n, int time)
{
    int ok = -1;
    snprintf(text, sizeof text, "time %d and these jobs:", time);
    for (int i = 0; i < n; i++) {
        add(" [%d] arrives %d, %d left;", i, job[i].arrival, job[i].left);
        if (job[i].arrival <= time && job[i].left > 0 && (ok < 0 || job[i].left < job[ok].left))
            ok = i;
    }
    judge("srtf", srtf(job, n, time), ok);
}

static void try_eevdf(struct task *task, int n, int V)
{
    int ok = -1;
    snprintf(text, sizeof text, "V = %d and these tasks:", V);
    for (int i = 0; i < n; i++) {
        add(" [%d] start %d, deadline %d;", i, (int)task[i].start, (int)task[i].deadline);
        if (task[i].start <= V && (ok < 0 || task[i].deadline < task[ok].deadline))
            ok = i;
    }
    judge("eevdf", eevdf(task, n, V), ok);
}

static void try_best_fit(int *hole, int n, int size)
{
    int ok = -1;
    snprintf(text, sizeof text, "size %d and holes of", size);
    for (int i = 0; i < n; i++) {
        add(" %d", hole[i], 0, 0);
        if (hole[i] >= size && (ok < 0 || hole[i] < hole[ok]))
            ok = i;
    }
    judge("best_fit", best_fit(hole, n, size), ok);
}

static void try_lru(int *last_use, int n)
{
    int ok = n ? 0 : -1;
    snprintf(text, sizeof text, "the last uses at");
    for (int i = 0; i < n; i++) {
        add(" %d", last_use[i], 0, 0);
        if (last_use[i] < last_use[ok])
            ok = i;
    }
    judge("lru", lru(last_use, n), ok);
}

static void try_sstf(int *track, int *served, int n, int head)
{
    int ok = -1;
    snprintf(text, sizeof text, "the head at %d and requests for", head);
    for (int i = 0; i < n; i++) {
        add(served[i] ? " %d (served)" : " %d", track[i], 0, 0);
        if (!served[i] && (ok < 0 || abs(track[i] - head) < abs(track[ok] - head)))
            ok = i;
    }
    judge("sstf", sstf(track, served, n, head), ok);
}

int main(void)
{
    srand(1);
    for (int round = 0; round < 5000; round++) {
        int n = round < 5 ? 0 : round < 200 ? 1 : round < 1500 ? 2 : round % 3 + 2;
        int a[4], b[4], x = rand() % 10;
        struct job job[4];
        struct task task[4];
        for (int i = 0; i < n; i++) {
            a[i] = rand() % 10;
            b[i] = rand() % 3 == 0;
            job[i] = (struct job){rand() % 10, rand() % 5};
            task[i] = (struct task){rand() % 10, 10 + rand() % 10};
        }
        try_srtf(job, n, x);
        try_eevdf(task, n, x);
        try_best_fit(a, n, x);
        try_lru(a, n);
        try_sstf(a, b, n, x);
    }
    return 0;
}
