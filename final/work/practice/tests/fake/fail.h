// one message per run: the first rule that is broken
#ifndef FAIL_H
#define FAIL_H
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define fail(...) do { printf(__VA_ARGS__); printf("\n"); fflush(stdout); exit(1); } while (0)
#define want(ok, ...) do { if (!(ok)) fail(__VA_ARGS__); } while (0)
#endif
