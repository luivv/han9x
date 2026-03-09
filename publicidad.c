/*********************************************************************
 * @file publicidad.c
 * @brief Gestiona las listas de publicidad y de eventos publicitarios
 * @author Javier Chico
 * @date 08-30-2007
 * @details
 *
 *
 * @version
 * @date
 * @author
 * @note
 *
 ********************************************************************/


#include "HiloIP.h"
#include "publicidad.h"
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
#include "mixer.h"
#include "ppp.h"
#include "Lista-Estatica.h"
#include "udp.h"
#include "AudioCom.h"
#include "logs.h"

/*Declaraciones globales*/

PubItem *firstPubItem = NULL;
PubItem *lastPubItem = NULL;
PubItem pubItemList[MAXPUBITEMS];

int pubItemCount = 0;

PubItem *firstPubEvent=NULL, *lastPubEvent=NULL;
int pubEventCount = 0;
int sizeCuniaTotal = 0;//prueba MB Julio 2009
int pubFree = 0;//prueba MB Julio 2009
int cuniaImediata = 0;//5.99X

/* Variables globales pertenecientes a otros modulos */

extern pthread_mutex_t pubLockedLock, stopPubLock, activeChannelLock, standByLock, pauseAudioLock, displayAccessLock, pubPlayingLock, \
  volumeLock, changeAudioLock, playLock, iniFileAccessLock, pubFileAccessLock;




extern volatile int isPubLocked, stopPub, connectionProcess, standByState, pauseAudioFlag, changeAudio;

extern char line6[128], line7[128], audioLength[6];

extern int activeChannel, pubPlaying, pubHasLock, checkHz;

extern int currentVolume, lastVolume;///< se encuentran en mixer.c

extern char *config[TOKENS];

extern char channelList[MAXCHN][CHNLEN+1];///< se encuentra en HiloIP.c

extern char channelListNames[MAXCHN][CHNNAMELEN+3];//By MB Marzo 2009 se encuentra en HiloIP.c


extern int channelNames;//By MB Marzo 2009 para el control de nombres de canal

extern char *pubDir;

extern ID3v1Tag id3v1Tag;

extern char msgDebug[64];//MB Abril 2010

extern unsigned short int debugOn;//MB Abril 2010

//extern int genPlayListBlock;

//#ifdef YUXING
/*typedef struct infoFileList
{
  char filename[128];
  int size;
  int headSize;
  void *fdm;
  struct infoFileList *next;
}inMemory;
*/
inMemory *headP = NULL, *currP = NULL;
extern inMemory *head;
//#endif

//Semaforo para el acceso concurrente a la lista de eventos publicitarios
pthread_mutex_t modificandoEventosPublicidadLock = PTHREAD_MUTEX_INITIALIZER;

//#ifdef YUXING

/** @brief Limpia la estructura de carga de memoria de publicidad.
    @details Limpia la estructura de carga de memoria, así como las variables y punteros que dependen de ella

    @see
*/
void cleanPubMem()
{
  inMemory *aux, *aux2;

  /*aux = headP;
  while(aux)
  {
        TRACE(DEBUG_CRITICAL,"Eliminando %s\n", aux->filename);
        free(aux->fdm);
        aux = aux->next;
	}*/

  aux = headP;
  while(aux)
    {
      TRACE(DEBUG_CRITICAL,"Eliminando %s\n", aux->filename);
      //if(aux->next != NULL)
      aux2 = aux->next;
      free(aux->fdm);
      free(aux);
      aux = aux2;
    }

  headP = NULL;
  currP = NULL;
  sizeCuniaTotal = 0;//Prueba MB tamaño cuñas
  pubFree = 0;
 
  /*
  if(aux)
    free(aux);
  TRACE(DEBUG_CRITICAL,"AUX\n");

  TRACE(DEBUG_CRITICAL,"HEAD\n");
  free(headP);
  headP = NULL;

  if(currP)
  {
    currP = NULL;
  }
  */
  TRACE(DEBUG_CRITICAL,"Limpiadas cuñas de memoria\n");
  //MB Abril 2010
  if(debugOn)
  {
	strcpy(msgDebug,"Limpiadas cuñas de memoria");
	sendDebug(NULL, config[4], msgDebug);
  }
}

/** @brief Comprueba si la cunia esta cargada en memoria.
    @details Devuelve 1 si la encuentra en memoria y 0 si no

    @see
*/
int loadCunia(char *file)
{
  inMemory *aux = headP;
  while(aux)
  {
    if(strstr(aux->filename, file) != NULL)
    {
	aux = NULL;
    	TRACE(DEBUG_CRITICAL, "Cunia almacenada en memoria\n");
	return 1;
    }
    aux = aux->next;
  }
  aux = NULL;
  return 0;
}

/** @brief Retorna la cunia solicitada de memoria.
    @details Si no encuentra la cunia en memoria, devuelve NULL

    @see
*/
inMemory *getCunia(char *file)
{
  inMemory *aux = headP;
  while(aux)
  {
    if(strcmp(aux->filename, file) == 0)
    {
      return aux;
    }
    aux = aux->next;
  }
  aux = NULL;
  return aux;
}

/** @brief Se encarga de cargar en memoria las cunias publicitarias.

    @see
*/
void cargarPub(int fd, char *file, int sizeMem, int sizeFile, int finCab)
{
  int numBuf, i, j, resto;
  char buffer[BUFFERSIZE];
  void *fda;
  char cRead;

  //Reservamos la memoria para la estructura
  currP = (inMemory *)malloc(sizeof(inMemory));
  sprintf(currP->filename, file);
  currP->fdm = malloc(sizeMem);
  currP->size = sizeMem;
  currP->headSize = finCab;
  currP->next = headP;
  headP = currP;
  
  if(currP->fdm != NULL)
  {
    lseek(fd, finCab, SEEK_SET);
      
    numBuf = sizeMem / BUFFERSIZE;
    resto = sizeMem % BUFFERSIZE;
    //TRACE(DEBUG_CRITICAL,"PUB-> El numero de buffers necesario es %d\n", numBuf);
    
    fda = currP->fdm;
    i = 0;
    while(i<numBuf)
    {
      if(read(fd, buffer,BUFFERSIZE))
        {
          //Metemos en memoria la info obtenida en la lectura
          j = 0;
          while(j<BUFFERSIZE)
	    {
	      memset(fda,buffer[j],1);
	      j++;
	      fda += 1;
	    }
	  
        }
      else
	perror("CargarPub: read: ");
      i++;
      //TRACE(DEBUG_CRITICAL,"PUB-> Numero de buffers escritos: %d\n", i);
      
    }//while
    i = 0;
    while(read(fd,&cRead,1) && i < resto)
    {
      memset(fda, cRead, 1);
      fda += 1;
      i++;
    }
    fda = NULL;
  }//if/(curr..
  else{
    TRACE(DEBUG_ERROR, "No hay memoria disponible\n");
	 //MB Abril 2010
	if(debugOn)
	{
		strcpy(msgDebug,"No hay memoria disponible");
		sendDebug(NULL, config[4],msgDebug);
	}
    perror("CargarPub: ");
  }
}

