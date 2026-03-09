/*********************************************************************
 * @file ftp.c
 * @brief Funciones relacionadas con la comunicacion FTP con los servidores de TSdM
 * @author Javier Chico
 * @date 08-31-2007
 * @details
 *
 *
 * @version
 * @date
 * @author
 * @note
 *
 ********************************************************************/


#include "ftp.h"
#include "HiloIP.h"
#include "./libFTP/ftplib.h"
#include "./libLCD/liblcd.h"
#include "./libLCD/liblcdmsg.h"
#include "tratamientos.h"
#include "encriptacion.h"
#include "publicidad.h"
#include "udp.h"
#include "Lista-Estatica.h"
#include "parserConfig.h"
#include "listaReproduccion.h"
#include "canal.h"
#include "logs.h"
#include "mixer.h"
#include "Hybroad_upgrade.h"
#include "yxapi.h"
#include <string.h>
#include <stdio.h>
#include <pthread.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <ctype.h>

//#include 





#ifdef YUXING

extern pthread_t playThread;
pthread_t DisplayTaskidSdk, DisplayTaskidTec;
//extern pthread_mutex_t activeChannelLock;//MB Octubre 2010
void playAudio(void *arg);

#endif


/* Variables globales */

Date connStart, connEnd, connCurrent;
static int configIndex ;
unsigned char  hourExist = 0;//By MB
//volatile int dateChng = 0;//MB Septiembre 2009
volatile int deleteOrd = 0;//MB Octubre 2009
volatile int aMp3 = 0;//MB Febrero 2010
volatile int cMp3 = 0;//MB Febrero 2010
volatile int getLogProcess = 0;//MB Febrero 2010
int fileSize;//MB Marzo 2010
int  bandwidth;
int timeDownload;
int errorDisp;
int haveRegenprog = 0;// MB para saber si existe la orden regenprog.
int havePurgadoMp3 = 0;// MB para saber si existe la orden regenprog.
int downloadCount=0; //MB Julio 2011 la hacemos global
int downloadCountPub=0; //MB Julio 2011 la hacemos global

#ifdef YUXING
	int lanzarBusqueda = 0;
#endif
//Ordenes pocesables
static char *serverOrders[SERVERORDERS] = { "FICHINI", "GETINI", "GET", "PUBLICIDAD", "REBOOT", "BASEMUSICAL",
                                            "DELETE", "GETLOG", "STOP", "START", "IDIOMA", "HORARIOSCANAL", "PURGARMP3", "REGENPROG" };//MB octubre 2011. Nueva orden para get.
ServerOrder serverOrderList[SERVERORDERS];
int serverOrderCount;

//MArzo 2013 para ordenes actualizacion SDK
static char *serverOrdersSdk[SERVERORDERSSDK] = { "UPTEC", "UPSDK" };
ServerOrder serverOrderListSdk[SERVERORDERSSDK];
int serverOrderCountSdk;

extern char line1[];
extern volatile int stopPlaying;
extern int genPlayListBlock;
extern volatile int changeChannelFlag;
extern int pubPlaying;

//MB Octubre 2010
//extern char line1[], line2[];
//char channelList[MAXCHN][CHNLEN+1];
//char channelListNames[MAXCHN][CHNNAMELEN+3];//By MB guarda nombres de los canales.
//extern volatile int activeChannel;

/* Variables de otros modulos */

extern pthread_mutex_t iniFileAccessLock, stopConnLock, endConnWorkLock, connectedBoxLock, checkConnectionLock, changeIniLock,
  changeChnFileLock, stopMusicLock, volumeLock, pauseAudioLock, logFileAccessLock, standByLock, endStopPubLock, stopPubLock,
  pubFileAccessLock, boxBlockedLock, endStopMusicLock, displayAccessLock, chnFileAccessLock, logConnLock, memLock, stopCanLock, chnFileAccessLock, endStopCanLock, purgeLock;

//config connError

extern volatile int stopConn, endConnWork, changeIni, connectedBox, standByState, stopMusic, pauseAudioFlag, boxBlocked, stopPub,
  endStopPub, debo_procesar, dirEstatico, checkConnection, endStopMusic, last_file_downloaded, forceConnectionFlag, changeChnFile, firstIni, stopCan,
  endStopCan, iniUpdate, connectedWifi, updateSDK;//MB Enero 2011

extern pthread_t mainThread, connThread, canThread, mainCanThread;

extern char tmpStrA[128], tmpStrB[128], tmpPath[128]; //<- definidos en HiloIP.c


//extern static netbuf *netBuf;

extern int registrando, size, connError, channelCount, logConnection, changeChannelHour, generateChangeChannel;

extern int configRR[];

extern char *config[TOKENS];

extern char channelList[MAXCHN][CHNLEN+1];

extern char *tokens[TOKENS];

extern char *version;

extern char *musicDir, *ordDir, *pubDir; //<- definidos en HiloIP.c

extern int newCor;//MB septiembre 2009

extern char msgDebug[64];//MB Abril 2010

extern unsigned short int debugOn;//MB Abril 2010

extern Channel currentChannel;//MB Abril 2010

extern int mp3Size, mp3Count, sizeHdd;//Tamaño de carpeta mp3 y numero de archivos mp3.MB Septiembre 2010

//extern int channelNames;//By MB para el control de nombres de canal octubre 2010

extern char modeFtpG[2];//Marzo 2013

extern int dateConnEnd; //5.99W plat683

extern int first;

void fixPath(char *oldPath, char newPath[])
{
	int i;
	
	memset(&newPath[0], '\0', 128);
	
	if (strlen(oldPath)<128)
	{
	 strncpy(&newPath[1], oldPath, strlen(oldPath));
	 newPath[0] = '.';
	 for(i=1; i<strlen(newPath); i++)
	 {
	  if (newPath[i]=='\\') 
	   newPath[i] = '/';
	 }
	 newPath[strlen(newPath)] = '\0';
	}
}

int ftpConnect(char *server)
{
	char tmpStr[128];
	int ret = 1;
	int cont_errores = 0;
	struct hostent *hostFTP = NULL;
	//MB Abril 2011
#ifdef YUXING
	FILE *fp;
	char command[64];
	char read[100];
	char * pch;
#endif
	char strFtpBack[16], strUdpBack[16];
	struct stat st;
	netBuf = NULL;
	
	/*if(connectedWifi)
		FtpInit();*/
	
	if (server == NULL)
	{
		if (configIndex != -1) {
		  TRACE(DEBUG_CRITICAL, "ftpConnect: Antes del mutex\n");
			pthread_mutex_lock(&iniFileAccessLock);
			TRACE(DEBUG_CRITICAL, "ftpConnect: Antes del snprintf\n");
			snprintf(tmpStr, 128, "%s:%d", config[configRR[configIndex]], atoi(config[configRR[configIndex]+1]));
			pthread_mutex_unlock(&iniFileAccessLock);
			if ((hostFTP = gethostbyname(config[configRR[configIndex]])) == NULL) return 1;
			TRACE(DEBUG_CRITICAL, "ftpConnect: Antes del FtpConnect tmpstr->%s\n", tmpStr);

			if (FtpConnect(tmpStr, &netBuf)){
			  TRACE(DEBUG_CRITICAL, "Ha funcionado el FtpConnect\n");			
			  return 0;
			}
			TRACE(DEBUG_CRITICAL, "No ha funcionado el FtpConnect\n");
			return 1;
		}
		TRACE(DEBUG_CRITICAL, "ftpConnect: Antes del do\n");

		do
		{
			TRACE(DEBUG_CRITICAL,"ftpConnect intento: %i\n", cont_errores);
			
			pthread_mutex_lock(&stopConnLock);
			if (stopConn==1)
			{
				pthread_mutex_unlock(&stopConnLock);
				pthread_mutex_lock(&endConnWorkLock);
				endConnWork = 1;
				pthread_mutex_unlock(&endConnWorkLock);
				TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
				writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
				pthread_exit(0);
			}
			pthread_mutex_unlock(&stopConnLock);

			configIndex = (configIndex+1)%3;
	
			pthread_mutex_lock(&iniFileAccessLock);
			snprintf(tmpStr, 128, "%s:%d", config[configRR[configIndex]], atoi(config[configRR[configIndex]+1]));
			pthread_mutex_unlock(&iniFileAccessLock);
	
			usleep(FTPKEEPALIVE);
	
			/*if (cont_errores == 3) {
				TRACE(DEBUG_CRITICAL,"FtpConnect: Me vuelvo\n");
				pthread_mutex_lock(&connectedBoxLock);
				if ((connectedBox != 2) && (checkConnection) && (!dirEstatico))
				{
					connectedBox = 0;
					pthread_mutex_unlock(&connectedBoxLock);
					TRACE(DEBUG_CRITICAL,"No hay conexion 1\n");
					if (pthread_mutex_trylock(&checkConnectionLock)==0) {
						checkConnection = 0;
						pthread_mutex_unlock(&checkConnectionLock);
					}
				}*/

			//5.98
			if (cont_errores == 3 && (stat(SERVERS_FILE2, &st)==0)) {
				//probamos con el servidor viejo
				TRACE(DEBUG_CRITICAL,"SERVIDOR 1\n");
				if ((fp = fopen(SERVERS_FILE2, "r")))
				  {
					fscanf(fp, "FTP=%s\n",strFtpBack);
					fscanf(fp, "UDP=%s\n",strUdpBack);
					fclose(fp);
				  }
				sleep(1);
				pthread_mutex_lock(&iniFileAccessLock);
				snprintf(tmpStr, 128, "%s:%d", strFtpBack, atoi(config[configRR[configIndex]+1]));
				pthread_mutex_unlock(&iniFileAccessLock);
					
			}
			else if (cont_errores == 4 && (stat(SERVERS_FILE3, &st)==0)) {
				//probamos con el servidor de cliente
				TRACE(DEBUG_CRITICAL,"SERVIDOR 2\n");
				if ((fp = fopen(SERVERS_FILE3, "r")))
				  {
					fscanf(fp, "FTP=%s\n",strFtpBack);
					fscanf(fp, "UDP=%s\n",strUdpBack);
					fclose(fp);
				  }
				pthread_mutex_lock(&iniFileAccessLock);
				snprintf(tmpStr, 128, "%s:%d", strFtpBack, atoi(config[configRR[configIndex]+1]));
				pthread_mutex_unlock(&iniFileAccessLock);
			}
			else if (cont_errores == 5 && (stat(SERVERS_FILE4, &st)==0)) {
				//probamos con el servidor onthespot
				if ((fp = fopen(SERVERS_FILE4, "r")))
				  {
					  TRACE(DEBUG_CRITICAL,"SERVIDOR 3\n");
					fscanf(fp, "FTP=%s\n",strFtpBack);
					fscanf(fp, "UDP=%s\n",strUdpBack);
					fclose(fp);
				  }
				pthread_mutex_lock(&iniFileAccessLock);
				snprintf(tmpStr, 128, "%s:%d", strFtpBack, atoi(config[configRR[configIndex]+1]));
				pthread_mutex_unlock(&iniFileAccessLock);
					
			}
			else if (cont_errores == 6 || cont_errores == 3) {
				TRACE(DEBUG_CRITICAL,"FtpConnect: Me vuelvo\n");
				TRACE(DEBUG_CRITICAL,"SERVIDOR afañsdofmafmñoafm\n");
				pthread_mutex_lock(&connectedBoxLock);
				if ((connectedBox != 2) && (checkConnection) && (!dirEstatico))
				{
					connectedBox = 0;
					pthread_mutex_unlock(&connectedBoxLock);
					TRACE(DEBUG_CRITICAL,"No hay conexion 1\n");
					if (pthread_mutex_trylock(&checkConnectionLock)==0) {
						checkConnection = 0;
						pthread_mutex_unlock(&checkConnectionLock);
					}
				}
				else pthread_mutex_unlock(&connectedBoxLock);
#ifdef YUXING
				//MB Mayo 2011
				
			if (standByState!=1 || connectedBox != 2)
			{
                //MB Abril 2011 comprobar puerto 13
				
				showMessage(-1, 0, MSG_CON_ERR_9, MSG_WAIT, 5, 6);
				strcpy(command, "telnet");

				strcat(command, " ");
				strcat(command, config[configRR[configIndex]]);
				strcat(command, " 13 2> /root/CNF/telnet13");
				system(command);
				TRACE(DEBUG_CRITICAL, "command telnet->%s\n", command);
				sleep(5);
				//scanf("%s", &read);
				if ((fp = fopen("/root/CNF/telnet13", "r")) != NULL)
				{ 
					TRACE(DEBUG_CRITICAL, "ABRIENDO ARCHIVO TELNET\n");
					fgets(read, 100, fp);
					
					fclose(fp);
				}
				
				TRACE(DEBUG_CRITICAL, "Respuesta telnet %s\n",read);
				 pch = strstr (read,"Connection refused");  
				if (pch!=NULL)
				{
					//Puerto
					writeLog("errorftp#ERR-2321 Connection refused", 1, 0);  // tarea 26 //6.00 plat 301
					TRACE(DEBUG_CRITICAL, "Puerto\n");
					showMessage(-1, 0, MSG_CON_ERR_7, MSG_MACERROR_5, 5, 6);
					return 6;
				}
				pch = strstr (read,"No route to host");				
				if (pch!=NULL)
				{
					//Red
					writeLog("errorftp#ERR-2320 No route to host", 1, 0);  // tarea 26 //6.00 plat 301
					TRACE(DEBUG_CRITICAL, "Cable red\n");
					showMessage(-1, 0, MSG_CON_ERR_6, MSG_MACERROR_5, 5, 6);
					return 5;
				}
				pch = strstr (read,"Connection timed out");				
				if (pch!=NULL)
				{
					//Red
					writeLog("errorftp#ERR-2322 Firewall: Connection timed out", 1, 0);  // TAREA 26 6.00 //6.00 plat 301
					TRACE(DEBUG_CRITICAL, "Firewall\n");
					showMessage(-1, 0, MSG_CON_ERR_8, MSG_MACERROR_5, 5, 6);
					return 7;
				}
				pch = strstr (read,"Network is unreachable");				
				if (pch!=NULL)
				{
					//Red
					writeLog("errorftp#Network is unreachable", 1, 0);  // TAREA 26 6.00 //6.00 plat 301
					TRACE(DEBUG_CRITICAL, "Sin Red\n");
					showMessage(-1, 0, MSG_NO_CON, MSG_MACERROR_5, 5, 6);
					return 8;
				}
				 

			}
				
				
#endif

				//return 1;
				return 3;
			}
			TRACE(DEBUG_CRITICAL, "ftpConnect: Antes del FtpConnect tmpstr->%s\n", tmpStr);
			if ((hostFTP = gethostbyname(config[configRR[configIndex]])) == NULL) ret = 0;
			else ret = FtpConnect(tmpStr, &netBuf);
			cont_errores++;
			/*usleep(100000);*/
			/*usleep(50000);*/
			usleep(10);//6.00B
		}
		while (!ret);
		//5.98
		if (cont_errores>3)
		{
			free(config[0]);
			config[0] = (char*) malloc(sizeof(char)*(strlen(strUdpBack) + 1) );
			strncpy(config[0], strUdpBack, strlen(strUdpBack));
			config[0][strlen(strUdpBack)] = '\0';

		}
		TRACE(DEBUG_CRITICAL,"Ha funcionado el ftpConnect\n");
		
		return 0;
	}
	else
	{
	       TRACE(DEBUG_CRITICAL,"ftpConnect: else server->%s\n", server);
		ret = FtpConnect(server, &netBuf);
		TRACE(DEBUG_CRITICAL, "ftpConnect: Despues ftpConnect\n");
		pthread_mutex_lock(&connectedBoxLock);
		TRACE(DEBUG_CRITICAL, "ftpConnect: Despues Lock Semaforo\n");
		if ((!ret) && (checkConnection) && (connectedBox != 2) && (!dirEstatico))
		{
			connectedBox = 0;
			pthread_mutex_unlock(&connectedBoxLock);
			TRACE(DEBUG_CRITICAL,"No hay conexion 2\n");
			if (pthread_mutex_trylock(&checkConnectionLock)==0) {
				checkConnection = 0;
				pthread_mutex_unlock(&checkConnectionLock);
			}

#ifdef YUXING
			//MB Mayo 2011
				
			if (standByState!=1 || connectedBox != 2)
			{
			//MB Abril 2011 comprobar puerto 13
				showMessage(-1, 0, MSG_CON_ERR_9, MSG_WAIT,  5, 6);
				strcpy(command, "/bin/telnet");

				strcat(command, " ");
				strcat(command, server);
				strcat(command, " 13 2> /root/CNF/telnet13");
				system(command);
				sleep(5);
				//scanf("%s", &read);
				if ((fp = fopen("/root/CNF/telnet13", "r")) != NULL)
				{ 
					TRACE(DEBUG_CRITICAL, "ABRIENDO ARCHIVO TELNET\n");
					fgets(read, 100, fp);
					
					fclose(fp);
				}
				TRACE(DEBUG_CRITICAL, "Respuesta telnet %s\n",read);
				 pch = strstr (read,"Connection refused");  
				if (pch!=NULL)
				{
					//Puerto
					TRACE(DEBUG_CRITICAL, "Puerto\n");
					showMessage(-1, 0, MSG_CON_ERR_7, MSG_MACERROR_5, 5, 6);
					return 6;
				}
				pch = strstr (read,"No route to host");				
				if (pch!=NULL)
				{
					//Red
					TRACE(DEBUG_CRITICAL, "Cable red\n");
					showMessage(-1, 0, MSG_CON_ERR_6, MSG_MACERROR_5, 5, 6);
					return 5;
				}
				pch = strstr (read,"Connection timed out");				
				if (pch!=NULL)
				{
					//Red
					TRACE(DEBUG_CRITICAL, "Firewall\n");
					showMessage(-1, 0, MSG_CON_ERR_8, MSG_MACERROR_5, 5, 6);
					return 7;
				}
				pch = strstr (read,"Network is unreachable");				
				if (pch!=NULL)
				{
					//Red
					TRACE(DEBUG_CRITICAL, "Sin Red\n");
					showMessage(-1, 0, MSG_NO_CON, MSG_MACERROR_5, 5, 6);
					return 8;
				}
			}
#endif
		}
		else pthread_mutex_unlock(&connectedBoxLock);
		return ret;
		TRACE(DEBUG_CRITICAL, "ftpConnect: Saliendo\n");
	}
}

void ftpDisconnect()
{
	FtpQuit(netBuf);
}

int checkINIFile(char* file)
{
	FILE *cfgFile;
	int i, tokenFound = 0, lineCounter = 0;
	char lineBuffer[FILEBUFFSIZE];
	
	if ((cfgFile = fopen(file, "r"))!=NULL)
	{
	 	if (readLine(cfgFile, lineBuffer, &lineCounter, NULL)>0)
	 	{
	  		if (strstr(lineBuffer, CFGTAG)!=NULL)
	  		{
	   			while((readLine(cfgFile, lineBuffer, &lineCounter, NULL) > 0) && (!tokenFound))
	   			{
	   				i = 0;
	   				while ((i < TOKENS) && (!tokenFound))
						{
		 					if (strncmp(lineBuffer, tokens[i], strlen(tokens[i])) == 0) 
		 					{
		 						fclose(cfgFile);
		 						return 1;
		 					}
		 					i++;
		 				}
	   			}
	   			fclose(cfgFile);
				return 0;
	  		}
	  		fclose(cfgFile);
			return 0;
	  	}
		fclose(cfgFile);
		return 0;
	}
	else return 0;
}

/********************************************************/
/* Funcion para comprobar la version de descarga.	*/
/* Se descargará solo versiones posteriores a la actual */
/* Si puntoUSB=NULL => actualizacion remota 		*/
/*	Retorno 0 si no hay error.			*/
/* Si puntoUSB!=NULL => actualización local		*/
/*	Retorno 1 si no hay error.			*/
/* cec 14-02-2005					*/
/********************************************************/
int updateVersion(char* puntoUSB)
{
	if (puntoUSB == NULL) return 1;
	else return 0;
	
	//	if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_BINARY, netBuf))==1) error = 0;
	
	/*	 snprintf(localHiloFile, 64, "%sHiloIP", puntoMontaje);
	 if (checkFile(localHiloFile))
	 {
	  	if (copyFile(localHiloFile, "/usr/bin/HiloIP.new") == 0)
	  	{
	  		if (chmod("/usr/bin/HiloIP.new", S_IRUSR | S_IWUSR| S_IRGRP | S_IWGRP | S_IXUSR | S_IXGRP | S_IXOTH)==0)
	  		{
	  			if (rename("/usr/bin/HiloIP.new","/usr/bin/HiloIP")==0) isHilo=1;
	 		}
	 	}
	 }
	}
	else ret =  1;
	*/
}

void procFichini(char* ord)
{
	int error = 1;
	//int count = 0;
	//MB Marzo 2010
	struct tm pdh, connStartDownload;
	time_t intps;
	struct stat st;
	struct tm hora_tm;
	//MB Noviembre 2011
	 FILE *fp = NULL;
	 //Marzo 2013
	char modeFtpIni[2]="";
	//5.99G
	char modeRepro[4]="";
	char backOrd[128];
	char backFile[128];
	snprintf(modeRepro, 4, config[73]);
	fp = fopen(MODEFTP, "r");
	if(fp != NULL){
	  fscanf(fp, "MODE=%s\n", modeFtpIni);
    }
	fclose(fp);
	TRACE(DEBUG_CRITICAL, "El modo FTP es %s\n", modeFtpIni); 
	TRACE(DEBUG_CRITICAL, "El modo REPRO es %s\n", modeRepro); 

	//MB Enero 2009 borramos My.ini.new
	if (stat(CFGFILETMP, &st)!=-1)
	{
		remove(CFGFILETMP);
	}

	// Plat 658 6.00
	time(&intps);
	localtime_r(&intps, &hora_tm);

	sprintf(backFile, "%s/bk_%s_%02d%02d%d%02d%02d%02d.ini", BACKDIR, config[4],hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec);
	TRACE(DEBUG_CRITICAL,"COPIAMOS2 %s\n", backFile);
	cpFile(CFGFILE, backFile);
	
	if (checkConnLog()) showMessage(-1, 0, MSG_DESC_INI, MSG_WAIT,  5, 6);
	
	if ((connError=ftpConnect(NULL))) {
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		//connError = 3;
		//if (checkConnLog()) showMessage(-1, 0, MSG_DESC_INI, MSG_ERROR);
		pthread_exit(0);
	}

	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);
	CaesarDecrypt(tmpStrA, 1);

	//MB Marzo 2010
	intps = time(NULL);
	localtime_r(&intps, &pdh);
	connStartDownload.tm_isdst = pdh.tm_isdst;
	connStartDownload.tm_mday = pdh.tm_mday;
	connStartDownload.tm_mon = pdh.tm_mon;
	connStartDownload.tm_year = pdh.tm_year;
	connStartDownload.tm_min = pdh.tm_min;
	connStartDownload.tm_sec= pdh.tm_sec;
	connStartDownload.tm_hour = pdh.tm_hour;

	
	pthread_mutex_lock(&iniFileAccessLock);
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
	 	fixPath(config[configRR[configIndex]+7], tmpPath);
	 	pthread_mutex_unlock(&iniFileAccessLock);

	 	if (FtpChdir(tmpPath, netBuf))
	 	{
	  		pthread_mutex_lock(&iniFileAccessLock);
	  		snprintf(tmpStrB, 128, "%s.INI", config[4]);	  
	  		snprintf(tmpStrA, 128, "%s.new", CFGFILE);
	  		pthread_mutex_unlock(&iniFileAccessLock);
	 
			if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
	  		{
			    TRACE(DEBUG_CRITICAL, "Descargando INI 1\n");
				ftpMode(); //MB Noviembre 2011 Modo ftp
	   			if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
				{
					//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
						bandwidth = size/timeDownload;
					error = 0;
				}
	  		}
	  		else 
	  		{
	   			pthread_mutex_lock(&iniFileAccessLock);
	   			snprintf(tmpStrB, 128, "%s.ini", config[4]);	  
	   			pthread_mutex_unlock(&iniFileAccessLock);
	   			if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))				  
	   			{
				        TRACE(DEBUG_CRITICAL, "Descargando INI 2\n");
						ftpMode(); //MB Noviembre 2011 Modo ftp
						if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
						{
							//MB Marzo 2010
							intps= time(NULL);
							localtime_r(&intps, &pdh);
                            
                            
							timeDownload = (int) difftime(intps, mktime(&connStartDownload));
							if (timeDownload == 0)
								bandwidth = 0;
							else
								bandwidth = size/timeDownload;

							error = 0;
						}
	   			}
	  		}
	  	}
		ftpDisconnect();//Marzo 2013
	}
	//Marzo 2013 para probar por otro modo de conexion ftp
	if (error == 1)
	{
		if ((connError=ftpConnect(NULL))) {
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		//connError = 3;
		//if (checkConnLog()) showMessage(-1, 0, MSG_DESC_INI, MSG_ERROR);
		pthread_exit(0);
		}
		if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
		{
	 		fixPath(config[configRR[configIndex]+7], tmpPath);
	 		pthread_mutex_unlock(&iniFileAccessLock);

	 		if (FtpChdir(tmpPath, netBuf))
	 		{
	  			pthread_mutex_lock(&iniFileAccessLock);
	  			snprintf(tmpStrB, 128, "%s.INI", config[4]);	  
	  			snprintf(tmpStrA, 128, "%s.new", CFGFILE);
	  			pthread_mutex_unlock(&iniFileAccessLock);
		 
				if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
	  			{
					TRACE(DEBUG_CRITICAL, "Descargando INI 1\n");
					//ftpMode(); //MB Noviembre 2011 Modo ftp
	   				//MB Noviembre 2011
					TRACE(DEBUG_CRITICAL, "El modo FTP segundo intento\n"); 
					if (strcmp(modeFtpIni,"A")==0)
					{
						TRACE(DEBUG_CRITICAL, "El modo es PASIVO\n");
						FtpOptions(1, 1, netBuf);
					}
					if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
					{
						//MB Marzo 2010
						intps= time(NULL);
						localtime_r(&intps, &pdh);
						timeDownload = (int) difftime(intps, mktime(&connStartDownload));
						if (timeDownload == 0)
							bandwidth = 0;
						else
							bandwidth = size/timeDownload;
						error = 0;
					}
	  			}
	  			else 
	  			{
	   				pthread_mutex_lock(&iniFileAccessLock);
	   				snprintf(tmpStrB, 128, "%s.ini", config[4]);	  
	   				pthread_mutex_unlock(&iniFileAccessLock);
	   				if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))				  
	   				{
							TRACE(DEBUG_CRITICAL, "El modo FTP segundo intento\n"); 
							TRACE(DEBUG_CRITICAL, "Descargando INI 2\n");
							//ftpMode(); //MB Noviembre 2011 Modo ftp
							//MB Noviembre 2011
							if (strcmp(modeFtpIni,"A")==0)
							{
								TRACE(DEBUG_CRITICAL, "El modo es PASIVO\n");
								FtpOptions(1, 1, netBuf);
							}
							if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
							{
								//MB Marzo 2010
								intps= time(NULL);
								localtime_r(&intps, &pdh);
	                            
	                            
								timeDownload = (int) difftime(intps, mktime(&connStartDownload));
								if (timeDownload == 0)
									bandwidth = 0;
								else
									bandwidth = size/timeDownload;

								error = 0;
							}
	   				}
	  			}
			}
		}
		ftpDisconnect();
	}
	else pthread_mutex_unlock(&iniFileAccessLock);
	
	/*ftpDisconnect();*/

	if (checkConnLog())
	{
	 	if (!error) showMessage(-1, 0, MSG_DESC_INI, MSG_OK,  5, 6);
	 	else showMessage(-1, 0, MSG_DESC_INI, MSG_ERROR,  5, 6);
	}
	
	TRACE(DEBUG_CRITICAL,"error: %i\n",error);
	
	if (!error)
	{
	 	if (checkFile(tmpStrA)==1)
	 	{
	 		if (checkINIFile(tmpStrA)) {
	  			pthread_mutex_lock(&iniFileAccessLock);
	  			if (rename(tmpStrA, CFGFILE)==0)
	  			{
				    fflush(NULL);
	   				clearConfigParser();
					//MB Enero 2011
					iniUpdate = 1;
	   				parseConfigFile();
					iniUpdate = 0;
	   				sendFichIni(NULL, config[4], ord, bandwidth);
	   				TRACE(DEBUG_CRITICAL,"Trama UDP enviada\n");
					writeLogConexion("FICHINI procesado",1);

					//MB Abril 2010
					if(debugOn)
					{
					strcpy(msgDebug,"FICHINI procesado");
					sendDebug(NULL, config[4],msgDebug);
					}

			
					pthread_mutex_lock(&changeIniLock);
	   				changeIni = 1;
	   				pthread_mutex_unlock(&changeIniLock);
					

					//5.99G
					TRACE(DEBUG_CRITICAL, "El modo REPRO old es %s\n", modeRepro); 
					TRACE(DEBUG_CRITICAL, "El modo REPRO new es %s\n", config[73]); 
					if(strcmp(modeRepro,config[73])!=0)
					{
						//pthread_mutex_lock(&endStopMusicLock);

						//pthread_mutex_lock(&stopMusicLock);	
	
						//if (pubPlaying)
						//{
						//			while(pubPlaying)
						//			{
						//				usleep(1);
						//			}

						//}
						//		
						//changeChannelFlag = 1;    
						//lanzarBusqueda = 1;//6.00E

						//6.00E
						if (standByState == 1) // esta en standby 
						{
							pthread_mutex_unlock(&standByLock);

							/*pthread_mutex_lock(&changeChnFileLock);
							changeChnFile = 1;
							pthread_mutex_unlock(&changeChnFileLock);*/
							lanzarBusqueda = 1;
							changeChannelFlag = 1;
						}
						else // no esta en standby
						{
							pthread_mutex_unlock(&standByLock);

							pthread_mutex_lock(&boxBlockedLock);
							if (!boxBlocked)
							{
								pthread_mutex_unlock(&boxBlockedLock);

								snprintf(line1, 128, "%%c%s - %s - %s", "", "", "");

								pthread_mutex_lock(&endStopMusicLock);


								pthread_mutex_lock(&stopMusicLock);

								//Nuevo	para evitar el error cuando descarga la base musical			
								if (pubPlaying)
								{
									while (pubPlaying)
									{
										usleep(10);
									}

								}
								lanzarBusqueda = 1;
								changeChannelFlag = 1;

								

								pthread_mutex_unlock(&stopMusicLock);

								//6.00
								TRACE(DEBUG_CRITICAL, "LANZAMOS HORARIOSSSSSSSSSS  NEWWWWWWW\n");
								first = 1;
								endStopMusic = 0;
								pthread_mutex_unlock(&endStopMusicLock);

								pthread_mutex_lock(&volumeLock);
								setRefVol();
								pthread_mutex_unlock(&volumeLock);


								pthread_mutex_lock(&stopMusicLock);
								stopMusic = 0;
								pthread_mutex_unlock(&stopMusicLock);
							}
							pthread_mutex_unlock(&boxBlockedLock);
						}
					}
					//Marzo 2013
					writeLogConexion("Procesando GETINI", 1);
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando GETINI");
						sendDebug(NULL, config[4],msgDebug);
					}
					procGetIni(ord);
					deleteOrd = 0;
					Semaforolog(ORDENESLOG,"Proceso GETINI\n");

	  			}
	  			else 
				{
					pthread_mutex_unlock(&iniFileAccessLock);
					//5.99X plat 683 insertamos orden back
					deleteOrd = 0;
					snprintf(backOrd, 128, "%s#%s", serverOrderList[0].order, serverOrderList[0].keyCode);
					insertOrd(backOrd);
					if (stat(tmpStrA, &st)!=-1)
						remove(tmpStrA);
					//TRACE(DEBUG_CRITICAL,"INI1 no procesada borramos .new/////\n");
					sendFichIniError(NULL, config[4], ord);//6.00 plat 338
					writeLogConexion("FICHINI no procesado", 1);
					//MB Abril 2010
					if(debugOn)
					{
					strcpy(msgDebug,"FICHINI no procesado");
					sendDebug(NULL, config[4],msgDebug);
					}
				}
	  		}
	  		//else if (checkConnLog()) showMessage(-1, 0, MSG_DESC_INI, MSG_INI_ERR);
			//MB Enero 2010 borramos My.ini.new
			else if (checkConnLog()) 
			{
				showMessage(-1, 0, MSG_DESC_INI, MSG_INI_ERR,  5, 6);
				//5.99X plat 683 insertamos orden back
					deleteOrd = 0;
					snprintf(backOrd, 128, "%s#%s", serverOrderList[0].order, serverOrderList[0].keyCode);
					insertOrd(backOrd);
				if (stat(tmpStrA, &st)!=-1)
					remove(tmpStrA);
				//TRACE(DEBUG_CRITICAL,"INI2 no procesada borramos .new/////\n");
				sendFichIniError(NULL, config[4], ord);//6.00 plat 338
				writeLogConexion("FICHINI no procesado", 1);
				//MB Abril 2010
				if(debugOn)
				{
				strcpy(msgDebug,"FICHINI no procesado");
				sendDebug(NULL, config[4],msgDebug);
				}
			}
	 	}
	}
	else
	{
		//5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		snprintf(backOrd, 128, "%s#%s", serverOrderList[0].order, serverOrderList[0].keyCode);
		insertOrd(backOrd);
		//MB Enero 2010 borramos My.ini.new
		if (stat(tmpStrA, &st)!=-1)
			remove(tmpStrA);
		sendFichIniError(NULL, config[4], ord);//6.00 plat 338
		writeLogConexion("FICHINI no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
		strcpy(msgDebug,"FICHINI no procesado");
		sendDebug(NULL, config[4],msgDebug);
		}
	}
	TRACE(DEBUG_CRITICAL,"Salgo salgo\n");
}

