#include "process.h"
#define exit child_exit
#define _exit child_exit
#include "answer.c"
#undef exit
#undef _exit

static char *ls[] = {"ls", "-l", NULL};
static char *wc[] = {"wc", "-l", NULL};

static void parent_waits(void)
{
    want(forks == 2, "%s: wait comes before the second fork: a full pipe stops ls forever", now);
    want(count_fds(WRITE_END) == 0,
         "%s: wait, but the parent's write end fd[1] is open: wc never sees the end of its input", now);
}

static void try_child(int k, char **me, const char *text)
{
    process(text, k);
    RUN(pipeline(ls, wc));
    want(how != RETURNED || forks >= k, "%s: only %d fork calls, two children are needed", now, forks);
    want(how != RETURNED, "%s: it goes on like the parent: it must call execvp, then exit", now);
    want(how == BECAME, "%s: it ends, but it never became %s: execvp", now, me[0]);
    want(program == me, "%s: it must become %s, not %s", now, me[0], program[0]);
    if (k == 1) {
        want(count_fds(WRITE_END), "%s: it has no write end any more: dup2 comes before close", now);
        want(fds[1] == WRITE_END, "%s: it prints to fd 1, that must be the write end fd[1], it is %s", now, thing[fds[1]]);
        want(fds[0] == KEYBOARD, "%s: fd 0 must stay the keyboard, it is %s", now, thing[fds[0]]);
        want(count_fds(READ_END) == 0, "%s: it still has the read end open: close(fd[0])", now);
        want(count_fds(WRITE_END) == 1, "%s: the write end is open twice: close(fd[1]) after dup2", now);
    } else {
        want(count_fds(READ_END), "%s: it has no read end any more: dup2 comes before close", now);
        want(fds[0] == READ_END, "%s: it reads fd 0, that must be the read end fd[0], it is %s", now, thing[fds[0]]);
        want(fds[1] == SCREEN, "%s: fd 1 must stay the screen, it is %s", now, thing[fds[1]]);
        want(count_fds(WRITE_END) == 0, "%s: its own write end is open, so it never sees the end: close(fd[1])", now);
        want(count_fds(READ_END) == 1, "%s: the read end is open twice: close(fd[0]) after dup2", now);
    }

    process(k == 1 ? "ls -l | wc -l, child 1, execvp fails" : "ls -l | wc -l, child 2, execvp fails", k);
    exec_fails = 1;
    RUN(pipeline(ls, wc));
    want(how == EXITED, "%s: exit is missing", now);
    want(code == 1, "%s: it must exit with code 1, not %d", now, code);
}

int main(void)
{
    needs_pipe = 1;
    try_child(1, ls, "ls -l | wc -l, child 1");
    try_child(2, wc, "ls -l | wc -l, child 2");

    process("ls -l | wc -l, the parent", 0);
    on_wait = parent_waits;
    RUN(pipeline(ls, wc));
    want(forks == 2, "%s: two children are needed, fork was called %d times", now, forks);
    want(count_fds(WRITE_END) == 0, "%s: its write end is still open: close(fd[1])", now);
    want(count_fds(READ_END) == 0, "%s: its read end is still open: close(fd[0])", now);
    want(waits == 2, "%s: two children, so wait twice, not %d times", now, waits);
    return 0;
}