/** @brief Realiza la comprobacion previa a la insercion de las cunias publicitarias en memoria.
    @details Como maximo se permiten introducir en memoria hasta 3 megas de cunias publicitarias. Comprueba si existen ya en memoria previamente.

    @see
*/
int loadPub(char *filename)
{
  int f, finCab = 0, size = 0, tagType, /*sizeCuniaTotal = 0,*/ ret = 0;
  char file[128];
  struct stat stat;

  snprintf(file, 128, "%s%s", pubDir, filename);
  TRACE(DEBUG_CRITICAL,"Comprobamos el fichero: %s\n", file);

  f = open(file, O_RDONLY);
  if (f >= 0)
  {
    if (fstat(f, &stat) != -1 && stat.st_size > 0)
    {
      tagType = id3v1(f);//Compueba si existe la cabecera id3v1
      if (tagType==1) size = stat.st_size - 128;
      else size = stat.st_size;
      //size = stat.st_size - 128;
      //TRACE(DEBUG_CRITICAL,"TAGv1 %d\n", tagType);
      finCab = parseID3V2Tag(f);
      TRACE(DEBUG_CRITICAL,"TAGv2 %d\n", finCab);
	
	  //MB Octubre 2010 para avisar de que existe cabecera
	 // if(finCab)
	 // {
		//TRACE(DEBUG_CRITICAL, "TIENE CABECERA ID3V2\n");
		//pthread_mutex_lock(&iniFileAccessLock);
		//sendID3V2(config[4], file);
		//close(f);
		//  if (remove(file)==0)
		//  { 
		//    TRACE(DEBUG_CRITICAL,"ID3V2.Eliminado el fichero: %s\n", file);
		//    writeLogConexion("DELETE ID3V2 procesado", 1);
		//  }

		//  else
		//  {
		//	writeLogConexion("DELETE ID3V2 no procesado", 1);
		//	//MB Abril 2010
		//	if(debugOn)
		//	{
		//		strcpy(msgDebug,"DELETE ID3V2 no procesado");
		//		sendDebug(NULL, config[4],msgDebug);
		//	}
		//   }
		//   return ret;
  //    	
	 // }



      size -= finCab;
      //size = stat.st_size;
      TRACE(DEBUG_CRITICAL,"SIZE: %d FINCAB %d\n", size, finCab);
      //sizeMemAv = getMem();
      //TRACE(DEBUG_CRITICAL,"Tamano del fichero sin cabeceras %dK. MemAv: %dK\n", size/1024, sizeMemAv);

      //if((sizeMemAv - 1024) >=  size/1024)
      //{
	//if(sizeCuniaTotal/1024 <= (1024*3) && finCab < 227 && finCab !=0)//Reservamos 3 megas para cuñas Nota: se estaban comparando Bytes con KBytes MB Julio2009
	if(sizeCuniaTotal+size/1024 <= (1024*6))//Reservamos 6 megas para cuñas Nota: se estaban comparando Bytes con KBytes MB Julio2009
	{ 
      if(!loadCunia(file))
	  {
	    TRACE(DEBUG_CRITICAL,"Cargando: %s\n", file);
		//MB Abril 2010
		if(debugOn)
		{
			snprintf(msgDebug, 48, "Cargando: %s\n", file);
			msgDebug[strlen(msgDebug)-1] = '\0';
			sendDebug(NULL, config[4], msgDebug);
		}

		TRACE(DEBUG_CRITICAL,"sizeCuniaTotal: %d\n", sizeCuniaTotal);

        cargarPub(f, file, size, stat.st_size, finCab);
	    sizeCuniaTotal += size;
	  }
	    ret = 1;
	}
	else//Pruebas MB julio 09
	{
		/*if (finCab >= 227 || finCab ==0)
			sendCuniaCorrupta(config[4], file);
		else
		{
			pubFree = 1;
			TRACE(DEBUG_CRITICAL,"No caben mas cuñas liberar!!!!!!!!!");
			TRACE(DEBUG_CRITICAL,"sizeCuniaTotal: %d\n", sizeCuniaTotal);
		}*/

		pubFree = 1;
		TRACE(DEBUG_CRITICAL,"No caben mas cuñas liberar!!!!!!!!!");
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"No caben mas cuñas liberar");
			sendDebug(NULL, config[4],msgDebug);
		}

		TRACE(DEBUG_CRITICAL,"sizeCuniaTotal: %d\n", sizeCuniaTotal);
	}
	//}
	}
    close(f);
  }
  else
   TRACE(DEBUG_CRITICAL,"No cargo el fichero\n");
  return ret;
}

//#endif

/** @brief Inserta en la lista de publicidad un nuevo elemento
    @param item Elemento de publicidad a insertar
    @returns
    @details

    @see
*/

void insertPubItem(PubItem *item)
{
  TRACE(DEBUG_WARN,"INSERTPUBITEM\n");
  if (firstPubItem == NULL)
    {
      firstPubItem = item;
      lastPubItem = item;
    }
  else
    {
      lastPubItem->nextPubItem = item;
      lastPubItem = item;
    }
  pubItemCount++;
}

/** @brief Elimina todos los items de la lista de publicidad
    @param
    @returns
    @details

    @see
*/


void deletePubList()
{
  firstPubItem = NULL;
  lastPubItem = NULL;
  pubItemCount = 0;
}

/** @brief Procesa un fichero de publicidad y añade cada entrada a la lista de publicidad
    @param file Localizacion del fichero a procesar
    @param checkMode Noooo loooo seeeee
    @returns
    @details

    @see
*/



