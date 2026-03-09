#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
    
int main(int argc, char *argv[])
{
  int fildes;
  char buf[1024];
  int i = 0;
  int megas; //megas a escribir
  
  while (i < 1024)
    buf[i++] = 'b'; //rellenamos el buffer
  if(argc == 3){
    fildes = open(argv[1], O_CREAT | O_WRONLY);
    megas = atoi(argv[2]);
    if(fildes != -1){
      for(i = 0; i < (1024 * megas); i++)
	write(fildes, buf, 1024); //escribimos un bloque de 1-K      
      close(fildes);
    }
  }
  else{
    printf("Uso: escribe [archivo] [n]\n");
    printf("\tn - Numero de megabytes a escribir en el archivo\n");
    printf("\tarchivo - Archivo a escribir\n");
  }
}
      

  
  
