/* 16.3 solution: sys_lseek */
#include "file.h"

uint64 sys_lseek(void)
{
    struct file *f;
    int offset, whence;
    int base, off;

    if (argfd(0, 0, &f) < 0)  // file only
        return -1;            // not open
    argint(1, &offset);
    argint(2, &whence);
    if (f->type != FD_INODE)
        return -1;            // pipe or device

    ilock(f->ip);             // protect size and offset
    if (whence == SEEK_SET)
        base = 0;             // start of file
    else if (whence == SEEK_CUR)
        base = f->off;
    else if (whence == SEEK_END)
        base = f->ip->size;
    else {                    // invalid whence
        iunlock(f->ip);       // undo
        return -1;
    }

    off = base + offset;      // signed until checked
    if (off < 0) {
        iunlock(f->ip);       // undo
        return -1;
    }
    f->off = off;
    iunlock(f->ip);
    return off;               // f->off may change now
}
