#include <stdio.h>  
#include <stdlib.h>  
#include <unistd.h>

int main(int argc, char *argv[]) {
	int *p = malloc(sizeof(int));
	printf("(%d) p: %p\n", getpid(), p);
	*p = 0;
	for (int i = 0; i < 10; i++) {
		*p = *p + 1;
		printf("(%d) p: %d\n", getpid(), *p);
	}
	return 0;
}

