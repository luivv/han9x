#include "../libFTP/ftplib.h"
#include <pthread.h>

static netbuf *netBuf;
pthread_mutex_t stopConnLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t stopConn = PTHREAD_MUTEX_INITIALIZER;


int main(){
  int ret, size = 0, i;
  char file[512];

  //nthread_initialize();

  FtpInit();
  ret = FtpConnect("213.98.254.190:21", &netBuf);
  printf("El ftpConnect devuelve: %d\n", ret);

  if(ret == 0)
  	return -1;

  ret = FtpLogin("sthilodes", "sthd", netBuf);
  printf("El ftpLogin devuelve: %d\n", ret);

  //  ret = FtpChdir("/HMSIP2", netBuf);
  //printf("El ftpChdir devuelve: %d\n", ret);

  ret = FtpSize("setupSERVER.exe", &size, FTPLIB_ASCII, netBuf);
  printf("El ftpSize devuelve: %d, y el tamanyo es: %d\n", ret, size);

  ret = FtpGet("/root/testFTP", "setupSERVER.exe", FTPLIB_ASCII, netBuf);
  printf("Finalizada descarga 1, con codigo %d\n", ret);



  for(i = 0; i < 20; i++){
    sprintf(file, "/root/testFTP_%d", i);
    ret = FtpGet(file, "MMDTuner.exe", FTPLIB_ASCII, netBuf);
    printf("Finalizada descarga %d, con codigo %d\n", i, ret);
  }


  FtpQuit(netBuf);
  printf("Finalizado con exito programa de test");

  return 0;

}


  
  
  




