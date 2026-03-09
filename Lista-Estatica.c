#include "Lista-Estatica.h"
#include <stdio.h>
#include "udp.h"
#include "parserConfig.h"
#include "HiloIP.h"

static int EbsearchJCC(struct listaEstatica *l, char *patron, int li, int ls);
static void Eswap(struct listaEstatica *l, int i, int j);
static void EordQSort(struct listaEstatica *l, int left, int right);
//5.99T
extern pthread_mutex_t chnFileAccessLock, pubFileAccessLock;
extern unsigned short int purge;
extern char *config[TOKENS];
extern volatile int stopMusic;
extern volatile int stopPub;
extern volatile int stopCan;
int listaLimit = 0;
/*Este modulo implementa el TAD lista y una serie de operaciones adicionales
  como ordenar (con quicksort) y busqueda binaria 
  Creado por Javier Chico para meter los ficheros de un directorio en listas*/


/*Inserta un elemento en la lista*/

void Einserta(struct listaEstatica *lista, char *elemento)
{
  if(lista->size >= MAX_TAM_LISTA_ESTATICA){
    fprintf(stderr, "No puedo insertar mas elementos\n");
	sendError(config[4], "MAX_TAM_LISTA_ESTATICA", "PURGAR"); 
	//5.99T
	stopCan = 1;
	stopPub = 1;
	stopMusic = 1;
	purge = 1;///< En la siguiente iteracion del hilo garbageCollector se lanzara el proceso de purgado del disco duro.
    return;
  }
  
  if(strlen(elemento) >= MAX_SIZE_CAMPO){
    strncpy((lista->l)[lista->size], elemento, MAX_SIZE_CAMPO-1);
    (lista->l)[lista->size][MAX_SIZE_CAMPO - 1] = '\0';
  }
  else
    strcpy((lista->l)[lista->size], elemento);

  (lista->size)++;
}

/*Determina si un elemento pertenece a la lista - ineficiente*/

int Epertenece(struct listaEstatica *lista, char *elemento)
{
  int i;
  //char **aux;

  //aux = (char **)lista->l;
  for(i = 0; i < lista->size; i++)
    if(strcmp((lista->l)[i], elemento) == 0)
      return 1;
  
  return 0;
}

static int EbsearchJCC(struct listaEstatica *lista, char *patron, int li, int ls)
{
  int mitad, result;

  if(li > ls)
    return 0;
  mitad = (li + ls) / 2;

  if(strlen(patron) >= MAX_SIZE_CAMPO)
    result = strncmp(lista->l[mitad], patron, MAX_SIZE_CAMPO-1);
  else
    result = strcmp(lista->l[mitad], patron);
  if(result == 0)
    return 1;
  if(result < 0) //lo que hay en la mitad es mas peque q el patron
    return EbsearchJCC(lista, patron, mitad+1, ls);
  if(result > 0) 
    return EbsearchJCC(lista, patron, li, mitad-1);
  return 0;
}

static int EbsearchCaseJCC(struct listaEstatica *lista, char *patron, int li, int ls)
{
  int mitad, result;

  if(li > ls)
    return 0;
  mitad = (li + ls) / 2;

  if(strlen(patron) >= MAX_SIZE_CAMPO)
    result = strncasecmp(lista->l[mitad], patron, MAX_SIZE_CAMPO-1);
  else
    result = strcasecmp(lista->l[mitad], patron);
  if(result == 0)
    return 1;
  if(result < 0) //lo que hay en la mitad es mas peque q el patron
    return EbsearchCaseJCC(lista, patron, mitad+1, ls);
  if(result > 0) 
    return EbsearchCaseJCC(lista, patron, li, mitad-1);
  return 0;
}
  
/*Determina si un elemento pertenece a una lista ordenada en orden ascendente*/

int EperteneceB(struct listaEstatica *lista, char *elemento)
{

  if(EbsearchJCC(lista, elemento, 0, lista->size-1))
    return 1;

  return 0;
}

/*Determina si un elemento pertenece a una lista ordenada en orden ascendente*/

int EperteneceCaseB(struct listaEstatica *lista, char *elemento)
{

  if(EbsearchCaseJCC(lista, elemento, 0, lista->size-1))
    return 1;

  return 0;
}

/*Ordena una lista en orden ascendente*/

void Eordena(struct listaEstatica *l)
{
  EordQSort(l, 0, l->size - 1);
}

static void Eswap(struct listaEstatica *lista, int i, int j)
{
  char tmp[512];
  
  strcpy(tmp, lista->l[i]);
  strcpy(lista->l[i], lista->l[j]);
  strcpy(lista->l[j], tmp);
}

static void EordQSort(struct listaEstatica *lista, int left, int right)
{
  int i, last;

  if(left >= right)
    return;
  Eswap(lista, left, (left + right) / 2);
  last = left;
  for(i = left+1; i <= right; i++)
    if(strcmp(lista->l[i], lista->l[left]) < 0)
      Eswap(lista, ++last, i);
  Eswap(lista, left, last);
  EordQSort(lista, left, last-1);
  EordQSort(lista, last+1, right);
}
