#ifndef _CANAL_H_
#define _CANAL_H_

#include "horas.h"

//Item de horarios
typedef struct canItem
{
  char id[6];
  int dayWeek;//Mayo 2010
  Date startDate, endDate, nextDate;//MB Mayo 2010
  int vol;
  struct canItem* nextCanItem;
  struct canItem* nextCanEvent;
} CanItem;


void insertCanItem(CanItem *item);

void deleteCanList();

int parseCanFile(char *file, int checkMode);

void insertCanEvent(CanItem *event);

void deleteCanEventList();

void generateCanEventList();

void updateCanEvent(Date *fakeDate);

void canEventDispatcher(void *arg);

int programedChannelChange(int channel);

void initCan();

int readChannel(char *ch);

int readHour(char *h);

int readMinute(char *m);

int readVolume(char *v);

int readDateDay(char *dt);

int readDateMonth(char *dt);

int readDateYear(char *dt);

int readDayWeek(char *d);

int nextEvent(int first);

int buscaCanalAnterior();

int buscaCanal(int i);

#endif
