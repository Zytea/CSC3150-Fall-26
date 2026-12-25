#ifndef FAKE_WAIT_H
#define FAKE_WAIT_H
#include <sys/types.h>

// glibc's <stdlib.h> defines these too: replace them, same meaning
#undef WNOHANG
#undef WIFEXITED
#undef WEXITSTATUS
#define WNOHANG 1
#define WIFEXITED(status) (((status) & 0x7F) == 0)
#define WEXITSTATUS(status) (((status) >> 8) & 0xFF)

pid_t wait(int *status);
pid_t waitpid(pid_t pid, int *status, int options);
#endif
