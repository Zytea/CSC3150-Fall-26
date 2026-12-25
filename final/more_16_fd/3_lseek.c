/*
 * 16.3  sys_lseek                                  (Lec 5 lseek, BUAA lab)
 *
 * uint64 sys_lseek(void): lseek(fd, offset, whence): arguments 0, 1, 2.
 * Set the offset of fd's open file description to:
 *         offset                   whence == SEEK_SET
 *         its offset + offset      whence == SEEK_CUR
 *         the file size + offset   whence == SEEK_END
 * Return the new offset.
 * Return -1 if:
 *   - fd is not open
 *   - fd is not an inode (a pipe or a device)
 *   - whence is none of the three
 *   - the new offset would be negative
 *
 * Given (file.h, kernel/sysfile.c, kernel/fs.c):
 *     void argint(int n, int *ip)
 *     int argfd(int n, int *pfd, struct file **pf)  0 and the fd and file, or -1
 *     void ilock(struct inode *ip);
 *     void iunlock(struct inode *ip)
 *
 * Solution: 3_lseek_sol.c
 * Check: Ctrl+R in VS Code, or run the next line
python check.py 16.3
 */
#include "file.h"

uint64 sys_lseek(void)
{
    // TODO
    struct file *f;
    int base, offset;
    int off, whence;

    if(argfd(0,0,&f)<0) return -1;
    if (f->type != FD_INODE) return -1;
    argint(1, &offset);
    argint(2, &whence);

    ilock(f->ip);
    if (whence == SEEK_SET) base = 0;
    else if (whence == SEEK_CUR) base = f->off;
    else if (whence == SEEK_END) base = f->ip->size;
    else {
        iunlock(f->ip);
        return -1;
    }
    
    off = base + offset;
    if (off<0) {
        iunlock(f->ip);
        return -1;
    }
    
    f->off = off;
    iunlock(f->ip);
    return off;


}