int parsePubFile(char *file, int checkMode)
{
	FILE *pubFile = NULL;
	int i, error = 0, tabCount = 0, tmp = 0, lineCounter = 0, checkModeCnt = 0;
	char lineBuffer[FILEBUFFSIZE], logLine[128], tmpStr[11], fileRead[18];
	char *result, *result2, *tmpBuff, *tmpBuff2;
	PubItem *newPubItem = NULL;
	
	TRACE(DEBUG_WARN,"FUNCION PARSEPUBFILE\n");
	pthread_mutex_lock(&modificandoEventosPublicidadLock);

	//By JCC March-2006 - Each time we parse a pub file 
	//pub events list must be set to 0 length
	pubItemCount = 0;
	
	if (!checkMode) pthread_mutex_lock(&pubFileAccessLock);
	
	if ((pubFile=fopen(file, "r"))!=NULL)
	{
		while ((readLine(pubFile, lineBuffer, &lineCounter, NULL)>0) && (pubItemCount < MAXPUBITEMS))
		{
 			error = 0;
			tabCount = 0;
			for (i=0; i<strlen(lineBuffer); i++)
			{
				if (lineBuffer[i]=='\t')
				tabCount++;
			}
	
			if ((tabCount!=8)||(strlen(lineBuffer)<=tabCount*2))
			{
				sprintf(logLine, "parsePubFile() Error en Listado de Publicidad (Linea %d)",lineCounter);
				writeLog(logLine, 4, 1);
				//MB Abril 2010
				if(debugOn)
				{
					snprintf(msgDebug, 48, "Error en Listado de Publicidad (Linea %d)",lineCounter);
					msgDebug[strlen(msgDebug)-1] = '\0';
					sendDebug(NULL, config[4], msgDebug);
				}

				error = 1;
			}
			else
			{
				int idx = 0;
	
				if (!checkMode)
				{
					newPubItem = &pubItemList[pubItemCount];
					newPubItem->nextPubItem = NULL;
				}
	
				result = strtok_rr(lineBuffer, '\t', &tmpBuff);
				if ((result!=NULL)&&(strlen(result)>0))
				{
					if (!checkMode) newPubItem->id = atoi(result);
				}
				else error = 1;
	
				result = NULL; 
	
				while(((result = strtok_rr(NULL, '\t', &tmpBuff)) != NULL)&&(!error))
				{
					idx++;

					switch (idx)
					{
						case 1:
							if (strlen(result)<50)
							{
								if (!checkMode)
								{
									strncpy(newPubItem->title, result, strlen(result));
									newPubItem->title[strlen(result)] = '\0';
								}
							}
							else error = 1;
						break;
						case 2:
							//if (strlen(result)<25)
							if (strlen(result)<18)//MB septiembre 2010 liberar memoria
							{
								if (!checkMode)
								{
									strncpy(newPubItem->fileName, result, strlen(result));
									newPubItem->fileName[strlen(result)] = '\0';
								}
								strcpy(fileRead, result);//MB Junio 2011
							}
							else
							{
								error = 1;
							}
						break;
						case 3:
							result2 = NULL;
							if ((strlen(result)<11)&&(strlen(result)>7))
							{
								strcpy(tmpStr, result);
								result2 = strtok_rr(tmpStr, '/', &tmpBuff2);
								if (result2!=NULL)
								{
									tmp = atoi(result2);
									if ((tmp>=1)&&(tmp<=31))
									{
										if (!checkMode) newPubItem->startDate.day = tmp;
	
										result2 = strtok_rr(NULL, '/', &tmpBuff2);
									}
									else error = 1;
									if ((result2!=NULL)&&(!error))
									{
										tmp = atoi(result2);
										if ((tmp>=1)&&(tmp<=12))
										{
											if (!checkMode) newPubItem->startDate.month = tmp;
											result2 = strtok_rr(NULL, '/', &tmpBuff2);
										}
										else error = 1;
	
										if ((result2!=NULL)&&(!error))
										{
											tmp = atoi(result2);
											if ((tmp>=1900)&&(tmp<=3000))
											{
												if (!checkMode) newPubItem->startDate.year = tmp;
											}
											else error = 1;
										}
										else error = 1;
									}
									else error = 1; 
								}
								else error = 1;
							}
							else error = 1;

							if (error)
							{
								sprintf(logLine, "parsePubFile() Error en Fecha Inicio en Listado de Publicidad (Linea %d)", lineCounter);
								writeLog(logLine, 4, 1);
								//MB Abril 2010
								if(debugOn)
								{
									snprintf(msgDebug, 48, "Error en Fecha Inicio publicidad Linea %d", lineCounter);
									msgDebug[strlen(msgDebug)-1] = '\0';
									sendDebug(NULL, config[4], msgDebug);
								}

							}
						break;
						case 4:
							result2 = NULL;
	
							if ((strlen(result)<6)&&(strlen(result)>2))
							{
								strcpy(tmpStr, result);
								result2 = strtok_rr(tmpStr, ':', &tmpBuff2);
								if (result2!=NULL)
								{
									tmp = atoi(result2);
									if (tmp<=23 && tmp>=0)
									{
										if (!checkMode) newPubItem->startDate.hour = tmp;
	
											result2 = strtok_rr(NULL, ':', &tmpBuff2);
									}
									else error = 1;
									if ((result2!=NULL)&&(!error))
									{
										tmp = atoi(result2);
										if (tmp<60 && tmp>=0)
										{
											if (!checkMode) newPubItem->startDate.minute = tmp;
										}
										else error = 1;
									}
									else error= 1;
								}
								else error =1;
							}
							else error = 1;

							if (error)
							{
								sprintf(logLine, "parsePubFile() Error en Hora Inicio en Listado de Publicidad (Linea %d)", lineCounter);
								writeLog(logLine, 4, 1);
								//MB Abril 2010
								if(debugOn)
								{
									snprintf(msgDebug, 48, "Error en Fecha Inicio publicidad Linea %d", lineCounter);
									msgDebug[strlen(msgDebug)-1] = '\0';
									sendDebug(NULL, config[4], msgDebug);
								}
							}
						break;
						case 5:
							result2 = NULL;
							if ((strlen(result)<6)&&(strlen(result)>2))
							{
								strcpy(tmpStr, result);
								result2 = strtok_rr(tmpStr, ':', &tmpBuff2);
								if (result2!=NULL)
								{
									tmp = atoi(result2);
									if (tmp<=23 && tmp>=0)
									{
										if (!checkMode) newPubItem->endDate.hour = tmp;
											result2 = strtok_rr(NULL, ':', &tmpBuff2);
									}
									else error = 1;
									if ((result2!=NULL)&&(!error))
									{
										tmp = atoi(result2);
										if (tmp<60 && tmp>=0)
										{
											if (!checkMode)
											{
												newPubItem->endDate.minute = tmp;
												if (newPubItem->endDate.hour == newPubItem->startDate.hour)
												{
													if (newPubItem->endDate.minute == newPubItem->startDate.minute) error = 1;
												}
											}
										}
										else error = 1;
									}
									else error = 1;
								}
								else error = 1;
							}
							else error = 1;
							if (error)
							{
								sprintf(logLine, "parsePubFile() Error en Hora Fin en Listado de Publicidad (Linea %d)", lineCounter);
								writeLog(logLine, 4, 1);
								//MB Abril 2010
								if(debugOn)
								{
									snprintf(msgDebug, 48, "Error en Hora Fin publicidad Linea %d", lineCounter);
									msgDebug[strlen(msgDebug)-1] = '\0';
									sendDebug(NULL, config[4], msgDebug);
								}
							}
						break;
						case 6:
							if (strlen(result)>0)
							{
								tmp = atoi(result);
								if ((tmp>0)&&(tmp<=1440))
								{
									if (!checkMode) newPubItem->minPeriod = tmp;
								}
								else error = 1;
							}
							else error = 1;
							if (error)
							{
								sprintf(logLine, "parsePubFile() Error en Periodo Minutos en Listado de Publicidad (Linea %d)", lineCounter);
								writeLog(logLine, 4, 1);
								//MB Abril 2010
								snprintf(msgDebug, 48, "Error en Periodo Minutos publicidad Linea %d", lineCounter);//MB Junio 2011
								if(debugOn)
								{
									//snprintf(msgDebug, 48, "Error en Periodo Minutos publicidad Linea %d", lineCounter);
									msgDebug[strlen(msgDebug)-1] = '\0';
									sendDebug(NULL, config[4], msgDebug);
								}
								sendError(config[4], msgDebug, fileRead);//MB junio 2011
								
							}
						break;
						case 7:
							result2 = NULL;
							if ((strlen(result)<11)&&strlen(result)>7)
							{
								strcpy(tmpStr, result);
								result2 = strtok_rr(tmpStr, '/', &tmpBuff2);
								if (result2!=NULL)
								{
									tmp = atoi(result2);
									if ((tmp>=1)&&(tmp<=31))
									{
										if (!checkMode) newPubItem->endDate.day = tmp;
	
										result2 = strtok_rr(NULL, '/', &tmpBuff2);
									}
									else error = 1;

									if ((result2!=NULL)&&(!error))
									{
										tmp = atoi(result2);
										if ((tmp>=1)&&(tmp<=12))
										{
											if (!checkMode) newPubItem->endDate.month = tmp;
	
											result2 = strtok_rr(NULL, '/', &tmpBuff2);
										}
										else error = 1;
										if ((result2!=NULL)&&(!error))
										{
											tmp = atoi(result2);
											if ((tmp>=1900)&&(tmp<=3000))
											{
												if (!checkMode)
												{
													newPubItem->endDate.year = tmp;
													if (newPubItem->endDate.year < newPubItem->startDate.year) error = 1;
													else if (newPubItem->endDate.year == newPubItem->startDate.year)
													{
														if (newPubItem->endDate.month < newPubItem->startDate.month) error = 1;
														else if (newPubItem->endDate.month == newPubItem->startDate.month)
														{
															if (newPubItem->endDate.day < newPubItem->startDate.day) error = 1;
														}
													}
												}
											}
											else error = 1;
										}
										else error = 1;
									}
									else error = 1;
								}
								else error = 1;
							}
							else error = 1;
							if (error)
							{
								sprintf(logLine, "parsePubFile() Error en Fecha Fin en Listado de Publicidad (Linea %d)", lineCounter);
								writeLog(logLine, 4, 1);
								//MB Abril 2010
								if(debugOn)
								{
									snprintf(msgDebug, 48, "Error en Fecha Fin publicidad Linea %d", lineCounter);
									msgDebug[strlen(msgDebug)-1] = '\0';
									sendDebug(NULL, config[4], msgDebug);
								}
							}
						break;
						case 8:
							if (strlen(result)>0)
							{
								tmp = atoi(result);
								if ((tmp>0)&&(tmp<=366))
								{
									if (!checkMode) newPubItem->dayPeriod = tmp;
								}
								else error = 1;
							}
							else error = 1;
							if (error)
							{
								error = 1;
								sprintf(logLine, "parsePubFile() Error en Periodo Dias en Listado de Publicidad (Linea %d)", lineCounter);
								writeLog(logLine, 4, 1);

								//MB Abril 2010
								if(debugOn)
								{
									snprintf(msgDebug, 48, "Error en Periodo Dias publicidad Linea %d", lineCounter);
									msgDebug[strlen(msgDebug)-1] = '\0';
									sendDebug(NULL, config[4], msgDebug);
								}
							}
						break;
						default:
						break;
					}
				}

				if (!error)
				{
					if (!checkMode) insertPubItem(newPubItem);
					else checkModeCnt++;
				}
			}
		}
		fclose(pubFile); 
	}
	else
	{
		error = 1;
		writeLog("parsePubFile() ERROR: Imposible abrir fichero de Publicidad", 4, 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"Imposible abrir fichero de Publicidad");
			sendDebug(NULL, config[4], msgDebug);
		}
	}

	pthread_mutex_unlock(&modificandoEventosPublicidadLock);

	if (checkMode) error = checkModeCnt;
	else pthread_mutex_unlock(&pubFileAccessLock);	 
	
	return error;
}



/** @brief Inserta un evento publicitario en la lista de eventos publicitarios
    @param event Evento publicitario a insertar
    @returns
    @details

    @see
*/


