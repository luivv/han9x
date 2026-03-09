#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
    
int main(int argc, char *argv[])
{
  int fildes;
  char buf[1024], fichero[256];
  int i = 0, k = 0;
  int megas, archivos; //megas a escribir
  
  while (i < 1024)
    buf[i++] = 'b'; //rellenamos el buffer
  if(argc == 4){
    megas = atoi(argv[2]);
    archivos = atoi(argv[3]);
    for(k = 0; k < archivos; k++){
      sprintf(fichero, "%s%d", argv[1], k);
      fildes = open(fichero, O_CREAT | O_WRONLY);
      if(fildes != -1){
	fchmod(fildes, 0644);
	for(i = 0; i < (1024 * megas); i++)
	  write(fildes, buf, 1024); //escribimos un bloque de 1-K      
	close(fildes);
      }
    }
  }
  else{
    printf("Uso: escribe [archivo] [megas] [ficheros]\n");
    printf("\tmegas - Numero de megabytes a escribir en el archivo\n");
    printf("\tarchivo - Archivo a escribir\n");
    printf("\tficheros - numero de ficheros a crear\n");
  }
}
      

  
  
