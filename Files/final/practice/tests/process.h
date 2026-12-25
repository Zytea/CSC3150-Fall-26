// the pretend kernel behind fake/unistd.h. One run of the answer is one
// process: the parent, or the child that its fork number `child` makes
#include "fail.h"
#include <fcntl.h>
#include <setjmp.h>
#include <sys/socket.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *now = "";              // what the test is doing, for messages

enum thing { CLOSED, KEYBOARD, SCREEN, SOURCE, TARGET, READ_END, WRITE_END, LISTENER, CLIENT };
static const char *const thing[] = {"closed", "the keyboard", "the screen", "the file to read",
    "the file", "the read end of the pipe", "the write end of the pipe", "the listening socket", "the client"};

#define NFDS 16
static int fds[NFDS];                     // the fd table of this process
static int child, in_child;               // in_child: fork has returned 0
static int forks, waits;
static int fork_fails, exec_fails, open_fails;
static int exec_failed;                   // execvp was called and has failed
static int needs_pipe;                    // this question makes a pipe before fork
static int exit_code;                     // the children end with this code
static void (*on_wait)(void);

static jmp_buf over;                      // the process ends:
static enum { RETURNED, BECAME, EXITED, WAITING } how;
static char *const *program;              // it became this program
static int code;                          // it exited with this code

static const char *incoming = "";         // what read gets, at most piece bytes a time
static int piece = 3, last_read;
static char written[256];                 // what write sent
static int nwritten, reads, accepts, clients;

static void process(const char *text, int who)
{
    now = text;
    child = who;
    in_child = forks = waits = reads = accepts = nwritten = last_read = 0;
    fork_fails = exec_fails = open_fails = exec_failed = exit_code = 0;
    memset(fds, 0, sizeof fds);
    fds[0] = KEYBOARD;
    fds[1] = fds[2] = SCREEN;
    program = 0;
}

#define RUN(call) do { how = RETURNED; if (setjmp(over) == 0) { call; } } while (0)

__attribute__((noreturn)) static void end(int way)
{
    how = way;
    longjmp(over, 1);
}

static int new_fd(int what)               // the lowest free number
{
    for (int fd = 0; fd < NFDS; fd++) {
        if (fds[fd] == CLOSED) {
            fds[fd] = what;
            return fd;
        }
    }
    fail("%s: too many open fds: close is missing", now);
}

// after a failed execvp the child may only call exit
static void alive(void)
{
    want(!exec_failed, "%s: the child goes on after execvp failed: exit is missing", now);
}

static int is_open(int fd)
{
    return fd >= 0 && fd < NFDS && fds[fd] != CLOSED;
}

static int count_fds(int what)
{
    int n = 0;
    for (int fd = 0; fd < NFDS; fd++)
        n += fds[fd] == what;
    return n;
}

pid_t fork(void)
{
    alive();
    want(!in_child, "%s: the child makes another child: it must end before that (execvp, exit)", now);
    want(!needs_pipe || count_fds(READ_END), "%s: pipe must come before fork, else the children do not share it", now);
    want(++forks < 10, "%s: fork is called again and again", now);
    if (fork_fails)
        return -1;
    if (forks == child) {
        in_child = 1;
        return 0;
    }
    return 100 + forks;
}

int execvp(const char *file, char *const argv[])
{
    want(forks, "%s: execvp without fork: the shell itself becomes the program and is gone", now);
    want(in_child, "%s: the parent calls execvp: the shell itself becomes the program and is gone", now);
    want(file && argv && argv[0] && strcmp(file, argv[0]) == 0,
         "%s: execvp needs the program's name (element 0) and the whole array", now);
    if (exec_fails) {
        exec_failed = 1;
        return -1;
    }
    program = argv;
    end(BECAME);
    return -1;
}

__attribute__((noreturn)) static void child_exit(int value)    // exit and _exit in the answer
{
    want(in_child, "%s: the parent calls exit: the shell is gone", now);
    code = value;
    end(EXITED);
}

pid_t wait(int *status)
{
    alive();
    want(!in_child, "%s: the child calls wait, but it has no children", now);
    want(!fork_fails, "%s: there is no child to wait for", now);
    want(forks, "%s: wait comes before fork", now);
    if (waits == forks)
        return -1;
    if (on_wait)
        on_wait();
    waits++;
    if (status)
        *status = exit_code << 8;
    return 100 + waits;
}