int procFichiniReg(char* ord, char *ftpServer, char *udpServer, char *nSerie)
{
	int error = 1;

	//MB Marzo 2010
	struct tm connStartDownload, pdh;
	time_t intps;
   
	char backOrd[128];
	//MB Noviembre 2011
	 FILE *fp = NULL;
	 //Marzo 2013
	char modeFtpIniR[2]="";
	fp = fopen(MODEFTP, "r");
	if(fp != NULL){
	  fscanf(fp, "MODE=%s\n", modeFtpIniR);
    }
	fclose(fp);
	TRACE(DEBUG_CRITICAL, "El modo FTP es %s\n", modeFtpIniR); 

	TRACE(DEBUG_CRITICAL, "Comienzo de la funcion procFichiniReg\n");
	if (ftpConnect(ftpServer))
	{
		//MB Marzo 2010
		intps = time(NULL);
		localtime_r(&intps, &pdh);
		connStartDownload.tm_isdst = pdh.tm_isdst;
		connStartDownload.tm_mday = pdh.tm_mday;
		connStartDownload.tm_mon = pdh.tm_mon;
		connStartDownload.tm_year = pdh.tm_year;
		connStartDownload.tm_min = pdh.tm_min;
		connStartDownload.tm_sec= pdh.tm_sec;
		connStartDownload.tm_hour = pdh.tm_hour;
        
      
		strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
		CaesarDecrypt(tmpStrA, 1);

		//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
		if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
		{
		 	fixPath(config[13], tmpPath);
		 	if (FtpChdir(tmpPath, netBuf))
		 	{
		  		snprintf(tmpStrB, 128, "%s.INI", nSerie); 
		  		snprintf(tmpStrA, 128, "%s.new", CFGFILE);

				if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
		  		{
					//MB Noviembre 2011
					/*if (strcmp(modeFtp,"P")==0)
					{
						FtpOptions(1, 1, netBuf);
					}*/
					ftpMode();
		   			if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
					{
						//MB Marzo 2010
						intps= time(NULL);
						localtime_r(&intps, &pdh);
                      
						timeDownload = (int) difftime(intps, mktime(&connStartDownload));
						if (timeDownload == 0)
							bandwidth = 0;
						else
					  		bandwidth = size/timeDownload;

						error = 0;
					}
		  		}
		  		else 
		  		{
		   			snprintf(tmpStrB, 128, "%s.ini", nSerie);
	   
					if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
		   			{
							//MB Noviembre 2011
							/*if (strcmp(modeFtp,"P")==0)
							{
								FtpOptions(1, 1, netBuf);
							}*/
						ftpMode();
							if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
							{
								//MB Marzo 2010
								intps= time(NULL);
								localtime_r(&intps, &pdh);
                                
                               
								timeDownload = (int) difftime(intps, mktime(&connStartDownload));
								if (timeDownload == 0)
									bandwidth = 0;
								else
					  				bandwidth = size/timeDownload;
								error = 0;
							}
		   			}
		  		}
		 	}
		}

		ftpDisconnect();
	}

	//Marzo 2013 para probar la descarga de ini en pasivo y activo en caso que no funcione
	if (error == 1)
	{
		if (ftpConnect(ftpServer))
		{
		//MB Marzo 2010
		intps = time(NULL);
		localtime_r(&intps, &pdh);
		connStartDownload.tm_isdst = pdh.tm_isdst;
		connStartDownload.tm_mday = pdh.tm_mday;
		connStartDownload.tm_mon = pdh.tm_mon;
		connStartDownload.tm_year = pdh.tm_year;
		connStartDownload.tm_min = pdh.tm_min;
		connStartDownload.tm_sec= pdh.tm_sec;
		connStartDownload.tm_hour = pdh.tm_hour;
        
      
		strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
		CaesarDecrypt(tmpStrA, 1);

		//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
		if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
		{
		 	fixPath(config[13], tmpPath);
		 	if (FtpChdir(tmpPath, netBuf))
		 	{
		  		snprintf(tmpStrB, 128, "%s.INI", nSerie); 
		  		snprintf(tmpStrA, 128, "%s.new", CFGFILE);

				if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
		  		{
					//MB Noviembre 2011
					TRACE(DEBUG_CRITICAL, "El modo FTP segundo intento\n"); 
					if (strcmp(modeFtpIniR,"A")==0)
					{	
						TRACE(DEBUG_CRITICAL, "El modo es PASIVO\n"); 
						FtpOptions(1, 1, netBuf);
					}
					
		   			if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
					{
						//MB Marzo 2010
						intps= time(NULL);
						localtime_r(&intps, &pdh);
                      
						timeDownload = (int) difftime(intps, mktime(&connStartDownload));
						if (timeDownload == 0)
							bandwidth = 0;
						else
					  		bandwidth = size/timeDownload;

						error = 0;
					}
		  		}
		  		else 
		  		{
		   			snprintf(tmpStrB, 128, "%s.ini", nSerie);
	   
					if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
		   			{
							//MB Noviembre 2011
							TRACE(DEBUG_CRITICAL, "El modo FTP segundo intento\n");
							if (strcmp(modeFtpIniR,"A")==0)
							{
								TRACE(DEBUG_CRITICAL, "El modo es PASIVO\n");
								FtpOptions(1, 1, netBuf);
							}
						
							if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
							{
								//MB Marzo 2010
								intps= time(NULL);
								localtime_r(&intps, &pdh);
                                
                               
								timeDownload = (int) difftime(intps, mktime(&connStartDownload));
								if (timeDownload == 0)
									bandwidth = 0;
								else
					  				bandwidth = size/timeDownload;
								error = 0;
							}
		   			}
		  		}
		 	}
		}

		ftpDisconnect();
	}

	}

	if (!error)
	{
	 	if (checkFile(tmpStrA)==1)
	 	{
	 		TRACE(DEBUG_CRITICAL,"Antes del cambio\n");
  			if (rename(tmpStrA, CFGFILE)==0)
  			{
			        
   				clearConfigParser();
				//MB Enero 2011
				iniUpdate = 1;
   				parseConfigFile();
				iniUpdate = 0;
				//pthread_mutex_lock(&iniFileAccessLock);
   				sendFichIni(udpServer, nSerie, ord, bandwidth);
				TRACE(DEBUG_CRITICAL,"udp server: %s, %s, %s\n", udpServer, nSerie, ord);
				writeLogConexion("FICHINI procesado", 1);
				//MB Abril 2010
				if(debugOn)
				{
			    strcpy(msgDebug,"FICHINI procesado");
				sendDebug(NULL, config[4],msgDebug);
				}

   				pthread_mutex_lock(&changeIniLock);
   				changeIni = 1;
   				pthread_mutex_unlock(&changeIniLock);

				
				//Marzo 2013
				writeLogConexion("Procesando GETINI", 1);
				//MB Abril 2010
				if(debugOn)
				{
					strcpy(msgDebug,"Procesando GETINI");
					sendDebug(NULL, config[4],msgDebug);
				}
				procGetIni(ord);
				deleteOrd = 0;
				Semaforolog(ORDENESLOG,"Proceso GETINI\n");

   			}
	  	}
	}

	else
	{
		///5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		snprintf(backOrd, 128, "%s#%s", serverOrderList[0].order, serverOrderList[0].keyCode);
		insertOrd(backOrd);
		writeLogConexion("FICHINI no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
		strcpy(msgDebug,"FICHINI no procesado");
		sendDebug(NULL, config[4],msgDebug);
		}
	}

	return error;
}

void procRegenprog(char* ord, char* auxSoft, char *auxChat, char *auxPppd)
{
	int error = 1;
	int errorChat = 1;
	int errorSchat = 1;
	int errorPppd = 1;
	int i;
	int sizeC = 0;
	//MB Marzo 2010
	struct tm pdh, connStartDownload;
	time_t intps;
	char backOrd[128];
	char *rutaHilo = "HILOIP";
	char *rutaChat= "CHAT";
	char *rutaPppd = "PPPD";
	//char *rutasChat= "SCHAT";
   

	
	if (checkConnLog()) showMessage(-1, 0, MSG_DESC_SW, MSG_WAIT,  5, 6);
	if ((connError=ftpConnect(NULL))) {
		if (registrando) return;
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		/*connError = 3;
		if (checkConnLog()) showMessage(-1, 0, MSG_DESC_SW, MSG_ERROR);*///MB Abril 2011
		pthread_exit(0);
	}

	//MB Marzo 2010
	intps = time(NULL);
	localtime_r(&intps, &pdh);
	connStartDownload.tm_isdst = pdh.tm_isdst;
	connStartDownload.tm_mday = pdh.tm_mday;
	connStartDownload.tm_mon = pdh.tm_mon;
	connStartDownload.tm_year = pdh.tm_year;
	connStartDownload.tm_min = pdh.tm_min;
	connStartDownload.tm_sec= pdh.tm_sec;
	connStartDownload.tm_hour = pdh.tm_hour;
    
  
	
	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);

	CaesarDecrypt(tmpStrA, 1);
	pthread_mutex_lock(&iniFileAccessLock);
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
		fixPath(config[configRR[configIndex]+8], tmpPath);//MB Mayo 2011 la ruta estaba fija
		pthread_mutex_unlock(&iniFileAccessLock);

		//strncpy(tmpPath, "./HMSIP2/sw/", 12);
		if (FtpChdir(tmpPath, netBuf))
		{


#ifdef HYBROAD
			snprintf(tmpStrB, 128, "HiloIPHY");
			snprintf(tmpStrA, 128, "/root/BIN/HiloIP.new");
#endif


			if (FtpSize(tmpStrB, &size, FTPLIB_BINARY, netBuf))
			{
				ftpMode(); //MB Noviembre 2011 Modo ftp
				if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_BINARY, netBuf))==1)
				{
					//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
                    
                  
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;

					error = 0;
					//MB Marzo 2010
					sendDownload(config[4], tmpStrB, bandwidth);
				}

				//else error = updateVersion(NULL);
			}


#ifdef HYBROAD
                        snprintf(tmpStrB, 128, "chatHY");
                        snprintf(tmpStrA, 128, "/root/BIN/chat.new");
#endif


			
            
            
			intps = time(NULL);
			localtime_r(&intps, &pdh);
			connStartDownload.tm_isdst = pdh.tm_isdst;
			connStartDownload.tm_mday = pdh.tm_mday;
			connStartDownload.tm_mon = pdh.tm_mon;
			connStartDownload.tm_year = pdh.tm_year;
			connStartDownload.tm_min = pdh.tm_min;
			connStartDownload.tm_sec= pdh.tm_sec;
			connStartDownload.tm_hour = pdh.tm_hour;

			if (FtpSize(tmpStrB, &size, FTPLIB_BINARY, netBuf))
                        {
                                //FtpGet(tmpStrA, tmpStrB, FTPLIB_BINARY, netBuf);
                                //else error = updateVersion(NULL);
							sizeC = size;
							//MB Marzo 2010
							ftpMode(); //MB Noviembre 2011 Modo ftp
							if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_BINARY, netBuf))==1)
							{
								//MB Marzo 2010
								intps= time(NULL);
								localtime_r(&intps, &pdh);
                                
                              
								timeDownload = (int) difftime(intps, mktime(&connStartDownload));
								if (timeDownload == 0)
									bandwidth = 0;
								else
					  				bandwidth = size/timeDownload;

								errorChat = 0;
								//MB Marzo 2010
								 sendDownload(config[4], tmpStrB, bandwidth);
							}
                        }

			//Abril 2013
			#ifdef HYBROAD
                        snprintf(tmpStrB, 128, "schatHY");
                        snprintf(tmpStrA, 128, "/root/BIN/schat.new");
#endif


			
            
            
			intps = time(NULL);
			localtime_r(&intps, &pdh);
			connStartDownload.tm_isdst = pdh.tm_isdst;
			connStartDownload.tm_mday = pdh.tm_mday;
			connStartDownload.tm_mon = pdh.tm_mon;
			connStartDownload.tm_year = pdh.tm_year;
			connStartDownload.tm_min = pdh.tm_min;
			connStartDownload.tm_sec= pdh.tm_sec;
			connStartDownload.tm_hour = pdh.tm_hour;

			if (FtpSize(tmpStrB, &size, FTPLIB_BINARY, netBuf))
                        {
                                //FtpGet(tmpStrA, tmpStrB, FTPLIB_BINARY, netBuf);
                                //else error = updateVersion(NULL);
							sizeC = size;
							//MB Marzo 2010
							ftpMode(); //MB Noviembre 2011 Modo ftp
							if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_BINARY, netBuf))==1)
							{
								//MB Marzo 2010
								intps= time(NULL);
								localtime_r(&intps, &pdh);
                                
                              
								timeDownload = (int) difftime(intps, mktime(&connStartDownload));
								if (timeDownload == 0)
									bandwidth = 0;
								else
					  				bandwidth = size/timeDownload;

								errorSchat = 0;
								//MB Marzo 2010
								 sendDownload(config[4], tmpStrB, bandwidth);
							}
                        }


#ifdef HYBROAD
                        snprintf(tmpStrB, 128, "pppdHY");
                        snprintf(tmpStrA, 128, "/root/BIN/pppd.new");
#endif


		
            
           

			intps = time(NULL);
			localtime_r(&intps, &pdh);
			connStartDownload.tm_isdst = pdh.tm_isdst;
			connStartDownload.tm_mday = pdh.tm_mday;
			connStartDownload.tm_mon = pdh.tm_mon;
			connStartDownload.tm_year = pdh.tm_year;
			connStartDownload.tm_min = pdh.tm_min;
			connStartDownload.tm_sec= pdh.tm_sec;
			connStartDownload.tm_hour = pdh.tm_hour;

			if (FtpSize(tmpStrB, &size, FTPLIB_BINARY, netBuf))
            {
                                //FtpGet(tmpStrA, tmpStrB, FTPLIB_BINARY, netBuf);
                                //else error = updateVersion(NULL);
				//MB Marzo 2010
				ftpMode(); //MB Noviembre 2011 Modo ftp
				if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_BINARY, netBuf))==1)
				{
					//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
                    
               
                  
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;

					errorPppd = 0;
					//MB Marzo 2010
					sendDownload(config[4], tmpStrB, bandwidth);
				}
			}


		}
	}
	else pthread_mutex_unlock(&iniFileAccessLock);

	ftpDisconnect();



#ifdef YUXING
	//MB Marzo 2010
	if(!errorChat)
	{
		//sendDownloadChat(NULL,config[4]);//MB Marzo 2010.
		TRACE(DEBUG_CRITICAL, "sizeC !!!!!!! %d\n", sizeC);
        if (chmod("/root/BIN/chat.new", S_IRUSR | S_IWUSR| S_IRGRP | S_IWGRP | S_IXUSR | S_IXGRP | S_IXOTH)==0)
		{
			FILE *fpChat;
			char commandChat[64];
			char vmd5Chat[33];
			//MB Junio 2010 para controlar que no hay MD5
			if (strlen(auxChat) > 0)
			{
				//MB Marzo 2010 para comprobar MD5 del archivo
				strcpy(commandChat, "md5sum");
				strcat(commandChat, " /root/BIN/chat.new > /root/CNF/md5Chat");
				system(commandChat);
				
				if ((fpChat = fopen("/root/CNF/md5Chat", "r")) != NULL)
				{ 
					fgets(vmd5Chat, 33, fpChat);
					
					fclose(fpChat);
				}
				TRACE(DEBUG_CRITICAL, "MD5 VALE chat1 !!!!!!!!!!!!!!!!!!!! %s\n", vmd5Chat);
				TRACE(DEBUG_CRITICAL, "MD5 VALE chat2 !!!!!!!!!!!!!!!!!!!! %s\n", auxChat);
				i=strcmp(vmd5Chat, auxChat);
				TRACE(DEBUG_CRITICAL, "strcmp VALE chat !!!!!!!!!!!!!!!!!!!! %d\n",i);

				if(strcmp(vmd5Chat, auxChat)==0)
				{
				TRACE(DEBUG_CRITICAL, "MD5 iguales\n");


				  rename("/root/BIN/chat.new","/root/BIN/chat");
				}
				else
				{
					remove ("/root/BIN/chat.new");
					sendSoftwareError(config[4], ord, rutaChat);
				}
			}
			else
			{
				rename("/root/BIN/chat.new","/root/BIN/chat");
				
			}
		}
	}

	//Abril 2013

	if(!errorSchat)
	{
		//sendDownloadChat(NULL,config[4]);//MB Marzo 2010.
		TRACE(DEBUG_CRITICAL, "sizeC !!!!!!! %d\n", sizeC);
        if (chmod("/root/BIN/schat.new", S_IRUSR | S_IWUSR| S_IRGRP | S_IWGRP | S_IXUSR | S_IXGRP | S_IXOTH)==0)
		{
			/*FILE *fpSchat;
			char commandSchat[64];
			char vmd5Schat[33];*/
			//MB Junio 2010 para controlar que no hay MD5
			//if (strlen(auxSchat) > 0)
			//{
			////MB Marzo 2010 para comprobar MD5 del archivo
			//strcpy(commandSchat, "md5sum");
			//strcat(commandSchat, " /root/BIN/schat.new > /root/CNF/md5Schat");
			//system(commandSchat);
			//
			//if ((fpChat = fopen("/root/CNF/md5Schat", "r")) != NULL)
			//{ 
			//	fgets(vmd5Schat, 33, fpSchat);
			//	
			//	fclose(fpSchat);
			//}
			//TRACE(DEBUG_CRITICAL, "MD5 VALE schat1 !!!!!!!!!!!!!!!!!!!! %s\n", vmd5Schat);
			//TRACE(DEBUG_CRITICAL, "MD5 VALE schat2 !!!!!!!!!!!!!!!!!!!! %s\n", auxSchat);
			//i=strcmp(vmd5Schat, auxSchat);
			//TRACE(DEBUG_CRITICAL, "strcmp VALE schat !!!!!!!!!!!!!!!!!!!! %d\n",i);

			//if(strcmp(vmd5Schat, auxSchat)==0)
			//{
			//TRACE(DEBUG_CRITICAL, "MD5 iguales\n");


   //           rename("/root/BIN/schat.new","/root/BIN/schat");
			//}
			//else remove ("/root/BIN/schat.new");
			//}
			//else
			{
				rename("/root/BIN/schat.new","/root/BIN/schat");
				//sendSoftwareError(config[4], ord, rutaSChat);
			}
		}
	}

	//MB Marzo 2010
	if(!errorPppd)
	{
        if (chmod("/root/BIN/pppd.new", S_IRUSR | S_IWUSR| S_IRGRP | S_IWGRP | S_IXUSR | S_IXGRP | S_IXOTH)==0)
		{
			FILE *fpPppd;
			char commandPppd[64];
			char vmd5Pppd[33];
			if (strlen(auxPppd) > 0)
			{
				//MB Marzo 2010 para comprobar MD5 del archivo
				strcpy(commandPppd, "md5sum");
				strcat(commandPppd, " /root/BIN/pppd.new > /root/CNF/md5Pppd");
				system(commandPppd);
				
				if ((fpPppd = fopen("/root/CNF/md5Pppd", "r")) != NULL)
				{ 
					fgets(vmd5Pppd, 33, fpPppd);
					
					fclose(fpPppd);
				}
				TRACE(DEBUG_CRITICAL, "MD5 VALE pppd !!!!!!!!!!!!!!!!!!!! %s\n", vmd5Pppd);
				TRACE(DEBUG_CRITICAL, "MD5 VALE pppd !!!!!!!!!!!!!!!!!!!! %s\n", auxPppd);
				i=strcmp(vmd5Pppd, auxPppd);
				TRACE(DEBUG_CRITICAL, "strcmp VALE pppd !!!!!!!!!!!!!!!!!!!! %d\n",i);

				if(strcmp(vmd5Pppd, auxPppd)==0)
				{
				TRACE(DEBUG_CRITICAL, "MD5 iguales\n");
				  rename("/root/BIN/pppd.new","/root/BIN/pppd");
				}
				else
				{
					remove ("/root/BIN/pppd.new");
					sendSoftwareError(config[4], ord, rutaPppd);
				}
			}
			else 
			{
				rename("/root/BIN/pppd.new","/root/BIN/pppd");
				
			}
		}
	}

#endif



	if (checkConnLog())
	{
		if (!error) showMessage(-1, 0, MSG_DESC_SW, MSG_OK,  5, 6);
		else showMessage(-1, 0, MSG_DESC_SW, MSG_ERROR, 5, 6);
	}

	if (!error)
	{


#ifdef YUXING
	  if (chmod("/root/BIN/HiloIP.new", S_IRUSR | S_IWUSR| S_IRGRP | S_IWGRP | S_IXUSR | S_IXGRP | S_IXOTH)==0)
	  {
	      /*if (rename("/root/BIN/HiloIP.new","/root/bin/HiloIP")==0)
		{
		  pthread_mutex_lock(&iniFileAccessLock);
		  sendSoftware(config[4], ord);
		  sendDesconex(NULL, config[4]);
		  
		  sync();
		  deleteOrdFile();
		  clearExit();
		}
	      else remove ("/root/bin/HiloIP.new");*/
			FILE *fp;
			char command[64];
			char read[6];
			//int i;
			char vmd5[33];
			if (strlen(auxSoft)>0)
			{
			//MB Marzo 2010 para comprobar MD5 del archivo
			strcpy(command, "md5sum");
			strcat(command, " /root/BIN/HiloIP.new > /root/CNF/md5");
			system(command);
			
			if ((fp = fopen("/root/CNF/md5", "r")) != NULL)
			{
				fgets(vmd5, 33, fp);
				
				fclose(fp);
			}
			TRACE(DEBUG_CRITICAL, "MD5 VALE !!!!!!!!!!!!!!!!!!!! %s\n", vmd5);
			TRACE(DEBUG_CRITICAL, "MD5 VALE !!!!!!!!!!!!!!!!!!!! %s\n", auxSoft);
			i=strcmp(vmd5, auxSoft);
			TRACE(DEBUG_CRITICAL, "strcmp VALE !!!!!!!!!!!!!!!!!!!! %d\n",i);

			if(strcmp(vmd5, auxSoft)==0)
			{
			TRACE(DEBUG_CRITICAL, "MD5 iguales\n");


			strcpy(command, "/root/BIN/HiloIP.new");
			strcat(command, " -v");
			fp = popen(command, "r");
			fgets(read, 6, fp);
			pclose(fp);
			TRACE(DEBUG_CRITICAL, "ACTUALIZACION DE FTP READ VALE !!!!!!!!!!!!!!!!!!!! %s\n",read);
			TRACE(DEBUG_CRITICAL, "VERSION VALE !!!!!!!!!!!!!!!!!!!! %s\n",version);
			i=strcmp(read, version);
			TRACE(DEBUG_CRITICAL, "strcmp VALE !!!!!!!!!!!!!!!!!!!! %d\n",i);
			TRACE(DEBUG_CRITICAL, "strncmp VALE !!!!!!!!!!!!!!!!!!!! %d\n", strncmp(read, "v", 1));
			TRACE(DEBUG_CRITICAL, "strlen VALE !!!!!!!!!!!!!!!!!!!! %d\n", strlen(read));
			//if(strcmp(read, "")!=0)
			//if(strcmp(read, version)==0)
			if(strcmp(read, version)==0 || (strlen(read)==5 && strncmp(read, "v", 1)==0))
			{ 
				TRACE(DEBUG_CRITICAL, "SFW DE FTP CORRECTO PARA YUXING !!!!!!!!!!!!!!!!!!!!\n");
				if (rename("/root/BIN/HiloIP.new","/root/BIN/HiloIP")==0)
				{
					 pthread_mutex_lock(&iniFileAccessLock);
					 sendSoftware(config[4], ord);
					 sendDesconex(NULL, config[4]);
		  
					 sync();
					 deleteOrdFile();
						
					//5.99C PARA IDIOMAS
					 				
					if ((fp = fopen(BOOTLANGFILE, "w"))!=NULL)
					{
						fsync(fileno(fp));
						fclose(fp);
					}

					 clearExit();
				}

				else
				{
					remove ("/root/BIN/HiloIP.new");
					sendError(config[4], "ACTSW", rutaHilo); //6.00D
					//5.99X plat 683
					deleteOrd = 0;
					snprintf(backOrd, 128, "%s#%s#%s#%s#%s", serverOrderList[13].order, serverOrderList[13].keyCode,auxSoft,auxChat,auxPppd);
					insertOrd(backOrd);
				}
			}
			else
			{
				remove ("/root/BIN/HiloIP.new");
				sendError(config[4], "ACTSW", rutaHilo); //6.00D
				//5.99X plat 683
				deleteOrd = 0;
				snprintf(backOrd, 128, "%s#%s#%s#%s#%s", serverOrderList[13].order, serverOrderList[13].keyCode,auxSoft,auxChat,auxPppd);
				insertOrd(backOrd);
				deleteOrdFile();
			}
	  }
	  else 
	  {
		  remove ("/root/BIN/HiloIP.new");//Marzo
		  //sendSoftwareError(config[4], ord, rutaHilo);
		  sendError(config[4], "MD5", rutaHilo); //6.00D
		   //5.99X plat 683
		  deleteOrd = 0;
		  //snprintf(backOrd, 128, "%s#%s#%s#%s#%s", serverOrderList[13].order, serverOrderList[13].keyCode, auxSoft,auxChat,auxPppd);
		  //insertOrd(backOrd);
		   deleteOrdFile();
	  }
	}
	//MB Junio 2010 por si no tenemos clave MD5
	else
		{
			strcpy(command, "/root/BIN/HiloIP.new");
			strcat(command, " -v");
			fp = popen(command, "r");
			fgets(read, 6, fp);
			pclose(fp);
			TRACE(DEBUG_CRITICAL, "ACTUALIZACION DE FTP READ VALE !!!!!!!!!!!!!!!!!!!! %s\n",read);
			TRACE(DEBUG_CRITICAL, "VERSION VALE !!!!!!!!!!!!!!!!!!!! %s\n",version);
			i=strcmp(read, version);
			TRACE(DEBUG_CRITICAL, "strcmp VALE !!!!!!!!!!!!!!!!!!!! %d\n",i);
			TRACE(DEBUG_CRITICAL, "strncmp VALE !!!!!!!!!!!!!!!!!!!! %d\n", strncmp(read, "v", 1));
			TRACE(DEBUG_CRITICAL, "strlen VALE !!!!!!!!!!!!!!!!!!!! %d\n", strlen(read));
			//if(strcmp(read, "")!=0)
			//if(strcmp(read, version)==0)
			if(strcmp(read, version)==0 || (strlen(read)==5 && strncmp(read, "v", 1)==0))
			{ 
				TRACE(DEBUG_CRITICAL, "SFW DE FTP CORRECTO PARA YUXING !!!!!!!!!!!!!!!!!!!!\n");
				if (rename("/root/BIN/HiloIP.new","/root/BIN/HiloIP")==0)
				{
					 pthread_mutex_lock(&iniFileAccessLock);
					 sendSoftware(config[4], ord);
					 sendDesconex(NULL, config[4]);
		  
					 sync();
					 deleteOrdFile();

					  //5.99C PARA IDIOMAS
					 				
					 if ((fp = fopen(BOOTLANGFILE, "w"))!=NULL)
					{
						fsync(fileno(fp));
						fclose(fp);
					}

					 clearExit();
				}

				else
				{
					remove ("/root/BIN/HiloIP.new");
					sendError(config[4], "ACTSW", rutaHilo); //6.00D
					//5.99X plat 683
					deleteOrd = 0;
					snprintf(backOrd, 128, "%s#%s#%s#%s#%s", serverOrderList[13].order, serverOrderList[13].keyCode, auxSoft,auxChat,auxPppd);
					insertOrd(backOrd);
					deleteOrdFile();
				}
			}
			else 
			{
				remove ("/root/BIN/HiloIP.new");
				sendError(config[4], "ACTSW", rutaHilo); //6.00D
				//5.99X plat 683
				deleteOrd = 0;
				snprintf(backOrd, 128, "%s#%s#%s#%s#%s", serverOrderList[13].order, serverOrderList[13].keyCode,auxSoft,auxChat,auxPppd);
				insertOrd(backOrd);
				deleteOrdFile();
			}
			}
	  }
#endif
 

	}
	  
}

