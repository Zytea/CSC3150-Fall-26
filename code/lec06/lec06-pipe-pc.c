#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#define BUFSIZE 1024

int main(int argc, char *argv[]) {
    char *msg = "Message in a pipe.\n";  
    char buf[BUFSIZE];

    int pipe_fd[2];
    if (pipe(pipe_fd) == -1) {
        fprintf (stderr, "Pipe failed.\n"); 
        exit(1);
    }

    pid_t pid = fork();
    if (pid < 0) {
        fprintf(stderr, "Fork failed.\n");
        exit(1);
    }
    if (pid > 0) {
        /* Parent process */
        close(pipe_fd[0]); // not using this descriptor!
        ssize_t writelen = write(pipe_fd[1], msg, strlen(msg)+1);
        printf("Parent sent: %s [%ld, %ld]\n", msg, strlen(msg)+1, writelen);
        close(pipe_fd[1]);
    } else {
        /* Child process */
        close(pipe_fd[1]);
        ssize_t readlen	= read(pipe_fd[0], buf, BUFSIZE);  
        printf("Child rcvd: %s [%ld]\n", msg, readlen);
        close(pipe_fd[0]);
    }
}

