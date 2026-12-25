#include "process.h"
#define exit child_exit
#define _exit child_exit
#include "answer.c"
#undef exit
#undef _exit

static void want_all(const char *text)
{
    want(strcmp(written, text) == 0, "%s: \"%s\" was read in pieces, but \"%s\" was written", now, text, written);
}

int main(void)
{
    const char *text = "Hello, world!";   // the last piece is 1 byte
    int got = 0;

    process("copy(in.txt, out.txt), in.txt does not exist", 0);
    open_fails = 1;
    RUN(got = copy("in.txt", "out.txt"));
    want(got == -1, "%s: want -1, got %d", now, got);
    want(count_fds(TARGET) == 0, "%s: out.txt is open and was emptied: first check in", now);

    process("copy(in.txt, out.txt)", 0);
    incoming = text;
    written[0] = 0;
    RUN(got = copy("in.txt", "out.txt"));
    want_all(text);
    want(count_fds(SOURCE) == 0, "%s: in.txt is still open at the end: close(in)", now);
    want(count_fds(TARGET) == 0, "%s: out.txt is still open at the end: close(out)", now);
    want(got == 0, "%s: want 0, got %d", now, got);

    process("serve_client", 0);
    fds[5] = CLIENT;
    incoming = text;
    written[0] = 0;
    RUN(serve_client(5));
    want_all(text);

    process("server, the child for a client", 1);
    fds[3] = LISTENER;
    clients = 3;
    incoming = text;
    written[0] = 0;
    RUN(server(3));
    want(forks, "%s: no child was made: fork is missing", now);
    want(how != RETURNED, "%s: it must end with exit", now);
    want(count_fds(LISTENER) == 0, "%s: it still has the listening socket: close(listener)", now);
    want(nwritten, "%s: it did not serve the client", now);
    want_all(text);
    want(code == 0, "%s: it must exit with code 0, not %d", now, code);

    process("server, the parent", 0);
    fds[3] = LISTENER;
    clients = 3;
    incoming = text;
    RUN(server(3));
    want(accepts > 3, "%s: after 1 client it must go back to accept", now);
    want(forks == 3, "%s: 3 clients came, but %d children were made", now, forks);
    want(reads == 0, "%s: it serves the client itself: only the child does that", now);
    want(waits == 0, "%s: it waits for the child, so the next client waits too", now);
    return 0;
}