void procPublicidad(char* ord)
{
	int error = 1;
	//MB Enero 2010 borramos My.cun.new
	struct stat st;	
	struct tm hora_tm;
	//MB Marzo 2010
	struct tm pdh, connStartDownload;
	time_t intps;
    char backFile[128];
	char backOrd[128];
	
	if (stat(PUBFILETMP, &st)!=-1)
	{
	remove(PUBFILETMP);
	//TRACE(DEBUG_CRITICAL,"borramos CHNFILETMP\n");
	}
	// Plat 658 6.00
	time(&intps);
	localtime_r(&intps, &hora_tm);

	sprintf(backFile, "%s/bk_%s_%02d%02d%d%02d%02d%02d.cun", BACKDIR, config[4],hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec);
	TRACE(DEBUG_CRITICAL,"COPIAMOS3 %s\n", backFile);
	cpFile(PUBFILE, backFile);

	if (checkConnLog()) showMessage(-1, 0, MSG_DESC_CUN, MSG_WAIT,  5, 6);
		
	if ((connError=ftpConnect(NULL))) {
		if (registrando) return;
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		/*connError = 3;
		if (checkConnLog()) showMessage(-1, 0, MSG_DESC_CUN, MSG_ERROR);*///MB Abril 2011
		pthread_exit(0);
	}

	//MB Marzo 2010
	intps = time(NULL);
	localtime_r(&intps, &pdh);
	connStartDownload.tm_isdst = pdh.tm_isdst;
	connStartDownload.tm_mday = pdh.tm_mday;
	connStartDownload.tm_mon = pdh.tm_mon;
	connStartDownload.tm_year = pdh.tm_year;
	connStartDownload.tm_min = pdh.tm_min;
	connStartDownload.tm_sec= pdh.tm_sec;
	connStartDownload.tm_hour = pdh.tm_hour;
    
  
	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);

	CaesarDecrypt(tmpStrA, 1);
	
	pthread_mutex_lock(&iniFileAccessLock);
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
	 fixPath(config[configRR[configIndex]+6], tmpPath);
	 pthread_mutex_unlock(&iniFileAccessLock);
	 
	
	 if (FtpChdir(tmpPath, netBuf))
	 {
	  pthread_mutex_lock(&iniFileAccessLock);
	  snprintf(tmpStrB, 128, "%s.CUN", config[4]);	  
	  snprintf(tmpStrA, 128, "%s.new", PUBFILE);
	  pthread_mutex_unlock(&iniFileAccessLock);
	  //By jcc - bug del 23/03/2006
       	  unlink(tmpStrA); //si existe lo borramos
	  if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
	  {
       ftpMode(); //MB Noviembre 2011 Modo ftp
	   if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
	   {
			//MB Marzo 2010
			intps= time(NULL);
			localtime_r(&intps, &pdh);
           
        
			timeDownload = (int) difftime(intps, mktime(&connStartDownload));
			if (timeDownload == 0)
				bandwidth = 0;
			else
		  		bandwidth = size/timeDownload;
			TRACE(DEBUG_CRITICAL,"Valor de fileSize %d\n", size);
			TRACE(DEBUG_CRITICAL,"Valor de timeDownload %d\n", timeDownload);
			TRACE(DEBUG_CRITICAL,"Valor de bandwidth %d\n", bandwidth);

			error = 0;
	   }
	  }
	  else 
	  {
	   pthread_mutex_lock(&iniFileAccessLock);
	   snprintf(tmpStrB, 128, "%s.cun", config[4]);	  
	   pthread_mutex_unlock(&iniFileAccessLock);
	   if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
	   {
        ftpMode(); //MB Noviembre 2011 Modo ftp
		if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
		{
			//MB Marzo 2010
			intps= time(NULL);
			localtime_r(&intps, &pdh);
            
          
			timeDownload = (int) difftime(intps, mktime(&connStartDownload));
			if (timeDownload == 0)
				bandwidth = 0;
			else
		  		bandwidth = size/timeDownload;
			TRACE(DEBUG_CRITICAL,"Valor de fileSize %d\n", size);
			TRACE(DEBUG_CRITICAL,"Valor de timeDownload %d\n", timeDownload);
			TRACE(DEBUG_CRITICAL,"Valor de bandwidth %d\n", bandwidth);
			 error = 0;	 
		}
	   }
	  }
	  
	 }
	}
	else
	 pthread_mutex_unlock(&iniFileAccessLock);

	ftpDisconnect();	

	if (checkConnLog())
	{
	 if (!error) showMessage(-1, 0, MSG_DESC_CUN, MSG_OK,  5, 6);
	 else showMessage(-1, 0, MSG_DESC_CUN, MSG_ERROR,  5, 6);
	}
	
	if (!error)
	{
	 if ((parsePubFile(tmpStrA, 1))>0)
	 {
	  pthread_mutex_lock(&pubFileAccessLock);
	  if (rename(tmpStrA, PUBFILE)==0)
	  {
	   pthread_mutex_unlock(&pubFileAccessLock);

#ifdef YUXING
	     if (mainThread != 0)
	       {
#endif

		pthread_mutex_lock(&boxBlockedLock);
		if (!boxBlocked)
		{
		 pthread_mutex_unlock(&boxBlockedLock);
	   
		 pthread_mutex_lock(&stopPubLock);
		 stopPub = 1;
		 pthread_mutex_unlock(&stopPubLock);
  	   
		 pthread_mutex_lock(&endStopPubLock);
		 while(endStopPub==0)	   
		 {
		  pthread_mutex_unlock(&endStopPubLock);
		  sleep(1);
		 }
		 endStopPub = 0;
		 pthread_mutex_unlock(&endStopPubLock);
	   	 //By JCC - March 2006
		 //When there is a new CUN generatePubEventList
		 generatePubEventList();
		 pthread_mutex_lock(&stopPubLock);
		 stopPub = 0;
		 pthread_mutex_unlock(&stopPubLock);
		
   		}
   		pthread_mutex_unlock(&boxBlockedLock);
	   }

	   pthread_mutex_lock(&iniFileAccessLock);
	   sendPublicidad(config[4], ord, bandwidth);
	   writeLogConexion("PUBLICIDAD procesada", 1);
	   //MB Abril 2010
	   if(debugOn)
	   {
	   strcpy(msgDebug,"PUBLICIDAD procesada");
	   sendDebug(NULL, config[4],msgDebug);
	   }
	   downloadPub();
	  }
	  else
	   pthread_mutex_unlock(&pubFileAccessLock);
	 }//parsePubFile

	else
	{
		//5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		snprintf(backOrd, 128, "%s#%s", serverOrderList[3].order, serverOrderList[3].keyCode);
		insertOrd(backOrd);
		//MB Enero 2010 borramos My.cun.new
		if (stat(tmpStrA, &st)!=-1)
			remove(tmpStrA);
		//6.00 plat 338
		pthread_mutex_lock(&iniFileAccessLock);
	    sendPublicidadError(config[4], ord);
		writeLogConexion("PUBLICIDAD no procesada", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"PUBLICIDAD no procesada");
			sendDebug(NULL, config[4],msgDebug);
		}
	 }
	}
	else
	{
		//5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		snprintf(backOrd, 128, "%s#%s", serverOrderList[3].order, serverOrderList[3].keyCode);
		insertOrd(backOrd);
		if (stat(tmpStrA, &st)!=-1)
			remove(tmpStrA);
		//6.00 plat 338
		pthread_mutex_lock(&iniFileAccessLock);
	    sendPublicidadError(config[4], ord);
		writeLogConexion("PUBLICIDAD no procesada", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"PUBLICIDAD no procesada");
			sendDebug(NULL, config[4],msgDebug);
		}
	}
}

	  
void procBasemusical(char* ord, char *auxMd5)//5.99A
{
	int error = 1;
	//int count = 0;
	struct stat st;	
	struct tm hora_tm;
	//MB Marzo 2010
	struct tm pdh, connStartDownload;
	time_t intps;
    char backFile[128];
	char backOrd[128];
	//5.99A
	FILE *fp;
	char command[64];
	char corMd5[33];
	int i = 0;
	
	//MB Diciembre 2009 borramos My.cor.new
	if (stat(CHNFILETMP, &st)!=-1)
	{
		remove(CHNFILETMP);
	}

	// Plat 658 6.00
	time(&intps);
	localtime_r(&intps, &hora_tm);

	sprintf(backFile, "%s/bk_%s_%02d%02d%d%02d%02d%02d.cor", BACKDIR, config[4],hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec);
	TRACE(DEBUG_CRITICAL,"COPIAMOS4 %s\n", backFile);
	cpFile(CHNFILE, backFile);

#ifdef YUXING
	int lanzarHiloReproduccion = 0;
#endif
	
	//if (checkConnLog()) showMessage(-1, 0, MSG_DESC_COR, MSG_WAIT);//MB Abril 2011
	
#ifdef YUXING
	if( channelCount <= 0 ) lanzarHiloReproduccion = 1;
#endif
	
	if ((connError=ftpConnect(NULL))) {
		if (registrando) return;
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		/*connError = 3;
		if (checkConnLog()) showMessage(-1, 0, MSG_DESC_COR, MSG_ERROR);*///MB Abril 2011
		pthread_exit(0);
	}

	//MB Marzo 2010
	intps = time(NULL);
	localtime_r(&intps, &pdh);
	connStartDownload.tm_isdst = pdh.tm_isdst;
	connStartDownload.tm_mday = pdh.tm_mday;
	connStartDownload.tm_mon = pdh.tm_mon;
	connStartDownload.tm_year = pdh.tm_year;
	connStartDownload.tm_min = pdh.tm_min;
	connStartDownload.tm_sec= pdh.tm_sec;
	connStartDownload.tm_hour = pdh.tm_hour;
    
    


	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);
	CaesarDecrypt(tmpStrA, 1);

	pthread_mutex_lock(&iniFileAccessLock);
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
		fixPath(config[configRR[configIndex]+5], tmpPath);
		pthread_mutex_unlock(&iniFileAccessLock);
		
		if (FtpChdir(tmpPath, netBuf))
		{
			pthread_mutex_lock(&iniFileAccessLock);
			snprintf(tmpStrB, 128, "%s.COR", config[4]);	  
			snprintf(tmpStrA, 128, "%s.new", CHNFILE);
			pthread_mutex_unlock(&iniFileAccessLock);

			if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
			{
				ftpMode(); //MB Noviembre 2011 Modo ftp
				if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
				{
					//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
                    
                   
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;
					TRACE(DEBUG_CRITICAL,"Valor de fileSize %d\n", size);
					TRACE(DEBUG_CRITICAL,"Valor de timeDownload %d\n", timeDownload);
					TRACE(DEBUG_CRITICAL,"Valor de bandwidth %d\n", bandwidth);

					error = 0;
				}
			}
			else 
			{
				pthread_mutex_lock(&iniFileAccessLock);
				snprintf(tmpStrB, 128, "%s.cor", config[4]);	  
				pthread_mutex_unlock(&iniFileAccessLock);
				if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
				{
					ftpMode(); //MB Noviembre 2011 Modo ftp
					if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
					{
						//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
                        
                     
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;
					TRACE(DEBUG_CRITICAL,"Valor de fileSize %d\n", size);
					TRACE(DEBUG_CRITICAL,"Valor de timeDownload %d\n", timeDownload);
					TRACE(DEBUG_CRITICAL,"Valor de bandwidth %d\n", bandwidth);

						error = 0;
					}
				}
			}

		}
	}
	else pthread_mutex_unlock(&iniFileAccessLock);

	ftpDisconnect();

	if (strlen(auxMd5)>0)
		{
			//5.99X plat 683 insertamos orden back	
			snprintf(backOrd, 128, "%s#%s#%s", serverOrderList[5].order, serverOrderList[5].keyCode, serverOrderList[5].mds);
			//MB Marzo 2010 para comprobar MD5 del archivo
			strcpy(command, "md5sum ");
			strcat(command, tmpStrA);
			strcat(command, " > /root/CNF/md5Cor");
			system(command);
			
			if ((fp = fopen("/root/CNF/md5Cor", "r")) != NULL)
			{
				fgets(corMd5, 33, fp);
				
				fclose(fp);
			}
			TRACE(DEBUG_CRITICAL, "MD5 VALE !!!!!!!!!!!!!!!!!!!! %s\n", corMd5);
			TRACE(DEBUG_CRITICAL, "MD5 VALE !!!!!!!!!!!!!!!!!!!! %s\n", auxMd5);
			i=strcmp(corMd5, auxMd5);
			TRACE(DEBUG_CRITICAL, "strcmp VALE !!!!!!!!!!!!!!!!!!!! %d\n",i);

			if(strcmp(corMd5, auxMd5)==0)
			{
			TRACE(DEBUG_CRITICAL, "MD5 iguales\n");
			error = 0;

			}
			else
			{
				error = 1;

			}
		}

	if (checkConnLog())
	{
		if (!error)
		{
			showMessage(-1, 0, MSG_DESC_COR, MSG_OK,  5, 6);
			newCor = 1;//MB Septiembre 2009
		}
		else showMessage(-1, 0, MSG_DESC_COR, MSG_ERROR,  5, 6);
	}

	if (!error)
	{
//	deleteChannelList(); //Nuevo para actualizar listado de los .COR 23-09
//	if ((getChannelList(tmpStrA,0))==0)   // Nuevo para actualizar listado de los .COR 23-09
	
		if ((getChannelList(tmpStrA,1))>0)  
		{
			pthread_mutex_lock(&chnFileAccessLock);
			if (rename(tmpStrA, CHNFILE)==0)
			{
				pthread_mutex_unlock(&chnFileAccessLock);

#ifdef YUXING
				  if (1)
				    {
#endif

					pthread_mutex_lock(&standByLock);

					if (standByState==1) // esta en standby 
					{
						pthread_mutex_unlock(&standByLock);

						/*pthread_mutex_lock(&changeChnFileLock);
						changeChnFile = 1;
						pthread_mutex_unlock(&changeChnFileLock);*/
						lanzarBusqueda = 1;
						changeChannelFlag = 1;    
					}
					else // no esta en standby
					{
						pthread_mutex_unlock(&standByLock);

						pthread_mutex_lock(&boxBlockedLock);
						if (!boxBlocked)
						{
							pthread_mutex_unlock(&boxBlockedLock);

							/*pthread_mutex_lock(&stopMusicLock);
							stopMusic = 1;
							pthread_mutex_unlock(&stopMusicLock);prueba descarga*/

							snprintf(line1, 128, "%%c%s - %s - %s", "", "", "");

							pthread_mutex_lock(&endStopMusicLock);


							pthread_mutex_lock(&stopMusicLock);	
	


							//Nuevo	para evitar el error cuando descarga la base musical			
							if (pubPlaying)
							{
								while(pubPlaying)
								{
									usleep(10);
								}

							}
							lanzarBusqueda = 1;	
	                        changeChannelFlag = 1;    
                
							//stopPlaying = 0;
							//genPlayListBlock = 1;
							//TRACE(DEBUG_CRITICAL, "ANtes de cleannnnnnnnnnnnnnnnnnnn\n");
							//memLoadClean();	
							//TRACE(DEBUG_CRITICAL, "despues de cleannnnnnnnnnnnnnnnnnnn\n");
							////YX_API_AUDIO_Stop(0,0);
							//TRACE(DEBUG_CRITICAL, "ANtes de Stoppppppppppppppppppppppppppppppppppp\n"); prueba descarga
							
							pthread_mutex_unlock(&stopMusicLock);

							/*while(endStopMusic == 0 && count < 15)
							{
							        count++;
								TRACE(DEBUG_CRITICAL,"Waiting for Music End....\n");
								fflush(stdin);
								pthread_mutex_unlock(&endStopMusicLock);

								pthread_mutex_lock(&standByLock);
								if (standByState==0)
								{
									pthread_mutex_lock(&pauseAudioLock);
									if (pauseAudioFlag)
									{
										pthread_mutex_unlock(&pauseAudioLock);
										pauseAudio(1);
									}
									pthread_mutex_unlock(&pauseAudioLock);
								}
								pthread_mutex_unlock(&standByLock);

								sleep(1);
							}*/
							
							//6.00
							TRACE(DEBUG_CRITICAL,"LANZAMOS HORARIOSSSSSSSSSS  NEWWWWWWW\n");
							first=1;
							endStopMusic = 0;
							pthread_mutex_unlock(&endStopMusicLock);

							pthread_mutex_lock(&volumeLock);
							setRefVol();
							pthread_mutex_unlock(&volumeLock);


							pthread_mutex_lock(&stopMusicLock);
							stopMusic = 0;
							pthread_mutex_unlock(&stopMusicLock);
						}
						pthread_mutex_unlock(&boxBlockedLock);
					}
					
				  }

				pthread_mutex_lock(&iniFileAccessLock);
				sendBaseMusical(config[4], ord, bandwidth);
				writeLogConexion("BASEMUSICAL procesada", 1);
				//MB Abril 2010
				if(debugOn)
				{
					strcpy(msgDebug,"BASEMUSICAL procesada");
					sendDebug(NULL, config[4],msgDebug);
				}

				remove(UNCOMPFILE);
				
				
				/*lanzarBusqueda = 1;*/
				//5.990
				deleteCorMenu();
				//newCor = 1;*/
				TRACE(DEBUG_CRITICAL, "lanzarHiloReproduccion=%d .........................\n", lanzarHiloReproduccion);
#ifdef YUXING
				if(lanzarHiloReproduccion)
				  pthread_create(&playThread, NULL, (void*) &playAudio, NULL);/// Se crea el hilo con la función playAudio
#endif
			}

			else
			{
				pthread_mutex_unlock(&chnFileAccessLock);
			}
			sleep(5);

		}
	
		else
		{
		//5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		insertOrd(backOrd);
		//5.99
		pthread_mutex_lock(&iniFileAccessLock);
		sendBaseMusicalNo(config[4], ord, bandwidth);	
		if (stat(tmpStrA, &st)!=-1)
			remove(tmpStrA);//MB Diciembre 2009 borramos My.cor.new
		writeLogConexion("BASEMUSICAL no procesada", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"BASEMUSICAL no procesada");
			sendDebug(NULL, config[4],msgDebug);
		}
		}
		}
		else
		{
		//5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		insertOrd(backOrd);
		//MB Diciembre 2009 borramos My.cor.new	
		//5.99
		pthread_mutex_lock(&iniFileAccessLock);
		sendBaseMusicalNo(config[4], ord, bandwidth);	
		if (stat(tmpStrA, &st)!=-1)
			remove(tmpStrA);
		writeLogConexion("BASEMUSICAL no procesada", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"BASEMUSICAL no procesada");
			sendDebug(NULL, config[4],msgDebug);
		}
		}

}
		


void procDelete(char *ord, char *fileName, int type) //MB Octubre 2011 modificacion  para poder borrar otros archivos que no sean mp3
{
	struct stat st;
	char backOrd[128];
	if(type)
	{
		
		 TRACE(DEBUG_CRITICAL,"Delete 2\n");
		 snprintf(tmpStrA, 128, "%s/%s", HDMP, fileName);
		 TRACE(DEBUG_CRITICAL,"Delete 3\n");
		if (stat(tmpStrA, &st)==0)
		{
		 if (remove(tmpStrA)==0)
		  {
		   pthread_mutex_lock(&iniFileAccessLock);
		   TRACE(DEBUG_CRITICAL,"Ord: %s.Eliminado el fichero: %s\n", ord, fileName);
		   sendDelete(config[4], fileName, ord);
		   writeLogConexion("DELETE procesado", 1);
		  }
		else
		  {
			deleteOrd = 1;
			writeLogConexion("DELETE no procesado", 1);
			if(debugOn)
			{
				strcpy(msgDebug,"DELETE no procesado");
				sendDebug(NULL, config[4],msgDebug);
			}
		 }
		}
		
	}
	
	
	//MB Septiembre 2011
	
	else
	{
	
	snprintf(tmpStrA, 128, "%s%s", musicDir, fileName);
	if (stat(tmpStrA, &st)==0)
	{
	 if (remove(tmpStrA)==0)
	  {
	   pthread_mutex_lock(&iniFileAccessLock);
	   TRACE(DEBUG_CRITICAL,"Ord: %s.Eliminado el fichero: %s\n", ord, fileName);
	   sendDelete(config[4], fileName, ord);
	   writeLogConexion("DELETE procesado", 1);
	  }

	 else
	  {
		//MB octubre 2009 para saber que se ha procesado correctamente
		deleteOrd = 1;
		writeLogConexion("DELETE no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"DELETE no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}
	  }
	}
	else
	{
	 snprintf(tmpStrA, 128, "%s%s", pubDir, fileName);
	 if (stat(tmpStrA, &st)==0)
	 {
	  if (remove(tmpStrA)==0)
	  {
	   pthread_mutex_lock(&iniFileAccessLock);
	   TRACE(DEBUG_CRITICAL,"Ord: %s.Eliminado el fichero: %s\n", ord, fileName);
	   sendDelete(config[4], fileName, ord);
	   writeLogConexion("DELETE procesado", 1);
	  }

	  else
	  {
		 //5.99X plat 683
		deleteOrd = 0;
		snprintf(backOrd, 128, "%s#%s#%s", serverOrderList[6].order, serverOrderList[6].auxArg,serverOrderList[6].keyCode);
		insertOrd(backOrd);
		writeLogConexion("DELETE no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"DELETE no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}

	  }
	 }
	}
	}
}

void procGetlog(char* ord)
{
	char logName[128];
	char logUdpName[128];
	char logBack[128];
	char tmpPathBack[128];
	int i, error = 1, error2 = 1;
	struct stat st;
	char *cmd[128], cmd1[128];
	//5.99T
	time_t hora_t;
	struct tm hora_tm;
	
	time(&hora_t);
	localtime_r(&hora_t, &hora_tm);
	snprintf(cmd, 128, "tar -cf bk.tar /root/BACK/bk_*");
	snprintf(cmd1, 128, "find /root/BACK/bk* -mtime +10 -type f -exec rm -f {} \\;");

	TRACE(DEBUG_CRITICAL,"DENTRO DE PROCGETLOG\n");
	TRACE(DEBUG_CRITICAL, "getLogProcess vale......%d\n",getLogProcess);
//MB Mayo 2011 para que suba log y no lo deje con tamaño cero si se ha cortado la conexion
	pthread_mutex_lock(&stopConnLock);
	stopConn = 0;
	pthread_mutex_unlock(&stopConnLock);
	/*printf("11119\n");*/


	
	for(i=0;i<LOGFILES;i++)
	{
		time(&hora_t);
		localtime_r(&hora_t, &hora_tm);
		snprintf(logName, 128, "%s.%d", LOGFILE, i);
		TRACE(DEBUG_CRITICAL,"!!!!!!!!!!logName es %s\n",logName);
		if (checkFile(logName)==1)
		{
			pthread_mutex_lock(&iniFileAccessLock);
			//snprintf(tmpStrB, 128, "%s.log.%d", config[4], i);
			//6.00 plat 300
			snprintf(tmpStrB, 128, "%s_%02d%02d%d%02d%02d%02d.log.%d",  config[4], hora_tm.tm_year+1900, hora_tm.tm_mon+1, hora_tm.tm_mday,
					hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec, i);
			TRACE(DEBUG_CRITICAL,"tmpStrB es %s\n",tmpStrB);
			pthread_mutex_unlock(&iniFileAccessLock);
			//printf("11120\n");
			if ((connError=ftpConnect(NULL))) {
				if (registrando) return;
				pthread_mutex_lock(&endConnWorkLock);
				endConnWork = 1;
				pthread_mutex_unlock(&endConnWorkLock);
				TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
				writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
				//connError = 3;
				pthread_exit(0);
			}

			pthread_mutex_lock(&iniFileAccessLock);
			//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
			strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
			pthread_mutex_unlock(&iniFileAccessLock);
			CaesarDecrypt(tmpStrA, 1);
			//printf("11121\n");
			pthread_mutex_lock(&iniFileAccessLock);
			//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
			if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
			{
				fixPath(config[configRR[configIndex]+11], tmpPath);//MB Mayo 2011 la ruta estaba fija
				pthread_mutex_unlock(&iniFileAccessLock);
				//if (FtpChdir(SRVLOGDIR, netBuf))
				if (FtpChdir(tmpPath, netBuf))//MB Mayo 2011 la ruta estaba fija
				{
					pthread_mutex_lock(&logFileAccessLock);
					TRACE(DEBUG_CRITICAL,"!!!!!!!!!!logName es %s\n",logName);
					ftpMode();
					if ((FtpPut(logName, tmpStrB, FTPLIB_TEXT, netBuf))==1)
					{
						if (error == 1) error = 0;
						TRACE(DEBUG_CRITICAL,"PUT LOG %s\n",logName);
					}
					pthread_mutex_unlock(&logFileAccessLock); 
				}
			}
			else pthread_mutex_unlock(&iniFileAccessLock);
			
			ftpDisconnect();
			usleep(FTPKEEPALIVE);
		}
	}
	
	if (!error)
	{
		//if (getLogProcess)//MB Febrero 2010 para que solo borre si es una orden GETLOG
		//{
			pthread_mutex_lock(&logFileAccessLock); 
			for(i=0;i<LOGFILES;i++)
			{
				snprintf(logName, 128, "%s.%d", LOGFILE, i);
				if (stat(logName, &st)==0) remove(logName);
			}
			currentLogFile = 0;

			sync();

			snprintf(logFileName, 128, "%s.%d", LOGFILE, currentLogFile);	 
			pthread_mutex_unlock(&logFileAccessLock);
		//}

		pthread_mutex_lock(&iniFileAccessLock);
		TRACE(DEBUG_CRITICAL,"Se va a enviar la trama UDP de GetLog");
		sendGetLog(config[4], ord);	 
		writeLogConexion("GETLOG procesado", 1);
	}

	else
	{
		//MB octubre 2009 para saber que se ha procesado correctamente
		//deleteOrd = 1;
		writeLogConexion("GETLOG no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"GETLOG no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}

		//getLogProcess = 0;//MB Febrero 2010
		//TRACE(DEBUG_CRITICAL, "getLogProcess vale......%d\n",getLogProcess);
	}

	//By MB Julio 2009 para subir los ficheros de log de conexión
	
	snprintf(logUdpName, 128, "%s", UDPLOG);
	TRACE(DEBUG_CRITICAL,"!!!!!!!!!!logUdpName es %s\n",logUdpName);
	if (checkFile(logUdpName)==1)
	{
		time(&hora_t);
		localtime_r(&hora_t, &hora_tm);
		TRACE(DEBUG_CRITICAL,"DENTRO DE PROCGETLOGUDP\n");
		pthread_mutex_lock(&iniFileAccessLock);
		//snprintf(tmpStrB, 128, "%s.log.udp", config[4]);
		//Plat 300 6.00
		snprintf(tmpStrB, 128, "%s_%02d%02d%d%02d%02d%02d.log.udp",  config[4], hora_tm.tm_year+1900, hora_tm.tm_mon+1, hora_tm.tm_mday,
					hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec);
		TRACE(DEBUG_CRITICAL,"tmpStrB es %s\n",tmpStrB);
		pthread_mutex_unlock(&iniFileAccessLock);

		if ((connError=ftpConnect(NULL))) {
			if (registrando) return;
			pthread_mutex_lock(&endConnWorkLock);
			endConnWork = 1;
			pthread_mutex_unlock(&endConnWorkLock);
			TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			//connError = 3;
			pthread_exit(0);
			}

		pthread_mutex_lock(&iniFileAccessLock);
		//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
		strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
		pthread_mutex_unlock(&iniFileAccessLock);
		CaesarDecrypt(tmpStrA, 1);
	
		pthread_mutex_lock(&iniFileAccessLock);
		//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
		if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
		{
			fixPath(config[configRR[configIndex]+11], tmpPath);//MB Mayo 2011 la ruta estaba fija
			pthread_mutex_unlock(&iniFileAccessLock);
			
			//if (FtpChdir(SRVLOGDIR, netBuf))
			if (FtpChdir(tmpPath, netBuf))//MB Mayo 2011 la ruta estaba fija
			{
				pthread_mutex_lock(&logFileAccessLock);
				TRACE(DEBUG_CRITICAL,"!!!!!!!!!!logUdpName es %s\n",logUdpName);
				ftpMode();
				if ((FtpPut(logUdpName, tmpStrB, FTPLIB_TEXT, netBuf))==1)
				{
					if (error2 == 1) error2 = 0;
					TRACE(DEBUG_CRITICAL,"PUT LOG %s\n",logUdpName);
				}
				pthread_mutex_unlock(&logFileAccessLock); 
			}
		}
		else pthread_mutex_unlock(&iniFileAccessLock);
		
		ftpDisconnect();
		
		usleep(FTPKEEPALIVE);
	}
	
	if (!error2)
	{
		//if (getLogProcess)//MB Febrero 2010 para que solo borre si es una orden GETLOG
		//{
			pthread_mutex_lock(&logFileAccessLock); 
			for(i=0;i<LOGFILES;i++)
			{
				snprintf(logName, 128, "%s", UDPLOG);
				if (stat(logName, &st)==0) remove(logName);
			}
			currentLogFile = 0;

			sync();

			//snprintf(logFileName, 128, "%s", UDPLOG);
			initLogConexion();
			pthread_mutex_unlock(&logFileAccessLock);
		//}
		
		pthread_mutex_lock(&iniFileAccessLock);
		sendGetLog(config[4], ord);
		writeLogConexion("GETLOG UDP procesado", 1);
		
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"GETLOG UDP procesado");
			sendDebug(NULL, config[4],msgDebug);
		}
	}

	else
	{
		//MB octubre 2009 para saber que se ha procesado correctamente
		//deleteOrd = 1;
		writeLogConexion("GETLOG UDP no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"GETLOG UDP no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}
		//getLogProcess = 0;//MB Febrero 2010
		
	}


	//5.99T
	for(i=0;i<LOGFILES;i++)
	{
		snprintf(logName, 128, "%s.%d", REPLOG, i);
		TRACE(DEBUG_CRITICAL,"!!!!!!!!!!logName es %s\n",logName);
		time(&hora_t);
		localtime_r(&hora_t, &hora_tm);
		if (checkFile(logName)==1)
		{
			pthread_mutex_lock(&iniFileAccessLock);
			snprintf(tmpStrB, 128, "%s_%02d%02d%d%02d%02d%02d.rep", config[4], hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,
				hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec);
			TRACE(DEBUG_CRITICAL,"tmpStrB es %s\n",tmpStrB);
			pthread_mutex_unlock(&iniFileAccessLock);

			if ((connError=ftpConnect(NULL))) {
				if (registrando) return;
				pthread_mutex_lock(&endConnWorkLock);
				endConnWork = 1;
				pthread_mutex_unlock(&endConnWorkLock);
				TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
				writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
				//connError = 3;
				pthread_exit(0);
			}

			pthread_mutex_lock(&iniFileAccessLock);
			//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
			strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
			pthread_mutex_unlock(&iniFileAccessLock);
			CaesarDecrypt(tmpStrA, 1);
	
			pthread_mutex_lock(&iniFileAccessLock);
			//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
			if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
			{
				fixPath(config[configRR[configIndex]+11], tmpPath);//MB Mayo 2011 la ruta estaba fija
				pthread_mutex_unlock(&iniFileAccessLock);
				if (FtpChdir(SRVUPLOGAUDIT, netBuf))
				{
					pthread_mutex_lock(&logFileAccessLock);
					TRACE(DEBUG_CRITICAL,"!!!!!!!!!!logName es %s\n",logName);
					if ((FtpPut(logName, tmpStrB, FTPLIB_TEXT, netBuf))==1)
					{
						if (error == 1) error = 0;
						TRACE(DEBUG_CRITICAL,"PUT LOG %s\n",logName);
					}
					pthread_mutex_unlock(&logFileAccessLock); 
				}
			}
			else pthread_mutex_unlock(&iniFileAccessLock);

			ftpDisconnect();
			usleep(FTPKEEPALIVE);
		}
	}
	
	if (!error)
	{
		//if (getLogProcess)//MB Febrero 2010 para que solo borre si es una orden GETLOG
		//{
			pthread_mutex_lock(&logFileAccessLock); 
			for(i=0;i<LOGFILES;i++)
			{
				snprintf(logName, 128, "%s.%d", REPLOG, i);
				if (stat(logName, &st)==0) remove(logName);
			}
			currentLogFile = 0;

			sync();
			initLogAudit();
			 
			pthread_mutex_unlock(&logFileAccessLock);
		//}

		pthread_mutex_lock(&iniFileAccessLock);
		TRACE(DEBUG_CRITICAL,"Se va a enviar la trama UDP de GetLog");
		sendGetLog(config[4], ord);	 
		writeLogConexion("GETLOG REP procesado", 1);
	}

	else
	{
		//MB octubre 2009 para saber que se ha procesado correctamente
		//deleteOrd = 1;
		writeLogConexion("GETLOG REP no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"GETLOG REP no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}

		//getLogProcess = 0;//MB Febrero 2010
		//TRACE(DEBUG_CRITICAL, "getLogProcess vale......%d\n",getLogProcess);
	}

	// Plat 658 6.00
	
	yos_systemcall_runSystemCMD(cmd1,NULL);
	yos_systemcall_runSystemCMD(cmd,NULL);

	snprintf(logBack, 128, "%s", BKLOG);
	TRACE(DEBUG_CRITICAL,"!!!!!!!!!!logBack es %s\n",logBack);
	if (checkFile(logBack)==1)
	{
		time(&hora_t);
		localtime_r(&hora_t, &hora_tm);
		TRACE(DEBUG_CRITICAL,"DENTRO DE PROCGETBACK\n");
		pthread_mutex_lock(&iniFileAccessLock);
		snprintf(tmpStrB, 128, "%s_bk_%02d%02d%d%02d%02d%02d_%s.tar",  config[4], hora_tm.tm_year+1900, hora_tm.tm_mon+1, hora_tm.tm_mday,hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec);
		TRACE(DEBUG_CRITICAL,"tmpStrB es %s\n",tmpStrB);
		pthread_mutex_unlock(&iniFileAccessLock);

		if ((connError=ftpConnect(NULL))) {
			if (registrando) return;
			pthread_mutex_lock(&endConnWorkLock);
			endConnWork = 1;
			pthread_mutex_unlock(&endConnWorkLock);
			TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			//connError = 3;
			pthread_exit(0);
			}

		pthread_mutex_lock(&iniFileAccessLock);
		//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
		strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
		pthread_mutex_unlock(&iniFileAccessLock);
		CaesarDecrypt(tmpStrA, 1);
	
		pthread_mutex_lock(&iniFileAccessLock);
		//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
		if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
		{
			strncpy(tmpPathBack,config[configRR[configIndex]+11] , 128);
			strcat(tmpPathBack, "\\cnf");
			fixPath(tmpPathBack, tmpPath);
			//fixPath(config[configRR[configIndex]+11], tmpPath);//MB Mayo 2011 la ruta estaba fija
			pthread_mutex_unlock(&iniFileAccessLock);
			//if (FtpChdir(SRVLOGDIR, netBuf))
			if (FtpChdir(tmpPath, netBuf))//MB Mayo 2011 la ruta estaba fija
			{
				pthread_mutex_lock(&logFileAccessLock);
				TRACE(DEBUG_CRITICAL,"!!!!!!!!!!logBack es %s\n",logBack);
				if ((FtpPut(logBack, tmpStrB, FTPLIB_TEXT, netBuf))==1)
				{
					if (error2 == 1) error2 = 0;
					TRACE(DEBUG_CRITICAL,"PUT BACK %s\n",logBack);
				}
				pthread_mutex_unlock(&logFileAccessLock); 
			}
		}
		else pthread_mutex_unlock(&iniFileAccessLock);

		ftpDisconnect();
		usleep(FTPKEEPALIVE);
	}

	//MB Mayo 2011 para que suba log y no lo deje con tamaño cero si se ha cortado la conexion
	pthread_mutex_lock(&stopConnLock);
	stopConn = 1;
	pthread_mutex_unlock(&stopConnLock);
	
}

