/*
 * 13.3  Banker's algorithm, the safety check          (Lec 13)
 *
 * Thread i holds alloc[i][j] units of resource j and may hold up to max[i][j].
 * Need = max - alloc. work[j] starts as a copy of Available[j]; you may change it.
 *
 * can_finish: 1 if the whole Need of one thread fits in work, else 0.
 * is_safe:    1 if all N threads can finish one after the other, else 0.
 *
 * Solution: 3_banker_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 13.3
 */
#define N 5  // threads
#define M 3  // resource types

int can_finish(int max[M], int alloc[M], int work[M])
{
    // TODO
    for (int i = 0; i < M; i++)
    {
        if(max[i]- alloc[i] > work[i]) return 0;
    }
    return 1;
}

int is_safe(int max[N][M], int alloc[N][M], int work[M])
{
    // TODO
    int finished[N] = {0};
    int count = 0;

    for (int round = 0; round < N; round++)
    {
        for (int i = 0; i < N; i++)
        {
            if (finished[i]) continue;
            if (can_finish(max[i], alloc[i], work) == 0)  continue;
            for (int j = 0; j < M; j++)
            {
                work[j] += alloc[i][j];
            }
            finished[i] = 1;
            count++;
            
        }
        
    }
    return count == N;
    
}
