// the parts of xv6 that the questions on files use
#ifndef FAKE_SYSFILE_H
#define FAKE_SYSFILE_H
typedef unsigned int uint;
typedef unsigned char uchar;
typedef unsigned long long uint64;

#define MAXPATH 128
#define T_DIR 1
#define T_FILE 2
#define T_DEVICE 3
#define T_SYMLINK 4
#define O_RDONLY 0x000
#define O_NOFOLLOW 0x010

struct inode {
    short type;
    uint size;
    char data[1024];
    int locked, refs;       // for the checks
    const char *name;
};

int argstr(int i, char *buf, int max);
void argint(int i, int *value);
void begin_op(void);
void end_op(void);
struct inode *create(char *path, short type, short major, short minor);
struct inode *namei(char *path);
void ilock(struct inode *ip);
void iunlock(struct inode *ip);
void iput(struct inode *ip);
void iunlockput(struct inode *ip);
int readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n);
int writei(struct inode *ip, int user_src, uint64 src, uint off, uint n);
int open_fd(struct inode *ip);
#endif
