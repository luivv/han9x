#ifndef _LISTA_H_
#define _LISTA_H_

/*Este modulo implementa el TAD lista y una serie de operaciones adicionales
  como ordenar (con quicksort) y busqueda binaria
  Creado por Javier Chico para meter los ficheros de un directorio en listas*/

#include <stdlib.h>
#include <string.h>

#define INIT_SIZE 20

struct Lista{
  char **l; //lista de strings
  int size; //tamanyo de la lista
  int reserved; //espacio reservado
};

/*Crea la estructura de datos y reserva espacio para ella*/

struct Lista *generaLista(void);

/*Inserta un elemento en la lista*/

void inserta(struct Lista *lista, char *elemento);

/*Libera el espacio alocatado para una lista*/

void eliminaLista(struct Lista *lista);

/*Determina si un elemento pertenece a la lista - ineficiente*/

int pertenece(struct Lista *lista, char *elemento);

/*Determina si un elemento pertenece a una lista ordenada en orden ascendente - muy eficiente*/

int perteneceB(struct Lista *lista, char *elemento);

/*Ordena una lista en orden ascendente - usa QuickSort*/

void ordena(struct Lista *l);


char *getElementIgnoringCase(struct Lista *lista, char *elemento);



#endif
