// a pretend kernel for processes, files, pipes and sockets: every call is checked
#ifndef FAKE_UNISTD_H
#define FAKE_UNISTD_H
#include <stddef.h>
#include <sys/types.h>

#define STDIN_FILENO 0
#define STDOUT_FILENO 1
#define STDERR_FILENO 2

// a macro: MinGW's built-in fork is int fork(void), but its pid_t is 64 bits
#define fork fake_fork
pid_t fork(void);
int execvp(const char *file, char *const argv[]);
int pipe(int fd[2]);
int dup(int from);
int dup2(int from, int to);
int close(int fd);
ssize_t read(int fd, void *buf, size_t size);
ssize_t write(int fd, const void *buf, size_t n);
#endif
