/**********************************************************************************
 * @file canal.c
 * @brief Gestiona las listas de canales y de eventos de cambios de canal y volumen
 * @author Spinlogic
 * @date 05-12-2016
 * @details
 *
 *
 * @version 6.00
 * @date
 * @author
 * @note
 *
 *********************************************************************************/

#include "HiloIP.h"
#include "canal.h"
#include "libLCD/liblcd.h"
#include <stdio.h>
#include <string.h>
#include <pthread.h>
#include <time.h>

#include "MADcom.h"
#include "MADmus.h"
#include "MADpub.h"
#include "id3parser.h"
#include "encriptacion.h"
#include "tratamientos.h"
#include "parserConfig.h"
#include "canal.h"
#include "mixer.h"
#include "ppp.h"
#include "Lista-Estatica.h"
#include "udp.h"
#include "AudioCom.h"
#include "listenerControl.h"
#include "publicidad.h"


/*Declaraciones globales*/

CanItem *firstCanItem = NULL;
CanItem *lastCanItem = NULL;
CanItem canItemList[MAXCHN];

int canItemCount = 0;

CanItem *firstCanEvent=NULL, *lastCanEvent=NULL;
int canEventCount = 0;

int changeChannelHour = 1;

int generateChangeChannel = 0;

int errorDisp = 1;

int channelAfter = 0;

int first=1;

/* Variables globales pertenecientes a otros modulos */

extern pthread_mutex_t changeChannelLock, chnFileAccessLock, volumeLock, pubPlayingLock, pauseAudioLock, displayAccessLock, stopCanLock, displayAccessLock, standByLock, boxBlockedLock, endStopCanLock;


extern volatile int isPubLocked, stopCan, connectionProcess, standByState, pauseAudioFlag, changeAudio, boxBlocked, endStopCan;

extern char line1[128], line2[128], audioLength[6];

extern int currentVolume, lastVolume;///< se encuentran en mixer.c

extern int channelCount;

extern char *config[TOKENS];

int CHANNEL_UNKNOWN;

extern int lastChannelChange;

extern int pubPlaying;

extern char msgDebug[64];//MB Abril 2010

extern unsigned short int debugOn;//MB Abril 2010

extern volatile int endChangeChannel;

extern int listaCanales;
//Semaforo para el acceso concurrente a la lista de eventos publicitarios
pthread_mutex_t modificandoEventosCanalLock = PTHREAD_MUTEX_INITIALIZER;



/** @brief Inserta en la lista de canales un nuevo elemento
    @param item Elemento de canal a insertar
    @returns
    @details

    @see
*/

void insertCanItem(CanItem *item)
{

  //TRACE(DEBUG_CRITICAL,"INSERTCANITEM\n");
  if (firstCanItem == NULL)
    {
      firstCanItem = item;
      lastCanItem = item;
    }
  else
    {
      lastCanItem->nextCanItem = item;
      lastCanItem = item;
    }
  canItemCount++;
  TRACE(DEBUG_CRITICAL,"insertCanItem canItemCounttttttt %d\n", canItemCount);
  TRACE(DEBUG_CRITICAL,"inserto item START \t%d:%d\t%s\t%d/%d/%d\t%d\n", item->startDate.hour, item->startDate.minute, item->id, item->startDate.day,item->startDate.month, item->startDate.year, item->dayWeek);
  TRACE(DEBUG_CRITICAL,"inserto item END \t%d:%d\t%s\t%d/%d/%d\t%d\n", item->endDate.hour, item->endDate.minute, item->id, item->endDate.day,item->endDate.month, item->endDate.year, item->dayWeek);
  TRACE(DEBUG_CRITICAL,"Inserto item NEXT \t%d:%d\t%s\t%d/%d/%d\t%d\n", item->nextDate.hour, item->nextDate.minute, item->id, item->nextDate.day,item->nextDate.month, item->nextDate.year, item->dayWeek);

}

/** @brief Elimina todos los items de la lista de canales
    @param
    @returns
    @details

    @see
*/


void deleteCanList()
{
  firstCanItem = NULL;
  lastCanItem = NULL;
  canItemCount = 0;
  TRACE(DEBUG_CRITICAL,"deleteCanList canItemCounttttttt %d\n", canItemCount);
  remove(LASTNUMCHNFILECAN);//5.99H
  //TRACE(DEBUG_CRITICAL,"DELETECANITEM\n");
}

/** @brief Procesa un fichero de canales y añade cada entrada a la lista de canales
    @param file Localizacion del fichero a procesar
    @param checkMode Noooo loooo seeeee
    @returns
    @details FUNCION NUEVA

    @see
*/