void procStop(char* ord)
{
	FILE *fp;
	struct stat st;
	
	if (stat(BLOCKFILE, &st)!=0)
	{
	 fp = fopen(BLOCKFILE,"w");
	 fsync(fileno(fp));
	 fclose(fp);
	}
	
	TRACE(DEBUG_CRITICAL,"Fichero de bloqueo escrito\n");

	pthread_mutex_lock(&boxBlockedLock);
	if (!boxBlocked)
	{
	 boxBlocked = 1;
	 pthread_mutex_unlock(&boxBlockedLock);
	
	 TRACE(DEBUG_CRITICAL,"caja no bloqueada linea 950\n");
	 	 	 
	 pthread_mutex_lock(&standByLock);
	 if (standByState==0)
	 {
	  TRACE(DEBUG_CRITICAL,"No standby\n");
	  pthread_mutex_unlock(&standByLock);
	 
	  pthread_mutex_lock(&stopPubLock);
	  stopPub = 1;
	  pthread_mutex_unlock(&stopPubLock);
  	   
	/*  if (ord!=NULL)
	  {
	   TRACE(DEBUG_CRITICAL,"ord!=NULL\n");
	   pthread_mutex_lock(&endStopPubLock);
	   while(endStopPub==0)	   
	   {
	   	TRACE(DEBUG_CRITICAL,"Esperando a que acabe la publicidad\n");
		pthread_mutex_unlock(&endStopPubLock);
		sleep(1);
	   }
	   endStopPub = 0;
	   pthread_mutex_unlock(&endStopPubLock);
	  }
	*/
	  pthread_mutex_lock(&stopMusicLock);
	  stopMusic = 1;
	  pthread_mutex_unlock(&stopMusicLock);

	  if (ord!=NULL)
	  {
	   pthread_mutex_lock(&endStopMusicLock);
	   while(endStopMusic==0)   
	   {
		pthread_mutex_unlock(&endStopMusicLock);
		
		pthread_mutex_lock(&pauseAudioLock);
		if (pauseAudioFlag)
		{
		 pthread_mutex_unlock(&pauseAudioLock);
		 pauseAudio(1);
		}
		pthread_mutex_unlock(&pauseAudioLock);
		
		sleep(1);
	   }
	   endStopMusic = 0;
	   pthread_mutex_unlock(&endStopMusicLock);
	  }
	 
	  pthread_mutex_lock(&volumeLock);
	  setRefVol();
	  pthread_mutex_unlock(&volumeLock);
	 }
	 pthread_mutex_unlock(&standByLock);
	 
	 pthread_mutex_lock(&iniFileAccessLock);
	 if (ord!=NULL) sendStop(config[4], ord);
	 else pthread_mutex_unlock(&iniFileAccessLock);
	}
	pthread_mutex_unlock(&boxBlockedLock);
} 

void procStart(char* ord)
{	
	struct stat st;
	
	if (stat(BLOCKFILE, &st)==0)
	 remove(BLOCKFILE);

#ifdef YUXING
	  if (mainThread == 0)
	    {
#endif

	 pthread_mutex_lock(&boxBlockedLock);
	 boxBlocked = 0;
	 pthread_mutex_unlock(&boxBlockedLock);
	 pthread_mutex_lock(&iniFileAccessLock);
	 sendStart(config[4], ord);	
	}
	
	pthread_mutex_lock(&boxBlockedLock);
	if (boxBlocked)
	{
	 boxBlocked = 0;
	 pthread_mutex_unlock(&boxBlockedLock);
	
	 
	 pthread_mutex_lock(&standByLock);
	 if (standByState == 0)
	 {
	  pthread_mutex_unlock(&standByLock);
	  
	  pthread_mutex_lock(&stopPubLock);
	  stopPub = 0;
	  pthread_mutex_unlock(&stopPubLock);
	
	  pthread_mutex_lock(&stopMusicLock);
	  stopMusic = 0;
	  pthread_mutex_unlock(&stopMusicLock);
	 }
	/* else febrero 2013
	 {
	  pthread_mutex_lock(&displayAccessLock);
	  showWelcomeMsg(version);
	  pthread_mutex_unlock(&displayAccessLock);
	 }*/
	 pthread_mutex_unlock(&standByLock);
	 
	 pthread_mutex_lock(&iniFileAccessLock);
	 sendStart(config[4], ord);	
	}
	pthread_mutex_unlock(&boxBlockedLock);	
}	 

//BY MB julio 2009. Procesamos la orden IDIOMA

void procIdioma(char* ord, char* key)
{
	int error = 1;

	//MB Marzo 2010
	struct tm pdh, connStartDownload ;
	time_t intps;
    char backOrd[128];
	//struct stat st;

	if (checkConnLog()) showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_WAIT,  5, 6);
	
	if ((connError=ftpConnect(NULL))) {
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		/*connError = 3;
		if (checkConnLog()) showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_ERROR);*///MB Marzo 2011
		pthread_exit(0);
	}

	//MB Marzo 2010
	intps = time(NULL);
	localtime_r(&intps, &pdh);
	connStartDownload.tm_isdst = pdh.tm_isdst;
	connStartDownload.tm_mday = pdh.tm_mday;
	connStartDownload.tm_mon = pdh.tm_mon;
	connStartDownload.tm_year = pdh.tm_year;
	connStartDownload.tm_min = pdh.tm_min;
	connStartDownload.tm_sec= pdh.tm_sec;
	connStartDownload.tm_hour = pdh.tm_hour;
    
  

	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);
	CaesarDecrypt(tmpStrA, 1);
	
	pthread_mutex_lock(&iniFileAccessLock);
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
	 	fixPath(config[configRR[configIndex]+10], tmpPath);//MB Mayo 2011 la ruta estaba fija
	 	pthread_mutex_unlock(&iniFileAccessLock);
	

	 	//if (FtpChdir(SRVMENDIR, netBuf))
		if (FtpChdir(tmpPath, netBuf))//MB Mayo 2011 la ruta estaba fija
	 	{
	  		pthread_mutex_lock(&iniFileAccessLock);
	  		snprintf(tmpStrB, 128, "MENSAJESHY.%s", ord);	  
	  		snprintf(tmpStrA, 128, "%s%s.new", LANGS, ord);
	  		pthread_mutex_unlock(&iniFileAccessLock);
	 
			if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
	  		{
			    TRACE(DEBUG_CRITICAL, "Descargando IDIOMA 1\n");
				ftpMode(); //MB Noviembre 2011 Modo ftp
	   			if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
				{
					
					//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
                    
                    
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;

					error = 0;
				}
	  		}
	  	}
	}
	else pthread_mutex_unlock(&iniFileAccessLock);
	
	ftpDisconnect();

	if (checkConnLog())
	{
	 	if (!error) showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_OK,  5, 6);
	 	else showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_ERROR,  5, 6);
	}
	
	TRACE(DEBUG_CRITICAL,"error: %i\n",error);
	
	if (!error)
	{
	 	if (checkFile(tmpStrA)==1)
	 	{
			toUpperString(ord);
			snprintf(tmpPath, 128, "%s%s", LANGS, ord);
			TRACE(DEBUG_CRITICAL,"Nuevo Nombre: %s\n",tmpPath);
			if (rename(tmpStrA, tmpPath)==0)
	  			{
					fflush(NULL);
					TRACE(DEBUG_CRITICAL,"Antes de parsear el nuevo fichero de idioma\n");
					leeConfIdioma();
					TRACE(DEBUG_CRITICAL,"Despues de parsear el nuevo fichero de idioma\n");
				    sendIdioma(config[4], ord, key, bandwidth);
					writeLogConexion("IDIOMA procesado", 1);
	  			}
			else if (checkConnLog())
			{
				showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_IDIOMA_ERR,  5, 6);
				//5.99C
				sendEntidad(config[4], "IDIOMA", ord, "ERROR",  error);
				sendIdiomaError(config[4], ord, key);//6.00 plat 338
				writeLog("errorftp#ERR-123", 1, 0);  // tarea 26 //6.00 plat 301
			}
		}
	}

	else
	{
		//5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		snprintf(backOrd, 128, "IDIOMA#%s#", serverOrderList[10].order, serverOrderList[10].keyCode);
		insertOrd(backOrd);
		sendIdiomaError(config[4], ord, key);//6.00 plat 338
		writeLogConexion("IDIOMA no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"IDIOMA no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}
		//5.99C
		sendEntidad(config[4], "IDIOMA", ord, "ERROR",  error);
	}
	TRACE(DEBUG_CRITICAL,"Salgo salgo\n");
}

//5.99c Procesamos la orden IDIOMA EN REGENPROG

int procIdiomaMd5(char* file, char* auxmd5)
{
	char bufpath[128];
	FILE *fpMd5;
	char commandMd[64];
	char langmd5[33];
	struct stat st;
	
	int error = 0;
	int i;

	snprintf(bufpath, 128, "%s/%s", PATH_LANGS, file);
	if (stat(bufpath, &st) == 0)
	{
		strcpy(commandMd, "md5sum ");
		strcat(commandMd, bufpath);
		strcat(commandMd, " > /root/CNF/md5lang");
		system(commandMd);
		
		if ((fpMd5 = fopen("/root/CNF/md5lang", "r")) != NULL)
		{ 
			fgets(langmd5, 33, fpMd5);
			
			fclose(fpMd5);
		}
		remove("/root/CNF/md5lang");
		TRACE(DEBUG_CRITICAL, "MD5 VALE archivo !!!!!!!!!!!!!!!!!!!! %s\n", langmd5);
		TRACE(DEBUG_CRITICAL, "MD5 VALE archivo version !!!!!!!!!!!!!!!!!!!! %s\n", auxmd5);
		i=strcmp(langmd5, auxmd5);
		TRACE(DEBUG_CRITICAL, "strcmp VALE  !!!!!!!!!!!!!!!!!!!! %d\n",i);

		if(strcmp(langmd5, auxmd5)==0)
		{
		TRACE(DEBUG_CRITICAL, "MD5 iguales\n");
		error = 1;
		sendEntidad(config[4], "IDIOMA", file, "MD5-OK", error);
		}
	}
	return error;

}
void downloadLang()
{
	//5.99c
	struct dirent *d;
	DIR *dir;
	
	int error = 0;
#ifdef YUXING
	char auxmd5spa[33]="761b9b48e55331a91f7e30a4c2604d76";
	char auxmd5eng[33]="103315452e12813e42dd0716e0a9f6a7";
	char auxmd5pt[33]="31a7dad37b0e4b037f5d1db49a3e2ef3";
#endif
	struct stat st;
	
	if (stat(BOOTLANGFILE, &st) == 0)
	{

#ifdef YUXING				
		error = procIdiomaMd5("MENSAJESHY.SPA", auxmd5spa);
#endif
		if(!error)
			error = procIdiomaSw("MENSAJESHY.SPA");
		else
			error = 0;

		if(!error)
		{
#ifdef YUXING
			error = procIdiomaMd5("MENSAJESHY.ENG", auxmd5eng);
#endif
			if(!error)
				error = procIdiomaSw("MENSAJESHY.ENG");
			else
				error = 0;
		}

		if(!error)
		{
#ifdef YUXING
			error = procIdiomaMd5("MENSAJESHY.PT", auxmd5pt);
#endif
			if(!error)
				error = procIdiomaSw("MENSAJESHY.PT");
			else
				error = 0; 
		}

		if(!error)
		{
		TRACE(DEBUG_CRITICAL,"Salgo salgo1\n");
	
			dir = opendir(PATH_LANGS);
			while( (d = readdir(dir)) != NULL){
		TRACE(DEBUG_CRITICAL,"Salgo salgo5\n");
			if((strncmp(d->d_name, "MENSAJESHY.SPA", 14) != 0)&&(strncmp(d->d_name, "MENSAJESHY.ENG", 14) != 0)&&(strncmp(d->d_name, "MENSAJESHY.PT", 13) != 0))
			{
				TRACE(DEBUG_CRITICAL,"Salgo salgo2\n");
			  if((strncmp(d->d_name, "MENSAJESHY.", 11) == 0) && (strlen(d->d_name) <= 14)){
				  TRACE(DEBUG_CRITICAL,"Salgo salgo3\n");
				  error = procIdiomaSw(d->d_name);
			 
			  }
			 
			}
			}
			TRACE(DEBUG_CRITICAL,"Salgo salgo4\n");
			closedir(dir);
			TRACE(DEBUG_CRITICAL,"Salgo salgo4\n");
		}

		if(!error)
		{
		
			sendEntidad(config[4], "REGENPROG", "IDIOMA", "OK",  error);
			remove(BOOTLANGFILE);

		}

			
	}
	
}

int procIdiomaSw(char* ord)
{
	int error = 1;

	
	struct tm pdh, connStartDownload;
	time_t intps;
#ifdef YUXING
	char auxmd5spa[33]="761b9b48e55331a91f7e30a4c2604d76";
	char auxmd5eng[33]="103315452e12813e42dd0716e0a9f6a7";
	char auxmd5pt[33]="31a7dad37b0e4b037f5d1db49a3e2ef3";
#endif

	if (checkConnLog()) showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_WAIT, 5, 6);
	
	if ((connError=ftpConnect(NULL))) {
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		/*connError = 3;
		if (checkConnLog()) showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_ERROR);*///MB Marzo 2011
		pthread_exit(0);
	}

	//MB Marzo 2010
	intps = time(NULL);
	localtime_r(&intps, &pdh);
	connStartDownload.tm_isdst = pdh.tm_isdst;
	connStartDownload.tm_mday = pdh.tm_mday;
	connStartDownload.tm_mon = pdh.tm_mon;
	connStartDownload.tm_year = pdh.tm_year;
	connStartDownload.tm_min = pdh.tm_min;
	connStartDownload.tm_sec= pdh.tm_sec;
	connStartDownload.tm_hour = pdh.tm_hour;


	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);
	CaesarDecrypt(tmpStrA, 1);
	
	pthread_mutex_lock(&iniFileAccessLock);
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
	 	fixPath(config[configRR[configIndex]+10], tmpPath);//MB Mayo 2011 la ruta estaba fija
	 	pthread_mutex_unlock(&iniFileAccessLock);
	 	//if (FtpChdir(SRVMENDIR, netBuf))
		if (FtpChdir(tmpPath, netBuf))//MB Mayo 2011 la ruta estaba fija
	 	{
	  		pthread_mutex_lock(&iniFileAccessLock);
	  		snprintf(tmpStrB, 128, ord);	  
	  		snprintf(tmpStrA, 128, "%s.new", ord);
	  		pthread_mutex_unlock(&iniFileAccessLock);
	 
			if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
	  		{
			    TRACE(DEBUG_CRITICAL, "Descargando IDIOMA 1\n");
				ftpMode(); //MB Noviembre 2011 Modo ftp
	   			if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
				{
					
					//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;

					error = 0;
				}
	  		}
	  	}
	}
	else pthread_mutex_unlock(&iniFileAccessLock);
	
	ftpDisconnect();

	if (checkConnLog())
	{
	 	if (!error) showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_OK, 5, 6);
	 	else showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_ERROR, 5, 6);
	}
	
	TRACE(DEBUG_CRITICAL,"error: %i\n",error);
	
	if (!error)
	{
	 	if (checkFile(tmpStrA)==1)
	 	{
#ifdef YUXING	
		if(strcmp(ord, "MENSAJESHY.SPA")==0)
			error = procIdiomaMd5("MENSAJESHY.SPA.new", auxmd5spa);
		else if(strcmp(ord, "MENSAJESHY.ENG")==0)
			error = procIdiomaMd5("MENSAJESHY.ENG.new", auxmd5eng);
		else if(strcmp(ord, "MENSAJESHY.PT")==0)
			error = procIdiomaMd5("MENSAJESHY.PT.new", auxmd5pt);
		if(!error)
		{
			remove(tmpStrA);
			sendEntidad(config[4], "IDIOMA", ord, "MD5-ERROR", error);
			return 1;
		}
#endif
			snprintf(tmpPath, 128, "%s/%s", PATH_LANGS, ord);
			TRACE(DEBUG_CRITICAL,"Nuevo Nombre: %s\n",tmpPath);
			if (rename(tmpStrA, tmpPath)==0)
	  			{
					fflush(NULL);
					TRACE(DEBUG_CRITICAL,"Antes de parsear el nuevo fichero de idioma\n");
					leeConfIdioma();
					TRACE(DEBUG_CRITICAL,"Despues de parsear el nuevo fichero de idioma\n");
				    sendEntidad(config[4], "IDIOMA", ord, "DOWNLOAD", bandwidth);
					writeLogConexion("IDIOMA procesado", 1);
					error = 0;
	  			}
			else if (checkConnLog())
			{
				writeLog("errorftp#ERR-123", 1, 0);  // tarea 26 //6.00 plat 301
				showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_IDIOMA_ERR, 5, 6);
				//5.99C
				sendEntidad(config[4], "IDIOMA", ord, "ERROR", error);
			}
		}
		else
		{
			error = 1;
		}
	}

	else
	{
		//MB octubre 2009 para saber que se ha procesado correctamente
		
		writeLogConexion("IDIOMA no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"IDIOMA no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}
		//5.99C
		sendEntidad(config[4], "IDIOMA", ord, "ERROR", error);
		writeLog("errorftp#ERR-123", 1, 0);  // tarea 26 //6.00 plat 301
		if (checkConnLog()) showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_IDIOMA_ERR, 5, 6);
	}
	TRACE(DEBUG_CRITICAL,"Salgo salgo\n");
	return error;
}



//Procesa fichero de horario de canales BY MB julio 2009

void procHorariosCanal(char* ord)
{
	//TRACE(DEBUG_CRITICAL,"Dentro de horarios canal!!!!!!!!!!!!!!!!!!!!!!!!!\n");
	int error = 1;
	//MB Enero 2010 borramos My.can.new
	struct stat st;	
	struct tm hora_tm;
	char backFile[128];
	char backOrd[128];
	//MB Marzo 2010
	struct tm pdh, connStartDownload;
	time_t intps;
    
	
	if (stat(CANFILETMP, &st)!=-1)
	{
		remove(CANFILETMP);
		//TRACE(DEBUG_CRITICAL,"borramos CANFILETMP\n");
	}
	
	// Plat 658 6.00
	time(&intps);
	localtime_r(&intps, &hora_tm);

	sprintf(backFile, "%s/bk_%s_%02d%02d%d%02d%02d%02d.can", BACKDIR, config[4],hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec);
	TRACE(DEBUG_CRITICAL,"COPIAMOS %s\n", backFile);
	cpFile(CANFILE, backFile);

	if (checkConnLog()) showMessage(-1, 0, MSG_DESC_CAN, MSG_WAIT,  5, 6);/////horarios
		
	if ((connError=ftpConnect(NULL))) {
		if (registrando) return;
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		//connError = 3;
		//if (checkConnLog()) showMessage(-1, 0, MSG_DESC_CAN, MSG_ERROR);/////horarios MB Abril 2011
		pthread_exit(0);
	}

	//MB Marzo 2010
	intps = time(NULL);
	localtime_r(&intps, &pdh);
	connStartDownload.tm_isdst = pdh.tm_isdst;
	connStartDownload.tm_mday = pdh.tm_mday;
	connStartDownload.tm_mon = pdh.tm_mon;
	connStartDownload.tm_year = pdh.tm_year;
	connStartDownload.tm_min = pdh.tm_min;
	connStartDownload.tm_sec= pdh.tm_sec;
	connStartDownload.tm_hour = pdh.tm_hour;
    
   

	
	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);

	CaesarDecrypt(tmpStrA, 1);
	
	pthread_mutex_lock(&iniFileAccessLock);
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
	 fixPath(config[configRR[configIndex]+9], tmpPath);//MB Mayo 2011 la ruta estaba fija
	 pthread_mutex_unlock(&iniFileAccessLock);
    
	 //if (FtpChdir(SRVCANDIR, netBuf))
     if (FtpChdir(tmpPath, netBuf))//MB Mayo 2011 la ruta estaba fija
	 {
	  
	  pthread_mutex_lock(&iniFileAccessLock);
	  snprintf(tmpStrB, 128, "%s.CAN", config[4]);	  
	  snprintf(tmpStrA, 128, "%s.new", CANFILE);
	  pthread_mutex_unlock(&iniFileAccessLock);
	  //unlink(tmpStrA);
	 
	  if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
	  {
	   ftpMode(); //MB Noviembre 2011 Modo ftp	   
	   if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
	   {
		   //MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
          
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;

		   error = 0;
	   }
	  }
	  else 
	  {
		  
	   pthread_mutex_lock(&iniFileAccessLock);
	   snprintf(tmpStrB, 128, "%s.can", config[4]);	  
	   pthread_mutex_unlock(&iniFileAccessLock);
	   if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
	   {
		ftpMode(); //MB Noviembre 2011 Modo ftp  
		if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))==1)
		{
			//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
            
       
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;
					
		 error = 0;	  
		}
	   }
	  }
	  
	 }
	}
	else
	 pthread_mutex_unlock(&iniFileAccessLock);

	ftpDisconnect();	

	if (checkConnLog())
	{
	 if (!error) showMessage(-1, 0, MSG_DESC_CAN, MSG_OK,  5, 6);//horarios
	 else showMessage(-1, 0, MSG_DESC_CAN, MSG_ERROR,  5, 6);//Horarios
	}
	
	if (!error)
	{
	 
	 //if ((parseCanFile(tmpStrA, 0)) != 1)
	 if ((parseCanFile(tmpStrA, 1)) > 0)
	 {
	   
	   pthread_mutex_lock(&chnFileAccessLock);
	   rename(tmpStrA, CANFILE);
	  
	   pthread_mutex_lock(&iniFileAccessLock);
	   sendHorariosCanal(config[4], ord, bandwidth);
	   writeLogConexion("HORARIOSCANAL procesado", 1);
	   pthread_mutex_unlock(&iniFileAccessLock);
	 }
	 else
	 {		 
	   pthread_mutex_lock(&iniFileAccessLock);
	   sendErrorHorariosCanal(config[4], ord);
	   pthread_mutex_unlock(&iniFileAccessLock);

	   //5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		snprintf(backOrd, 128, "%s#%s", serverOrderList[11].order, serverOrderList[11].keyCode);
		insertOrd(backOrd);
		error = 1;
		TRACE(DEBUG_CRITICAL,"ANTHorarioscanal1 no procesada borramos .new/////\n");
		if (stat(tmpStrA, &st)!=-1)
		{TRACE(DEBUG_CRITICAL,"Horarioscanal1 no procesada borramos .new/////\n");
			remove(tmpStrA);
		}
		TRACE(DEBUG_CRITICAL,"DESHorarioscanal1 no procesada borramos .new/////\n");
	 }

	 pthread_mutex_unlock(&chnFileAccessLock);

	 if (!error)
	 {


#ifdef YUXING
	 if (canThread != 0)
	 //{
#endif

		{
		pthread_mutex_lock(&boxBlockedLock);
		if (!boxBlocked)
		{//
		  pthread_mutex_lock(&stopCanLock);
		  //stopCan = 1;
		  deleteCanEventList();
		  deleteCanList();
		  
		  //6.00
		  TRACE(DEBUG_CRITICAL,"LANZAMOS HORARIOSSSSSSSSSS CAN  NEWWWWWWW\n");
		  changeChannelHour = 0;
		  errorDisp = parseCanFile(CANFILE, 0);
		  generateCanEventList();

		  first=1;
		  TRACE(DEBUG_CRITICAL,"LANZAMOS HORARIOSSSSSSSSSS2 CAN  NEWWWWWWW\n");
		  sleep(5);
		  if(!errorDisp)
		  {
			TRACE(DEBUG_CRITICAL, "LANZAMOS HORARIOSSSSSSSSSS3 CAN \n");
			changeChannelHour = 1;
			generateChangeChannel = 1;

		 }
		  pthread_mutex_unlock(&stopCanLock);
			
		}

		pthread_mutex_unlock(&boxBlockedLock);
		

	 }
 		
	  else
	   pthread_mutex_unlock(&chnFileAccessLock);
	}

	}

	else
	{
		//5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		snprintf(backOrd, 128, "%s#%s", serverOrderList[11].order, serverOrderList[11].keyCode);
		insertOrd(backOrd);
		//MB Enero 2010 borramos My.cor.new
		if (stat(tmpStrA, &st)!=-1)
			remove(tmpStrA);
		TRACE(DEBUG_CRITICAL,"Horarioscanal2 no procesada borramos .new/////\n");
		writeLogConexion("HORARIOSCANAL no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"HORARIOSCANAL no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}
	}
}

//MB Febrero 2010 para subir my.ini al servidor

void procGetIni(char* ord)
{
	int error = 1;
	char cnfIni[128];
	char backOrd[128];
	snprintf(cnfIni, 128, "%s", CFGFILE);
	TRACE(DEBUG_CRITICAL,"!!!!!!!!!!config es %s\n",cnfIni);
	if (checkFile(cnfIni)==1)
	{
		pthread_mutex_lock(&iniFileAccessLock);
		snprintf(tmpStrB, 128, "%s.ini", config[4]);
		TRACE(DEBUG_CRITICAL,"tmpStrB es %s\n",tmpStrB);
		pthread_mutex_unlock(&iniFileAccessLock);

		if ((connError=ftpConnect(NULL))) {
			if (registrando) return;
			pthread_mutex_lock(&endConnWorkLock);
			endConnWork = 1;
			pthread_mutex_unlock(&endConnWorkLock);
			TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			//connError = 3;//MB Abril 2011
			pthread_exit(0);
		}

		pthread_mutex_lock(&iniFileAccessLock);
		//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
		strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
		pthread_mutex_unlock(&iniFileAccessLock);
		CaesarDecrypt(tmpStrA, 1);
	
		pthread_mutex_lock(&iniFileAccessLock);
		//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
		if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token	
			{
				fixPath(config[configRR[configIndex]+12], tmpPath);//MB Mayo 2011 la ruta estaba fija
				pthread_mutex_unlock(&iniFileAccessLock);
				
				//if (FtpChdir(SRVUPLOADCNF, netBuf))
				if (FtpChdir(tmpPath, netBuf))//MB Mayo 2011 la ruta estaba fija
				{
					pthread_mutex_lock(&logFileAccessLock);
					TRACE(DEBUG_CRITICAL,"!!!!!!!!!!config es %s\n",cnfIni);
					ftpMode();
					if ((FtpPut(cnfIni, tmpStrB, FTPLIB_TEXT, netBuf))==1)
					{
						if (error == 1) error = 0;
						TRACE(DEBUG_CRITICAL,"PUT INI %s\n",cnfIni);
					}
					pthread_mutex_unlock(&logFileAccessLock); 
				}
			}
			else pthread_mutex_unlock(&iniFileAccessLock);

			ftpDisconnect();
			usleep(FTPKEEPALIVE);
	}

	if (!error)
	{
		TRACE(DEBUG_CRITICAL,"Se va a enviar la trama UDP de GetIni");
		//sendGetINI(NULL, config[4]); MB junio 2011
		sendGetIniOrd(config[4], ord);
		writeLogConexion("GETINI procesado", 1);
	}

	else
	{
		//5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		snprintf(backOrd, 128, "%s#%s", serverOrderList[1].order, serverOrderList[1].keyCode);
		insertOrd(backOrd);
		writeLogConexion("GETINI no procesado", 1);
		sendGetIniOrdError(config[4], ord);//6.00 plat 338
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"GETINI no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}
	}
}



//MB Octubre 2010 procesa purgadomp3

void procPurgadoMp3(char* ord)
{
	int error = 0;
	char backOrd[128];
	pthread_mutex_lock(&purgeLock);
	
	showMessage(-1, 0, MSG_PROCESANDO, MSG_PURGADO,  5, 6);
	
	error = clearNoProgFilesT(ord);

	if (error)
	{
		TRACE(DEBUG_CRITICAL,"Se va a enviar la trama UDP de Purgadomp3");
		
		if (haveRegenprog)
		{
			pthread_mutex_lock(&iniFileAccessLock);
			sendPurgadoMp3(config[4], ord);
			writeLogConexion("PURGADOMP3 procesado", 1);
			pthread_mutex_unlock(&iniFileAccessLock);
		}
		havePurgadoMp3 = 1;
	}

	else
	{
		//5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		snprintf(backOrd, 128, "%s#%s", serverOrderList[12].order, serverOrderList[12].keyCode);
		insertOrd(backOrd);
		writeLogConexion("PURGADOMP3 no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"PURGADOMP3 no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}
	}

	pthread_mutex_unlock(&purgeLock);
}

//MB Septiembre 2011 para subir file al servidor

void procGetF(char *ord, char *patchName, char *fileName)
{
	int error = 1;
	char filePut[128];
	char backOrd[128];
	snprintf(filePut, 128, "%s%s", HDMP, patchName);
	TRACE(DEBUG_CRITICAL,"!!!!!!!!!!config es %s\n",filePut);
	TRACE(DEBUG_CRITICAL,"!!!!!!!!!!fileName es %s\n",fileName);
	if (checkFile(filePut)==1)
	{
		TRACE(DEBUG_CRITICAL,"!!!!!!!!!dsdsdsdsdsd\n");
		pthread_mutex_lock(&iniFileAccessLock);
		snprintf(tmpStrB, 128, "%s.%s", config[4], fileName);
		TRACE(DEBUG_CRITICAL,"tmpStrB es %s\n",tmpStrB);
		pthread_mutex_unlock(&iniFileAccessLock);

		if ((connError=ftpConnect(NULL))) {
			if (registrando) return;
			pthread_mutex_lock(&endConnWorkLock);
			endConnWork = 1;
			pthread_mutex_unlock(&endConnWorkLock);
			TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			//connError = 3;//MB Abril 2011
			pthread_exit(0);
		}

		pthread_mutex_lock(&iniFileAccessLock);
		strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
		pthread_mutex_unlock(&iniFileAccessLock);
		CaesarDecrypt(tmpStrA, 1);
	
		pthread_mutex_lock(&iniFileAccessLock);
		if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
			{
				//Aqui para ruta que nos digan en carpeta
				fixPath(config[configRR[configIndex]+13], tmpPath);//MB Mayo 2011 la ruta estaba fija
				pthread_mutex_unlock(&iniFileAccessLock);
				
				//if (FtpChdir(SRVUPLOADCNF, netBuf))
				if (FtpChdir(tmpPath, netBuf))//MB Mayo 2011 la ruta estaba fija
				{
					pthread_mutex_lock(&logFileAccessLock);
					TRACE(DEBUG_CRITICAL,"!!!!!!!!!!config es %s\n",filePut);
					ftpMode();
					if ((FtpPut(filePut, tmpStrB, FTPLIB_TEXT, netBuf))==1)
					{
						error = 0;
						TRACE(DEBUG_CRITICAL,"PUT FILE %s\n",filePut);
					}
					pthread_mutex_unlock(&logFileAccessLock); 
				}
			}
			else pthread_mutex_unlock(&iniFileAccessLock);

			ftpDisconnect();
			usleep(FTPKEEPALIVE);
	}

	if (!error)
	{
		TRACE(DEBUG_CRITICAL,"Se va a enviar la trama UDP de Get");
		//sendGetINI(NULL, config[4]); MB junio 2011
		sendGet(config[4], fileName, ord);
		writeLogConexion("GETGENERICO procesado", 1);
	}

	else
	{
		//5.99X plat 683 insertamos orden back
		deleteOrd = 0;
		snprintf(backOrd, 128, "%s#%s", serverOrderList[2].order, serverOrderList[2].keyCode);
		insertOrd(backOrd);
		writeLogConexion("GETGENERICO no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"GETGENERICO no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}
	}
}

void procReboot(char* ord)
{	

	 sendRebootOrd(config[4], ord);		
	 sync();
	 system("reboot");
	
}

