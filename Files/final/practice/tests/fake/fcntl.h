#ifndef FAKE_FCNTL_H
#define FAKE_FCNTL_H
#define O_RDONLY 00
#define O_WRONLY 01
#define O_RDWR 02
#define O_CREAT 0100
#define O_TRUNC 01000
#define O_APPEND 02000

int open2(const char *path, int flags);               // open(path, flags)
int open3(const char *path, int flags, int mode);     // open(path, flags, mode)
#define OPEN_WITH(a, b, c, name, ...) name
#define open(...) OPEN_WITH(__VA_ARGS__, open3, open2, open2, )(__VA_ARGS__)
#endif
