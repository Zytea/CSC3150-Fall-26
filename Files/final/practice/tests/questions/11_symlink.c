/*
 * Question 11: create a symbolic link            (Homework 4)
 *
 * symlink(target, path) makes a new file at path, of type T_SYMLINK.
 * Its data is the string target. target need not exist.
 * Return 0, or -1 on failure (for example, path exists already).
 *
 * Given:
 *   int argstr(int i, char *buf, int max);
 *                        copy argument i into buf: its length, or -1
 *   void begin_op(void);  void end_op(void);
 *                        around every change of the disk
 *   struct inode *create(char *path, short type, short major, short minor);
 *                        the new inode, already LOCKED, or 0
 *   int writei(struct inode *ip, int user_src, uint64 src, uint off, uint n);
 *                        bytes written. user_src = 0: src is kernel memory
 *   void iunlockput(struct inode *ip);
 *                        unlock the inode and let it go
 */
#include "sysfile.h"

uint64 sys_symlink(void)
{
    char target[MAXPATH], path[MAXPATH];
    struct inode *ip;
    int n;

//{
    // 1. get target (argument 0) and path (argument 1). Failed: return -1
    n = «argstr(0, target, MAXPATH)»;
    if («n < 0»)
        return -1;
    if («argstr(1, path, MAXPATH) < 0»)
        return -1;

    // 2. begin the disk operation
    «begin_op()»;

    // 3. create the inode. Failed: end the operation, return -1
    ip = create(path, «T_SYMLINK», 0, 0);
    if (ip == 0) {
        «end_op()»;
        return -1;
    }

    // 4. write target into it. Failed: let the inode go, end, return -1
    if (writei(ip, 0, «(uint64)target», 0, «n») != n) {
        «iunlockput(ip)»;
        «end_op()»;
        return -1;
    }

    // 5. let the inode go, end the operation, return 0
    «iunlockput(ip)»;
    «end_op()»;
    return 0;
//}
}
