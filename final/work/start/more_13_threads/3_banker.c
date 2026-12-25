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
}

int is_safe(int max[N][M], int alloc[N][M], int work[M])
{
    // TODO
}
