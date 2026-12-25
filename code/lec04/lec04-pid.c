#include <stdlib.h>  
#include <stdio.h>  
#include <unistd.h>

int main(int argc, char *argv[]) {
	/* get current process’ PID */
	pid_t pid = getpid();
	printf("My pid: %d\n", pid);

	exit(0);
}

