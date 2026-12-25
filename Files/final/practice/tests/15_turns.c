// The threads run one after the other and only note what they do. Then the
// notes are played back in many orders
#include "locks.h"
#include <stdarg.h>

static struct step { char what; sem_t *sem; char letter; } steps[8][100];
static int nsteps[8], at[8], nthreads, me = -1, played;
static struct { void *(*start)(void *); void *arg; } thread[8];
static int joined[8];
static char out[200];
static int nout;

static void note(char what, sem_t *sem, char letter)
{
    want(nsteps[me] < 100, "thread %d: the loop never ends", me);
    steps[me][nsteps[me]++] = (struct step){what, sem, letter};
}

static int note_wait(sem_t *s)
{
    want(me >= 0, "main itself must not wait for a turn");
    note('w', s, 0);
    return 0;
}

static int note_post(sem_t *s)
{
    if (me < 0)
        s->value++;
    else
        note('p', s, 0);
    return 0;
}

static int note_letter(int c)
{
    want(me >= 0, "main itself must not print");
    want(c > 31 || c == '\n', "thread %d prints the character number %d, want a letter", me, c);
    if (c != '\n' && c != ' ')
        note('o', 0, (char)c);
    return c;
}

static int note_print(const char *format, ...)
{
    char text[100];
    va_list args;

    va_start(args, format);
    int n = vsnprintf(text, sizeof text, format, args);
    va_end(args);
    for (int i = 0; i < n && i < 99; i++)
        note_letter(text[i]);
    return n;
}

int pthread_create(pthread_t *t, const pthread_attr_t *attr, void *(*start)(void *), void *arg)
{
    (void)attr;
    want(nthreads < 8, "too many threads: want 3");
    want(t && start, "pthread_create needs the address of threads[i] and the function");
    *t = nthreads;
    thread[nthreads].start = start;
    thread[nthreads++].arg = arg;
    return 0;
}

int pthread_join(pthread_t t, void **result)
{
    (void)result;
    want(nthreads == 3, "main waits for a thread when only %d threads were started: they cannot take turns", nthreads);
    want(t >= 0 && t < nthreads, "pthread_join needs the thread itself, threads[i]");
    joined[t] = 1;
    return 0;
}

#define sem_wait note_wait
#define sem_post note_post
#define printf note_print
#undef putchar
#define putchar note_letter
#define main answer_main
#include "answer.c"
#undef main
#undef printf
#undef putchar
#undef sem_post
#undef sem_wait

static const char *after(void)
{
    static char text[240];
    if (nout == 0)
        return "nothing was printed yet";
    snprintf(text, sizeof text, "printed so far: %.*s", nout, out);
    return text;
}

static void play(unsigned seed)
{
    int start[N];
    for (int i = 0; i < N; i++)
        start[i] = turn[i].value;
    memset(at, 0, sizeof at);
    nout = 0;
    srand(seed);

    while (1) {
        int ready[8], n = 0, left = 0;
        for (int i = 0; i < nthreads; i++) {
            if (at[i] == nsteps[i])
                continue;
            left++;
            if (steps[i][at[i]].what != 'w' || steps[i][at[i]].sem->value > 0)
                ready[n++] = i;
        }
        if (left == 0)
            break;
        want(n, "%s, then all threads sleep in sem_wait forever", after());
        int i = ready[rand() % n];
        struct step *s = &steps[i][at[i]++];
        if (s->what == 'w')
            s->sem->value--;
        if (s->what == 'p')
            s->sem->value++;
        if (s->what == 'o') {
            char ok = (char)('A' + nout % N);
            want(s->letter == ok, "%s, now thread %d prints %c, want %c", after(), i, s->letter, ok);
            out[nout++] = s->letter;
        }
    }
    want(nout == N * ROUNDS, "%d letters are printed, want %d", nout, N * ROUNDS);
    for (int i = 0; i < N; i++)
        turn[i].value = start[i];
}

int main(void)
{
    for (int i = 0; i < N; i++)
        turn[i].value = -1;
    answer_main();

    want(nthreads == 3, "%d threads were started, want 3", nthreads);
    for (int i = 0; i < N; i++)
        want(joined[i], "main returns before thread %d ends, and that kills it: pthread_join", i);
    for (int i = 0; i < N; i++)
        want(turn[i].value != -1, "turn[%d] was never initialized: sem_init", i);

    for (me = 0; me < nthreads; me++)
        thread[me].start(thread[me].arg);
    for (int i = 0; i < nthreads; i++)
        for (int k = 0; k < nsteps[i]; k++)
            want(steps[i][k].what == 'o' || (steps[i][k].sem >= turn && steps[i][k].sem < turn + N),
                 "thread %d uses a semaphore outside turn[0..2]: %% N is missing?", i);
    for (unsigned seed = 1; seed <= 300; seed++)
        play(seed);
    return 0;
}
