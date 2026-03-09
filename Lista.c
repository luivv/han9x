#include "Lista.h"

static int bsearchJCC(char *l[], char *patron, int li, int ls);
static void swap(char *v[], int i, int j);
static void ordQSort(char **v, int left, int right);

/*Este modulo implementa el TAD lista y una serie de operaciones adicionales
  como ordenar (con quicksort) y busqueda binaria 
  Creado por Javier Chico para meter los ficheros de un directorio en listas*/

/*Crea la estructura de datos y reserva espacio para ella*/

struct Lista *generaLista(void)
{  
  struct Lista *devolver;

  devolver = (struct Lista *) malloc(sizeof(struct Lista));
  devolver->l = (char **) malloc(sizeof(char *) * 20);
  devolver->size = 0; //de momento no hemos metido nada en la lista
  devolver->reserved = 20;

  return devolver;
}

/*Inserta un elemento en la lista*/

void inserta(struct Lista *lista, char *elemento)
{
  char **aux;

  aux = lista->l;
  //reservamos espacio para la cadena
  aux[lista->size] = (char *) malloc(sizeof(char) * (strlen(elemento) + 1));
  strcpy(aux[lista->size], elemento);
  lista->size++;
  //si no hay espacio para mas cadenas, reservamos el doble de lo que ya teniamos
  if(lista->size == lista->reserved){
    lista->reserved *= 2;
    lista->l = (char **) realloc(lista->l, sizeof(char *) * lista->reserved);
  }
}

/*Libera el espacio alocatado para una lista*/

void eliminaLista(struct Lista *lista)
{
  int i;
  char **aux;

  aux = lista->l;
  for(i = 0; i < lista->size; i++)
    free(aux[i]); //liberamos cadenas insertadas
  if(lista->l != NULL)
    free(lista->l); //liberamos lista
  free(lista);
}

/*Determina si un elemento pertenece a la lista - ineficiente*/

int pertenece(struct Lista *lista, char *elemento)
{
  int i;
  char **aux;

  aux = lista->l;
  for(i = 0; i < lista->size; i++)
  
    if(strcasecmp(aux[i], elemento) == 0){
	
      return 1;
    }
  return 0;
}

static int bsearchJCC(char *l[], char *patron, int li, int ls)
{
  int mitad, result;

  if(li > ls)
    return 0;
  mitad = (li + ls) / 2;
  
  result = strcmp(l[mitad], patron);
  if(result == 0)
    return 1;
  if(result < 0) //lo que hay en la mitad es mas peque q el patron
    return bsearchJCC(l, patron, mitad+1, ls);
  if(result > 0) 
    return bsearchJCC(l, patron, li, mitad-1);
  return 0;
}
  
/*Determina si un elemento pertenece a una lista ordenada en orden ascendente*/

int perteneceB(struct Lista *lista, char *elemento)
{

  if(bsearchJCC(lista->l, elemento, 0, lista->size-1))
    return 1;

  return 0;
}

/*Ordena una lista en orden ascendente*/

void ordena(struct Lista *l)
{
  ordQSort(l->l, 0, l->size - 1);
}

static void swap(char *v[], int i, int j)
{
  char *tmp;
  
  tmp = v[i];
  v[i] = v[j];
  v[j] = tmp;
}

static void ordQSort(char **v, int left, int right)
{
  int i, last;

  if(left >= right)
    return;
  swap(v, left, (left + right) / 2);
  last = left;
  for(i = left+1; i <= right; i++)
    if(strcmp(v[i], v[left]) < 0)
      swap(v, ++last, i);
  swap(v, left, last);
  ordQSort(v, left, last-1);
  ordQSort(v, last+1, right);
}



char *getElementIgnoringCase(struct Lista *lista, char *elemento)
{
  int i;
  char **aux;

  aux = lista->l;
  for(i = 0; i < lista->size; i++)
    if(strcasecmp(aux[i], elemento) == 0)
      return aux[i];
  return NULL;
}


