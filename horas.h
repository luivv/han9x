#ifndef _HORAS_H_
#define _HORAS_H_

#include <math.h>
#include <time.h>

typedef struct date
{
	int day, month, year, hour, minute, second;
} Date;

double difftime(time_t t1, time_t t0);
int checkTimeSeconds(Date *startDate, Date *nextDate, Date *endDate);
int checkTimesHours(Date *startDate, Date *nextDate, Date *endDate);
int checkTimes(Date *startDate, Date *nextDate, Date *endDate);
int compruebaHoraFin(Date startDate, Date endDate, int periodoRepeticion);
double checkTimeSecondsTwo(Date *endDateConn, Date *currentDate);
double diffTimes(Date *startDate, Date *nextDate);
int checkTimesHoursTwo(Date *startDate, Date *nextDate);
#endif
