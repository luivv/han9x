#include <pthread.h>
#include <stdio.h>
#include <unistd.h>

#define ITERACIONES 10000
#define HILOS 20
#define DESCANSO 1000 //tiempo que el hilo esta dormido

void * hilo(void *arg)
{
  int i;
 
  for(i = 0; i < ITERACIONES; i++){
    printf("Soy el hilo %d, con identificador %d\n", (int) arg, pthread_self());
    usleep(DESCANSO); //lo dormimos una decima de segundo
  }
}

int main(void)
{
  pthread_t hilos[HILOS];
  int i;

  for(i = 0; i < HILOS; i++)
    pthread_create(&hilos[i], NULL, hilo, (void *) i);
  
  for(i = 0; i < HILOS; i++)
    pthread_join(hilos[i], NULL);
  printf("Test concluido con exito\n");

  return 0;
}
