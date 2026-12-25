/* 6.2 solution: open follows symbolic links */
#include "sysfile.h"

uint64 sys_open(void)
{
    char path[MAXPATH];
    struct inode *ip;
    int omode, n, links;

    argint(1, &omode);
    if (argstr(0, path, MAXPATH) < 0)
        return -1;

    begin_op();
    ip = namei(path);       // not locked
    if (ip == 0) {
        end_op();
        return -1;
    }
    ilock(ip);

    links = 0;              // links followed
    while (ip->type == T_SYMLINK && (omode & O_NOFOLLOW) == 0) {
        if (links == 10) {  // this is the 11th
            iunlockput(ip);
            end_op();
            return -1;
        }
        links++;
        n = readi(ip, 0, (uint64)path, 0, MAXPATH - 1);  // room for '\0'
        path[n] = 0;        // the data has no '\0'
        iunlockput(ip);     // done with the link

        ip = namei(path);   // its target, not locked
        if (ip == 0) {
            end_op();
            return -1;
        }
        ilock(ip);
    }
    return open_fd(ip);     // unlocks ip, end_op
}