int parseCanFile(char *file, int checkMode)
{
#ifdef YUXING
	FILE *canFile = NULL;
#endif
	int i, error = 0, tabCount = 0, lineCounter = 0, checkModeCnt = 0,  br = 0, hourFound = 0, day = 0, hora = 0, minuto = 0, month = 0, year = 0;
	char lineBuffer[FILEBUFFSIZE], logLine[128], tmpStr[11];
	char *result, *result2, *tmpBuff, *tmpBuff2, *ptr, *lastLineBuffer;
	CanItem *newCanItem = NULL;
	MappedFile chnMf;
	
	
	//TRACE(DEBUG_CRITICAL,"FUNCION PARSECANFILE\n");
	pthread_mutex_lock(&modificandoEventosCanalLock);

	canItemCount = 0;
	TRACE(DEBUG_CRITICAL,"parseCanFile canItemCounttttttt %d\n", canItemCount);
	if (!checkMode) pthread_mutex_lock(&chnFileAccessLock);
#ifdef YUXING	
	if ((canFile=fopen(file, "r"))!=NULL)

#endif
	{
	 TRACE(DEBUG_CRITICAL,"DENTRO DE IF PARSE\n");
	if (mapFile(file, &chnMf))
	{
	 	lastLineBuffer = NULL;
	 	while (readMapLine(&chnMf, lineBuffer, &lineCounter, lastLineBuffer, &br)>0)
		{
			if ((ptr = strstr(lineBuffer, CHNIDHC/*[HORARIO]*/))!=NULL)
				hourFound = 1;
		
		
	
			if (hourFound) 
			{
				TRACE(DEBUG_CRITICAL,"hourFound\n");
		
{
				if ((ptr = strstr(lineBuffer, CHNIDHC))!=NULL)
				{
					TRACE(DEBUG_CRITICAL, "while1!!!!!!!!!\n");
					if (checkMode)
						checkModeCnt=1;
					else
						error = 1;
					continue;
				}
				else
				{
 					error = 0;
					tabCount = 0;
					for (i=0; i<strlen(lineBuffer); i++)
					{
						if (lineBuffer[i]=='\t')
						tabCount++;
					}
					TRACE(DEBUG_CRITICAL, "tabCount: %d\n", tabCount);
	
				if (tabCount!=7)
				{
					sprintf(logLine, "parseCanFile() Error en Listado de Horarios de canal(Linea %d)",lineCounter);
					writeLog(logLine, 4, 1);

					if(debugOn)
					{
						snprintf(msgDebug, 48, "Error en Listado de Horarios de canal Linea %d",lineCounter);
						msgDebug[strlen(msgDebug)-1] = '\0';
						sendDebug(NULL, config[4], msgDebug);
					}
					
					error = 1;
					checkModeCnt=0;
				}
				else
				{
					int idx = 0;
					checkModeCnt=0;
		
					if (!checkMode)
					{
						newCanItem = &canItemList[canItemCount];
						newCanItem->nextCanItem = NULL;
					}
		
				result = strtok_rr(lineBuffer, '\t', &tmpBuff);//
				TRACE(DEBUG_CRITICAL, "result:%s\n",result);
				
				while(idx !=8)//MB Mayo 2010
				{
					TRACE(DEBUG_CRITICAL, "while!!!\n");
					
					idx++;

					switch (idx)
					{
						case 1:
							TRACE(DEBUG_CRITICAL, "CASE1\n");
								if (strstr(result, CHNID) == NULL)
								{
									error = 1;
									TRACE(DEBUG_CRITICAL, "error canal!!!!!!!!!\n");
									TRACE(DEBUG_CRITICAL, "result:%s\n",result);
									idx=8;
								}
								break;
							TRACE(DEBUG_CRITICAL, "error1111111111111111111111111111: %d\n", error);

						case 2:
							TRACE(DEBUG_CRITICAL, "CASE2\n");
								TRACE(DEBUG_CRITICAL, "result:%s\n",result);
								if (strlen(result)==6)
								{
									if((readChannel(result)) == 1)
									{
										if (!checkMode)
										{
											TRACE(DEBUG_CRITICAL, "CASEEEEE2.1!!!!!!!!!\n");
											strncpy(newCanItem->id, result, strlen(result));
											TRACE(DEBUG_CRITICAL, "CASEEEEE2.2!!!!!!!!!\n");
											newCanItem->id[strlen(result)] = '\0';
											TRACE(DEBUG_CRITICAL, "CASEEEEE2.3!!!!!!!!!\n");
										}
									}
								}
								else
								{
									error = 1;
									idx=8;
									TRACE(DEBUG_CRITICAL, "error id!!!!!!!!!\n");
								}
								TRACE(DEBUG_CRITICAL, "error1111111111111111111111111112: %d\n", error);
								break;


						case 3:
							TRACE(DEBUG_CRITICAL, "CASE3!!!!!!!!!\n");
							if(strcmp(result, "=")!=0)
							{
								error = 1;
								idx=8;
							}
							TRACE(DEBUG_CRITICAL, "error1111111111111111111111111113: %d\n", error);
						break;
						
						case 4:
							TRACE(DEBUG_CRITICAL, "CASE4!!!!!!!!!\n");
								TRACE(DEBUG_CRITICAL, "result:%s\n",result);
								result2 = NULL;
								
								if ((strlen(result)<6)&&(strlen(result)>2))
								{
									strcpy(tmpStr, result);
									result2 = strtok_rr(tmpStr, ':', &tmpBuff2);
									result2 = strtok_rr(NULL, ':', &tmpBuff2);
									TRACE(DEBUG_CRITICAL, "result2:%s\n",result2);
									if ((hora=readHour(tmpStr)) != -1)
									{
										TRACE(DEBUG_CRITICAL, "horaD:%d\n",hora);
										if (!checkMode) newCanItem->startDate.hour = hora;
									}
									else error = 1;
								
								}
								else error = 1;
								
								if ((result2!=NULL))
								{
									if((minuto=readMinute(result2)) != -1)
									{
										TRACE(DEBUG_CRITICAL, "minutoD:%d\n",minuto);
										if (!checkMode) newCanItem->startDate.minute = minuto;
									}
									else error = 1;

								}
								else error = 1;

								if (error)
								{
									sprintf(logLine, "parseCanFile() Error en Hora de programación de canales(Linea %d)", lineCounter);
									writeLog(logLine, 4, 1);
									if(debugOn)
									{
										snprintf(msgDebug, 48, "Error en Hora de programación de canales Linea %d", lineCounter);
										msgDebug[strlen(msgDebug)-1] = '\0';
										sendDebug(NULL, config[4], msgDebug);
									}
									idx=8;
									TRACE(DEBUG_CRITICAL, "error Hora!!!!!!!!!\n");
								}
								TRACE(DEBUG_CRITICAL, "error1111111111111111111111111114: %d\n", error);
							break;
						
						case 5:
								TRACE(DEBUG_CRITICAL, "CASE5!!!!!!!!!\n");
								TRACE(DEBUG_CRITICAL, "result:%s\n",result);
								switch (readVolume(result))
								{
								case -1:
									if (!checkMode) 
										newCanItem->vol = 0;
									break;
								case 0:
									if (!checkMode) 
										newCanItem->vol = 200;
									break;
								case 1:
									if (!checkMode) 
										newCanItem->vol = atoi(result);
									break;
								case 2:
									error = 1;
									break;
								default:
									break;
								}
							
							if (error)
							{
								
								sprintf(logLine, "parseCanFile() Error en volumen Listado de canales (Linea %d)", lineCounter);
								writeLog(logLine, 4, 1);
								
								if(debugOn)
								{
									snprintf(msgDebug, 48, "Error en volumen Listado de canales (Linea %d)", lineCounter);
									msgDebug[strlen(msgDebug)-1] = '\0';
									sendDebug(NULL, config[4], msgDebug);
								}
								idx=8;
							}
							TRACE(DEBUG_CRITICAL, "error1111111111111111111111111115: %d\n", error);
							break;
						
							case 6:
								TRACE(DEBUG_CRITICAL, "CASE6!!!!!!!!!\n");
								TRACE(DEBUG_CRITICAL, "result:%s\n",result);
								result2 = NULL;
								if ((strlen(result)<11)&&(strlen(result)>7))
								{
									strcpy(tmpStr, result);
									result2 = strtok_rr(tmpStr, '/', &tmpBuff2);
									if((day=readDateDay(result2)) != -1)
									{
										if (!checkMode)
											newCanItem->startDate.day = day;
									}
									else error = 1;
											
									result2 = strtok_rr(NULL, '/', &tmpBuff2);
									if((month=readDateMonth(result2)) != -1)
									{
										if (!checkMode)
											newCanItem->startDate.month = month;
									}
									else error = 1;
									result2 = strtok_rr(NULL, '/', &tmpBuff2);
									if((year=readDateYear(result2)) != -1)
									{
										if (!checkMode)
											newCanItem->startDate.year = year;
									}
									else error = 1;
								}
								else error = 1;

								if (error)
								{
									sprintf(logLine, "parseCanFile() Error en Fecha Inicio en Horarios Canal (Linea %d)", lineCounter);
									writeLog(logLine, 4, 1);
									if(debugOn)
									{
										snprintf(msgDebug, 48, "Error en Fecha Inicio en Horarios Canal %d", lineCounter);
										msgDebug[strlen(msgDebug)-1] = '\0';
										sendDebug(NULL, config[4], msgDebug);
									}
									idx=8;
								}
								TRACE(DEBUG_CRITICAL, "error1111111111111111111111111116: %d\n", error);
							break;
						
							case 7:
								TRACE(DEBUG_CRITICAL, "CASE7!!!!!!!!!\n");
								TRACE(DEBUG_CRITICAL, "result:%s\n",result);
								result2 = NULL;
								if ((strlen(result)<11)&&(strlen(result)>7))
								{
									strcpy(tmpStr, result);
									result2 = strtok_rr(tmpStr, '/', &tmpBuff2);
									if((day=readDateDay(result2)) != -1)
									{
										if (!checkMode)
											newCanItem->endDate.day = day;
									}
									else error = 1;
											
									result2 = strtok_rr(NULL, '/', &tmpBuff2);
									if((month=readDateMonth(result2)) != -1)
									{
										if (!checkMode)
											newCanItem->endDate.month = month;
									}
									else error = 1;
									result2 = strtok_rr(NULL, '/', &tmpBuff2);
									if((year=readDateYear(result2)) != -1)
									{
										if (!checkMode)
											newCanItem->endDate.year = year;
									}
									else error = 1;
			
								}
								else error = 1;

								if (error)
								{
									sprintf(logLine, "parseCanFile() Error en Fecha Fin en Horarios Canal (Linea %d)", lineCounter);
									writeLog(logLine, 4, 1);
									if(debugOn)
									{
										snprintf(msgDebug, 48, "Error en Fecha Fin en Horarios Canal %d", lineCounter);
										msgDebug[strlen(msgDebug)-1] = '\0';
										sendDebug(NULL, config[4], msgDebug);
									}
									idx=8;
								}
								TRACE(DEBUG_CRITICAL, "error1111111111111111111111111117: %d\n", error);
							break;
							case 8:
								TRACE(DEBUG_CRITICAL, "CASE8!!!!!!!!!\n");
								TRACE(DEBUG_CRITICAL, "result:%s\n",result);
								
								if (strlen(result)>0)
								{
									TRACE(DEBUG_CRITICAL, "result mayor que 0\n");
									if((day = readDayWeek(result)) != -1)
										if (!checkMode) newCanItem->dayWeek = day;
								}
								else error = 1;
							
								if (error)
								{
									sprintf(logLine, "parseCanFile() Error en Dia de la semana en Horarios Canal (Linea %d)", lineCounter);
									writeLog(logLine, 4, 1);
								
									if(debugOn)
									{
										snprintf(msgDebug, 48, "Error en Dia de la semana en Horarios Canal %d", lineCounter);
										msgDebug[strlen(msgDebug)-1] = '\0';
										sendDebug(NULL, config[4], msgDebug);
									}
									idx=8;
								}
							TRACE(DEBUG_CRITICAL, "error1111111111111111111111111118: %d\n", error);
							break;
						
						default:
							
						break;
						
					
					}
					result = strtok_rr(NULL, '\t', &tmpBuff);
					//TRACE(DEBUG_CRITICAL, "result:%s!!!!!!!!!\n",result);
				}
				

				if (!error)
				{	TRACE(DEBUG_CRITICAL, "AAAAAAAAAAAAAAAAAAAA!!!!!!!!!\n");	
						if (!checkMode)
						{
							TRACE(DEBUG_CRITICAL, "BBBBBBBBBBBBBBBBBBBBBB!!!!!!!!!\n");
							insertCanItem(newCanItem);
							TRACE(DEBUG_CRITICAL, "CCCCCCCCCCCCCCCCCCCCCC!!!!!!!!!\n");
						}
						else checkModeCnt++;
						TRACE(DEBUG_CRITICAL, "DDDDDDDDDDDDDDDDDDDDD!!!!!!!!!\n");
					lastLineBuffer = NULL;
					TRACE(DEBUG_CRITICAL, "No hay error seguimos\n");
				}
				
				else
				{
						TRACE(DEBUG_CRITICAL, "error salimosssssssssssssssssss\n");
						 lastLineBuffer = NULL;
					 
						TRACE(DEBUG_CRITICAL, "error salimosssssssssssssssssss2\n");
						 break;
				}												   
			//}
		}
		}
		
		}

		}
		
	}
	unmapFile(&chnMf);
	}
#ifdef YUXING
		fclose(canFile);
#endif
	}
//#ifdef YUXING 140710
	else
	{
		error = 1;
		writeLog("parseCanFile() ERROR: Imposible abrir fichero de programación horaria de canales", 4, 1);
		//MB Abril 2010
		if(debugOn)
		{
		strcpy(msgDebug,"No puedo abrir fichero horario de canales");
		sendDebug(NULL, config[4], msgDebug);
		}
	} 
//#endif

	pthread_mutex_unlock(&modificandoEventosCanalLock);

	if (checkMode) error = checkModeCnt;
	else pthread_mutex_unlock(&chnFileAccessLock); 
	
	return error;
}


