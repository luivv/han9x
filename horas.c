
/** @brief Si no se ponen esas dos cabeceras hay un warning para la compilacion de YuXing
 **/
#ifdef YUXING
#include <stdio.h>
#include <string.h>
#endif

#include "horas.h"
//#include "libLCD/liblcd.h"

/***************************************************************/
/*		  Funciones Comprobaci¢n Hora Y Ficheros			 */
/***************************************************************/

double difftime(time_t t1, time_t t0)
{
  //  TRACE(DEBUG_CRITICAL, "Resta: %d\n", t1 - t0);
	return (double)(t1-t0);
}



int checkTimeSeconds(Date *startDate, Date *nextDate, Date *endDate)
{
	int res = 0;

	time_t time1, time2, time3;
	struct tm tm1, tm2, tm3;

	memset(&tm1, 0, sizeof( struct tm));
	memset(&tm2, 0, sizeof( struct tm));
	memset(&tm3, 0, sizeof( struct tm));
		
	tm1.tm_mday = startDate->day;
	tm1.tm_mon = startDate->month - 1;
	tm1.tm_year = startDate->year - 1900;
	tm1.tm_hour = startDate->hour;
	tm1.tm_min = startDate->minute;
	tm1.tm_sec = startDate->second;
	
	tm2.tm_mday = nextDate->day;
	tm2.tm_mon = nextDate->month - 1;
	tm2.tm_year = nextDate->year - 1900;
	tm2.tm_hour = nextDate->hour;
	tm2.tm_min = nextDate->minute;
	tm2.tm_sec = nextDate->second;
	
	tm3.tm_mday = endDate->day;
	tm3.tm_mon = endDate->month - 1;
	tm3.tm_year = endDate->year - 1900;
	tm3.tm_hour = endDate->hour;
	tm3.tm_min = endDate->minute;
	tm3.tm_sec = endDate->second;
	
	//TRACE(DEBUG_CRITICAL, "Anyo: %d\n", tm1.tm_year);

	time1 = mktime(&tm1);
	time2 = mktime(&tm2);
	time3 = mktime(&tm3);

	//TRACE(DEBUG_CRITICAL, "Anyo: %d\n", tm2.tm_year);


	//TRACE(DEBUG_CRITICAL, "**************\nFecha 1: %d\nFecha 2:%d\nFecha 3: %d\n\n\n\n\n", time1, time2, time3);  

	
	if ((difftime(time2, time1)>=0)&&(difftime(time3, time2)>0))
	 res = 1;
	
	return res;
}

double checkTimeSecondsTwo(Date *endDateConn, Date *currentDate)
{
	int res = 0;

	time_t time1, time2;
	struct tm tm1, tm2;

	memset(&tm1, 0, sizeof( struct tm));
	memset(&tm2, 0, sizeof( struct tm));
	
	tm1.tm_mday = endDateConn->day;
	tm1.tm_mon = endDateConn->month - 1;
	tm1.tm_year = endDateConn->year - 1900;
	tm1.tm_hour = endDateConn->hour;
	tm1.tm_min = endDateConn->minute;
	tm1.tm_sec = endDateConn->second;
	
	tm2.tm_mday = currentDate->day;
	tm2.tm_mon = currentDate->month - 1;
	tm2.tm_year = currentDate->year - 1900;
	tm2.tm_hour = currentDate->hour;
	tm2.tm_min = currentDate->minute;
	tm2.tm_sec = currentDate->second;
	


	time1 = mktime(&tm1);
	time2 = mktime(&tm2);
	
	
	res = difftime(time2, time1);
	
	return res;
}

/**********************************************
		   MIA
***************************************************/
int checkTimesHours(Date *startDate, Date *nextDate, Date *endDate)
{
	int res = 0;

	time_t time1, time2, time3;
	struct tm tm1, tm2, tm3;

#ifdef YUXING	
	tm1.tm_mday = 1;
	tm1.tm_mon = 1;
	tm1.tm_year = 2000;

#endif
	tm1.tm_hour = startDate->hour;
	tm1.tm_min = startDate->minute;
	tm1.tm_sec = 0;

#ifdef YUXING	
	tm2.tm_mday = 1;
	tm2.tm_mon = 1;
	tm2.tm_year = 2000;

#endif	
	tm2.tm_hour = nextDate->hour;
	tm2.tm_min = nextDate->minute;
	tm2.tm_sec = 0;
	
#ifdef YUXING	
	tm3.tm_mday = 1;
	tm3.tm_mon = 1;
	tm3.tm_year = 2000;

#endif		
	tm3.tm_hour = endDate->hour;
	tm3.tm_min = endDate->minute;
	tm3.tm_sec = 0;
	
	time1 = mktime(&tm1);
	time2 = mktime(&tm2);
	time3 = mktime(&tm3);
	
	if ((difftime(time2, time1)>=0)&&(difftime(time3, time2)>0))
	 res = 1;
	
	return res;
}


