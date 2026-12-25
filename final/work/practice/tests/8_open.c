#include "files.h"

static const char *arg_path;
static int arg_mode, lookups;
static struct inode *opened;

int argstr(int i, char *buf, int max)
{
    want(i == 0, "%s: path is argument 0", now);
    want(max == MAXPATH, "%s: argstr: the buffer has MAXPATH bytes", now);
    if (arg_path == 0) {
        strcpy(buf, "/file");                           // what a careless caller would use
        return -1;
    }
    strcpy(buf, arg_path);
    return (int)strlen(buf);
}

void argint(int i, int *value)
{
    want(i == 1, "%s: omode is argument 1", now);
    *value = arg_mode;
}

struct inode *namei(char *path)
{
    want(in_op, "%s: namei after end_op", now);
    for (int i = 0; i < ninodes; i++)
        want(!inodes[i].locked, "%s: let the link go (iunlockput) before namei: a link to itself would wait forever", now);
    want(++lookups < 50, "%s: the loop never ends: stop after 10 links", now);
    for (int i = 0; i < ninodes; i++) {
        if (strcmp(inodes[i].name, path) == 0) {
            inodes[i].refs++;
            return &inodes[i];
        }
    }
    return 0;
}

int readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n)
{
    want(ip && ip->refs > 0, "%s: readi: the link was let go already", now);
    want(ip->locked, "%s: readi needs the locked inode", now);
    want(user_dst == 0, "%s: path is kernel memory: user_dst = 0", now);
    want(n < MAXPATH, "%s: read at most MAXPATH - 1 bytes: the ending 0 needs room", now);
    if (off >= ip->size)
        return 0;
    if (n > ip->size - off)
        n = ip->size - off;
    memcpy((char *)dst, ip->data + off, n);
    return (int)n;
}

int open_fd(struct inode *ip)
{
    want(ip->locked, "%s: the target must be locked at the end of the loop (ilock)", now);
    opened = ip;
    iunlock(ip);
    ip->refs--;
    end_op();
    return 3;
}

#include "answer.c"

static const char *run(const char *text, const char *path, int mode)
{
    now = text;
    arg_path = path;
    arg_mode = mode;
    in_op = lookups = 0;
    opened = 0;
    int r = (int)sys_open();
    finish();
    want(r == (opened ? 3 : -1), "%s: want -1, got %d", now, r);
    return opened ? opened->name : "nothing (-1)";
}

static void opens(const char *text, const char *path, int mode, const char *name)
{
    const char *got = run(text, path, mode);
    want(strcmp(got, name) == 0, "%s: want %s, got %s", now, name, got);
}

int main(void)
{
    static char names[13][8];

    new_inode("/file", T_FILE, "hello");
    new_inode("/one", T_SYMLINK, "/file");
    new_inode("/two", T_SYMLINK, "/one");
    new_inode("/self", T_SYMLINK, "/self");
    new_inode("/dead", T_SYMLINK, "/missing");
    new_inode("/longpath", T_SYMLINK, "/one");
    static char t127[MAXPATH];                          // "/ttt...t": 127 bytes, as long as symlink stores
    t127[0] = '/';
    memset(t127 + 1, 't', MAXPATH - 2);
    new_inode(t127, T_FILE, "");
    new_inode("/lt", T_SYMLINK, t127);
    // c1 -> c2 -> ... -> c11 -> /file
    for (int i = 1; i <= 11; i++) {
        sprintf(names[i], "/c%d", i);
        if (i > 1)
            new_inode(names[i - 1], T_SYMLINK, names[i]);
    }
    new_inode(names[11], T_SYMLINK, "/file");

    opens("open a file", "/file", 0, "/file");
    opens("open a link to a file", "/one", 0, "/file");
    opens("open a link to a link", "/two", 0, "/file");
    opens("open a link with a name longer than its target", "/longpath", 0, "/file");
    opens("open a link with O_NOFOLLOW", "/one", O_NOFOLLOW, "/one");
    opens("open a link with O_RDWR (0x002): follows", "/one", 0x002, "/file");
    opens("open a link with O_NOFOLLOW | O_RDWR (0x002)", "/one", O_NOFOLLOW | 0x002, "/one");
    opens("open a link whose target is 127 bytes (MAXPATH - 1; symlinktest's is 14)", "/lt", 0, t127);
    opens("path cannot be read", 0, 0, "nothing (-1)");
    opens("open a missing path", "/missing", 0, "nothing (-1)");
    opens("open through 10 links", "/c2", 0, "/file");
    opens("open through 11 links", "/c1", 0, "nothing (-1)");
    opens("open a link to itself", "/self", 0, "nothing (-1)");
    opens("open a link to a missing file", "/dead", 0, "nothing (-1)");
    return 0;
}
