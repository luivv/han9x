#include <stdio.h>
#include <sys/types.h>
#include <dirent.h>
#include <signal.h>
#include <sys/stat.h>
#include <fcntl.h>



#define SLEEPING 0
#define RUNNING 1
#define ZOMBIE 2
#define NO_EXIST -1
//comentar esta linea si no queremos debug
//#define DEBUG_WATCHDOG


/* Esta funcion devuelve el estado de un proceso */
char dameEstado(int PID){
  char file[512];
  DIR *dirp;
  struct dirent *d;
  FILE *fp;
  char estado;

  dirp = opendir("/proc");
  if(dirp == NULL){
    printf("Error, no puedo abrir el directorio\n");
    return NO_EXIST;
  }
  sprintf(file, "%d", PID);
  while((d = readdir(dirp)) != NULL)
    if(strcmp(file, d->d_name) == 0){
      sprintf(file, "/proc/%d/status", PID);
      if((fp = fopen(file, "r")) != NULL){
        closedir(dirp);
        fgets(file, 512, fp); //primera linea
        fgets(file, 512, fp); //segunda linea
        sscanf(file, "State:  %c", &estado);
        if(estado == 'Z')
          return ZOMBIE;
        if(estado == 'S')
          return SLEEPING;
        if(estado == 'R')
          return RUNNING;
        if(estado == 'D')
          return SLEEPING;
        else{
          fprintf(stderr, "dameEstado: Nunca deberia llegar aqui\n");
          return ZOMBIE; //ante la duda consideramos que esta zombie
        }
      }
    }
  closedir(dirp);
  return NO_EXIST;
}



int main(int argc, char **argv)
{
  int ftpThreadPID, zombie_ticks = 0, HiloIPPID;
  FILE *fPID;

  //fuera stdin, stdout y stderr la redirigimos a logs
  close(0); //in
  close(1); //out
  close(2); //error
  open("/dev/null", O_RDONLY); //in
#ifdef DEBUG_WATCHDOG
  while(open("/tmp/mnt/hda2/LOG/Watchdog.stdout", O_CREAT | O_WRONLY) == -1)
    sleep(1);
  while(open("/tmp/mnt/hda2/LOG/Watchdog.stderr", O_CREAT | O_WRONLY) == -1)
    sleep(1);
#else
  open("/dev/null", O_WRONLY); 
  open("/dev/null", O_WRONLY);
#endif

  fPID = fopen("/var/run/watchdog.pid", "w");
  if(fPID){
    fprintf(fPID, "%d", getpid());
    fclose(fPID);
  }
  else
    fprintf(stderr, "No puedo escribir mi PID\n");
  while(1){
    fsync(1);
    fsync(2);
    fPID = fopen("/var/run/ftpThread.pid", "r");
    if(fPID){
      fscanf(fPID, "%d", &ftpThreadPID);
      fclose(fPID);
      switch(dameEstado(ftpThreadPID)){
      case RUNNING:
      case SLEEPING:
        printf("El thread de ftp funciona con normalidad\n");
        zombie_ticks = 0;
        break;
      case ZOMBIE:
        printf("El thread de ftp esta zombie\n");
        if(zombie_ticks >= 12){
	  fPID = fopen("/var/run/HiloIP.pid", "r");
	  if(fPID){
	    fscanf(fPID, "%d", &HiloIPPID);
	    fclose(fPID);
	    if(kill(HiloIPPID, 15) != 0) //senyal de terminacion
	      fprintf(stderr, "No puedo matar el proceso %d\n", HiloIPPID);
	    sleep(10);
	  }
	  else{
	    fprintf(stderr, "No puedo abrir el proceso a matar\n");
	  }
	}
        zombie_ticks++;
	break;
      case NO_EXIST:
        unlink("/var/run/ftpThread.pid");
        sync();
        break;
      }
    }
    sleep(5);
  }
}
