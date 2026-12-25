/*
 * Question 14: a pipe between two programs       (Lec 6)
 *
 * pipeline(a, b) runs  a | b : what a prints, b reads.
 *
 *     a --> fd[1]  the pipe  fd[0] --> b
 *
 * b sees the end of its input only when EVERY fd of the write end is
 * closed, in all processes.
 *
 * Given:
 *   int pipe(int fd[2]); makes fd[0], the read end, and fd[1], the write end
 *   pid_t fork(void);    0 in the child. It gets a copy of all fds
 *   int dup2(int from, int to);
 *                        fd to now means the same as fd from
 *   int close(int fd);
 *   int execvp(char *file, char *argv[]);
 *                        become this program. Returns only on failure
 *   pid_t wait(int *status);
 *                        sleep until a child ends. NULL: no status needed
 *   STDIN_FILENO         fd 0, where a program reads
 *   STDOUT_FILENO        fd 1, where a program prints
 */
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

void pipeline(char *a[], char *b[])
{
    int fd[2];

//{
    // 1. make the pipe before the children
    «pipe(fd)»;

    // 2. child 1: fd 1 becomes the write end. Then close both fds of the
    //    pipe and become a. If that fails: exit with code 1
    if («fork() == 0») {
        «dup2(fd[1], STDOUT_FILENO)»;
        «close(fd[0])»;
        «close(fd[1])»;
        «execvp(a[0], a)»;
        «exit(1)»;
    }

    // 3. child 2: fd 0 becomes the read end. The rest is the same, with b
    if (fork() == 0) {
        «dup2(fd[0], STDIN_FILENO)»;
        close(fd[0]);
        «close(fd[1])»;
        «execvp(b[0], b)»;
        exit(1);
    }

    // 4. the parent closes both fds of the pipe
    «close(fd[0])»;
    «close(fd[1])»;

    // 5. it waits for both children
    «wait(NULL)»;
    «wait(NULL)»;
//}
}