pid_t waitpid(pid_t pid, int *status, int options)
{
    want(pid == -1 || (pid > 100 && pid <= 100 + forks), "%s: waitpid needs the PID that fork returned", now);
    want(options == 0, "%s: waitpid: options must be 0 to sleep", now);
    return wait(status);
}

int open3(const char *path, int flags, int mode)
{
    int writes = (flags & 3) != O_RDONLY;

    want(path, "%s: open without a file name", now);
    want(!(flags & O_CREAT) || (mode & 0600) == 0600, "%s: open: a new file needs permissions, like 0644", now);
    if (strcmp(path, "in.txt") == 0) {
        want(!writes && !(flags & (O_CREAT | O_TRUNC)), "%s: open this file only for reading: O_RDONLY", now);
        return open_fails ? -1 : new_fd(SOURCE);
    }
    want(strcmp(path, "out.txt") == 0, "%s: open the wrong file: %s", now, path);
    want(writes, "%s: open the output file for writing: O_WRONLY", now);
    want(flags & O_CREAT, "%s: the output file may not exist yet: O_CREAT is missing", now);
    want(flags & O_TRUNC, "%s: old text stays in the output file: O_TRUNC is missing", now);
    return new_fd(TARGET);
}

int open2(const char *path, int flags)
{
    want(!(flags & O_CREAT), "%s: open with O_CREAT needs a third argument, the permissions: 0644", now);
    return open3(path, flags, 0);
}

int close(int fd)
{
    alive();
    want(is_open(fd), "%s: close(%d), but fd %d is not open", now, fd, fd);
    fds[fd] = CLOSED;
    return 0;
}

int dup2(int from, int to)
{
    want(is_open(from), "%s: dup2(%d, %d), but fd %d is not open", now, from, to, from);
    want(to >= 0 && to < NFDS, "%s: dup2(%d, %d): bad fd", now, from, to);
    fds[to] = fds[from];
    return to;
}

int dup(int from)
{
    want(is_open(from), "%s: dup(%d), but fd %d is not open", now, from, from);
    return new_fd(fds[from]);
}

int pipe(int fd[2])
{
    want(fd, "%s: pipe needs the array fd", now);
    want(!in_child, "%s: a pipe made after fork is not shared: pipe comes first", now);
    fd[0] = new_fd(READ_END);
    fd[1] = new_fd(WRITE_END);
    return 0;
}

int accept(int listener, void *address, void *length)
{
    (void)address;
    (void)length;
    want(!in_child, "%s: the child goes back to accept: exit is missing", now);
    want(is_open(listener) && fds[listener] == LISTENER, "%s: accept needs the listening socket", now);
    want(count_fds(CLIENT) == 0, "%s: the parent still has the fd of the last client: close is missing", now);
    if (++accepts > clients)
        end(WAITING);
    return new_fd(CLIENT);
}

ssize_t read(int fd, void *buf, size_t size)
{
    want(is_open(fd), "%s: read from fd %d, but it is not open", now, fd);
    want(fds[fd] == SOURCE || fds[fd] == CLIENT, "%s: read from %s", now, thing[fds[fd]]);
    want(size > 0, "%s: read with size 0", now);
    reads++;
    last_read = (int)strlen(incoming);
    if (last_read > piece)
        last_read = piece;
    if (last_read > (int)size)
        last_read = (int)size;
    memcpy(buf, incoming, last_read);
    incoming += last_read;
    return last_read;
}

ssize_t write(int fd, const void *buf, size_t n)
{
    want(is_open(fd), "%s: write to fd %d, but it is not open", now, fd);
    want(fds[fd] == TARGET || fds[fd] == CLIENT, "%s: write to %s", now, thing[fds[fd]]);
    want(reads, "%s: write before read", now);
    want(n == (size_t)last_read, "%s: read got %d bytes, write sends %u", now, last_read, (unsigned)n);
    want(nwritten + n < sizeof written, "%s: the loop never ends", now);
    memcpy(written + nwritten, buf, n);
    nwritten += (int)n;
    written[nwritten] = 0;
    return (ssize_t)n;
}