int checkTimes(Date *startDate, Date *nextDate, Date *endDate)
{
	int res = 0;

	time_t time1, time2, time3;
	struct tm tm1, tm2, tm3;
	
#ifdef YUXING	
	tm1.tm_mday = startDate->day;
	tm1.tm_mon = startDate->month - 1;
	tm1.tm_year = startDate->year - 1900;

#endif
	tm1.tm_hour = startDate->hour;
	tm1.tm_min = startDate->minute;
	tm1.tm_sec = 0;

#ifdef YUXING	
	tm2.tm_mday = startDate->day;
	tm2.tm_mon = startDate->month - 1;
	tm2.tm_year = startDate->year - 1900;

#endif	
	tm2.tm_hour = nextDate->hour;
	tm2.tm_min = nextDate->minute;
	tm2.tm_sec = 0;
	
#ifdef YUXING	
	tm3.tm_mday = startDate->day;
	tm3.tm_mon = startDate->month - 1;
	tm3.tm_year = startDate->year - 1900;

#endif
	tm3.tm_hour = endDate->hour;
	tm3.tm_min = endDate->minute;
	tm3.tm_sec = 0;
	
	time1 = mktime(&tm1);
	time2 = mktime(&tm2);
	time3 = mktime(&tm3);
	
	if ((difftime(time2, time1)>=0)&&(difftime(time3, time2)>0))
	 res = 1;
	
	return res;
}


int compruebaHoraFin(Date startDate, Date endDate, int periodoRepeticion){

  int minutosInicio, minutosFin;

  minutosInicio = startDate.hour * 60;
  minutosInicio += startDate.minute;

  minutosFin = endDate.hour * 60;
  minutosFin += endDate.minute;

  return (minutosFin - minutosInicio) / periodoRepeticion; //el numero de veces que toca la publicidad
  
}

double diffTimes(Date *startDate, Date *nextDate)
{
	int res = 0;

	time_t time1, time2;
	struct tm tm1, tm2;
	
#ifdef YUXING	
	tm1.tm_mday = startDate->day;
	tm1.tm_mon = startDate->month - 1;
	tm1.tm_year = startDate->year - 1900;
#else
#ifdef NETGEM
	tm1.tm_mday = 0;//startDate->day;
	tm1.tm_mon = 0;//startDate->month - 1;
	tm1.tm_year = 0;//startDate->year - 1900;
#endif
#endif
	tm1.tm_hour = startDate->hour;
	tm1.tm_min = startDate->minute;
	tm1.tm_sec = 0;

#ifdef YUXING	
	tm2.tm_mday = startDate->day;
	tm2.tm_mon = startDate->month - 1;
	tm2.tm_year = startDate->year - 1900;
#else
#ifdef NETGEM
	tm2.tm_mday = 0;//startDate->day;
	tm2.tm_mon = 0;//startDate->month - 1;
	tm2.tm_year = 0;//startDate->year - 1900;
#endif
#endif	
	tm2.tm_hour = nextDate->hour;
	tm2.tm_min = nextDate->minute;
	tm2.tm_sec = 0;
	

	time1 = mktime(&tm1);
	time2 = mktime(&tm2);
	
	return (difftime(time2, time1));
}


int checkTimesHoursTwo(Date *startDate, Date *nextDate)
{
	int res = 0;

	time_t time1, time2;
	struct tm tm1, tm2;

#ifdef YUXING	
	tm1.tm_mday = 1;
	tm1.tm_mon = 1;
	tm1.tm_year = 2000;
#else
#ifdef NETGEM
	tm1.tm_mday = 0;//startDate->day;
	tm1.tm_mon = 0;//startDate->month - 1;
	tm1.tm_year = 0;//startDate->year - 1900;
#endif
#endif
	tm1.tm_hour = startDate->hour;
	tm1.tm_min = startDate->minute;
	tm1.tm_sec = 0;

#ifdef YUXING	
	tm2.tm_mday = 1;
	tm2.tm_mon = 1;
	tm2.tm_year = 2000;
#else
#ifdef NETGEM
	tm2.tm_mday = 0;//startDate->day;
	tm2.tm_mon = 0;//startDate->month - 1;
	tm2.tm_year = 0;//startDate->year - 1900;
#endif
#endif	
	tm2.tm_hour = nextDate->hour;
	tm2.tm_min = nextDate->minute;
	tm2.tm_sec = 0;
	
	
	time1 = mktime(&tm1);
	time2 = mktime(&tm2);
	
	res = difftime(time2, time1);
	
	return res;
}