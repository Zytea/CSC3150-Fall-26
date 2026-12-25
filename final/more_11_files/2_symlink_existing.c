/*
 * 11.2  symlink needs an existing target           (Project 4, Task 2, changed)
 *
 * uint64 sys_symlink(void)
 *     symlink(target, path): argument 0 is target, argument 1 is path.
 *     Make a new inode of type T_SYMLINK at path; its data is the string target.
 *     Changed rule: target must exist (look it up once, do not follow it).
 *     Return 0, or -1 on failure:
 *       - an argument cannot be read
 *       - target is missing
 *       - path exists already
 *
 * Given (kernel/sysfile.c, fs.c, log.c, syscall.c):
 *     int argstr(int n, char *buf, int max)        length of the string, or -1
 *     void begin_op(void);                         around every disk operation
 *     void end_op(void);                           around every disk operation
 *     struct inode *namei(char *path)              inode, NOT locked, or 0
 *     void iput(struct inode *ip)            drop the reference of an unlocked inode
 *     struct inode *create(char *path, short type, short major, short minor)
 *         - new inode, LOCKED, or 0
 *     int writei(struct inode *ip, int user_src, uint64 src, uint off, uint n)
 *         - bytes written
 *         - user_src 0 = kernel
 *     void iunlockput(struct inode *ip)            unlock, then drop the reference
 *
 * Solution: 2_symlink_existing_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 11.2
 */
#include "sysfile.h"

uint64 sys_symlink(void)
{
    // TODO
    char target[MAXPATH], path[MAXPATH];
    struct inode *ip;
    int n;

    if((n = argstr(0, target, MAXPATH)) < 0) return -1;
    if(argstr(1, path, MAXPATH) < 0) return -1;

    begin_op();

    ip = namei(target);
    if (ip == 0) {
        end_op();
        return -1;
    }

    iput(ip);
    ip = create(path, T_SYMLINK,0,0);
    if (ip == 0) {
        end_op();
        return -1;
    }

    writei(ip,0,(uint64)target, 0,n);
    iunlockput(ip);
    end_op();
    return 0;

}
