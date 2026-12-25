/*
 * Question 13: the shell runs a command          (Lec 4, 5)
 *
 * args is the command: {"ls", "-l", NULL}.
 *
 * run          runs it and waits for it:       ls -l
 * run_to_file  the same, output to a file:     ls -l > out.txt
 * Both return the exit code of the command, or -1 if fork fails.
 *
 * Given:
 *   pid_t fork(void);    0 in the child, the child's PID in the parent,
 *                        -1 on failure
 *   int execvp(char *file, char *argv[]);
 *                        become this program. Returns only on failure
 *   void exit(int code); end this process
 *   pid_t wait(int *status);
 *                        sleep until a child ends
 *   WEXITSTATUS(status)  the exit code in status
 *   int open(char *path, int flags, int mode);
 *                        returns an fd. O_WRONLY: for writing,
 *                        O_CREAT: create it, O_TRUNC: empty it.
 *                        mode of a new file: 0644
 *   int dup2(int from, int to);
 *                        fd to now means the same file as fd from
 *   int close(int fd);
 *   STDOUT_FILENO        fd 1, where every program prints
 */
#include <fcntl.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <unistd.h>

int run(char *args[])
{
    int status;

//{
    // 1. make a child, keep its PID. Failed: return -1
    pid_t pid = «fork()»;
    if («pid < 0»)
        return -1;

    // 2. in the child: become the command. If that fails: exit with code 1
    if («pid == 0») {
        «execvp(args[0], args)»;
        «exit(1)»;
    }

    // 3. the parent waits, then returns the exit code
    «wait(&status)»;
    return «WEXITSTATUS(status)»;
//}
}

int run_to_file(char *args[], char *path)
{
    int status;

    pid_t pid = fork();
    if (pid < 0)
        return -1;

    if (pid == 0) {
//{
        // 1. open path: for writing, create it, empty it
        int fd = open(path, «O_WRONLY | O_CREAT | O_TRUNC», 0644);

        // 2. fd 1 becomes this file, then fd is not needed any more
        «dup2(fd, STDOUT_FILENO)»;
        «close(fd)»;

        // 3. become the command. If that fails: exit with code 1
        «execvp(args[0], args)»;
        «exit(1)»;
//}
    }

//{
    // 4. the parent waits, then returns the exit code
    «wait(&status)»;
    return WEXITSTATUS(status);
//}
}