void insertPubEvent(PubItem *event)
{
	int i = 0, find = 0;
	PubItem *tmpEvent = NULL, *lastTmpEvent = NULL;

	TRACE(DEBUG_CRITICAL, "Entrando en insertPubEvent\n");
	if (firstPubEvent == NULL)
	{
		firstPubEvent = event;
		lastPubEvent = event;
	}
	else
	{
		while(i<pubEventCount)
		{
			if (i==0) tmpEvent = firstPubEvent;
			else
			{
				lastTmpEvent = tmpEvent;
				tmpEvent = tmpEvent->nextPubEvent;
			}
	
			if (event->nextDate.year < tmpEvent->nextDate.year) find = 1;
			else if (event->nextDate.year == tmpEvent->nextDate.year)
			{
				if (event->nextDate.month < tmpEvent->nextDate.month) find = 1;
				else if (event->nextDate.month == tmpEvent->nextDate.month)
				{
					if (event->nextDate.day < tmpEvent->nextDate.day) find = 1;
					else if (event->nextDate.day == tmpEvent->nextDate.day)
					{
						if (event->nextDate.hour < tmpEvent->nextDate.hour) find = 1;
						else if (event->nextDate.hour == tmpEvent->nextDate.hour)
						{
							//6.00 PLAT 312
							if (event->nextDate.minute < tmpEvent->nextDate.minute) find = 1;
						}
					}
				}
			}
			if (find) break;
			i++;
		}
	
		if (tmpEvent == firstPubEvent)
		{
			if (find)
			{
				event->nextPubEvent = firstPubEvent;
				firstPubEvent = event;
			}
			else
			{
				event->nextPubEvent = firstPubEvent->nextPubEvent;
				if (firstPubEvent->nextPubEvent == NULL)
				lastPubEvent = event;
				firstPubEvent->nextPubEvent = event;
			}
		}
		else if (tmpEvent == lastPubEvent)
		{
			if (find)
			{
				lastTmpEvent->nextPubEvent = event;
				event->nextPubEvent = lastPubEvent;
			}
			else
			{
				lastPubEvent->nextPubEvent = event;
				lastPubEvent = event;
			}
		}
		else
		{
			event->nextPubEvent = tmpEvent;
			lastTmpEvent->nextPubEvent = event;
		}
	}
	
	pubEventCount++;
	
	tmpEvent = NULL;
	tmpEvent = firstPubEvent;

#ifdef YUXING
        //Insertamos la publicidad en memoria
	if(!loadCunia(event->fileName) /*&& !pubFree*/)//miramos si flag tamaño. MB prueba Julio 2009
	{
	   TRACE(DEBUG_CRITICAL, "LoadCunia\n");
	   loadPub(event->fileName);
	}
#endif
	for (i=0; i<pubEventCount && i < 20; i++)
	{
		TRACE(DEBUG_CRITICAL,"%d\t%s\t%d/%d/%d\t%d:%d\n", tmpEvent->id, tmpEvent->fileName, tmpEvent->nextDate.day, tmpEvent->nextDate.month, 
			tmpEvent->nextDate.year, tmpEvent->nextDate.hour, tmpEvent->nextDate.minute);
		tmpEvent = tmpEvent->nextPubEvent;
	}
}

int playPubEvent(char *cuniaFileName, int inmediato) //5.99X plat 417
{
  int i = 0, f;
  PubItem *tmpEvent;
  PubItem *backPubEvent;
  Date currentDate;
  char fileName[128];
  PubItem *newPubItem = NULL;
   struct tm pdh; 
  time_t intps;

  TRACE(DEBUG_CRITICAL, "Entrando en la funcion playPubEvent, argumento %s %d\n", cuniaFileName, inmediato);
  if(!inmediato)//6.00 plat 417
  pthread_mutex_lock(&modificandoEventosPublicidadLock);
  {
	  TRACE(DEBUG_CRITICAL, "Despues bloquear\n");
	  if(firstPubEvent == NULL){
	    
		TRACE(DEBUG_CRITICAL, "playPubEvent: No hay ningun evento publicitario\n");
		sendFaltaMP3Local(config[4], cuniaFileName);
		pthread_mutex_unlock(&modificandoEventosPublicidadLock);
		return -1;

	  }
  }
  snprintf(fileName, 128, "%s%s", pubDir, cuniaFileName);
  f = open(fileName, O_RDONLY);
  if(f < 0){

    TRACE(DEBUG_CRITICAL, "playPubEvent: No existe la cunya\n");
    sendFaltaMP3Local(config[4], cuniaFileName);
    pthread_mutex_unlock(&modificandoEventosPublicidadLock);
    return -1;

  }
  close(f);
  
  
  for(i = 0, tmpEvent = firstPubEvent; i < pubEventCount && (strcmp(tmpEvent->fileName, cuniaFileName) != 0); i++, backPubEvent = tmpEvent, tmpEvent = tmpEvent->nextPubEvent) ;

  if(i == pubEventCount){

    TRACE(DEBUG_CRITICAL, "No ha encontrado la cunya\n");

    pthread_mutex_unlock(&modificandoEventosPublicidadLock);
    sendFaltaMP3Local(config[4], cuniaFileName);
    return -1;

  }

 


  if(pubItemCount < MAXPUBITEMS){
    
    newPubItem = &pubItemList[pubItemCount];
    
    //Incremento el minuto en una unidad para que se reproduzca la cunya en el siguiente minuto
	if(inmediato)//6.00 plat 417
	{
		intps = time(NULL); 
		cuniaImediata = 1;
	}
	else
	{
		intps = time(NULL) + 61; 
	}

    localtime_r(&intps, &pdh);
    
    currentDate.day = pdh.tm_mday;
    currentDate.month = pdh.tm_mon + 1;
    currentDate.year = pdh.tm_year + 1900;
    currentDate.hour = pdh.tm_hour;
    
    currentDate.minute = pdh.tm_min;
    currentDate.second = pdh.tm_sec;

    newPubItem->nextDate = currentDate;

    currentDate.minute--;
    newPubItem->startDate = currentDate;

    currentDate.minute += 2;
    newPubItem->endDate = currentDate;

    newPubItem->minPeriod = 60;
    newPubItem->dayPeriod = 7;

    strcpy(newPubItem->fileName, tmpEvent->fileName);
    strcpy(newPubItem->title, tmpEvent->title);
    
    newPubItem->id = MAXPUBITEMS;

    insertPubItem(newPubItem);

    newPubItem->nextPubEvent = firstPubEvent;
    firstPubEvent = newPubItem;

    pubEventCount++;
  }
  else{
    
    pthread_mutex_unlock(&modificandoEventosPublicidadLock);
    return -1;

  }
    
  pthread_mutex_unlock(&modificandoEventosPublicidadLock);

  TRACE(DEBUG_CRITICAL, "Se va a reproducir inmediatamente la cunya %s\n", cuniaFileName);
  //MB Abril 2010
  if(debugOn)
  {
	snprintf(msgDebug, 48, "Se va a reproducir la cunya %s\n", cuniaFileName);
	msgDebug[strlen(msgDebug)-1] = '\0';
	sendDebug(NULL, config[4], msgDebug);
  }
  return 0;

}
  
  
  
  


/** @brief Borra todos los elementos de la lista de eventos publicitario
    @pram 
    @returns
    @details

    @see
*/


void deletePubEventList()
{
  pthread_mutex_lock(&modificandoEventosPublicidadLock);

  memset(&pubItemList[0], '\0', sizeof(PubItem)*MAXPUBITEMS);
			
  firstPubEvent = NULL;
  lastPubEvent = NULL;
  pubEventCount = 0;

  pthread_mutex_unlock(&modificandoEventosPublicidadLock);
}

/** @brief Calcula el numero de dias que tiene un mes
    @param month Mes 
    @param year Anyo
    @returns Dias que tiene el mes del anyo solicitado
    @details

    @see
*/


int getDaysOfMonth(int month, int year)
{
	int daysInMonth[] = {31,28,31,30,31,30,31,31,30,31,30,31};

	if (month>12 || month<1) return -1;
	else if (month==2)
	{
		if (year%4==0)
		{
			if (!((year%100==0)&&(year%400!=0))) return (daysInMonth[month-1]+1);
		}
	}

	return daysInMonth[month-1];
}

/** @brief Compara dos horas
    @param date1 Primera hora a comparar
    @param date2 Segunda hora a comparar
    @returns Un numero positivo si la primera hora es posterior a la segunda, cero si son iguales y un numero negativo si la segunda hora es posterior
    @details

    @see
*/


int checkTime(Date* date1, Date* date2)
{
	int res;
	
	if (date1->hour < date2->hour) res = 1;
	else if (date1->hour > date2->hour) res = -1;
	else
	{
		if (date1->minute < date2->minute) res = 1;
		else if (date1->minute > date2->minute) res = -1;
		else
		{
			if (date1->second < date2->second) res = 1;
			else if (date1->second > date2->second) res = -1;
			else res = 0;
		}
	}
	
	return res;
}

/** @brief Compara dos fechas
    @param date1 Primera fecha a comparar
    @param date2 Segunda fecha a comparar
    @returns Un numero positivo si la primera fecha es posterior a la segunda, cero si son iguales y un numero negativo si la segunda hora es posterior
    @details

    @see
*/


int checkDates(Date* date1, Date* date2)
{
	int res;
	
	if (date1->year < date2->year) res = 1;
	else if (date1->year > date2->year) res = -1;
	else
	{
		if (date1->month < date2->month) res = 1;
		else if (date1->month > date2->month) res = -1;
		else
		{
			if (date1->day < date2->day) res = 1;
			else if (date1->day > date2->day) res = -1;
			else res = 0;
		}
	}

	return res;
}

/** @brief Genera la lista de eventos publicitarios
    @param 
    @returns 
    @details

    @see
*/


