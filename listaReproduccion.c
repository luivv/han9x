/********************************************************************
 ********************************************************************
 * @file 
 * @brief 
 * @author 
 * @date 
 * @details 
 *          
 *
 * @version 
 * @date 
 * @author 
 * @note 
 ********************************************************************
 ********************************************************************/

#include "listaReproduccion.h"

#include "HiloIP.h"
#include "MADcom.h"
#include "MADmus.h"
#include "id3parser.h"
#include "encriptacion.h"
#include "tratamientos.h"
#include "parserConfig.h"
#include "publicidad.h"
#include "mixer.h"
#include "ppp.h"
#include "Lista-Estatica.h"
#include "udp.h"
#include "AudioCom.h"
#include "parserConfig.h"
#include "ftp.h"
#include "logs.h"
#include <string.h>
#include <stdio.h>
#include <sys/stat.h>

/** VARIABLES GLOBALES **/
Mp3Item mp3ItemList[MAXMP3CHN];

int channelCount = 0;
int channelNames = 0;
int PLAYLISTLEN = 1000;//5.99G

Channel currentChannel;
//5.99A Mp3Item *currentPlayList[PLAYLISTLEN];
Mp3Item *currentPlayList[1000];//5.99G
int numMp3Chn = 0;//MB Abril 2011
//5.99A
int mp3ChannelHdd = 0;
int mp3TotalCor = 0;
/** Declaracion de variables globales de otros modulos **/
extern char channelList[MAXCHN][CHNLEN+1];
char channelListNames[MAXCHN][CHNNAMELEN+3];
extern int listaCanales;
extern int activeChannel;
extern int lastActiveChannel;
extern volatile int substract;
extern pthread_mutex_t chnFileAccessLock;
extern pthread_mutex_t displayAccessLock;
extern int cont_traza;
extern int cont_traza1;
extern char *musicDir;

extern int genPlayListBlock;

extern int newCor;//MB septiembre 2009

extern char *config[TOKENS];

extern char msgDebug[64];//MB Abril 2010

extern unsigned short int debugOn;//MB Abril 2010
extern int listSave;//5.98
extern int readIndexInit;

int listSaveDelete = 0;

int PLAYLISTLENSEC = 0;//MB Diciembre 2011
//#define CHNID2		 "CANAL="


/** Fin declaracion de variables globales de otros modulos **/

void writeBlockChannels()
{
	FILE *fd;
	int i;

	if ((fd = fopen(BLOCKCHN, "w"))!=NULL) {
		for(i=0;i<channelCount;i++) {
			fprintf(fd, "%s\n", canalesBloqueados[i].nombreCanal);
			fprintf(fd, "%i\n", canalesBloqueados[i].bloqueado);
			//TRACE(DEBUG_CRITICAL, "CANAL: %s\t BLOQUEADOW: %i\n", canalesBloqueados[i].nombreCanal, canalesBloqueados[i].bloqueado);
		}
	 	fflush(fd);
	 	fsync(fileno(fd));
	 	fclose(fd);
	}
}

void getBlockChannels()
{
	FILE *fd;
	int i, canalFound[MAXCHN];
	char lineBuffer[CHNLEN];
	int aux;
	
	for(i=0;i<MAXCHN;i++) {
		canalesBloqueados[i].bloqueado = 0;
		canalFound[i] = 0;
	}
	
		//for(i=0;i<channelCount;i++) strcpy(canalesBloqueados[i].nombreCanal, channelListNames[i]);
	
		for(i=0;i<channelCount;i++) strcpy(canalesBloqueados[i].nombreCanal, channelList[i]);
	
	
	if ((fd = fopen(BLOCKCHN, "r"))!=NULL) {
		while(fscanf(fd, "%s\n", lineBuffer) != EOF) {
			for(i = 0; i < channelCount; i++) {
				if (strstr(canalesBloqueados[i].nombreCanal, lineBuffer)!=NULL) {
					canalFound[i] = 1;
					fscanf(fd, "%i\n", &aux);
					canalesBloqueados[i].bloqueado = aux;//atoi(aux);
					break;
				}
			}
			if (!canalFound[i]) fscanf(fd, "%i\n", &aux);
		}
		fclose(fd);
	}

	//for(i=0;i<channelCount;i++) {
		//TRACE(DEBUG_CRITICAL, "CANAL: %s\t BLOQUEADO: %i\n", canalesBloqueados[i].nombreCanal, canalesBloqueados[i].bloqueado);
	//}
	writeBlockChannels();

	
}

//MB Septiembre 2009

void initBlockChannels()
{
	FILE *fd;
	int i = 0, todosBloqueados = 1;
	char lineBuffer[CHNLEN];
	int aux;
	//TRACE(DEBUG_CRITICAL, "Drntro de init blockkkkkkkkkk\n");

#ifdef YUXING
	if ((fd = fopen(BLOCKCHN, "r"))!=NULL)//5.99I
#endif

	{
		TRACE(DEBUG_CRITICAL, "Drntro de if init blockkkkkkkkkk\n");fflush(stdin);
		//while(fscanf(fd, "%s\n", &lineBuffer) != EOF)
		while(fscanf(fd, "%s\n", lineBuffer) != EOF) 
		{
			//TRACE(DEBUG_CRITICAL, "initCANAL: %s\n",lineBuffer);
				//strcpy(canalesBloqueados[i].nombreCanal, &lineBuffer);
				strcpy(canalesBloqueados[i].nombreCanal, lineBuffer);
				fscanf(fd, "%i\n", &aux);
				TRACE(DEBUG_CRITICAL, "initaux: %i\n",aux);fflush(stdin);
				canalesBloqueados[i].bloqueado = aux;//atoi(aux);
				if(canalesBloqueados[i].bloqueado == 0)
				{
					TRACE(DEBUG_CRITICAL, "REVISANDO BLOQUEADOS NO ESTA¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡5\n");
					todosBloqueados = 0;
				}
				TRACE(DEBUG_CRITICAL, "initCANAL: %s\t BLOQUEADO: %i\n", canalesBloqueados[i].nombreCanal, canalesBloqueados[i].bloqueado);fflush(stdin);
				i++;

		}
		fflush(fd);
		fsync(fileno(fd));
		fclose(fd);
	}

	//6.00
		TRACE(DEBUG_CRITICAL, "REVISANDO BLOQUEADOS todos vale %d\n", todosBloqueados);
		if(todosBloqueados)
		{
			pthread_mutex_lock(&displayAccessLock);
			showMessage(-1, 0, "ALL CHANNELS", "BLOCK!!!", 0, 1);
			pthread_mutex_unlock(&displayAccessLock);
		}
		TRACE(DEBUG_CRITICAL, "Fin init blockkkkkkkkkk\n");fflush(stdin);
}