/** @brief Inserta un evento de cambio de canal en la lista de horarios de canal
    @param event Evento a insertar
    @returns
    @details NUEVA

    @see
*/


void insertCanEvent(CanItem *event)
{
	int i = 0, find = 0;
	CanItem *tmpEvent = NULL, *lastTmpEvent = NULL;
	struct tm endTime, startTime;
	
	TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent\n");



	TRACE(DEBUG_CRITICAL,"events\t%d:%d\t%s\t%d/%d/%d\t%d\n", event->startDate.hour, event->startDate.minute, event->id, event->startDate.day,event->startDate.month, event->startDate.year, event->dayWeek);
	TRACE(DEBUG_CRITICAL,"events\t%d:%d\t%s\t%d/%d/%d\t%d\n", event->endDate.hour, event->endDate.minute, event->id, event->endDate.day,event->endDate.month, event->endDate.year, event->dayWeek);
	TRACE(DEBUG_CRITICAL,"events\t%d:%d\t%s\t%d/%d/%d\t%d\n", event->nextDate.hour, event->nextDate.minute, event->id, event->nextDate.day,event->nextDate.month, event->nextDate.year, event->dayWeek);



	if (firstCanEvent == NULL)
	{
		firstCanEvent = event;
		lastCanEvent = event;
	}
	else
	{

		while(i<canEventCount)
		{
			TRACE(DEBUG_CRITICAL, "IIIIIIII %d\n", i);
			if (i==0) tmpEvent = firstCanEvent;
			else
			{
				//lastTmpEvent = tmpEvent;
				//tmpEvent = tmpEvent->nextCanEvent;
				TRACE(DEBUG_CRITICAL,"SIGUIENTE1.1\t%d:%d\t%s\t%d/%d/%d\t%d\n", tmpEvent->startDate.hour, tmpEvent->startDate.minute, tmpEvent->id, tmpEvent->startDate.day,tmpEvent->startDate.month, tmpEvent->startDate.year, tmpEvent->dayWeek);
			
			}

			TRACE(DEBUG_CRITICAL,"tmps\t%d:%d\t%s\t%d/%d/%d\t%d\n", tmpEvent->startDate.hour, tmpEvent->startDate.minute, tmpEvent->id, tmpEvent->startDate.day,tmpEvent->startDate.month, tmpEvent->startDate.year, tmpEvent->dayWeek);
			TRACE(DEBUG_CRITICAL,"tmpe\t%d:%d\t%s\t%d/%d/%d\t%d\n", tmpEvent->endDate.hour, tmpEvent->endDate.minute, tmpEvent->id, tmpEvent->endDate.day,tmpEvent->endDate.month, tmpEvent->endDate.year, tmpEvent->dayWeek);
			TRACE(DEBUG_CRITICAL,"tmpnext\t%d:%d\t%s\t%d/%d/%d\t%d\n", tmpEvent->nextDate.hour, tmpEvent->nextDate.minute, tmpEvent->id, tmpEvent->nextDate.day,tmpEvent->nextDate.month, tmpEvent->nextDate.year, tmpEvent->dayWeek);
			

			//Menor insertamos aqui
			
			if(diffTimes((&event->nextDate), (&tmpEvent->nextDate)) > 0)
			{
				TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent3\n");
				find = 1;
				break;
			}
			else if((event->nextDate.hour == tmpEvent->nextDate.hour))//Hora igual
			{
				if(event->nextDate.minute < tmpEvent->nextDate.minute)
				{
					TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent3.1\n");
					find = 1;
					break;
				}
				else if((event->nextDate.minute == tmpEvent->nextDate.minute))//minuto igual
				{
					if (event->dayWeek < tmpEvent->dayWeek)
					{
						TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent3.11\n");
						find = 1;
						break;
					}
					else if (event->dayWeek > tmpEvent->dayWeek)
					//else if (event->dayWeek < tmpEvent->dayWeek)VERRR
					{
						if(i+1<canEventCount)
						{	TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent3.12\n");
							lastTmpEvent = tmpEvent;
							tmpEvent = tmpEvent->nextCanEvent;
							i++;
							find = 1;//z7
						}

					}
					else
					{
						TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent3.13\n");
						while (((event->dayWeek == tmpEvent->dayWeek))||((event->dayWeek == 8) || ((tmpEvent->dayWeek == 8)) ))//dia igual
						{
							TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent2\n");
							TRACE(DEBUG_CRITICAL,"EVENT\t%s\t%d:%d\t%d\n", event->id, event->nextDate.hour, event->nextDate.minute, event->dayWeek);
							TRACE(DEBUG_CRITICAL,"TMPEVENT\t%s\t%d:%d\t%d\n", tmpEvent->id, tmpEvent->nextDate.hour, tmpEvent->nextDate.minute, tmpEvent->dayWeek);
					
							//Ver si fecha inicio y fecha de fin esta dentro de rango, si es asi me lo cepillo si no avanzo al siguiente
							
							//igual insertamos y miramos siguiente
							endTime.tm_mday = tmpEvent->endDate.day;
							endTime.tm_mon = tmpEvent->endDate.month - 1;
							endTime.tm_year = tmpEvent->endDate.year - 1900;
							endTime.tm_hour = tmpEvent->startDate.hour;
							endTime.tm_min = tmpEvent->startDate.minute;
							endTime.tm_sec = tmpEvent->startDate.second;
							
							startTime.tm_mday = event->startDate.day;
							startTime.tm_mon = event->startDate.month - 1;
							startTime.tm_year = event->startDate.year - 1900;
							startTime.tm_hour = event->startDate.hour;
							startTime.tm_min = event->startDate.minute;
							startTime.tm_sec = event->startDate.second;
							if (difftime(mktime(&startTime), mktime(&endTime)) <= 0)
							{
								
								TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent5\n");
								tmpEvent->dayWeek = event->dayWeek;
								strcpy(tmpEvent->id, event->id);
								tmpEvent->startDate = event->startDate;
								tmpEvent->endDate = event->endDate;
								tmpEvent->nextDate = event->nextDate;
								//tmpEvent->nextHour = event->nextHour; 
								tmpEvent->vol = event->vol;
								canEventCount--;
								find = 2;//VERRR
								break;
							}
							else
							{
								TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent3.14\n");
								if(i+1<canEventCount)
								{
									lastTmpEvent = tmpEvent;
									tmpEvent = tmpEvent->nextCanEvent;
									TRACE(DEBUG_CRITICAL,"SIGUIENTE\t%d:%d\t%s\t%d/%d/%d\t%d\n", tmpEvent->startDate.hour, tmpEvent->startDate.minute, tmpEvent->id, tmpEvent->startDate.day,tmpEvent->startDate.month, tmpEvent->startDate.year, tmpEvent->dayWeek);
									i++;
								
								}
								else 
									break;
							}
						}
					}

				}
				else if(i+1<canEventCount)
				{
					lastTmpEvent = tmpEvent;
					tmpEvent = tmpEvent->nextCanEvent;
					TRACE(DEBUG_CRITICAL, "IIIIIIII2 %d\n", i);
					TRACE(DEBUG_CRITICAL,"SIGUIENTE2\t%d:%d\t%s\t%d/%d/%d\t%d\n", tmpEvent->startDate.hour, tmpEvent->startDate.minute, tmpEvent->id, tmpEvent->startDate.day,tmpEvent->startDate.month, tmpEvent->startDate.year, tmpEvent->dayWeek);
			
					
				}
			}
			else if(i+1<canEventCount)
				{
					lastTmpEvent = tmpEvent;
					tmpEvent = tmpEvent->nextCanEvent;
					TRACE(DEBUG_CRITICAL, "IIIIIIII3 %d\n", i);
					TRACE(DEBUG_CRITICAL,"SIGUIENTE3\t%d:%d\t%s\t%d/%d/%d\t%d\n", tmpEvent->startDate.hour, tmpEvent->startDate.minute, tmpEvent->id, tmpEvent->startDate.day,tmpEvent->startDate.month, tmpEvent->startDate.year, tmpEvent->dayWeek);
			
					
				}
			
			

			if (find) break;
			i++;
		}
		if (find != 2)
		{

			TRACE(DEBUG_CRITICAL,"event canal\t%s\t%d:%d\t%d\n", event->id, event->nextDate.hour, event->nextDate.minute, event->dayWeek);
			TRACE(DEBUG_CRITICAL,"tmpEvent canal\t%s\t%d:%d\t%d\n", tmpEvent->id, tmpEvent->nextDate.hour, tmpEvent->nextDate.minute, tmpEvent->dayWeek);
			TRACE(DEBUG_CRITICAL,"firstCanEvent canal\t%s\t%d:%d\t%d\n", firstCanEvent->id, firstCanEvent->nextDate.hour, firstCanEvent->nextDate.minute, firstCanEvent->dayWeek);
			TRACE(DEBUG_CRITICAL,"lastCanEvent  \t%s\t%d:%d\t%d\n", lastCanEvent->id, lastCanEvent->nextDate.hour, lastCanEvent->nextDate.minute, lastCanEvent->dayWeek);
			if (tmpEvent == firstCanEvent)
			{
				TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent10\n");
				if (find)
				{
					TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent11\n");
					event->nextCanEvent = firstCanEvent;
					firstCanEvent = event;

				}
				else
				{
					//event->nextCanEvent = firstCanEvent->nextCanEvent;
					if (firstCanEvent->nextCanEvent == NULL)
					lastCanEvent = event;
					firstCanEvent->nextCanEvent = event;
					TRACE(DEBUG_CRITICAL, "Entrando en insertCan2Event12\n");
				}
			}
			else if (tmpEvent == lastCanEvent)
			{
				if (find)
				{
					TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent13\n");//VERRR
					lastTmpEvent->nextCanEvent = event;
					//event->nextCanEvent = lastCanEvent;;
					event->nextCanEvent = tmpEvent;
					lastCanEvent = tmpEvent;
				}
				else
				{
					TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent14\n");//VERR
					lastTmpEvent->nextCanEvent = tmpEvent;
					lastCanEvent = event;
					tmpEvent->nextCanEvent = lastCanEvent;
					
				}
			}
			else
			{
				TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent15\n");
				event->nextCanEvent = tmpEvent;
				lastTmpEvent->nextCanEvent = event;
			}

			TRACE(DEBUG_CRITICAL,"event2 canal\t%s\t%d:%d\t%d\n", event->id, event->nextDate.hour, event->nextDate.minute, event->dayWeek);
			TRACE(DEBUG_CRITICAL,"tmpEvent2 canal\t%s\t%d:%d\t%d\n", tmpEvent->id, tmpEvent->nextDate.hour, tmpEvent->nextDate.minute, tmpEvent->dayWeek);
			TRACE(DEBUG_CRITICAL,"firstCanEvent2 canal\t%s\t%d:%d\t%d\n", firstCanEvent->id, firstCanEvent->nextDate.hour, firstCanEvent->nextDate.minute, firstCanEvent->dayWeek);
			TRACE(DEBUG_CRITICAL,"lastCanEvent2  \t%s\t%d:%d\t%d\n", lastCanEvent->id, lastCanEvent->nextDate.hour, lastCanEvent->nextDate.minute, lastCanEvent->dayWeek);
			
		}
	}
	
	canEventCount++;
	
	tmpEvent = NULL;
	tmpEvent = firstCanEvent;
	TRACE(DEBUG_CRITICAL, "Entrando en insertCanEvent16\n");



	for (i=0; i<canEventCount; i++)
	{
		
		TRACE(DEBUG_CRITICAL,"canal\t%s\t%d:%d\t%d\n", tmpEvent->id, tmpEvent->nextDate.hour, tmpEvent->nextDate.minute, tmpEvent->dayWeek);
		if(i+1<canEventCount)
			tmpEvent = tmpEvent->nextCanEvent;
	}
}

