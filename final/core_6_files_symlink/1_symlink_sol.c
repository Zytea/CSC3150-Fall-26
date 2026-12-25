/* 6.1 solution: create a symbolic link */
#include "sysfile.h"

uint64 sys_symlink(void)
{
    char target[MAXPATH], path[MAXPATH];
    struct inode *ip;
    int n;

    n = argstr(0, target, MAXPATH);       // target's length
    if (n < 0)
        return -1;
    if (argstr(1, path, MAXPATH) < 0)
        return -1;

    begin_op();
    ip = create(path, T_SYMLINK, 0, 0);   // locked
    if (ip == 0) {                        // path exists
        end_op();
        return -1;
    }
    writei(ip, 0, (uint64)target, 0, n);  // n bytes: no '\0'
    iunlockput(ip);
    end_op();
    return 0;
}