void deleteChannelList()
{
   	//TRACE(DEBUG_CRITICAL,"Inicio de la funcion deleteChannelList\n");
	int i;
	char fileList[17];
	char fileIndex[24];
	char fileListsec[20];//5.98
	char fileIndexsec[27];

	writeLogHilo(DEBUG_CRITICAL,"Inicio de la funcion deleteChannelList\n");
	//5.98
	if(newCor)
	{
		for(i=0;i<channelCount;i++)
		{
			snprintf(fileList, 17, "%s%s", CHNPLAYLISTFILE, channelList[i]);
			TRACE(DEBUG_CRITICAL,"archivo a borrarrr%s\n", fileList);
			remove(fileList);
			snprintf(fileIndex, 24, "%s%s", INDEXLIST, channelList[i]);
			TRACE(DEBUG_CRITICAL,"archivo a borrarrrr %s\n", fileIndex);
			remove(fileIndex);
			snprintf(fileListsec, 20, "%s%ssec", CHNPLAYLISTFILE, channelList[i]);
			TRACE(DEBUG_CRITICAL,"archivo a borrarrr%s\n", fileList);
			remove(fileListsec);
			snprintf(fileIndexsec, 27, "%s%ssec", INDEXLIST, channelList[i]);
			TRACE(DEBUG_CRITICAL,"archivo a borrarrrr %s\n", fileIndex);
			remove(fileIndexsec);
			sync();
		}
		//5.990
		deleteCorMenu();
		newCor = 0;//5.99H
	}

	//pthread_mutex_lock(&listaCanalesLock);
	listaCanales = 0;
	//pthread_mutex_unlock(&listaCanalesLock);
	memset(&channelList[0], '\0', sizeof(char)*MAXCHN*(CHNLEN+1));
	//MB septiembre 2009
	memset(&channelListNames[0], '\0', sizeof(char)*MAXCHN*(CHNNAMELEN+3));
	channelCount = 0;
	currentChannel.lastChannelSong = NULL;
	currentChannel.mp3ChnCount = 0;
	activeChannel = 0;
	lastActiveChannel = 0;
	substract = 0;

   	//TRACE(DEBUG_CRITICAL,"Final de deleteChannelList\n");
	writeLogHilo(DEBUG_CRITICAL,"Final de deleteChannelList\n");
}


void initContainers()
{
	int i;
	for(i=0;i<5;i++)
	{
	 currentChannel.containerList[i].firstItem = NULL;
	 currentChannel.containerList[i].lastItem = NULL;
	 currentChannel.containerList[i].firstRndItem = NULL;
	 currentChannel.containerList[i].lastRndItem = NULL;
	 currentChannel.containerList[i].mp3Count = 0;
	 currentChannel.containerList[i].mp3RndCount = 0;
	 currentChannel.containerList[i].lastContainerSong = NULL;
	}
}



void clearContainers()
{
	int i;
	
	for(i=0;i<5;i++)
	{
	 currentChannel.containerList[i].mp3Count = 0;
	 currentChannel.containerList[i].firstItem = NULL;
	 currentChannel.containerList[i].lastItem = NULL;
	}
	
	currentChannel.mp3ChnCount = 0;
}


void insertMp3Container(Container *container, Mp3Item *item)
{
	if (container->firstItem==NULL)
	{
	 container->firstItem = item;
	 container->lastItem = item;
	 container->firstItem->backItem = NULL;
	 container->firstItem->nextItem = NULL;
	}
	else
	{
	 container->lastItem->nextItem = item;
	 item->backItem = container->lastItem;
	 item->nextItem = NULL;
	 container->lastItem = item;
	}
	
	container->mp3Count++;
}


int insertMp3Channel(Mp3Item *item)
{
	int error = 0;
	//TRACE(DEBUG_CRITICAL,"NOMBRE CANCIÓN: %s, PRIORIDAD: %d\n", item->fileName, item->priority);
	
	if (item->priority>=0 && item->priority<=4)
	{
	 insertMp3Container(&currentChannel.containerList[item->priority], item);
	 currentChannel.mp3ChnCount++;
	}
	else
	 error = 1;
	 
	return error;
}

int checkNumeric(char *channel)
{
  int i;

  //TRACE(DEBUG_CRITICAL, "Comprobación del canal: %s. Longitud: %d\n", channel, strlen(channel));
  if(strlen(channel) == CHNLEN)
  {
    for(i = 0; i < CHNLEN; i++)
    {   
      //TRACE(DEBUG_CRITICAL, "CANAL: %s\n", &channel[i]);
      if(!isdigit(channel[i]))
	return 0;
    }
  }
  else
   return 0;
  return 1;
}

