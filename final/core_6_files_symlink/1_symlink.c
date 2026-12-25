/*
 * 6.1  create a symbolic link                       (Project 4, Task 2)
 *
 * uint64 sys_symlink(void)
 *     symlink(target, path): argument 0 is target, argument 1 is path.
 *     Make a new inode of type T_SYMLINK at path; its data is the string target.
 *     target need not exist.
 *     Return 0, or -1 on failure (an argument cannot be read, path exists already).
 *
 * Given (kernel/sysfile.c, fs.c, log.c, syscall.c):
 *     int argstr(int n, char *buf, int max)        length of the string, or -1
 *     void begin_op(void);                         around every disk operation
 *     void end_op(void);                           around every disk operation
 *     struct inode *create(char *path, short type, short major, short minor)
 *         - new inode, LOCKED, or 0
 *     int writei(struct inode *ip, int user_src, uint64 src, uint off, uint n)
 *         - bytes written
 *         - user_src 0 = kernel
 *     void iunlockput(struct inode *ip)            unlock, then drop the reference
 *
 * Solution: 1_symlink_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 6.1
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
    ip = create(path, T_SYMLINK, 0, 0);
    if (ip == 0) {
        end_op();
        return -1;
    }
    writei(ip,0, (uint64)target, 0, n);
    iunlockput(ip);
    end_op();
    return 0;


    
    


}
