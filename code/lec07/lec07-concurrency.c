#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>

pthread_t tid0, tid1;
int counter = 0;

void* do_something(void *arg) {
  unsigned long i = 0;
  for (int i = 0; i < 1000; i++) {
    counter += 1;
  }
  return NULL;
}

int main(void) {
  pthread_create(&tid0, NULL, &do_something, NULL);
  pthread_create(&tid1, NULL, &do_something, NULL);
  pthread_join(&tid0, NULL);
  pthread_join(&tid1, NULL);
  printf("Counter %d\n", counter);
  return 0;
}

