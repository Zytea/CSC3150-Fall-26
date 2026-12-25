/*
 * Question 22: copy a file, serve clients        (Lec 5, 6)
 *
 * copy          copies the file from into the file to. Return 0, or -1 if
 *               from cannot be opened.
 * serve_client  sends everything back that the client sends, until the
 *               client closes the connection.
 * server        makes one child per client. The parent does not wait for
 *               the child: it goes straight back to accept.
 *
 * Given:
 *   int open(char *path, int flags);
 *                        returns an fd, or -1. O_RDONLY: for reading,
 *                        O_WRONLY: for writing, O_CREAT: create it,
 *                        O_TRUNC: empty it
 *   int open(char *path, int flags, int mode);
 *                        with O_CREAT. mode of a new file: 0644
 *   int read(int fd, char *buf, int size);
 *                        returns how many bytes it got: 1 to size, or 0 at
 *                        the end (of the file, of the connection)
 *   int write(int fd, char *buf, int n);
 *                        writes the first n bytes of buf
 *   int close(int fd);
 *   int accept(int listener, NULL, NULL);
 *                        sleeps until a client connects. Returns a new fd,
 *                        only for this client
 *   pid_t fork(void);    0 in the child. It gets a copy of all fds
 */
#include <fcntl.h>
#include <stdlib.h>
#include <sys/socket.h>
#include <unistd.h>

#define SIZE 1024

int copy(char *from, char *to)
{
    char buf[SIZE];
    int n;

//{
    // 1. open from, only for reading. Failed: return -1
    int in = open(from, «O_RDONLY»);
    if («in < 0»)
        return -1;

    // 2. open to: for writing, create it, empty it
    int out = open(to, «O_WRONLY | O_CREAT | O_TRUNC», 0644);

    // 3. until the end of from: read a piece, write as many bytes as it got
    while ((n = «read(in, buf, SIZE)») > 0)
        «write(out, buf, n)»;

    // 4. close both files, return 0
    «close(in)»;
    «close(out)»;
    return 0;
//}
}

void serve_client(int conn)
{
    char buf[SIZE];
    int n;

//{
    // 1. until the client closes: read a piece, send it back
    while («(n = read(conn, buf, SIZE)) > 0»)
        «write(conn, buf, n)»;
//}
}

void server(int listener)
{
    while (1) {
//{
        // 1. wait for the next client
        int conn = «accept(listener, NULL, NULL)»;

        // 2. the child does not need listener. It serves the client, then
        //    it ends with code 0
        if («fork() == 0») {
            «close(listener)»;
            «serve_client(conn)»;
            «exit(0)»;
        }

        // 3. the parent does not need conn
        «close(conn)»;
//}
    }
}
