#include <stdio.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdlib.h>

int main(void) {
    setvbuf(stdout, NULL, _IONBF, 0); // disable buffering
    
    printf("Before fork: pid=%d\n", getpid());

    pid_t pid = fork();
    if (pid < 0) {
        perror("fork");
        exit(1);
    } else if (pid == 0) {
        // ----- child -----
        printf("Child: about to close stdout (fd=1)\n");
        close(STDOUT_FILENO);

        // This will NOT appear
        printf("Child: you should NOT see this\n");
        
        sleep(4);
        // Reopen stdout to the terminal explicitly
        int fd = open("/dev/tty", O_WRONLY);
        if (fd == STDOUT_FILENO) {
            printf("Child: stdout reopened via /dev/tty\n");
        } else {
            dprintf(fd, "Child: reopened as fd=%d\n", fd);
        }

        exit(0);
    } else {
        // ----- parent -----
        sleep(2); // ensure child closes first
        printf("Parent: stdout still works! pid=%d\n", getpid());
        wait(NULL);
    }

    return 0;
}