int processOrdFile(char *file, char *ftp, char *udp, char *serial)
{
	FILE *fp;
	char lineBuffer[FILEBUFFSIZE], *ptr, *tmpBuffer, *result, nSerie[7], fileGet[32];
	int i, j, lineCounter, padCount; //padCountMd5;
	
	TRACE(DEBUG_CRITICAL,"Inicio de ProcessOrdFile\n");
	writeLogHilo(DEBUG_CRITICAL,"Inicio de ProcessOrdFile\n");
	
	serverOrderCount = 0;
	configIndex = -1;
	if (file==NULL)
	{
		pthread_mutex_lock(&iniFileAccessLock);
		strncpy(nSerie, config[4], 6);
		pthread_mutex_unlock(&iniFileAccessLock);
		nSerie[6] = '\0';
		snprintf(tmpStrA, 128, "%s%s.ord", ordDir, nSerie);
	}
	else
	{
		strncpy(nSerie, serial, 6);
		nSerie[6] = '\0';
		snprintf(tmpStrA, 128, "%s%s.ord", ordDir, nSerie);
	}
	
	fp = fopen(tmpStrA, "r");
	if (fp!=NULL)
	{
		for(i=0;i<SERVERORDERS;i++)
		{
			memset(&serverOrderList[i], '\0', sizeof(ServerOrder));
			serverOrderList[i].mustProcess = 0;
		}
	
		while(readLine(fp, lineBuffer, &lineCounter, NULL)>0)
		{
		  TRACE(DEBUG_CRITICAL, "Linea del ORD: -> %s\n", lineBuffer);
			for(i=0;i<SERVERORDERS;i++)
			{
				if (((ptr = strstr(lineBuffer, serverOrders[i]))!=NULL) && (ptr == &lineBuffer[0]))
				{
					padCount = 0;
					for(j=0;j<strlen(lineBuffer);j++)
					{
						if (lineBuffer[j]=='#') padCount++;
						//if (lineBuffer[j]=='&') padCountMd5++;
					}
	
					if (padCount==1)
					{
						result = strtok_rr(lineBuffer, '#', &tmpBuffer);
						result = strtok_rr(NULL, '#', &tmpBuffer);
						if ((result!=NULL) && (strlen(result)>0))
						{
							serverOrderList[i].mustProcess = 1;
							strncpy(serverOrderList[i].order, serverOrders[i], strlen(serverOrders[i]));
							serverOrderList[i].order[strlen(serverOrders[i])] = '\0';
							strncpy(serverOrderList[i].keyCode, result, 16);
							serverOrderList[i].keyCode[strlen(serverOrderList[i].keyCode)-1] = '\0';
						}
						if (i==13)//MB octubre 2011 i pasa a valer 12
						{
							serverOrderList[i].mds[0] = '\0' ;
							//TRACE(DEBUG_CRITICAL, "Tamaño de auxMds VALE  %s\n", strlen(serverOrderList[i].mds));
							serverOrderList[i].mdc[0] = '\0' ;
							//TRACE(DEBUG_CRITICAL, "Tamaño de auxMdc VALE  %s\n", strlen(serverOrderList[i].mdc));
							serverOrderList[i].mdp[0] = '\0';
							//TRACE(DEBUG_CRITICAL, "Tamaño de auxMdp VALE  %s\n", strlen(serverOrderList[i].mdp));

							haveRegenprog = 1;//MB Octubre 2010 para indicar al purgado que debe realizar otra orden

						}
						//5.99A
						if (i==5)
						{
							serverOrderList[i].mds[0] = '\0' ;
						}
					}
					//5.99A MD5 COR
					else if ((padCount==2) && (i==5))
					{
						TRACE(DEBUG_CRITICAL, "Recibida orden Base musical\n");
						result = strtok_rr(lineBuffer, '#', &tmpBuffer);
						result = strtok_rr(NULL, '#', &tmpBuffer);
						
						TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
						
					
						if ((result!=NULL) && (strlen(result)>0))//Tenemos la orden
						{
							serverOrderList[i].mustProcess = 1;
							strncpy(serverOrderList[i].order, serverOrders[i], strlen(serverOrders[i]));
							serverOrderList[i].order[strlen(serverOrders[i])] = '\0';
							strncpy(serverOrderList[i].keyCode, result, 15);
							serverOrderList[i].keyCode[strlen(serverOrderList[i].keyCode)+1] = '\0';
						
							result = strtok_rr(NULL, '#', &tmpBuffer);
                            TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
							
							if ((result!=NULL) && (strlen(result)>0))
							{
								strncpy(serverOrderList[i].mds, result, 32);
								serverOrderList[i].mds[strlen(serverOrderList[i].mds)+1] = '\0';
								TRACE(DEBUG_CRITICAL, "auxMdc VALE  %s\n", serverOrderList[i].mds);
							}
						}
						
					}
					else if ((padCount==2) && (i==6))//MB Septiembre 2011 i=5 antes 4
					{
						//TRACE(DEBUG_CRITICAL, "PadCount: %d\n",padCount);
						result = strtok_rr(lineBuffer, '#', &tmpBuffer);
						result = strtok_rr(NULL, '#', &tmpBuffer);
						if ((result!=NULL) && (strlen(result)>0))//Tenemos la orden
						{
													
								serverOrderList[i].mustProcess = 0;
								strncpy(serverOrderList[i].auxArg, result, 25);
								serverOrderList[i].auxArg[strlen(serverOrderList[i].auxArg)+1] = '\0';
								TRACE(DEBUG_CRITICAL,"Vamos a eliminar: %s", serverOrderList[i].auxArg);
								result = strtok_rr(NULL, '#', &tmpBuffer);
								 TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
								if ((result!=NULL) && (strlen(result)>0))
								{
								strncpy(serverOrderList[i].keyCode, result, 16);
								serverOrderList[i].keyCode[strlen(serverOrderList[i].keyCode)-1] = '\0';
								procDelete(serverOrderList[i].keyCode, serverOrderList[i].auxArg,0);//MB Noviembre 2011
								}
							
						}
							
					}
					//By MB Julio 2009. Para buscar orden de idioma
					else if ((padCount==2) && (i==10))//MB Septiembre 2011 i=9 antes 8
					{
						TRACE(DEBUG_CRITICAL, "Recibida orden de descarga de idioma\n");
						result = strtok_rr(lineBuffer, '#', &tmpBuffer);
						result = strtok_rr(NULL, '#', &tmpBuffer);
						TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
						if ((result!=NULL) && (strlen(result)>0))//Tenemos la orden
						{
							serverOrderList[i].mustProcess = 1;
							strncpy(serverOrderList[i].order, result, 4);
							serverOrderList[i].order[strlen(serverOrderList[i].order)+1] = '\0';
							TRACE(DEBUG_CRITICAL,"Vamos a descargar el idioma: %s\n", serverOrderList[i].order);
							
							
							result = strtok_rr(NULL, '#', &tmpBuffer);
                            TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
							if ((result!=NULL) && (strlen(result)>0))
							{
								strncpy(serverOrderList[i].keyCode, result, 16);
								serverOrderList[i].keyCode[strlen(serverOrderList[i].keyCode)-1] = '\0';
								//procIdioma(serverOrderList[i].order, serverOrderList[i].keyCode);
							}
						}
					}

					//MB Septiembre 2011
					else if ((padCount==3) && (i==2))
					{
						//TRACE(DEBUG_CRITICAL, "PadCount: %d\n",padCount);
						result = strtok_rr(lineBuffer, '#', &tmpBuffer);
						result = strtok_rr(NULL, '#', &tmpBuffer);
						if ((result!=NULL) && (strlen(result)>0))//Tenemos la orden
						{
													
								serverOrderList[i].mustProcess = 1;
								strncpy(serverOrderList[i].mds, result, 25);
								serverOrderList[i].mds[strlen(serverOrderList[i].mds)+1] = '\0';
								strcat(serverOrderList[i].mds, "/");
	
								result = strtok_rr(NULL, '#', &tmpBuffer);
								TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
								strncpy(serverOrderList[i].mdc, result, 32);
								serverOrderList[i].mdc[strlen(serverOrderList[i].mdc)+1] = '\0';
								strncpy(fileGet, serverOrderList[i].mdc, 32);
								fileGet[strlen(fileGet)+1] = '\0';
								TRACE(DEBUG_CRITICAL, "auxMdc VALE  %s\n", serverOrderList[i].mdc);
								if ((result!=NULL) && (strlen(result)>0))
								{
								strcat(serverOrderList[i].mds, result);
								serverOrderList[i].mds[strlen(serverOrderList[i].mds)+1] = '\0';
								TRACE(DEBUG_CRITICAL,"Vamos a eliminar: %s\n", serverOrderList[i].mds);
								//strcat(serverOrderList[i].mds, "/");
								result = strtok_rr(NULL, '#', &tmpBuffer);
								TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
								if ((result!=NULL) && (strlen(result)>0))
								{
								strncpy(serverOrderList[i].keyCode, result, 16);
								serverOrderList[i].keyCode[strlen(serverOrderList[i].keyCode)-1] = '\0';
								}
								}
								
							TRACE(DEBUG_CRITICAL,"!!!!!!!!!!fileName es %s\n", serverOrderList[i].mdc);
							TRACE(DEBUG_CRITICAL,"!!!!!!!!!!fileName es %s\n", fileGet);
							strncpy(serverOrderList[i].mdc, fileGet, 32);
							serverOrderList[i].mdc[strlen(serverOrderList[i].mds)+1] = '\0';
							TRACE(DEBUG_CRITICAL,"!!!!!!!!!!fileName es %s\n", serverOrderList[i].mds);
							TRACE(DEBUG_CRITICAL,"path: %s\n", serverOrderList[i].mds);
						}
							
					}

					else if ((padCount==3) && (i==6))// MB Septiembre 2011 
					{
						//TRACE(DEBUG_CRITICAL, "PadCount: %d\n",padCount);
						result = strtok_rr(lineBuffer, '#', &tmpBuffer);
						result = strtok_rr(NULL, '#', &tmpBuffer);
						if ((result!=NULL) && (strlen(result)>0))//Tenemos la orden
						{
								//Pendiente de revision					
								serverOrderList[i].mustProcess = 0;
								strncpy(serverOrderList[i].auxArg, result, 25);
								serverOrderList[i].auxArg[strlen(serverOrderList[i].auxArg)+1] = '\0';
								strcat(serverOrderList[i].auxArg, "/");
								TRACE(DEBUG_CRITICAL,"Vamos a eliminar: %s\n", serverOrderList[i].auxArg);
								result = strtok_rr(NULL, '#', &tmpBuffer);
								 TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
								if ((result!=NULL) && (strlen(result)>0))
								{
								strcat(serverOrderList[i].auxArg, result);
								serverOrderList[i].auxArg[strlen(serverOrderList[i].auxArg)+1] = '\0';
								//strcat(serverOrderList[i].auxArg, "/");
								result = strtok_rr(NULL, '#', &tmpBuffer);
								TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
								if ((result!=NULL) && (strlen(result)>0))
								{
								strncpy(serverOrderList[i].keyCode, result, 16);
								serverOrderList[i].keyCode[strlen(serverOrderList[i].keyCode)-1] = '\0';
		
								procDelete(serverOrderList[i].keyCode, serverOrderList[i].auxArg, 1);//MB Septiembre 2011
								}
								}

							
						}
							
					}


					//MB Marzo 2010 incluimos md5
					else if ((padCount==4) && (i==13))//MB octubre 2010 i pasa a valer 11
					{
						TRACE(DEBUG_CRITICAL, "Recibida orden regenProc\n");
						result = strtok_rr(lineBuffer, '#', &tmpBuffer);
						result = strtok_rr(NULL, '#', &tmpBuffer);
						
						TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
						TRACE(DEBUG_CRITICAL, "tmp: %s\n",tmpBuffer);
						haveRegenprog = 1;
						if ((result!=NULL) && (strlen(result)>0))//Tenemos la orden
						{
							/*serverOrderList[i].mustProcess = 1;
							strncpy(serverOrderList[i].order, result, 9);
							serverOrderList[i].order[strlen(serverOrderList[i].order)+1] = '\0';
							TRACE(DEBUG_CRITICAL,"Vamos a descargar el sw: %s\n", serverOrderList[i].order);*/

							serverOrderList[i].mustProcess = 1;
							strncpy(serverOrderList[i].order, serverOrders[i], strlen(serverOrders[i]));
							serverOrderList[i].order[strlen(serverOrders[i])] = '\0';
							strncpy(serverOrderList[i].keyCode, result, 13);
							serverOrderList[i].keyCode[strlen(serverOrderList[i].keyCode)+1] = '\0';
							
							//result = strtok_rr(NULL, '#', &tmpBuffer);
							result = strtok_rr(NULL, '#', &tmpBuffer);
                            TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
							TRACE(DEBUG_CRITICAL, "tmp: %s\n",tmpBuffer);
							if ((result!=NULL) && (strlen(result)>0))
							{
								strncpy(serverOrderList[i].mds, result, 32);
								serverOrderList[i].mds[strlen(serverOrderList[i].mds)+1] = '\0';
								TRACE(DEBUG_CRITICAL, "auxMdc VALE  %s\n", serverOrderList[i].mds);
							}
							
							
							result = strtok_rr(NULL, '#', &tmpBuffer);
                            TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
							TRACE(DEBUG_CRITICAL, "tmp: %s\n",tmpBuffer);
							if ((result!=NULL) && (strlen(result)>0))
							{
								strncpy(serverOrderList[i].mdc, result, 32);
								serverOrderList[i].mdc[strlen(serverOrderList[i].mdc)+1] = '\0';
								TRACE(DEBUG_CRITICAL, "auxMdc VALE  %s\n", serverOrderList[i].mdc);
							}
							
							//result = tmpBuffer;
							result = strtok_rr(NULL, '#', &tmpBuffer);
                            TRACE(DEBUG_CRITICAL, "Result: %s\n",result);
							TRACE(DEBUG_CRITICAL, "tmp: %s\n",tmpBuffer);
							if ((result!=NULL) && (strlen(result)>0))
							{
								TRACE(DEBUG_CRITICAL, "auxMdc VALE  %s\n", serverOrderList[i].mdc);
								strncpy(serverOrderList[i].mdp, result, 32);
								serverOrderList[i].mdp[strlen(serverOrderList[i].mdp)+1] = '\0';
								TRACE(DEBUG_CRITICAL, "auxMdp VALE  %s\n", serverOrderList[i].mdp);
								TRACE(DEBUG_CRITICAL, "auxMdc VALE  %s\n", serverOrderList[i].mdc);
							}
						}
					}
	
					break;
				}
			}
			usleep(FTPKEEPALIVE);
		}
	
		fclose(fp);
	
		snprintf(tmpStrA, 128, "%s%s.ord", ordDir, nSerie);
		remove(tmpStrA);
	}

	Semaforolog(ORDENESLOG, "Inicio procesado de ordenes\n");

	//MB Abril 2010
	if(debugOn)
	{
		strcpy(msgDebug,"Inicio procesado de ordenes");
		sendDebug(NULL, config[4],msgDebug);
	}

	for(i=0;i<SERVERORDERS;i++)
	{
		if (serverOrderList[i].mustProcess)
		{
			switch(i)
			{
				case 0:
				        TRACE(DEBUG_CRITICAL, "Procesando FICHINI\n");
					writeLogConexion("Procesando FICHINI", 1);
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando FICHINI");
						sendDebug(NULL, config[4],msgDebug);
					}
				  
					if (file==NULL) procFichini(serverOrderList[i].keyCode);
					else
					{      
					     TRACE(DEBUG_CRITICAL, "Procesando FICHINI - REG\n");
						//MB Abril 2010
						 if(debugOn)
						 {
							strcpy(msgDebug,"Procesando FICHINI - REG");
							sendDebug(NULL, config[4],msgDebug);
						 }
						 if (procFichiniReg(serverOrderList[i].keyCode, ftp, udp, serial)) return 1;
					}
					Semaforolog(ORDENESLOG, "Proceso FICHINI\n");
				break;

				case 1://MB Febrero 2010
					writeLogConexion("Procesando GETINI", 1);
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando GETINI");
						sendDebug(NULL, config[4],msgDebug);
					}
					procGetIni(serverOrderList[i].keyCode);
					Semaforolog(ORDENESLOG,"Proceso GETINI\n");
				break;

				case 2://MB Septiembre 2011
					writeLogConexion("Procesando GET", 1);
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando GET");
						sendDebug(NULL, config[4],msgDebug);
					}
					TRACE(DEBUG_CRITICAL,"!!!!!!!!!!fileName es %s\n", serverOrderList[i].mds);
					procGetF(serverOrderList[i].keyCode, serverOrderList[i].mds, serverOrderList[i].mdc);
					Semaforolog(ORDENESLOG,"Proceso GET\n");
				break;
				//MB Septiembre 2011 De aqui para abajo cambiamos todos los numeros de case.
				case 3:
					writeLogConexion("Procesando PUBLICIDAD", 1);
					TRACE(DEBUG_CRITICAL, "Procesando PUBLICIDAD\n");
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando PUBLICIDAD");
						sendDebug(NULL, config[4],msgDebug);
					}
					procPublicidad(serverOrderList[i].keyCode);
					Semaforolog(ORDENESLOG,"Proceso PUBLICIDAD\n");
				break;

				case 4:
					writeLogConexion("Procesando REBOOT", 1);
				    TRACE(DEBUG_CRITICAL, "Procesando REBOOT\n");
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando REBOOT");
						sendDebug(NULL, config[4],msgDebug);
					}
					procReboot(serverOrderList[i].keyCode);
					
				break;
	
				case 5:
					writeLogConexion("Procesando BASEMUSICAL", 1);
				    TRACE(DEBUG_CRITICAL, "Procesando BASEMUSICAL\n");
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando BASEMUSICAL");
						sendDebug(NULL, config[4],msgDebug);
					}
					debo_procesar = 1;
					//procBasemusical(serverOrderList[i].keyCode);
					//5.99A
					procBasemusical(serverOrderList[i].keyCode, serverOrderList[i].mds);
					Semaforolog(ORDENESLOG,"Proceso BASEMUSICAL\n");
				break;
	
				case 7:
					writeLogConexion("Procesando GETLOG", 1);
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando GETLOG");
						sendDebug(NULL, config[4],msgDebug);
					}
					getLogProcess = 1;//MB Febrero 2010
					TRACE(DEBUG_CRITICAL, "getLogProcess vale......%d\n",getLogProcess);
					procGetlog(serverOrderList[i].keyCode);
					Semaforolog(ORDENESLOG,"Proceso GETLOG\n");
				break;
	
				case 8:
					writeLogConexion("Procesando STOP", 1);
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando STOP");
						sendDebug(NULL, config[4],msgDebug);
					}
					procStop(serverOrderList[i].keyCode);
					Semaforolog(ORDENESLOG,"Proceso STOP\n");
				break;
	
				case 9:
					writeLogConexion("Procesando START", 1);
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando START");
						sendDebug(NULL, config[4],msgDebug);
					}
					procStart(serverOrderList[i].keyCode);
					Semaforolog(ORDENESLOG,"Proceso START\n");
				break;

				//By MB Julio 2009. 
				case 10:
				  writeLogConexion("Procesando IDIOMA", 1);
				  //MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando IDIOMA");
						sendDebug(NULL, config[4],msgDebug);
					}
					procIdioma(serverOrderList[i].order, serverOrderList[i].keyCode);
					Semaforolog(ORDENESLOG,"Proceso IDIOMA\n");
				break;

				//By MB Julio 2009
				case 11:
				    TRACE(DEBUG_CRITICAL, "Procesando HORARIOSCANAL\n");
					writeLogConexion("Procesando HORARIOSCANAL", 1);
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando HORARIOSCANAL");
						sendDebug(NULL, config[4],msgDebug);
					}
					procHorariosCanal(serverOrderList[i].keyCode);
					Semaforolog(ORDENESLOG,"Proceso HORARIOSCANAL\n");
				break;

				//MB octubre 2010 nueva orden purgado
				case 12:
					TRACE(DEBUG_CRITICAL, "Procesando PURGADOMP3\n");
					writeLogConexion("Procesando PURGADOMP3", 1);
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando PURGADOMP3");
						sendDebug(NULL, config[4],msgDebug);
					}
					procPurgadoMp3(serverOrderList[i].keyCode);
					Semaforolog(ORDENESLOG,"Proceso PURGADOMP3\n");

				break;
	
				//MB Octubre 2010 i pasa a valer 11
				case 13:
				  writeLogConexion("Procesando REGENPROG", 1);
					//MB Abril 2010
				  if(debugOn)
				  {
					strcpy(msgDebug,"Procesando REGENPROG");
					sendDebug(NULL, config[4],msgDebug);
				  }
					Semaforolog(ORDENESLOG,"Proceso REGENPROG\n");
					//procRegenprog(serverOrderList[i].keyCode);
					//MB Marzo 2010 para incluir en funcion md5
					//procRegenprog(serverOrderList[i].order, serverOrderList[i].keyCode);
					procRegenprog(serverOrderList[i].keyCode, serverOrderList[i].mds, serverOrderList[i].mdc, serverOrderList[i].mdp);
					deleteOrd = 1;
					if (havePurgadoMp3)
					{
						sync();
						system("reboot");
					}
				break;

				default:
				break;
			}
		}
	}
	//MB octrubre 2009 para no borrar el cor del servidor si no se han procesado todas las ordenes.
	if (deleteOrd == 0)
	{
	deleteOrdFile();
	writeLogConexion("Todas las ordenes del COR procesadas correctamente", 1);
	//MB Abril 2010
	if(debugOn)
	{
		strcpy(msgDebug,"Ordenes del COR procesadas correctamente");
		sendDebug(NULL, config[4],msgDebug);
	}
	}

	else 
		deleteOrd = 0;

	Semaforolog(ORDENESLOG,"Fin del procesado de ordenes\n\n\n");

	TRACE(DEBUG_CRITICAL,"Final de processOrdFile\n");
	writeLogHilo(DEBUG_CRITICAL,"Final de processOrdFile\n");

	//MB Abril 2010
	if(debugOn)
	{
		strcpy(msgDebug,"Final de processOrdFile");
		sendDebug(NULL, config[4],msgDebug);
	}
	return 0;
}

//Marzo 2013 para actualizar el SDK de STB

int procUpsdk(char* ord)
{
	int error = 1, error2 = 1;	
	int software_version = 0;
	int ret = 0;

	struct tm pdh, connStartDownload;
	time_t intps;
    
	struct stat st;
	if (stat(UPYCF, &st)!=-1)
	{
		remove(UPYCF);
	}

	
	if ((connError=ftpConnect(NULL))) {
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		/*connError = 3;
		if (checkConnLog()) showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_ERROR);*///MB Marzo 2011
		pthread_exit(0);
	}

	//MB Marzo 2010
	intps = time(NULL);
	localtime_r(&intps, &pdh);
	connStartDownload.tm_isdst = pdh.tm_isdst;
	connStartDownload.tm_mday = pdh.tm_mday;
	connStartDownload.tm_mon = pdh.tm_mon;
	connStartDownload.tm_year = pdh.tm_year;
	connStartDownload.tm_min = pdh.tm_min;
	connStartDownload.tm_sec= pdh.tm_sec;
	connStartDownload.tm_hour = pdh.tm_hour;
    
  

	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);
	CaesarDecrypt(tmpStrA, 1);
	
	pthread_mutex_lock(&iniFileAccessLock);
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
	 	fixPath(config[configRR[configIndex]+4], tmpPath);
		TRACE(DEBUG_CRITICAL, "Valor del vector: %d\n", configRR[configIndex]);
		TRACE(DEBUG_CRITICAL, "Valor del path: %s\n", config[configRR[configIndex]+4]);
	 	pthread_mutex_unlock(&iniFileAccessLock);
	

	 	//if (FtpChdir(SRVMENDIR, netBuf))
		if (FtpChdir(tmpPath, netBuf))//MB Mayo 2011 la ruta estaba fija
	 	{
	  		pthread_mutex_lock(&iniFileAccessLock);
	  		snprintf(tmpStrB, 128, "upgrade.ycf");	  
	  		snprintf(tmpStrA, 128, "%supgrade.new", ordDir);
	  		pthread_mutex_unlock(&iniFileAccessLock);
	 
			if (FtpSize(tmpStrB, &size, FTPLIB_BINARY, netBuf))
	  		{
			    TRACE(DEBUG_CRITICAL, "Descargando upgrade 1\n");
				ftpMode(); //MB Noviembre 2011 Modo ftp
	   			if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_BINARY, netBuf))==1)
				{
					
					//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
                    
                    
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;

					error2 = 0;
				}
	  		}
	  	}
	}
	else pthread_mutex_unlock(&iniFileAccessLock);
	
	ftpDisconnect();

	if (checkConnLog())
	{
	 	if (!error2) showMessage(-1, 0, MSG_DESC_SDK, MSG_OK,  5, 6);
	 	//6.00else showMessage(-1, 0, MSG_DESC_SDK, MSG_ERROR,  5, 6);
	}
	
	TRACE(DEBUG_CRITICAL,"error: %i\n",error2);
	
	if (!error2)
	{
	if (rename(tmpStrA, UPYCF)==0)
	{
	TRACE(DEBUG_CRITICAL,"!!!!!!!!!!Actualiza SDK\n");
	ret = YX_API_SDK_Get_SoftwareVersion("/root/upgrade.ycf",&software_version);
	printf("SDK Version: %d\n",software_version);
	if(ret == 0)
	{
		setline(0, " ");
		setline(1, " ");
		setline(2, " ");
		setline(3, " ");
		setline(4, " ");
		setline(5, " ");
		setline(6, " ");
		setline(7, " ");
		ret = pthread_create(&DisplayTaskidSdk, NULL, Progress_Display_TaskSdk, NULL);
		if(0 != ret)
		{
			printf("%s: %d ErrorCode=0x%x\n", __FILE__, __LINE__, ret);
			perror("pthread_create");
			return 1;
		}
		else
		{

			ret = Hybroad_upgrade_stb(UPYCF);
			if(ret == 0)
			{
				error = 0;
				updateSDK = 0;
			}
			else
			{
				showMessage(-1, 0, MSG_UPSDK, MSG_ERRORSDK,  3, 4);
				return 0;
			}
			pthread_join(DisplayTaskidSdk,NULL);
		}
		
	}
	else
	{
		showMessage(-1, 0, MSG_UPSDK, MSG_ERRORSDK,  5, 6);
		updateSDK = 0;
	}
	if (!error)
	{
		TRACE(DEBUG_CRITICAL,"Se va a enviar la trama UDP de Actuliza sdk");
		
		sendUpSdk(config[4], ord);
		writeLogConexion("Actuliza sdk procesado", 1);
		
	}

	else
	{
		
		writeLogConexion("Actualiza sdk no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"Actualiza sdk no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}
	}
	updateSDK = 0;
	}
	}
	else
	{
		//MB octubre 2009 para saber que se ha procesado correctamente
		updateSDK = 0;
		writeLogConexion("UPSDK no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"UPSDK no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}

	}
	return error;
}

//Marzo 2013 para actualizar el software del Teclado

int procUptec(char* ord)
{
	int ret = 1;
	int error = 1;
	
	struct tm pdh, connStartDownload ;
	time_t intps;
    
	struct stat st;
	if (stat(UPHEX, &st)!=-1)
	{
		remove(UPHEX);
	}
	unsigned char software_versionT = 0;
	ret = YX_API_FRP_Get_SoftwareVersion(&software_versionT);
	if(ret != -1)
	{
	  if ((connError=ftpConnect(NULL))) {
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		/*connError = 3;
		if (checkConnLog()) showMessage(-1, 0, MSG_DESC_IDIOMA, MSG_ERROR);*///MB Marzo 2011
		pthread_exit(0);
		}

	//MB Marzo 2010
	intps = time(NULL);
	localtime_r(&intps, &pdh);
	connStartDownload.tm_isdst = pdh.tm_isdst;
	connStartDownload.tm_mday = pdh.tm_mday;
	connStartDownload.tm_mon = pdh.tm_mon;
	connStartDownload.tm_year = pdh.tm_year;
	connStartDownload.tm_min = pdh.tm_min;
	connStartDownload.tm_sec= pdh.tm_sec;
	connStartDownload.tm_hour = pdh.tm_hour;
    
  

	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);
	CaesarDecrypt(tmpStrA, 1);
	
	pthread_mutex_lock(&iniFileAccessLock);
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
	 	fixPath(config[configRR[configIndex]+4], tmpPath);
		TRACE(DEBUG_CRITICAL, "Valor del vector: %d\n", configRR[configIndex]);
		TRACE(DEBUG_CRITICAL, "Valor del path: %s\n", config[configRR[configIndex]+4]);
	 	pthread_mutex_unlock(&iniFileAccessLock);
		TRACE(DEBUG_CRITICAL, "Descargando spainmuxicbox 09\n");

	 	//if (FtpChdir(SRVMENDIR, netBuf))
		if (FtpChdir(tmpPath, netBuf))//MB Mayo 2011 la ruta estaba fija
	 	{
			TRACE(DEBUG_CRITICAL, "Descargando spainmuxicbox 31\n");
	  		pthread_mutex_lock(&iniFileAccessLock);
	  		snprintf(tmpStrB, 128, "spainmusicbox.hex");	  
	  		snprintf(tmpStrA, 128, "%sspainmusicbox.new", HDMP);
	  		pthread_mutex_unlock(&iniFileAccessLock);
	 
			if (FtpSize(tmpStrB, &size, FTPLIB_BINARY, netBuf))
	  		{
			    TRACE(DEBUG_CRITICAL, "Descargando spainmuxicbox 1\n");
				ftpMode(); //MB Noviembre 2011 Modo ftp
	   			if ((FtpGet(tmpStrA, tmpStrB, FTPLIB_BINARY, netBuf))==1)
				{
					
					//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
                    
                    
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;

					error = 0;
				}
	  		}
	  	}
	}
	else pthread_mutex_unlock(&iniFileAccessLock);
	
	ftpDisconnect();

	if (checkConnLog())
	{
	 	if (!error) showMessage(-1, 0, MSG_DESC_SDK, MSG_OK,  5, 6);
	 	//6.00else showMessage(-1, 0, MSG_DESC_SDK, MSG_ERROR,  5, 6);
	}
	
	TRACE(DEBUG_CRITICAL,"error: %i\n",error);
	
	if (!error)
	{
		if (rename(tmpStrA, UPHEX)==0)
		{
			TRACE(DEBUG_CRITICAL,"!!!!!!!!!!Actualiza software teclado\n");
			updateSDK = 1;
			
				//Bloquear pantalla y mostrar mensaje
				ret = pthread_create(&DisplayTaskidTec, NULL, Progress_Display_TaskTec, NULL);
				if(0 != ret)
				{
					printf("%s: %d ErrorCode=0x%x\n", __FILE__, __LINE__, ret);
					perror("pthread_create");
					return 1;
				}
				else
				{
					setline(0, " ");
					setline(1, " ");
					setline(2, " ");
					setline(3, " ");
					setline(4, " ");
					setline(5, " ");
					setline(6, " ");
					setline(7, " ");
					ret = YX_API_FRP_Burn_Program(UPHEX);
					if(ret == 0)
					{
						unsigned char software_version = 0;
						printf("Getting software version and verifying ...,please wait a moment.\n");
						
						updateSDK = 0;
						//sleep(15); //sleep 15 second to make sure the frontpanel run steadily 
						ret = YX_API_FRP_Get_SoftwareVersion(&software_version);
						if(ret == 0)
						{
							printf("Verify suceeded!Software version is %d\n",software_version);
							TRACE(DEBUG_CRITICAL,"Se va a enviar la trama UDP de Actuliza software teclado");
							
							sendUptec(config[4], ord);
							writeLogConexion("Actuliza software teclado procesado", 1);
							updateSDK = 0;
						}
						else
						{
							printf("Verily failed!\n");
							showMessage(-1, 0, MSG_UPSDK, MSG_ERRORSDK,  3, 4);
							writeLogConexion("Actualiza software teclado no procesado", 1);
							//MB Abril 2010
							if(debugOn)
							{
								strcpy(msgDebug,"Actualiza software teclado no procesado");
								sendDebug(NULL, config[4],msgDebug);
							}
							updateSDK = 0;

						}
					}
					else
					{
							showMessage(-1, 0, MSG_UPSDK, MSG_ERRORSDK,  3, 4);
							writeLogConexion("Actualiza software teclado no procesado", 1);
							//MB Abril 2010
							if(debugOn)
							{
								strcpy(msgDebug,"Actualiza software teclado no procesado");
								sendDebug(NULL, config[4],msgDebug);
							}

					}
					updateSDK = 0;
					pthread_join(DisplayTaskidTec,NULL);
				}
		}
	}
	else
	{
		//MB octubre 2009 para saber que se ha procesado correctamente
		updateSDK = 0;
		writeLogConexion("UPTEC no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"UPTEC no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}

	}
	}
	else
	{
		showMessage(-1, 0, MSG_UPSDK, MSG_ERRORSDK,  5, 6);
	}
	return ret;
}