/** @brief Borra todos los elementos de la lista de eventos 
    @pram 
    @returns
    @details

    @see
*/


void deleteCanEventList()
{
  pthread_mutex_lock(&modificandoEventosCanalLock);

  memset(&canItemList[0], '\0', sizeof(CanItem)*MAXCHN);
			
  firstCanEvent = NULL;
  lastCanEvent = NULL;
  canEventCount = 0;
  //TRACE(DEBUG_CRITICAL,"DELETECANEVENTLIST\n");
  pthread_mutex_unlock(&modificandoEventosCanalLock);
}


/** @brief Genera la lista de eventos 
    @param 
    @returns 
    @details

    @see
*/


void generateCanEventList()
{
  int i;
  CanItem *canItem = firstCanItem;
  
  struct tm pdh, endTime, startTime; 
  time_t intps;

  
  Date nextTmpDate;
  struct tm tmpStart, tmpEnd;
  
  TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLISTMB\n");
  pthread_mutex_lock(&modificandoEventosCanalLock);
  TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLISTMB2\n");
  intps = time(NULL); //fecha actual
  localtime_r(&intps, &pdh);
  
  // Clean the pub events list
  firstCanEvent = NULL;
  
  endTime.tm_isdst = pdh.tm_isdst;
  startTime.tm_isdst = pdh.tm_isdst;
  tmpStart.tm_isdst = pdh.tm_isdst;
  tmpEnd.tm_isdst = pdh.tm_isdst;
  TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLISTMB canItemCounttttttt %d\n", canItemCount);  
    
 
  

  
  for (i = 0; i < canItemCount; i++, canItem = canItem->nextCanItem)
  {
	
	  TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLIS1.1\n");
	  endTime.tm_mday = canItem->endDate.day;
      endTime.tm_mon = canItem->endDate.month - 1;
      endTime.tm_year = canItem->endDate.year - 1900;
      endTime.tm_hour = canItem->startDate.hour;
	  endTime.tm_min = canItem->startDate.minute;
      endTime.tm_sec = canItem->startDate.second;


     
	 if(difftime(mktime(&endTime), intps) < 0){
	 TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLIST2\n");
	 TRACE(DEBUG_CRITICAL," item END \t%d:%d\t%s\t%d/%d/%d\t%d\n", canItem->endDate.hour, canItem->endDate.minute, canItem->id, canItem->endDate.day,canItem->endDate.month, canItem->endDate.year, canItem->dayWeek);
  
	
	if(debugOn)
	{
		snprintf(msgDebug, 48, "Cambio a canal %s esta fuera de rango", canItem->id);
		msgDebug[strlen(msgDebug)-1] = '\0';
		sendDebug(NULL, config[4], msgDebug);
	}
	////MB Julio 2010 5.99Jprueba
	
	continue;
	  }
      TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLIST3\n");
      
	  startTime.tm_mday = canItem->startDate.day;
      startTime.tm_mon = canItem->startDate.month - 1;
      startTime.tm_year = canItem->startDate.year - 1900;
      startTime.tm_hour = canItem->startDate.hour;
      startTime.tm_min = canItem->startDate.minute;
      startTime.tm_sec = canItem->startDate.second;
	  TRACE(DEBUG_CRITICAL,"FORGENERATE\n");


      
    
	 if(difftime(intps, mktime(&startTime)) < 0){
	 TRACE(DEBUG_CRITICAL, "El canal %s esta antes de su cambio\n", canItem->id);
	
	if(debugOn)
	{
		snprintf(msgDebug, 48, "Cambio %s antes de primera fecha", canItem->id);
		msgDebug[strlen(msgDebug)-1] = '\0';
		sendDebug(NULL, config[4], msgDebug);
	}
	memcpy(&(canItem->nextDate), &(canItem->startDate), sizeof(Date));	   	   
	insertCanEvent(canItem);
	continue;	    
	  }
      
      memcpy(&tmpStart, &startTime, sizeof(struct tm));

	  
	   memcpy(&tmpEnd, &startTime, sizeof(struct tm));
      tmpEnd.tm_hour = endTime.tm_hour;
      tmpEnd.tm_min = endTime.tm_min;


      if(difftime(mktime(&tmpEnd), mktime(&endTime)) > 0){
	TRACE(DEBUG_CRITICAL, "Me he pasado de dia, paso del cambio id %s\n", canItem->id);
	//MB Abril 2010
	if(debugOn)
	{
		snprintf(msgDebug, 48, "Pasado el dia, paso del cambio a %s", canItem->id);
		msgDebug[strlen(msgDebug)-1] = '\0';
		sendDebug(NULL, config[4], msgDebug);
	}
	
	continue;
      }
        
	   if(difftime(intps, mktime(&tmpStart)) <= 0){
	   TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLIST4\n");
		  
	if(debugOn)
	{
		snprintf(msgDebug, 48, "Pasado el dia, paso del cambio a %s", canItem->id);
		msgDebug[strlen(msgDebug)-1] = '\0';
		sendDebug(NULL, config[4], msgDebug);
	}
	//MB Julio 2010
	insertCanEvent(canItem);
	continue;
	  }

	nextTmpDate.year = tmpStart.tm_year + 1900;
	nextTmpDate.month = tmpStart.tm_mon + 1;
	nextTmpDate.day = tmpStart.tm_mday;
	nextTmpDate.hour = tmpStart.tm_hour;
	nextTmpDate.minute = tmpStart.tm_min;
	TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLIST5\n");
	TRACE(DEBUG_CRITICAL, "Cambio de canal %s\n", asctime(&tmpStart));
	memcpy(&(canItem->nextDate), &nextTmpDate, sizeof(Date));	   	   
	TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLIST5.1\n");
	insertCanEvent(canItem);
	TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLIST6\n");
	continue;	    
      
	  nextTmpDate.month = pdh.tm_mon;
	  nextTmpDate.day = pdh.tm_year;
	   nextTmpDate.year = tmpStart.tm_year + 1900;
      nextTmpDate.month = tmpStart.tm_mon + 1;
      nextTmpDate.hour = tmpStart.tm_hour;
      nextTmpDate.minute = tmpStart.tm_min;
	  TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLIST7\n");
      TRACE(DEBUG_CRITICAL, "Cambio de canal %s\n", asctime(&tmpStart));
      memcpy(&(canItem->nextDate), &nextTmpDate, sizeof(Date));	   	   
      TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLIST7.1\n");
	  insertCanEvent(canItem);
	  TRACE(DEBUG_CRITICAL,"GENERATECANEVENTLIST8\n");
      continue;	    
	}
  //TRACE(DEBUG_CRITICAL,"FINGENERATE\n");
  pthread_mutex_unlock(&modificandoEventosCanalLock);
}