void generatePubEventList()
{
  int i;
  PubItem *pubItem = firstPubItem;
  
  struct tm endTime, startTime; 
    
  Date nextTmpDate;
  struct tm tmpStart, tmpEnd;
  struct tm pdh; 
  time_t intps;


  TRACE(DEBUG_CRITICAL,"GENERATEPUBEVENTLISTJCC\n");
  pthread_mutex_lock(&modificandoEventosPublicidadLock);

  
 

  intps = time(NULL); //fecha actual
  localtime_r(&intps, &pdh);
		

  
  //By JCC - March 2006
  // Clean the pub events list
  firstPubEvent = NULL;
  
  
  
  endTime.tm_isdst = pdh.tm_isdst;
  startTime.tm_isdst = pdh.tm_isdst;
  tmpStart.tm_isdst = pdh.tm_isdst;
  tmpEnd.tm_isdst = pdh.tm_isdst;
  

  
  for (i = 0; i < pubItemCount; i++, pubItem = pubItem->nextPubItem)
    {
      

      endTime.tm_mday = pubItem->endDate.day;
      endTime.tm_mon = pubItem->endDate.month - 1;
      endTime.tm_year = pubItem->endDate.year - 1900;
      endTime.tm_hour = pubItem->startDate.hour;
      endTime.tm_min = pubItem->startDate.minute + (compruebaHoraFin(pubItem->startDate, pubItem->endDate, pubItem->minPeriod) * pubItem->minPeriod);
      
      
      endTime.tm_sec = pubItem->endDate.second;

      if(difftime(mktime(&endTime), intps) < 0){
	
	TRACE(DEBUG_CRITICAL, "Hora de fin cunya %d -> %d \t Minuto de fin de la cunya-> %d\n", pubItem->id, endTime.tm_hour, endTime.tm_min);
	TRACE(DEBUG_CRITICAL, "La cunya con id %d esta fuera de rango\n", pubItem->id);
	//MB Abril 2010
	if(debugOn)
	{
		snprintf(msgDebug, 48, "Cunya %d esta fuera de rango", pubItem->id);
		msgDebug[strlen(msgDebug)-1] = '\0';
		sendDebug(NULL, config[4], msgDebug);
	}
	continue;
      }

      
      TRACE(DEBUG_CRITICAL, "Hora de fin cunya %d -> %d \t Minuto de fin de la cunya-> %d\n", pubItem->id, endTime.tm_hour, endTime.tm_min);
      
      startTime.tm_mday = pubItem->startDate.day;
      startTime.tm_mon = pubItem->startDate.month - 1;
      startTime.tm_year = pubItem->startDate.year - 1900;
      startTime.tm_hour = pubItem->startDate.hour;
      startTime.tm_min = pubItem->startDate.minute;
      startTime.tm_sec = pubItem->startDate.second;
      
      if(difftime(intps, mktime(&startTime)) < 0){
	
	TRACE(DEBUG_CRITICAL, "La cunya con id %d esta antes de su primera fecha de reproduccion\n", pubItem->id);
	//MB Abril 2010
	if(debugOn)
	{
		snprintf(msgDebug, 48, "Cunya %d antes de primera fecha de reproduccion", pubItem->id);
		sendDebug(NULL, config[4], msgDebug);
	}
	memcpy(&(pubItem->nextDate), &(pubItem->startDate), sizeof(Date));	   	   
	insertPubEvent(pubItem);
	continue;	    
      }
      
      memcpy(&tmpStart, &startTime, sizeof(struct tm));
      memcpy(&tmpEnd, &startTime, sizeof(struct tm));
      
      tmpEnd.tm_hour = endTime.tm_hour;
      tmpEnd.tm_min = endTime.tm_min;
      
      while(difftime(intps, mktime(&tmpEnd)) > 0){
	
	

	tmpStart.tm_mday += pubItem->dayPeriod;
	tmpEnd.tm_mday += pubItem->dayPeriod;
	
      }

   
	   if(difftime(mktime(&tmpEnd), mktime(&endTime)) > 0){
	TRACE(DEBUG_CRITICAL, "Me he pasado de dia, paso de la cunya con id %d\n", pubItem->id);
	//MB Abril 2010
	if(debugOn)
	{
		snprintf(msgDebug, 48, "Pasado el dia, paso de la cunya %d", pubItem->id);
		msgDebug[strlen(msgDebug)-1] = '\0';
		sendDebug(NULL, config[4], msgDebug);
	}
	continue;
      }
      
      TRACE(DEBUG_CRITICAL, "Dia encontrado! %s\n", asctime(&tmpEnd));
      
      if(difftime(intps, mktime(&tmpStart)) <= 0){
	

	nextTmpDate.year = tmpStart.tm_year + 1900;
	nextTmpDate.month = tmpStart.tm_mon + 1;
	nextTmpDate.day = tmpStart.tm_mday;
	nextTmpDate.hour = tmpStart.tm_hour;
	nextTmpDate.minute = tmpStart.tm_min;
	TRACE(DEBUG_CRITICAL, "Fecha definitiva de reproduccion %s\n", asctime(&tmpStart));
	memcpy(&(pubItem->nextDate), &nextTmpDate, sizeof(Date));	   	   
	insertPubEvent(pubItem);
	continue;	    
      }
      
      //Ajustar horas
      
      while(difftime(intps, mktime(&tmpStart)) > 0){
	
	
	tmpStart.tm_min += pubItem->minPeriod;
	
      }
            

      nextTmpDate.year = tmpStart.tm_year + 1900;
      nextTmpDate.month = tmpStart.tm_mon + 1;
      nextTmpDate.day = tmpStart.tm_mday;
      nextTmpDate.hour = tmpStart.tm_hour;
      nextTmpDate.minute = tmpStart.tm_min;
      TRACE(DEBUG_CRITICAL, "Fecha definitiva de reproduccion %s\n", asctime(&tmpStart));
      memcpy(&(pubItem->nextDate), &nextTmpDate, sizeof(Date));	   	   
      insertPubEvent(pubItem);
      continue;	    
    }
  
  pthread_mutex_unlock(&modificandoEventosPublicidadLock);
}



/** @brief Actualiza la lista de eventos publicitarios
    @param fakeDate Fecha base para la actualizacion
    @returns 
    @details

    @see
*/

void updatePubEvent(Date *fakeDate)
{
	//TRACE(DEBUG_CRITICAL, "Dentro de UpdatePubEvent\n");
	int nextMinutes,dayOverflow = 0,startMinutes;
	PubItem *pubEvent = firstPubEvent;
	Date currentDate,midNightDate;

	
	struct tm pdh; 
	time_t intps;

	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	
		//Prueba MB Julio 2009//
#ifdef YUXING
	if (pubFree)
	{
					
		TRACE(DEBUG_CRITICAL,"Liberamos memoria porque no caben mas cuñas!!!");
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"Liberamos memoria no caben mas cuñas");
			sendDebug(NULL, config[4],msgDebug);
		}

		cleanPubMem();
		pubFree = 0;
		TRACE(DEBUG_CRITICAL,"Cuñas liberadas de memoria!!!");
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"Cuñas liberadas de memoria");
			sendDebug(NULL, config[4],msgDebug);
		}
		
	}