void deleteOrdFile()
{
	if ((connError=ftpConnect(NULL))) {
		if (registrando) return;
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		//connError = 3;//MB Abril 2011
		pthread_exit(0);
	}
	
	
	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);
	CaesarDecrypt(tmpStrA, 1);
	
	pthread_mutex_lock(&iniFileAccessLock);
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
	 fixPath(config[configRR[configIndex]+4], tmpPath);
	 pthread_mutex_unlock(&iniFileAccessLock);
	 
	 if (FtpChdir(tmpPath, netBuf))
	 {
	  pthread_mutex_lock(&iniFileAccessLock);
	  snprintf(tmpStrB, 128, "%s.ord", config[4]);
	  pthread_mutex_unlock(&iniFileAccessLock);
	 
	  if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
	  {
	   //FtpDelete(tmpStrB, netBuf);
		ftpMode();
		if (FtpDelete(tmpStrB, netBuf))
		{
	     //MB Febrero 2011
		 writeLogConexion("Delete ord correcto", 1);
		}
	    else
		{
		 //MB Febrero 2011
		 writeLogConexion("errorftp#Fallo delete ord FTPDelete", 1);//6.00 plat 301 
	    }
	  }
	  else
	  {
		 //MB Febrero 2011
		writeLogConexion("errorftp#Fallo delete ord FTPSize", 1);//6.00 plat 301
      }
	  
	 }
	 else
	 {
	  //MB Febrero 2011
	  writeLogConexion("errorftp#Fallo delete ord FTPChdir", 1);//6.00 plat 301
	 }
	}
	/*else
	 pthread_mutex_unlock(&iniFileAccessLock);*/
	else
	{
	 //MB Febrero 2011
     writeLogConexion("errorftp#Fallo delete ord FTPLogin", 1);//6.00 plat 301
	 pthread_mutex_unlock(&iniFileAccessLock);
	}
	
	ftpDisconnect();
}
/*********************************************************************************************/
/* Funcion creada por cec el dia 08/03/05 para completar la descarga de FTP's interrumpidos  */
/*********************************************************************************************/
void downloadUncompleteFiles()
{
	FILE *fp;
	int lineCounter = 0, i = 0, j = 0, ftpRet = 0, publicidad = 0, corrupto = 0;
	char uncFiles[50][50];
	struct stat st;
	//MB Marzo 2010
	struct tm pdh, connStartDownload;
	time_t intps;
   

	
	copyFile(UNCOMPFILE, UNCOMPFILETMP);
	TRACE(DEBUG_CRITICAL, "DonwnloadUnco: Procesando ficheros\n");
	if ((fp = fopen(UNCOMPFILE, "r")) != NULL)
	{
		while (fscanf(fp, "%s\n", uncFiles[lineCounter]) != EOF && lineCounter < 50)
		{
			if(strstr(uncFiles[lineCounter],".MP3")!= NULL)
			{
				TRACE(DEBUG_CRITICAL,"CORECTOOOOOO\n");
			}
			else
			{
				TRACE(DEBUG_CRITICAL,"INCORECTOOOOOO\n");
				corrupto = 1;
				break;
			}
			lineCounter++;
		}
		fflush(fp);
		fsync(fileno(fp));
		fclose(fp);
		remove(UNCOMPFILE);
		if(corrupto)
		{
			remove(UNCOMPFILETMP);
			TRACE(DEBUG_CRITICAL,"ADIOSSSSSS\n");
			return;
		}
	}
	else return;
	TRACE(DEBUG_CRITICAL, "DonwnloadUnco: Terminado procesado\n");
	for(i = 0; i < lineCounter; i++)
	{

		snprintf(tmpStrA, 128, "%s%s.NEW", musicDir, uncFiles[i]);
		publicidad = 0;
		if (stat(tmpStrA, &st)==-1) {
			snprintf(tmpStrA, 128, "%s%s.NEW", pubDir, uncFiles[i]);
			publicidad = 1;
		}
		
		if (ftpConnect(NULL)) break;

		
		//MB Marzo 2010
		intps = time(NULL);
		localtime_r(&intps, &pdh);
		connStartDownload.tm_isdst = pdh.tm_isdst;
		connStartDownload.tm_mday = pdh.tm_mday;
		connStartDownload.tm_mon = pdh.tm_mon;
		connStartDownload.tm_year = pdh.tm_year;
		connStartDownload.tm_min = pdh.tm_min;
		connStartDownload.tm_sec= pdh.tm_sec;
		connStartDownload.tm_hour = pdh.tm_hour;
          
         



		pthread_mutex_lock(&iniFileAccessLock);
		//strncpy(tmpStrB, config[46], 128);//MB Mayo 2011 token
		strncpy(tmpStrB, config[49], 128);//MB Septiembre 2011 token
		pthread_mutex_unlock(&iniFileAccessLock);
		CaesarDecrypt(tmpStrB, 1);
		
		pthread_mutex_lock(&iniFileAccessLock);

		//if (FtpLogin(config[45], tmpStrB, netBuf))//MB Mayo 2011 token
		if (FtpLogin(config[48], tmpStrB, netBuf))//MB Septiembre 2011 token
		{
		  TRACE(DEBUG_CRITICAL, "DowonloadUnco: Ha funcionado el ftpLogin\n");

			if (publicidad) fixPath(config[configRR[configIndex]+3], tmpPath);
			else fixPath(config[configRR[configIndex]+2], tmpPath);
			pthread_mutex_unlock(&iniFileAccessLock);
			
			
			if (checkConnLog())
			{
				if (strlen(uncFiles[i]) > 20) snprintf(logLine2, 128, "%%y%s ", uncFiles[i]);
				else snprintf(logLine2, 128, "%s", uncFiles[i]);
				showMessage(-1, 0, MSG_DESC_AUDIO, logLine2,  5, 6);
			}

			if (FtpChdir(tmpPath, netBuf))
			{
			  TRACE(DEBUG_CRITICAL, "DonwnloadUnco: Ha funcionado el chdir\n");

				if (FtpSize(uncFiles[i], &size, FTPLIB_BINARY, netBuf))
				{
				  TRACE(DEBUG_CRITICAL, "DonwnloadUnco: Ha funcionado el size de %s, comienzo a descargar\n", uncFiles[i]);
					
				    ftpMode(); //MB Noviembre 2011 Modo ftp
					ftpRet = FtpGet(tmpStrA, uncFiles[i], FTPLIB_BINARY, netBuf);
					if (ftpRet == 1)  // Download correcto
					{
						//MB Marzo 2010
						intps= time(NULL);
						localtime_r(&intps, &pdh);
                        
                      
						timeDownload = (int) difftime(intps, mktime(&connStartDownload));
						if (timeDownload == 0)
							bandwidth = 0;
						else
					  		bandwidth = size/timeDownload;
						
					        TRACE(DEBUG_CRITICAL, "DonwnloadUnco: Descarga correcta\n");
							//MB Abril 2010
							if(debugOn)
							{
								strcpy(msgDebug,"DonwnloadUnco: Descarga correcta");
								sendDebug(NULL, config[4],msgDebug);
							}
					        snprintf(tmpStrA, 128, "%s%s.NEW", musicDir, uncFiles[i]);
					        if(stat(tmpStrA, &st) != -1){
						  snprintf(tmpStrB, 128, "%s%s", musicDir, uncFiles[i]);

						  pthread_mutex_lock(&memLock);

						  copyFile(tmpStrA, tmpStrB);
						  sync();
						  fflush(NULL);
						  remove(tmpStrA);
					
						  pthread_mutex_unlock(&memLock);
						  //5.99O
						  pthread_mutex_lock(&iniFileAccessLock);
						  sendDownload(config[4], uncFiles[i], bandwidth);

							}					       
						else{
						  snprintf(tmpStrA, 128, "%s%s.NEW", pubDir, uncFiles[i]);
						  snprintf(tmpStrB, 128, "%s%s", pubDir, uncFiles[i]);
						  copyFile(tmpStrA, tmpStrB);
						  remove(tmpStrA);
						  //5.99O
						  pthread_mutex_lock(&iniFileAccessLock);
						  sendDownloadPub(config[4], uncFiles[i], bandwidth);
						}
						/*pthread_mutex_lock(&iniFileAccessLock);
						sendDownload(config[4], uncFiles[i], bandwidth);*/
						ftpDisconnect();
					}
					else if (ftpRet == -9) { // StopConn = 1
						/*ftpDisconnect();
						break;*/
						//MB Mayo 2011
						ftpDisconnect();
						pthread_mutex_lock(&endConnWorkLock);
						endConnWork = 1;
						pthread_mutex_unlock(&endConnWorkLock);
						return;
					}
					else{ //antes se hacia i--
					  writeLogConexion("errorftp#Fallo FTPGet", 1);//6.00 plat 301
					  ftpDisconnect();
					  break;
					}
				}
				else
				{
					pthread_mutex_lock(&iniFileAccessLock);
					sendFaltaMP3(config[4], uncFiles[i]);
					/*if ((fp = fopen(UNCOMPFILE, "a")) != NULL) {
						fprintf(fp, "%s\n", uncFiles[i]);
						fflush(fp);
						fsync(fileno(fp));
						fclose(fp);
						}*/
					//MB Mayo 2011 para que salga de la descarga si no entra a FTPGET
					if (stopConn == 1)
					{
						ftpDisconnect();
						pthread_mutex_lock(&endConnWorkLock);
						endConnWork = 1;
						pthread_mutex_unlock(&endConnWorkLock);
						return;

					}
					else
						ftpDisconnect();
				}
			}
			else
			{
				 writeLogConexion("errorftp#Fallo FTPChdir", 1);//6.00 plat 301
				 ftpDisconnect();
			}
		}
		else 
		{
			writeLogConexion("errorftp#Fallo FTPLogin", 1);//6.00 plat 301
			ftpDisconnect();
			pthread_mutex_unlock(&iniFileAccessLock);
		}
		//ftpDisconnect();
		usleep(FTPKEEPALIVE);


	}
	
	if (i < lineCounter) {
		if ((fp = fopen(UNCOMPFILE, "a")) != NULL) {
			for (j = i; j < lineCounter; j++) fprintf(fp, "%s\n", uncFiles[j]);
			fflush(fp);
			fsync(fileno(fp));
			fclose(fp);
		}
		
		remove(UNCOMPFILETMP);
		
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) DownloadUncompletedFiles\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) DownloadUncompletedFiles\n");
		pthread_exit(0);
	}
	remove(UNCOMPFILETMP);
	remove(UNCOMPFILE);
}

/*
	By JCC - March 2006
	This functions returns 1 if the file passed as argument is on the 
	download list. Returns 0 otherwise.
*/

int isFileOnDownloadList(char *file)
{
	int i;

	for(i = 0; i < downloadFileCount; i++)
		if(strcmp(downloadItemList[i].fileName, file) == 0)
			return 1;

	return 0;
}


void downloadPub()
{
	int i, size, lineCounter = 0, tabCount, lineCounter2 = 0;
	char lineBuffer[128], logLine[128], *result, *tmpBuff;
	FILE *fp;
	int ftpRet = 0; //downloadCountPub = 0;//MB Febrero 2010
	//FILE *downloadCMP3;
	char uncFiles[50][50];//MB Mayo 2010
	char aux[45];
    struct stat st;
	int k = 0;
	//MB Marzo 2010
	struct tm pdh, connStartDownload;
	time_t intps;
    
	
	downloadFileCount = 0;	
	memset(&downloadItemList[0], '\0', sizeof(DownloadItem)*MAXDOWNLOADS);

	pthread_mutex_lock(&pubFileAccessLock);
	TRACE(DEBUG_CRITICAL, "DonwnloadPub: Procesando fichero\n");
	downloadCountPub = 0;
	if ((fp=fopen(PUBFILE, "r"))!=NULL)
	{
		//By JCC - March 2006
		// Check downloadFileCount with MAXDOWNLOADS
		while (readLine(fp, lineBuffer, &lineCounter, NULL)>0 && downloadFileCount < MAXDOWNLOADS)
		{
			tabCount = 0;
			for (i=0; i<strlen(lineBuffer); i++)
			{
				if (lineBuffer[i]=='\t') tabCount++;
			}

			if ((tabCount!=8)||(strlen(lineBuffer)<=tabCount*2))
			{
				sprintf(logLine, "parsePubFile() Error en Listado de Publicidad (Linea %d)", lineCounter);
				writeLog(logLine, 4, 1);
			}
			else
			{
				result = strtok_rr(lineBuffer, '\t', &tmpBuff);
				result = strtok_rr(NULL, '\t', &tmpBuff);
				result = strtok_rr(NULL, '\t', &tmpBuff);

				if (result!=NULL)
				{
					snprintf(logLine, 128, "%s%s", pubDir, result);
					//6.00 plat 297
					if (checkFile(logLine)==0)
					{
						if (!isFileOnDownloadList(result))
						{
							//strncpy(downloadItemList[downloadFileCount].fileName, result, 25);
							strncpy(downloadItemList[downloadFileCount].fileName, result, 18);//MB septiembre 2010 ahorro memoria
							downloadFileCount++;
						}
					}
					else
					{
						sendYaestaba(config[4], result);
					}
				}
			}
			usleep(FTPKEEPALIVE);
		}

		fclose(fp); 
	}

	pthread_mutex_unlock(&pubFileAccessLock);
	for(i=0;i<downloadFileCount;i++)
	{
	  
	  {
		if (checkConnLog())
		{
			if (strlen(downloadItemList[i].fileName) > 20) snprintf(logLine2, 128, "%%y%s ", downloadItemList[i].fileName);
			else snprintf(logLine2, 128, "%s", downloadItemList[i].fileName);
			showMessage(-1, 0, MSG_DESC_AUDIO, logLine2,  5, 6);
		}
		
		snprintf(tmpStrA, 128, "%s%s.NEW", pubDir, downloadItemList[i].fileName);

		if ((connError=ftpConnect(NULL))) {
			pthread_mutex_lock(&endConnWorkLock);
			endConnWork = 1;
			pthread_mutex_unlock(&endConnWorkLock);
			TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			//connError = 3;//MB Abril 2011
			pthread_exit(0);
		}

			//MB Marzo 2010
		intps = time(NULL);
		localtime_r(&intps, &pdh);
		connStartDownload.tm_isdst = pdh.tm_isdst;
		connStartDownload.tm_mday = pdh.tm_mday;
		connStartDownload.tm_mon = pdh.tm_mon;
		connStartDownload.tm_year = pdh.tm_year;
		connStartDownload.tm_min = pdh.tm_min;
		connStartDownload.tm_sec= pdh.tm_sec;
		connStartDownload.tm_hour = pdh.tm_hour;
         
	
		pthread_mutex_lock(&iniFileAccessLock);
		//strncpy(tmpStrB, config[46], 128);//MB Mayo 2011 token
		strncpy(tmpStrB, config[49], 128);//MB Septiembre 2011 token
		pthread_mutex_unlock(&iniFileAccessLock);
		CaesarDecrypt(tmpStrB, 1);

		pthread_mutex_lock(&iniFileAccessLock);
		//if (FtpLogin(config[45], tmpStrB, netBuf))//MB Mayo 2011 token
		if (FtpLogin(config[48], tmpStrB, netBuf))//MB Septiembre 2011 token
		{
		  	TRACE(DEBUG_CRITICAL, "DonwnloadPub: Login OK\n");
			fixPath(config[configRR[configIndex]+3], tmpPath);	
			pthread_mutex_unlock(&iniFileAccessLock);
			

			if (FtpChdir(tmpPath, netBuf))
			{
			  TRACE(DEBUG_CRITICAL, "DonwnloadPub: Chdir OK\n");
				if (FtpSize(downloadItemList[i].fileName, &size, FTPLIB_BINARY, netBuf))
				{
				  TRACE(DEBUG_CRITICAL, "DonwnloadPub: Descargando...%s\n", downloadItemList[i].fileName);
				    ftpMode(); //MB Noviembre 2011 Modo ftp
					ftpRet = FtpGet(tmpStrA, downloadItemList[i].fileName, FTPLIB_BINARY, netBuf);
					if (ftpRet==1)
					{
						//MB Marzo 2010
						intps= time(NULL);
						localtime_r(&intps, &pdh);
                      
						timeDownload = (int) difftime(intps, mktime(&connStartDownload));
						if (timeDownload == 0)
							bandwidth = 0;
						else
					  		bandwidth = size/timeDownload;

					  TRACE(DEBUG_CRITICAL, "DonwnloadPub: Descarga correcta\n");
					    //MB Abril 2010
					  if(debugOn)
					  {
					    strcpy(msgDebug,"DonwnloadPub: Descarga correcta");
					    sendDebug(NULL, config[4],msgDebug);
					  }
					    snprintf(tmpStrB, 128, "%s%s", pubDir, downloadItemList[i].fileName);
						copyFile(tmpStrA, tmpStrB);
						remove(tmpStrA);

						pthread_mutex_lock(&iniFileAccessLock);
						sendDownloadPub(config[4], downloadItemList[i].fileName, bandwidth);//5.99O
						downloadCountPub++;
						cMp3=downloadFileCount-downloadCountPub;
						ftpDisconnect();
					}
					else if (ftpRet == -9)
					{
						////ftpDisconnect();
						/* Escribe el nombre del fichero en el fichero para continuar */
						/* descargandolo en la próxima conexion Creado por cec 8/3/05 */
						TRACE(DEBUG_CRITICAL, "DonwnloadPub: Descarga -9\n");
						TRACE(DEBUG_CRITICAL,"(FtpThread) DownloadPub - FINALIZANDO1\n");
						if (stat(UNCOMPFILE, &st)!=-1)
						{
								
								if ((fp = fopen(UNCOMPFILE, "r")) != NULL)
								{
									while (fscanf(fp, "%s\n", uncFiles[lineCounter2]) != EOF && lineCounter2 < 50) 
									{
										TRACE(DEBUG_CRITICAL,"lineCounter2 %d\n", lineCounter2);
										TRACE(DEBUG_CRITICAL,"uncFiles %s\n", uncFiles[lineCounter2]);
										lineCounter2++;
									}
									fflush(fp);
									fsync(fileno(fp));
									fclose(fp);
									
								}
								for(k = 0; k < lineCounter2; k++)
									{
										TRACE(DEBUG_CRITICAL,"FOR UNCOMPLETED!!!!!\n");
										if(uncFiles[k] == downloadItemList[i].fileName)
											break;
									}

									if (k == lineCounter2) 
									{	
										TRACE(DEBUG_CRITICAL,"IF2 UNCOMPLETED!!!!!\n");
										if ((fp = fopen(UNCOMPFILE, "a")) != NULL) {
										fprintf(fp, "%s\n", downloadItemList[i].fileName);
										fflush(fp);
										fsync(fileno(fp));
										fclose(fp);
										}
									
									}

						}
							else if ((fp = fopen(UNCOMPFILE, "w")) != NULL)  {
								
										fprintf(fp, "%s\n", downloadItemList[i].fileName);
										fflush(fp);
										fsync(fileno(fp));
										fclose(fp);
							}
						//remove(tmpStrA);
						//MB Mayo 2011
						if (stopConn == 1)
						{
							ftpDisconnect();
							pthread_mutex_lock(&endConnWorkLock);
							endConnWork = 1;
							pthread_mutex_unlock(&endConnWorkLock);
							writeCMP3(); //MB Julio 2011
							return;

						}
						////pthread_mutex_lock(&endConnWorkLock);
						////endConnWork = 1;
						////pthread_mutex_unlock(&endConnWorkLock);
						////TRACE(DEBUG_CRITICAL,"(FtpThread) DownloadPub - FINALIZANDO\n");
						//MB Abril 2010
						////if(debugOn)
						////{
						////	strcpy(msgDebug,"DownloadPub - FINALIZANDO");
						////	sendDebug(NULL, config[4],msgDebug);
						////}
						////writeLogHilo(DEBUG_CRITICAL,"(FtpThread) DownloadUncompletedFiles\n");
						////pthread_exit(0);
						//return;
						
					}
					else {
						/* Escribe el nombre del fichero en el fichero para continuar */
						/* descargandolo en la próxima conexion Creado por cec 8/3/05 */
						TRACE(DEBUG_CRITICAL,"(FtpThread) DownloadPub - FINALIZANDO2\n");
						if (stat(UNCOMPFILE, &st)!=-1)
						{
								
								if ((fp = fopen(UNCOMPFILE, "r")) != NULL)
								{
									while (fscanf(fp, "%s\n", uncFiles[lineCounter2]) != EOF && lineCounter2 < 50) 
									{
										TRACE(DEBUG_CRITICAL,"lineCounter2 %d\n", lineCounter2);
										TRACE(DEBUG_CRITICAL,"uncFiles %s\n", uncFiles[lineCounter2]);
										lineCounter2++;
									}
									fflush(fp);
									fsync(fileno(fp));
									fclose(fp);
									
								}
								for(k = 0; k < lineCounter2; k++)
									{
										TRACE(DEBUG_CRITICAL,"FOR UNCOMPLETED!!!!!\n");
										if(uncFiles[k] == downloadItemList[i].fileName)
											break;
									}

									if (k == lineCounter2) 
									{	
										TRACE(DEBUG_CRITICAL,"IF2 UNCOMPLETED!!!!!\n");
										if ((fp = fopen(UNCOMPFILE, "a")) != NULL) {
										fprintf(fp, "%s\n", downloadItemList[i].fileName);
										fflush(fp);
										fsync(fileno(fp));
										fclose(fp);
										}
									
									}

						}
							else if ((fp = fopen(UNCOMPFILE, "w")) != NULL)  {
								
										fprintf(fp, "%s\n", downloadItemList[i].fileName);
										fflush(fp);
										fsync(fileno(fp));
										fclose(fp);
							}

						//MB Mayo 2011
						/*ftpDisconnect();
						pthread_mutex_lock(&endConnWorkLock);
						endConnWork = 1;
						pthread_mutex_unlock(&endConnWorkLock);*/
						ftpDisconnect();
		
						TRACE(DEBUG_CRITICAL,"(FtpThread) DownloadPub FINALIZANDO POR ERROR\n");
						//MB Abril 2010
						if(debugOn)
						{
							strcpy(msgDebug,"DownloadPub - FINALIZANDO POR ERROR");
							sendDebug(NULL, config[4],msgDebug);
						}
						writeLogHilo(DEBUG_CRITICAL,"(FtpThread) DownloadUncompletedFiles\n");
						snprintf(aux, 45, "errorftp#FalloFtpGet: %s", downloadItemList[i].fileName);//6.00 plat 301
						writeLogConexion(aux, 1);
						
						writeCMP3(); //MB Julio 2011
						break;
						////pthread_exit(0);
						//remove(tmpStrA);
					}
					
				}
				else
				{
					pthread_mutex_lock(&iniFileAccessLock);
					sendFaltaMP3(config[4], downloadItemList[i].fileName);
					//MB Mayo 2011 para que salga de la descarga si no entra a FTPGET
					if (stopConn == 1)
					{
						ftpDisconnect();
						pthread_mutex_lock(&endConnWorkLock);
						endConnWork = 1;
						pthread_mutex_unlock(&endConnWorkLock);
						writeCMP3(); //MB Julio 2011
						return;

					}
					else
						ftpDisconnect();
				}
			}
			else
			{
				writeLogConexion("errorftp#Fallo FTPChdir", 1);//6.00 plat 301
				ftpDisconnect();
			}
		}
		else
		{
			writeLogConexion("errorftp#Fallo FTPLogin", 1);//6.00 plat 301
			ftpDisconnect();
			pthread_mutex_unlock(&iniFileAccessLock);
		}

		//ftpDisconnect();

		usleep(FTPKEEPALIVE);
		}

	}
	writeCMP3(); //MB Julio 2011
}

