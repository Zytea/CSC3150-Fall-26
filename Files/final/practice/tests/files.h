// a pretend file system behind fake/sysfile.h
#include "fail.h"
#include "sysfile.h"

static const char *now = "";
static int in_op;
static struct inode inodes[20];
static int ninodes;

void begin_op(void)
{
    want(!in_op, "%s: begin_op twice", now);
    in_op = 1;
}

void end_op(void)
{
    want(in_op, "%s: end_op without begin_op, or end_op twice", now);
    for (int i = 0; i < ninodes; i++)
        want(!inodes[i].locked, "%s: end_op, but an inode is still locked: iunlockput comes first", now);
    in_op = 0;
}

void ilock(struct inode *ip)
{
    want(ip, "%s: ilock(0)", now);
    want(ip->refs > 0, "%s: this inode was let go already", now);
    want(!ip->locked, "%s: the inode is locked twice: waits forever", now);
    ip->locked = 1;
}

void iunlock(struct inode *ip)
{
    want(ip, "%s: iunlock(0)", now);
    want(ip->locked, "%s: the inode is not locked", now);
    ip->locked = 0;
}

void iput(struct inode *ip)
{
    want(in_op, "%s: let the inode go before end_op", now);
    want(ip->refs > 0, "%s: the inode is let go twice", now);
    ip->refs--;
}

void iunlockput(struct inode *ip)
{
    want(ip, "%s: iunlockput(0): there is no inode", now);
    want(ip->refs > 0, "%s: the inode is let go twice", now);
    want(ip->locked, "%s: iunlockput of an inode that is not locked", now);
    iunlock(ip);
    iput(ip);
}

static struct inode *new_inode(const char *name, short type, const char *data)
{
    struct inode *ip = &inodes[ninodes++];
    memset(ip, 0, sizeof *ip);
    ip->name = name;
    ip->type = type;
    ip->size = (uint)strlen(data);
    memcpy(ip->data, data, ip->size);
    return ip;
}

static void finish(void)
{
    want(!in_op, "%s: end_op is missing", now);
    for (int i = 0; i < ninodes; i++) {
        want(!inodes[i].locked, "%s: an inode is still locked at the end", now);
        want(inodes[i].refs == 0, "%s: an inode is never let go (iunlockput)", now);
    }
}
