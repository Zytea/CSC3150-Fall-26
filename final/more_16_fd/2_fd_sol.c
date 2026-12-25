/* 16.2 solution: argfd, fdalloc, sys_dup */
#include "file.h"

int argfd(int n, int *pfd, struct file **pf)
{
    int fd;
    struct file *f;

    argint(n, &fd);
    if (fd < 0 || fd >= NOFILE)
        return -1;  // out of range
    f = myproc()->ofile[fd];
    if (f == 0)
        return -1;  // not open

    if (pfd != 0)   // descriptor requested
        *pfd = fd;
    if (pf != 0)    // file requested
        *pf = f;
    return 0;
}

int fdalloc(struct file *f)
{
    struct proc *p = myproc();

    for (int fd = 0; fd < NOFILE; fd++) {  // lowest free slot
        if (p->ofile[fd] == 0) {
            p->ofile[fd] = f;
            return fd;
        }
    }
    return -1;                             // full
}

uint64 sys_dup(void)
{
    struct file *f;
    int fd;

    if (argfd(0, 0, &f) < 0)  // file only
        return -1;            // not open

    fd = fdalloc(f);
    if (fd < 0)
        return -1;            // full
    filedup(f);               // one more descriptor
    return fd;
}