/** @brief Lanza el cambio de canal en el momento indicado por las fechas
    @param 
    @returns 
    @details //MODIFICADA

    @see
*/
void canEventDispatcher(void *arg)
{
	CanItem *nextCanEvent = firstCanEvent;
	Date currentDate, fakeDate;
	struct tm pdh; 
	time_t intps;
	int foundEvent = 0, cnt = 0;
	FILE *fd;

	int channelIndex, i, error;
	char logLine[128];

	TRACE(DEBUG_CRITICAL, "canEventDispatcherRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRRR\n");
	first=1;
	deleteCanEventList();
	deleteCanList();
	TRACE(DEBUG_CRITICAL, "Antes de parsear Horario canales RRRRRRRRR\n");
	errorDisp = parseCanFile(CANFILE, 0);
	TRACE(DEBUG_CRITICAL, "parseCAn devuelve : %d\n",errorDisp);
	/*sleep(10);*/
	
	if(!errorDisp)
	{
		TRACE(DEBUG_CRITICAL, "canEventDispatcher1\n");
		generateCanEventList();
		changeChannelHour = 1;
		generateChangeChannel = 1;
		
	}
	while (!listaCanales) sleep(1);//5.98
	for(;;)
	{
		
        //if (canEventCount && (!pauseAudioFlag))//5.99UParcheVprueba
		if ((!pauseAudioFlag))
        {
            if(!errorDisp)
			{
				TRACE(DEBUG_CRITICAL, "canEventDispatcher2\n");
			if(changeChannelHour)
			{
				TRACE(DEBUG_CRITICAL, "canEventDispatcher3\n");
				foundEvent = nextEvent(first);
				if(changeChannelHour)
					first = 0;
				nextCanEvent = firstCanEvent;
			TRACE(DEBUG_CRITICAL, "nextEventttttt devuelveeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeeee : %d\n", foundEvent);
			if(foundEvent!=-1)
			{
				
				TRACE(DEBUG_CRITICAL, "canEventCount essssssss : %d\n", canEventCount);
				for (i=0; i<foundEvent; i++)
				{
					TRACE(DEBUG_CRITICAL,"BUSCO tmpEvent canal\t%s\t%d\t%d\n", nextCanEvent->id, nextCanEvent->startDate.hour, nextCanEvent->dayWeek);
					TRACE(DEBUG_CRITICAL, "nextEventttttt cont : %d\n", i);
					if (i+1<canEventCount)
						nextCanEvent = nextCanEvent->nextCanEvent;
				}
				changeChannelHour = 0;
				if (nextCanEvent !=NULL){
				TRACE(DEBUG_CRITICAL, "canEventDispatcher4\n");
				TRACE(DEBUG_CRITICAL,"Proximo cambio al canal %s \n", nextCanEvent->id);
				}
				

				localtime_r(&intps, &pdh);
				currentDate.day = pdh.tm_mday;
				currentDate.month = pdh.tm_mon + 1;
				currentDate.year = pdh.tm_year + 1900;
				currentDate.hour = pdh.tm_hour;
				currentDate.minute = pdh.tm_min;
				currentDate.second = pdh.tm_sec;
				memcpy(&fakeDate, &currentDate, sizeof(Date));
				TRACE(DEBUG_CRITICAL, "canEventDispatcher5\n");

				TRACE(DEBUG_CRITICAL,"CAMBIOOO será\t%s\t%d:%d\t%d\n", nextCanEvent->id, nextCanEvent->nextDate.hour, nextCanEvent->nextDate.minute, nextCanEvent->dayWeek);
				
				TRACE(DEBUG_CRITICAL, "canEventDispatcher10\n");
				pthread_mutex_lock(&chnFileAccessLock);//prueba 020816
				changeChannelHour = 1;
				generateChangeChannel = 1;
				pthread_mutex_unlock(&chnFileAccessLock);
				TRACE(DEBUG_CRITICAL,"CAMBIOOO dentro\t%s\t%d:%d\t%d\n", nextCanEvent->id, nextCanEvent->nextDate.hour, nextCanEvent->nextDate.minute, nextCanEvent->dayWeek);
				
				while (pubPlaying)
				{
					TRACE(DEBUG_CRITICAL,"Esperando a que termine la publicidad.\n");	
					sleep(1);/// Espera 100 milisegundos antes de intentar el cambio de canal nuevamente
				}

				pthread_mutex_lock(&volumeLock);
				if (nextCanEvent->vol != 0)
					lastVolume = nextCanEvent->vol;
				else
				{
					lastVolume = currentVolume;
					if (lastVolume == 0)
						lastVolume = 50;
				}
				
				if (nextCanEvent->vol == 200)
					lastVolume = 0;

				TRACE(DEBUG_CRITICAL,"lastVolumeeeeee %d\n", lastVolume);
				pthread_mutex_unlock(&volumeLock);
				
				if(changeChannelHour)
				{
					channelIndex = getChannelIndex(nextCanEvent->id);/// Se encuentra el indice del canal a sintonizar en el array de canales
					TRACE(DEBUG_CRITICAL,"tmpEventcambioo apunta a canal\t%s\t%d\t%d\n", nextCanEvent->id, nextCanEvent->startDate.hour, nextCanEvent->dayWeek);
					sleep(5);
					TRACE(DEBUG_CRITICAL, "canEventDispatche11\n");
					if(pauseAudioFlag)
					{
						TRACE(DEBUG_CRITICAL,"SALIMOS DE CAMBIO ESTAMOS EN PAUSA\n");
						break;
					}
					if (channelIndex==CHANNEL_UNKNOWN)
					{
						TRACE(DEBUG_CRITICAL,"Error: Canal %s no encontrado.\n", nextCanEvent->id);
						changeChannelHour = 1;
					}

					else if(!programedChannelChange(channelIndex))/// Se lanza el cambio de canal indicado en el mensaje
					{
						TRACE(DEBUG_CRITICAL, "canEventDispatcher12EEEEEEEEEEEEEEEEEEEEEE\n");
					}
					else 
					{
						  pthread_mutex_lock(&volumeLock);
						  sleep(1);

						  TRACE(DEBUG_CRITICAL,"lastVolumeeeeee222 %d\n", lastVolume);
						  setVolume(lastVolume, 1);//MB Enero 2011

						  pthread_mutex_unlock(&volumeLock);
						  changeChannelHour = 1;

						  TRACE(DEBUG_CRITICAL, "canEventDispatcher13\n");
						  snprintf(logLine, 128, "CAMBIOCANAL#%s#E", nextCanEvent->id);
						  writeLog(logLine, 2, 0);
						
						  sendCambioCanal(config[4], nextCanEvent->id, "E");
						
						  sendEntidad(config[4], "CAMBIOCANAL E", nextCanEvent->id, "EVENTO MY.CAN",  1);

				  
						  if ((fd = fopen(LASTCHNFILE, "w"))!=NULL)
						  {
							fprintf(fd, "%d", channelIndex);
							fflush(fd);
							fsync(fileno(fd));
							fclose(fd);
						  }
						  if ((fd = fopen(LASTNUMCHNFILE, "w"))!=NULL)
						  {
							 fprintf(fd, "CANAL=%s\n", nextCanEvent->id);
							 fflush(fd);
							 fsync(fileno(fd));
							 fclose(fd);
						  }
						   if ((fd = fopen(LASTNUMCHNFILECAN, "w"))!=NULL)
						  {
							 fprintf(fd, "CANAL=%s\n", nextCanEvent->id);
							 fflush(fd);
							 fsync(fileno(fd));
							 fclose(fd);
						  }
						
					}
				TRACE(DEBUG_CRITICAL, "canEventDispatcher14\n");

				changeChannelHour = 0;
				
				TRACE(DEBUG_CRITICAL, "canEventDispatcher15\n");
				
				}
}
sleep(1);
}
}              
        }
        else//5.99K
        {
            if(endStopCan==0)
            {
                
                endStopCan = 1;
                TRACE(DEBUG_CRITICAL, "endStopCan1 ¿¿¿¿¿¿¿¿¿¿¿¿¿\n");
                
            }
            
        }
		while(cnt < 60)
		{
			if(!pauseAudioFlag)
			{       
				pthread_mutex_lock(&boxBlockedLock);
				if (!boxBlocked)
				{
					//TRACE(DEBUG_CRITICAL, "canEventDispatcher6\n");
					pthread_mutex_lock(&stopCanLock);
					if (stopCan == 2)
					{	
						TRACE(DEBUG_CRITICAL, "canEventDispatcher7\n");
						deleteCanEventList();
						deleteCanList();
						TRACE(DEBUG_CRITICAL, "stopCan a 1 ¿¿¿¿¿¿¿¿¿¿¿¿¿\n");
						error = parseCanFile(CANFILE, 0);
						TRACE(DEBUG_CRITICAL, "parseCAn devuelve : %d\n",error);
						if(!error)
						{
							TRACE(DEBUG_CRITICAL, "canEventDispatcher8\n");
							generateCanEventList();
							changeChannelHour = 1;
							stopCan = 0;
							pthread_mutex_lock(&endStopCanLock);
							endStopCan = 1;
							TRACE(DEBUG_CRITICAL, "endStopCan1 ¿¿¿¿¿¿¿¿¿¿¿¿¿\n");
							pthread_mutex_unlock(&endStopCanLock);
						}
						TRACE(DEBUG_CRITICAL, "canEventDispatcher9\n");
						pthread_mutex_unlock(&stopCanLock);
					}
					else pthread_mutex_unlock(&stopCanLock);
				}

				pthread_mutex_unlock(&boxBlockedLock);
			}
			if(!pauseAudioFlag)
				break; 
			cnt++;
			sleep(1);

		}
		cnt = 0;
		
		if(endChangeChannel)
			changeChannelHour = 1;
		usleep(100);//6.00B
	} //bucle infinito
}


