// print_letter(id) runs in one thread; while it sleeps, the driver plays the
// other two threads, one turn per wake-up
#include "locks.h"
#include <stdarg.h>

extern int turn;                         // defined in answer.c

static char out[200];
static int nout, me, slept, signals;
static int turn_at_wake = -1;

static int note_print(const char *format, ...)
{
    char text[100];
    va_list args;

    want(turn == me, "%s: it prints, but it is not its turn: after a wake-up, check turn again"
         " (while, not if)", now);
    va_start(args, format);
    int n = vsnprintf(text, sizeof text, format, args);
    va_end(args);
    for (int i = 0; i < n && i < 99; i++)
        if (text[i] != '\n' && text[i] != ' ' && nout < 199)
            out[nout++] = text[i];
    out[nout] = 0;
    return n;
}

static int note_signal(pthread_cond_t *c)
{
    signals++;
    return pthread_cond_signal(c);
}

static int note_broadcast(pthread_cond_t *c);

// main is given and never runs here
int pthread_create(pthread_t *t, const pthread_attr_t *attr, void *(*start)(void *), void *arg)
{
    (void)t, (void)attr, (void)start, (void)arg;
    return 0;
}

int pthread_join(pthread_t t, void **result)
{
    (void)t, (void)result;
    return 0;
}

#define printf note_print
#define pthread_cond_signal note_signal
#define pthread_cond_broadcast note_broadcast
#define main answer_main
#include "answer.c"
#undef main
#undef pthread_cond_broadcast
#undef pthread_cond_signal
#undef printf

static int note_broadcast(pthread_cond_t *c)
{
    turn_at_wake = turn;
    return pthread_cond_broadcast(c);
}

static void the_others(void *on)
{
    want(on == &turn_changed, "%s: wait on turn_changed", now);
    want(turn != me, "%s: it waits, but it is its turn", now);
    if (++slept == 1)
        return;                           // woken too early: nothing changed
    out[nout++] = (char)('A' + turn);     // the thread whose turn it is prints
    out[nout] = 0;
    turn = (turn + 1) % N;
}

int main(void)
{
    char want_out[] = "ABCABCABCABC";
    static char text[80];

    for (me = 0; me < N; me++) {
        snprintf(text, sizeof text, "print_letter(%d), thread 0 begins", me);
        memset(&m, 0, sizeof m);
        memset(&turn_changed, 0, sizeof turn_changed);
        pthread_mutex_init(&m, 0);
        pthread_cond_init(&turn_changed, 0);
        turn = 0;
        nout = slept = signals = 0;
        out[0] = 0;
        guard(&turn, sizeof turn);
        start(text);
        others = the_others;
        int id = me;
        print_letter(&id);
        finish();
        want(signals == 0, "%s: signal wakes one thread, maybe the wrong one: broadcast", now);
        want(turn_changed.broadcasts == ROUNDS, "%s: broadcast once per letter, %d times seen",
             now, turn_changed.broadcasts);
        want(turn_at_wake == (me + 1) % N, "%s: change turn first, then broadcast", now);
        want(me == 0 || slept > 1, "%s: after a wake-up, check turn again (while, not if)", now);
        while (nout < N * ROUNDS && turn != me) {     // the others finish their rounds
            out[nout++] = (char)('A' + turn);
            turn = (turn + 1) % N;
        }
        out[nout] = 0;
        want(strcmp(out, want_out) == 0, "%s: the output is %s, want %s", now, out, want_out);
    }
    return 0;
}