int getChannelList(char *file, int checkMode)
{
  //FILE *fp;
	char *ptr, *result, *tmpBuffer, *lastLineBuffer, lineBuffer[FILEBUFFSIZE], lineBuffer2[FILEBUFFSIZE], logLine[128], canal[CHNLEN], *aux, *auxptr, *aux2ptr;
	//char tmpLineBuffer[FILEBUFFSIZE];
	int i, lineCounter = 0, error = 0, tabCount = 0, tabFileCount = 0, checkModeCnt = 0, br = 0, chnIdx = 0; //tmp = 0
	int j, tamanyo = 0;//By MB
	MappedFile chnMf;
	
	int channelCountCor = 0;//5.99O para control descarga y lecturas cuando tienes un cor de mas de 50 canales
	//TRACE(DEBUG_CRITICAL,"Inicio de la funcion getChannelList\n");
	//TRACE(DEBUG_CRITICAL,"checkMode vale!!!!!!!!!!!!!!!! %d\n", checkMode);
	writeLogHilo(DEBUG_CRITICAL,"Inicio de la funcion getChannelList\n");
	
	progChnCount = 0;
			
	if (!checkMode)
	{
		initBlockChannels();//MB septiembre 2009
		pthread_mutex_lock(&chnFileAccessLock);
		
	}
	else//5.99O
	{
		TRACE(DEBUG_CRITICAL,"channelCount AAAAAMAP %d\n", channelCount);
		channelCountCor = channelCount;
		channelCount = 0;
		TRACE(DEBUG_CRITICAL,"channelCountCor MAP %d\n", channelCountCor);
		TRACE(DEBUG_CRITICAL,"channelCount MAP %d\n", channelCount);
	}
	TRACE(DEBUG_CRITICAL,"ANTES MAP!!!!!****\n");
	if (mapFile(file, &chnMf))
	{
		TRACE(DEBUG_CRITICAL," MAP!!!!!****\n");
	 	lastLineBuffer = NULL;
	 	while ((readMapLine(&chnMf, lineBuffer, &lineCounter, lastLineBuffer, &br)>0) && (channelCount < MAXCHN))
	 	{ 
	  		if (((ptr = strstr(lineBuffer, CHNID))!=NULL) && (ptr == &lineBuffer[0]))
	  		{
				chnIdx = br - strlen(lineBuffer);
	   			tabCount = 0;
				for(i=0;i<strlen(lineBuffer);i++)
	   			{
						if (lineBuffer[i]=='\t') tabCount++;
	   			}
	   
	   			if (tabCount<=1)
	   			{
						if (*(++ptr+CHNIDLEN) == '=')
						{
 		 					ptr+=CHNIDLEN;
							//Comprobamos que la longitud del canal sea 6
							aux = ptr;
							aux ++;
							
							//By MB para introducir nombre en canales
							//if(*(++aux+(CHNLEN+1)) == '\0' || *(++aux+(CHNLEN+1)) == '\r' || *(++aux+(CHNLEN+1)) == '\n')
							if(aux[CHNLEN+1] == '\0' || aux[CHNLEN+1] == '\r' || aux[CHNLEN+1] == '\n')
							{	
							  //Comprobamos previamente que el canal es numérico
							  strncpy(canal, ptr+1, CHNLEN);
							  canal[CHNLEN] = '\0';
							  if(checkNumeric(canal))
							  {
								//MB Marzo 2010 para que desbloque el canal por defecto
								strcpy(canalesBloqueados[channelCount].nombreCanal, canal);
								canalesBloqueados[channelCount].bloqueado = 0;
								TRACE(DEBUG_CRITICAL,"CANAL DESBLOQUEADO POR DEFECTO!!!!!****\n");
							    //TRACE(DEBUG_CRITICAL, "SEGUIMOS INTRODUCIENDO CANAL\n");
	                                                    while (readMapLine(&chnMf, lineBuffer2, &lineCounter, NULL, &br)>0)
                                                            {
                                                              tabFileCount = 0;
                                                              for (i=0; i<strlen(lineBuffer2); i++)
                                                              {
                                                                       if (lineBuffer2[i]=='\t') tabFileCount++;
                                                              }
                                                              if (tabFileCount==5 || tabFileCount==3)
															  {
                                                                 result = strtok_rr(lineBuffer2, '\t', &tmpBuffer);
                                                                 result = strtok_rr(NULL, '\t', &tmpBuffer);
                                                                 if ((result!=NULL) && (strlen(result)>0))
                                                                 {
                                                                   if (tabCount)
                                                                   {
                                                                      result = strtok_rr(ptr, '\t', &tmpBuffer);
                                                                      if (!checkMode)
                                                                      {
                                                                         strncpy(channelList[channelCount], ptr+1, CHNLEN);
                                                                         channelList[channelCount][CHNLEN]='\0';
                                                                      }
                                                                      result = strtok_rr(NULL, '\t', &tmpBuffer);
                                                                        
                                                                   }
                                                                   else
                                                                   {
                                                                     if (!checkMode)
                                                                     {
                                                                        strncpy(channelList[channelCount], ptr+1, CHNLEN);
                                                                        channelList[channelCount][CHNLEN]='\0';
                                                                        channelIdx[channelCount] = chnIdx;
                                                                     }
                                                                   }
                                                                   //if (!checkMode) 
																   {
																	   channelCount++;
																	   TRACE(DEBUG_CRITICAL,"Canales %d\n",channelCount);
																   }
                                                                  /* else */checkModeCnt++;
																  
                                                                   lastLineBuffer = NULL;
                                                                   break;
                                                                 }
															  }
                                                              else if (tabFileCount<=1)
															  {															 																	
                                                                //if (strstr(lineBuffer2, CHNID)!=NULL)
																  //MB Diciembre 2009 para control canal=
																if (strstr(lineBuffer2, CHNID2)!=NULL)
																{														
                                                                  lastLineBuffer = lineBuffer2;
                                                                  break;
                                                                }

																//By MB para comprobar que existe NOMBRE en MY.cor y crear lista de nombres
																//else if (((auxptr = strstr(lineBuffer2, CHNMID))!=NULL))
																else
																{
																	if (((auxptr = strstr(lineBuffer2, CHNMID))!=NULL))
																	{
																	//TRACE(DEBUG_CRITICAL,"ptr nombre %s\n",auxptr);
																	//TRACE(DEBUG_CRITICAL,"ptr linebufer %s\n",lineBuffer2);
																	channelNames = 1;
																	TRACE(DEBUG_CRITICAL,"El canal tiene Nombre\n");
																						
																		if (*(++auxptr+CHNIDNAMELEN) == '=')
																			{
																				//TRACE(DEBUG_CRITICAL,"Dentro de CHNIDNAMELEN!!!!!!!!!!!!!!!!!!!!! =\n");
 		 																		auxptr+=CHNIDNAMELEN;
																				//Comprobamos que la longitud del canal
																				aux = auxptr;
																				//TRACE(DEBUG_CRITICAL,"Dentro de if ptr %s\n",aux);
																				aux++;
																				TRACE(DEBUG_CRITICAL,"Nuevo valor aux????? %s\n",aux);
																				for(j=0;j<=CHNNAMELEN;j++)
																				{							
																					//TRACE(DEBUG_CRITICAL, "aux[%d] \n", j);
																					//TRACE(DEBUG_CRITICAL, "= %d \n", aux[j]);
																					//TRACE(DEBUG_CRITICAL, "= %c \n", aux[j]);
																					if(aux[j] == '\0' || aux[j] == '\r' || aux[j] == '\n')
																					{
																						tamanyo = j;
																						break;
																					}
																					else
																						tamanyo = CHNNAMELEN;
																				
																				}

																				//TRACE(DEBUG_CRITICAL,"Tamaño canal %d\n",tamanyo);
																				//TRACE(DEBUG_CRITICAL,"Tamaño canal %d\n",auxptr+1);
																				//MB Septiembre 2009
																				//if (!checkMode)
																				{
																				strncpy(channelListNames[channelCount], auxptr+1, tamanyo);
																				//TRACE(DEBUG_CRITICAL,"Puntero chanel %d\n",channelListNames[channelCount]);
																				//TRACE(DEBUG_CRITICAL,"Nombre canal %s\n",channelListNames[channelCount]);
																				//TRACE(DEBUG_CRITICAL,"Codigo canal %s\n",channelList[channelCount]);
																				
																				channelListNames[i][tamanyo]='\0';
																				}
																				//TRACE(DEBUG_CRITICAL,"Final de ChanelList???? %s\n",channelListNames[channelCount][CHNNAMELEN]);
																			}
																	}
																	
																	//MB septiembre 2009 para bloque de canales en .cor
																	if (((aux2ptr = strstr(lineBuffer2, CHNLOCK))!=NULL))
																	{	
																		//TRACE(DEBUG_CRITICAL,"CANAL Indice!!!!!%i\n",channelCount);																																				
																		//if (!checkMode)
																		{
																			if (*(++aux2ptr+CHNLOCKLEN) == '0')
																			{
																				//canalesBloqueados[channelCount].nombreCanal = channelList[channelCount];
																				strcpy(canalesBloqueados[channelCount].nombreCanal, canal);
																				canalesBloqueados[channelCount].bloqueado = 0;
																				TRACE(DEBUG_CRITICAL,"CANAL DESBLOQUEADO?!!!!!\n");
																				
																				TRACE(DEBUG_CRITICAL, "CANAL: %s\t LOCK: %i\n", canalesBloqueados[channelCount].nombreCanal, canalesBloqueados[channelCount].bloqueado);
																			}
																			else if(*(aux2ptr+CHNLOCKLEN) == '1')
																			{
																				//canalesBloqueados[channelCount].nombreCanal = channelList[channelCount];
																				strcpy(canalesBloqueados[channelCount].nombreCanal, canal);
																				canalesBloqueados[channelCount].bloqueado = 1;
																				TRACE(DEBUG_CRITICAL,"CANAL BLOQUEADO?!!!!!!!!\n");
																				TRACE(DEBUG_CRITICAL, "CANAL: %s\t LOCK: %i\n", canalesBloqueados[channelCount].nombreCanal, canalesBloqueados[channelCount].bloqueado);
																				//MB Abril 2010
																				if(debugOn)
																				{
																				snprintf(msgDebug, 48,"CANAL: %s\t LOCK: %i\n", canalesBloqueados[channelCount].nombreCanal, canalesBloqueados[channelCount].bloqueado);
																				msgDebug[strlen(msgDebug)-1] = '\0';
																				sendDebug(NULL, config[4], msgDebug);
																				}
																			}
																		}
																		

																		aux2ptr+=CHNLOCKLEN;
																		aux = aux2ptr;														
																		TRACE(DEBUG_CRITICAL,"Nuevo valor aux BLOQUEO %s\n",aux);		

																	}
																																


	 															}//
                                                              }
                                                             }
							  }//if checkNumeric
							}
						}
				}
   	   			else
	   			{
				  error = 1;
				  sprintf(logLine, "getChannelList() Error en el Fichero de Canales (Linea %d)", lineCounter);
				  writeLog(logLine, 4, 1);
				  //MB Abril 2010
				  if(debugOn)
				  {
				  snprintf(msgDebug, 48, "Error en el Fichero de Canales (Linea %d)", lineCounter);
				  msgDebug[strlen(msgDebug)-1] = '\0';
				  sendDebug(NULL, config[4], msgDebug);
				  }
 	   			} 
				//TRACE(DEBUG_CRITICAL,"valor ptr despues de canal %s\n",ptr);
									
			}

		}
		//By MB Marzo 2009.Para comprobar si hay algún canal sin nombre. 
		for(i = 0; i<channelCount; i++)
			{
				//TRACE(DEBUG_CRITICAL,"Contenido Canales %s\n",channelListNames[i]);
				if (channelListNames[i][0] == '\0')
				{
					//if (!checkMode)
					{
						strncpy( channelListNames[i], channelList[i], CHNLEN);
						TRACE(DEBUG_CRITICAL,"Canal sin Nombre %s\n",channelListNames[i]);
					}
				}

			}
		//by MB Septiembre 2009. Para escribir canales bloqueados en el .cor
		if (!checkMode)//5.99I
		{
			writeBlockChannels();
			TRACE(DEBUG_CRITICAL,"Nuevo cor escribo canales bloqueados!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! \n");
			
		}

		unmapFile(&chnMf);
	}
	else
	{
	 	error = 1;
	 	writeLog("getChannelList() ERROR: Imposible abrir Fichero de Canales", 4, 1);
		//MB Abril 2010
		if(debugOn)
		{
		strcpy(msgDebug,"ERROR: Imposible abrir Fichero de Canales");
		sendDebug(NULL, config[4], msgDebug);
		}
	}

	
	if (checkMode) error = checkModeCnt;
	else pthread_mutex_unlock(&chnFileAccessLock);

	for(i=0;i<channelCount;i++) TRACE(DEBUG_CRITICAL,"%d: %s &(%d)\n", i, channelList[i], channelIdx[i]);  
	
	if (checkMode)
	{
		channelCount = channelCountCor;
		TRACE(DEBUG_CRITICAL,"channelCountCor DDDMAP %d\n", channelCountCor);
		TRACE(DEBUG_CRITICAL,"channelCount DDDDMAP %d\n", channelCount);
	}
	//pthread_mutex_lock(&listaCanalesLock);
	listaCanales = 1;
	//pthread_mutex_unlock(&listaCanalesLock);
	
	getBlockChannels();
	
	TRACE(DEBUG_CRITICAL,"Final de getChannelList\n");
	writeLogHilo(DEBUG_CRITICAL,"Final de getChannelList\n");
	  
	return error;
}