#endif
	pthread_mutex_lock(&modificandoEventosPublicidadLock);



	if (fakeDate == NULL)
	{
	
		currentDate.day = pdh.tm_mday;
		currentDate.month = pdh.tm_mon + 1;
		currentDate.year = pdh.tm_year + 1900;
		currentDate.hour = pdh.tm_hour;
		currentDate.minute = pdh.tm_min;
		currentDate.second = pdh.tm_sec;
		TRACE(DEBUG_CRITICAL,"Fake NULL\n");
	}
	else memcpy(&currentDate, fakeDate, sizeof(Date));
	
	
	if (checkDates(&(pubEvent->nextDate), &(pubEvent->startDate)) > 0){ //Estamos antes de la fecha planeada
	  TRACE(DEBUG_CRITICAL, "Estamos antes de la fecha de inicio\n");
	  memcpy(&pubEvent->nextDate, &pubEvent->startDate, sizeof(Date));
	}
	else{
		
	  nextMinutes = (pubEvent->nextDate.hour*60) + (pubEvent->nextDate.minute + pubEvent->minPeriod);
	  		  	  	  
	  

	  startMinutes = (pubEvent->startDate.hour*60) + pubEvent->startDate.minute;

	  TRACE(DEBUG_CRITICAL, "Startminutes: %d Nextminutes: %d\n", startMinutes, nextMinutes);

	  if( ((nextMinutes - startMinutes) % pubEvent->minPeriod) != 0 ){
	    nextMinutes =  startMinutes + pubEvent->minPeriod * (  (int) ((nextMinutes - startMinutes) / pubEvent->minPeriod));
	  }


	  if(nextMinutes / 60 > 23){
	    dayOverflow = 1;
	  }	    
	  
	  pubEvent->nextDate.hour = ((int) (nextMinutes)/60)%24; 
	  pubEvent->nextDate.minute = nextMinutes%60;

	  
	  if (!checkTimes(&(pubEvent->startDate), &(pubEvent->nextDate), &(pubEvent->endDate)))
	    {
	      TRACE(DEBUG_CRITICAL,"Next Date no en medio\n");
	      
	      midNightDate.year = (pubEvent->startDate).year;
	      midNightDate.month = (pubEvent->startDate).month;
	      midNightDate.day = (pubEvent->startDate).day;
	      midNightDate.hour = 0;
	      midNightDate.minute = 0;
	      
	      if (!checkTimes(&(midNightDate), &(pubEvent->nextDate), &(pubEvent->startDate)) || dayOverflow){
		pubEvent->nextDate.day = currentDate.day + pubEvent->dayPeriod;
	      }
	      
	      pubEvent->nextDate.hour = pubEvent->startDate.hour;
	      pubEvent->nextDate.minute = pubEvent->startDate.minute;
	      
	      pubEvent->nextDate.month = currentDate.month;
	      pubEvent->nextDate.year = currentDate.year;
	      
	      if (pubEvent->nextDate.day>getDaysOfMonth(pubEvent->nextDate.month, pubEvent->nextDate.year))
		{
		  pubEvent->nextDate.day -= getDaysOfMonth(pubEvent->nextDate.month, pubEvent->nextDate.year);
		  pubEvent->nextDate.month++;
		}
	      if (pubEvent->nextDate.month>12)
		{
		  pubEvent->nextDate.month = 1;
		  pubEvent->nextDate.year++;
		}
	    }
	  else {
	    
	    pubEvent->nextDate.day = currentDate.day;
	    //TRACE(DEBUG_CRITICAL, "Dia1 %d\n", pubEvent->nextDate.day);
	    pubEvent->nextDate.month = currentDate.month;
	    pubEvent->nextDate.year = currentDate.year;
	    
	    if ((pubEvent->nextDate.hour < currentDate.hour) || 
		((pubEvent->nextDate.hour == currentDate.hour)&&(pubEvent->nextDate.minute <= currentDate.minute)))
	      {
		TRACE(DEBUG_CRITICAL, "Incremento el dia\n");
		pubEvent->nextDate.day += pubEvent->dayPeriod;
		
		if (pubEvent->nextDate.day>getDaysOfMonth(pubEvent->nextDate.month, pubEvent->nextDate.year))
		  {
		    while (pubEvent->nextDate.day>getDaysOfMonth(pubEvent->nextDate.month, pubEvent->nextDate.year))
		      {
			pubEvent->nextDate.day -= getDaysOfMonth(pubEvent->nextDate.month, pubEvent->nextDate.year);
			pubEvent->nextDate.month++;
			if (pubEvent->nextDate.month>12)
			  {
			    pubEvent->nextDate.month = 1;
			    pubEvent->nextDate.year++;
			  }
		      }
		  }
	      }
	  }
	}
	//TRACE(DEBUG_CRITICAL, "Dia2 %d\n", pubEvent->nextDate.day);
	if (pubEventCount>1) firstPubEvent = firstPubEvent->nextPubEvent;
	
	else if (pubEventCount == 1)
	{
		firstPubEvent = NULL;
		lastPubEvent = NULL;
		TRACE(DEBUG_CRITICAL,"Soy el ultimo\n");
	}
	
	pubEventCount--;
	TRACE(DEBUG_CRITICAL, "El checkdates va a devolver %d\n", checkDates(&(pubEvent->nextDate), &(pubEvent->endDate)));
	if (checkDates(&(pubEvent->nextDate), &(pubEvent->endDate)) >= 0)
	{
		pubEvent->nextPubEvent = NULL;
		insertPubEvent(pubEvent);
		TRACE(DEBUG_CRITICAL,"Next Date: %s\t%d/%d/%d\t%d:%d\n", pubEvent->fileName, pubEvent->nextDate.day, 
		pubEvent->nextDate.month, pubEvent->nextDate.year, pubEvent->nextDate.hour, pubEvent->nextDate.minute);
	}
/*	else
	{
		// No hay que volver a insertar el evento porque no se ha de tocar de nuevo. En principio no hay que hacer nada.
		// Aqui estaba solo el famoso free que hacia colgar el programa ya que no habia nada que liberar (no hay malloc).
	}*/
	pthread_mutex_unlock(&modificandoEventosPublicidadLock);
}