int programedChannelChange(int channel)
{
	int countExit = 0;
	int interval = channelsInterval(channel);
	TRACE(DEBUG_CRITICAL,"Cambiando al canal %d. Intervalo: %d\n", channel, interval);
	
	/// Se comprueba que existen canales
	if (channelCount == 0)
	{
		TRACE(DEBUG_CRITICAL,"No se puede cambiar el canal: lista de canales vacía.\n");
		return 0;
	}
	
	if(interval==0)
	{
		TRACE(DEBUG_CRITICAL,"El canal de índice %d ya está sintonizado.\n", channel);
		//5.99I
		sendEntidad(config[4], "CAMBIOCANAL", "NO REALIZADO" , "YA ESTA SINTONIZADO",  1);
		return 0;
	}

	//MB Enero 2011
	if(canalesBloqueados[channel].bloqueado)
	{
		TRACE(DEBUG_CRITICAL,"El canal de índice %d está bloqueado.\n", channel);
		//5.99I
		sendEntidad(config[4], "CAMBIOCANAL", "NO REALIZADO" , "ESTA BLOQUEADO",  1);
		//MB Abril 2010
		if(debugOn)
		{
		snprintf(msgDebug, 48, "El canal de índice %d está bloqueado", channel);
		msgDebug[strlen(msgDebug)-1] = '\0';
		sendDebug(NULL, config[4],msgDebug);
		}
		return 0;

	}
	
	

	for(;;)
	{
		TRACE(DEBUG_CRITICAL,"El canal1111.\n");
		/// Operaciones de cambio de canal: control de semáforos
		if (pthread_mutex_trylock(&chnFileAccessLock) == 0)/// Intento de acceso al fichero de canales
		{
			TRACE(DEBUG_CRITICAL,"El canal1112221.\n");
			pthread_mutex_unlock(&chnFileAccessLock);
			pthread_mutex_lock(&pubPlayingLock);
			if (pubPlaying)
			{
				pthread_mutex_unlock(&pubPlayingLock);
				sleep(0.1);/// Espera 100 milisegundos antes de intentar el cambio de canal nuevamente
				continue;/// Si se está reproduciendo publicidad se vuelve a entrar en el bucle, y se continua intentando el cambio de canal
					 ///	hasta que sea posible hacer el cambio de canal.
			}
			pthread_mutex_unlock(&pubPlayingLock);
        	TRACE(DEBUG_CRITICAL,"El canal1333111.\n");
			pthread_mutex_lock(&pauseAudioLock);
			if (!pauseAudioFlag)
			{
				TRACE(DEBUG_CRITICAL,"El canal111444441.\n");
				//pthread_mutex_lock(&displayAccessLock);
				showMessage(-1, 0, MSG_CAMBIO_0, MSG_WAIT, 5, 6);
				//pthread_mutex_unlock(&displayAccessLock);
			}
			TRACE(DEBUG_CRITICAL,"El 5555555555.\n");
			pthread_mutex_unlock(&pauseAudioLock);
			TRACE(DEBUG_CRITICAL,"El canal166666666666666111.\n");
			changeChannel(interval, 1); 
			sleep(1);
			//pthread_mutex_lock(&displayAccessLock);
			setline(5, " ");
			setline(6, " ");
			//pthread_mutex_unlock(&displayAccessLock);


			lastChannelChange = (interval > 0)?1:(-1);/// Por ultimo se da el valor adecuado a lastChannelChange

			
			return 1;
		}
		else
		{
			sleep(0.1);/// Espera 100 milisegundos antes de intentar el cambio de canal nuevamente
			countExit++;
			if (countExit == 10000)
			{
				TRACE(DEBUG_CRITICAL, "Count %d exit 15 segundossssssssssssssssssssssssssssss.\n", countExit);
				countExit = 0;
				TRACE(DEBUG_CRITICAL, "Limpiado count %d exit 15 segundossssssssssssssssssssssssssssss.\n", countExit);
				pthread_mutex_unlock(&chnFileAccessLock);

			}
			continue;/// Si no se puede acceder al fichero de cambio de canal, se sigue intentando hasta que sea posible.
		}
	}
}


/** @brief Crea el directorio de Canales /CAN Iniciliación del mismo
    @details 

    @see 
*/
void initCan()
{
	struct stat st;
	
	if (stat(CANDIR, &st)==-1)
	{
		//TRACE(DEBUG_CRITICAL,"IFINITCAN\n");
	 	while (mkdir(CANDIR, 0700) < 0)
	 	{
	  		//TRACE(DEBUG_CRITICAL,"initCAN() ERROR: Imposible crear Directorio /CAN\n");
	  		fflush(stdin);
	  		sleep(1);
	 	}
	}
	
}


/**
	 @brief Parse the channel code
	 @details 
	 * <br/> Should be a number between 000000 - 999999
	 *
	 * @param ch the channel code
	 * @return 1, if successful
	 */
int readChannel(char *ch)
{
	int channel;
	TRACE(DEBUG_CRITICAL, "canallllllll:%s\n",ch);
	channel = atoi(ch);
	TRACE(DEBUG_CRITICAL, "canall entero:%d\n",channel);
	if(0<=channel<=999999)
		return 1;
	else return 0;

}

/**
	 @brief Parse the hour init
	 @details 
	 * <br/> Should be a number between 0 - 23
	 *
	 * @param h the channel code
	 * @return 1, if successful
	 */
int readHour(char *h)
{
	char *result, *tmpBuff;
	int hora;
	
	TRACE(DEBUG_CRITICAL, "tmpHora:%s\n",h);
	
	result = strtok_rr(h, ':', &tmpBuff);
	TRACE(DEBUG_CRITICAL, "result:%s\n",result);
	if (result!=NULL)
	{
		hora = atoi(result);
		TRACE(DEBUG_CRITICAL, "Hora:%d\n",hora);
		if ((hora>=0) || hora>=23)
			return hora;
		else
			return -1;
		

	}
	else
		return -1;
}


/**
	 @brief Parse the minute init
	 @details 
	 * <br/> Should be a number between 0 - 59
	 *
	 * @param h the channel code
	 * @return 1, if successful
	 */
int readMinute(char *m)
{
	int minuto;
	
	TRACE(DEBUG_CRITICAL, "tmpminuto:%s\n",m);
	
	if ((m!=NULL))
	{
		minuto = atoi(m);
		TRACE(DEBUG_CRITICAL, "MINUTI:%d\n",minuto);
		if (minuto<60 && minuto>=0)
			return minuto;
		else
			return -1;
	}
	else return -1;
}
		
		