void initRndContainer(Container* container)
{
	int i;
	Mp3Item *nextItem;
	
	container->firstRndItem = container->firstItem;
	container->lastRndItem = container->lastItem;
	
	nextItem = container->firstItem;
	
	for (i=0; i<container->mp3Count; i++)
	{
	 nextItem->nextRndItem = nextItem->nextItem;
	 nextItem->backRndItem = nextItem->backItem;
	 nextItem = nextItem->nextItem;
	}
	
	container->mp3RndCount = container->mp3Count;
}

void initRandomProcess()
{
	int i;
	
	srand((unsigned int) time(0));
	
	for (i=0; i<5; i++)
	 initRndContainer(&currentChannel.containerList[i]);
}

Mp3Item* getRndMp3FileName(Container *container)
{
	int random, i;
	char *ret = NULL;
	Mp3Item *rndItem = NULL;

	do
	{
	 random = (int) (((float)container->mp3RndCount) * rand()/(RAND_MAX+1.0));
	 //TRACE(DEBUG_CRITICAL, "Random 0-Mp3Contenedor: %d\n", random);
	
	 rndItem = container->firstRndItem;
	
	 for(i=0; i<random; i++)
	  rndItem = rndItem->nextRndItem;
	  
	 ret = rndItem->fileName;
	 //TRACE(DEBUG_CRITICAL,"Fichero random: %s\n", ret);
	  
	 if (container->lastContainerSong != ret)
	 {
	  if ((rndItem->backRndItem!=NULL)&&(rndItem->nextRndItem!=NULL))
	  {
	   (rndItem->backRndItem)->nextRndItem = rndItem->nextRndItem;
	   (rndItem->nextRndItem)->backRndItem = rndItem->backRndItem;	
	  }
	  else if ((rndItem->nextRndItem==NULL)&&(rndItem->backRndItem==NULL))
	  {
	  }
	  else if (rndItem->nextRndItem==NULL)
	  {
	   (rndItem->backRndItem)->nextRndItem = NULL;
	   container->lastRndItem = rndItem->backRndItem;
	  }
	  else
	  {
	   (rndItem->nextRndItem)->backRndItem = NULL;
	   container->firstRndItem = rndItem->nextRndItem;
	  }
	 }
	}
	while (container->lastContainerSong==ret && container->mp3RndCount>1);
	
	//TRACE(DEBUG_CRITICAL, "Salgo del bucle\n"); 
	container->mp3RndCount--;
	container->lastContainerSong = ret;		 	 

	if(container->mp3RndCount==0)
	 initRndContainer(container);
	
	

	return rndItem;
}


Mp3Item* getRndMp3Item()
{			
	int random, i, j=0;
	int ranges[5] = {1,6,16,31,51};
	char *ret = NULL;
	Mp3Item *retItem = NULL;

	do
	{
 	 random = (int) (52.0 * rand()/(RAND_MAX+1.0));
	 
	 for (i=0;i<5;i++)
	 {
	  if (random <= ranges[i])
	  {
	   if (currentChannel.containerList[i].mp3Count>0)
	   { 
		//TRACE(DEBUG_CRITICAL, "Random 0-51: %d\n", random);

		retItem = getRndMp3FileName(&currentChannel.containerList[i]);
		ret = retItem->fileName;
	        j++;
		//TRACE(DEBUG_CRITICAL, "%i.Mp3: %s\n", j, retItem->fileName);
	   }
	   break;
	  }
	 }
	}
	while(currentChannel.lastChannelSong==ret || currentChannel.containerList[i].mp3Count==0);
	 

	if (currentChannel.mp3ChnCount > 1)
	 currentChannel.lastChannelSong = ret;

	return retItem;
}

