/*
 * 16.2  argfd, fdalloc, sys_dup                       (xv6 kernel/sysfile.c, Lec 5)
 *
 * int argfd(int n, int *pfd, struct file **pf): argument n is a file descriptor.
 *   - return -1 if it is out of [0, NOFILE) or not open
 *   - else:
 *       - store the descriptor in *pfd only if the pointer is not 0
 *       - store its struct file in *pf only if the pointer is not 0
 *       - return 0
 * int fdalloc(struct file *f): put f into the lowest free slot of the process's ofile[].
 *   - return that descriptor
 *   - return -1 if every slot is taken
 * uint64 sys_dup(void): dup(fd): a second descriptor for the same open file description.
 *   - return the new descriptor, or -1
 *
 * Given (file.h):
 *     struct proc *myproc(void)                    p->ofile[NOFILE]
 *     void argint(int n, int *ip)
 *     struct file *filedup(struct file *f)         f->ref++, returns f
 *
 * Solution: 2_fd_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 16.2
 */
#include "file.h"

int argfd(int n, int *pfd, struct file **pf)
{
    // TODO
    int fd;
    struct file *f;
    argint(n, &fd);

    if(fd < 0 || fd >= NOFILE) return -1;
    f = myproc()->ofile[fd];
    if (f == 0) return -1;
    if(pfd != 0) *pfd = fd;
    if(pf != 0) *pf = f;
    return 0;

}

int fdalloc(struct file *f)
{
    // TODO
    struct proc *p = myproc();
    for (int fd = 0; fd < NOFILE; fd++) {
        if (p->ofile[fd] ==0) {
            p->ofile[fd] = f;
            return fd; }
    }
    return -1;
    
}

uint64 sys_dup(void)
{
    // TODO
    struct file *f;
    int fd;
    if (argfd(0,0,&f)<0) return -1;
    fd = fdalloc(f);
    if(fd < 0) return -1;
    filedup(f);
    return fd;
}