/** @brief Lanza las cuñas publicitarias en el momento indicado por las fechas
    @param 
    @returns 
    @details

    @see
*/
void pubEventDispatcher(void *arg)
{
	//TRACE(DEBUG_CRITICAL, "Dentro de PubEventDispatcher\n");
	Date currentDate, fakeDate, lastFakeDate; 
	FILE *ultE;//MB Febrero 2011
	struct tm pdh; 
	time_t intps;
/** @brief el puntero aux solo se utiliza para YuXing, asi que no se define para NetGem
 **/
#ifdef YUXING
	inMemory *aux;
#endif

	struct stat stat;
	void *fdm;
	int f = 0, mustCheck, mustRun, nextMinutes, fin_cab = 0;
	char fileName[128], logLine[128];
	//5.990
	sleep(5);
	TRACE(DEBUG_CRITICAL, "Antes de parsear PUBLICIDAD RRRRRRRRR\n");
	parsePubFile(PUBFILE, 0);	/* Comentadas en la version 2.2 (no funciona publicidad) */
	generatePubEventList();		/**/
	pthread_mutex_lock(&pubLockedLock);
	isPubLocked = 0;
	pthread_mutex_unlock(&pubLockedLock);
	
	for(;;)
	{
		
		
		intps=time(NULL); 
		localtime_r(&intps, &pdh);

		currentDate.day = pdh.tm_mday;
		currentDate.month = pdh.tm_mon + 1;
		currentDate.year = pdh.tm_year + 1900;
		currentDate.hour = pdh.tm_hour;
		currentDate.minute = pdh.tm_min;
		currentDate.second = pdh.tm_sec;
		memcpy(&fakeDate, &currentDate, sizeof(Date));
	
	//Este bucle se ejecuta controla eventos de cada minuto. Se repetirá si las cuñas de este minuto duran
	//mas de dos minutos ya hay que comprobar en ese caso que no nos hemos saltado nada del minuto anterior.
		do
		{
			/* Meto este if en el bucle para que salga del mismo cuando no quede nada mas que reproducir */
			/* Antes estaba justo encima de la condicion del bucle infinito */
			/* Hace que finalice el thread si no hay eventos a reproducir */
			if (pubEventCount==0)
			{
				pthread_mutex_lock(&stopPubLock);
				stopPub=1;
				pthread_mutex_unlock(&stopPubLock);
			}
			mustCheck = 1;
			mustRun = 0;
	
			pthread_mutex_lock(&stopPubLock);
			if (stopPub==1)
			{
				pthread_mutex_unlock(&stopPubLock);
				deletePubEventList();	/* Comentadas en la version 2.2 (no funciona publicidad) */
				deletePubList();		/**/
#ifdef YUXING
				cleanPubMem();
#endif
			
				checkHz = 1;

				if (pthread_mutex_trylock(&standByLock)==0)
				{
					if (standByState == 0)
					{
						
						if (pauseAudioFlag==0)
						{
							pthread_mutex_lock(&pauseAudioLock);//5.99D
							if (pthread_mutex_trylock(&displayAccessLock)==0)
							{
								//showMessage(-1, 0, line1, line2, 5, 6);
								setline(5, " ");
								setline(6, " ");
								pthread_mutex_unlock(&displayAccessLock);
							}
							pthread_mutex_unlock(&pauseAudioLock);//5.99D
						}
						
					}
					pthread_mutex_unlock(&standByLock);
				}
				isPubLocked = 0;
				pthread_exit(0);
			}
			pthread_mutex_unlock(&stopPubLock);

	//Este while reproduce todas las cuñas que hay programadas para el minuto en el que nos encontramos
#ifdef YUXING
			while ((pubEventCount > 0 && (firstPubEvent->nextDate.year == fakeDate.year) && (firstPubEvent->nextDate.month == fakeDate.month) &&
				(firstPubEvent->nextDate.day == fakeDate.day) && (firstPubEvent->nextDate.hour == fakeDate.hour) &&
				(firstPubEvent->nextDate.minute == fakeDate.minute))|| cuniaImediata)
			{
				if(!pauseAudioFlag){//5.99X plat 417
				pthread_mutex_lock(&pubPlayingLock);
				pubPlaying = 1;
				pthread_mutex_unlock(&pubPlayingLock);
				snprintf(fileName, 128, "%s%s", pubDir, firstPubEvent->fileName);
				TRACE(DEBUG_CRITICAL,"Cuña a reproducir: %s\n", fileName);
				

			

				pthread_mutex_lock(&pauseAudioLock);
				//if(!pauseAudioFlag){
				  pthread_mutex_unlock(&pauseAudioLock);
				  if( (aux = getCunia(fileName)) == NULL){
				    f = open(fileName, O_RDONLY);
				    if ((f >= 0))
				      {
					TRACE(DEBUG_CRITICAL,"Cuña a reproducir: %s\n", fileName);
					
				      

					if (fstat(f, &stat) != -1 && stat.st_size > 0)
					{
						TRACE(DEBUG_CRITICAL, "Parseo de cabeceras ID3v2\n");
						/* Parseo de las cabeceras ID3v1 e ID3v2 (cec 23/03/2005) */
						if (parseID3Tag(f,0)) stat.st_size-=128;
	 		  				
	 		  				fin_cab = parseID3V2Tag(f);
	 		  				stat.st_size-=fin_cab;
						//MB para controlar archivos corruptos de MP3
						//if (fin_cab < 227 && fin_cab!=0)
						//MB Noviembre 2010 control ID3v2
						//if (fin_cab)
						//{
						//	TRACE(DEBUG_CRITICAL, "TIENE CABECERA ID3V2\n");
						//	pthread_mutex_lock(&iniFileAccessLock);
						//	sendID3V2(config[4], fileName);
						//	close(f);
						//	  if (remove(fileName)==0)
						//	  { 
						//		TRACE(DEBUG_CRITICAL,"ID3V2.Eliminado el fichero: %s\n", fileName);
						//		writeLogConexion("DELETE ID3V2 procesado", 1);
						//	  }

						//	  else
						//	  {
						//		writeLogConexion("DELETE ID3V2 no procesado", 1);
						//		//MB Abril 2010
						//		if(debugOn)
						//		{
						//			strcpy(msgDebug,"DELETE ID3V2 no procesado");
						//			sendDebug(NULL, config[4],msgDebug);
						//		}
						//	   }
						//	  continue;

						//}
						//else
						//{	

						fdm = mmap(0, stat.st_size, PROT_READ, MAP_SHARED, f, 0);
						
						if (fdm != MAP_FAILED)
						{
							fdm += fin_cab;
							/* Fin parseo cabeceras */
							TRACE(DEBUG_CRITICAL, "FIN Parseo de cabeceras ID3v2\n");
						}
						else {
						  TRACE(DEBUG_CRITICAL, "Fallo el mmap pubEventDispatcher\n");
						  writeLog("pubEventDispatcher() ERROR: Imposible Mapear Fichero en Memoria", 4, 1);
						}
						//}
						/*else
						{
							//sendCuniaCorrupta(config[4], fileName);
							//TRACE(DEBUG_CRITICAL, "Tamaño cabecera ID3v2 incorrecto tamaño:%d \n",fin_cab);
							updatePubEvent(NULL);
							close(f);
							continue;
						}*/
					
					}
					else{
					  updatePubEvent(NULL);
					  close(f);
					  continue;
					}
					}
				  else //f>=0
				    {
				      TRACE(DEBUG_CRITICAL, "NO SE HA ENCONTRADO EL FICHERO\n");
				      pthread_mutex_unlock(&pauseAudioLock);
				      updatePubEvent(NULL);
				      continue;
				    }
				  }
				else{
				  TRACE(DEBUG_CRITICAL, "Pillada cunya de la memoria!!!!\n");
				  fdm = aux->fdm;
				}
				}//5.99X plat 417
				else
				  {
				    TRACE(DEBUG_CRITICAL, "ESTAMOS EN PAUSA\n");
				    //pthread_mutex_unlock(&pauseAudioLock);
				    if (cuniaImediata)
						cuniaImediata = 0;
				    updatePubEvent(NULL);
					if(aux == NULL){
								TRACE(DEBUG_CRITICAL, "DeVOLVEMOS PUNTERO\n");
							  fdm -= fin_cab; //Devolvemos el puntero a la memoria al inicio para que libere bien.
	
							  if (munmap(fdm, stat.st_size) == -1) writeLog("pubEventDispatcher() ERROR: numap File Failed!", 4, 1);
							  else TRACE(DEBUG_CRITICAL, "Libera Bien\n");
					}
				    //continue;
					break;
				  }

				  

							pthread_mutex_lock(&volumeLock);
							lastVolume = currentVolume;
							pthread_mutex_unlock(&volumeLock);
							pthread_mutex_lock(&pubLockedLock);
							if (!isPubLocked)
							{
								pthread_mutex_lock(&changeAudioLock);
								changeAudio = 1;
								pthread_mutex_unlock(&changeAudioLock);
								
								//TRACE(DEBUG_CRITICAL, "Antes sleep\n");

								//sleep(1);//6.00B
								//5.99X plat 417
								usleep(100000);
								pthread_mutex_lock(&playLock);
								//TRACE(DEBUG_CRITICAL, "Despues sleep 1\n");
								pthread_mutex_lock(&changeAudioLock);
								//TRACE(DEBUG_CRITICAL, "Despues sleep 2\n");
								changeAudio = 0;
								//TRACE(DEBUG_CRITICAL, "Despues sleep 3\n");
								pthread_mutex_unlock(&changeAudioLock);
								//TRACE(DEBUG_CRITICAL, "Despues sleep 4\n");
								pubHasLock = 1;
								//TRACE(DEBUG_CRITICAL, "Despues sleep 5\n");
								isPubLocked = 1;
								//TRACE(DEBUG_CRITICAL, "Despues isPubLocked\n");
							}
							pthread_mutex_unlock(&pubLockedLock);
//							pthread_mutex_lock(&volumeLock);
							usleep(100000);// prueba 6.00B
//							//sleep(1);
////#ifndef HYBROAD
//							//clear_dsp_yuxing();
////#endif 
//							//setVolume(lastVolume, 0);
//							setVolume(lastVolume, 1);//MB enero 2011
//							pthread_mutex_unlock(&volumeLock);

							if(atoi(config[50])>=2)//MB Marzo 2010 //MB Septiembre 2011 token
							{
								pthread_mutex_lock(&iniFileAccessLock);
								sendAliveP(config[4], firstPubEvent->fileName);
							}
							//5.99X plat 417
							if (cuniaImediata)
								cuniaImediata = 0;
							//5.99A send ADD
							pthread_mutex_lock(&iniFileAccessLock);
							sendAdd(config[4], firstPubEvent->fileName, firstPubEvent->id);
							snprintf(logLine, 128, "ADD#%s#ID:%d", firstPubEvent->fileName, firstPubEvent->id);
							writeLog(logLine, 1, 0);
							 //5.99T
							if (atoi(config[78]) == 1)
							{
							  snprintf(logLine, 128, "%s#%c#ADD#%s#ID:%d", config[4], getControlCode(atol(config[4])), firstPubEvent->fileName, firstPubEvent->id);
							  writeLogAudit(logLine);//5.99T
						    }
							intps=time(NULL);
							localtime_r(&intps, &pdh);
							/*snprintf(logLine, 128, "PUBLICIDAD#%s#%02d/%02d/%d %02d:%02d:%02d", firstPubEvent->fileName,
								pdh.tm_mday, pdh.tm_mon+1, pdh.tm_year+1900, pdh.tm_hour, pdh.tm_min, pdh.tm_sec);*/
							//MB Marzo 2010
							/*snprintf(logLine, 128, "PUBLICIDAD#%s", firstPubEvent->fileName);
							writeLog(logLine, 2, 0);*/

							//MB Febrero 2011
							if ((ultE= fopen(ULTEMISION, "w+")) != NULL) 
									{
										//TRACE(DEBUG_CRITICAL,"dentro de DOWNLOADEDAMP3\n");
										fprintf(ultE, "%04d%02d%02d%02d%02d%02d\n", pdh.tm_year+1900, pdh.tm_mon+1, pdh.tm_mday, pdh.tm_hour, pdh.tm_min, pdh.tm_sec);
										fprintf(ultE, "%s\n",firstPubEvent->fileName);
										fflush(ultE);
										fsync(fileno(ultE));
										fclose(ultE);
										//writeLogConexion("Escrito el numero de ficheros musicales que faltan por decargar", 1);
									}

							pthread_mutex_lock(&activeChannelLock);
							if (strlen(trim(firstPubEvent->title)) < 21)
								snprintf(line6, 128, "%%c%s", trim(firstPubEvent->title));
							else snprintf(line6, 128, "%%y%s ", trim(firstPubEvent->title));
							/*snprintf(line2, 128, "%%r%%t%%1");*/
							//snprintf(line2, 128, " ");
							pthread_mutex_unlock(&activeChannelLock);
	
							if (pthread_mutex_trylock(&standByLock)==0)
							{
								if (standByState == 0)
								{
									if (pthread_mutex_trylock(&displayAccessLock)==0)
									{
										//showMessage(-1, 0, line1, line2, 5, 0);
										setline(5, line6);
										pthread_mutex_unlock(&displayAccessLock);
									}
								}
								pthread_mutex_unlock(&standByLock);
							}

							TRACE(DEBUG_CRITICAL, "Se va a tocar el archivo: %s\n", fileName);
							//int volRefade;
							pthread_mutex_lock(&volumeLock);
							//sleep(3);//6.00
							//sleep(1);//5.99X plat 417
							//usleep(100000);
							//usleep(900000);// prueba 6.00B 3 por 5, 5por9
							usleep(950000);
							setVolume(lastVolume, 1);//MB enero 2011
							pthread_mutex_unlock(&volumeLock);
							if(aux == NULL)
							{
							  TRACE(DEBUG_CRITICAL, "Antes de decodePub!!!!!!!!!!!!!!\n");
//#ifdef HYBROAD
							decodePub(fdm, stat.st_size);
							
//#endif
							  TRACE(DEBUG_CRITICAL, "Despues de decodePub!!!!!!!!!!!!\n");
							}
							else
							{
								TRACE(DEBUG_CRITICAL, "Antes de decodePub22222\n");
//#ifdef HYBROAD
								decodePub(fdm, aux->size);
//								
//#endif

							  TRACE(DEBUG_CRITICAL, "Despues de decodePub22222\n");
							}
						
							//sleep(3);
							usleep(300000);//6.00B
							updatePubEvent(&fakeDate);
							if(aux == NULL){
								TRACE(DEBUG_CRITICAL, "DeVOLVEMOS PUNTERO\n");
							  fdm -= fin_cab; //Devolvemos el puntero a la memoria al inicio para que libere bien.
	
							  if (munmap(fdm, stat.st_size) == -1) writeLog("pubEventDispatcher() ERROR: numap File Failed!", 4, 1);
							  else TRACE(DEBUG_CRITICAL, "Libera Bien\n");
							  close(f);
							}
							pthread_mutex_unlock(&displayAccessLock);
							setline(5, " ");
							setline(6, " ");
							pthread_mutex_unlock(&displayAccessLock);
							//TRACE(DEBUG_CRITICAL, "Despues del calculo, pubEventCount = %d\n", pubEventCount);	
							// Puesto para que salga del bucle si no hay mas eventos (cec - 24/05/05)	
							if (pubEventCount == 0)
							{	
								
								break;
							}
		
			}//while de todas las canciones que deben reproducirse
#endif
	

			//TRACE(DEBUG_CRITICAL, "He salido pq las fechas son iguales (Current & Fake) (pubEventCount %d)\n", pubEventCount);

			pthread_mutex_lock(&pubPlayingLock);
			pubPlaying = 0;
			pthread_mutex_unlock(&pubPlayingLock);

			//TRACE(DEBUG_CRITICAL, "PubPlaying = 0\n");
	
			if (mustCheck)
			{
				
				
				intps=time(NULL); 
				localtime_r(&intps, &pdh);

				currentDate.day = pdh.tm_mday;
				currentDate.month = pdh.tm_mon + 1;
				currentDate.year = pdh.tm_year + 1900;
				currentDate.hour = pdh.tm_hour;
				currentDate.minute = pdh.tm_min;
				currentDate.second = pdh.tm_sec;


				if ((currentDate.year != fakeDate.year) || (currentDate.month != fakeDate.month) ||
					(currentDate.day != fakeDate.day) || (currentDate.hour != fakeDate.hour) ||
					(currentDate.minute != fakeDate.minute))
	
					mustRun = 1;

				mustCheck = 0;
			}

			TRACE(DEBUG_TRACE, "MustRun = %d MustCheck = %d\n", mustRun, mustCheck);

			if (mustRun)
			{
				memcpy(&lastFakeDate, &fakeDate, sizeof(Date));
				nextMinutes = (fakeDate.hour*60) + fakeDate.minute + 1;
				fakeDate.hour = ((int) (nextMinutes)/60)%24; 
				fakeDate.minute = nextMinutes%60;

				if ((fakeDate.hour < lastFakeDate.hour) || 
					((fakeDate.hour == lastFakeDate.hour)&&(fakeDate.minute <= lastFakeDate.minute)))
				{
					fakeDate.day++;
	
					if (fakeDate.day > getDaysOfMonth(fakeDate.month, fakeDate.year))
					{
						while (fakeDate.day > getDaysOfMonth(fakeDate.month, fakeDate.year))
						{
							fakeDate.day -= getDaysOfMonth(fakeDate.month, fakeDate.year);
							fakeDate.month++;
							if (fakeDate.month>12)
							{
								fakeDate.month = 1;
								fakeDate.year++;
							}
						}
					}
				}
			}

			//TRACE(DEBUG_CRITICAL, "Fecha antes del while Current: %d%d%d - %d:%d ----- Fake: %d%d%d - %d:%d \n", currentDate.year,currentDate.month,currentDate.day,currentDate.hour,currentDate.minute, fakeDate.year, fakeDate.month, fakeDate.day, fakeDate.hour, fakeDate.minute);
 
		}while (((currentDate.year != fakeDate.year) || (currentDate.month != fakeDate.month) ||
			(currentDate.day != fakeDate.day) || (currentDate.hour != fakeDate.hour) ||
				(currentDate.minute != fakeDate.minute)) && pubEventCount);

		if (pubHasLock)
		{
			pubHasLock = 0;
			pthread_mutex_unlock(&playLock);
		}
		pthread_mutex_lock(&pubLockedLock);
		//TRACE(DEBUG_CRITICAL, "Comprobamos si está bloqueado: isPubLocked = %d.StopPub = %d\n", isPubLocked, stopPub);	
		if (isPubLocked)
		{
		  pthread_mutex_unlock(&pubLockedLock);
			pthread_mutex_lock(&stopPubLock);
			if (stopPub==-1 || stopPub==0)
			{
				pthread_mutex_unlock(&stopPubLock);	
				checkHz = 1;
				TRACE(DEBUG_CRITICAL, "Antes del fadeIn()\n");
				isPubLocked = 0; // Para que reproduzca el fadeIn - MB code 26/02/2009
			
				/*volRefade = fadeOut(0);
				YX_API_AUDIO_Resume(0);*/
				
				//sleep(2);
				usleep(100000);//prueba 6.00B
				/*fadeIn(volRefade);*/
				TRACE(DEBUG_CRITICAL, "Despues fadeIn\n");
				fadeIn();
			
			}
			else pthread_mutex_unlock(&stopPubLock);
			
			isPubLocked = 0;
		}
		pthread_mutex_unlock(&pubLockedLock);
		
		TRACE(DEBUG_TRACE, "PUBLICIDAD\n");

		//sleep(1);
		usleep(100000); //prueba 6.00B
	} //bucle infinito
	TRACE(DEBUG_CRITICAL, "Saliendo bucle infinito PUBLICIDAD\n");
}


/** @brief Devuelve los segundos que quedan hasta la reproduccion del evento publicitario indicado
    @param Posicion del evento publicitario en la lista (empieza en 0)
    @returns Segundos que quedan
    @details

    @see
*/

int segundosHastaEventoPublicitario(int posicion)
{
  int i;
  time_t actualTime, nextTime;
  struct tm nextTM;
  PubItem *actual;

  

  for(i = 0, actual = firstPubEvent; i < posicion && actual != NULL; i++, actual = actual->nextPubEvent) ;

  if(i != posicion || actual == NULL) //no hay tantos elementos
    return -1;
  
  actualTime = time(NULL); //segundos desde 1970 

  nextTM.tm_mday = actual->nextDate.day;
  nextTM.tm_mon = actual->nextDate.month - 1;
  nextTM.tm_year = actual->nextDate.year - 1900;
  nextTM.tm_hour = actual->nextDate.hour;
  nextTM.tm_min = actual->nextDate.minute;
  nextTM.tm_sec = actual->nextDate.second;

  nextTime = mktime(&nextTM);

  //TRACE(DEBUG_CRITICAL, "Proximo evento publicitario: %s\n", asctime(&nextTM));

  return nextTime - actualTime;
}