int genPlayList(char *chn)
{
  //FILE *fp;
	char lineBuffer[FILEBUFFSIZE], logLine[128];
	int i, idx, error = 0, channelFound = 0, tabCount = 0, lineCounter = 0, tmp, br = 0, j=0;
	char *ptr, *result, *result2, *tmpBuff1, *tmpBuff2, tmpStr[9];
	Mp3Item *mp3Item = NULL;
	MappedFile chnMf;
	//int ncanciones = 0;
	char info_traza[100];
	FILE *fp;//5.98
	int fd;
	char fileList[17];
	char fileListsec[20];
	//5.99O
	char fileIndex[24];
	char fileIndexsec[27];
	char copyList[1000][18];//5.99G
	struct stat st;
	
	mp3ChannelHdd = 0;
	mp3TotalCor = 0;
	PLAYLISTLEN = 1000;//5.99G
	struct listaEstatica ficheros;
	DIR *dirp;
	struct dirent *d;
	int listFail = 0;
	int listCopySize = 0; //5.99T
	//char command[64];
	//int devuelve;
	
	//struct Lista *ficheros;
	//DIR *dirp;
	//struct dirent *d;
	
	//ficheros = generaLista(); 
	/*Leemos todos los ficheros del directorio de musica y los metemos en ficherosLocal*/
		//dirp = opendir(musicDir);
		//if(dirp == NULL){
	//TRACE(DEBUG_CRITICAL, "Error1\n");
	//return 1;
		//}
		//ficherosLocal = generaLista(ficherosLocal);
		//while((d = readdir(dirp)) != NULL)
	//inserta(ficheros, d->d_name);
		//TRACE(DEBUG_CRITICAL, "Directorio de musica leido, ficheros: %d\n", ficheros->size);
	//closedir(dirp);
	
	//ordena(ficheros);
	//for(i = 0; i < ficheros->size; i++)
	//TRACE(DEBUG_CRITICAL, "Fichero: %s\n", ficheros->l[i]);

	TRACE(DEBUG_CRITICAL,"Inicio de la funcion genPlayList\n");
	writeLogHilo(DEBUG_CRITICAL,"Inicio de la funcion genPlayList\n");
	
	while (!listaCanales) sleep(1);
	
	TRACE(DEBUG_CRITICAL,".6-1.");
	
	memset(&mp3ItemList[0], '\0', sizeof(Mp3Item)*MAXMP3CHN);
	TRACE(DEBUG_CRITICAL,".6-2.");
	
	strncpy(currentChannel.id, chn, CHNLEN);
	currentChannel.id[CHNLEN] = '\0';



	//5.98
	/*if(!listSaveDelete)
	{
		for(i=0; i< channelCount; i++)
		{
			
		snprintf(fileList, 17, "%s%s", CHNPLAYLISTFILE, channelList[i]);
		remove(fileList);
		TRACE(DEBUG_CRITICAL,"archivo borrado %s\n", fileList);

		}
		listSaveDelete = 1;
	}*/
	listSave = 0;
	if(strcmp("SEC",config[73])==0)
	{
		snprintf(fileListsec, 20, "%s%ssec", CHNPLAYLISTFILE, currentChannel.id);
		fp = fopen(fileListsec, "r");
		
	}
	else
	{
		snprintf(fileList, 17, "%s%s", CHNPLAYLISTFILE, currentChannel.id);
		fp = fopen(fileList, "r");
		
	}
	TRACE(DEBUG_CRITICAL,"archivo %s\n", fileList);
	//fp = fopen(fileList, "r");
	TRACE(DEBUG_CRITICAL,"1111111111\n");
	if(fp != NULL){
		fd = fileno(fp);
		if (fstat(fd, &st) != -1 && (st.st_size > 0))//5.99O
		{
			TRACE(DEBUG_CRITICAL,"1222222222\n");
			for(i=0; i<PLAYLISTLEN; i++)
			{
				if(feof(fp))
				{
					TRACE(DEBUG_CRITICAL,"fueraaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n");
					break;
				}
				fscanf(fp, "%s\n", copyList[i]);
				TRACE(DEBUG_CRITICAL,"%i %s\n", i, copyList[i]);
				listCopySize = i;
				if (strstr(copyList[i], ".MP3")==NULL)
					{
						TRACE(DEBUG_CRITICAL,"LISTA CORRUPTAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAAA\n");
						listFail = 1;
						break;

					}

			}
			
			fflush(fp);
			fsync(fileno(fp));
			fclose(fp);
			if(listFail)
			{
				sendEntidad(config[4], "CANAL", currentChannel.id, "CORRUPT LIST",  1);
				if(strcmp("SEC",config[73])==0)
				{

					remove(fileListsec);
					remove(fileIndexsec);
				}
				else
				{
					remove(fileList);
					remove(fileIndex);

				}
				sync();
				listSave = 0;
				listFail = 0;
			}
			else
			{
				listSave = 1;
			}
		}
		else//5.99O
		{
				fclose(fp);
				sendEntidad(config[4], "CANAL", currentChannel.id, "LIST SIZE 0",  1);
				if(strcmp("SEC",config[73])==0)
				{

					remove(fileListsec);
					remove(fileIndexsec);
				}
				else
				{
					remove(fileList);
					remove(fileIndex);

				}
				sync();
			}
		
		
	}

	pthread_mutex_lock(&chnFileAccessLock);
	TRACE(DEBUG_CRITICAL,".6-3.");
	//if ((fp=fopen(CHNFILE, "r"))!=NULL)
	
	br = channelIdx[activeChannel];
	
	if (mapFile(CHNFILE, &chnMf))
	{	 
	 //while(readLine(fp, lineBuffer, &lineCounter, NULL)>0)
	 while(readMapLine(&chnMf, lineBuffer, &lineCounter, NULL, &br)>0)
	 { 
	  //if ((ptr = strstr(lineBuffer, CHNID))!=NULL)
	  if ((ptr = strstr(lineBuffer, CHNID2))!=NULL)//MB Diciembre 2009
	  {
	   
	   channelFound = 1;
	   if (*(++ptr+CHNIDLEN) == '=')
	   {
	 		ptr+=CHNIDLEN;
		
		for (i=0; i<strlen(chn);i++)
		{
		 if (*(++ptr) != chn[i])
		 {
		  channelFound = 0;
		  break;
		 }
		 
		}
	   }
	   else
		channelFound = 0;		
	  }
	  
	  if (channelFound)
	   break;
	 }
	}  
	TRACE(DEBUG_CRITICAL,".6-4.");
	  
	if (channelFound) 
	{
		//5.99A
		ficheros.size = 0;
		/*Leemos todos los ficheros del directorio de musica y los metemos en fich\erosLocal*/
		dirp = opendir(musicDir);
		if(dirp == NULL){
			TRACE(DEBUG_CRITICAL, "Error, no puedo abrir el directorio\n");
			//MB Abril 2010
			if(debugOn)
			{
				strcpy(msgDebug,"downloadMusic no puedo abrir musicDir");
				sendDebug(NULL, config[4],msgDebug);
			}
			
		}
		while((d = readdir(dirp)) != NULL){
		  int i;
		  char n_fichero[256];

		  for(i = 0; i < strlen(d->d_name); i++)
		    n_fichero[i] = toupper(d->d_name[i]);
		  n_fichero[i] = '\0';
  
		  Einserta(&ficheros, n_fichero);
		}

		closedir(dirp);

		TRACE(DEBUG_CRITICAL, "Antes de ordenar la lista estática\n");
		Eordena(&ficheros);

		//TRACE(DEBUG_ERROR,"ChannelFound\n");
		writeLogHilo(DEBUG_ERROR,"ChannelFound\n");
	 //while ((readLine(fp, lineBuffer, &lineCounter, NULL)>0) && (currentChannel.mp3ChnCount < MAXMP3CHN))
	 while ((readMapLine(&chnMf, lineBuffer, &lineCounter, NULL, &br)>0) && (currentChannel.mp3ChnCount < MAXMP3CHN))
	 {
	 	//TRACE(DEBUG_TRACE,"While iteracion %i\n",cont_traza);
	 	sprintf(info_traza, "While iteracion %i\n",cont_traza);
		writeLogHilo(DEBUG_TRACE, info_traza);
		cont_traza++;
	  //if ((ptr = strstr(lineBuffer, CHNID))!=NULL)
		if ((ptr = strstr(lineBuffer, CHNID2))!=NULL)//MB diciembre 2009
	   break;
	  else
	  {
	  	//TRACE(DEBUG_WARN,"En el else de 'ptr = strstr(lineBuffer, CHNID)' %i\n",atoi(CHNID));
	  	sprintf(info_traza,"En el else de 'ptr = strstr(lineBuffer, CHNID)' %i\n",atoi(CHNID));
		writeLogHilo(DEBUG_WARN, info_traza);
	   tabCount = 0;
	   for (i=0; i<strlen(lineBuffer); i++)
	   {
		if (lineBuffer[i]=='\t')
		tabCount++;
	   }
			//TRACE(DEBUG_WARN,"Fuera del for\n");
		writeLogHilo(DEBUG_WARN, "Fuera del for\n");
	   if (tabCount!=5 && tabCount!=3)
	   {
		if (((ptr = strstr(lineBuffer, CHNAME))==NULL) && ((ptr = strstr(lineBuffer, CHLOCK))==NULL))//5.99A
		{
			sprintf(logLine, "genPlayList() ERROR: Error en Listado de Ficheros (Linea %d)", lineCounter);
			writeLog(logLine, 4, 1);
			//MB Abril 2010
			if(debugOn)
			{
			snprintf(msgDebug, 48, "ERROR: Error en Listado de Ficheros (Linea %d)", lineCounter);
			msgDebug[strlen(msgDebug)-1] = '\0';
			sendDebug(NULL, config[4], msgDebug);
			}
		}
	   }
	   else
	   {
	  	//TRACE(DEBUG_WARN,"En el else de 'tabCount!=5 && tabCount!=3' %i\n",tabCount);
	  	sprintf(info_traza,"En el else de 'tabCount!=5 && tabCount!=3' %i\n",tabCount);
		writeLogHilo(DEBUG_WARN, info_traza);

		idx = 0;
   		error = 0;

		mp3Item = &mp3ItemList[currentChannel.mp3ChnCount];

		result = strtok_rr(lineBuffer, '\t', &tmpBuff1);
		
		if ((result!=NULL) && (strlen(result)<10))
			{
		 strncpy(mp3Item->id, result, strlen(result));
		 mp3Item->id[strlen(result)] = '\0';
		}
		else
		 error = 1;
		
		while((result = strtok_rr(NULL, '\t', &tmpBuff1)) != NULL)
		{
	
	 	//TRACE(DEBUG_TRACE,"Segundo While iteracion %i\n",cont_traza1);
	 	sprintf(info_traza, "Segundo While iteracion %i\n",cont_traza1);
		writeLogHilo(DEBUG_TRACE, info_traza);
		cont_traza1++;
		 idx++;
		 
		 if (tabCount==3)
		 {
		  switch (idx)
		  {
		   case 1:
			//if (strlen(result)<25)
			if (strlen(result)<18)//MB septiembre 2010 para liberar memoria
			{
			 strncpy(mp3Item->fileName, result, strlen(result));
			 mp3Item->fileName[strlen(result)] = '\0';
			}
			else
			 error = 1;
		   break;
		  
		   case 2:
		     mp3Item->playAllowTime.hour = 0;
		     mp3Item->playAllowTime.minute = 0;
		     mp3Item->playAllowTime.second = 1;		
		     
		     
		     mp3Item->playDenyTime.hour = 23;
		     mp3Item->playDenyTime.minute = 59;
		     mp3Item->playDenyTime.second = 59;		
		
		if (strlen(result)>0)
			 mp3Item->priority = atoi(result);
			else
			{
			 error = 1;
			 sprintf(logLine, "Error Prioridad en Listado de Ficheros (Linea %d)", lineCounter);
			 writeLog(logLine, 4, 1);
			 sendError(config[4], logLine, "ERR-330");//5.99A
			 //MB Abril 2010
			 if(debugOn)
			 {
			 snprintf(msgDebug, 48, "Error Prioridad en Listado de Ficheros (Linea %d)", lineCounter);
			 msgDebug[strlen(msgDebug)-1] = '\0';
			 sendDebug(NULL, config[4], msgDebug);
			 }
			}
		   break;
		   
		   default:
		   break;
		  }
		 }
		 else
		 {
		  switch (idx)
		  {
		   case 1:
			//if (strlen(result)<25)
			if (strlen(result)<18)//MB septiembre 2010 para liberar memoria
			{
			 strncpy(mp3Item->fileName, result, strlen(result));
			 mp3Item->fileName[strlen(result)] = '\0';
			}
			else
			 error = 1;
		   break;
	 
		   case 2:		   
			memset(&(mp3Item->playAllowTime), '\0', sizeof(Date));
			result2 = NULL;
		  
			if ((strlen(result)<9)&&(strlen(result)>4))
			{
			 strcpy(tmpStr, result);
			 result2 = strtok_rr(tmpStr, ':', &tmpBuff2);
			 if (result2!=NULL)
			 {
			  tmp = atoi(result2);
			  if (tmp<=23 && tmp>=0)
			  {
		   mp3Item->playAllowTime.hour = tmp;
			   result2 = strtok_rr(NULL, ':', &tmpBuff2);
			  }
			  else
			   error = 1;
			  if ((result2!=NULL)&&(!error))
			  {
		   tmp = atoi(result2);
		   if (tmp<60 && tmp>=0)
		   {
			mp3Item->playAllowTime.minute = tmp;
			result2 = strtok_rr(NULL, ':', &tmpBuff2);
		   }
		   else
			error = 1;
		   if ((result2!=NULL)&&(!error))
			   {
			tmp = atoi(result2);
			if (tmp<60 && tmp>=0)
			 mp3Item->playAllowTime.second = tmp;
				else
				 error= 1;
			   }
		  }
			  else
			   error =1;
			 }
			 else
			  error = 1;
			}
			else
			 error = 1;
		  
			if (error)
			{
			 sprintf(logLine, "Error Hora Inicio en Listado de Ficheros (Linea %d)", lineCounter);
			 writeLog(logLine, 4, 1);
			 sendError(config[4], logLine, "ERR-330");//5.99A
			 //MB Abril 2010
			 if(debugOn)
			 {
			 snprintf(msgDebug, 48, "Error Hora Inicio en Listado de Ficheros (Linea %d)", lineCounter);
			 msgDebug[strlen(msgDebug)-1] = '\0';
			 sendDebug(NULL, config[4], msgDebug);
			 }
			} 		   
		  		   
		   break;
	 
		   case 3:
			memset(&(mp3Item->playDenyTime), '\0', sizeof(Date));
			result2 = NULL;
		  
			if ((strlen(result)<9)&&(strlen(result)>4))
			{
			 strcpy(tmpStr, result);
			 result2 = strtok_rr(tmpStr, ':', &tmpBuff2);
			 if (result2!=NULL)
			 {
			  tmp = atoi(result2);
			  if (tmp<=23 && tmp>=0)
			  {
		   mp3Item->playDenyTime.hour = tmp;
			   result2 = strtok_rr(NULL, ':', &tmpBuff2);
			  }
			  else
			   error = 1;
			  if ((result2!=NULL)&&(!error))
			  {
		   tmp = atoi(result2);
		   if (tmp<60 && tmp>=0)
		   {
			mp3Item->playDenyTime.minute = tmp;
			result2 = strtok_rr(NULL, ':', &tmpBuff2);
		   }
		   else
			error = 1;
		   if ((result2!=NULL)&&(!error))
			   {
			tmp = atoi(result2);
			if (tmp<60 && tmp>=0)
			{
			 mp3Item->playDenyTime.second = tmp;
			 if ((mp3Item->playAllowTime.hour == mp3Item->playDenyTime.hour) &&
				(mp3Item->playAllowTime.minute == mp3Item->playDenyTime.minute) &&
			(mp3Item->playAllowTime.second == mp3Item->playDenyTime.second))
			  error = 1;
			}
				else
				 error= 1;
			   }
		  }
			  else
			   error =1;
			 }
			 else
			  error = 1;
			}
			else
			 error = 1;
		  
			if (error)
			{
			 sprintf(logLine, "Error Hora Fin en Listado de Ficheros (Linea %d)", lineCounter);
			 writeLog(logLine, 4, 1);
			 sendError(config[4], logLine, "ERR-330");//5.99A
			 //MB Abril 2010
			 if(debugOn)
			 {
			 snprintf(msgDebug, 48, "Error Hora Fin en Listado de Ficheros (Linea %d)", lineCounter);
			 msgDebug[strlen(msgDebug)-1] = '\0';
			 sendDebug(NULL, config[4], msgDebug);
			 }
			 }
		   
		   break;
	 
		   case 4:
			if (strlen(result)>0)
			 mp3Item->priority = atoi(result);
			else
			{
			 error = 1;
			 sprintf(logLine, "Error Prioridad en Listado de Ficheros (Linea %d)", lineCounter);
			 writeLog(logLine, 4, 1);
			 sendError(config[4], logLine, "ERR-330");//5.99A
			 //MB Abril 2010
			 if(debugOn)
			 {
			 snprintf(msgDebug, 48, "Error Prioridad en Listado de Ficheros (Linea %d)", lineCounter);
			 msgDebug[strlen(msgDebug)-1] = '\0';
			 sendDebug(NULL, config[4], msgDebug);
			 }
			}
		   break;
		  
		   default:
		   break;	
		  }
		 }
		}
		
		
	
		//TRACE(DEBUG_WARN,"Fuera del Segundo While %i iteraciones \n",cont_traza1);
		sprintf(info_traza, "Fuera del Segundo While %i iteraciones \n",cont_traza1);
		writeLogHilo(DEBUG_WARN, info_traza);
		cont_traza1 = 0;
		
		sprintf(logLine, "%s%s", musicDir, mp3Item->fileName);
		
		//5.99A
		if(EperteneceB(&ficheros, mp3Item->fileName))
			mp3ChannelHdd++;

		mp3TotalCor++;

		//if (!perteneceB(ficheros, mp3Item->fileName)) 
		//error = 1;
		
		if (!error) {
		  //ncanciones++;
			//TRACE(DEBUG_WARN,"Antes insertMp3Channel\n");
		writeLogHilo(DEBUG_WARN,"Antes insertMp3Channel\n");

#ifdef YUXING
		mp3Item->playAllowTime.year = 2000;
		mp3Item->playAllowTime.month = 1;
		mp3Item->playAllowTime.day = 1;

		mp3Item->playDenyTime.year = 2000;
		mp3Item->playDenyTime.month = 1;
		mp3Item->playDenyTime.day = 1;
#endif
		//MB Abril 2010 para no insertar los archivos si no existen		
		//strcpy(command, musicDir);
		//strcat(command, mp3Item->fileName);
		//TRACE(DEBUG_CRITICAL, "Nombre fichero: %s\n", command);
		//devuelve = stat(command, &st);
		//TRACE(DEBUG_CRITICAL, "devuelve: %i\n", devuelve);
		//if (stat(command, &st)!=-1)
		{
			//TRACE(DEBUG_CRITICAL, "Existe fichero: %s\n", command);

			if(strcmp("SEC",config[73])==0)
			{
				TRACE(DEBUG_CRITICAL,"SECUENCIALLLLLLLL\n");
				if(listSave)
				{
					for(i=0; i<PLAYLISTLEN; i++)
					{
						if(j<PLAYLISTLEN)//5.99Q
						{
							
						if(strcmp(copyList[i],mp3Item->fileName)==0)
						{
							TRACE(DEBUG_CRITICAL,"encontrado%i %i\n", i, j);
							/*TRACE(DEBUG_CRITICAL,"encontrado%i\n", i);
							if(strcmp("ALT",config[73])==0)
							{
							 insertMp3Channel(mp3Item);
							}
							else if(strcmp("SEC",config[73])==0)*/
							{
								if(i<PLAYLISTLEN)
								{
								//TRACE(DEBUG_CRITICAL,"genPlayList 2\n");
								currentPlayList[i]=mp3Item;
								//TRACE(DEBUG_CRITICAL,"genPlayList 3\n");
								//TRACE(DEBUG_CRITICAL, "PlayList %i, FICHERO: %s, PRIORIDAD: %d\n", j, currentPlayList[j]->fileName, currentPlayList[j]->priority);
								
								//TRACE(DEBUG_CRITICAL,"genPlayList 4\n");
								currentChannel.mp3ChnCount++;
								//TRACE(DEBUG_CRITICAL,"genPlayList 5\n");
								
								j++;
								PLAYLISTLENSEC = j;
								
								}
								
							}
							//TRACE(DEBUG_CRITICAL,"Lista %i %s\n", j,  currentPlayList[j]->fileName);
							break;
						}
						
						}
						else
						{
							TRACE(DEBUG_CRITICAL,"ya tenemos 1000 %i\n", j);
							break;
						}
					}
					//currentPlayList[j]= '\0';
				}
				else
				{
					if(j<PLAYLISTLEN)
					{
						//TRACE(DEBUG_CRITICAL,"genPlayList 2\n");
						currentPlayList[j]=mp3Item;
						//TRACE(DEBUG_CRITICAL,"genPlayList 3\n");
						//TRACE(DEBUG_CRITICAL, "PlayList %i, FICHERO: %s, PRIORIDAD: %d\n", j, currentPlayList[j]->fileName, currentPlayList[j]->priority);
						
						//TRACE(DEBUG_CRITICAL,"genPlayList 4\n");
						currentChannel.mp3ChnCount++;
						//TRACE(DEBUG_CRITICAL,"genPlayList 5\n");
						j++;
						PLAYLISTLENSEC = j;
						
						
					}
				}
			}

			else
			{
			 //MB Diciembre 2011
			if(strcmp("ALT",config[73])==0)
			{
				TRACE(DEBUG_CRITICAL,"Altttttlllllllllll\n");
				if(listSave)
				{
					for(i=0; i<PLAYLISTLEN; i++)
					{
						if(j<PLAYLISTLEN)//5.99Q
						{
							
						if(strcmp(copyList[i],mp3Item->fileName)==0)
						{
							TRACE(DEBUG_CRITICAL,"encontrado%i %i\n", i, j);
							/*TRACE(DEBUG_CRITICAL,"encontrado%i\n", i);
							if(strcmp("ALT",config[73])==0)
							{
							 insertMp3Channel(mp3Item);
							}
							else if(strcmp("SEC",config[73])==0)*/
							{
								if(i<PLAYLISTLEN)
								{
								//TRACE(DEBUG_CRITICAL,"genPlayList 2\n");
								currentPlayList[i]=mp3Item;
								//TRACE(DEBUG_CRITICAL,"genPlayList 3\n");
								//TRACE(DEBUG_CRITICAL, "PlayList %i, FICHERO: %s, PRIORIDAD: %d\n", j, currentPlayList[j]->fileName, currentPlayList[j]->priority);
								
								//TRACE(DEBUG_CRITICAL,"genPlayList 4\n");
								currentChannel.mp3ChnCount++;
								//TRACE(DEBUG_CRITICAL,"genPlayList 5\n");
							
								j++;
								PLAYLISTLENSEC = j;
								
								}
								
							}
							//TRACE(DEBUG_CRITICAL,"Lista %i %s\n", j,  currentPlayList[j]->fileName);
							break;
						}
						
						}
						else
						{
							TRACE(DEBUG_CRITICAL,"ya tenemos 1000 %i\n", j);
							break;
						}
					}
					//currentPlayList[j]= '\0';
				}
				else
				{
				 insertMp3Channel(mp3Item);
				}
			}
			
			}
		}
		}
	   }
	  }	  
	  
	  error = 0;
	  }
	   //5.99T comprobamos que todos los elementos la lista estan en el cor
		if(listSave)
		{
			TRACE(DEBUG_CRITICAL,"encontrados cor%i tamaño lista%i\n", PLAYLISTLENSEC, listCopySize+1);
			if(PLAYLISTLENSEC != listCopySize+1)
			{
				TRACE(DEBUG_CRITICAL,"ERRORRRRRRR tamaño lista volvemos a generar\n");
				sendEntidad(config[4], "CANAL", currentChannel.id, "CORRUPT LIST",  1);
					if(strcmp("SEC",config[73])==0)
					{

						remove(fileListsec);
						remove(fileIndexsec);
					}
					else
					{
						remove(fileList);
						remove(fileIndex);

					}
					sync();
					pthread_mutex_unlock(&chnFileAccessLock);
					listSave = -1;
					listFail = 0;
					return 1;
					
			}
		}
	 	//TRACE(DEBUG_ERROR,"Fuera del Primer While %i iteraciones \n",cont_traza);
		sprintf(info_traza, "Fuera del Primer While %i iteraciones \n",cont_traza);
		writeLogHilo(DEBUG_ERROR, info_traza);
		cont_traza=1;
	TRACE(DEBUG_CRITICAL,".6-5.");
	   
	 if (currentChannel.mp3ChnCount>0){	
		 if(!listSave)//5.98
		 {
			if(currentChannel.mp3ChnCount<=PLAYLISTLEN)
				PLAYLISTLEN = currentChannel.mp3ChnCount;//5.99A PARA LISTAS DINAMICAS
			 //MB Diciembre 2011
			if(strcmp("ALT",config[73])==0)
			 {
				initRandomProcess();		 
				for(i = 0; i < PLAYLISTLEN; i++){
				currentPlayList[i] = getRndMp3Item();
				//TRACE(DEBUG_CRITICAL, "PlayList %i, FICHERO: %s, PRIORIDAD: %d\n", i, currentPlayList[i]->fileName, currentPlayList[i]->priority);
				}
				TRACE(DEBUG_CRITICAL,".6-6..");
				PLAYLISTLENSEC = PLAYLISTLEN;
			}
		 }
		 //ENVIAR TRAMA  5.99A
		 sendEntidad(config[4], "CANAL", currentChannel.id, "TOTMP3",  mp3ChannelHdd);
		 sendEntidad(config[4], "CANAL", currentChannel.id, "TOTCOR",  mp3TotalCor);
	 }
	 else{
	   error = 1;
	   sprintf(logLine, "No se Encuentran Ficheros Validos en el Canal %s", chn);
	   writeLog(logLine, 4, 1);
	   sendError(config[4], logLine, "ERR-330");//5.99A
	   //5.99UParcheV
		sendEntidad(config[4], "CANAL", chn, "SIN FICHEROS VALIDOS",  1);
	   //MB Abril 2010
	   if(debugOn)
	   {
	   snprintf(msgDebug, 48, "No se Encuentran Ficheros Validos en el Canal %s", chn);
	   msgDebug[strlen(msgDebug)-1] = '\0';
	   sendDebug(NULL, config[4], msgDebug);
	   }
	 }
	 
	 unmapFile(&chnMf);	 	 	  
	}
	else{
	  error = 1;
	  sprintf(logLine, "No se Encuentra el Canal %s en Listado de Canales", chn);
	  writeLog(logLine, 4, 1);
	  sendError(config[4], logLine, "ERR-330");//5.99A
	  //5.99UParcheV
	  sendEntidad(config[4], "CANAL", chn, "NO DISPONIBLE EN LISTA",  1);
	  //MB Abril 2010
	  if(debugOn)
	  {
	   snprintf(msgDebug, 48, "No se Encuentra canal %s en listado", chn);
	   msgDebug[strlen(msgDebug)-1] = '\0';
	   sendDebug(NULL, config[4], msgDebug);
	  }
	}
	
	//if (fp!=NULL)
	//fclose(fp);
	
 	pthread_mutex_unlock(&chnFileAccessLock);
	
	//TRACE(DEBUG_CRITICAL,"Final de genPlayList\n");
	writeLogHilo(DEBUG_CRITICAL,"Final de genPlayList\n");
	//eliminaLista(ficheros);
 	genPlayListBlock = 0;
	
	//MB Abril 2011
	numMp3Chn = currentChannel.mp3ChnCount;

	//5.98 guarda playlist
	TRACE(DEBUG_CRITICAL,"Iiiiiiii\n");
	if(strcmp("SEC",config[73])==0)
	{
		snprintf(fileListsec, 20, "%s%ssec", CHNPLAYLISTFILE, currentChannel.id);
		snprintf(fileIndexsec, 27, "%s%ssec", INDEXLIST, channelList[i]);
		TRACE(DEBUG_CRITICAL,"Iaaaaaaaaaaaaaaaaaa\n");

	if ((currentChannel.mp3ChnCount>0) && (numPlayList[atoi(currentChannel.id)].indice == 0 &&(!readIndexInit))||(stat(fileListsec, &st)==-1))
	{
		remove(fileListsec);
		//5.99O
		remove(fileIndexsec);
		sync();
		if(PLAYLISTLENSEC)
		{
		fp = fopen(fileListsec, "w+");
		TRACE(DEBUG_CRITICAL,"glglglglgl\n");
		if(fp != NULL){
			for(i=0; i<PLAYLISTLENSEC; i++)
			{
				fprintf(fp, "%s\n", currentPlayList[i]->fileName);
				TRACE(DEBUG_CRITICAL,"%i %s\n", i,  currentPlayList[i]->fileName);
			}
			TRACE(DEBUG_CRITICAL,"wwwwwwwwwwwwwwww\n");
			sendEntidad(config[4], "CANAL", currentChannel.id, "NEW LIST HDD", 1);//5.99k
			fflush(fp);
			fsync(fileno(fp));
			fclose(fp);
			
		}
		listSave = 1;
		}
	}
	}
	else
	{
		snprintf(fileList, 17, "%s%s", CHNPLAYLISTFILE, currentChannel.id); 
		snprintf(fileIndex, 24, "%s%s", INDEXLIST, channelList[i]);
		TRACE(DEBUG_CRITICAL,"Iaaaaaaaaaaaaaaaaaa\n");

	if ((currentChannel.mp3ChnCount>0) && (numPlayList[atoi(currentChannel.id)].indice == 0 &&(!readIndexInit))||(stat(fileList, &st)==-1))
	{
		remove(fileList);
		//5.99O
		remove(fileIndex);
		sync();
		fp = fopen(fileList, "w+");
		TRACE(DEBUG_CRITICAL,"glglglglgl\n");
		if(fp != NULL){
			for(i=0; i<PLAYLISTLENSEC; i++)
			{
				fprintf(fp, "%s\n", currentPlayList[i]->fileName);
				TRACE(DEBUG_CRITICAL,"%i %s\n", i,  currentPlayList[i]->fileName);
			}
			TRACE(DEBUG_CRITICAL,"wwwwwwwwwwwwwwww\n");
			sendEntidad(config[4], "CANAL", currentChannel.id, "NEW LIST HDD", 1);//5.99k
			fflush(fp);
			fsync(fileno(fp));
			fclose(fp);
			
		}
		listSave = 1;
	}
	}
	
	
	return error;
}
