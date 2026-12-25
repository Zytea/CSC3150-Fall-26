/*
 * Question 24: Banker's algorithm                (Lec 13)
 *
 * Is the state safe: can all threads finish, one after the other?
 *
 * Thread i holds alloc[i][j] of resource j and may need up to max[i][j].
 * avail[j] is free. You may change avail.
 *
 * A thread can finish if all it may still need (max - alloc) is free.
 * Then it gives back all it holds, so the next thread has more.
 */
#define N 5    // threads
#define M 3    // resources

// 1 if all that one thread may still need is free, else 0.
// max, alloc: the rows of this thread
int can_finish(int max[M], int alloc[M], int avail[M])
{
//{
    // 1. for any resource it may need more than is free: return 0.
    //    Else return 1
    for (int j = 0; j < M; j++)
        if («max[j] - alloc[j] > avail[j]»)
            return 0;
    return 1;
//}
}

// 1 if the state is safe, else 0
int is_safe(int max[N][M], int alloc[N][M], int avail[M])
{
    int finished[N] = {0};
    int count = 0;      // finished threads
    int found = 1;      // the last round found a thread that can finish

    while (found) {
        found = 0;
        for (int i = 0; i < N; i++) {
//{
            // 1. skip a thread that has finished, or cannot finish now
            if («finished[i] || !can_finish(max[i], alloc[i], avail)»)
                continue;

            // 2. it finishes: it gives back all it holds. Set finished,
            //    count and found
            for (int j = 0; j < M; j++)
                «avail[j] += alloc[i][j]»;
            «finished[i] = 1»;
            count++;
            «found = 1»;
//}
        }
    }

//{
    // 3. safe if all threads have finished
    return «count == N»;
//}
}
