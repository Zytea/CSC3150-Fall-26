#include "29_kfile_fake.h"
#include "answer.c"

static int ilocks;

static void count_ilock(struct inode *ip)
{
    (void)ip;
    ilocks++;
}

static void grow_7(struct inode *ip)            // a writer held the lock: the file grew
{
    ip->size += 7;
}

static void seek_9999(struct inode *ip)         // another process seeks once the lock is free
{
    (void)ip;
    proc.ofile[3]->off = 9999;
}

static int call(int fd, int offset, int whence)
{
    args[0] = fd;
    args[1] = offset;
    args[2] = whence;
    return (int)(long long)sys_lseek();
}

static void seeks(const char *text, int fd, int offset, int whence, int want_r, uint want_off)
{
    now = text;
    struct file *f = proc.ofile[fd];
    ilocks = 0;
    ilock_hook = count_ilock;
    int r = call(fd, offset, whence);
    ilock_hook = 0;
    if (f && f->type == FD_INODE && r >= 0)
        want(ilocks > 0, "%s: rule 2: read size and off, set off, under ilock", now);
    want(r == want_r, "%s: want %d, got %d", now, want_r, r);
    if (f && f->type == FD_INODE)
        want(f->off == want_off, "%s: the offset must be %u, got %u", now, want_off, f->off);
    want(!inodes[0].locked, "%s: the inode is still locked on return", now);
}

int main(void)
{
    fresh("lseek");
    struct file *f = xopen(3, 0, O_RDWR);               // foo.txt, 300 bytes
    xpipe(5, 0);
    seeks("SEEK_SET 100", 3, 100, SEEK_SET, 100, 100);
    seeks("SEEK_CUR +100 from 100", 3, 100, SEEK_CUR, 200, 200);
    seeks("SEEK_CUR -50 from 200", 3, -50, SEEK_CUR, 150, 150);
    seeks("SEEK_END 0 (size 300)", 3, 0, SEEK_END, 300, 300);
    seeks("SEEK_END -100 (size 300)", 3, -100, SEEK_END, 200, 200);
    seeks("SEEK_END +10: past the end is allowed", 3, 10, SEEK_END, 310, 310);
    seeks("SEEK_SET -1: negative", 3, -1, SEEK_SET, -1, 310);
    seeks("SEEK_CUR -400 from 310: negative", 3, -400, SEEK_CUR, -1, 310);
    seeks("SEEK_END -301 (size 300): negative", 3, -301, SEEK_END, -1, 310);
    seeks("whence 7", 3, 0, 7, -1, 310);
    seeks("SEEK_SET 0", 3, 0, SEEK_SET, 0, 0);
    seeks("fd 4 is not open", 4, 0, SEEK_SET, -1, 0);
    seeks("fd 5 is a pipe", 5, 0, SEEK_SET, -1, 0);

    now = "lseek(3, 100, SEEK_SET) then read 10: bytes 100 to 109";
    call(3, 100, SEEK_SET);
    char buf[10];
    int n = fileread(f, (uint64)buf, 10);
    want(n == 10 && memcmp(buf, "wxyzabcdef", 10) == 0, "%s: wrong bytes", now);

    now = "SEEK_END after the file grew to 350";
    inodes[0].size = 350;
    int r = call(3, 0, SEEK_END);
    want(r == 350, "%s: the size is read when lseek runs: want 350, got %d", now, r);

    now = "SEEK_END while a writer holds the lock (size 350 -> 357)";
    ilock_hook = grow_7;
    r = call(3, 0, SEEK_END);
    ilock_hook = 0;
    want(r == 357, "%s: rule 2: read the size after ilock: want 357, got %d", now, r);

    now = "SEEK_SET 100, another lseek right after iunlock";
    iunlock_hook = seek_9999;
    r = call(3, 100, SEEK_SET);
    iunlock_hook = 0;
    want(r == 100, "%s: return the new offset computed under the lock, not f->off: want 100, got %d", now, r);
    consistent();
    return 0;
}
