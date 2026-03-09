#ifndef _PUBLICIDAD_H_
#define _PUBLICIDAD_H_

#include "horas.h"

//Item de publicidad
typedef struct pubItem
{
  int id;
  //char fileName[25], title[50];
  char fileName[18], title[50];//MB septiembre 2010 liberar memoria
  Date startDate, endDate, nextDate;
  int minPeriod, dayPeriod;
  struct pubItem* nextPubItem;
  struct pubItem* nextPubEvent;
} PubItem;

//Número máximo de contenidos publicitarios
#define MAXPUBITEMS             500

void insertPubItem(PubItem *item);

void deletePubList();

int parsePubFile(char *file, int checkMode);

void insertPubEvent(PubItem *event);

void deletePubEventList();

int getDaysOfMonth(int month, int year);

int checkTime(Date* date1, Date* date2);

int checkDates(Date* date1, Date* date2);

void generatePubEventList();

void updatePubEvent(Date *fakeDate);

void pubEventDispatcher(void *arg);

int segundosHastaEventoPublicitario(int posicion);

//5.99X plat 417 
int playPubEvent(char *cuniaFileName, int inmediato);


#endif