/**
	 @brief Parse the volume level
	 @details 
	 * <br/> Should be a number between 0 - 100
	 *
	 * @param v the channel code
	 * @return 1, if successful
	 */
int readVolume(char *v)
{
	int vol;
	if ((strlen(v)==0) || strstr(v, " "))
		return -1;
	else if(strstr(v, "M"))
	{
		return 0;
	}
	vol = atoi(v);
	TRACE(DEBUG_CRITICAL, "TMP Volumen:%d\n",vol);
	if (((vol>=0)&&(vol<=100)) && (vol%5 == 0))
		return 1; 
	else return 2;

}


/**
	 @brief Parse date
	 @details 
	 * <br/> Should be a format dd/mm/yyyy
	 *
	 * @param dt the channel code
	 * @return 1, if successful
	 */
int readDateDay(char *dt)
{
	int date;
	TRACE(DEBUG_CRITICAL, "resultD:%s\n",dt);
	if ((dt!=NULL))
	{
	date = atoi(dt);
	TRACE(DEBUG_CRITICAL, "dateD:%d\n",date);
	if ((date<1)||(date>31))
	{
		TRACE(DEBUG_CRITICAL, "dateD devuelveeeeeee -1\n");
		return -1;
	}
	else
		return date;
	}
	else 
		return -1;
}
/**
	 @brief Parse date
	 @details 
	 * <br/> Should be a format dd/mm/yyyy
	 *
	 * @param dt the channel code
	 * @return 1, if successful
	 */
int readDateMonth(char *dt)
{
	int date;
	
	TRACE(DEBUG_CRITICAL, "resultM:%s\n",dt);
	if ((dt!=NULL))
	{
		date = atoi(dt);
		TRACE(DEBUG_CRITICAL, "dateM:%d\n",date);
		if ((date<1)||(date>12))
		{
			TRACE(DEBUG_CRITICAL, "dateMonth devuelveeeeeee -1\n");
			return -1;
		}
		else
			return date;
	}
	else
		return -1;
}
/**
	 @brief Parse date
	 @details 
	 * <br/> Should be a format dd/mm/yyyy
	 *
	 * @param dt the channel code
	 * @return 1, if successful
	 */
int readDateYear(char *dt)
{
	int date;
	TRACE(DEBUG_CRITICAL, "resultY:%s\n",dt);
	if ((dt!=NULL))
	{
			date = atoi(dt);
			TRACE(DEBUG_CRITICAL, "dateY:%d\n",date);
			if ((date<1900)||(date>3000))
			{
				TRACE(DEBUG_CRITICAL, "dateYEAR devuelveeeeeee -1\n");
				return -1;
			}
			else 
				return date;
		
	}
	else
		return -1;
}

/**
	 @brief Parse day week
	 @details 
	 * <br/> Should be a format dd/mm/yyyy
	 *
	 * @param dt the channel code
	 * @return 1, if successful
	 */
int readDayWeek(char *d)
{
	int day;
	day = atoi(d);
	if ((day<1)||(day>8))
		return -1;
	if(day == 7)
		day = 0;
	return day;
}

/**
	 @brief next change event
	 @details 
	 * <br/> 
	 *
	 * @param first if found before
	 * @return n, if successful, -1 not exist
	 */

int nextEvent(int first)
{
	Date currentDate, fakeDate;
	struct tm pdh, endTime, startTime; 
	time_t intps;
	CanItem *tmpEvent = NULL;
	int encontrado = 0;
	int pasado= 0;
	int  i=0, k=-1;

	for(;;)
	{
		TRACE(DEBUG_CRITICAL,"canEventCounttttttttttttttt %d\n", canEventCount);
		if (canEventCount)
		{		
			intps=time(NULL); 
			localtime_r(&intps, &pdh);
			TRACE(DEBUG_CRITICAL,"FORCANEVENT\n");
			currentDate.day = pdh.tm_mday;
			currentDate.month = pdh.tm_mon + 1;
			currentDate.year = pdh.tm_year + 1900;
			currentDate.hour = pdh.tm_hour;
			currentDate.minute = pdh.tm_min;
			currentDate.second = pdh.tm_sec;
			memcpy(&fakeDate, &currentDate, sizeof(Date));
			TRACE(DEBUG_CRITICAL,"tmpEvent currentDate1 a canal\t%d:%d\t%d\t%d\t%d\n", currentDate.hour, currentDate.minute, currentDate.day, currentDate.month, currentDate.year);
			TRACE(DEBUG_CRITICAL,"tmpEvent fakeDate1 a canal\t%d:%d\t%d\t%d\t%d\n", fakeDate.hour, fakeDate.minute, fakeDate.day, fakeDate.month, fakeDate.year);

			
	        if(tmpEvent==NULL ||(diffTimes(&(tmpEvent->nextDate), &(fakeDate)) != 0))
		       tmpEvent = firstCanEvent;
			for (i=0; i<canEventCount; i++)
			{
				TRACE(DEBUG_CRITICAL,"tmpEvent1 apunta a canal\t%s\t%d:%d\t%d\t%d\t%d\t%d\n", tmpEvent->id, tmpEvent->nextDate.hour, tmpEvent->nextDate.minute, tmpEvent->dayWeek, tmpEvent->nextDate.day, tmpEvent->nextDate.month, tmpEvent->nextDate.year);	
				startTime.tm_mday = tmpEvent->startDate.day;
				startTime.tm_mon = tmpEvent->startDate.month - 1;
				startTime.tm_year = tmpEvent->startDate.year - 1900;
				startTime.tm_hour = tmpEvent->startDate.hour;
				startTime.tm_min = tmpEvent->startDate.minute;
				startTime.tm_sec = tmpEvent->startDate.second;

				endTime.tm_mday = tmpEvent->endDate.day;
				endTime.tm_mon = tmpEvent->endDate.month - 1;
				endTime.tm_year = tmpEvent->endDate.year - 1900;
				endTime.tm_hour = tmpEvent->startDate.hour;
				endTime.tm_min = tmpEvent->startDate.minute;
				endTime.tm_sec = tmpEvent->startDate.second;
				if((diffTimes(&(tmpEvent->nextDate), &(fakeDate)) == 0))//Hora igual
				{
					if (((pdh.tm_wday == tmpEvent->dayWeek) || (tmpEvent->dayWeek == 8)) && ((difftime(intps, mktime(&startTime)) >= 0) && (difftime(mktime(&endTime), intps) >= 0)))//dia igual y en fecha z7
					{
						encontrado = 1;
						TRACE(DEBUG_CRITICAL,"ENCONTRADOOOOOOOOOOOO\n");///verrrrrrrr aqiiiii
						k=i;
						break;
					}
					else
					{
						//buscamos siguiente evento
						if (i+1<canEventCount)
						{
							TRACE(DEBUG_CRITICAL,"VAMOS AL SIGUIENTEEEEEE\n");
							tmpEvent = tmpEvent->nextCanEvent;
						}
						else if (first)
						{
							//RECORRE 0 A COUNT BUSCANDO AL DIA ANTERIOR E INSERTA
							TRACE(DEBUG_CRITICAL,"HAY QUE BUSCAR EL ANTERIOR\n");
							if(canEventCount == 1)
							{
								TRACE(DEBUG_CRITICAL,"SOLO tenemos un evento\n");
								k=0;
								encontrado = 1;
								break;
							}
							else
							{
								k=buscaCanal(i);
								first = 0;
								if(k!=-1)
								{
									encontrado = 1;
									TRACE(DEBUG_CRITICAL,"ENCONTRADOOOOOOOOOOOO ANTERIOR\n");///verrrrrrrr aqiiiii
									break;

								}
								else
								{
									TRACE(DEBUG_CRITICAL,"NO TENEMOS ANTERIOR SALIMOS\n");
									k=-1;
									break;
								}
							}
						}
						else //no hay evento que valga
						{
							TRACE(DEBUG_CRITICAL,"NO HAY EVENTO QUE VALGA\n");
							k=-1;
							break;
						}

					}
				}
				else if((diffTimes(&(tmpEvent->nextDate), &(fakeDate)) > 0))
				{
					
					//EL SIGUIENTE CAMBIO TODAVIA NO LE TOCA
					TRACE(DEBUG_CRITICAL," PASADO VAMOS AL SIGUIENTEEEEEE\n");
					//buscamos siguiente evento
					if (i+1<canEventCount)
					{
						TRACE(DEBUG_CRITICAL,"BUSCAMOS AL SIGUIENTEEEEEE\n");
						tmpEvent = tmpEvent->nextCanEvent;
					}
					else if(first)
					{
							//RECORRE 0 A COUNT BUSCANDO AL DIA ANTERIOR E INSERTA
						TRACE(DEBUG_CRITICAL,"HAY QUE BUSCAR EL ANTERIOR2\n");
						if(canEventCount == 1)
						{
							TRACE(DEBUG_CRITICAL,"SOLO tenemos un evento\n");
							k=0;
							encontrado = 1;
							break;
						}
						else
						{
							k=buscaCanal(i);
							first = 0;
							if(k!=-1)
							{
								encontrado = 1;
								TRACE(DEBUG_CRITICAL,"ENCONTRADOOOOOOOOOOOO ANTERIOR2\n");///verrrrrrrr aqiiiii
								break;

							}
							else
							{
									TRACE(DEBUG_CRITICAL,"NO TENEMOS ANTERIOR SALIMOS\n");
									k=-1;
									break;
							}
						}
					}

				}
				else if((diffTimes(&(tmpEvent->nextDate), &(fakeDate)) < 0))
				{
					if (first)
					{
							//RECORRE 0 A COUNT BUSCANDO AL DIA ANTERIOR E INSERTA
						TRACE(DEBUG_CRITICAL,"HAY QUE BUSCAR EL ANTERIOR3\n");
						if(canEventCount == 1)
						{
							TRACE(DEBUG_CRITICAL,"SOLO tenemos un evento\n");
							k=0;
							encontrado = 1;
							break;
						}
						else
						{
							k=buscaCanal(i);
							first = 0;
							if(k!=-1)
							{
								encontrado = 1;
								TRACE(DEBUG_CRITICAL,"ENCONTRADOOOOOOOOOOOO ANTERIOR3\n");///verrrrrrrr aqiiiii
								break;

							}
							else
							{
									TRACE(DEBUG_CRITICAL,"NO TENEMOS ANTERIOR SALIMOS\n");
									k=-1;
									break;
							}

						}
					}
					//EL SIGUIENTE CAMBIO TODAVIA NO LE TOCA
					TRACE(DEBUG_CRITICAL,"TODAVIA NO LE TOCA SALIMOSSSSS\n");
					k=-1;
					break;

				}
			
				if (pasado)
				{
					//buscamos siguiente evento
					if (i+1<canEventCount)
						tmpEvent = tmpEvent->nextCanEvent;
				}
				/*if(k==-1)
					break;*/
			
			

		TRACE(DEBUG_CRITICAL,"currentDate Startdate a canal\t%d:%d\t%d\t%d\t%d\n", currentDate.hour, currentDate.minute, currentDate.day, currentDate.month, currentDate.year);
		TRACE(DEBUG_CRITICAL,"fakeDate Startdate a canal\t%d:%d\t%d\t%d\t%d\n", fakeDate.hour, fakeDate.minute, fakeDate.day, fakeDate.month, fakeDate.year);
		TRACE(DEBUG_CRITICAL,"tmpEvent apunta a canal\t%s\t%d:%d\t%d\t%d\t%d\n", tmpEvent->id, tmpEvent->nextDate.hour, tmpEvent->nextDate.minute, tmpEvent->nextDate.day, tmpEvent->nextDate.month, tmpEvent->nextDate.year);
		TRACE(DEBUG_CRITICAL,"tmpEvent Enddate a canal\t%s\t%d:%d\t%d\t%d\t%d\n", tmpEvent->id, tmpEvent->endDate.hour, tmpEvent->endDate.minute, tmpEvent->endDate.day, tmpEvent->endDate.month, tmpEvent->endDate.year);
		TRACE(DEBUG_CRITICAL,"tmpEvent Startdate a canal\t%s\t%d:%d\t%d\t%d\t%d\n", tmpEvent->id, tmpEvent->startDate.hour, tmpEvent->startDate.minute, tmpEvent->startDate.day, tmpEvent->startDate.month, tmpEvent->startDate.year);
		TRACE(DEBUG_CRITICAL,"tmpEvent en for apunta a canal\t%d\t%d\n", pdh.tm_wday, tmpEvent->dayWeek);
	
			}
			if(encontrado)
			break;
			sleep(1);
		}
		else
			k=-1;
			break;
		}
		
	return k;
}

