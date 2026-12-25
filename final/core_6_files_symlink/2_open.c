/*
 * 6.2  open follows symbolic links                     (Project 4, Task 2)
 *
 * uint64 sys_open(void)
 *     open(path, omode): argument 0 is path, argument 1 is omode.
 *     The data of a T_SYMLINK inode is the path of its target.
 *     Unless omode has O_NOFOLLOW:
 *       - go on to the target, which can be a link again
 *       - go on until the inode is not a link
 *     Return -1 if:
 *       - an 11th link would be followed (a cycle, or too long)
 *       - a path does not exist
 *     Else return open_fd(the locked inode).
 *
 * Given (kernel/sysfile.c, fs.c, log.c, syscall.c):
 *     void argint(int n, int *ip);
 *     int argstr(int n, char *buf, int max)
 *     void begin_op(void);
 *     void end_op(void);
 *     struct inode *namei(char *path)              inode, NOT locked, or 0
 *     void ilock(struct inode *ip);
 *     void iunlockput(struct inode *ip);
 *     int readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n)
 *         - bytes read
 *         - user_dst 0 = kernel
 *     int open_fd(struct inode *ip)                makes the fd, unlocks ip, end_op
 *
 * Solution: 2_open_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 6.2
 */
#include "sysfile.h"

uint64 sys_open(void)
{
    // TODO
    char path[MAXPATH];
    struct inode *ip;
    int omode, n, links;

    if(argstr(0, path, MAXPATH)<0) return -1;
    argint(1, &omode);
    
    begin_op();
    ip = namei(path);
    if (ip == 0) {
        end_op();
        return -1;
    }
    
    ilock(ip);
    links = 0;
    while(ip->type == T_SYMLINK && (omode & O_NOFOLLOW) == 0){
        if (links == 10) {
            iunlockput(ip);
            end_op();
            return -1;
        }
        links++;
        n = readi(ip,0, (uint64)path, 0, MAXPATH-1);
        path[n] = 0;
        iunlockput(ip);

        ip = namei(path);
        if (ip == 0) {
            end_op();
            return -1;
        }
        
        ilock(ip);
    }
    return open_fd(ip);


}
