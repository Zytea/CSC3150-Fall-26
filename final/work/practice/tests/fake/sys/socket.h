#ifndef FAKE_SOCKET_H
#define FAKE_SOCKET_H
#include <sys/types.h>

int accept(int listener, void *address, void *length);
#endif
