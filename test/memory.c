#include <stdio.h>
#include <stdlib.h>
#include <sys/fcntl.h>
#include <sys/time.h>
#include <sys/stat.h> 
#include <sys/mman.h>
#include <unistd.h>
#include <mad.h>
#include <errno.h>
#include <sys/sysinfo.h>
#include "../MADmus.h"
#include "../id3parser.h"

#define PLAYLISTLEN 5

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
    printf("%ld", info.freeram);
    return info.freeram;
}


//Directorio de contenidos musicales
char *musicDir = "/root/MP3/";

//Item mp3
typedef struct mp3Item
{
  char fileName[25];
} Mp3Item;


Mp3Item *currentPlayList[PLAYLISTLEN];

typedef struct infoFileList
{
  char filename[128];
  int size;
  int headSize;
  void *fdm;
  struct infoFileList *next;
}inMemory;

inMemory *head, *tail, *curr;
int numCancion = 0; //Indica cuantas canciones se llevan reproducidas
int numLoad = 0; //Indica el numero de canciones cargadas en memoria

//Carga en memoria los ficheros
void loadMemory()
{
  char fileName[128];
  struct stat stat;
  int  f, sizePag, tagType = 0, size;
  unsigned long sizeMemAv;

  //Get memory available
  sizePag = getpagesize();
  //sizeMemAv = sysconf(_SC_AVPHYS_PAGES) * sizePag;
  sizeMemAv = memCalc();
  printf("Tamano de la memoria: %ld, tamano de la pag: %d \n", sizeMemAv, sizePag);

  while(sizeMemAv > 0 || numCancion == PLAYLISTLEN)
  {
    //Reservamos la memoria para la estructura
    curr = (inMemory *)malloc(sizeof(inMemory));

    //Obtenemos el nombre del fichero
    snprintf(fileName, 128, "%s%s", musicDir, currentPlayList[numCancion]->fileName);
    f = open(fileName, O_RDONLY);
    if (f >= 0)
    {
      if (fstat(f, &stat) != -1 && stat.st_size > 0)
      {
        tagType = parseID3Tag(f,1);
        if (tagType==1) stat.st_size-=128;

        size = stat.st_size - parseID3V2Tag(f);

        //sizeMemAv = sysconf(_SC_AVPHYS_PAGES) * sizePag;
	sizeMemAv = memCalc();

        if(sizeMemAv < size)
          sizeMemAv = 0;
        else
        {
          //Se mapea en memoria sin cabecera la cancion
          curr->fdm = mmap(0, size , PROT_READ, MAP_SHARED, f, 0);
          sprintf(curr->filename,fileName);
          curr->size = stat.st_size;
          curr->headSize = parseID3V2Tag(f);
          curr->next = head; //Head inicializado a null en el main!
          head = curr;
          numLoad++;
          numCancion++;
        }
      }
    }
    close(f);
  }//while
}

//Se encarga de llamar al decodificador para reproducir la cancion
void decodificar()
{
  inMemory *aux, *aux2;
  int cancionActual;

  printf("Canciones cargadas en memoria: %d. Numero de canciones: %d\n", numLoad, numCancion);

  //Calculamos cual es la cancion q esta sonando para poder mostrar la info correctamente
  cancionActual = numCancion - numLoad;

  //Buscamos el final de la lista de canciones cargada en memoria
  aux = head;
  while(aux)
  {
     if(aux->next != NULL)
     {
       if(aux->next->next == NULL)
         aux2 = aux->next->next;//Obtenemos el penultimo
       aux = aux->next;
     }
     else
        tail = aux;
  }
  aux = NULL;//Ya no es necesario

  //Se reproduce el fichero head y se pasa al siguiente, liberando memoria con el q se reproduce en estos momentos

  printf("Se va a tocar el archivo: %s\n", currentPlayList[cancionActual]->fileName);
  decode(tail->fdm, tail->size);
  printf("acabado de decodificar\n");

  //Devolvemos el puntero a la memoria al inicio para que libere bien.
  if (munmap(tail->fdm, (tail->size - tail->headSize)) == -1)
    printf("decodificar() ERROR: Imposible Liberar Memoria Fichero");
  else
  {
    //Hacemos q apunte el penultimo a null
    if(aux2)
    {
      aux2->next = NULL;
      aux2= NULL;
    }
    //Eliminamos la cancion (q acabamos de decodificar) del buffer de memoria
    free(tail);
    tail = NULL;
    numLoad--;
    if(numLoad == 0) //No tenemos nada en memoria
    {
        curr = NULL;
        head = NULL;
    }
    printf("Liberamos bien\n");
  }
}

void rellenarMp3()
{
  int i;
  for(i=0; i<=PLAYLISTLEN; i++)
    sprintf(currentPlayList[i]->fileName,"09%d.mp3", i);
}

int main(int argc, char **argv)
{
  printf("Empieza el programa de reproduccion");

  rellenarMp3();

  while(numCancion<=PLAYLISTLEN)
  {
    loadMemory();
    decodificar();
  }
  printf("S'acabó!!");
  return 0;
}
