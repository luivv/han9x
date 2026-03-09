#include <pthread.h>

int main(){

  pthread_mutex_t myMutex = PTHREAD_MUTEX_INITIALIZER;
  pthread_mutex_init(&myMutex, NULL);
  pthread_mutex_unlock(&myMutex);

  return 0;

}
