#define OWN_FD
#include "29_kfile_fake.h"
#include "answer.c"
#include <signal.h>
#include <stdlib.h>

static void out_of_range(int sig)       // ofile[fd] read before the range check
{
    (void)sig;
    printf("argfd(%d): rule 1: check 0 <= fd < NOFILE before reading ofile[fd]\n", 1 << 30);
    fflush(stdout);
    _Exit(1);
}

static void callfd(int fd, int want_r, struct file *want_f)
{
    int got_fd = -7;
    struct file *got_f = (struct file *)1;
    args[0] = fd;
    int r = argfd(0, &got_fd, &got_f);
    want(r == want_r, "%s: argfd(%d): want %d, got %d", now, fd, want_r, r);
    if (r == 0) {
        want(got_fd == fd, "%s: argfd: *pfd must be the descriptor %d, got %d", now, fd, got_fd);
        want(got_f == want_f, "%s: argfd: *pf must be p->ofile[fd]", now);
    }
    args[0] = fd;
    want(argfd(0, 0, 0) == want_r, "%s: argfd(0, 0, 0): pfd and pf may be 0", now);
}

int main(void)
{
    fresh("argfd");
    struct file *f = xopen(3, 0, O_RDONLY);
    callfd(3, 0, f);
    callfd(4, -1, 0);
    callfd(-1, -1, 0);
    callfd(NOFILE, -1, 0);
    callfd(NOFILE - 1, -1, 0);
    signal(SIGSEGV, out_of_range);
    callfd(1 << 30, -1, 0);                     // far outside ofile: a read there crashes
    callfd(-(1 << 30), -1, 0);
    signal(SIGSEGV, SIG_DFL);

    fresh("dup of fd 3 (foo.txt, slots 0, 1, 2 taken)");
    xopen(0, 1, O_RDONLY);
    xopen(1, 1, O_RDONLY);
    xopen(2, 1, O_RDONLY);
    f = xopen(3, 0, O_RDONLY);
    args[0] = 3;
    int r = (int)sys_dup();
    want(r == 4, "%s: want the lowest free descriptor 4, got %d", now, r);
    want(proc.ofile[4] == f, "%s: ofile[4] must point to the SAME struct file", now);
    want(f->ref == 2, "%s: ref must be 2 after dup, got %d", now, f->ref);
    consistent();
    // the deck's reads: read 100 through fd 3, then 100 through fd 4: one shared position
    char buf[101];
    fileread(proc.ofile[3], (uint64)buf, 100);
    fileread(proc.ofile[4], (uint64)buf, 100);
    want(f->off == 200, "%s: position after two reads of 100 must be 200", now);

    fresh("dup fills a hole: fd 0 is free");
    xopen(1, 1, O_RDONLY);
    f = xopen(2, 0, O_RDONLY);
    args[0] = 2;
    r = (int)sys_dup();
    want(r == 0, "%s: want the lowest free descriptor 0, got %d", now, r);
    consistent();

    fresh("dup of a descriptor that is not open");
    xopen(3, 0, O_RDONLY);
    args[0] = 5;
    r = (int)sys_dup();
    want(r == -1, "%s: want -1, got %d", now, r);
    args[0] = 99;
    r = (int)sys_dup();
    want(r == -1, "%s: fd 99: want -1, got %d", now, r);
    consistent();

    fresh("dup when all NOFILE slots are taken");
    f = xopen(0, 0, O_RDONLY);
    for (int fd = 1; fd < NOFILE; fd++) {
        proc.ofile[fd] = f;
        f->ref++;
        inodes[0].ref += 0;
    }
    args[0] = 0;
    r = (int)sys_dup();
    want(r == -1, "%s: want -1, got %d", now, r);
    want(f->ref == NOFILE, "%s: a failed dup must not change ref (ref %d)", now, f->ref);

    fresh("argfd(1, ...): the descriptor is argument 1; fd 15 open");
    xopen(3, 0, O_RDONLY);
    struct file *last = xopen(15, 1, O_RDONLY);
    args[0] = 3;
    args[1] = 15;
    int gfd = -7;
    struct file *gf = 0;
    r = argfd(1, &gfd, &gf);
    want(r == 0 && gfd == 15 && gf == last, "%s: argfd(n, ...) reads argument n, not 0", now);

    fresh("dup when only slot 15 is free");
    f = xopen(0, 0, O_RDONLY);
    for (int fd = 1; fd < NOFILE - 1; fd++) {
        proc.ofile[fd] = f;
        f->ref++;
    }
    args[0] = 0;
    r = (int)sys_dup();
    want(r == 15, "%s: the scan reaches NOFILE - 1: want 15, got %d", now, r);
    return 0;
}
