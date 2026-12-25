#include "fail.h"
#include "answer.c"

static int right_can(int *max, int *alloc, int *avail)
{
    for (int j = 0; j < M; j++)
        if (max[j] - alloc[j] > avail[j])
            return 0;
    return 1;
}

static int right_safe(int max[N][M], int alloc[N][M], int avail[M])
{
    int finished[N] = {0}, count = 0;
    for (int round = 0; round < N; round++)
        for (int i = 0; i < N; i++)
            if (!finished[i] && right_can(max[i], alloc[i], avail)) {
                for (int j = 0; j < M; j++)
                    avail[j] += alloc[i][j];
                finished[i] = 1;
                count++;
            }
    return count == N;
}

static void row(const char *name, int *a)
{
    printf("%s", name);
    for (int j = 0; j < M; j++)
        printf(" %d", a[j]);
}

int main(void)
{
    srand(1);
    for (int round = 0; round < 3000; round++) {
        int max[M], alloc[M], avail[M];
        for (int j = 0; j < M; j++) {
            alloc[j] = rand() % 4;
            max[j] = alloc[j] + rand() % 4;
            avail[j] = rand() % 4;
        }
        int ok = right_can(max, alloc, avail), got = can_finish(max, alloc, avail);
        if (got != ok) {
            row("can_finish with max", max);
            row(", alloc", alloc);
            row(", avail", avail);
            fail(": want %d, got %d", ok, got);
        }
    }

    for (int round = 0; round < 20000; round++) {
        int max[N][M], alloc[N][M], avail[M], copy[M];
        for (int j = 0; j < M; j++)
            copy[j] = avail[j] = rand() % 4;
        for (int i = 0; i < N; i++)
            for (int j = 0; j < M; j++) {
                alloc[i][j] = rand() % 3;
                max[i][j] = alloc[i][j] + rand() % 5;
            }
        int ok = right_safe(max, alloc, copy);
        memcpy(copy, avail, sizeof copy);
        int before[N][M];
        memcpy(before, alloc, sizeof before);
        int got = is_safe(max, alloc, copy);
        want(!memcmp(before, alloc, sizeof before), "is_safe changed alloc: give back only to work");
        if (got == ok)
            continue;
        printf("is_safe: this state is %s, got %d\n", ok ? "safe (1)" : "not safe (0)", got);
        row("avail", avail);
        for (int i = 0; i < N; i++) {
            printf("\nthread %d:", i);
            row(" max", max[i]);
            row(", alloc", alloc[i]);
        }
        fail("%s", "");
    }
    return 0;
}
