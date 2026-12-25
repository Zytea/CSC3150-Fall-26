// 8_existing: symlink(target, path) fails when target does not exist
#include "files.h"

static const char *arg[2];
static int created, looked;

int argstr(int i, char *buf, int max)
{
    want(i == 0 || i == 1, "%s: there are only arguments 0 and 1", now);
    want(max == MAXPATH, "%s: argstr: the buffer has MAXPATH bytes", now);
    if (arg[i] == 0)
        return -1;
    strcpy(buf, arg[i]);
    return (int)strlen(buf);
}

struct inode *namei(char *path)
{
    want(in_op, "%s: namei before begin_op", now);
    want(arg[0] && strcmp(path, arg[0]) == 0, "%s: look up target (argument 0), not %s", now, path);
    looked++;
    for (int i = 0; i < ninodes; i++) {
        if (strcmp(inodes[i].name, path) == 0) {
            inodes[i].refs++;
            return &inodes[i];
        }
    }
    return 0;
}

struct inode *create(char *path, short type, short major, short minor)
{
    (void)major;
    (void)minor;
    want(in_op, "%s: create before begin_op", now);
    want(looked, "%s: look up target before create", now);
    want(arg[1] && strcmp(path, arg[1]) == 0, "%s: create needs path (argument 1), not %s", now, path);
    want(type == T_SYMLINK, "%s: the new inode must be of type T_SYMLINK", now);
    for (int i = 0; i < ninodes; i++) {
        want(inodes[i].refs == 0, "%s: let the target go (iput) before create", now);
        if (strcmp(inodes[i].name, path) == 0)
            return 0;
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

static int run(const char *text, const char *target, const char *path, int target_exists,
               int path_exists)
{
    now = text;
    arg[0] = target;
    arg[1] = path;
    ninodes = in_op = created = looked = 0;
    if (target_exists)
        new_inode(target, T_FILE, "hello");
    if (path_exists)
        new_inode(path, T_SYMLINK, "/old");
    int r = (int)sys_symlink();
    finish();
    return r;
}

int main(void)
{
    int r = run("symlink(\"/a\", \"/link\"), /a exists", "/a", "/link", 1, 0);
    want(r == 0, "%s: want 0, got %d", now, r);
    want(created == 1, "%s: create the link", now);
    want(inodes[1].size == 2 && memcmp(inodes[1].data, "/a", 2) == 0,
         "%s: the data of the link must be the target /a", now);

    r = run("target is missing", "/missing", "/link", 0, 0);
    want(r == -1 && created == 0, "%s: return -1, create nothing", now);
    r = run("target cannot be read", 0, "/link", 0, 0);
    want(r == -1 && created == 0, "%s: return -1, create nothing", now);
    r = run("path cannot be read", "/a", 0, 1, 0);
    want(r == -1 && created == 0, "%s: return -1, create nothing", now);

    r = run("path exists already", "/a", "/link", 1, 1);
    want(r == -1, "%s: want -1, got %d", now, r);
    want(inodes[1].size == 4 && memcmp(inodes[1].data, "/old", 4) == 0,
         "%s: the old link must stay unchanged", now);
    return 0;
}