void downloadMusic()
{
	FILE *fp;
	char lineBuffer[FILEBUFFSIZE], lineBuffer2[FILEBUFFSIZE], *tmpBuffer, *result, *lastActiveChannel;
	int error, i, j, nextIndex, lastCont, limit, lineCounter, tabCount, haveDownload, activeDownChn = 0, lineCounter2=0;
	int ftpRet = 0, br = 0;
	MappedFile chnMf;

	int iterWhileCanales = 0;
	char info_traza[100];
	struct listaEstatica ficheros;
	DIR *dirp;
	struct dirent *d;
	//FILE *downloadAMP3;
	struct stat st;
	int k = 0;

	//MB Marzo 2010
	struct tm pdh, connStartDownload;
	time_t intps;
    
	char uncFiles[50][50];//Mayo 2010

	char aux[45];
	int sizeMemoria;

	TRACE(DEBUG_CRITICAL, "jjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjj\n");
	TRACE(DEBUG_CRITICAL,"Inicio de la funcion downloadMusic\tNumero canales = %i\n",channelCount);
	sprintf(info_traza, "Inicio de la funcion downloadMusic\tNumero canales = %i\n",channelCount);
	writeLogHilo(DEBUG_CRITICAL, info_traza);
	downloadCount=0; //MB junio 2011 
	//MB Abril 2010
	if(debugOn)
	{
		strcpy(msgDebug,"Inicio de la funcion downloadMusic");
		sendDebug(NULL, config[4],msgDebug);
	}
	if(debo_procesar)
	{
		last_file_downloaded = 0;

		if (channelCount==0) return;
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
			return;
		}
		TRACE(DEBUG_CRITICAL, "Ahora vamos a empezar a leer los ficheros\n");
		 sizeMemoria = getMem();//prueba
		 TRACE(DEBUG_CRITICAL, "memoria libre antes de lista: %d\n", sizeMemoria)
		while((d = readdir(dirp)) != NULL){
		  int i;
		  char n_fichero[256];

		  for(i = 0; i < strlen(d->d_name); i++)
		    n_fichero[i] = toupper(d->d_name[i]);
		  n_fichero[i] = '\0';
  
		  Einserta(&ficheros, n_fichero);
		}
		sizeMemoria = getMem();//prueba
		TRACE(DEBUG_CRITICAL, "Directorio de musica leido, ficheros: %d\n", ficheros.size);
		TRACE(DEBUG_CRITICAL, "memoria libre despues de lista: %d\n", sizeMemoria);

		closedir(dirp);

		TRACE(DEBUG_CRITICAL, "Antes de ordenar la lista estática\n");
		Eordena(&ficheros);

		channelLimitCount = 0;
		downloadFileCountMusic = 0;

		TRACE(DEBUG_CRITICAL, "Antes de hacer el memset\n");
		memset(&downloadTmpItemList[0], '\0', sizeof(DownloadItem)*MAXDOWNLOADS);
		memset(&downloadMusicItemList[0], '\0', sizeof(DownloadItem)*MAXDOWNLOADS);
		TRACE(DEBUG_CRITICAL, "Tras el memset\n");
		for(i=0;i<MAXCHN;i++)
		{
			channelLimit[i] = 0;
			channelIndex[i] = 0;
		}

		channelLimitCount++;

		pthread_mutex_lock(&chnFileAccessLock);
		//if ((fp=fopen(CHNFILE, "r"))!=NULL)

		if (mapFile(CHNFILE, &chnMf))
		{
			TRACE(DEBUG_ERROR,"Funcion downloadMusic\tTras mapear %s\n",CHNFILE);
			sprintf(info_traza, "Funcion downloadMusic\tTras mapear %s\n",CHNFILE);
			writeLogHilo(DEBUG_ERROR, info_traza);

			lastActiveChannel = NULL;
			//while ((readLine(fp, lineBuffer, &lineCounter, lastActiveChannel)>0) && (activeDownChn < channelCount))
			while ((readMapLine(&chnMf, lineBuffer, &lineCounter, lastActiveChannel, &br)>0) && (activeDownChn < channelCount))
			{
				iterWhileCanales++;
				if ((strstr(lineBuffer, channelList[activeDownChn]))!=NULL)
				{
					haveDownload = 0;
					//while ((readLine(fp, lineBuffer2, &lineCounter, NULL)>0) && (downloadFileCount < MAXDOWNLOADS))
					while ((readMapLine(&chnMf, lineBuffer2, &lineCounter, NULL, &br)>0) && (downloadFileCountMusic < MAXDOWNLOADS))
					{
						tabCount = 0;
						for (i=0; i<strlen(lineBuffer2); i++)
						{
							if (lineBuffer2[i]=='\t') tabCount++;
						}

						if (tabCount==5 || tabCount==3)
						{
							result = strtok_rr(lineBuffer2, '\t', &tmpBuffer);
							result = strtok_rr(NULL, '\t', &tmpBuffer);
							if ((result!=NULL) && (strlen(result)>0))
							{
								snprintf(tmpStrA, 128, "%s%s", musicDir, result);
								//if (quickCheckFile(tmpStrA)==0)
								if(!EperteneceB(&ficheros, result))
								{
								  int i;
								  
								  //for(i = 0; i < downloadFileCountMusic && strncmp(downloadTmpItemList[i].fileName, result, 25) != 0; i++) ;
								  for(i = 0; i < downloadFileCountMusic && strncmp(downloadTmpItemList[i].fileName, result, 18) != 0; i++) ;//MB septiembre 2010
								  if(i == downloadFileCountMusic){
								    haveDownload = 1;
								    //strncpy(downloadTmpItemList[downloadFileCountMusic].fileName, result, 25);
									strncpy(downloadTmpItemList[downloadFileCountMusic].fileName, result, 18);//MB septiembre 2010
								    downloadTmpItemList[downloadFileCountMusic].channelOwner = activeDownChn;
								    downloadFileCountMusic++;
								  }
								}
								lastActiveChannel = NULL;
							}
						}
						else if (tabCount<=1)
						{
							if (strstr(lineBuffer2, CHNID)!=NULL)
							{
								lastActiveChannel = lineBuffer2;
								activeDownChn++;

								if (haveDownload)
								{
									channelLimit[channelLimitCount] = downloadFileCountMusic;
									channelLimitCount++;
								}
								break;
							}
						}
					}
				}
				else lastActiveChannel = NULL;
			usleep(FTPKEEPALIVE);
			}

			TRACE(DEBUG_CRITICAL,"Funcion downloadMusic\tFuera del while de canales: %i canales\n",iterWhileCanales);
			sprintf(info_traza, "Funcion downloadMusic\tFuera del while de canales: %i canales\n",iterWhileCanales);
			writeLogHilo(DEBUG_ERROR, info_traza);

			unmapFile(&chnMf);
			//fclose(fp);
		}
		else
		{
			TRACE(DEBUG_ERROR,"Funcion downloadMusic\tNo se ha podido mapear %s\n",CHNFILE);
			sprintf(info_traza, "Funcion downloadMusic\tNo se ha podido mapear %s\n",CHNFILE);
			writeLogHilo(DEBUG_ERROR, info_traza);
			//MB Abril 2010
			if(debugOn)
			{
				strcpy(msgDebug,"downloadMusic no se ha podido mapear");
				sendDebug(NULL, config[4],msgDebug);
			}
		}
		pthread_mutex_unlock(&chnFileAccessLock);

		limit = channelLimitCount;	
		if (channelLimit[channelLimitCount-1] < downloadFileCountMusic)
		{
			channelLimit[channelLimitCount] = downloadFileCountMusic;
			channelLimitCount++;
		}

		nextIndex = 0;
		lastCont = -1;

		TRACE(DEBUG_ERROR,"Funcion downloadMusic\tInicio primer for\n");
		writeLogHilo(DEBUG_ERROR, "Funcion downloadMusic\tInicio primer for\n");

		for (i=0;i<downloadFileCountMusic;i++)
		{
			for (j=0; j<limit;j++)
			{
				lastCont = (lastCont+1)%limit;
				nextIndex = (channelLimit[lastCont]) + channelIndex[lastCont];
				if (nextIndex < channelLimit[lastCont+1])
				{
					channelIndex[lastCont]++;
					break;
				}
			}
			memcpy(&downloadMusicItemList[i], &downloadTmpItemList[nextIndex], sizeof(DownloadItem));
		}
		debo_procesar = 0;
	}
	
	TRACE(DEBUG_CRITICAL,"Funcion downloadMusic\tInicio del for para descargar canci¢n a canci¢n: %i canciones\tVamos por la %i\n",downloadFileCountMusic,last_file_downloaded);
	sprintf(info_traza, "Funcion downloadMusic\tInicio del for para descargar canci¢n a canci¢n: %i canciones\tVamos por la %i\n",downloadFileCountMusic,last_file_downloaded);
	writeLogHilo(DEBUG_ERROR, info_traza);
		
	TRACE(DEBUG_CRITICAL,"DownloadMusic\t Ultima cancion bajada: %d \n", last_file_downloaded);
	//MB Abril 2010
	if(debugOn)
	{
		snprintf(msgDebug, 48, "Ultima cancion bajada: %d", last_file_downloaded);
		msgDebug[strlen(msgDebug)-1] = '\0';
		sendDebug(NULL, config[4], msgDebug);
	}

	//MB septirmbre 2010


	for(i=last_file_downloaded;i<downloadFileCountMusic;i++, last_file_downloaded++)
	{

		{

		TRACE(DEBUG_CRITICAL,"DownloadMusic\t Bajando la canción con índice %d \n", i);
		snprintf(tmpStrA, 128, "%s%s.NEW", musicDir, downloadMusicItemList[i].fileName);
		//MB Abril 2010
		if(debugOn)
		{
			snprintf(msgDebug, 64, "Bajando la canción con índice %d %s%s.NEW", i, musicDir, downloadMusicItemList[i].fileName);
			msgDebug[strlen(msgDebug)-1] = '\0';
			sendDebug(NULL, config[4], msgDebug);
		}

		if (quickCheckFile(tmpStrA)==1){
			remove(tmpStrA);
                        TRACE(DEBUG_CRITICAL, "Borrado %s\n", tmpStrA);
                        sync();
		}

		//{
			if (checkConnLog())
			{
				if (strlen(downloadMusicItemList[i].fileName) > 20) snprintf(logLine2, 128, "%%y%s ", downloadMusicItemList[i].fileName);
				else snprintf(logLine2, 128, "%s", downloadMusicItemList[i].fileName);
				showMessage(-1, 0, MSG_DESC_AUDIO, logLine2,  5, 6);
			}
			
			error = 0;
			if ((connError=ftpConnect(NULL)))
			{
				pthread_mutex_lock(&endConnWorkLock);
				endConnWork = 1;
				pthread_mutex_unlock(&endConnWorkLock);
				TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
				writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
				//connError = 3;//MB Abril 2011
				pthread_exit(0);
			}

			
			//MB Marzo 2010
			intps = time(NULL);
			localtime_r(&intps, &pdh);
			connStartDownload.tm_isdst = pdh.tm_isdst;
			connStartDownload.tm_mday = pdh.tm_mday;
			connStartDownload.tm_mon = pdh.tm_mon;
			connStartDownload.tm_year = pdh.tm_year;
			connStartDownload.tm_min = pdh.tm_min;
			connStartDownload.tm_sec= pdh.tm_sec;
			connStartDownload.tm_hour = pdh.tm_hour;
           
			pthread_mutex_lock(&iniFileAccessLock);
			//strncpy(tmpStrB, config[46], 128);//MB Mayo 2011 token
			strncpy(tmpStrB, config[49], 128);//MB Septiembre 2011 token
			pthread_mutex_unlock(&iniFileAccessLock);
			CaesarDecrypt(tmpStrB, 1);

			pthread_mutex_lock(&iniFileAccessLock);

			TRACE(DEBUG_CRITICAL,"DownloadMusic\t Justo antes del FtpLogin\n");
			TRACE(DEBUG_CRITICAL,"DownloadMusic\t Bajando la canción con índice  %d \n", i);
			writeLogHilo(DEBUG_CRITICAL, "DownloadMusic\t Justo antes del FtpLogin\n");

			//if (FtpLogin(config[45], tmpStrB, netBuf))//MB Mayo 2011 token
			if (FtpLogin(config[48], tmpStrB, netBuf))//MB Septiembre 2011 token
			{
				TRACE(DEBUG_CRITICAL,"DownloadMusic\t Justo despues del FtpLogin (ha ido bien)\n");
				writeLogHilo(DEBUG_CRITICAL, "DownloadMusic\t Justo despues del FtpLogin (ha ido bien)\n");

				fixPath(config[configRR[configIndex]+2], tmpPath);	
				pthread_mutex_unlock(&iniFileAccessLock);
				
				
				if (FtpChdir(tmpPath, netBuf))
				{	 
					if (FtpSize(downloadMusicItemList[i].fileName, &size, FTPLIB_BINARY, netBuf))
					{

						TRACE(DEBUG_CRITICAL, "Antes ftpGet\n");
						ftpMode(); //MB Noviembre 2011 Modo ftp

						ftpRet = FtpGet(tmpStrA, downloadMusicItemList[i].fileName, FTPLIB_BINARY, netBuf);

						TRACE(DEBUG_CRITICAL, "ftpGet finalizado: %i\n", ftpRet);

						if (ftpRet==1) /* Download Correcto */
						{
							//MB Marzo 2010

							intps= time(NULL);
							localtime_r(&intps, &pdh);
                            
                            
							timeDownload = (int) difftime(intps, mktime(&connStartDownload));
							if (timeDownload == 0)
								bandwidth = 0;
							else
					  			bandwidth = size/timeDownload;
													        
							TRACE(DEBUG_CRITICAL,"Funcion downloadMusic\tDescarga de: %s\n",downloadMusicItemList[i].fileName);
							sprintf(info_traza, "Funcion downloadMusic\tDescarga de: %s\n",downloadMusicItemList[i].fileName);
							writeLogHilo(DEBUG_CRITICAL, info_traza);
							
							snprintf(tmpStrB, 128, "%s%s", musicDir, downloadMusicItemList[i].fileName);

							TRACE(DEBUG_CRITICAL, "Copiando %s a %s\n", tmpStrA, tmpStrB);
							
							pthread_mutex_lock(&memLock);
							TRACE(DEBUG_CRITICAL, "Antes de copiar\n");

							copyFile(tmpStrA, tmpStrB);
							//printf("111async\n");

							sync();

							//printf("111sync\n");
							fflush(NULL);

							//printf("111fflush\n");
							TRACE(DEBUG_CRITICAL, "Despues de copiar\n");
							remove(tmpStrA);
							TRACE(DEBUG_CRITICAL, "Borrado %s\n", tmpStrA);
							sync();
							
							pthread_mutex_unlock(&memLock);
							
							pthread_mutex_lock(&iniFileAccessLock);
							sendDownload(config[4], downloadMusicItemList[i].fileName, bandwidth);
							downloadCount++;
							ftpDisconnect();

						}
						/*else if (ftpRet==-9) *//* StopConn = 1 
						{
							ftpDisconnect();*/
							/* Escribe el nombre del fichero en el fichero para continuar 
							// descargandolo en la próxima conexion Creado por cec 8/3/05 
							if ((fp = fopen(UNCOMPFILE, "a")) != NULL) {
								fprintf(fp, "%s\n", downloadMusicItemList[i].fileName);
								fflush(fp);
								fsync(fileno(fp));
								fclose(fp);
							}
							//remove(tmpStrA);
							
							TRACE(DEBUG_CRITICAL,"Fin de downloadMusic (sale en el return)\n");
							writeLogHilo(DEBUG_CRITICAL, "Fin de downloadMusic (sale en el return)\n");
							return;
						}*/
						else  /* Download Incorrecto */
						{
							TRACE(DEBUG_CRITICAL,"DownloadMusic\t Justo despues del FtpGet (HA FALLADO)\n");
							/* Escribe el nombre del fichero en el fichero para continuar */
							/* descargandolo en la próxima conexion Creado por cec 8/3/05 */
							if (stat(UNCOMPFILE, &st)!=-1)
							{
								
								if ((fp = fopen(UNCOMPFILE, "r")) != NULL)
								{
									while (fscanf(fp, "%s\n", uncFiles[lineCounter2]) != EOF && lineCounter2 < 50) 
									{
										TRACE(DEBUG_CRITICAL,"lineCounter2 %d\n", lineCounter2);
										TRACE(DEBUG_CRITICAL,"uncFiles %s\n", uncFiles[lineCounter2]);
										lineCounter2++;
									}
									fflush(fp);
									fsync(fileno(fp));
									fclose(fp);
									
								}
								for(k = 0; k < lineCounter2; k++)
									{
										TRACE(DEBUG_CRITICAL,"FOR UNCOMPLETED!!!!!\n");
										if(uncFiles[k] == downloadMusicItemList[i].fileName)
											break;
									}

									if (k == lineCounter2) 
									{	
										TRACE(DEBUG_CRITICAL,"IF2 UNCOMPLETED!!!!!\n");
										if ((fp = fopen(UNCOMPFILE, "a")) != NULL) {
										fprintf(fp, "%s\n", downloadMusicItemList[i].fileName);
										fflush(fp);
										fsync(fileno(fp));
										fclose(fp);
										}
									
									}

							}
							else if ((fp = fopen(UNCOMPFILE, "w")) != NULL)  {
								
										fprintf(fp, "%s\n", downloadMusicItemList[i].fileName);
										fflush(fp);
										fsync(fileno(fp));
										fclose(fp);
							}
						
							//printf("1112\n");
							ftpDisconnect();
							//printf("1113\n");
							TRACE(DEBUG_CRITICAL,"Fin de downloadMusic (sale por fallo ftpGet)\n");
							writeLogHilo(DEBUG_CRITICAL, "Fin de downloadMusic (sale por fallo ftpGet)\n");
							//printf("1114\n");
							snprintf(aux, 45, "errorftp#FalloFtpGet: %s", downloadMusicItemList[i].fileName);//6.00 plat 301
							//printf("1115\n");
							writeLogConexion(aux, 1);
							//MB Abril 2010
							if(debugOn)
							{
								strcpy(msgDebug,"Fin de downloadMusic (sale por fallo ftpGet)");
								sendDebug(NULL, config[4],msgDebug);
							}

							i++;
							last_file_downloaded++;
							if (i >= downloadFileCountMusic) debo_procesar = 1;
							//MB Mayo 2011
							//if (ftpRet == -9)//StopConn = 1 
							//{
								//ftpDisconnect();
								//printf("1116\n");
								pthread_mutex_lock(&endConnWorkLock);
								endConnWork = 1;
								pthread_mutex_unlock(&endConnWorkLock);
								writeAMP3();//MB Julio 2011
								//printf("1117\n");
								return;
							//}
							
							//remove(tmpStrA);
						}

					}
					else
					{
						TRACE(DEBUG_CRITICAL,"DownloadMusic\t Justo despues del FtpSize (HA FALLADO)\n");
						//MB Abril 2010
						if(debugOn)
						{
							strcpy(msgDebug,"Fin de downloadMusic (sale por fallo ftpSize)");
							sendDebug(NULL, config[4],msgDebug);
						}
						TRACE(DEBUG_CRITICAL,"DownloadMusic\t No encontrado: %s\n", downloadMusicItemList[i].fileName );
						pthread_mutex_lock(&iniFileAccessLock);
						sendFaltaMP3(config[4], downloadMusicItemList[i].fileName);
						//MB Mayo 2011 para que salga de la descarga si no entra a FTPGET
						if (stopConn == 1)
						{
							ftpDisconnect();
							pthread_mutex_lock(&endConnWorkLock);
							endConnWork = 1;
							pthread_mutex_unlock(&endConnWorkLock);
							writeAMP3();//MB Julio 2011
							return;

						}
						else
							ftpDisconnect();
						
					}
				}
				else{
				  TRACE(DEBUG_CRITICAL,"DownloadMusic\t Justo despues del FtpChdir (HA FALLADO)\n");
				  ftpDisconnect();
				  TRACE(DEBUG_CRITICAL,"Fin de downloadMusic (sale por fallo FtpChdir)\n");
				  writeLogHilo(DEBUG_CRITICAL, "Fin de downloadMusic (sale por fallo FtpChdir)\n");
				  writeLogConexion("errorftp#Fallo FTPChdir", 1);//6.00 plat 301
				  //MB Abril 2010
				  if(debugOn)
				  {
					strcpy(msgDebug,"Fin de downloadMusic (sale por fallo FtpChdir)");
					sendDebug(NULL, config[4],msgDebug);
				  }
				  writeAMP3();//MB Julio 2011
				  return;
				}
			}
			else
			{
				pthread_mutex_unlock(&iniFileAccessLock);
				TRACE(DEBUG_CRITICAL,"DownloadMusic\t Justo despues del FtpLogin (HA FALLADO). Fallo FTP\n");
				writeLogHilo(DEBUG_CRITICAL, "DownloadMusic\t Justo despues del FtpLogin (HA FALLADO)\n");
				writeLogConexion("errorftp#Fallo FTPLogin", 1);//6.00 plat 301
				//MB Abril 2010
				if(debugOn)
				{
					strcpy(msgDebug,"Fin de downloadMusic (sale por fallo FtpLogin)");
					sendDebug(NULL, config[4],msgDebug);
				}
				ftpDisconnect();
				writeAMP3();//MB Julio 2011
				return;
				
			}
			//printf("1118\n");
			//ftpDisconnect();
			//printf("1119\n");
			usleep(FTPKEEPALIVE);

			}

	}
	writeAMP3();
	//printf("11110\n");
	if (i >= downloadFileCountMusic) debo_procesar = 1;
	
	TRACE(DEBUG_CRITICAL,"Fin de downloadMusic\n");
	writeLogHilo(DEBUG_ERROR, "Fin de downloadMusic\n");
	//printf("11111\n");
	//MB Abril 2010
	if(debugOn)
	{
		strcpy(msgDebug,"Fin de downloadMusic");
		sendDebug(NULL, config[4],msgDebug);
	}
	//MB Abril 2010 para insertar archivos descargados si la lista esta vacia.
//#ifdef YUXING
				if(currentChannel.mp3ChnCount == 0)
				{
					//printf("11112\n");
					TRACE(DEBUG_CRITICAL,"Lanzamos hilo de reproduccion?????\n");
				  pthread_create(&playThread, NULL, (void*) &playAudio, NULL);/// Se crea el hilo con la función playAudio
				  //printf("11113\n");
				}
//#endif

}

int checkConnLog()
{
	int ret = 0;
	pthread_mutex_lock(&logConnLock);
	ret = logConnection;
	pthread_mutex_unlock(&logConnLock);
	return ret;
}

/*
#define SLEEPING 0
#define RUNNING 1
#define ZOMBIE 2
#define NO_EXIST -1

 Esta funcion devuelve el estado de un proceso 

char dameEstado(int PID){
  char file[512];
  DIR *dirp;
  struct dirent *d;
  FILE *fp;
  char estado;

  dirp = opendir("/proc");
  if(dirp == NULL){
	TRACE(DEBUG_CRITICAL, "Error, no puedo abrir el directorio\n");
	return NO_EXIST;
  }
  sprintf(file, "%d", PID);
  while((d = readdir(dirp)) != NULL)
	if(strcmp(file, d->d_name) == 0){
	  sprintf(file, "/proc/%d/status", PID);
	  if((fp = fopen(file, "r")) != NULL){
	  	closedir(dirp);
		fgets(file, 512, fp); //primera linea
		fgets(file, 512, fp); //segunda linea
		sscanf(file, "State:  %c", &estado);
		TRACE(DEBUG_CRITICAL, "El estado del proceso %d es %c\n", PID, estado);
		if(estado == 'Z')
		  return ZOMBIE;
		if(estado == 'S')
		  return SLEEPING;
		if(estado == 'R')
		  return RUNNING;
	if(estado == 'D')
	  return SLEEPING;
		else{
		  TRACE(DEBUG_CRITICAL, "dameEstado: Nunca deberia llegar aqui\n");
	  return ZOMBIE; //ante la duda consideramos que esta zombie
	}
	  }
	}
  closedir(dirp);
  return NO_EXIST;
}

void watchdog()
{
  int ftpThreadPID, zombie_ticks = 0;
  FILE *fPID;

  fPID = fopen("/var/run/watchdog.pid", "w");
  fprintf(fPID, "%d", getpid());
  fclose(fPID);
  while(1){
	//TODO proteger con un semaforo
	pthread_mutex_lock(&ftpThreadPIDLock);
	fPID = fopen("/var/run/ftpThread.pid", "r");
	if(fPID){
	  fscanf(fPID, "%d", &ftpThreadPID);
	  fclose(fPID);
	  switch(dameEstado(ftpThreadPID)){
	  case RUNNING:
	  case SLEEPING:
		TRACE(DEBUG_CRITICAL, "El thread de ftp funciona con normalidad\n");
		zombie_ticks = 0;
		break;
	  case ZOMBIE:
		TRACE(DEBUG_CRITICAL, "El thread de ftp esta zombie\n");
		if(zombie_ticks == 12)
		  clearExit();
		zombie_ticks++;
		break;
	  case NO_EXIST:
		unlink("/var/run/ftpThread.pid");
		sync();
		break;
	  }
	}
	pthread_mutex_unlock(&ftpThreadPIDLock);
	sleep(5);
  }
}

*/

void ftpConnection()
{
	int haveOrdFile = 0, size = 0, haveSdkFile = 0;
	FILE *fPID;
	FILE *HourConFile;
	//MB Marzo 2010
	struct tm pdh, connStartDownload;
	time_t intps;
    
	//struct stat st;
	
	TRACE(DEBUG_CRITICAL,"(FtpThread) Inicio del hilo\n");
	writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Inicio del hilo\n");

	fPID = fopen("/var/run/ftpThread.pid", "w");
	if(fPID){
		fprintf(fPID, "%d", getpid());
		fclose(fPID);
		sync();
	}
	else TRACE(DEBUG_CRITICAL, "(FtpThread) No se puede escribir el PID\n");

	sleep(FTPWAITTIME);
	
	configIndex = -1;

	TRACE(DEBUG_CRITICAL,"Hago el ftpConnect\n");
	
	//if (checkConnLog()) showMessage(-1, 0, MSG_DESC_ORD, MSG_WAIT);
	if (checkConnLog()) showMessage(-1, 0, MSG_CONECTA, MSG_WAIT, 5, 6);//MB Abril 2011

	//5.99C
	downloadLang();
	//5.99X plat 683
	processOrdBack();

	if ((connError=ftpConnect(NULL))) {
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		
		//connError = 3;
		//showMessage(-1, 0, MSG_DESC_ORD, MSG_ERROR);//MB Abril 2011
		pthread_exit(0);
	}

	//MB Marzo 2010
	intps = time(NULL);
	localtime_r(&intps, &pdh);
	connStartDownload.tm_isdst = pdh.tm_isdst;
	connStartDownload.tm_mday = pdh.tm_mday;
	connStartDownload.tm_mon = pdh.tm_mon+1;
	connStartDownload.tm_year = pdh.tm_year+1900;
	connStartDownload.tm_min = pdh.tm_min;
	connStartDownload.tm_sec= pdh.tm_sec;
	connStartDownload.tm_hour = pdh.tm_hour;
    
   
	//Marzo 2013 para comprobar que existe actualizacion de SDK
	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);
	CaesarDecrypt(tmpStrA, 1);
	
	Semaforolog(FTPCONNECTIONLOG, "Intento bloquear IniFileAccessLock\n");
	pthread_mutex_lock(&iniFileAccessLock);
	Semaforolog(FTPCONNECTIONLOG, "IniFileAccessLock bloqueado\n");
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
		fixPath(config[configRR[configIndex]+4], tmpPath);
		TRACE(DEBUG_CRITICAL, "Valor del vector: %d\n", configRR[configIndex]);
		TRACE(DEBUG_CRITICAL, "Valor del path: %s\n", config[configRR[configIndex]+4]);
		pthread_mutex_unlock(&iniFileAccessLock);
		Semaforolog(FTPCONNECTIONLOG, "IniFileAccessLock desbloqueado\n");
		

		if (FtpChdir(tmpPath, netBuf))
		{
			pthread_mutex_lock(&iniFileAccessLock);
			snprintf(tmpStrB, 128, "%s.sdk", config[4]);
			snprintf(tmpStrA, 128, "%s%s.sdk", ordDir, config[4]);
			pthread_mutex_unlock(&iniFileAccessLock);
	
			if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
			{
				ftpMode(); //MB Noviembre 2011 Modo ftp
				if (FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))
				{
					//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
                    
                    
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;
					TRACE(DEBUG_CRITICAL,"Valor de fileSize %d\n", size);
					TRACE(DEBUG_CRITICAL,"Valor de timeDownload %d\n", timeDownload);
					TRACE(DEBUG_CRITICAL,"Valor de bandwidth %d\n", bandwidth);

					haveSdkFile = 1;
				}
				else
				{
					TRACE(DEBUG_CRITICAL, "Ha fallado el ftpGet de descSDK: %s\n", tmpStrB);
					//MB Abril 2010
					if(debugOn)
					{
						snprintf(msgDebug, 48, "Ha fallado el ftpGet de descSDK: %s", tmpStrB);
						msgDebug[strlen(msgDebug)-1] = '\0';
						sendDebug(NULL, config[4],msgDebug);
					}
					//6.00showMessage(-1, 0, MSG_DESC_SDK, MSG_CON_ERR_4,  5, 6);//MB Abril 2011
				}

			}
			else
			{
				TRACE(DEBUG_CRITICAL, "Ha fallado el ftpSize de descSDK: %s\n", tmpStrB);
				//MB Abril 2010
				if(debugOn)
				{
					snprintf(msgDebug, 48, "Ha fallado el ftpSize de descSDK: %s", tmpStrB);
					msgDebug[strlen(msgDebug)-1] = '\0';
					sendDebug(NULL, config[4],msgDebug);
				}
				writeLogConexion("No existe sdk", 1);
				//6.00showMessage(-1, 0, MSG_DESC_SDK, MSG_NO_EXISTE, 5, 6);//MB Abril 2011
			}
		}
		else
		{
			TRACE(DEBUG_CRITICAL, "Ha fallado el ftpChDir de descSDK: %s\n", tmpPath);
			//MB Abril 2010
			if(debugOn)
			{
				snprintf(msgDebug, 48, "Ha fallado el ftpChDir de descSDK: %s", tmpStrB);
				msgDebug[strlen(msgDebug)-1] = '\0';
				sendDebug(NULL, config[4],msgDebug);
			}
			//6.00showMessage(-1, 0, MSG_DESC_SDK, MSG_NO_EXISTE_1, 5, 6);//MB Abril 2011
		}
	}
	else 
	{
		TRACE(DEBUG_CRITICAL, "Ha fallado el ftpLogin de descSDK: %s, %s\n", config[48], tmpStrA);//MB Septiembre 2011 token
		//MB Abril 2010
		if(debugOn)
		{
			snprintf(msgDebug, 48, "Ha fallado el ftpLogin de descSDK: %s, %s", config[48], tmpStrA);//MB Septiembre 2011 token
			msgDebug[strlen(msgDebug)-1] = '\0';
			sendDebug(NULL, config[4],msgDebug);
		}
		pthread_mutex_unlock(&iniFileAccessLock);
		Semaforolog(FTPCONNECTIONLOG, "IniFileAccessLock desbloqueado\n");
		//6.00showMessage(-1, 0, MSG_DESC_SDK, MSG_RTB_ERR1,  5, 6);//MB Abril 2011
	}

	ftpDisconnect();
	
	if (checkConnLog())
	{
		if (haveSdkFile) showMessage(-1, 0, MSG_DESC_SDK, MSG_PROCESANDO,  5, 6);
		//6.00else showMessage(-1, 0, MSG_DESC_SDK, MSG_NO_EXISTE, 5, 6);
	}

	if (haveSdkFile){
	  writeLogConexion("Me he descargado un SDK del servidor", 1);
	  //MB Febrero 2010
	  sendDownload(config[4], tmpStrB, bandwidth);
	  processSdkFile(NULL, NULL, NULL, NULL);
	}
	configIndex = -1;
    if ((connError=ftpConnect(NULL))) {
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		
		//connError = 3;
		//showMessage(-1, 0, MSG_DESC_ORD, MSG_ERROR);//MB Abril 2011
		pthread_exit(0);
	}

	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);
	CaesarDecrypt(tmpStrA, 1);
	
	Semaforolog(FTPCONNECTIONLOG, "Intento bloquear IniFileAccessLock\n");
	pthread_mutex_lock(&iniFileAccessLock);
	Semaforolog(FTPCONNECTIONLOG, "IniFileAccessLock bloqueado\n");
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
		fixPath(config[configRR[configIndex]+4], tmpPath);
		TRACE(DEBUG_CRITICAL, "Valor del vector: %d\n", configRR[configIndex]);
		TRACE(DEBUG_CRITICAL, "Valor del path: %s\n", config[configRR[configIndex]+4]);
		pthread_mutex_unlock(&iniFileAccessLock);
		Semaforolog(FTPCONNECTIONLOG, "IniFileAccessLock desbloqueado\n");
		

		if (FtpChdir(tmpPath, netBuf))
		{
			pthread_mutex_lock(&iniFileAccessLock);
			snprintf(tmpStrB, 128, "%s.ord", config[4]);
			snprintf(tmpStrA, 128, "%s%s.ord", ordDir, config[4]);
			pthread_mutex_unlock(&iniFileAccessLock);
	
			if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
			{
				ftpMode(); //MB Noviembre 2011 Modo ftp
				if (FtpGet(tmpStrA, tmpStrB, FTPLIB_TEXT, netBuf))
				{
					//MB Marzo 2010
					intps= time(NULL);
					localtime_r(&intps, &pdh);
                    
                    
					timeDownload = (int) difftime(intps, mktime(&connStartDownload));
					if (timeDownload == 0)
						bandwidth = 0;
					else
					  	bandwidth = size/timeDownload;
					TRACE(DEBUG_CRITICAL,"Valor de fileSize %d\n", size);
					TRACE(DEBUG_CRITICAL,"Valor de timeDownload %d\n", timeDownload);
					TRACE(DEBUG_CRITICAL,"Valor de bandwidth %d\n", bandwidth);

					haveOrdFile = 1;
				}
				else
				{
					TRACE(DEBUG_CRITICAL, "Ha fallado el ftpGet de descORD: %s\n", tmpStrB);
					//MB Abril 2010
					if(debugOn)
					{
						snprintf(msgDebug, 48, "Ha fallado el ftpGet de descORD: %s", tmpStrB);
						msgDebug[strlen(msgDebug)-1] = '\0';
						sendDebug(NULL, config[4],msgDebug);
					}
					writeLog("errorftp#ERR-114 ftpGet", 1, 0);  // tarea 26 //6.00 plat 301
					showMessage(-1, 0, MSG_DESC_ORD, MSG_CON_ERR_4,  5, 6);//MB Abril 2011
				}
				//5.99X plat 683
				if ((HourConFile= fopen(CONNENDFILE, "w+")) != NULL) 
				{
	
				fprintf(HourConFile, "%d:%d:%d:%d:%d:%d\n",connStartDownload.tm_hour, connStartDownload.tm_min, connStartDownload.tm_sec, connStartDownload.tm_mday, connStartDownload.tm_mon, connStartDownload.tm_year);
				fflush(HourConFile);
				fsync(fileno(HourConFile));
				dateConnEnd = 1;
				fclose(HourConFile);
				}

			}
			else
			{
				TRACE(DEBUG_CRITICAL, "Ha fallado el ftpSize de descORD: %s\n", tmpStrB);
				//MB Abril 2010
				if(debugOn)
				{
					snprintf(msgDebug, 48, "Ha fallado el ftpSize de descORD: %s", tmpStrB);
					msgDebug[strlen(msgDebug)-1] = '\0';
					sendDebug(NULL, config[4],msgDebug);
				}
				writeLogConexion("No existe ord", 1);
				//showMessage(-1, 0, MSG_DESC_ORD, MSG_NO_EXISTE);//MB Abril 2011
				//5.99X plat 683
				if ((HourConFile= fopen(CONNENDFILE, "w+")) != NULL) 
				{
				fprintf(HourConFile, "%d:%d:%d:%d:%d:%d\n",connStartDownload.tm_hour, connStartDownload.tm_min, connStartDownload.tm_sec, connStartDownload.tm_mday, connStartDownload.tm_mon, connStartDownload.tm_year);
				fflush(HourConFile);
				fsync(fileno(HourConFile));
				dateConnEnd = 1;
				fclose(HourConFile);
				}
			}
		}
		else
		{
			TRACE(DEBUG_CRITICAL, "Ha fallado el ftpChDir de descORD: %s\n", tmpPath);
			//MB Abril 2010
			if(debugOn)
			{
				snprintf(msgDebug, 48, "Ha fallado el ftpChDir de descORD: %s", tmpStrB);
				msgDebug[strlen(msgDebug)-1] = '\0';
				sendDebug(NULL, config[4],msgDebug);
			}
			showMessage(-1, 0, MSG_DESC_ORD, MSG_NO_EXISTE_1, 5, 6);//MB Abril 2011
		}
	}
	else 
	{
		TRACE(DEBUG_CRITICAL, "Ha fallado el ftpLogin de descORD: %s, %s\n", config[48], tmpStrA);//MB Septiembre 2011 token
		//MB Abril 2010
		if(debugOn)
		{
			snprintf(msgDebug, 48, "Ha fallado el ftpLogin de descORD: %s, %s", config[48], tmpStrA);//MB Septiembre 2011 token
			msgDebug[strlen(msgDebug)-1] = '\0';
			sendDebug(NULL, config[4],msgDebug);
		}
		pthread_mutex_unlock(&iniFileAccessLock);
		Semaforolog(FTPCONNECTIONLOG, "IniFileAccessLock desbloqueado\n");
		writeLog("errorftp#ERR-320:Usuario / Password no valido", 1, 0);  // TAREA 26 6.00 //6.00 plat 301
		showMessage(-1, 0, MSG_DESC_ORD, MSG_RTB_ERR1,  5, 6);//MB Abril 2011
	}

	ftpDisconnect();
	
	if (checkConnLog())
	{
		if (haveOrdFile) showMessage(-1, 0, MSG_DESC_ORD, MSG_PROCESANDO,  5, 6);
		else showMessage(-1, 0, MSG_DESC_ORD, MSG_ERROR, 5, 6); //showMessage(-1, 0, MSG_DESC_ORD, MSG_NO_EXISTE);MB Abril 2011
	}

	if (haveOrdFile){
	  writeLogConexion("Me he descargado un ORD del servidor", 1);
	  //5.99x pLAT 683
	  remove(ORDBACK);
	  //MB Febrero 2010
	  sendDownload(config[4], tmpStrB, bandwidth);
	  processOrdFile(NULL, NULL, NULL, NULL);
	}
	configIndex = -1;
	if (checkConnLog()) showMessage(-1, 0, MSG_PROCESANDO, MSG_PUB, 5, 6);
	writeLogConexion("Procesando publicidad", 1);
	TRACE(DEBUG_CRITICAL, "Antes del downloadPub\n");
	downloadPub();
	TRACE(DEBUG_CRITICAL, "Despues del downloadPub\n");

	//MB Abril 2009 cambio de orden en descarga primero publicidad
	if (stopConn == 0)
	{
	writeLogConexion("Procesando canciones incompletas", 1);
	TRACE(DEBUG_CRITICAL, "Antes del downloadUncompletedFiles\n");
	configIndex = -1;
	downloadUncompleteFiles();
	TRACE(DEBUG_CRITICAL, "Despues del downloadUncompletedFiles\n");
	}
	if (stopConn == 0)
	{
	writeLogConexion("Procesando Musica", 1);
	if (checkConnLog()) showMessage(-1, 0, MSG_PROCESANDO, MSG_MUSICA, 5, 6);
	TRACE(DEBUG_CRITICAL, "jjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjjj\n");
	configIndex = -1;
	downloadMusic();
	//printf("11114\n");
	TRACE(DEBUG_CRITICAL, "(FtpThread) Despuès de downloadMusic\n");
	writeLogHilo(DEBUG_CRITICAL,"(FtpThread) de downloadMusic\n");
	}

	//MB Febrero 2010 para subir log en cada conexión
	if (!getLogProcess)
	{
		//printf("11115\n");
		writeLogConexion("Procesando GETLOG conexión", 1);
		//printf("11116\n");
		procGetlog(serverOrderList[6].keyCode);
		//printf("11117\n");
	}
	getLogProcess = 0;
	TRACE(DEBUG_CRITICAL, "getLogProcess vale......%d\n",getLogProcess);
	
	pthread_mutex_lock(&endConnWorkLock);
	endConnWork = 1;
	pthread_mutex_unlock(&endConnWorkLock);
	
	TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo\n");
	writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo\n");
	//printf("11118\n");
	pthread_exit(0);
}

