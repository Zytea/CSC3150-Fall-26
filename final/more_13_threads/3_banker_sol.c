/* 13.3 solution: Banker's algorithm, the safety check */
#define N 5  // threads
#define M 3  // resource types

int can_finish(int max[M], int alloc[M], int work[M])
{
    for (int j = 0; j < M; j++)  // Need fits in Work
        if (max[j] - alloc[j] > work[j])
            return 0;
    return 1;
}

int is_safe(int max[N][M], int alloc[N][M], int work[M])
{
    int finished[N] = {0};                     // nobody finished yet
    int count = 0;

    for (int round = 0; round < N; round++) {  // may fit next round
        for (int i = 0; i < N; i++) {
            if (finished[i])
                continue;
            if (!can_finish(max[i], alloc[i], work))
                continue;
            for (int j = 0; j < M; j++)
                work[j] += alloc[i][j];        // give back what i holds
            finished[i] = 1;                   // skip in later rounds
            count++;
        }
    }
    return count == N;                         // all finished
}
