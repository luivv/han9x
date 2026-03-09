#ifndef _LISTA_ESTATICA_H_
#define _LISTA_ESTATICA_H_

/*Este modulo implementa el TAD lista y una serie de operaciones adicionales
  como ordenar (con quicksort) y busqueda binaria
  Creado por Javier Chico para meter los ficheros de un directorio en listas*/

#include <stdlib.h>
#include <string.h>

//#define MAX_TAM_LISTA_ESTATICA 30000
#ifdef YUXING
#define MAX_TAM_LISTA_ESTATICA 80000
#endif


//#define MAX_SIZE_CAMPO 50
#define MAX_SIZE_CAMPO 20 // MB Septiembre 2010 prueba reduccion tamaño de memoria

struct listaEstatica{
  char l[MAX_TAM_LISTA_ESTATICA][MAX_SIZE_CAMPO]; //lista de strings
  int size; //tamanyo de la lista
};


/*Inserta un elemento en la lista*/

void Einserta(struct listaEstatica *lista, char *elemento);

/*Determina si un elemento pertenece a la lista - ineficiente*/

int Epertenece(struct listaEstatica *lista, char *elemento);

/*Determina si un elemento pertenece a una lista ordenada en orden ascendente - muy eficiente*/

int EperteneceB(struct listaEstatica *lista, char *elemento);

/*Determina si un elemento (sin tener en cuenta mayusculas) pertenece a una lista ordenada en orden ascendente - muy eficiente*/

int EperteneceCaseB(struct listaEstatica *lista, char *elemento);

/*Ordena una lista en orden ascendente - usa QuickSort*/

void Eordena(struct listaEstatica *l);

#endif