void updateStartConnTime()
{
	int tmp, period;
	
	period = 1;
	
	pthread_mutex_lock(&iniFileAccessLock);
	if ((strlen(config[2]))>0)
	{
	 	tmp = atoi(config[2]);
	 	if ((tmp>0) && (tmp<366)) period = tmp;
	}
	pthread_mutex_unlock(&iniFileAccessLock);
	
	connStart.day += period;
	//MB Septiembre 2009 cambio para fallo en calculo de dias cuando se cambia la fecha.
	/*if(dateChng)
	{
		connStart.day += period-1;
		dateChng = 0;
	}
	else
		connStart.day += period;*/
	
	if (connStart.day > getDaysOfMonth(connStart.month, connStart.year))
	{
	 	connStart.day -= getDaysOfMonth(connStart.month, connStart.year);
	 	connStart.month++;
	 	if (connStart.month>12)
	 	{
	   		connStart.month = 1;
	   		connStart.year++;
	 	}
	}
	TRACE(DEBUG_CRITICAL, "Dia conexion2????????? : %d\n",connStart.day);
}

void updateEndConnTime()
{
	char *tmpBuff, *ptr, tmpStrBuff[20];
	int endConnMinutes, tmpHour, tmpMin, tmp;

	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrBuff, config[5], 20);
	//By MB para tiempo de conexion forzada
	//if(forceConnectionFlag == 1 && connectedBox == 2)
	//{
	//	TRACE(DEBUG_CRITICAL, "DENTRO DE CONEXION FORZADA\n");
	//	//strncpy(tmpStrBuff, config[60], 20);//MB Mayo 2011 token
	//	strncpy(tmpStrBuff, config[63], 20);//MB Septiembre 2011 token
	//}
	//else //// Comentado el control horario de las conexiones RTB
		strncpy(tmpStrBuff, config[5], 20);
	pthread_mutex_unlock(&iniFileAccessLock);
			
	tmpHour = 1;
	tmpMin = 0;
	
	if ((ptr = strtok_rr(tmpStrBuff, ':', &tmpBuff))!=NULL)
	{
	 	if (strlen(ptr)>0)
	 	{
	  		tmp = atoi(ptr);
	  		if ((tmp>=0)&&(tmp<24)) tmpHour = tmp;
	 	}
	}
	
	if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
	{
	 	if (strlen(ptr)>0)
	 	{
	  		tmp = atoi(ptr);
	  		if ((tmp>=0)&&(tmp<60))
	  		{
	   			tmpMin = tmp;
	   			if ((tmp==0)&&(tmpHour==0)) tmpHour = 1;
	  		}
	 	}	
	}
	
	endConnMinutes = ((connStart.hour + tmpHour)*60) + (connStart.minute + tmpMin);
	
	connEnd.hour = ((int)(endConnMinutes/60))%24;
	/*connEnd.minute = endConnMinutes%60;
	connEnd.second = connStart.second;
	connEnd.day = connStart.day;
	connEnd.month = connStart.month;
	connEnd.year = connStart.year;*/

	//By MB para asegurarnos que la hora de fin de conexion no excede de las 9
	//if(connEnd.hour >= 9 && forceConnectionFlag != 1 && connectedBox == 2)//falta probar con conexión RTB, funciona BY MB para RTB. 
	//{
	//	TRACE(DEBUG_CRITICAL, "SOBREPASAMOS LA CONEXION\n");
	//	connEnd.hour = 8;
	//	connEnd.minute = 59;
	//	connEnd.second = 0;
	//	connEnd.day = connStart.day;
	//	connEnd.month = connStart.month;
	//	connEnd.year = connStart.year;
	//}
	//else//// Comentado el control horario de las conexiones RTB
	{
		connEnd.minute = endConnMinutes%60;
		connEnd.second = connStart.second;
		connEnd.day = connStart.day;
		connEnd.month = connStart.month;
		connEnd.year = connStart.year;
	}

	if ((connEnd.hour < connStart.hour) || ((connEnd.hour == connStart.hour)&&(connEnd.minute < connStart.minute)))
	{
	 	connEnd.day++;

	 	if (connEnd.day > getDaysOfMonth(connEnd.month, connEnd.year))
	 	{
	  		connEnd.day -= getDaysOfMonth(connEnd.month, connEnd.year);
	  		connEnd.month++;
	  		if (connEnd.month>12)
	  		{
					connEnd.month = 1;
					connEnd.year++;
	  		}
	 	}
	}
}

void initConnStart()
{
	FILE *HourFile;
	int tmp = 1, horaConexion, nSerie, lineCounter = 0;
	char *tmpBuff, *ptr, tmpStrBuff[FILEBUFFSIZE], tmpNserie[7], lineBuffer[FILEBUFFSIZE], aux[45];
	struct tm pdh ;
	time_t intps;
    
	
	pthread_mutex_lock(&iniFileAccessLock);
	strncpy(tmpStrBuff, config[1], 20);
	strncpy(tmpNserie, config[4], 7);//By MB Abril 2009
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(aux, 45, "Hora inicio config[1]: %s", tmpStrBuff);
	writeLogConexion(aux, 1);
	snprintf(aux, 45, "Numero de serie config[4]: %s", tmpNserie);
	writeLogConexion(aux, 1);
	/*connStart.hour = 1;
	connStart.minute = 0;
	connStart.second = 0;*/
	

	//BY MB Marzo 2009 para conseguir siempre una hora válida.
	if (strlen(tmpNserie) == 6)
	{
		nSerie = atoi(tmpNserie);
		TRACE(DEBUG_CRITICAL, "Numero de serie magia potagia %d\n", nSerie);
		horaConexion = (nSerie%8)+1;
		TRACE(DEBUG_CRITICAL, "Hora conexion magia potagia %d\n", horaConexion);
		writeLogConexion("Seleccionada Hora conexion del numero de serie", 1);
	}

	else
	{
		srand (time(NULL));
		horaConexion = (rand() % 7) + 1;
		TRACE(DEBUG_CRITICAL, "Falla numero de serie %d\n", horaConexion);
		writeLogConexion("Seleccionada Hora conexion aleatoria", 1);
	}

	
		connStart.hour = horaConexion;
		connStart.minute = 0;
		connStart.second = 0;
		TRACE(DEBUG_CRITICAL, "No tenemos Hora Antigua : %d\n",connStart.hour);


	if (hourExist == 1 && !changeIni)
	{
		TRACE(DEBUG_CRITICAL, "1111111111111111\n");
		
		if ((HourFile = fopen(CONNSTART_FILE, "r")) != NULL)
		{
				pthread_mutex_lock(&iniFileAccessLock);
				TRACE(DEBUG_CRITICAL, "2222222222222222\n");
				if (readLine(HourFile, lineBuffer, &lineCounter, NULL)>0)
				{
					TRACE(DEBUG_CRITICAL, "33333333333333333\n");
					strncpy(tmpStrBuff, lineBuffer, 41);
				}
				TRACE(DEBUG_CRITICAL, "4444444444444444\n");
				writeLogConexion("Seleccionada Hora conexion del fichero HoraConexion", 1);
				fclose(HourFile);
				pthread_mutex_unlock(&iniFileAccessLock);
				
		}
		
	}
    TRACE(DEBUG_CRITICAL, "555555555555555\n");
	TRACE(DEBUG_CRITICAL, "tmpStrBuff : %s\n",tmpStrBuff);
	
	
	if ((ptr = strtok_rr(tmpStrBuff, ':', &tmpBuff))!=NULL)
	{
		snprintf(aux, 45, "ptrHora: %s", ptr);
		writeLogConexion(aux, 1);
		if (strlen(ptr)>0)
		{
			tmp = atoi(ptr);
			//if ((tmp>=0)&&(tmp<24)) connStart.hour = tmp;
			//MB Marzo 2009 para probar RTB este entre la 1 y las 9
			TRACE(DEBUG_CRITICAL, "TMP : %d\n",tmp);
			//snprintf(aux, 45, "tmpHora: %d", tmp);
			//writeLogConexion(aux);
			if ((tmp>=0)&&(tmp<24)){ 
				/*if((connectedBox == 2) && ((tmp>=1)&&(tmp<9)))
					connStart.hour = tmp;
				else if (connectedBox == 1)*/// Comentado el control horario de las conexiones RTB
					connStart.hour = tmp;
				snprintf(aux, 45, "Hora leida de hora de conexion o ini: %d", connStart.hour);
				writeLogConexion(aux,1);
			}

			TRACE(DEBUG_CRITICAL, "VALOR LEIDO,HORA ACTUALIZACION: %d\n",connStart.hour);
		}
	}
	
	if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
	{
		//snprintf(aux, 45, "ptrminutos: %s", ptr);
		//writeLogConexion(aux);
		if (strlen(ptr)>0)
		{
			/*if((connectedBox == 1) || ((connectedBox == 2) && ((tmp>=1)&&(tmp<9))))*/// Comentado el control horario de las conexiones RTB
			{
			tmp = atoi(ptr);
			//snprintf(aux, 45, "tmpminutos: %d", tmp);
			//writeLogConexion(aux);
			if ((tmp>=0)&&(tmp<60)) 
			{
				connStart.minute = tmp;
			snprintf(aux, 45, "Minuto leido de hora de conexion o ini: %d", connStart.minute);
				writeLogConexion(aux, 1);
			}
			}
		}
	}
	TRACE(DEBUG_CRITICAL, "HORA ACTUALIZACION EN CONNSTART: %d:%d\n",connStart.hour,connStart.minute);
	snprintf(aux, 45, "Hora inicio definitiva: %d", connStart.hour);
	writeLogConexion(aux, 1);
	snprintf(aux, 45, "Minuto inicio definitivo: %d", connStart.minute);
	writeLogConexion(aux, 1);
	intps = time(NULL);
	localtime_r(&intps, &pdh);
    

	connStart.day = pdh.tm_mday;
	connStart.month = pdh.tm_mon+1;
	connStart.year = pdh.tm_year+1900;

	updateEndConnTime();
	
	connCurrent.hour = pdh.tm_hour;
	connCurrent.minute = pdh.tm_min;
	connCurrent.second = pdh.tm_sec;
	connCurrent.day = pdh.tm_mday;
	connCurrent.month = pdh.tm_mon+1;
	connCurrent.year = pdh.tm_year+1900;


	if (!(checkTimes(&connStart, &connCurrent, &connEnd)))
	{
		
		if ((connStart.hour < pdh.tm_hour) || ((connStart.hour == pdh.tm_hour)&&(connStart.minute <= pdh.tm_min))
			|| ((connStart.hour == pdh.tm_hour)&&(connStart.minute == pdh.tm_min)&&(connStart.second <= pdh.tm_sec)))
		{
			connStart.day++;

			if (connStart.day>getDaysOfMonth(connStart.month, connStart.day))
			{
				connStart.day -= getDaysOfMonth(connStart.month, connStart.year);
				connStart.month++;
				if (connStart.month>12)
				{
					connStart.month = 1;
					connStart.year++;
				}
			}
		}
		TRACE(DEBUG_CRITICAL, "Dia conexion????????? : %d\n",connStart.day);
		updateEndConnTime();
	}
	
	//BY MB Abril 2009 creamos el fichero para guardar la hora antigua.
	if (changeIni || firstIni)
	{
	if ((HourFile = fopen(CONNSTART_FILE, "w+")) != NULL) 
		{
			fprintf(HourFile, "%d:%d\n",connStart.hour, connStart.minute);
			fflush(HourFile);
			fsync(fileno(HourFile));
			fclose(HourFile);
			hourExist = 1;
			writeLogConexion("Escrita Hora de conexion en fichero HoraConexion", 1);
		}
	}

	pthread_mutex_lock(&stopConnLock);
	stopConn = 0;
	pthread_mutex_unlock(&stopConnLock);
}

void dateChanged()
{
	struct tm pdh;
	time_t intps;
	struct stat st;
	
	TRACE(DEBUG_CRITICAL, "Fecha cambiada\n");
	//dateChng = 1;//MB Septiembre 2009
	

#ifdef YUXING
	  if (connThread != 0)
	    {
#endif

		TRACE(DEBUG_CRITICAL, "Actualizando fechas conexión\n");
		if (forceConnectionFlag == 1)
	 	{
			intps = time(NULL);
			localtime_r(&intps, &pdh);
            
           
			connStart.hour = pdh.tm_hour;
	  		connStart.minute = pdh.tm_min;
	  		connStart.second = pdh.tm_sec;
	  		connStart.day = pdh.tm_mday;
	  		connStart.month = pdh.tm_mon+1;
	  		connStart.year = pdh.tm_year+1900;
	  		updateEndConnTime();
	 	}
		else initConnStart();
	}

#ifdef YUXING
	  if (mainThread != 0)
	    {
#endif

		pthread_mutex_lock(&boxBlockedLock);
		if (!boxBlocked)
		{
			TRACE(DEBUG_CRITICAL, "Reiniciando publicidad\n");
			pthread_mutex_unlock(&boxBlockedLock);
	
			pthread_mutex_lock(&stopPubLock);
			stopPub = 1;
			pthread_mutex_unlock(&stopPubLock);
			if (pauseAudioFlag==0)
			{
				while(endStopPub==0) sleep(1);
			}
			
			pthread_mutex_lock(&endStopPubLock);
			endStopPub = 0;
			pthread_mutex_unlock(&endStopPubLock);
			
			if (pauseAudioFlag==0)
			{
			pthread_mutex_lock(&stopPubLock);
			stopPub = 0;
			pthread_mutex_unlock(&stopPubLock);//prueba para cambio de fecha y hora y no bloqueeeeee
			}


			//cAMBIO 0980710
			
			pthread_mutex_lock(&stopCanLock);
			stopCan = 2;
			TRACE(DEBUG_CRITICAL, "StopCaon =2\n");
			pthread_mutex_unlock(&stopCanLock);
			/*deleteCanEventList();	
			deleteCanList();
			TRACE(DEBUG_CRITICAL, "stopCan a 1 ¿¿¿¿¿¿¿¿¿¿¿¿¿\n");
			errorDisp = parseCanFile(CANFILE, 0);
			TRACE(DEBUG_CRITICAL, "parseCAn devuelve : %d\n",errorDisp);
			if(!errorDisp)
			{
			generateCanEventList();
			changeChannelHour = 1;
			stopCan = 1;
			pthread_mutex_lock(&endStopCanLock);
			endStopCan = 1;
			TRACE(DEBUG_CRITICAL, "endStopCan1 ¿¿¿¿¿¿¿¿¿¿¿¿¿\n");
			pthread_mutex_unlock(&endStopCanLock);
			}*/
			
			pthread_mutex_lock(&endStopCanLock);
			endStopCan = 1;
			TRACE(DEBUG_CRITICAL, "endStopCan1 ¿\n");
			pthread_mutex_unlock(&endStopCanLock);
			if (stat(CANFILE, &st)!=-1)
			{
				TRACE(DEBUG_CRITICAL, "Antes del whileeee\n");
				if (pauseAudioFlag==0)
				{
					while(endStopCan==0) sleep(1);
				}
			}
			pthread_mutex_lock(&stopCanLock);
			stopCan = 1;
			TRACE(DEBUG_CRITICAL, "StopCanñ =0\n");
			pthread_mutex_unlock(&stopCanLock);

			deleteCanEventList();	
			deleteCanList();
			errorDisp = parseCanFile(CANFILE, 0);
			TRACE(DEBUG_CRITICAL, "parseCAnss devuelve : %d\n",errorDisp);
			if(!errorDisp)
			{
			generateCanEventList();
			changeChannelHour = 1;
			generateChangeChannel = 1;//5.98
			pthread_mutex_lock(&stopCanLock);
			stopCan = 0;
			pthread_mutex_unlock(&stopCanLock);

			pthread_mutex_lock(&endStopCanLock);
			endStopCan = 1;
			TRACE(DEBUG_CRITICAL, "endStopCan1 ¿¿\n");
			pthread_mutex_unlock(&endStopCanLock);
			}
			
			pthread_mutex_lock(&endStopCanLock);
			endStopCan = 0;
			TRACE(DEBUG_CRITICAL, "endStopCan+ =0\n");
			pthread_mutex_unlock(&endStopCanLock);
	
			pthread_mutex_lock(&stopCanLock);
			stopCan = 0;
			TRACE(DEBUG_CRITICAL, "StopCan+ =0\n");
			pthread_mutex_unlock(&stopCanLock);

		}
		else pthread_mutex_unlock(&boxBlockedLock);
	  }
	  


#ifdef YUXING
	  if (canThread != 0)
	    {

	  pthread_mutex_lock(&boxBlockedLock);
		if (!boxBlocked)
		{
			//Mayo 2010
			TRACE(DEBUG_CRITICAL, "Reiniciando horarios canal\n");
			first=1;
			pthread_mutex_unlock(&boxBlockedLock);

			pthread_mutex_lock(&stopCanLock);
			stopCan = 2;
			pthread_mutex_unlock(&stopCanLock);
			if ((stat(CANFILE, &st)!=-1) && (errorDisp == 0))
				while(endStopCan==0) sleep(1);

			TRACE(DEBUG_CRITICAL, "vuelta de endStopppppppppppppppppppppppppppp\n");
			pthread_mutex_lock(&endStopCanLock);
			endStopCan = 0;
			pthread_mutex_unlock(&endStopCanLock);
	
			pthread_mutex_lock(&stopCanLock);
			stopCan = 0;
			pthread_mutex_unlock(&stopCanLock);
			
	
		}
		else pthread_mutex_unlock(&boxBlockedLock);
	}
#endif//090'710
	  
}

//MB Julio 2011 para controlar todas las excepciones de conexión creamos metodo de escritura de archivos
void writeAMP3()
{
	FILE *downloadAMP3;
	aMp3=downloadFileCountMusic-downloadCount;
	TRACE(DEBUG_CRITICAL,"AMP3 vale %d\n",aMp3);
	//TRACE(DEBUG_CRITICAL,"antes de DOWNLOADEDAMP3\n");
	if ((downloadAMP3 = fopen(DOWNLOADEDAMP3, "w+")) != NULL) 
		{
			//TRACE(DEBUG_CRITICAL,"dentro de DOWNLOADEDAMP3\n");
			fprintf(downloadAMP3, "%d\n",aMp3);
			fflush(downloadAMP3);
			fsync(fileno(downloadAMP3));
			fclose(downloadAMP3);
			//writeLogConexion("Escrito el numero de ficheros musicales que faltan por decargar", 1);
		}
	//5.98
	if ((downloadAMP3 = fopen(DOWNLOADEDAMP3COUNT, "w+")) != NULL) 
		{
			//TRACE(DEBUG_CRITICAL,"dentro de DOWNLOADEDAMP3\n");
			fprintf(downloadAMP3, "%d\n",downloadCount);
			fflush(downloadAMP3);
			fsync(fileno(downloadAMP3));
			fclose(downloadAMP3);
			//writeLogConexion("Escrito el numero de ficheros musicales que faltan por decargar", 1);
		}
}

//MB Julio 2011 para controlar todas las excepciones de conexión creamos metodo de escritura de archivos
void writeCMP3()
{
	FILE *downloadCMP3;
	cMp3=downloadFileCount-downloadCountPub;
	TRACE(DEBUG_CRITICAL,"CMP3 vale %d\n",cMp3);
	if ((downloadCMP3 = fopen(DOWNLOADEDCMP3, "w+")) != NULL) 
		{
			fprintf(downloadCMP3, "%d\n",cMp3);
			fflush(downloadCMP3);
			fsync(fileno(downloadCMP3));
			fclose(downloadCMP3);
			//writeLogConexion("Escrito el numero de ficheros de publicidad que faltan por decargar", 1);
		}
	//5.98
	if ((downloadCMP3 = fopen(DOWNLOADEDCMP3COUNT, "w+")) != NULL) 
		{
			fprintf(downloadCMP3, "%d\n",downloadCountPub);
			fflush(downloadCMP3);
			fsync(fileno(downloadCMP3));
			fclose(downloadCMP3);
			//writeLogConexion("Escrito el numero de ficheros de publicidad que faltan por decargar", 1);
		}
}

//MB Noviembre 2011
//Cambio a modo FTP
void ftpMode()
{
	/*char modeFtp[2]="";
	TRACE(DEBUG_CRITICAL, "El modo FTPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPP\n");
	strncpy(modeFtp, config[70],1);
	TRACE(DEBUG_CRITICAL, "El modo FTP es %s\n", modeFtp); 
	if ((strcmp(modeFtp,"P"))==0)
	{
		TRACE(DEBUG_CRITICAL, "El modo FTPASIVOOOOOOOOOO\n");
		FtpOptions(1, 1, netBuf);
	}*/

	char modeFtp[2]="";
	TRACE(DEBUG_CRITICAL, "El modo FTPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPPP\n");
	strcpy(modeFtp, modeFtpG);
	TRACE(DEBUG_CRITICAL, "El modo FTP!!!! es %s\n", modeFtp); 
	if ((strcmp(modeFtp,"P"))==0)
	{
		TRACE(DEBUG_CRITICAL, "El modo FTPASIVOOOOOOOOOO\n");
		FtpOptions(1, 1, netBuf);
	}
	
	
}


//Para procesar actualizaciones de SDK
int processSdkFile(char *file, char *ftp, char *udp, char *serial)
{
	FILE *fp;
	char lineBuffer[FILEBUFFSIZE], *ptr, *tmpBuffer, *result, nSerie[7];
	int i, j, lineCounter, padCount ,nret = 0;
	
	TRACE(DEBUG_CRITICAL,"Inicio de ProcessSDKFile\n");
	writeLogHilo(DEBUG_CRITICAL,"Inicio de ProcessSDKFile\n");
	
	serverOrderCountSdk = 0;
	
	if (file==NULL)
	{
		pthread_mutex_lock(&iniFileAccessLock);
		strncpy(nSerie, config[4], 6);
		pthread_mutex_unlock(&iniFileAccessLock);
		nSerie[6] = '\0';
		snprintf(tmpStrA, 128, "%s%s.sdk", ordDir, nSerie);
	}
	else
	{
		strncpy(nSerie, serial, 6);
		nSerie[6] = '\0';
		snprintf(tmpStrA, 128, "%s%s.sdk", ordDir, nSerie);
	}
	
	fp = fopen(tmpStrA, "r");
	if (fp!=NULL)
	{
		for(i=0;i<SERVERORDERSSDK;i++)
		{
			memset(&serverOrderListSdk[i], '\0', sizeof(ServerOrder));
			serverOrderListSdk[i].mustProcess = 0;
		}
	
		while(readLine(fp, lineBuffer, &lineCounter, NULL)>0)
		{
		  TRACE(DEBUG_CRITICAL, "Linea del SDK: -> %s\n", lineBuffer);
			for(i=0;i<SERVERORDERSSDK;i++)
			{
				if (((ptr = strstr(lineBuffer, serverOrdersSdk[i]))!=NULL) && (ptr == &lineBuffer[0]))
				{
					padCount = 0;
					for(j=0;j<strlen(lineBuffer);j++)
					{
						if (lineBuffer[j]=='#') padCount++;
						//if (lineBuffer[j]=='&') padCountMd5++;
					}
	
					if (padCount==1)
					{
						result = strtok_rr(lineBuffer, '#', &tmpBuffer);
						result = strtok_rr(NULL, '#', &tmpBuffer);
						if ((result!=NULL) && (strlen(result)>0))
						{
							serverOrderListSdk[i].mustProcess = 1;
							strncpy(serverOrderListSdk[i].order, serverOrdersSdk[i], strlen(serverOrdersSdk[i]));
							serverOrderListSdk[i].order[strlen(serverOrdersSdk[i])] = '\0';
							strncpy(serverOrderListSdk[i].keyCode, result, 16);
							serverOrderListSdk[i].keyCode[strlen(serverOrderListSdk[i].keyCode)-1] = '\0';
						}
						
					}
				
	
					break;
				}
			}
			usleep(FTPKEEPALIVE);
		}
	
		fclose(fp);
	
		snprintf(tmpStrA, 128, "%s%s.sdk", ordDir, nSerie);
		remove(tmpStrA);
	}

	Semaforolog(ORDENESLOG, "Inicio procesado de ordenes\n");

	//MB Abril 2010
	if(debugOn)
	{
		strcpy(msgDebug,"Inicio procesado de ordenes");
		sendDebug(NULL, config[4],msgDebug);
	}

	for(i=0;i<SERVERORDERSSDK;i++)
	{
		if (serverOrderListSdk[i].mustProcess)
		{
			switch(i)
			{

				//Marzo 2013 nueva orden update sw teclado
				case 0:
					TRACE(DEBUG_CRITICAL, "Procesando UPTEC\n");
					writeLogConexion("Procesando UPTEC", 1);
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando UPTEC");
						sendDebug(NULL, config[4],msgDebug);
					}
					nret = procUptec(serverOrderListSdk[i].keyCode);
					Semaforolog(ORDENESLOG,"Proceso UPTEC\n");
					

				break;

				//Marzo 2013 nueva orden update SDK teclado
				case 1:
					TRACE(DEBUG_CRITICAL, "Procesando UPSDK\n");
					writeLogConexion("Procesando UPSDK", 1);
					//MB Abril 2010
					if(debugOn)
					{
						strcpy(msgDebug,"Procesando UPSDK");
						sendDebug(NULL, config[4],msgDebug);
					}
					nret = procUpsdk(serverOrderListSdk[i].keyCode);
					Semaforolog(ORDENESLOG,"Proceso UPSDK\n");
					

				break;
	

				default:
				break;
			}
		}
	}
	

	Semaforolog(ORDENESLOG,"Fin del procesado de sdk\n\n\n");

	TRACE(DEBUG_CRITICAL,"Final de processSdkFile\n");
	writeLogHilo(DEBUG_CRITICAL,"Final de processSdkFile\n");

	//MB Abril 2010
	if(debugOn)
	{
		strcpy(msgDebug,"Final de processSdkFile");
		sendDebug(NULL, config[4],msgDebug);
	}
	if(!nret)
	{
		deleteSdkFile();
		clearExit();
	}
	if(nret == -1)
	{
		deleteSdkFile();
	}
	return 0;
}

void deleteSdkFile()
{
	if ((connError=ftpConnect(NULL))) {
		if (registrando) return;
		pthread_mutex_lock(&endConnWorkLock);
		endConnWork = 1;
		pthread_mutex_unlock(&endConnWorkLock);
		TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
		//connError = 3;//MB Abril 2011
		pthread_exit(0);
	}
	
	
	pthread_mutex_lock(&iniFileAccessLock);
	//strncpy(tmpStrA, config[46], 128);//MB Mayo 2011 token
	strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 2011 token
	pthread_mutex_unlock(&iniFileAccessLock);
	CaesarDecrypt(tmpStrA, 1);
	
	pthread_mutex_lock(&iniFileAccessLock);
	//if (FtpLogin(config[45], tmpStrA, netBuf))//MB Mayo 2011 token
	if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
	{
	 fixPath(config[configRR[configIndex]+4], tmpPath);
	 pthread_mutex_unlock(&iniFileAccessLock);
	 
	 if (FtpChdir(tmpPath, netBuf))
	 {
	  pthread_mutex_lock(&iniFileAccessLock);
	  snprintf(tmpStrB, 128, "%s.sdk", config[4]);
	  pthread_mutex_unlock(&iniFileAccessLock);
	 
	  if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
	  {
	   //FtpDelete(tmpStrB, netBuf);
		ftpMode();
		if (FtpDelete(tmpStrB, netBuf))
		{
	     //MB Febrero 2011
		 writeLogConexion("Delete sdk correcto", 1);
		}
	    else
		{
		 //MB Febrero 2011
		 writeLogConexion("Fallo delete sdk FTPDelete", 1);
	    }
	  }
	  else
	  {
		 //MB Febrero 2011
		writeLogConexion("Fallo delete sdk FTPSize", 1);
      }
	  
	 }
	 else
	 {
	  //MB Febrero 2011
      writeLogConexion("Fallo delete sdk FTPChdir", 1);
	 }
	}
	/*else
	 pthread_mutex_unlock(&iniFileAccessLock);*/
	else
	{
	 //MB Febrero 2011
     writeLogConexion("Fallo delete sdk FTPLogin", 1);
	 pthread_mutex_unlock(&iniFileAccessLock);
	}
	
	ftpDisconnect();
}

//Hilo progreso actualizacion uptec
static void * Progress_Display_TaskTec(void *args)
{
	int progress = 0;
	char line2[128], line3[128];
	updateSDK = 1;
	sprintf(line2, MSG_UPSDK);
	setline(3, line2);
	YX_API_LCD_Set_Display(1);

	while(1)
	{
		if(updateSDK)
		{
			progress = YX_API_FRP_Get_Burning_Progress();
			snprintf(line3, 128, "                   %i%%%%          ", progress);
			setline(4, line3);
			usleep(400000);
		}
		else
			break;
	}

	return (void*)NULL;
}

//Hilo progreso actualizacion upsdk
static void * Progress_Display_TaskSdk(void *args)
{
	int progress = 0;
	updateSDK = 1;
	extern char line2[128], line3[128];
	sprintf(line2, MSG_UPSDK);
	setline(3, line2);
	YX_API_LCD_Set_Display(1);

	while(1)
	{
		Hybroad_upgrade_percent(&progress);
		snprintf(line3, 128, "                   %i%%%%          ", progress);
		setline(4, line3);
		usleep(200000);
		if(progress >= 100)
			break;
	}

	return (void*)NULL;
}

//5.99X Plat 683
void insertOrd(char *order)
{
	FILE *fp;
	char backOrd[128];
	snprintf(backOrd, 128, "%slocalb.ord", ordDir);
	if ((fp = fopen(backOrd, "a")) != NULL) {
			
			fprintf(fp, "%s\n", order);
			TRACE(DEBUG_CRITICAL,"orden escrita es  %s\n", order);
			
			fflush(fp);
			fsync(fileno(fp));
			fclose(fp);
		}


}
//5.99X Plat 683
void processOrdBack()
{


	struct stat st;
	
	if (stat(ORDBACK, &st) == 0)
	{
		sendEntidad(config[4], "PROCESANDO", "ORDENES", "LOCAL",  1);
	
		TRACE(DEBUG_CRITICAL,"EXISTE ORD LOCAL......\n");
		processOrdFile(ORDBACK, NULL, NULL, "localb");
		
		remove(ORDBACK);
		TRACE(DEBUG_CRITICAL,"BORRADO ORD LOCAL......\n");
			
	}
	
}

/** @brief Crea el directorio de Backup /BACK Iniciliación del mismo
    @details plat 658 6.00

    @see 
*/
void initBack()
{
	char backFile[128];
	struct stat st;
	struct tm hora_tm;
	time_t intps;
	time(&intps);
	localtime_r(&intps, &hora_tm);
	if (stat(BACKDIR, &st)==-1)
	{
		//TRACE(DEBUG_CRITICAL,"IFINITCAN\n");
	 	while (mkdir(BACKDIR, 0700) < 0)
	 	{
	  		//TRACE(DEBUG_CRITICAL,"initCAN() ERROR: Imposible crear Directorio /CAN\n");
	  		fflush(stdin);
	  		sleep(1);
	 	}
	}
	TRACE(DEBUG_CRITICAL,"COPIAMOS BACKKKKKKKKKKKKKKKKKKKK\n");
	sprintf(backFile, "%s/bk_%s_%02d%02d%d%02d%02d%02d.can", BACKDIR, config[4],hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec);
	TRACE(DEBUG_CRITICAL,"COPIAMOS %s\n", backFile);
	cpFile(CANFILE, backFile);
	sprintf(backFile, "%s/bk_%s_%02d%02d%d%02d%02d%02d.ini", BACKDIR, config[4],hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec);
	TRACE(DEBUG_CRITICAL,"COPIAMOS2 %s\n", backFile);
	cpFile(CFGFILE, backFile);
	sprintf(backFile, "%s/bk_%s_%02d%02d%d%02d%02d%02d.cun", BACKDIR, config[4],hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec);
	TRACE(DEBUG_CRITICAL,"COPIAMOS3 %s\n", backFile);
	cpFile(PUBFILE, backFile);
	sprintf(backFile, "%s/bk_%s_%02d%02d%d%02d%02d%02d.cor", BACKDIR, config[4],hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec);
	TRACE(DEBUG_CRITICAL,"COPIAMOS4 %s\n", backFile);
	cpFile(CHNFILE, backFile);
	
	
}