/**
	 @brief found channel event
	 @details 
	 * <br/> 
	 *
	 * @param first if found before
	 * @return n, if successful, -1 not exist
	 */
int buscaCanal(int i)
{
	int j=0, k=-1, encontrado=0;
	CanItem *tmpEvent = NULL;
	struct tm pdh, endTime, startTime;
	time_t intps;
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	tmpEvent = firstCanEvent;
	for (j=0; j<=i; j++)
	{
		startTime.tm_mday = tmpEvent->startDate.day;
		startTime.tm_mon = tmpEvent->startDate.month - 1;
		startTime.tm_year = tmpEvent->startDate.year - 1900;
		startTime.tm_hour = tmpEvent->startDate.hour;
		startTime.tm_min = tmpEvent->startDate.minute;
		startTime.tm_sec = tmpEvent->startDate.second;

		endTime.tm_mday = tmpEvent->endDate.day;
		endTime.tm_mon = tmpEvent->endDate.month - 1;
		endTime.tm_year = tmpEvent->endDate.year - 1900;
		endTime.tm_hour = tmpEvent->startDate.hour;
		endTime.tm_min = tmpEvent->startDate.minute;
		endTime.tm_sec = tmpEvent->startDate.second;
		if (((pdh.tm_wday == tmpEvent->dayWeek) || (tmpEvent->dayWeek == 8)) && ((difftime(intps, mktime(&startTime)) >= 0) && (difftime(mktime(&endTime), intps) >= 0)))
		{
			TRACE(DEBUG_CRITICAL, "Horas evento \t%d equipo \t%d\n", tmpEvent->nextDate.hour, pdh.tm_hour);
			if (tmpEvent->nextDate.hour <= pdh.tm_hour)
			{
				encontrado = 1;
				TRACE(DEBUG_CRITICAL, "ENCONTRADOOOOOOOOOOOO ANTERIOR\n");///verrrrrrrr aqiiiii
				k = j;
				TRACE(DEBUG_CRITICAL, "tmpEvent ENCONTRADOOOOOOOOOOOO ANTERIOR apunta a canal\t%s\t%d:%d\t%d\t%d\t%d\n", tmpEvent->id, tmpEvent->nextDate.hour, tmpEvent->nextDate.minute, tmpEvent->nextDate.day, tmpEvent->nextDate.month, tmpEvent->nextDate.year);
			}
		}
		if (j+1<canEventCount)
		{	
			TRACE(DEBUG_CRITICAL,"SIGUIENTEEEEEE\n");
			tmpEvent = tmpEvent->nextCanEvent;
		}
		else
			break;


	}
	if(!encontrado)
	{
		k=buscaCanalAnterior();
	}


	return k;
}

/**
	 @brief found channel event before
	 @details 
	 * <br/> 
	 *
	 * @param first if found before
	 * @return n, if successful, -1 not exist
	 */
int buscaCanalAnterior(void)
{
	int encontrado=0;
	int j=0, k=-1;
	CanItem *tmpEvent = NULL;
	struct tm pdh, endTime, startTime;
	time_t intps;
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	tmpEvent = firstCanEvent;
	TRACE(DEBUG_CRITICAL,"BUSCA CANAL ANTERIOR\n");
	for (j=0; j<canEventCount; j++)
	{
		startTime.tm_mday = tmpEvent->startDate.day;
		startTime.tm_mon = tmpEvent->startDate.month - 1;
		startTime.tm_year = tmpEvent->startDate.year - 1900;
		startTime.tm_hour = tmpEvent->startDate.hour;
		startTime.tm_min = tmpEvent->startDate.minute;
		startTime.tm_sec = tmpEvent->startDate.second;

		endTime.tm_mday = tmpEvent->endDate.day;
		endTime.tm_mon = tmpEvent->endDate.month - 1;
		endTime.tm_year = tmpEvent->endDate.year - 1900;
		endTime.tm_hour = tmpEvent->startDate.hour;
		endTime.tm_min = tmpEvent->startDate.minute;
		endTime.tm_sec = tmpEvent->startDate.second;
		if (((pdh.tm_wday - 1 == tmpEvent->dayWeek) || (tmpEvent->dayWeek == 8)) && ((difftime(intps, mktime(&startTime)) >= 0) && (difftime(mktime(&endTime), intps) >= 0)))
		{
			encontrado = 1;
			TRACE(DEBUG_CRITICAL,"ENCONTRADOOOOOOOOOOOO ANTERIOR2\n");///verrrrrrrr aqiiiii
			k=j;
			TRACE(DEBUG_CRITICAL,"tmpEvent ENCONTRADOOOOOOOOOOOO ANTERIOR2 apunta a canal\t%s\t%d:%d\t%d\t%d\t%d\n", tmpEvent->id, tmpEvent->nextDate.hour, tmpEvent->nextDate.minute, tmpEvent->nextDate.day, tmpEvent->nextDate.month, tmpEvent->nextDate.year);

		}
		if (j+1<canEventCount)
		{	
			TRACE(DEBUG_CRITICAL,"SIGUIENTEEEEEE\n");
			tmpEvent = tmpEvent->nextCanEvent;
		}
		else
			break;

	}
	return k;

}




