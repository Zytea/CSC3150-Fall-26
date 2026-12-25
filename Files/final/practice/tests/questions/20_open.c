/*
 * Question 20: open follows symbolic links       (Homework 4)
 *
 * The data of a T_SYMLINK inode is the path of its target. open goes on
 * to the target, which can be a link again, until it finds a real file.
 * Return -1 after 10 links (a cycle), or if the target does not exist.
 *
 * Given:
 *   int readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n);
 *                        bytes read. user_dst = 0: dst is kernel memory
 *   struct inode *namei(char *path);
 *                        the inode of path, NOT locked, or 0
 *   void ilock(struct inode *ip);
 *   void iunlockput(struct inode *ip);      unlock the inode, let it go
 *   void end_op(void);                      needed before every return
 */
#include "sysfile.h"

uint64 sys_open(void)
{
    char path[MAXPATH];
    struct inode *ip;
    int omode, n, depth;

    argint(1, &omode);
    if (argstr(0, path, MAXPATH) < 0)
        return -1;

    begin_op();
    ip = namei(path);
    if (ip == 0) {
        end_op();
        return -1;
    }
    ilock(ip);

    if (ip->type == T_SYMLINK && (omode & O_NOFOLLOW) == 0) {
        depth = 0;
        while (ip->type == T_SYMLINK) {
//{
            // 1. 10 links followed already: let ip go, end, return -1
            if («depth == 10») {
                «iunlockput(ip)»;
                «end_op()»;
                return -1;
            }
            depth++;

            // 2. read the target's path into path, then let the link go
            n = readi(ip, 0, «(uint64)path», 0, MAXPATH - 1);
            «iunlockput(ip)»;

            // 3. nothing read: end, return -1. Else end the string with 0
            if («n <= 0») {
                end_op();
                return -1;
            }
            path[«n»] = 0;

            // 4. find the target. Not there: end, return -1
            ip = «namei(path)»;
            if («ip == 0») {
                «end_op()»;
                return -1;
            }

            // 5. lock it before the loop looks at its type
            «ilock(ip)»;
//}
        }
    }

    return open_fd(ip);    // given: makes the fd, unlocks ip, calls end_op
}
