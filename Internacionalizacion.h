#ifndef _INTERNACIONALIZACION_H_
#define _INTERNACIONALIZACION_H_

/*Esto define las estructuras necesarias para manejar la internacionalizacion*/

#include <string.h>
#include <stdio.h>
#include <sys/types.h>
#include <dirent.h>
#include <unistd.h>
#include <ctype.h>

#define MAX_MENSAJES 300 //MB Abril 2011
#define MAX_IDENTIFICADOR 31
#define MAX_MENSAJE 101
#define MAX_IDIOMA 21


#ifdef YUXING
#define LANG_CONF "/root/CNF/confIdioma" //fichero de config
#define PATH_LANGS "/root/LANGS" //directorio con los ficheros de mensajes
#endif




struct mensaje{
  char identificador[MAX_IDENTIFICADOR];
  char msg[MAX_MENSAJE];
};

struct mensajes{
  struct mensaje lMensajes[MAX_MENSAJES]; //lista de mensajes
  int size; //numero de mensajes introducidos
  char idioma[MAX_IDIOMA]; //idioma de los mensajes
};

/*Inicializa la estructura*/

void inicializa(struct mensajes *m);

/*Anyade un mensaje*/

void addMensaje(struct mensajes *m, char *id, char *mensaje);

/*Busca y recupera un mensaje*/

char *getMensaje(struct mensajes *m, char *id);

/*Rellena la estructura con los mensajes por defecto - espanyol*/

void mensajesDefecto(struct mensajes *m);

/*Rellena los mensajes desde un fichero de texto
  Devuelve :
  0  si todo va bien
  -1 si se produce algun error */   

int leeMensajes(struct mensajes *m, char *fichero);

/*Define de que idioma son los mensajes*/

void setIdioma(struct mensajes *m, char *idioma);

/*Lee la configuracion del lenguaje*/

int leeConfIdioma(void);

/*Me dice cuantos idiomas hay disponibles en la caja
  Devuelve el numero de idiomas
  Recibe - Vector de strings donde mete los idiomas disponibles
*/

int dameIdiomas(char idiomas[10][21]);

#endif
