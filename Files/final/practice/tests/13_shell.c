#include "process.h"
#define exit child_exit
#define _exit child_exit
#include "answer.c"
#undef exit
#undef _exit

static char *ls[] = {"ls", "-l", NULL};

static int call(int file)
{
    return file ? run_to_file(ls, "out.txt") : run(ls);
}

static void try(int file)
{
    int got = 0;

    process(file ? "ls -l > out.txt, the child" : "ls -l, the child", 1);
    RUN(call(file));
    want(how != RETURNED || forks, "%s: no child was made: fork is missing", now);
    want(how != RETURNED, "%s: it returns to the shell, so now there are two shells. "
         "It must call execvp, then exit", now);
    want(how == BECAME, "%s: it ends, but it never became the command: execvp", now);
    want(program == ls, "%s: execvp needs the whole array args", now);
    want(fds[0] == KEYBOARD, "%s: fd 0 must stay the keyboard, it is %s", now, thing[fds[0]]);
    if (file) {
        want(count_fds(TARGET), "%s: the file is not open when the command starts", now);
        want(fds[1] == TARGET, "%s: the command prints to fd 1, and that is still %s", now, thing[fds[1]]);
        want(count_fds(TARGET) == 1, "%s: the file is open twice: close the first fd after dup2", now);
    }
    want(fds[2] == SCREEN, "%s: fd 2 must stay the screen", now);

    process(file ? "ls -l > out.txt, the child, execvp fails" : "ls -l, the child, execvp fails", 1);
    exec_fails = 1;
    RUN(call(file));
    want(how != RETURNED, "%s: it returns to the shell, so now there are two shells: exit is missing", now);
    want(code == 1, "%s: it must exit with code 1, not %d", now, code);

    for (int c = 0; c <= 3; c += 3) {
        process(file ? "ls -l > out.txt, the parent" : "ls -l, the parent", 0);
        exit_code = c;
        RUN(got = call(file));
        want(forks == 1, "%s: one child is enough, fork was called %d times", now, forks);
        want(waits > 0, "%s: it does not wait for the child", now);
        want(got != c << 8 || c == 0, "%s: it returns status itself (%d), the exit code is inside: WEXITSTATUS", now, got);
        want(got == c, "%s: the command exits with code %d, but %d is returned", now, c, got);
        want(fds[1] == SCREEN, "%s: the output of the shell itself goes to the file: only the child calls dup2", now);
        want(count_fds(TARGET) == 0, "%s: the shell keeps the file open", now);
    }

    process(file ? "ls -l > out.txt, fork fails" : "ls -l, fork fails", 0);
    fork_fails = 1;
    RUN(got = call(file));
    want(got == -1, "%s: want -1, got %d", now, got);
}

int main(void)
{
    try(0);
    try(1);
    return 0;
}
