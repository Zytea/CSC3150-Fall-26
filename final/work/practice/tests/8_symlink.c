#include "files.h"

static const char *arg[2];
static int create_fails, created;

int argstr(int i, char *buf, int max)
{
    want(i == 0 || i == 1, "%s: there are only arguments 0 and 1", now);
    want(max == MAXPATH, "%s: argstr: the buffer has MAXPATH bytes", now);
    if (arg[i] == 0)
        return -1;
    strcpy(buf, arg[i]);
    return (int)strlen(buf);
}

struct inode *create(char *path, short type, short major, short minor)
{
    (void)major;
    (void)minor;
    want(in_op, "%s: create before begin_op", now);
    want(arg[1] && strcmp(path, arg[1]) == 0, "%s: create needs path (argument 1), not %s", now, path);
    want(type == T_SYMLINK, "%s: the new inode must be of type T_SYMLINK", now);
    if (create_fails)
        return 0;
    for (int i = 0; i < ninodes; i++) {
        if (strcmp(inodes[i].name, path) == 0)
            return 0;                                   // xv6: the name exists, not T_FILE
    }
    struct inode *ip = new_inode(arg[1], type, "");
    created++;
    ip->refs = 1;
    ip->locked = 1;
    return ip;
}

int writei(struct inode *ip, int user_src, uint64 src, uint off, uint n)
{
    want(ip && ip->locked, "%s: writei needs the locked inode", now);
    want(user_src == 0, "%s: target is kernel memory: user_src = 0", now);
    want(off == 0, "%s: write at offset 0", now);
    want(n <= MAXPATH, "%s: writei: n is the length of target, not %u", now, n);
    memcpy(ip->data, (char *)src, n);
    ip->size = n;
    return (int)n;
}

#include "answer.c"

static int run(const char *text, const char *target, const char *path)
{
    now = text;
    arg[0] = target;
    arg[1] = path;
    ninodes = in_op = created = 0;
    int r = (int)sys_symlink();
    finish();
    return r;
}

int main(void)
{
    int r = run("symlink(\"/a/b\", \"/link\")", "/a/b", "/link");
    want(r == 0, "%s: want 0, got %d", now, r);
    want(created == 1, "%s: create the link", now);
    want(inodes[0].size >= 4 && memcmp(inodes[0].data, "/a/b", 4) == 0 && inodes[0].size <= 5,
         "%s: the data of the link must be the target /a/b", now);

    r = run("symlink(\"/abcdef\", \"/s\")", "/abcdef", "/s");
    want(r == 0 && created == 1, "%s: want 0 and the link created, got %d", now, r);
    want(inodes[0].size >= 7 && memcmp(inodes[0].data, "/abcdef", 7) == 0 && inodes[0].size <= 8,
         "%s: the data of the link must be the target /abcdef (n bytes of target)", now);

    r = run("target cannot be read", 0, "/link");
    want(r == -1 && created == 0, "%s: return -1, create nothing", now);
    r = run("path cannot be read", "/a/b", 0);
    want(r == -1 && created == 0, "%s: return -1, create nothing", now);

    create_fails = 1;
    r = run("create fails", "/a/b", "/link");
    want(r == -1, "%s: want -1, got %d", now, r);
    create_fails = 0;

    r = run("symlink(\"/a/b\", \"/link\")", "/a/b", "/link");
    want(r == 0 && created == 1, "%s: want 0 and the link created, got %d", now, r);
    now = "rule 8: a second symlink(\"/x\", \"/link\") on the occupied path";
    arg[0] = "/x";
    in_op = created = 0;
    r = (int)sys_symlink();
    finish();
    want(r == -1 && created == 0, "%s: want -1, got %d", now, r);
    want(ninodes == 1 && inodes[0].size >= 4 && inodes[0].size <= 5 && memcmp(inodes[0].data, "/a/b", 4) == 0,
         "%s: the first link must still hold /a/b", now);
    return 0;
}
