#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>
#include <string.h>

typedef struct {
    int status;
    size_t bytes;
    char *msg;
} result_t;

void *worker(void *arg) {
    result_t *r = malloc(sizeof(*r));
    if (!r) 
	    pthread_exit(NULL);

    r->status = 0;
    r->bytes  = 12345;
    r->msg    = strdup("Thread ends normally");

    pthread_exit(r); // or return r;
    //return r;
}

int main() {
    pthread_t t;
    void *ret = NULL;

    pthread_create(&t, NULL, worker, NULL);
    pthread_join(t, &ret);

    result_t *r = (result_t *)ret;
    if (r) {
        printf("status=%d bytes=%zu, msg=%s\n", r->status, r->bytes, r->msg);
        free(r->msg); // if you allocated it
        free(r);
    }
}
