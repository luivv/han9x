#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/sysinfo.h>


int memCalc()
{
  FILE   *fp;   
  char   buffer[1024];   
  size_t   byte_read;   
  char   *pos;   
  int   totalmem;   
  int   freemem;
  int  cached;   
    
  fp   =   fopen("/proc/meminfo",   "r");   
  byte_read   =   fread(buffer,   1,   sizeof(buffer),   fp);   
  fclose(fp);   
    
  if   (byte_read==0   ||   byte_read==sizeof(buffer))   
  return   -1;   
  buffer[byte_read]   =   '\0';   
  pos   =   strstr(buffer,   "MemTotal:");   
  if   (NULL==pos)     
  return   -1; 
  
  sscanf(pos,   "MemTotal:               %d   kB",   &totalmem);   
  pos   =   strstr(pos,   "MemFree:");   
  if   (NULL==pos)     
  return   -1; 

  sscanf(pos,   "MemFree:               %d   kB",   &freemem);   
  
  pos = strstr(pos,   "Cached:");
  if   (NULL==pos)     
  return   -1; 
 
  sscanf(pos,   "Cached:               %d   kB",   &cached);
  return cached + freemem;
}

/*
unsigned long memCalc()
{
   struct sysinfo info;
   sysinfo(&info);

   if (info.mem_unit==0)
       info.mem_unit=1;

    if ( info.mem_unit == 1 )
    {
        info.mem_unit=1024;

        info.totalram/=info.mem_unit;
        info.freeram/=info.mem_unit;
    }
    else
    {
        info.mem_unit/=1024;
        info.totalram*=info.mem_unit;
        info.freeram*=info.mem_unit;
    }
    return info.freeram;
}
*/


int main(int argc, char* argv[]) 
{
  off_t longitud;
  struct stat fileinfo;
  void * fdm;
  void *reservedMemory[100];
  int origen= open("/root/09.mp3", O_RDONLY);
  int nIteraciones, segmentosReservados = 0, i;
  

  fstat(origen, &fileinfo);
  longitud= fileinfo.st_size;

  printf("Longitud del fichero %ld bytes\n", longitud);
  printf("Memoria libre antes de los bucles %d\n", memCalc());

  fdm = mmap(0, longitud, PROT_READ, MAP_PRIVATE, origen, 0);
  
  if(argc > 1)
    nIteraciones = atoi(argv[0]);
  else
    nIteraciones = 1000;
  
  
  for(i = 0; i < nIteraciones; i++){
    void * mem;

    printf("Iteracion %d del bucle\n", i);


    if( memCalc() < (longitud / 1024) + (6*1024) ){
      int i;
      
      printf("%d kbytes libres, hay que limpiar\n", memCalc());
      for(i = 0; i < segmentosReservados; i++)
	free(reservedMemory[i]);
      
      segmentosReservados = 0;
      printf("Memoria libre tras limpiar: %d\n", memCalc());
    }
         
    mem = malloc(longitud);

    reservedMemory[segmentosReservados++] = mem;

    memcpy(mem, fdm, longitud/2);
    usleep(1000000);
  }

  munmap(fdm, longitud);
  printf("Finally free mem: %d\n", memCalc());
  return 0;
}
