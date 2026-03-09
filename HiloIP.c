/*********************************************************************
 * @File HiloIP.c 
 * @brief Contiene el grueso de la funcionalidad del proyecto HILO
 * @author 
 * @date 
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

/** Cabeceras nueva versión (4.0) **/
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
#include "listaReproduccion.h"
#include "ftp.h"
#include "logs.h"
#include "listenerControl.h"
#include "canal.h"
#include <string.h>
#include <stdio.h>
#include "ethernet.h"
#include "yxapi.h"
//#include <unistd.h> //necesario para sysconf()
//#include <sys/sysinfo.h> //necesario para obtener el tamaño de mem. física disponible. NO se utiliza
//#include <linux/mm.h>

#ifdef YUXING
#include "dosfsck.h"
#include <sys/time.h>
#ifndef HYBROAD
#include <ystimer.h>
#endif
#endif

/** VARIABLES GLOBALES **/
volatile int substract = 0;
volatile int purgeCun = 0;//MB Febrero 2010

char channelList[MAXCHN][CHNLEN+1];
char channelListNames[MAXCHN][CHNNAMELEN+3];//By MB guarda nombres de los canales.
int sizePlayList;

#ifdef YUXING
pthread_t playThread = 0, pubThread = 0, fadeOutThread = 0,
connThread = 0, ftpThread = 0, mainThread = 0, gcThread = 0, listenerThread = 0, listenerThreadB = 0,
testconnThread = 0, dhcpTestThread = 0, rebootThread = 0, watchdogThread = 0, decodifThread = 0, canThread = 0,  estatusThread = 0, listenerHttpThread = 0, fiveConnThread = 0, reproControlThread = 0;

 pthread_attr_t attr12;
 struct sched_param param;
 pthread_attr_t attr11;
 struct sched_param paramd;
 
#endif

FILE *lcd = NULL;

char audioLength[6];///<Almacena la duración de la pista actual de audio en reproducción.
char line1[128], line2[128], line3[128], line4[128], line5[128], line6[128], line7[128], line8[128];///<Donde se escriben las lineas a mostrar en el LCD
char channelList[MAXCHN][CHNLEN+1];///<Lista de canales leidos del fichero .cor
char msgDebug[64];//MB Abril 2010 para envio de tramas debug
//char CLASENOTIF;


int idNumPlay = 0;//5.98
//MB Noviembre 2009 zona horaria
volatile int hourZone = 0;
int percentLimit = 0;//MB Mayo 2010
int dateConnEnd = 1;
int sizePlayList;//5.98
int listSave = 0;
int listSize = 0;
int readIndexInit = 1;
int newIndexFile = 0;//5.99G
/** Declaracion de variables globales de otros modulos **/
/** VARIABLES GLOBALES DE MADcom.c **/

extern pthread_mutex_t playLock;
extern pthread_mutex_t changeAudioLock;
extern pthread_mutex_t changeChannelLock;
extern pthread_mutex_t endChangeChannelLock;
extern pthread_mutex_t pauseAudioLock;
extern pthread_mutex_t activeChannelLock;
extern pthread_mutex_t pubLockedLock;
extern pthread_mutex_t endFadOutLock;
extern pthread_mutex_t stopMusicLock;
extern pthread_mutex_t endStopMusicLock;
extern pthread_mutex_t displayAccessLock;
extern pthread_mutex_t standByLock;
extern pthread_mutex_t killFadeOutLock;
extern pthread_mutex_t modificandoEventosPublicidadLock;
extern pthread_mutex_t pubLockedLock;
extern pthread_mutex_t modificandoEventosCanalLock;//MB JUlio 2009


extern volatile int changeAudio;
extern volatile int stopPlaying;
extern volatile int endFaddingOut;
extern volatile int changeChannelFlag;
extern volatile int endChangeChannel;
extern volatile int pauseAudioFlag;
extern volatile int faddingOut;
extern volatile int isPubLocked;
extern int checkHz;
extern int fileLength;

extern volatile int stopMusic;
extern volatile int endStopMusic;
extern volatile int standByState;
extern volatile int killFadeOut;
extern volatile int connectionProcess;

extern volatile int activeChannel;

extern int musicHasLock, changeChannelHour, autoinst;//5.99M


/**VARIABLES GLOBALES DE AudioCom.c **/
extern int size;

/** VARIABLES GLOBALES DE mixer.c **/
extern pthread_mutex_t volumeLock;

/** VARIABLES GLOBALES DE listaReproduccion.c **/
extern int channelCount; //puede que no haga falta al extraer la funcionalidad de reproducción de audio (tener en cuenta)
extern Channel currentChannel;// " "
extern Mp3Item *currentPlayList[];// " "
extern int channelNames;//By MB para el control de nombres de canal

/** VARIABLES GLOBALES DE parserConfig.c **/
extern char *config[TOKENS];

//Prueba para saber el tamano de mem. En NETGEM no tira!!
//extern long int sysconf(int);
//#define _SC_AVPHYS_PAGES 5

/** VARIABLES GLOBALES DE logs.c **/
extern pthread_mutex_t iniFileAccessLock;
extern pthread_mutex_t logFileAccessLock;

/** VARIABLES GLOBALES DE listenerControl.c **/
extern unsigned short int purge;
extern pthread_mutex_t purgeLock;
extern unsigned short int debugOn;//MB Abril 2010

extern int haveRegenprog; //MB Octubre 2010
extern volatile int deleteOrd;//MB Octubre 2010
extern volatile int iniUpdate; //MB Enero 2011
extern int numMp3Chn; //MB Abril 2011
extern int listSaveDelete; //5.98
extern int chgn;
int currentVolume;
int modeLCD = 0;
int modeVOL = 0;
int StandPause = 0;
int initPause = 0;//5.99C
extern int conUdp;
extern int lanzarBusqueda;
int listaLimit; //5.99T
//int connFive = 0;
 
/** Fin declaracion de variables globales de otros modulos **/

///Mutex para controlar el acceso a las variables globales

///Los mutex que aparecen comentados han sido movidos a otros .c:
///pthread_mutex_t playLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t pauseLock = PTHREAD_MUTEX_INITIALIZER;
///pthread_mutex_t volumeLock = PTHREAD_MUTEX_INITIALIZER;///Movido a mixer.c
pthread_mutex_t stopPubLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t stopCanLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t stopEstatusLock = PTHREAD_MUTEX_INITIALIZER;//MB Febrero 2010
pthread_mutex_t endStopPubLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t endStopCanLock = PTHREAD_MUTEX_INITIALIZER;//Mayo 2010
pthread_mutex_t stopConnLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t boxBlockedLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t endConnWorkLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t changeIniLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t pubFileAccessLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t chnFileAccessLock = PTHREAD_MUTEX_INITIALIZER;
///pthread_mutex_t iniFileAccessLock = PTHREAD_MUTEX_INITIALIZER;
///pthread_mutex_t logFileAccessLock = PTHREAD_MUTEX_INITIALIZER;
///pthread_mutex_t displayAccessLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t systemRunningLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t processKeyLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t forceConnectionLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t connectedBoxLock = PTHREAD_MUTEX_INITIALIZER;
///pthread_mutex_t standByLock = PTHREAD_MUTEX_INITIALIZER;
///pthread_mutex_t killFadeOutLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t changeChnFileLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t logConnLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t checkConnectionLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t connectionProcessLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t pubPlayingLock = PTHREAD_MUTEX_INITIALIZER;

pthread_mutex_t logHiloFileAccessLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t logSemaforoFileAccessLock = PTHREAD_MUTEX_INITIALIZER;

///Variables globales de condici¢n

///Las variables que aparecen comentadas han sido movidas a otros .c:
///volatile int changeAudio = 0;

///volatile int stopMusic = 0;
///volatile int endStopMusic = 0;
volatile int stopPub = 0;
volatile int endStopPub = 0;
volatile int stopCan = 0;//Mayo 2010
volatile int endStopCan = 0;
volatile int stopConn = 0;
volatile int boxBlocked = 0;
volatile int changeIni = 0;
volatile int systemRunning = 0;
volatile int forceConnectionFlag = 0;
volatile int updateSDK = 0;
volatile int connectedBox = 0;	///> 0 => Caja no conectada, 1 => Caja conectada ADSL, 2 => Caja conectada RTB
volatile int connectedBox3G = 0;
volatile int dirEstatico = 0;	///> 0 => No se usa direccionamiento estatico, 1 => ADSL con dir. estatico
///volatile int standByState = 0;
///volatile int killFadeOut = 0;
volatile int changeChnFile = 0;
volatile int checkConnection = 0;
///volatile int connectionProcess = 0;
volatile int debo_procesar = 1;
volatile int last_file_downloaded = 0;
volatile int firstIni = 1; //By MB Mayo 2009 para controlar la primera vez que se procesa un my.ini
volatile int newCor = 0; //By MB Septiembre 2009 para controlar la lectura de cor en bloqueo de canales.
volatile int connectedWifi = 0;

///int activeChannel = 0;
int lastActiveChannel = 0;	
int lastChannelChange = 0;	///< Indica la direcci¢n del Âœltimo cambio de canal realizado
int emptyChannel = 1;		///< Indica si el canal que se esta reproduciendo no tiene ningÂœn fichero mp3 disponible
int listaCanales = 0;		///< Indica si existe una lista de canales.
int pubPlaying = 0;		///< Indica si se estan reproduciendo cunas publicitarias
int connError = 0;		///< Indica el resultado de la conexiÂ›n (Error producido)
int registrando = 0;	///> Indica si nos encontramos en el proceso de registro
int errorDisp; //Para hilo cambio canal
int reproPause = 0;
int reproTime = 0;

///int musicHasLock = 0;
int pubHasLock = 0;

int logConnection = 0;
extern int PLAYLISTLENSEC;//MB Diciembre 2011
extern int PLAYLISTLEN;//5.99A

//Version del producto
char *version = "v6.00H";
//char volCont[41];

#ifdef YUXING

//Archivo de log
static char *logDir = "/root/LOG/";

//Directorio de contenidos musicales
char *musicDir = "/root/MP3/";
//Directorio de contenidos de publicidad
char *pubDir = "/root/CUNIAS/";
//Directorio donde se almacena el fichero de ordenes recogido del servidor
char *ordDir = "/root/ORD/";

char *rutaEjecutable = "/root/BIN/HiloIP";

#endif

//Variables temporales
char tmpStrA[128], tmpStrB[128], tmpPath[128], tmpStrC[128], tmpStrD[128];//Nuevas variables para archivo de nombres MB



inMemory *head = NULL, *tail, *curr;
int numCancion = 0; //Indica cuantas canciones se llevan reproducidas
int numLoad = 0; //Indica el numero de canciones cargadas en memoria
//#define BUFFERSIZE 131072 //1024 * 128= 131072 (262144 = 256 * 1024)
pthread_mutex_t numLoadLock = PTHREAD_MUTEX_INITIALIZER;//Mutex de control de la variable numLoad
int memLlena = 0;
pthread_mutex_t fullMemLock = PTHREAD_MUTEX_INITIALIZER;//Mutex de control de la variable memLlena
pthread_mutex_t memLock = PTHREAD_MUTEX_INITIALIZER;//Mutex de control de la estructura de memoria
int genPlayListBlock = 1;//Variable de control de creacion de playlists


extern ID3v1Tag id3v1Tag;

//Necesario para la publicidad
//inMemory *headP = NULL, *currP = NULL;
//extern PubItem *firstPubEvent;//Variable de publicidad
//extern int pubEventCount;

/**
 Contadores bucles de cambio de canal (9-9-2004)	
 */

int cont_traza = 0;
int cont_traza1 = 0;
struct timeval inicio;
int numero_error;
int valor_error;

/**
 Variable global para almacenar el resultado de gethostbyname. 10-12-04   
 Se pretende realizar esta instrucción solo cuando sea necesario evitando 
 realizarla cada vez que se realice una conexion. Cambiado por cec	
 */
struct hostent *host = NULL;

int mp3Size, mp3Count = 0, sizeHdd = 0;//Tamaño de carpeta mp3 y numero de archivos mp3.MB Septiembre 2010

/** @brief Inicializa semaforos para evitar segmentation fault en Yuxing
 @returns
 @details
 
 @see
 */
#ifdef YUXING

void inicializaSemaforos(void)
{
    
    pthread_mutex_init(&playLock, NULL);
    pthread_mutex_init(&changeAudioLock, NULL);
    pthread_mutex_init(&changeChannelLock, NULL);
    pthread_mutex_init(&endChangeChannelLock, NULL);
    pthread_mutex_init(&pauseAudioLock, NULL);
    pthread_mutex_init(&activeChannelLock, NULL);
    pthread_mutex_init(&pubLockedLock, NULL);
    pthread_mutex_init(&endFadOutLock, NULL);
    pthread_mutex_init(&stopMusicLock, NULL);
    pthread_mutex_init(&endStopMusicLock, NULL);
    pthread_mutex_init(&displayAccessLock, NULL);
    pthread_mutex_init(&standByLock, NULL);
    pthread_mutex_init(&killFadeOutLock, NULL);
    pthread_mutex_init(&volumeLock, NULL);
    pthread_mutex_init(&iniFileAccessLock, NULL);
    pthread_mutex_init(&logFileAccessLock, NULL);
    pthread_mutex_init(&stopPubLock, NULL);
    pthread_mutex_init(&endStopPubLock, NULL);
    pthread_mutex_init(&stopConnLock, NULL);
    pthread_mutex_init(&boxBlockedLock, NULL);
    pthread_mutex_init(&endConnWorkLock, NULL);
    pthread_mutex_init(&changeIniLock, NULL);
    pthread_mutex_init(&pubFileAccessLock, NULL);
    pthread_mutex_init(&chnFileAccessLock, NULL);
    pthread_mutex_init(&systemRunningLock, NULL);
    pthread_mutex_init(&processKeyLock, NULL);
    pthread_mutex_init(&forceConnectionLock, NULL);
    pthread_mutex_init(&connectedBoxLock, NULL);
    pthread_mutex_init(&changeChnFileLock, NULL);
    pthread_mutex_init(&logConnLock, NULL);
    pthread_mutex_init(&checkConnectionLock, NULL);
    pthread_mutex_init(&connectionProcessLock, NULL);
    pthread_mutex_init(&pubPlayingLock, NULL);
    pthread_mutex_init(&logHiloFileAccessLock, NULL);
    pthread_mutex_init(&logSemaforoFileAccessLock, NULL);
    pthread_mutex_init(&numLoadLock, NULL);
    pthread_mutex_init(&fullMemLock, NULL);
    pthread_mutex_init(&memLock, NULL);
    pthread_mutex_init(&modificandoEventosPublicidadLock, NULL);
    pthread_mutex_init(&pubLockedLock, NULL);
    pthread_mutex_init(&purgeLock, NULL);
    pthread_mutex_init(&modificandoEventosCanalLock, NULL);//MB Julio 2009
    pthread_mutex_init(&endStopCanLock, NULL);//MAyo 2010
    
}

#endif


/** @brief Escritura de fichero de LOG de TID
 @param level. determina el nivel de detalle con el que se escribirá ellog
 @param traza  mensaje a escribir en el log
 @returns 
 @details 
 
 @see 
 */

//int initHDDStandby(void)
//{
//    
////#ifdef YUXING
////return YX_API_HDD_Standby(0);///Se inicializa el tiempo de ahorro de energía en 5 minutos
////#endif
//
//}//Fin función initHDDStandby

void writeLogHilo(int level, char traza[100])
{
#ifdef DEBUGMEPLEASE
	FILE *fp;
    
    pthread_mutex_lock(&logHiloFileAccessLock);
	if (level <= DEBUGLOGLEVELHILO) {
		if ((fp=fopen(LOGFILEHILO,"a")) == NULL) {
			TRACE(DEBUG_CRITICAL, "Imposible crear el fichero de log %s\n", LOGFILEHILO);
		}
		else {
            
			fprintf(fp, "%s", traza);
			fflush(fp);
			fsync(fileno(fp));
			fclose(fp);
		}
	}
	pthread_mutex_unlock(&logHiloFileAccessLock);
#endif
}

/** @brief añade trazas al ficheo de log
 @param fichero. nombre del fichero
 @param traza  mensaje a escribir en el log
 @returns 
 @details 
 
 @see 
 */


void Semaforolog(char fichero[100], char traza[100])
{
#ifdef DEBUGMEPLEASE
	FILE *fp;
    
	pthread_mutex_lock(&logSemaforoFileAccessLock);
	if ((fp=fopen(fichero,"a")) != NULL) {
		fprintf(fp, "%s", traza);
		fflush(fp);
		fsync(fileno(fp));
		fclose(fp);
	}
	pthread_mutex_unlock(&logSemaforoFileAccessLock);
#endif
}


#ifdef YUXING

int killDHCP()
{
    DIR *dirp;
    struct dirent *d;
    char cmdName[256], binario[256];
    
    FILE *fp;
    
    dirp = opendir("/proc");
    if(dirp == NULL){
        TRACE(DEBUG_CRITICAL, "Error abriendo proc\n");
        return -1;
    }
    while( ( d = readdir(dirp)) != NULL ){
        int i;
        for(i = 0; i < strlen(d->d_name); i++)
            if( !isdigit(d->d_name[i]) )
                break;
        sprintf(cmdName, "/proc/%s/cmdline", d->d_name);
        fp = fopen(cmdName, "r");
        if( fp ){
            if( fscanf(fp, "%s", binario) ){
                if( strstr(binario, "dhcpcd") ){
                    if( kill(atoi(d->d_name), 9) == 0 ){
                        TRACE(DEBUG_CRITICAL, "Proceso DHCP con PID %s matado con exito\n", d->d_name);
                        //fclose(fp);
                        //closedir(dirp);
                        sleep(1);
                        //return 0;
                    }
                }
            }
            fclose(fp);
        }
    }
    closedir(dirp);
    return 0;
}


#endif
/***************************************************************/
/*				Funciones Lectura Ficheros				   */
/***************************************************************/

int readLine(FILE *filePtr, char *buff, int *lineCounter, char *fakeRead)
{
	int chr;
	int  count = 0;
	
	
	if (fakeRead==NULL)
	{
        memset(buff, '\0', FILEBUFFSIZE);
        
        do
        {
            chr = fgetc(filePtr);
            
            if (count<FILEBUFFSIZE)
                buff[count++] = chr;
        }
        while ((!feof(filePtr))&&(chr!='\n'));
        
        if (chr==EOF)
            count--;
        else
            (*lineCounter)++;
	}
	else
	{
        strncpy(buff, fakeRead, FILEBUFFSIZE);
        count = strlen(buff);
   	}
    
	return count;
}

/***************************************************************/
/*		   Thread Para Reproducci¢n Musical	       */
/***************************************************************/

void channelSearch(int checkLastChn)
{
	FILE *fd;
	int lastChn;
	char logLine[128];
	
	char lastNumChn[6]="", lastNumChnCan[6]="";//5.99H
	int i, j=0;
	
	struct tm pdh; 
	time_t intps;
    
	numCancion = 0; //By jcc 18-10-2007
	TRACE(DEBUG_CRITICAL,"Channel Searching...");
    if (checkLastChn)
	{
	//5.99H para que busque canal del can si se descarga nueva base y existe
	if (checkFile(LASTNUMCHNFILECAN)==1)
	{
	  TRACE(DEBUG_CRITICAL,".1.");
	 
	   
	   if ((fd = fopen(LASTNUMCHNFILECAN, "r"))!=NULL)
	   {
	   TRACE(DEBUG_CRITICAL,".2.");
	   fscanf(fd, "CANAL=%s\n", lastNumChnCan);
	   fclose(fd);

	   for(i=0; i < channelCount; i++)
		{
			TRACE(DEBUG_CRITICAL,"CANAL EVENTO=%s\n", lastNumChnCan);
			TRACE(DEBUG_CRITICAL,"INDICE=%d\n", i);
			TRACE(DEBUG_CRITICAL,"canal nombre INDICE=%s\n", channelList[i]);
			if (strcmp(channelList[i], lastNumChnCan)==0)
			{
			TRACE(DEBUG_CRITICAL,".3333.");
			clearContainers(); 	  
			TRACE(DEBUG_CRITICAL,".4444.");
			initContainers();
			TRACE(DEBUG_CRITICAL,".5555.");
				
				genPlayList(channelList[i]);
				lastChn = i;
				activeChannel = lastChn;
				lastActiveChannel = activeChannel;
				TRACE(DEBUG_CRITICAL,"Esta en el corrrr");
				TRACE(DEBUG_CRITICAL,".6....");
			
				if (currentChannel.mp3ChnCount > 0)
				{
					 activeChannel = lastChn;
					 lastActiveChannel = activeChannel;
					 sendStatus();//5.99G
					 pthread_mutex_lock(&endChangeChannelLock);
					 endChangeChannel = 1;
					 pthread_mutex_unlock(&endChangeChannelLock);
					 TRACE(DEBUG_CRITICAL,"OK\n");fflush(stdin);
					 TRACE(DEBUG_CRITICAL, "Voy a salir de channel search\n");
					 //MB Noviembre 2011
					 if ((fd = fopen(LASTCHNFILE, "w"))!=NULL)
					{
						 fprintf(fd, "%d", activeChannel);
						 fflush(fd);
						 fsync(fileno(fd));
						 fclose(fd);
					}
						//MB Noviembre 2011 para guardar numero de canal

					if ((fd = fopen(LASTNUMCHNFILE, "w"))!=NULL)
					{
						 fprintf(fd, "CANAL=%s\n", channelList[activeChannel]);
						 fflush(fd);
						 fsync(fileno(fd));
						 fclose(fd);
					}
					return;
				
				}
				else
					break;
			}
	   }
	   }
	}

	
        if (checkFile(LASTCHNFILE)==1)
        {
            TRACE(DEBUG_CRITICAL,".1.");
            if ((fd = fopen(LASTCHNFILE, "r"))!=NULL)
            {
                TRACE(DEBUG_CRITICAL,".2.");
                fscanf(fd, "%d", &lastChn);
                fclose(fd);
                
                //MB Noviembre 2011 para comprobar numero de canal en caso de desorden en lista.
                if ((fd = fopen(LASTNUMCHNFILE, "r"))!=NULL)
                {
                    TRACE(DEBUG_CRITICAL,".2.");
                    fscanf(fd, "CANAL=%s\n", lastNumChn);
                    fclose(fd);
                    
                    
                    /*if (lastChn < channelCount)*/
					{
                        TRACE(DEBUG_CRITICAL,".3.");
                        clearContainers(); 	  
                        TRACE(DEBUG_CRITICAL,".4.");
                        initContainers();
                        TRACE(DEBUG_CRITICAL,".5.");
                        //MB Noviembre 2011 si no coincide buscamos ultimo canal
                        if (lastChn < channelCount)
						{
							if (strcmp(channelList[lastChn],lastNumChn)==0)
							{
								TRACE(DEBUG_CRITICAL,"Esta");
								TRACE(DEBUG_CRITICAL,"CANAL=%s\n", lastNumChn);
								TRACE(DEBUG_CRITICAL,"INDICE=%d\n", lastChn);
								TRACE(DEBUG_CRITICAL,"canal nombre=%s\n", channelList[lastChn]);
	                            
								genPlayList(channelList[lastChn]);
							}
						}
                        else
                        {
                            for(i=0; i < channelCount; i++)
                            {
                                TRACE(DEBUG_CRITICAL,"CANAL=%s\n", lastNumChn);
                                TRACE(DEBUG_CRITICAL,"INDICE=%d\n", i);
                                TRACE(DEBUG_CRITICAL,"canal nombre=%s\n", channelList[i]);
                                if (strcmp(channelList[i], lastNumChn)==0)
                                {
                                    j = i;
                                    break;
                                }
                                else
                                    j = 0;
                            }
                            genPlayList(channelList[j]);
                            lastChn = j;
                            activeChannel = lastChn;
                            lastActiveChannel = activeChannel;
                            TRACE(DEBUG_CRITICAL,"no Esta");
							
						}
                        TRACE(DEBUG_CRITICAL,".6....");
                        if (currentChannel.mp3ChnCount > 0)
                        {
                            activeChannel = lastChn;
                            lastActiveChannel = activeChannel;
                            sendStatus();//5.99G
                            pthread_mutex_lock(&endChangeChannelLock);
                            endChangeChannel = 1;
                            pthread_mutex_unlock(&endChangeChannelLock);
                            TRACE(DEBUG_CRITICAL,"OK\n");fflush(stdin);
                            TRACE(DEBUG_CRITICAL, "Voy a salir de channel search\n");
                            //MB Noviembre 2011
                            if ((fd = fopen(LASTCHNFILE, "w"))!=NULL)
                            {
                                fprintf(fd, "%d", activeChannel);
                                fflush(fd);
                                fsync(fileno(fd));
                                fclose(fd);
                            }
                            //MB Noviembre 2011 para guardar numero de canal
                            
                            if ((fd = fopen(LASTNUMCHNFILE, "w"))!=NULL)
                            {
                                fprintf(fd, "CANAL=%s\n", channelList[activeChannel]);
                                fflush(fd);
                                fsync(fileno(fd));
                                fclose(fd);
                            }
                            return;
                        }
                    }
                }
            }
        }
	}
    
	while(activeChannel < channelCount)
	{	
   		if ((emptyChannel) || (canalesBloqueados[activeChannel].bloqueado))
            // Se realiza cambio de canal si el actual està vacio o si está bloqueado.
   	 	{
   	 		currentChannel.mp3ChnCount = 0;
   	 		if (lastChannelChange == 1) activeChannel = (activeChannel+1)%channelCount;
   	 		else {
   	 			activeChannel--;
	  			if (activeChannel<0) activeChannel = channelCount - 1;
	  		}
	 	}
        
	 	TRACE(DEBUG_CRITICAL,".1.");
	 	clearContainers(); 	  
	 	TRACE(DEBUG_CRITICAL,".2.");
	 	initContainers();
	 	TRACE(DEBUG_CRITICAL,".3.");
	 	TRACE(DEBUG_CRITICAL,"Antes de genPlayList Nueva\n");
	 	genPlayList(channelList[activeChannel]);//Aquiiiiiiiii
	 	TRACE(DEBUG_CRITICAL,"Despues de genPlayList Nueva\n");
	 	TRACE(DEBUG_CRITICAL,".4.");
        
		if (currentChannel.mp3ChnCount > 0)
	 	{
	  		lastActiveChannel = activeChannel;
	  		break;
	 	}
		TRACE(DEBUG_CRITICAL,"ActiveChannel Generandolo %d\n", activeChannel);
	 	if (!substract) activeChannel = (activeChannel+1)%channelCount;
	 	else {
	  		activeChannel--;
	  		if (activeChannel<0) activeChannel = channelCount - 1;
	 	}
        
	 	if (activeChannel == lastActiveChannel) break;	 
	}
	
	TRACE(DEBUG_CRITICAL,".5.");
	
	
	
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	
	//MB Marzo 2010
	snprintf(logLine, 128, "CAMBIOCANAL#%s#G", channelList[activeChannel]);
	writeLog(logLine, 1,0);
    
	//5.99A
	sendCambioCanal(config[4], channelList[activeChannel] , "G");
	//5.99I
	sendEntidad(config[4], "CAMBIOCANAL G", channelList[activeChannel], "GENERA LISTA CANAL",  1);
	//sendStatus();//5.99G
	TRACE(DEBUG_CRITICAL,".6.");
	
	if ((fd = fopen(LASTCHNFILE, "w"))!=NULL)
	{
        fprintf(fd, "%d", activeChannel);
        fflush(fd);
        fsync(fileno(fd));
        fclose(fd);
	}
	//MB Noviembre 2011 para guardar numero de canal
	
	if ((fd = fopen(LASTNUMCHNFILE, "w"))!=NULL)
	{
        fprintf(fd, "CANAL=%s\n", channelList[activeChannel]);
        fflush(fd);
        fsync(fileno(fd));
        fclose(fd);
	}
	TRACE(DEBUG_CRITICAL,".7.");
	
	pthread_mutex_lock(&endChangeChannelLock);
	endChangeChannel = 1;
	pthread_mutex_unlock(&endChangeChannelLock);
	TRACE(DEBUG_CRITICAL,".8...");
	
	TRACE(DEBUG_CRITICAL,"OK\n");fflush(stdin);
}

/** @brief Inicializa la estructura de carga de memoria. 
 @details Inicializa la estructura de carga de memoria, así como las variables y punteros que dependen de ella
 
 @see 
 */
void memLoadClean()
{
    inMemory *aux, *aux2;
    
    TRACE(DEBUG_CRITICAL,"Me bloqueo eliminando !!\n");
    pthread_mutex_lock(&memLock);
    
    
    
    aux = head;
    while(aux)
    {
        TRACE(DEBUG_CRITICAL,"Eliminando %s\n", aux->filename);
        //if(aux->next != NULL)
        aux2 = aux->next;
        free(aux->fdm);
        free(aux);
        aux = aux2;
    }
    if( curr != NULL && curr != head ){
        TRACE(DEBUG_CRITICAL, "Es necesario limpiar curr\n");
        free(curr->fdm);
        free(curr);
    }  
    
    head = NULL;
    curr = NULL;
    tail = NULL;
    
    
    TRACE(DEBUG_CRITICAL,"Limpiada la estructura de carga en memoria\n");
    
    pthread_mutex_lock(&fullMemLock);
    memLlena = 0;
    pthread_mutex_unlock(&fullMemLock);
    
    pthread_mutex_lock(&numLoadLock);
    numLoad = 0;
    pthread_mutex_unlock(&numLoadLock);
    
    
    pthread_mutex_unlock(&memLock);
    TRACE(DEBUG_CRITICAL,"Me desbloqueo eliminando !!\n");
}

/** @brief Obtienen toda la memoria que se puede disponer para cargar en memoria. 
 @details Se parsea el fichero meminfo para obtener los valores de MemcCached y MemFree
 
 @see 
 */
int getMem()   
{   
    FILE   *fp;   
    char   buffer[1024];   
    size_t   byte_read;   
    char   *pos;   
    int   totalmem;   
    int   freemem;
    int  cached;   
    
    fp   =   fopen("/proc/meminfo",   "r");   
    byte_read   =   fread(buffer,   1,   sizeof(buffer),   fp);   
    fclose(fp);   
    
    if   (byte_read==0   ||   byte_read==sizeof(buffer))   
        return   -1;   
    buffer[byte_read]   =   '\0';   
    pos   =   strstr(buffer,   "MemTotal:");   
    if   (NULL==pos)     
        return   -1; 
    
    sscanf(pos,   "MemTotal:               %d   kB",   &totalmem);   
    pos   =   strstr(pos,   "MemFree:");   
    if   (NULL==pos)     
        return   -1; 
    
    sscanf(pos,   "MemFree:               %d   kB",   &freemem);   
    
    pos = strstr(pos,   "Cached:");
    if   (NULL==pos)     
        return   -1; 
    
    sscanf(pos,   "Cached:               %d   kB",   &cached);
    return cached + freemem;
}   


/** @brief Carga ficheros en memoria y en la estructura de memoria 
 @details Carga en memoria física los mp3 actualizando la estructura de memoria  
 
 @see 
 */
int cargar(int f, int size, int finCab, char * fileName, int statSize)
{
    int incrementado = 0, numBuf, i, j;
    char buffer[BUFFERSIZE];
    void *fd;
    char cRead;  
    
    curr->fdm = malloc(size + 128);
	TRACE(DEBUG_CRITICAL, "Carga en memoria\n");
    if(curr->fdm != NULL)
    {
        //Avanzamos la cabecera reservada en memoria
        lseek(f, finCab, SEEK_SET);
        
        numBuf = size /BUFFERSIZE;
       // TRACE(DEBUG_CRITICAL,"El numero de buffers necesario es %d\n", numBuf);
        
        sprintf(curr->filename,fileName);
        
        fd = curr->fdm;
        i = 0;
        //while(i<numBuf)
        //{
        //    if(!genPlayListBlock)
        //    {
        //        if(read(f, buffer,BUFFERSIZE))
        //        {
        //            //Metemos en memoria la info obtenida en la lectura
        //            j = 0;
        //            while(j<BUFFERSIZE && !genPlayListBlock)
        //            {
        //                memset(fd,buffer[j],1);
        //                j++;
        //                fd += 1;
        //            }
        //            if(genPlayListBlock)
        //                return 2;
        //            
        //            i++;
        //            //TRACE(DEBUG_CRITICAL,"Numero de buffers escritos: %d\n", i);
        //            
        //            if(i == 1 && numLoad == 0)
        //            {
        //                curr->size = statSize;
        //                curr->headSize = finCab;
        //                
        //                curr->next = head;
        //                
        //                head = curr;
        //                
        //                pthread_mutex_lock(&numLoadLock);
        //                numLoad++;
        //                pthread_mutex_unlock(&numLoadLock);
        //                
        //                //numCancion++;
        //                incrementado = 1;
        //                pthread_mutex_unlock(&memLock);//De esta manera dejamos que el decode empiece a reproducir aún sin haber cargado todo el file
        //                usleep(150000);
        //                pthread_mutex_lock(&memLock);
        //            }
        //        }
        //    }
		//5.98 cpu
		 int len=0;
        while(i<numBuf)
        {
            if(!genPlayListBlock)
            {
            		len = read(f, buffer,BUFFERSIZE);
                if(len)
                {
                    //Metemos en memoria la info obtenida en la lectura
                    #if 0
                    j = 0;
                    while(j<BUFFERSIZE && !genPlayListBlock)
                    {
                        memset(fd,buffer[j],1);
                        j++;
                        fd += 1;
                    }
                    #endif
					TRACE(DEBUG_CRITICAL, "Carga en memoria2\n");
                    if(!genPlayListBlock){
	                    	memcpy(fd, buffer, len);
	                    	fd +=len;
                        //usleep(100000);
						usleep(100);//6.00B
                    	}
                    else 
                    	 return 2;
                    	 
                    i++;
                    //TRACE(DEBUG_CRITICAL,"Numero de buffers escritos: %d\n", i);
                    
                    if(i == 1 && numLoad == 0)
                    {
						TRACE(DEBUG_CRITICAL, "Carga en memoria3\n");
                        curr->size = statSize;
                        curr->headSize = finCab;
                        
                        curr->next = head;
                        
                        head = curr;
                        
                        pthread_mutex_lock(&numLoadLock);
                        numLoad++;
                        pthread_mutex_unlock(&numLoadLock);
                        
                        //numCancion++;
                        incrementado = 1;
                        pthread_mutex_unlock(&memLock);//De esta manera dejamos que el decode empiece a reproducir aún sin haber cargado todo el file
                        //usleep(150000);
						usleep(900000);//6.00B
                        pthread_mutex_lock(&memLock);
                    }
                }
            }
            else{
                /*sleep(1);
                 free(curr->fdm);*/
                return 2;//Se ha producido un cambio de canal. No debemos seguir cargando datos en memoria
            }
        }
        //Comprobamos lo que queda de fichero por almacenar en memoria y lo añadimos
        //TRACE(DEBUG_CRITICAL, "Antes de escribir bit a bit\n");
        //while(read(f,&cRead,1))
        //{
        //    if(!genPlayListBlock)
        //    {
        //        memset(fd, cRead, 1);
        //        fd += 1;
        //    }
        //    else{
        //        /*sleep(1);
        //         free(curr->fdm);*/
        //        return 2;
        //    }
        //    
        //}
		//5.98cpu
		 #if 0
        while(read(f,&cRead,1))
        {
            if(!genPlayListBlock)
            {
                memset(fd, cRead, 1);
                fd += 1;
            }
            else{
                /*sleep(1);
                 free(curr->fdm);*/
                return 2;
            }        
        }
        #endif
        
        #if 1
        if(!genPlayListBlock){
			TRACE(DEBUG_CRITICAL, "Carga en memoria4\n");
	        j = read(f, buffer,BUFFERSIZE); 
					if (j > 0 && !genPlayListBlock){
						memcpy(fd, buffer, j);
						fd +=j; 
						usleep(100000);
					}
				}
				else 
					 return 2;
			  #endif
    }//if NULL  
    //TRACE(DEBUG_CRITICAL, "Despues de escribir bit a bit\n");
    return incrementado;
}

#ifdef YUXING

/** @brief Carga tantos ficheros en memoria como espacio físico tiene
 @details Según el espacio de memoria vacio (+ seis megas de seguridad) que puede aprovechar, va cargando los ficheros MP3 
 
 @see 
 */
void loadMemory()
{
    char fileName[128];
    //inMemory *aux;
    struct stat stat;
    int  f, f1, tagType = 0, size, sizeMemAv, finCab;
    void *fd;
    Date currentDate;
   
    int incrementado; //se pone a 1 cuando ya hemos incrementado numLoad en la carga de la primera cancion
    char aux[45];//MB Abril 2011
    int lastLoad = 0;
    char *files;
    //int sizePlayList; //MB Diciembre 2011
	
	struct tm pdh;
  time_t intps;
    
    //Get memory available
    //sizePag = getpagesize();
    //sizeMemAv = sysconf(_SC_AVPHYS_PAGES) * sizePag;
    
    sizeMemAv = getMem();
    TRACE(DEBUG_CRITICAL,"Cargando en memoria... %d %d\n", sizeMemAv, genPlayListBlock);
    
    /*  do
     usleep(500000);
     while(genPlayListBlock);
     */
    //MB Diciembre 2011
	/*if(listSave && PLAYLISTLENSEC > 0)
	{
		sizePlayList=PLAYLISTLENSEC;
		listSize = 1;
	}
	else
	{
    if(strcmp("ALT",config[73])==0)
        sizePlayList=PLAYLISTLEN;
    else if(strcmp("SEC",config[73])==0)
        sizePlayList=PLAYLISTLENSEC;
	listSize = 0;
	}*/
     TRACE(DEBUG_CRITICAL,"sizePlayList222222222222 %d\n", sizePlayList);
	//while(sizeMemAv > 0 && !genPlayListBlock && numCancion < PLAYLISTLEN)
    while(sizeMemAv > 0 && !genPlayListBlock && numCancion < sizePlayList)
	{
		//5.99T
	  TRACE(DEBUG_CRITICAL,"EEEEEEEEEEEEEEEEEEEEEEEEEe !!\n");
	   pthread_mutex_lock(&stopMusicLock);
					  if(stopMusic == 1){			
					    pthread_mutex_unlock(&stopMusicLock);
					    break;
				 	  }
					  pthread_mutex_unlock(&stopMusicLock);

					  pthread_mutex_lock(&changeChannelLock);
					  if (changeChannelFlag)
					  {
						//6.00 si desbloqueamos en la vuelta no sale del bucle y no carga changeChannelFlag = 0;
						pthread_mutex_unlock(&changeChannelLock);
						TRACE(DEBUG_CRITICAL,"PlayAudio: Salgo por cambio canal  \n");
						writeLogHilo(DEBUG_CRITICAL,"PlayAudio: Salgo por cambio canal  \n");
						goto salida_por_cambio_canal;//6.00 
						//break;
					  }
					  pthread_mutex_unlock(&changeChannelLock);
	  if (numLoad) //5.99T
	  {
		   TRACE(DEBUG_CRITICAL,"aaaaaaaaaaaaaaaaaaaaaaaaa !!\n");
		    snprintf(fileName, 128, "%s%s", musicDir, currentPlayList[numCancion]->fileName);
			f = open(fileName, O_RDONLY);
			if (f >= 0) 
			{
				 TRACE(DEBUG_CRITICAL,"bbbbbbbbbbbbbbbbbbbbbbbbbbbEEEe !!\n");
				if (fstat(f, &stat) != -1 && stat.st_size > 0)
				{
					 TRACE(DEBUG_CRITICAL,"ccccccccccccccccccccccccccccc !!\n");
					close(f);
					while (numLoad)
					{
						usleep(100);
						if(genPlayListBlock)
							goto salida_por_cambio_canal;
					}
					

				}
				else
				{
					 TRACE(DEBUG_CRITICAL,"ddddddddddddddddddddddddddddddddddddddddd !!\n");
					 close(f);
					 numCancion++;
					 TRACE(DEBUG_CRITICAL,"No existe la cancion, me desbloqueo cargando !!\n");
					 return;
				}


			}
			else
				{
					 TRACE(DEBUG_CRITICAL,"fffffffffffffffffffffffffff !!\n");
					 close(f);
					 numCancion++;
					 TRACE(DEBUG_CRITICAL,"No existe la cancion, me desbloqueo cargando !!\n");
					 return;
				}

	  }
    
		if ((!numLoad && !stopMusic) || (stopMusic == -1)) //5.99T
		{
        //TRACE(DEBUG_TRACE, "Me bloqueo cargando !!\n");
        pthread_mutex_lock(&memLock);
        TRACE(DEBUG_CRITICAL, "Despues Me bloqueo cargando !!\n");
        sync();
        TRACE(DEBUG_CRITICAL, "Despues Me bloqueo cargando2 !!\n");
        //Reservamos la memoria para la estructura
   
		intps=time(NULL); 
		localtime_r(&intps, &pdh);
		
		//Mismo anyo mes y dia que cuando leemos el cor
		currentDate.year = 2000;
		currentDate.month = 1;
		currentDate.day = 1;
		currentDate.hour = pdh.tm_hour;
		currentDate.minute = pdh.tm_min;
		currentDate.second = pdh.tm_sec;
	    TRACE(DEBUG_CRITICAL, "Despues Me bloqueo cargando3 !!\n");   
        //Obtenemos el nombre del fichero
        //TRACE(DEBUG_TRACE, "Antes de sprintf\n");
        snprintf(fileName, 128, "%s%s", musicDir, currentPlayList[numCancion]->fileName);
        
        //Descomentar cuando la decodificacion funcione correctamente 
        TRACE(DEBUG_TRACE, "Antes del checktime\n");
        if (checkTimeSeconds(&(currentPlayList[numCancion]->playAllowTime), &currentDate, &(currentPlayList[numCancion]->playDenyTime)))
		{
            TRACE(DEBUG_CRITICAL, "Despues del checktime\n");
			 TRACE(DEBUG_CRITICAL,"Fichero a buscar es  %s\n", fileName);
            f = open(fileName, O_RDONLY);
            if (f >= 0) 
            {
                //if (fstat(f, &stat) != -1 && stat.st_size > 0)
                /*if (fstat(f, &stat) != -1 && (stat.st_size > 0 && stat.st_size < 14680064))*///MB Febrero 2011
                if (fstat(f, &stat) != -1 && (stat.st_size > 0 && stat.st_size < 41943040))
                {
                    
                    curr = (inMemory *)malloc(sizeof(inMemory));
                    strncpy(curr->playListID, currentPlayList[numCancion]->id, 10);
					curr->index = numCancion;//5.98
					TRACE(DEBUG_CRITICAL,"indice en memoria  %d\n", curr->index);
                    emptyChannel = 0;
                    
                    tagType = id3v1(f);//Compueba si existe la cabecera id3v1
                    if (tagType==1) stat.st_size-=128; 
                    
                    finCab = parseID3V2Tag(f);
                                        
                    ID3FileInfo info = id3_file_info(fileName);
					sprintf(curr->audioLength, "%02d:%02d", info.time / 60000, (info.time / 1000) % 60);
					//curr->secondsLength = info.time / 1000;
                    //TRACE(DEBUG_CRITICAL,"ID3V2.Fichero: %s\nDuraci—n: %02d:%02d.%d\n", fileName, info.time / 60000, (info.time / 1000) % 60, info.time % 1000);
                    
                    struct id3_file *file;
					f1 = dup(f);
                    file = id3_file_fdopen(f1, ID3_FILE_MODE_READONLY);
					if(file)
					{
						ID3HeaderInfo header = id3_header_info(id3_file_tag(file));
							                    
						strncpy(curr->track, header.track, 128);
                        strncpy(curr->artist, header.artist, 128);
                        strncpy(curr->album, header.album, 128);
                        strncpy(curr->year, header.year, 5);
						id3_file_close(file);
					}
					else 
					{
						close(f1);
					}
                    
                    
                    
                   /* parseID3Tag(f, 1);*/
                    
                    //strncpy(curr->track, id3v1Tag.track, 31);
                    //strncpy(curr->artist, id3v1Tag.artist, 31);
                    
                    size = stat.st_size - finCab;
                    
                    sizeMemAv = getMem();
                    TRACE(DEBUG_CRITICAL,"Tamano del fichero sin cabeceras %d %dK. MemAv: %dK\n",size, size/1024, sizeMemAv);
                    
                    if((sizeMemAv - (1024*100)) < size/1024) //me dejo 6 megas de seguridad, probado con 15 50 temas, ahora con 60
                    {
                        sizeMemAv = 0;
                        
                        free(curr);
                        curr = NULL;
                        
                        pthread_mutex_lock(&fullMemLock);
                        memLlena++;
                        pthread_mutex_unlock(&fullMemLock);
						//sendEntidad(config[4], "TEMA NO CARGADO", fileName, "MP3",  1);//5.99S
						sendError(config[4], "TEMA NO CARGADO MEMORIA", fileName); //5.99T
                    }
                    else
                    {
                        pthread_mutex_lock(&fullMemLock);
                        memLlena--;
                        pthread_mutex_unlock(&fullMemLock);
                        incrementado = cargar(f, size, finCab, fileName, stat.st_size);
                        TRACE(DEBUG_CRITICAL,"incrementado essssss: %d\n", incrementado);
                        if(incrementado == 2) //Se ha pedido un cambio de canal mientras se cargaban datos en memoria
                            goto salida_por_cambio_canal;
                        
                        TRACE(DEBUG_CRITICAL,"incrementado essssss2: %d\n", incrementado);
                        if(!incrementado)
                        {
                            TRACE(DEBUG_CRITICAL,"Se completan los datos en memoria del fichero %s\n", curr->filename);
                            curr->size = stat.st_size;
                            curr->headSize = finCab;
                            
                            curr->next = head; 
                            
                            head = curr;
                            pthread_mutex_lock(&numLoadLock);
                            numLoad++;
                            pthread_mutex_unlock(&numLoadLock);
                            
                            curr = NULL;
                            //MB Abril 2011
                            lastLoad = numCancion;
                            
                            //numCancion++;
                        }
                        else incrementado = 0;
                        
                         TRACE(DEBUG_CRITICAL,"Numero de canciones en mem: %d\n", numLoad);
                        fd = NULL;
                    }
                }//no hay memoria
                //MB Abril 2011
                else if(stat.st_size >= 41943040 && numMp3Chn > 2)
                {
                    files = strrchr(fileName,'/');
                    if (files == NULL)
                        files = fileName;
                    else
                        files++;
                    sendError(config[4], "TEMA NO CARGADO + 14 MB", fileName); //5.99T
                    TRACE(DEBUG_CRITICAL,"size superior a 40 MB %s\n", files);
                    snprintf(aux, 45, "size superior a 40 MB %s\n", files);
                    writeLogConexion(aux, 1);
                    if(debugOn)
                    {
                        snprintf(msgDebug, 48, "ERROR: Fichero MP3 MAYOR 40 MB %s", files);
                        msgDebug[strlen(msgDebug)-1] = '\0';
                        sendDebug(NULL, config[4], msgDebug);
                    }
                    TRACE(DEBUG_CRITICAL,"size superior a 40 1\n");
                    numCancion++;
                    //MB Diciembre 2011
                    //if(numCancion < PLAYLISTLEN)
                    
                    if(numCancion < sizePlayList)
                    {
                        TRACE(DEBUG_CRITICAL,"size superior a 40 3\n");
                        if ((strcmp(currentPlayList[lastLoad]->fileName, currentPlayList[numCancion]->fileName)!=0))
                            numCancion--;
                        TRACE(DEBUG_CRITICAL,"size superior a 40 4\n");
                    }
                    
                    
                    pthread_mutex_unlock(&memLock);
                    TRACE(DEBUG_CRITICAL,"Numero de canciones : %d\n", numCancion);
                    TRACE(DEBUG_CRITICAL,"Ultima cargada: %d\n", lastLoad);
                }
                close(f);
			}
            else{ //No existe la cancion
                if(!numLoad)
				{
				numCancion++;
                pthread_mutex_unlock(&memLock);
				sendError(config[4], "TEMA NO CARGADO NO EXISTE", fileName); //5.99T
                TRACE(DEBUG_CRITICAL,"No existe la cancion, me desbloqueo cargando !!\n");
                return;
				}
				TRACE(DEBUG_CRITICAL,"No existe la cancion222, me desbloqueo cargando !!\n");
            }
        }
        
        pthread_mutex_unlock(&memLock);
        //TRACE(DEBUG_TRACE,"--->Me desbloqueo cargando !!\n");
        numCancion++;
		TRACE(DEBUG_CRITICAL,"Numerooooooooooooooo %d !!\n", numCancion);
		}
	}//while
    
    TRACE(DEBUG_CRITICAL,"Salimos del bucle.\n");
    
    //Muestra los ficheros almacenados en memoria.Esto es un chivato
    /*
     i=0;
     aux = head;
     while(aux){
     TRACE(DEBUG_CRITICAL,"%d.%s\n", i, aux->filename);
     aux = aux->next;
     i++;
     }*/
    
    do
        usleep(500000);
    while(!genPlayListBlock && numLoad);
    TRACE(DEBUG_CRITICAL,"Salimos del bucle 222222222.\n");
    return;
    
salida_por_cambio_canal:
    
    TRACE(DEBUG_CRITICAL, "Salgo por cambio de canal\n");
    pthread_mutex_unlock(&memLock);
    TRACE(DEBUG_CRITICAL,"Me desbloqueo cargando !!\n");
    close(f);
    /*do
     usleep(500000);
     while(genPlayListBlock && numLoad);*/
    TRACE(DEBUG_CRITICAL, "Via libre para salir de loadMemory\n");
}


#endif


/** @brief Comprueba cual es archivo de cola cargado en memoria 
 @details Sirve para liberar correctamente los recursos cuando la lista de reproducción es creada por primera vez.
 @param El nombre del fichero al que apunta tail dentro de decodificar
 @see 
 */
void checkTail(char *filename)
{
    inMemory *aux = NULL, *aux2 = NULL;
    
    aux = head;
    while(aux)
    {
        if(aux->next != NULL)
        {
            if(aux->next->next == NULL)
            {
                aux2 = aux;//Obtenemos el penultimo
                //TRACE(DEBUG_CRITICAL,"Encuentro penúltimo.Filename %s\n", aux2->filename);
            }
        }
        else
        {
            tail = aux;
            //TRACE(DEBUG_CRITICAL,"Filename ultimo: %s\n", tail->filename);
        }
        aux = aux->next;
        //TRACE(DEBUG_CRITICAL,"Avanzado aux. Filename:%s\n", aux->filename);
    }
    
    if((aux2 != NULL) && (strcmp(tail->filename, filename) == 0))
    {
        aux2->next = NULL;
        //TRACE(DEBUG_CRITICAL,"Se pone a nulo :%s next\n", aux2->filename);
        aux2= NULL;
    }
}

/** @brief Llama al decodificador para cada una de las canciones almacenadas en memoria 
 @details Reproduce los ficheros MP3 almacenados en memoria. Una vez reproducidos, libera la memoria que ocupan 
 
 @see 
 */
void decodificar()
{

    inMemory *aux, *aux2 = NULL;
    char logLine[128];
    //int f, 
    //int cancionActual;
    //struct stat stat;
    int shouldRegen = 0;
	struct tm pdh;
	time_t intps;
	struct stat st;
	int pauseOff = 0;//5.99A
    
    for(;;)
	{
        if(!boxBlocked)
        {
            //TRACE(DEBUG_TRACE,"Canciones cargadas en memoria: %d. Numero de canciones: %d\n", numLoad, numCancion);
            /*usleep(80000);*/
			usleep(100);//6.00B
            //Calculamos cual es la cancion q esta sonando para poder mostrar la info correctamente
            //cancionActual = numCancion - numLoad;
            
            while(head)
            {
                //TRACE(DEBUG_TRACE,"Me bloqueo deco!!. Valor flag: %d\n", changeChannelFlag);
                pthread_mutex_lock(&memLock);
                
                //TRACE(DEBUG_TRACE,"memLock bloqueado");
                
                //Buscamos el final de la lista de canciones cargada en memoria
                aux = head;
                
                //TRACE(DEBUG_TRACE,"puntero auxiliar apuntando a la cabeza de la lista");
                
                while(aux)
                {
                    if(aux->next != NULL)
                    {
                        if(aux->next->next == NULL)
                        {
                            aux2 = aux;//Obtenemos el penultimo
                            //TRACE(DEBUG_CRITICAL,"Encuentro penúltimo.Filename %s\n", aux2->filename);
                        }
                    }
                    else
                    {
                        tail = aux;
                        //TRACE(DEBUG_CRITICAL,"Filename ultimo: %s\n", tail->filename);
                    }
                    aux = aux->next;
                    //TRACE(DEBUG_CRITICAL,"Avanzado aux. Filename:%s\n", aux->filename);
                }
                
                //TRACE(DEBUG_TRACE,"punteros auxiliares y de cola inicializados.");
                
                //TRACE(DEBUG_CRITICAL,"Head: %s, Cola: %s, Penultimo: %s\n", head->filename, tail->filename, aux2->filename);
                
                //MB Noviembre 2009 leemos primero la fecha y la hora si no escribiremos la fecha de 1900 la primera vez.
               
				 intps=time(NULL); 
				 localtime_r(&intps, &pdh);
                
                if (atoi(config[50]) >= 3)//MB Septiembre 2011 token
                {
                    pthread_mutex_lock(&iniFileAccessLock);
                    //sendAliveB(config[4], currentPlayList[cancionActual]->id, tail->filename, channelList[activeChannel]);
                    sendAliveB(config[4], tail->playListID, tail->filename, channelList[activeChannel]);
                }
                
                //MB Julio 2011 para escribir log solo con nivel 4
                if (atoi(config[50]) >= 4)//MB Septiembre 2011 token
                {
                    //MB NOviembre 2009 pruebas reproduccion de lista de canciones.
                    
                    snprintf(logLine, 128, "RD#%s#%s",tail->filename, channelList[activeChannel]);
                    //#ifdef YUXING
                    //	  writeLog(logLine, 1);
                    //#else
                    writeLog(logLine, 4, 0);
                    //#endif
                }
                //5.99T
			 if (atoi(config[78]) == 1)
			 {
				 snprintf(logLine, 128, "%s#%c#RD#%s#%s",config[4], getControlCode(atol(config[4])), tail->filename, channelList[activeChannel]);
				 writeLogAudit(logLine);//5.99T

			 }
                pthread_mutex_unlock(&activeChannelLock);
             
                 /*pthread_mutex_lock(&activeChannelLock);
                 snprintf(logLine, 128, "REPRODUCCION#%s#%s#%02d/%02d/%d %02d:%02d:%02d", tail->filename,
                 channelList[activeChannel], timeHb.tm_mday, timeHb.tm_mon+1, timeHb.tm_year+1900, timeHb.tm_hour, timeHb.tm_min, timeHb.tm_sec);
                 writeLog(logLine, 4);
                 pthread_mutex_unlock(&activeChannelLock);
                 */
                
                /*
                 f = open(tail->filename, O_RDONLY);
                 if (f >= 0) 
                 {
                 if (fstat(f, &stat) != -1 && stat.st_size > 0)
                 {
                 parseID3Tag(f,1);
                 }
                 }
                 close(f);
                 */
                //Se reproduce el fichero head y se pasa al siguiente, liberando memoria con el q se reproduce en estos momentos
                
                pthread_mutex_unlock(&memLock);
                //TRACE(DEBUG_TRACE,"Me desbloqueo decode !!\n");
                
                //TRACE(DEBUG_CRITICAL, "Se va a tocar el archivo: %s\n", tail->filename);
				//5.98
			
			   TRACE(DEBUG_CRITICAL,"Numero de canciones 5 : %d\n", tail->index);
			   numPlayList[atoi(currentChannel.id)].indice = tail->index;
			 /*  if(tail->index==sizePlayList-1)
					numPlayList[atoi(currentChannel.id)].indice = 0;*/
			   TRACE(DEBUG_CRITICAL,"NumPLayList5 %d\n", numPlayList[atoi(currentChannel.id)].indice);
				writeIndex();
				
				hybroad_output();
							
                decode(tail->fdm, tail->size);

				if (stat(INITFILE, &st) == 0)
				{
					remove(INITFILE);//5.99T
				}

#ifdef YUXING
                //clear_dsp_yuxing();
#endif
//#endif
				/*pthread_mutex_lock(&changeChannelLock);
                pthread_mutex_unlock(&changeChannelLock);*/

                //TRACE(DEBUG_CRITICAL, "acabado de decodificar. Block? %d\n", genPlayListBlock);
                
                //TRACE(DEBUG_CRITICAL, "MWAJAJAJAJAAJ MIRA LO QUE DEVUELVO MWAJAJAJ %d %d\n", genPlayListBlock, head);
                
                
                
                pthread_mutex_lock(&pauseAudioLock);
                
                ///esta en pausa
                if (pauseAudioFlag)
				{
                    //TRACE(DEBUG_CRITICAL, "Estamos pausados tras el decode\n");
                    pthread_mutex_unlock(&pauseAudioLock);
                    
                    pthread_mutex_lock(&activeChannelLock);
                    //if (!connectionProcess)
       //             {
						
                        if (channelNames)//By MB marzo 2009 para mostrar mensaje con nombres de canales
                        {
							snprintf(line2, 128, "CH :%s", channelListNames[activeChannel]);

                            TRACE(DEBUG_CRITICAL,"Mensaje en pantalla \n");
                        }
                        else
                        {
							snprintf(line2, 128, "CH :%s", channelList[activeChannel]);
                            TRACE(DEBUG_CRITICAL,"Mensaje en pantalla codigo \n");
                        }
       //             }
       //             else
       //             {
						
       //                 if (channelNames)//By MB marzo 2009 para mostrar mensaje con nombres de canales
       //                 {
       //                     
							//snprintf(line2, 128, "#CH :%s", channelListNames[activeChannel]);

       //                     TRACE(DEBUG_CRITICAL,"Mensaje en pantalla \n");
       //                 }
       //                 else
       //                 {
							//snprintf(line2, 128, "#CH :%s", channelList[activeChannel]);
       //                     TRACE(DEBUG_CRITICAL,"Mensaje en pantalla codigo\n");
       //                 }
       //             }
					
					//snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
					//setline(7, line8);
                    if (standByState == 0) //strcpy(line1, MSG_PAUSA_0);
					{
						snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PAUSE);
						if(reproPause)//5.98
						{
							
							strcpy(line7, MSG_HREPRO_0);
							setline(6, line7);
						}

						//else
						{
						//snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PAUSE);
						//snprintf(line8, 20, "%%tP");
						}
						setline(7, line8);
					}
                    pthread_mutex_unlock(&activeChannelLock);
                    
                    pthread_mutex_lock(&standByLock);
                    if (standByState == 0)
                    {
                       /* if (pthread_mutex_trylock(&displayAccessLock)==0)
                        {*/
                            showMessage(-1, 0, line8, line2, 7, 0);
                        /*    pthread_mutex_unlock(&displayAccessLock);
                        }*/
                    }
                    pthread_mutex_unlock(&standByLock);		 
                    
                     intps=time(NULL);
					localtime_r(&intps, &pdh);
                    pthread_mutex_lock(&activeChannelLock);
                    
                    //MB Marzo 2010
                    snprintf(logLine, 128, "PAUSA#%s#%s", currentPlayList[numCancion]->fileName, channelList[activeChannel]);
                    writeLog(logLine, 1, 0);
					//5.99A
					sendPauseON(config[4]);
					sendStatus();//6.00B
				    pauseOff = 1;

                    pthread_mutex_unlock(&activeChannelLock);
                    
                    while (pthread_mutex_trylock(&pauseLock)!=0)
                    {
                        pthread_mutex_lock(&changeChnFileLock);
                        if (changeChnFile==1)
                        {
                            changeChnFile = 0;
                            pthread_mutex_unlock(&changeChnFileLock);
                            shouldRegen = 1;
                            deleteChannelList();
                            //TRACE(DEBUG_CRITICAL, "Play Audio:\tAntes llamada GetChannelList (esta en pausa)\n");
                            //writeLogHilo(DEBUG_CRITICAL, "Play Audio:\tAntes llamada GetChannelList (esta en pausa)\n");
                            getChannelList(CHNFILE, 0);
                            //TRACE(DEBUG_CRITICAL, "Play Audio:\tTras llamada GetChannelList (esta en pausa)\n");
                            //writeLogHilo(DEBUG_CRITICAL, "Play Audio:\tTras llamada GetChannelList (esta en pausa)\n");
                        }
                        else pthread_mutex_unlock(&changeChnFileLock);
                        
                        sleep(1);
						//5.99T para borrado de listas por si hay un reinicio
					  if(newCor && lanzarBusqueda)
					  {
						TRACE(DEBUG_CRITICAL, "(esta en pausa) pero borramos todas las listassssssssssss\n");
						TRACE(DEBUG_CRITICAL, "New cor valeeeeee %d\n", newCor);
						deleteChannelList();
						/*TRACE(DEBUG_CRITICAL, "New cor valeeeeee2 %d\n", newCor);
						deleteCorMenu();*/
						newCor = 0;
					  }
                    }
                    pthread_mutex_unlock(&pauseLock);
                    
                    if (shouldRegen)
                    {
                        shouldRegen = 0;
                        break;
                    }
				}
                // acaba pausa
                else if(!changeChannelFlag && !genPlayListBlock){ 
                    pthread_mutex_unlock(&pauseAudioLock);
                    
                    pthread_mutex_lock(&stopMusicLock);
                    if(stopMusic == 1){
                        //pthread_mutex_lock(&changeChannelLock);
                        //changeChannelFlag = 1;
                        //pthread_mutex_unlock(&changeChannelLock);
                        
                        //pthread_mutex_lock(&activeChannelLock);
                        //activeChannel = 0;
                        //pthread_mutex_unlock(&activeChannelLock);
                        
                        //pthread_mutex_unlock(&memLock);	  
                        memLoadClean();
                        //pthread_mutex_lock(&memLock);
                        newCor = 1;
						deleteChannelList();//5.99T
                        TRACE(DEBUG_CRITICAL, "Cambiando de canal por actualizacion del cor !!!!!!!\n");
                        /*pthread_mutex_lock(&endStopMusicLock);
                         //endStopMusic = 1;
                         //pthread_mutex_unlock(&endStopMusicLock);*/
                        
                    }
                    pthread_mutex_unlock(&stopMusicLock);
                }
                else
                    pthread_mutex_unlock(&pauseAudioLock);

				//5.99A
				if(pauseOff)
				{
				  TRACE(DEBUG_CRITICAL, "PAUSE OFF 22222\n");
				  sendPauseOFF(config[4]);
				  sendStatus();//6.00B
				  //5.99UParcheV
				  showMessage(-1, 0, MSG_INICIO_2, MSG_INICIO_3, 5, 6);
				  dateChanged();
				  showMessage(-1, 0, " ", " ", 5, 6);
				  pauseOff = 0;
				}
                
                
                /*do
                 usleep(250000);
                 while(pauseAudioFlag);*/
                
                if(head != NULL)
                {
                    pthread_mutex_lock(&memLock);
                    checkTail(tail->filename);
                    
                    if(aux2)
                    {
                        aux2->next = NULL;
                        aux2= NULL;
                        //TRACE(DEBUG_CRITICAL, "El penúltimo apunta a null\n");
                    }
                    //Eliminamos la cancion (q acabamos de decodificar) del buffer de memoria
                    free(tail->fdm);
                    free(tail);
                    tail = NULL;
                    //TRACE(DEBUG_CRITICAL, "Liberado tail.\n");
                    
                    pthread_mutex_lock(&numLoadLock);
                    numLoad--;
                    TRACE(DEBUG_CRITICAL,"En memoria nos quedan %d canciones\n", numLoad);
                    
                    //Empezamos a rellenar la estructura otra vez
                    if(numLoad == 1)
                    { 
                        pthread_mutex_lock(&fullMemLock);
                        memLlena = 0;
                        pthread_mutex_unlock(&fullMemLock);
                    }
                    
                    if(numLoad == 0) //No tenemos nada en memoria
                    {
                        
                        curr = NULL;
                        head = NULL;
                        TRACE(DEBUG_CRITICAL,"Liberado con exito!\n");
                        
                        if(getMem() < 1024 * 9){
                            TRACE(DEBUG_CRITICAL, "Limpiado correctamente\n");
                            writeLog("Limpiado correctamente falta memoria\n", 2, 1);
                            sync();
                            fflush(NULL);
                            
                            system("reboot");
                        }
                        
                    }
                    pthread_mutex_unlock(&numLoadLock);
                    
                    pthread_mutex_unlock(&memLock);
                }
            }
        }
		usleep(100);
    }
}

/*********************************************************************
 @brief hilo principal de reproduccion
 @param se le pasa un puntero nulo, se pone el parametro
 simplemente porque es requerido por la llamada de la
 funcion pthread_mutex_create
 @see thread_manager
 @see pubEventDispatcher
 *********************************************************************/
#ifdef YUXING
void playAudio(void *arg)
{
	//int sizePlayList;//MB Diciembre 2011
	char fileList[17];
	char fileListsec[20];//5.98
	char fileIndex[24];
	char fileIndexsec[27];
	int i;
	getChannelList(CHNFILE, 0);	  /* Comentadas en la version 2.2 (no funciona cor) */
	
	if (channelCount>0)/// Si existe algún canal se entra en esta condición
	{
		
		pthread_mutex_lock(&activeChannelLock);
		channelSearch(1);
		pthread_mutex_unlock(&activeChannelLock);
         //TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡1\n");
		if (currentChannel.mp3ChnCount > 0)/// Si en este canal existen ficheros en la lista
		{
			//TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡2\n");
			for(;;)
			{
				//TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡3\n");
                if(!boxBlocked) //Si se encuentra bloqueada la caja por un STOP no tiene que hacer nada
                {
					//TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡4\n");
                    usleep(125000);
                    if(!canalesBloqueados[activeChannel].bloqueado)
					{	TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡5\n");
                        emptyChannel = 1;
                        //for(i=0;i<PLAYLISTLEN;i++)
                        //TRACE(DEBUG_CRITICAL,"Empieza la reproduccion de las 400 canciones\n");
                        //MB Diciembre 2011
						if(listSave && PLAYLISTLENSEC > 0)
						{
							sizePlayList=PLAYLISTLENSEC;
							listSize = 1;
						}
						else
						{
                        if(strcmp("ALT",config[73])==0)
                            sizePlayList=PLAYLISTLEN;
                        else if(strcmp("SEC",config[73])==0)
                            sizePlayList=PLAYLISTLENSEC;
						listSize = 0;
						}
                        //while(numCancion < PLAYLISTLEN)
						//TRACE(DEBUG_CRITICAL,"TAMAÑO DE LA LISTA... %d\n", sizePlayList);
						//5.98
						
				   TRACE(DEBUG_CRITICAL,"NumPLayList %d\n", numPlayList[atoi(currentChannel.id)].indice);
				   TRACE(DEBUG_CRITICAL,"sizePlayList1111111111111 %d\n", sizePlayList);
				   
				 //5.99T
				  if (listSave == -1)
				  {
					  TRACE(DEBUG_CRITICAL,"ERRORRRRRRR vdsañvksdvsdvsdvsdvsv lista volvemos a generar\n");
					  numCancion = 1000;

				  }	

				  else if (listSave || readIndexInit)
				  {
					   numPlayList[atoi(currentChannel.id)].indice = readIndex();
				   if( numPlayList[atoi(currentChannel.id)].indice > 0 && numPlayList[atoi(currentChannel.id)].indice < 1000)//5.99G
					 {
						listSave = 0;
						idNumPlay = numPlayList[atoi(currentChannel.id)].indice;
						if(idNumPlay<sizePlayList)
							idNumPlay ++;
					 }
					else
					{
						//5.99G
						if(newIndexFile)
						{
							newIndexFile = 0;
							idNumPlay = 0;
						}
						else
						{
							numPlayList[atoi(currentChannel.id)].indice = 1;
							idNumPlay = 1;
						}
				   }
				  if(numPlayList[atoi(currentChannel.id)].indice == 0)
				  {
					 if(!newIndexFile)
					 {
						numCancion = idNumPlay;
					 }
				  }
				  else
				  {
					   numCancion = idNumPlay;
				  }
				
				  if (numCancion > 1)
						  emptyChannel = 0;
				   }
				   TRACE(DEBUG_CRITICAL,"NumPLayList2 %d\n", numPlayList[atoi(currentChannel.id)].indice);
				   TRACE(DEBUG_CRITICAL,"Numero de canciones2 : %d\n", numCancion);
                        while(numCancion < sizePlayList)
						{
							//TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡6\n");
                            //TRACE(DEBUG_CRITICAL,"Empieza la reproduccion de las 400 canciones22222222222222\n");
                            //TRACE(DEBUG_TRACE,"Antes loadMemory\n");
							writeIndex();
							TRACE(DEBUG_CRITICAL, "index vuelta\n");
                            loadMemory();
                            
                            pthread_mutex_lock(&stopMusicLock);
                            if(stopMusic == 1){			
                                pthread_mutex_unlock(&stopMusicLock);
                                break;
                            }
                            pthread_mutex_unlock(&stopMusicLock);
                            
                            pthread_mutex_lock(&changeChannelLock);
                            if (changeChannelFlag)
                            {
                                changeChannelFlag = 0;
                                pthread_mutex_unlock(&changeChannelLock);
                                TRACE(DEBUG_CRITICAL,"PlayAudio: Salgo por cambio canal 1 \n");
                                writeLogHilo(DEBUG_CRITICAL,"PlayAudio: Salgo por cambio canal  \n");
                                break;
                            }
                            pthread_mutex_unlock(&changeChannelLock);
                            
                            //TRACE(DEBUG_CRITICAL, "Cancion procesada %d\n", numCancion);
                            //MB Febrero 2012 para controlar sin MP3 disponibles
                            if(numLoad == 0)
                            {
                                
                                pthread_mutex_lock(&activeChannelLock);
                                if (channelNames)
                                {
									snprintf(line2, 128, "CH :%s", channelListNames[activeChannel]);

                                }
                                else
                                {
									snprintf(line2, 128, "CH :%s", channelList[activeChannel]);
                                }
								
								//5.99B
								if (pauseAudioFlag==0)
								{
									snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
								}
								else
								{
									snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PAUSE);
								}
								
								setline(7, line8);
                                pthread_mutex_unlock(&activeChannelLock);
                                
                                
                                if (pthread_mutex_trylock(&displayAccessLock)==0)
                                {
                                    showMessage(-1, 0, line8, line2, 7, 0);
                                    pthread_mutex_unlock(&displayAccessLock);
                                }
                                
                                //snprintf(line1, 20, "MP3");	
                                if (pthread_mutex_trylock(&displayAccessLock)==0)
                                {
                                    showMessage(-1, 0, line1, line2, 1, 0);
                                    pthread_mutex_unlock(&displayAccessLock);
                                }
                            }
							//TRACE(DEBUG_CRITICAL,"NUM CANCION bucle %d\n", numCancion);
						}//FOR de las 500 canciones
					}
					//5.99A todos los canales bloqueados
					else
					{
						writeLog("playAudio() ERROR: Canales Bloqueados", 4, 1);
						TRACE(DEBUG_CRITICAL, "No hay canales validos, bloqueados\n")
						
						/*snprintf(line2, 20, "MP3");
						
						strcpy(line1, MSG_ADMIN_MENU_5_1);
						
						if (pthread_mutex_trylock(&displayAccessLock)==0)
						{
							
							showMessage(-1, 0, line1, line2, 5, 6);
							
							pthread_mutex_unlock(&displayAccessLock);
							
						}*/
						//5.99I
						pthread_mutex_lock(&iniFileAccessLock);
						sendEntidad(config[4], "CANAL", channelList[activeChannel], "ESTA BLOQUEADO",  1);//5.99J
						TRACE(DEBUG_CRITICAL, "No hay canales validos, 7\n")
						pthread_mutex_lock(&iniFileAccessLock);
						
						sendNadaProg(config[4]);
						TRACE(DEBUG_CRITICAL, "No hay canales validos, 9\n")
						
					}

                    /*if(numCancion == PLAYLISTLEN)
                     sleep(5);*/
                    TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡7\n");
                    pthread_mutex_lock(&numLoadLock);
                    pthread_mutex_lock(&changeChannelLock);
					TRACE(DEBUG_CRITICAL, "VALORESSSSSSSSSSSS: %d %d %d\n",changeChannelFlag, genPlayListBlock, numLoad);
                    if(!changeChannelFlag && !genPlayListBlock && !numLoad){ 
                        TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡8\n");
                        pthread_mutex_unlock(&numLoadLock);
                        pthread_mutex_unlock(&changeChannelLock);
                        sleep(2);
                        pthread_mutex_lock(&stopMusicLock);
                        if(stopMusic == 1){			
                            deleteChannelList();
							//lanzarBusqueda = 0;//5.99H
                            getChannelList(CHNFILE, 0);
                            pthread_mutex_lock(&activeChannelLock);
                            //channelSearch(0);
                            //MB Enero 2011
							TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡qqqq99999\n");
                            channelSearch(1);
                            TRACE(DEBUG_CRITICAL, "Cancion 0: %s\n", currentPlayList[0]->fileName);
                            pthread_mutex_unlock(&activeChannelLock);
                            
                            TRACE(DEBUG_CRITICAL, "playAudio: stopMusic a 1 por actualizacion del cor !!!!!!!\n");
                            pthread_mutex_lock(&endStopMusicLock);
                            endStopMusic = 1;
                            pthread_mutex_unlock(&endStopMusicLock);
                            
                            pthread_mutex_unlock(&stopMusicLock);
                            //Prueba
                            stopMusic = 0;
                            continue;				    
                        }
                        pthread_mutex_unlock(&stopMusicLock);
                    }
                    else{
                        pthread_mutex_unlock(&numLoadLock);
                        pthread_mutex_unlock(&changeChannelLock);
                        
                    }
                    TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡9\n");
                    TRACE(DEBUG_CRITICAL,"Fuera bucle lista canciones \n");
                    writeLogHilo(DEBUG_CRITICAL, "Fuera bucle lista canciones\n");
                    
                    pthread_mutex_lock(&activeChannelLock);
                    
                    //TRACE(DEBUG_CRITICAL,"Acabada la lista de 400 canciones\n");
                    //writeLogHilo(DEBUG_CRITICAL, "Acabada la lista de 400 canciones\n");
                    //writeLogConexion("Acabada la lista de 400 canciones", 1);

					if(numCancion >= sizePlayList)
					{
					TRACE(DEBUG_CRITICAL,"Acabada la lista de  canciones\n");
					writeLogHilo(DEBUG_CRITICAL, "Acabada la lista de  canciones\n");
					writeLogConexion("Acabada la lista de  canciones", 1);
					//5.99UParcheV
					sendEntidad(config[4], "CANAL", currentChannel.id, "ACABADA LISTA GENERAMOS",  1);
					//5.98
					if(strcmp("SEC",config[73])==0)
					{
						TRACE(DEBUG_CRITICAL,"Borradossssssssssssssssssssssssssssssssss indicesssssssssssssssssss\n");
						snprintf(fileListsec, 20, "%s%ssec", CHNPLAYLISTFILE,  currentChannel.id);
						TRACE(DEBUG_CRITICAL,"%s\n", fileListsec);
						remove(fileListsec);
						snprintf(fileIndexsec, 27, "%s%ssec", INDEXLIST, currentChannel.id);
						TRACE(DEBUG_CRITICAL,"%s\n", fileIndexsec);
						remove(fileIndexsec);
					}
					else
					{
						TRACE(DEBUG_CRITICAL,"Borradossssssssssssssssssssssssssssssssss indicesssssssssssssssssss\n");
						snprintf(fileList, 17, "%s%s", CHNPLAYLISTFILE,  currentChannel.id);
						TRACE(DEBUG_CRITICAL,"%s\n", fileList);
						remove(fileList);
						snprintf(fileIndex, 24, "%s%s", INDEXLIST, currentChannel.id);
						TRACE(DEBUG_CRITICAL,"%s\n", fileIndex);
						remove(fileIndex);
					}
					numPlayList[atoi(currentChannel.id)].indice = 0;
					}

                    if(lanzarBusqueda)
					{
												
						for(i=0;i<channelCount;i++)
						{
							snprintf(fileList, 17, "%s%s", CHNPLAYLISTFILE, channelList[i]);
							//TRACE(DEBUG_CRITICAL,"archivo a borrarrr%s\n", fileList);
							remove(fileList);
							snprintf(fileIndex, 24, "%s%s", INDEXLIST, channelList[i]);
							//TRACE(DEBUG_CRITICAL,"archivo a borrarrrr %s\n", fileIndex);
							remove(fileIndex);
							snprintf(fileList, 20, "%s%ssec", CHNPLAYLISTFILE, channelList[i]);
							//TRACE(DEBUG_CRITICAL,"archivo a borrarrr%s\n", fileList);
							remove(fileList);
							snprintf(fileIndex, 27, "%s%ssec", INDEXLIST, channelList[i]);
							//TRACE(DEBUG_CRITICAL,"archivo a borrarrrr %s\n", fileIndex);
							remove(fileIndex);
							usleep(100);
						}
						//TRACE(DEBUG_CRITICAL,"Borradossssssssssssssssssssssssssssssssss indicesssssssssssssssssss\n");
						
						TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡tttttt7777777\n");
						deleteChannelList();
						getChannelList(CHNFILE, 0);
						lanzarBusqueda = 0;
						channelSearch(1);
						
					}
					else
						channelSearch(0);
                    TRACE(DEBUG_CRITICAL,"Generada nueva lista de canciones\n");
                    writeLogHilo(DEBUG_CRITICAL, "Generada nueva lista de canciones\n");
                    writeLogConexion("Generada nueva lista de canciones", 1);
                    TRACE(DEBUG_CRITICAL, "¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡10\n");
                    pthread_mutex_unlock(&activeChannelLock);
                }//boxBlocked
				usleep(100);
			}//FIN DEL BUCLE INFINITO
		}
		//MB Abril 2010
		else
		{
            snprintf(line2, 20, "MP3");	
            strcpy(line1, MSG_COR_ERR);
            if (pthread_mutex_trylock(&displayAccessLock)==0)
            {
                showMessage(-1, 0, line1, line2, 5, 6);
                pthread_mutex_unlock(&displayAccessLock);
            }
			//5.99I
			pthread_mutex_lock(&iniFileAccessLock);
			sendEntidad(config[4], "CANAL", currentChannel.id, "NO TIENE MP3",  1);
			pthread_mutex_lock(&iniFileAccessLock);
            sendNadaProg(config[4]);
		}
	}/// Si la variable channelCount es 0 no hay ningún canal
	else
	{
		writeLog("playAudio() ERROR: No se encuentran Canales Validos", 4, 1);
		TRACE(DEBUG_CRITICAL, "No hay canales validos\n")
		strcpy(line1, MSG_COR_ERR);
		//snprintf(line2, 20, "");//MB
		if (pthread_mutex_trylock(&displayAccessLock)==0)
		{
			showMessage(-1, 0, line1, line2, 5, 0);
			pthread_mutex_unlock(&displayAccessLock);
		}
		pthread_mutex_lock(&stopMusicLock);
		stopMusic=1;
		pthread_mutex_unlock(&stopMusicLock);
		deleteChannelList();
		pthread_exit(0);
	}
}

#else

#endif

void changeChannel(int offset, int origen)//En origen se indica cual si es boton o comando del listenerControl. 1-comando, 0-boton
{	
	char logLine[128];
	pthread_mutex_lock(&endChangeChannelLock);
	TRACE(DEBUG_CRITICAL, "despues de cleannnnnnnnnnnnnnnnnnnn1\n");
	if (endChangeChannel==0)
	{
        pthread_mutex_unlock(&endChangeChannelLock);
        return;	
	}
	pthread_mutex_unlock(&endChangeChannelLock);	
	TRACE(DEBUG_CRITICAL, "despues de cleannnnnnnnnnnnnnnnnnnn2\n");
	pthread_mutex_lock(&stopMusicLock);
	if (stopMusic==1)
	{
        pthread_mutex_unlock(&stopMusicLock);
        return;	
	}
	pthread_mutex_unlock(&stopMusicLock);
    TRACE(DEBUG_CRITICAL, "despues de cleannnnnnnnnnnnnnnnnnnn3\n");
	pthread_mutex_lock(&changeAudioLock);
	if (changeAudio)
	{
        pthread_mutex_unlock(&changeAudioLock);
        return;
	}
	pthread_mutex_unlock(&changeAudioLock);
    TRACE(DEBUG_CRITICAL, "despues de cleannnnnnnnnnnnnnnnnnnn4\n");
	pthread_mutex_lock(&pubLockedLock);
	if (isPubLocked)
	{
        pthread_mutex_unlock(&pubLockedLock);
        return;
	}
	pthread_mutex_unlock(&pubLockedLock);

	////Hybroad
	//pthread_mutex_lock(&changeChannelLock);	
	//
	//stopPlaying = 0;
	//genPlayListBlock = 1;
	//TRACE(DEBUG_CRITICAL, "ANtes de cleannnnnnnnnnnnnnnnnnnn\n");
	//YX_API_AUDIO_Stop(0,0);
	//memLoadClean();	
	//TRACE(DEBUG_CRITICAL, "despues de cleannnnnnnnnnnnnnnnnnnn\n");
	//
	//TRACE(DEBUG_CRITICAL, "ANtes de Stoppppppppppppppppppppppppppppppppppp\n");

	//pthread_mutex_unlock(&changeChannelLock);


	
	if(!origen)
	{
        pthread_mutex_lock(&pauseAudioLock);
        if (pauseAudioFlag)
        {
            pthread_mutex_unlock(&pauseAudioLock);
            return;
        }
        pthread_mutex_unlock(&pauseAudioLock);
	}
    
	if (pthread_mutex_trylock(&changeChannelLock)==0)
	{TRACE(DEBUG_CRITICAL, "despues de cleannnnnnnnnnnnnnnnnnnn5\n");
        if (pthread_mutex_trylock(&activeChannelLock)==0)
        {TRACE(DEBUG_CRITICAL, "despues de cleannnnnnnnnnnnnnnnnnnn6\n");
            //TRACE(DEBUG_CRITICAL,"changeChannelFlag: %d, offset: %d, origen: %d, channelCount: %d\n", changeChannelFlag, offset, origen, channelCount);
            if (!changeChannelFlag)
            {TRACE(DEBUG_CRITICAL, "despues de cleannnnnnnnnnnnnnnnnnnn7\n");
                if(!origen)
                {
                    if (offset>0)
                    {
                        activeChannel = (activeChannel+1)%channelCount;
                        substract = 0;
                    }
                    else
                    {
                        substract = 1;
                        activeChannel--;
                        if (activeChannel<0) activeChannel = (channelCount-1);
                    }

					//5.99A
					snprintf(logLine, 128, "CAMBIOCANAL#%s#M", channelList[activeChannel]);
					writeLog(logLine, 1,0);
					sendCambioCanal(config[4], channelList[activeChannel] , "M");
					//5.99I
					sendEntidad(config[4], "CAMBIOCANAL M", channelList[activeChannel], "CAMBIO MANUAL",  1);
                }
                else //1->comando
                {TRACE(DEBUG_CRITICAL, "despues de cleannnnnnnnnnnnnnnnnnnn8\n");
                    //TRACE(DEBUG_CRITICAL,"ActiveChannel0: %d\n", activeChannel);
                    
                    /*activeChannel = (activeChannel + offset)%channelCount;
                     if (activeChannel<0) 
                     activeChannel = (channelCount+offset);
                     
                     if (offset>0)
                     substract = 0;
                     else
                     substract = 1;*/
                    
                    //MB Agosto 2009
                    //TRACE(DEBUG_CRITICAL,"ActiveChannel?????????????????: %d\n", activeChannel);
                    int oldChannel = activeChannel;
                    activeChannel = (activeChannel + offset)%channelCount;
                    if (activeChannel<0) 
                        activeChannel = oldChannel+(channelCount+offset);
                    
                    if (offset>0)
                        substract = 0;
                    else
                        substract = 1;
                    
                    TRACE(DEBUG_CRITICAL,"offset?????????????????: %d\n", offset);   
                    TRACE(DEBUG_CRITICAL,"ActiveChannelNuevo?????????????????: %d\n", activeChannel);

					
                    
                }
                //	TRACE(DEBUG_CRITICAL,"ActiveChannel1: %d\n", activeChannel);
                TRACE(DEBUG_CRITICAL,"changeChannelFlag essssss: %d\n", changeChannelFlag);
                changeChannelFlag = 1;
				TRACE(DEBUG_CRITICAL,"changeChannelFlag essssss2: %d\n", changeChannelFlag);
                
                pthread_mutex_lock(&endChangeChannelLock);
                endChangeChannel = 0;
                pthread_mutex_unlock(&endChangeChannelLock);	
				TRACE(DEBUG_CRITICAL,"changeChannelFlag essssss3: %d\n", changeChannelFlag);
            }
            TRACE(DEBUG_CRITICAL,"changeChannelFlag essssss4: %d\n", changeChannelFlag);
            pthread_mutex_unlock(&activeChannelLock);
			TRACE(DEBUG_CRITICAL,"changeChannelFlag essssss5: %d\n", changeChannelFlag);
        }
		TRACE(DEBUG_CRITICAL,"changeChannelFlag essssss6: %d\n", changeChannelFlag);
        pthread_mutex_unlock(&changeChannelLock);
		TRACE(DEBUG_CRITICAL,"changeChannelFlag essssss7: %d\n", changeChannelFlag);
	}
}

//5.99A para optimizar codigo pausa
void pausaControl()
{
	FILE *fp;
	struct stat st;
	
	if(reproPause)
	{
	   reproTime = 1;
	   strcpy(line7, " ");
	   setline(6, line7);
	}
	if (pauseAudioFlag==0)
	{
		pthread_mutex_lock(&pauseAudioLock);
		chgn = 1;
		usleep(10000);
		pauseAudioFlag=1;
		StandPause = 1;
		snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PAUSE);
		//5.99A
		sendPauseON(config[4]);
		sendStatus();//6.00B
		if ((fp = fopen(PAUSEFILE, "w"))!=NULL)
		{
			TRACE(DEBUG_CRITICAL,"PAUSA2\n");
			fsync(fileno(fp));
			fclose(fp);
		}
	
	}
	else
	{
		pthread_mutex_unlock(&pauseAudioLock);
		pauseAudioFlag=0;
		StandPause = 0;
		snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
		
		//5.99A
		 TRACE(DEBUG_CRITICAL, "PAUSE OFF control 111111\n");
		 sendPauseOFF(config[4]);
		 sendStatus();//6.00B
		 //5.99UParcheV
		 showMessage(-1, 0, MSG_INICIO_2, MSG_INICIO_3, 5, 6);
		 dateChanged();
		 showMessage(-1, 0, " ", " ", 5, 6);

		 if (stat(PAUSEFILE, &st)==0) 
		{
			TRACE(DEBUG_CRITICAL,"PAUSA1\n");
			remove(PAUSEFILE);
		}
	
	}
	setline(7, line8);

}


void pauseAudio(int force)
{
	if (!force)
	{
        pthread_mutex_lock(&stopMusicLock);
        if (stopMusic==1)
        {
            pthread_mutex_unlock(&stopMusicLock);
            return;	
        }
        pthread_mutex_unlock(&stopMusicLock);
        
        
        pthread_mutex_lock(&pubLockedLock);
        if (isPubLocked)
        {
            pthread_mutex_unlock(&pubLockedLock);
            return;
        }
        pthread_mutex_unlock(&pubLockedLock);
	}
    
	//if (pthread_mutex_trylock(&pauseAudioLock)==0)
	//{
 //       if (pauseAudioFlag)
 //       {
 //           pthread_mutex_unlock(&pauseLock);
 //           pauseAudioFlag = 0;
	//		chgn=1;
	//		//YX_API_AUDIO_Resume(0);
	//		snprintf(line8, 128, "Vol:%i           %c          %%t%%1", ys_audio_get_volume(), SPECIAL_CHAR_PLAY);
	//		
 //       }
 //       else
 //       {
 //           pthread_mutex_lock(&pauseLock);
 //           pauseAudioFlag = 1;
	//		//YX_API_AUDIO_Pause(0);//PAUSA
	//		snprintf(line8, 128, "Vol:%i           %c          %%t%%1", ys_audio_get_volume(), SPECIAL_CHAR_PAUSE);
	//		
	//	}
	//	setline(7, line8);
	//	pthread_mutex_unlock(&pauseAudioLock);
	//}
}

/***************************************************************/
/*			 Funciones para Gesti¢n de Entrada			   */
/***************************************************************/

static struct termios oldtty;
static int tty_fd = -1;




/***************************************************************/
/*			 Funciones de Conexi¢n con Servidor			  */
/***************************************************************/

/***************************************************************/
/*					  Cliente DayTime						*/
/***************************************************************/

int synchronizeDate()
{
	int rc, s, i;
	int count = 0;
	int ret = 1;
	char date[128], *pc;
	char *res, *res2, *res3, *tmpBuffer, *tmpBuffer2, *tmpBuffer3, tmpDate[64], tmpDate2[64];
	char *months[] = {"January", "February", "March", "April", "May", "June", "July",
        "August", "September", "October", "November", "December"};
	struct sockaddr_in sa;
	//struct hostent* hen;
	struct tm pdh;
	struct timeval tv;
	time_t intps;
#ifdef YUXING
	TimeStruct TSHora;
#endif
    
	if (checkConnLog()) showMessage(-1, 0, MSG_ACT_HORA, MSG_WAIT, 5, 6);
	
	pthread_mutex_lock(&iniFileAccessLock);
	TRACE(DEBUG_CRITICAL,"Antes del gethostbyname\n");
	host = gethostbyname(config[0]);
	TRACE(DEBUG_CRITICAL,"Despues del gethostbyname\n");
	if (host == NULL) TRACE(DEBUG_CRITICAL,"Ha fallado el gethostbyname\n");
	pthread_mutex_unlock(&iniFileAccessLock);
	if (!host) TRACE(DEBUG_CRITICAL,"NO HEN\n");
	if (host)
	{
		memset(&sa, 0, sizeof(sa));
		sa.sin_family = AF_INET;
		sa.sin_port = htons(13);
		memcpy(&sa.sin_addr.s_addr, host->h_addr_list[0], host->h_length);
        
		s = socket(AF_INET, SOCK_STREAM, 0);
		TRACE(DEBUG_WARN, "s: %i\n",s);
		if (s >= 0) 
		{
			fcntl(s, F_SETFL, O_NONBLOCK);
			rc = connect(s, (struct sockaddr *)&sa, sizeof(sa));
			while (count != 20) {
				if ((rc = connect(s, (struct sockaddr *)&sa, sizeof(sa))) != -1) break;
				sleep(1);
				count ++;
			}
			TRACE(DEBUG_CRITICAL,"rc: %i\n",rc);
			if (rc==0) 
			{
				pc = date;
                sleep(2);
				while ((rc = read(s, pc, 127 - (pc-date))) && rc != -1) pc += rc;
				
				
				close(s);
				if(rc == -1){
                    pc = date;
				}
                
				if(pc == date){
                    TRACE(DEBUG_CRITICAL, "dayTime: No se lee ningun byte del socket\n");
                    writeLogConexion("No se lee nada del servidor de hora", 1);
                    //MB Abril 2010
                    if(debugOn)
                    {
                        strcpy(msgDebug,"dayTime:No se lee ningun byte del socket");
                        sendDebug(NULL, config[4], msgDebug);
                    }
                    return 0;
				}
				else
                    TRACE(DEBUG_CRITICAL, "dayTime: Se han leido %d bytes del socket\n", pc-date);
                if(pc-date < 0)		
				    writeLogConexion("Se lee una cantida de bytes negativa del servidor de hora!!", 1);		
                
				sync();
				fflush(NULL);
                
				*pc = '\0';
				
				TRACE(DEBUG_CRITICAL, "dayTime: Se ha leido la cadena %s del servidor\n", date);
				sync();
				fflush(NULL);
                
                
				
                
				//MB Noviembre 2009 para control de zona horaria
				dameHourZone();
				intps = time(NULL) + hourZone;
				localtime_r(&intps, &pdh);
				TRACE(DEBUG_CRITICAL, "Zona horaria %s\n", asctime(&pdh));
				
				
				
                
				res = strtok_rr(date, ',', &tmpBuffer);
				if (res!=NULL)
				{
					res = strtok_rr(NULL, ',', &tmpBuffer);
					if (res!=NULL)
					{
						memset(tmpDate, '\0', 64);
						strncpy(tmpDate, res, 64);
						res2 = strtok_rr(tmpDate, ' ', &tmpBuffer2);
						if (res2!=NULL)
						{
							for(i=0;i<12;i++)
							{
								if (strcmp(months[i], res2)==0) break;
							}
							
							
							pdh.tm_mon = i;
							res2 = strtok_rr(NULL, ' ', &tmpBuffer2);
							if (res2!=NULL) pdh.tm_mday = atoi(res2);
						}
                        
						res = strtok_rr(NULL, ',', &tmpBuffer);
						if (res!=NULL)
						{
							memset(tmpDate, '\0', 64);
							strncpy(tmpDate, res, 64);
							res2 = strtok_rr(tmpDate, ' ', &tmpBuffer2);
							if (res2!=NULL)
							{
								
								
								pdh.tm_year = (atoi(res2) - 1900);
								res2 = strtok_rr(NULL, ' ', &tmpBuffer2);
								if (res2!=NULL)
								{
									memset(tmpDate2, '\0', 64);
									strncpy(tmpDate2, res2, 64);
									res2 = strtok_rr(tmpDate2, '-', &tmpBuffer2);
									if (res2!=NULL)
									{
										res3 = strtok_rr(res2, ':', &tmpBuffer3);
										if (res3!=NULL)
										{
											
											
											pdh.tm_hour = atoi(res3);
											res3 = strtok_rr(NULL, ':', &tmpBuffer3);
											if (res3!=NULL)
											{
												
												
												pdh.tm_min  = atoi(res3);
												res3 = strtok_rr(NULL, ':', &tmpBuffer3);
												if (res3!=NULL)
												{
													
													
													pdh.tm_sec = atoi(res3);
													tv.tv_usec = 0;
													tv.tv_sec = mktime(&pdh) + hourZone;
													if (settimeofday(&tv, NULL) == 0) {

#ifdef YUXING
														
                                                        
														//MB Noviembre 2009 para control de zona horaria
														dameHourZone();
														
														intps = mktime(&pdh) + hourZone;
														localtime_r(&intps, &pdh);
														
                                                        
														TRACE(DEBUG_CRITICAL, "Hora descargada %s\n", asctime(&pdh));
														writeLogConexion("Hora descargada correctamente del servidor", 1);
														//MB Abril de 2010
														if(debugOn)
														{
                                                            strcpy(msgDebug,"Hora descargada correctamente del servidor");
                                                            sendDebug(NULL, config[4],msgDebug);
														}
                                                        
														

														TSHora.year = (pdh.tm_year - 100)%2000;
														TSHora.month = pdh.tm_mon + 1;
														TSHora.day = pdh.tm_mday;
														
														TSHora.hour = pdh.tm_hour;
														TSHora.minute = pdh.tm_min;
														TSHora.second = 0;
														
														TSHora.dayofweek = pdh.tm_wday + 1;
                                                        
														if(YX_API_Timer_Set_Time(&TSHora) != 0)
                                                            TRACE(DEBUG_ERROR, "FALLO AL PONER LA HORA EN EL RELOJ DEL SISTEMA\n");
#endif
														//printf("year is %d,month is %d,date is %d\n",pdh.tm_year+1900,pdh.tm_mon,pdh.tm_mday);
														//printf("year2 is %d,month2 is %d,date2 is %d,hour2 is %d,minute is %d\n",b.year+2000,b.month,b.day,b.hour,b.minute);

														dateChanged();
													}
												}
											}
										}
									}
								}
							}
						}
					}
				}
			}
			else ret = 0;
		}
		else ret = 0;
	}
	else ret = 0;
	
	// Código comentado ya que, si un fallo en synchronizeDate no finaliza la conexión no se debe
	// tirar la red y levantarla de nuevo ya que provocaría errores de conexión fatales.
	
    /*	if ((!ret) && (connectedBox != 2) && (checkConnection) && (!dirEstatico))	// Control de errores solo cuando la caja es conectada por ADSL.
     {
     if (pthread_mutex_trylock(&checkConnectionLock)==0) {
     checkConnection = 0;
     pthread_mutex_unlock(&checkConnectionLock);
     }
     pthread_mutex_lock(&connectedBoxLock);
     connectedBox = 0;
     pthread_mutex_unlock(&connectedBoxLock);
     }
     */
	return ret;
}

void connectionControl(void *arg)
{
	
	int res, i;
	extern Date connStart, connEnd, connCurrent;
	char aux[45];
	
	struct tm pdh;
	time_t intps;
	FILE *HourConFile;


	
	
	host = gethostbyname(config[0]);  //Al iniciar el thread de conexion se realiza el gethostbyname
	writeLogConexion("Primera vez que leemos el ini", 1);	
	initConnStart();
	firstIni = 0;
	

	
    
	for(;;)
	{
		

		Semaforolog(CONNECTIONCONTROLLOG,"Intento bloquear changeIniLock\n");
		pthread_mutex_lock(&changeIniLock);
		Semaforolog(CONNECTIONCONTROLLOG,"changeIniLock Bloqueado\n");
		if (changeIni)
		{
			initConnStart();
			changeIni = 0;
		}
		pthread_mutex_unlock(&changeIniLock);
		Semaforolog(CONNECTIONCONTROLLOG,"changeIniLock liberado\n");
		
		

		
		intps = time(NULL);
		localtime_r(&intps, &pdh);
	
		connCurrent.hour = pdh.tm_hour;
		connCurrent.minute = pdh.tm_min;
		connCurrent.second = pdh.tm_sec;
		connCurrent.day = pdh.tm_mday;
		connCurrent.month = pdh.tm_mon+1;
		connCurrent.year = pdh.tm_year+1900;

	
        
		Semaforolog(CONNECTIONCONTROLLOG,"Intento bloquear forceConnectionLock\n");	 
		pthread_mutex_lock(&forceConnectionLock);
		Semaforolog(CONNECTIONCONTROLLOG,"forceConnectionLock bloqueado\n");
		if (forceConnectionFlag == 1)
		{
			TRACE(DEBUG_CRITICAL,"Conection control: Fuerzan la conexion\n");
			//MB Abril 2010
			if(debugOn)
			{
                strcpy(msgDebug,"Conection control: Fuerzan la conexion");
                sendDebug(NULL, config[4],msgDebug);
			}
            
			
			
			connStart.hour = pdh.tm_hour;
			connStart.minute = pdh.tm_min;
			connStart.second = pdh.tm_sec;
			connStart.day = pdh.tm_mday;
			connStart.month = pdh.tm_mon+1;
			connStart.year = pdh.tm_year+1900;
			updateEndConnTime();
		}
		pthread_mutex_unlock(&forceConnectionLock);
		Semaforolog(CONNECTIONCONTROLLOG,"forceConnectionLock desbloqueado\n");
        
		TRACE(DEBUG_CRITICAL,"\nNextConn: %d/%d/%d %d:%d:%d\n", connStart.day, connStart.month, connStart.year, connStart.hour, connStart.minute, connStart.second);fflush(stdin);
		TRACE(DEBUG_CRITICAL,"EndConn: %d/%d/%d %d:%d:%d\n", connEnd.day, connEnd.month, connEnd.year, connEnd.hour, connEnd.minute, connEnd.second);fflush(stdin);
		
		
			

		while ((checkDates(&connCurrent, &connStart)<=0)&&(checkDates(&connEnd, &connCurrent)<=0)&&
               (checkTimeSeconds(&connStart, &connCurrent, &connEnd)))
		{

            
			TRACE(DEBUG_CRITICAL,"Dentro del bucle\n");
			writeLogHilo(DEBUG_CRITICAL,"Dentro del bucle\n");
            
			pthread_mutex_lock(&connectionProcessLock);
			connectionProcess = 1;
			pthread_mutex_unlock(&connectionProcessLock);
			TRACE(DEBUG_CRITICAL,"Dentro del bucle2\n");
#ifdef YUXING
                if (ftpThread == 0)
				{

#endif
					TRACE(DEBUG_CRITICAL,"Dentro del bucle3\n");
                    pthread_mutex_lock(&forceConnectionLock);
					TRACE(DEBUG_CRITICAL,"Dentro del bucle31\n");
                    if(forceConnectionFlag != 1) {
                        //es automatica luego ponemos almohadilla
						TRACE(DEBUG_CRITICAL,"Dentro del bucle32\n");
                       // pthread_mutex_lock(&activeChannelLock);
                        //if (channelNames)//By MB marzo 2009 para mostrar mensaje con nombres de canales
                        //{
                            /*snprintf(line2, 20, "%%t%%1#%s", channelListNames[activeChannel]);*/
							//snprintf(line2, 128, "#CH :%s", channelListNames[activeChannel]);
						 if(numLoad == 0)
						 {
							 snprintf(line6, 128, "%s:CONN", MSG_DURACION_0);
						 }
						 else
						 {
							snprintf(line6, 128, "%s: %s   CONN", MSG_DURACION_0, trim(tail->audioLength));
						 }
							
                            TRACE(DEBUG_CRITICAL,"Mensaje en pantalla \n");
							TRACE(DEBUG_CRITICAL,"Dentro del bucle33\n");
                        //}
       //                 else
       //                 {
       //                     /*snprintf(line2, 20, "%%t%%1#%s", channelList[activeChannel]);*/
							//snprintf(line2, 128, "#CH :%s", channelList[activeChannel]);
       //                     TRACE(DEBUG_CRITICAL,"Mensaje en pantalla codigo \n");
       //                 }
                       // pthread_mutex_unlock(&activeChannelLock);
							TRACE(DEBUG_CRITICAL,"Dentro del bucle34\n");
						//5.99B
						if (pauseAudioFlag==0)
						{
							snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
						}
						else
						{
							snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PAUSE);
						}
						//snprintf(line8, 20, "%%t");
						/*setline(7, line8);*/
						TRACE(DEBUG_CRITICAL,"Dentro del bucle35\n");		
                        if (pthread_mutex_trylock(&displayAccessLock)==0)
                        {
                            //MB MAyo 2011
                            pthread_mutex_lock(&standByLock);
                            /*if (standByState==1) showWelcomeMsg(version);
                            else showMessage(-1, 0, line8, line2, 7, 0);*///febrero 2013
                            if (standByState==0)
								showMessage(-1, 0, line8, line6, 7, 4);
								 
                            pthread_mutex_unlock(&standByLock);
                            //showMessage(-1, 0, line1, line2);
                            pthread_mutex_unlock(&displayAccessLock);
                        }
						TRACE(DEBUG_CRITICAL,"Dentro del bucle36\n");
                    }
                    pthread_mutex_unlock(&forceConnectionLock);
                    
                    if (connectedBox == 2 && !estaPPPConectado()) {
                        i = 0;
                        do {
                            i++;
                            TRACE(DEBUG_CRITICAL, "Conexion forzada, intento %i\n", i);
                            res = conectaPPP(5, 6);
                            if (forceConnectionFlag) 
                                i = 4;
                            if ((res != PPP_CONNECTED) && (i!=4)) 
                                sleep(60);
                        }
                        while ((i < 4) && (res != PPP_CONNECTED));
                        if (!estaPPPConectado()) {
                            pthread_mutex_lock(&endConnWorkLock);
                            endConnWork = 1;
                            pthread_mutex_unlock(&endConnWorkLock);
                            connError = 2;
                        }
                    }
					TRACE(DEBUG_CRITICAL,"Dentro del bucle4\n");
					//5.99
					  if ((connectedBox == 4 || connectedBox3G) && !estaPPPConectado()) {
                        i = 0;
                        do {
                            i++;
                            TRACE(DEBUG_CRITICAL, "Conexion forzada, intento %i\n", i);
                            res = connectMobile();
                            if (forceConnectionFlag) 
                                i = 4;
                            if ((res != 1) && (i!=4)) 
                                sleep(60);
                        }
                        while ((i < 4) && (res != 1));
                        if (!estaPPPConectado()) {
                            pthread_mutex_lock(&endConnWorkLock);
                            endConnWork = 1;
                            pthread_mutex_unlock(&endConnWorkLock);
                            connError = 2;
                        }
                    }
					 TRACE(DEBUG_CRITICAL,"Dentro del bucle5\n");                   
                    if (!(connectedBox == 2 && !estaPPPConectado()))
                    {
                        TRACE(DEBUG_CRITICAL,"No hay hilo\n");
                        /*if (!synchronizeDate())
                         {
                         pthread_mutex_lock(&endConnWorkLock);
                         endConnWork = 1;
                         pthread_mutex_unlock(&endConnWorkLock);
                         connError = 2;
                         }
                         else
                         {*/
                        synchronizeDate();
						Semaforolog(CONNECTIONCONTROLLOG,"Intento bloquear iniFileAccessLock\n");
						pthread_mutex_lock(&iniFileAccessLock);
						Semaforolog(CONNECTIONCONTROLLOG,"iniFileAccessLock bloqueado\n");
						//sendConexion(NULL, config[4]);
						//Plat 520
						if(forceConnectionFlag != 1) {
						
							sendConexion(NULL, config[4], "Conexion_NORMAL");//6.00 PLAT 293
						}
						else
							pthread_mutex_unlock(&iniFileAccessLock);

						Semaforolog(CONNECTIONCONTROLLOG,"iniFileAccessLock desbloqueado\n");
                        
						pthread_mutex_lock(&endConnWorkLock);
						endConnWork = 0;
						pthread_mutex_unlock(&endConnWorkLock);
                        
						TRACE(DEBUG_CRITICAL,"Creo el hilo\n");
                        
						pthread_create(&ftpThread, NULL, (void*) ftpConnection, NULL);
						usleep(100000);//6.00B
                        /*}*/
                    }
					usleep(10);//6.00B
                }
                TRACE(DEBUG_CRITICAL,"Dentro del bucle 6\n");
                Semaforolog(CONNECTIONCONTROLLOG,"Intento bloquear endConnWorkLock\n");
                pthread_mutex_lock(&endConnWorkLock);
                Semaforolog(CONNECTIONCONTROLLOG,"endConnWorkLock bloqueado\n");
                
                if (endConnWork)
                {
                    endConnWork = 0;
                    pthread_mutex_unlock(&endConnWorkLock);
                    Semaforolog(CONNECTIONCONTROLLOG,"endConnWorkLock desbloqueado\n");
                    
                    TRACE(DEBUG_CRITICAL,"Salgo del bucle\n\n");
                    writeLogHilo(DEBUG_CRITICAL,"Salgo del bucle\n\n");
                    
                    break;
                }
                pthread_mutex_unlock(&endConnWorkLock);
                Semaforolog(CONNECTIONCONTROLLOG,"endConnWorkLock desbloqueado\n");
                
                TRACE(DEBUG_CRITICAL,"Sigo dentro del bucle\n\n");
                writeLogHilo(DEBUG_CRITICAL,"Sigo dentro del bucle\n\n");
                
                sleep(CONNCHKINTERVAL);
                
             

				
			intps = time(NULL);
			localtime_r(&intps, &pdh);
	
			connCurrent.hour = pdh.tm_hour;
			connCurrent.minute = pdh.tm_min;
			connCurrent.second = pdh.tm_sec;
			connCurrent.day = pdh.tm_mday;
			connCurrent.month = pdh.tm_mon+1;
			connCurrent.year = pdh.tm_year+1900;
            }

#ifdef YUXING
                if (ftpThread != 0)
                {

#endif
                    TRACE(DEBUG_CRITICAL,"ConnectionControl: AÂœn hay thread de conexi¢n (FtpThread)\n");
                    writeLogHilo(DEBUG_CRITICAL,"ConnectionControl: AÂœn hay thread de conexi¢n (FtpThread)\n");
                    
                    pthread_mutex_lock(&stopConnLock);
                    stopConn = 1;
                    pthread_mutex_unlock(&stopConnLock);
                    
                    TRACE(DEBUG_CRITICAL,"ConnectionControl: Espera a que el FtpThread muera\n");
                    writeLogHilo(DEBUG_CRITICAL,"ConnectionControl: Espera a que el FtpThread muera\n");
                    
                    pthread_join(ftpThread, NULL);
                    
                    TRACE(DEBUG_CRITICAL,"ConnectionControl: FtpThread muerto\n");
                    writeLogHilo(DEBUG_CRITICAL,"ConnectionControl: FtpThread muerto\n");
                    
                    TRACE(DEBUG_CRITICAL,"ConnectionControl: antes semaforo stopConnLock \n");
                    writeLogHilo(DEBUG_CRITICAL,"ConnectionControl: antes semaforo stopConnLock\n");
                    pthread_mutex_lock(&stopConnLock);
                    stopConn = 0;
                    pthread_mutex_unlock(&stopConnLock);
                    
                    TRACE(DEBUG_CRITICAL,"ConnectionControl: antes semaforo logConnLock \n");
                    writeLogHilo(DEBUG_CRITICAL,"ConnectionControl: antes semaforo logConnLock\n");
                    pthread_mutex_lock(&logConnLock);
                    if (logConnection==1) logConnection = 0;
                    pthread_mutex_unlock(&logConnLock);
                    
                    TRACE(DEBUG_CRITICAL,"ConnectionControl: antes semaforo iniFileAccessLock \n");
                    writeLogHilo(DEBUG_CRITICAL,"ConnectionControl: antes semaforo iniFileAccessLock\n");
                    pthread_mutex_lock(&iniFileAccessLock);
                    sendDesconex(NULL, config[4]);
					//Marzo 2013
					if ((HourConFile= fopen(CONNENDFILE, "w+")) != NULL) 
					{
						fprintf(HourConFile, "%d:%d:%d:%d:%d:%d\n",connCurrent.hour, connCurrent.minute, connCurrent.second, connCurrent.day, connCurrent.month, connCurrent.year);
						fflush(HourConFile);
						fsync(fileno(HourConFile));
						dateConnEnd = 1;
						fclose(HourConFile);
					}

                    
                    TRACE(DEBUG_CRITICAL,"ConnectionControl: Despues de actualizar horas de conexion \n");
                    writeLogHilo(DEBUG_CRITICAL,"ConnectionControl: Despues de actualizar horas de conexion\n");

#ifdef YUXING
                    ftpThread = 0;
#endif

                }
                else 
                {
                    TRACE(DEBUG_CRITICAL,"ConnectionControl: No hay thread de conexi¢n (FtpThread)\n");
                    writeLogHilo(DEBUG_CRITICAL,"ConnectionControl: No hay thread de conexi¢n (FtpThread)\n");
                    
                    pthread_mutex_lock(&logConnLock);
                    if (logConnection==1) logConnection = 0;
                    pthread_mutex_unlock(&logConnLock);
                }
                
                if (connectionProcess)
                {
					
                    pthread_mutex_lock(&activeChannelLock);
      //              if (channelNames)//By MB marzo 2009 para mostrar mensaje con nombres de canales
      //              {				
      //                  /*snprintf(line2, 20, "%%t%%1 %s", channelListNames[activeChannel]);*/
						//snprintf(line2, 128, "CH : %s", channelListNames[activeChannel]);
      //                  TRACE(DEBUG_CRITICAL,"Mensaje en pantalla \n");
      //              }
      //              else
      //              {
      //                  /*snprintf(line2, 20, "%%t%%1 %s", channelList[activeChannel]);*/
						//snprintf(line2, 128, "CH : %s", channelList[activeChannel]);
      //                  TRACE(DEBUG_CRITICAL,"Mensaje en pantalla \n");
      //              }
					//5.99B
					snprintf(line6, 128, "%s:", MSG_DURACION_0);
					setline(4, line6);

                    pthread_mutex_unlock(&activeChannelLock);
					
					//5.99B
					if (pauseAudioFlag==0)
					{
						snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
					}
					else
					{
						snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PAUSE);
					}
					//snprintf(line8, 20, "%%t");
					/*setline(7, line8);*/
								
                    if (pthread_mutex_trylock(&displayAccessLock)==0)
                    {
                        //MB Mayo 2011
                        pthread_mutex_lock(&standByLock);
                        /*if (standByState==1) showWelcomeMsg(version);
                        else showMessage(-1, 0, line8, line2, 7, 0);*///febrero 2013
						if (standByState==1)
							showMessage(-1, 0, line8, line2, 7, 0);
                        pthread_mutex_unlock(&standByLock);
                        //showMessage(-1, 0, line1, line2);
                        pthread_mutex_unlock(&displayAccessLock);
                    }
                    
                    updateStartConnTime();
                    updateEndConnTime();
                    snprintf(aux, 45, "NextConn: %d/%d/%d %d:%d:%d", connStart.day, connStart.month, connStart.year, connStart.hour, connStart.minute, connStart.second);
                    writeLogConexion(aux, 1);
                    snprintf(aux, 45, "EndConn: %d/%d/%d %d:%d:%d", connEnd.day, connEnd.month, connEnd.year, connEnd.hour, connEnd.minute, connEnd.second);
                    writeLogConexion(aux, 1);
                    
                    //MB Abril 2010
                    if(debugOn)
                    {
                        snprintf(msgDebug, 48, "NextConn: %d/%d/%d %d:%d:%d", connStart.day, connStart.month, connStart.year, connStart.hour, connStart.minute, connStart.second);
                        msgDebug[strlen(msgDebug)-1] = '\0';
                        sendDebug(NULL, config[4], msgDebug);
                        snprintf(msgDebug, 48, "EndConn: %d/%d/%d %d:%d:%d", connEnd.day, connEnd.month, connEnd.year, connEnd.hour, connEnd.minute, connEnd.second);
                        msgDebug[strlen(msgDebug)-1] = '\0';
                        sendDebug(NULL, config[4], msgDebug);  
                    }
                    
                    if (estaPPPConectado()) desconectaPPP();
                    
                    pthread_mutex_lock(&connectionProcessLock);
                    connectionProcess = 0;
                    pthread_mutex_unlock(&connectionProcessLock);
                }
                
                pthread_mutex_lock(&forceConnectionLock);
                if (forceConnectionFlag ==1)
                {
                    TRACE(DEBUG_CRITICAL,"Conexion forzada\n");
                    //MB Abril 2010
                    if(debugOn)
                    {
                        strcpy(msgDebug,"Conexion forzada");
                        sendDebug(NULL, config[4],msgDebug);
                    }
                    
                    /*initConnStart();
                     forceConnectionFlag = 0;*/
                    //MB Abril 2009 Cambion de orden para que cuando initConnStar llame a UpdateEndConnTime el flag este a cero.
                    forceConnectionFlag = 0;
                    initConnStart();
                    snprintf(aux, 45, "NextConn: %d/%d/%d %d:%d:%d", connStart.day, connStart.month, connStart.year, connStart.hour, connStart.minute, connStart.second);
                    writeLogConexion(aux, 1);
                    snprintf(aux, 45, "EndConn: %d/%d/%d %d:%d:%d", connEnd.day, connEnd.month, connEnd.year, connEnd.hour, connEnd.minute, connEnd.second);
                    writeLogConexion(aux, 1);
                    writeLogConexion("Fin de la conexion forzada", 1);
                    
                    //MB Abril 2010
                    if(debugOn)
                    {
                        snprintf(msgDebug, 48, "NextConn: %d/%d/%d %d:%d:%d", connStart.day, connStart.month, connStart.year, connStart.hour, connStart.minute, connStart.second);
                        msgDebug[strlen(msgDebug)-1] = '\0';
                        sendDebug(NULL, config[4],msgDebug);
                        snprintf(msgDebug, 48, "EndConn: %d/%d/%d %d:%d:%d", connEnd.day, connEnd.month, connEnd.year, connEnd.hour, connEnd.minute, connEnd.second);
                        msgDebug[strlen(msgDebug)-1] = '\0';
                        sendDebug(NULL, config[4],msgDebug);
                        strcpy(msgDebug,"Fin de la conexion forzada");
                        sendDebug(NULL, config[4],msgDebug);
                    }

                }
                pthread_mutex_unlock(&forceConnectionLock);
                
                TRACE(DEBUG_CRITICAL,"ConnectionControl: Acabamos \n");
                writeLogHilo(DEBUG_CRITICAL,"ConnectionControl: Acabamos\n");
                
                sleep(CONNCHKINTERVAL);
            }	
        }
        
        
        /***************************************************************/
        /*	Funciones para la Administraci¢n de Espacio en Disco	 */
        /***************************************************************/
        
        int getFreeHDSpace()
        {
            int lineCnt, i, cnt, percent = -1;
            FILE *fp;
            char line[128], percentStr[10], *ptr;//Junio 2010 antes percentStr[4]

           system("df /mnt/usb1 > /root/CNF/freeSpace"); 
		   
                //waitpid(pid, NULL, 0);
                if (checkFile(FREESPACEFILE)==1)
                {
                    memset(line, '\0', 128);
                    if ((fp = fopen(FREESPACEFILE, "r"))!=NULL)
                    {
                        readLine(fp, line, &lineCnt, NULL);
                        readLine(fp, line, &lineCnt, NULL);
                        ptr = strchr(line, '%');
                        if ((strlen(line)>3) && (ptr!=NULL))
                        {

                            cnt=0;
                            while ((*ptr!=' ') && cnt<4)
                               
                            {
                                ptr--;
                                cnt++;
                                                       
                            }
                            //Junio 2010
                            cnt=1;
                            while ((*ptr==' '))
                            {
                                ptr--;
                            }
                            while ((*ptr!=' ') && cnt<9)
                            {
                                ptr--;
                                cnt++;
                            }//
                            
                            if (cnt>1)
                            {
                                //MB septiembre 2010
                                if ((*ptr!=' '))
                                {
                                    ptr--;
                                    cnt++;
                                }
                                for(i=0;i<(cnt)-1;i++)
                                    memcpy(&percentStr[i], ++ptr, 1);
                                
                                
                                percentStr[i] = '\0';
								TRACE(DEBUG_CRITICAL, "TAMAÑO DISPONIBLE VALE !!!! %s\n", percentStr);
                            }
                            
                            if (strlen(percentStr)>0)
                            {
                                percent = atoi(percentStr);
								TRACE(DEBUG_CRITICAL, "TAMAÑO DISPONIBLE int VALE !!!! %d\n", percent);
                                //if ((percent<0)||(percent>100))

                            }
                        }
                        fclose(fp);
                    }
                    remove(FREESPACEFILE);
                }	 	
                return percent;
            
        }
        
        
#ifdef YUXING
        //MB septiembre 2010
        
        int getHDSpace(void)
        {
            int lineCnt, i, cnt, percent = -1;
            pid_t pid;
            FILE *fp;
            char line[128], percentStr[10], *ptr;//Junio 2010 antes percentStr[4]
            
            char *cmd[] = {"/bin/sh", "-c", "df > /root/CNF/HddSpace", NULL};
            
            
            pid = fork();
            
            if (pid == 0) 
            {
                execv(cmd[0], cmd);
                return -1;
            } 
            else 
            {
                waitpid(pid, NULL, 0);
                if (checkFile(SPACEHDD)==1)
                {
                    memset(line, '\0', 128);
                    if ((fp = fopen(SPACEHDD, "r"))!=NULL)
                    {
                        readLine(fp, line, &lineCnt, NULL);
                        readLine(fp, line, &lineCnt, NULL);
                        readLine(fp, line, &lineCnt, NULL);
                        readLine(fp, line, &lineCnt, NULL);
                        readLine(fp, line, &lineCnt, NULL);
                        ptr = strchr(line, '%');
                        if ((strlen(line)>3) && (ptr!=NULL))
                        {
                            cnt=0;
                            for(i=0;i<3;i++)
                            {
                                while ((*ptr!=' '))
                                {
                                    ptr--;
                                }
                                while ((*ptr==' '))
                                {
                                    ptr--;	
                                }
                                
                            }
                            //Junio 2010
                            cnt=1;
                            while ((*ptr==' '))
                            {
                                ptr--;
                            }
                            while ((*ptr!=' ') && cnt<9)
                            {
                                ptr--;
                                cnt++;
                            }//
                            
                            if (cnt>1)
                            {
                                
                                //MB diciembre 2010
                                if ((*ptr!=' '))
                                {
                                    ptr--;
                                    cnt++;
                                }
                                
                                for(i=0;i<(cnt)-1;i++)
                                    memcpy(&percentStr[i], ++ptr, 1);
                                
                                percentStr[i] = '\0';
                            }
                            
                            if (strlen(percentStr)>0)
                            {
                                percent = atoi(percentStr);
                                
                            }
                        }
                        fclose(fp);
                    }
                    remove(SPACEHDD);
                }	 	
                return percent;
            }
        }
        
#endif
        
        
        void insertErasableItem(ErasableItem *item)
        {
            int i = 0, find = 0;
            ErasableItem *tmpItem = NULL, *lastTmpItem = NULL;
            
            if (firstErasableItem == NULL)
            {
                firstErasableItem = item;
                lastErasableItem = item;
            }
            else
            {
                while(i<erasableItemCount)
                {	  
                    if (i==0)
                        tmpItem = firstErasableItem;
                    else
                    {
                        lastTmpItem = tmpItem;
                        tmpItem = tmpItem->nextItem;
                    }
                    
                    if (item->insertDate.year < tmpItem->insertDate.year)
                        find = 1;
                    else if (item->insertDate.year == tmpItem->insertDate.year)
                    {
                        if (item->insertDate.month < tmpItem->insertDate.month)
                            find = 1;
                        else if (item->insertDate.month == tmpItem->insertDate.month)
                        {	   
                            if (item->insertDate.day < tmpItem->insertDate.day)
                                find = 1;
                            else if (item->insertDate.day == tmpItem->insertDate.day)
                            { 
                                if (item->insertDate.hour < tmpItem->insertDate.hour)
                                    find = 1;  
                                else if (item->insertDate.hour == tmpItem->insertDate.hour)
                                {
                                    if (item->insertDate.minute < tmpItem->insertDate.minute)
                                        find = 1;
                                    else if (item->insertDate.minute == tmpItem->insertDate.minute)
                                    {
                                        if (item->insertDate.second <= tmpItem->insertDate.second)
                                            find = 1;
                                    }
                                }
                            }
                        }
                    }
                    
                    if (find) break;
                    i++;
                } 
                
                if (tmpItem == firstErasableItem)
                {
                    if (find)
                    {
                        item->nextItem = firstErasableItem;
                        firstErasableItem = item;
                    }
                    else
                    {
                        item->nextItem = firstErasableItem->nextItem;
                        if (firstErasableItem->nextItem == NULL)
                            lastErasableItem = item;
                        firstErasableItem->nextItem = item;
                    }
                }
                else if (tmpItem == lastErasableItem)
                {
                    if (find)
                    {
                        lastTmpItem->nextItem = item;
                        item->nextItem = lastErasableItem;
                    }
                    else
                    {
                        lastErasableItem->nextItem = item;
                        lastErasableItem = item;
                    }
                }
                else
                {
                    item->nextItem = tmpItem;
                    lastTmpItem->nextItem = item;
                }
            }
            
            erasableItemCount++;
        }
        
        void checkProgrammedItems()
        {
            FILE *fp;
            char lineBuffer[128];
            int lineCounter = 0, i;
            ErasableItem *item;
            
            pthread_mutex_lock(&chnFileAccessLock);
            if ((fp = fopen(CHNFILE, "r"))!=NULL)
            {
                while (readLine(fp, lineBuffer, &lineCounter, NULL)>0)
                {
                    item = firstErasableItem;
                    for(i=0;i<erasableItemCount;i++)
                    {
                        if (strstr(lineBuffer, item->fileName)!=NULL)
                            item->programmed = 1;
                        item = item->nextItem;
                    }
                }
                
                fclose(fp);
            }
            pthread_mutex_unlock(&chnFileAccessLock);
        }
        
        void checkProgrammedPub()
        {
            FILE *fp;
            char lineBuffer[128];
            //MB febrero 2010
            char *result, *tmpBuff;
            //char fileName[25];
            char fileName[18]; //MB Septiembre 2010 reducimos a 18 para liberar memoria
            int lineCounter = 0, i,r;
            int idx; 
            ErasableItem *item;
            
            pthread_mutex_lock(&pubFileAccessLock);
            if ((fp = fopen(PUBFILE, "r"))!=NULL)
            {
                /*while (readLine(fp, lineBuffer, &lineCounter, NULL)>0)
                 {
                 item = firstErasableItem;
                 for(i=0;i<erasableItemCount;i++)
                 {
                 if (strstr(lineBuffer, item->fileName)!=NULL)
                 item->programmed = 1;
                 item = item->nextItem;
                 }
                 }*/
                //MB febrero 2010 para diferenciar entre mayusculas y minusculas
                while (readLine(fp, lineBuffer, &lineCounter, NULL)>0)
                {
                    //TRACE(DEBUG_CRITICAL, "while\n");
                    result = strtok_rr(lineBuffer, '\t', &tmpBuff);
                    result = NULL; 
                    idx = 0;
                    while(((result = strtok_rr(NULL, '\t', &tmpBuff)) != NULL))
                    {
                        idx++;
                        
                        switch (idx)
                        {
                            case 2:
                                //TRACE(DEBUG_CRITICAL, "Case2\n");
                                //TRACE(DEBUG_CRITICAL, "Result %s\n", result);
                                //if (strlen(result)<25)
                                if (strlen(result)<18)//MB septiembre 2010 para liberar memoria
                                {
                                    TRACE(DEBUG_CRITICAL, "if case\n");
                                    strcpy(fileName, result);
                                    //TRACE(DEBUG_CRITICAL, "Nombre fichero en cun %s\n", fileName);
									
                                }
                                
                                break;
                        }
                    }
                    item = firstErasableItem;
                    for(i=0;i<erasableItemCount;i++)
                    {
                        
                        //if (strstr(lineBuffer, item->fileName)!=NULL)//Diferenciaba entre mayusculas y minusculas.
                        r=strcasecmp(fileName, item->fileName);
                        TRACE(DEBUG_CRITICAL, "i vale %d strcase vale %d\n", i, r);
                        TRACE(DEBUG_CRITICAL, "Nombre fichero %s\n", item->fileName);
                        TRACE(DEBUG_CRITICAL, "Nombre fichero en cun %s\n", fileName);
                        
                        if (r == 0)
                            
                        {
                            item->programmed = 1;
                            TRACE(DEBUG_CRITICAL, "fichero progamadoooooooo\n");
                            
                            
                        }
                        item = item->nextItem;
                    }
                }
                
                fclose(fp);
            }
            pthread_mutex_unlock(&pubFileAccessLock);
        }
        
        int clearNoProgFiles(int type)
        {
            
            // MB: Cambiada la forma de obtener archivos del directorio 27/02/09
            DIR *fdDir;
            struct dirent *d;
            char  fileName[128];
            struct stat st; 
            ErasableItem *item; //*delItem;
            int i, ready = 0, elementosAlocatados = 0;
            int firsttime = 1;
			struct tm pdh; 
			
            
            TRACE(DEBUG_CRITICAL, "Limpiando los ficheros no programados\n");
            //MB Abril 2010
            if(debugOn)
            {
                strcpy(msgDebug,"Limpiando los ficheros no programados");
                sendDebug(NULL, config[4],msgDebug);
            }
            
            firstErasableItem = NULL;
            lastErasableItem = NULL;
            erasableItemCount = 0;
            //MB Enero 2010
            if (type)
                fdDir = opendir(musicDir);
            else
                fdDir = opendir(pubDir);
            if(fdDir == NULL){
                TRACE(DEBUG_CRITICAL, "Error1\n");
                return 0;
            }
            TRACE(DEBUG_CRITICAL, "Antes de entrar en el directorio %s\n", musicDir);
            
            do{
                int limit = 100, insert = 1;
                erasableItemCount = 0;
                item = firstErasableItem;
                while( (d = readdir(fdDir)) != NULL && limit){
                    if (type)
                        snprintf(fileName, 128, "%s%s", musicDir, d->d_name);
                    else
                        snprintf(fileName, 128, "%s%s", pubDir, d->d_name);
                    TRACE(DEBUG_CRITICAL, "Archivo %s\n", fileName);
                    

                    if(insert)
                    {
                        if (stat(fileName, &st)==0){
                            localtime_r(&(st.st_mtime), &pdh);       
                            if(firsttime){ 
                                elementosAlocatados++;
                                if(limit != 100) item = item->nextItem;//17/06/09
                                item = malloc(sizeof(ErasableItem));
                            }
                            /*else{
                             item = item->nextItem;
                             }
                             if(limit == 100 && !firsttime){
                             item = firstErasableItem;
                             firstErasableItem = NULL;
                             lastErasableItem = NULL;
                             }*///By MB 17/06/09
                             item->insertDate.day = pdh.tm_mday;      
			 item->insertDate.month = pdh.tm_mon+1;   
			 item->insertDate.year = pdh.tm_year+1900;
			 item->insertDate.hour =  pdh.tm_hour;   
			 item->insertDate.minute = pdh.tm_min;   
			 item->insertDate.second = pdh.tm_sec;      
                            //strncpy(item->fileName, d->d_name, 25);
                            strncpy(item->fileName, d->d_name, 18);//MB septiembre 2010 para liberar memoria
                            item->programmed = 0;
                            
                            
                            insertErasableItem(item);
                            
                            limit--;
                        }
                    }
                }
                //firsttime = 0;By MB 17/06/09
                //closedir(fdDir);
                TRACE(DEBUG_CRITICAL, "Fin lectura archivos!!!!!!!!\n");
                
                if (type)
                    checkProgrammedItems();
                else
                    checkProgrammedPub();
                
                item = firstErasableItem;
                /*for (i=0;i<erasableItemCount;i++){
                 if (item->programmed == 0){
                 if (type)
                 snprintf(fileName, 128, "%s%s", musicDir, item->fileName);
                 else
                 snprintf(fileName, 128, "%s%s", pubDir, item->fileName);
                 
                 if (stat(fileName, &st)==0){
                 if (getFreeHDSpace()<=obj){
                 TRACE(DEBUG_CRITICAL, "He llegado al objetivo!!!!!!");			      
                 ready = 1;
                 break;
                 }		      
                 TRACE(DEBUG_CRITICAL, "Eliminando %s\n", fileName);
                 remove(fileName);
                 }
                 }
                 item = item->nextItem;
                 }*///170609
                TRACE(DEBUG_CRITICAL, "erasableItemCount!!!!!!!! %d\n",erasableItemCount);
                for (i=0;i<erasableItemCount;i++){
                    if (item->programmed == 0){
                        if (type)
                            snprintf(fileName, 128, "%s%s", musicDir, item->fileName);
                        else
                            snprintf(fileName, 128, "%s%s", pubDir, item->fileName);
                        
                        if (stat(fileName, &st)==0){
                            if (!purgeCun){ //MB febrero 2010
                                
                                if (getFreeHDSpace()<0)
                                {
                                    writeLogConexion("He llegado al objetivo de limpieza en no prog tamaño disc mal!!!!!!", 1);
                                    sendFinPurgado(NULL, config[4]);
                                    ready = 1;
									listaLimit = 0;//5.99T
                                    sync();
                                    if (!percentLimit)
                                    {
                                        TRACE(DEBUG_CRITICAL, "percentLimit 0 reinicio.\n");
                                        system("reboot");
                                    }
                                    else
                                        break;
                                }
                                
                                else if (getFreeHDSpace()>=obj)
                                {
                                    TRACE(DEBUG_CRITICAL, "He llegado al objetivo!!!!!!");
                                    writeLogConexion("He llegado al objetivo de limpieza en no prog!!!!!!", 1);
                                    //MB Abril 2010
                                    if(debugOn)
                                    {
                                        strcpy(msgDebug,"He llegado al objetivo de limpieza en no programados");
                                        sendDebug(NULL, config[4], msgDebug);
                                    }
                                    sendFinPurgado(NULL, config[4]);//MB Enero 2010
                                    ready = 1;
									listaLimit = 0;//5.99T
                                    //remove(GARBAGEFILE);//Junio09
                                    sync();
                                    if (!percentLimit)//MB Mayo 2010
                                    {
                                        TRACE(DEBUG_CRITICAL, "percentLimit 0 reinicio.\n");
                                        system("reboot");
                                    }
                                    else
                                        break;
                                }
                            }
                            TRACE(DEBUG_CRITICAL, "Eliminando %s\n", fileName);
                            remove(fileName);
                        }
                    }
#ifdef YUXING
                    TRACE(DEBUG_CRITICAL, "!!!!!!!!!!!!!!!!!!!!!!!!!!!Liberando fichero, numero: %d\n", i);
                    free(item);
                    TRACE(DEBUG_CRITICAL, "!!!!!!!!!!!!!!!!!!!!!!!!!!!Fichero liberado, numero: %d\n", i);
#endif
                    item = item->nextItem;
                }
                firstErasableItem = NULL;
                lastErasableItem = NULL;//
                
            } while(d != NULL && ready == 0);
            
            closedir(fdDir);
            
            /*item = firstErasableItem;
             for (i=0;i<elementosAlocatados;i++){
             delItem = item->nextItem;
             free(item);
             item = delItem;
             }
             erasableItemCount = 0;
             firstErasableItem = NULL;
             lastErasableItem = NULL;*///170609
            TRACE(DEBUG_CRITICAL, "Terminando de limpiar los ficheros no programados, ready: %d\n", ready);
            return ready;
            
        }
        
        
        int clearLogFiles()
        {
            int ready = 0;
            char cmd[128];
           /* char *argv[] = {"/bin/sh", "-c", cmd, NULL};
            
            snprintf(cmd, 128, "rm -f %s*", logDir);
            runCmd(argv)*/
			snprintf(cmd, 128, "rm -f %s*", logDir);
			yos_systemcall_runSystemCMD(cmd,NULL);
            
            if (getFreeHDSpace()<0)
                ready = 1;
            else if (getFreeHDSpace()>=obj)
                ready = 1;
            
            return ready;
        }
        
        
        void clearProgFiles()
        {
            
            DIR *fdDir;
            struct dirent *d;
            char  fileName[128];
            struct stat st;
            struct tm pdh; 
            ErasableItem *item; //*delItem;
            int i, ready = 0, elementosAlocatados = 0;
            int firsttime = 1;

            
            TRACE(DEBUG_CRITICAL, "Limpiando los ficheros programados\n");
            //MB Abril 2010
            if(debugOn)
            {
                strcpy(msgDebug,"Limpiando los ficheros programados");
                sendDebug(NULL, config[4],msgDebug);
            }
            
            firstErasableItem = NULL;
            lastErasableItem = NULL;
            erasableItemCount = 0;
            //MB Enero 2010
            fdDir = opendir(musicDir);
            
            if(fdDir == NULL){
                TRACE(DEBUG_CRITICAL, "Error1\n");
                
            }
            else
            {
                TRACE(DEBUG_CRITICAL, "Antes de entrar en el directorio %s\n", musicDir);
                
                do{
                    int limit = 100, insert = 1;
                    erasableItemCount = 0;
                    item = firstErasableItem;
                    while( (d = readdir(fdDir)) != NULL && limit){
                        snprintf(fileName, 128, "%s%s", musicDir, d->d_name);
                        TRACE(DEBUG_CRITICAL, "Archivo %s\n", fileName);
                       

                        if(insert)
                        {
                            if (stat(fileName, &st)==0){
                                localtime_r(&(st.st_mtime), &pdh);       
                                if(firsttime){ 
                                    elementosAlocatados++;
                                    if(limit != 100) item = item->nextItem;//17/06/09
                                    item = malloc(sizeof(ErasableItem));
                                }
                                
                                item->insertDate.day = pdh.tm_mday;      
								item->insertDate.month = pdh.tm_mon+1;   
								item->insertDate.year = pdh.tm_year+1900;
								item->insertDate.hour =  pdh.tm_hour;   
								item->insertDate.minute = pdh.tm_min;   
								item->insertDate.second = pdh.tm_sec;  
                                //strncpy(item->fileName, d->d_name, 25);
                                strncpy(item->fileName, d->d_name, 18); //MB septiembre 2010 para liberar memoria
                                item->programmed = 0;
                                
                                
                                insertErasableItem(item);
                                
                                limit--;
                            }
                        }
                    }
                    
                    TRACE(DEBUG_CRITICAL, "Fin lectura archivos!!!!!!!!\n");
                    
                    checkProgrammedItems();
                    
                    
                    item = firstErasableItem;
                    
                    TRACE(DEBUG_CRITICAL, "erasableItemCount!!!!!!!! %d\n",erasableItemCount);
                    for (i=0;i<erasableItemCount;i++){
                        if (item->programmed == 1){
                            snprintf(fileName, 128, "%s%s", musicDir, item->fileName);
                            if (stat(fileName, &st)==0){
                                if (!purgeCun){ //MB febrero 2010
                                    
                                    if (getFreeHDSpace()<0)
                                    {
                                        writeLogConexion("He llegado al objetivo de limpieza en prog tamaño disc mal!!!!!!", 1);
                                        sendFinPurgado(NULL, config[4]);
                                        ready = 1;
										listaLimit = 0;//5.99T
                                        sync();
                                        if (!percentLimit)
                                        {
                                            TRACE(DEBUG_CRITICAL, "percentLimit 0 reinicio.\n");
                                            system("reboot");
                                        }
                                        else
                                            break;
                                    }
                                    else if (getFreeHDSpace()>=obj){
                                        
                                        TRACE(DEBUG_CRITICAL, "He llegado al objetivo!!!!!!");
                                        writeLogConexion("He llegado al objetivo de limpieza en prog!!!!!!", 1);
                                        //MB Abril 2010
                                        if(debugOn)
                                        {
                                            strcpy(msgDebug,"He llegado al objetivo de limpieza en programados");
                                            sendDebug(NULL, config[4], msgDebug);
                                        }
                                        sendFinPurgado(NULL, config[4]);//MB Enero 2010
                                        ready = 1;
										listaLimit = 0;//5.99T
                                        sync();
                                        if (!percentLimit)//MB Mayo 2010
                                        {
                                            TRACE(DEBUG_CRITICAL, "percentLimit 0 reinicio.\n");
                                            system("reboot");
                                        }
                                        else
                                            break;
                                    }
                                }
                                TRACE(DEBUG_CRITICAL, "Eliminando %s\n", fileName);
                                remove(fileName);
                            }
                        }
#ifdef YUXING
                        TRACE(DEBUG_CRITICAL, "!!!!!!!!!!!!!!!!!!!!!!!!!!!Liberando fichero, numero: %d\n", i);
                        free(item);
                        TRACE(DEBUG_CRITICAL, "!!!!!!!!!!!!!!!!!!!!!!!!!!!Fichero liberado, numero: %d\n", i);
#endif
                        item = item->nextItem;
                    }
                    firstErasableItem = NULL;
                    lastErasableItem = NULL;//
                    
                } while(d != NULL && ready == 0);
                
                closedir(fdDir);
            }
            
            TRACE(DEBUG_CRITICAL, "Terminando de limpiar los ficheros  programados, ready: %d\n", ready);
            
            
        }
        
        void cleanHardDisk()
        {
            sendIniPurgado(NULL, config[4]);//MB Enero 2010
            if (!clearNoProgFiles(1))
            {
                if (!clearNoProgFiles(0))
                {
                    if (!clearLogFiles())
                    {
                        clearProgFiles();
                    }
                }
            }
        }
        
        void garbageCollector()
        {
            FILE *fp;

#ifndef HYBROAD
#ifdef YUXING
            FILE *garbageFile;//By MB Abril 2011
#endif
#endif
            char lineBuffer[128], *ptr, tmpBuff[128];
            int lineCounter, currentHdd, i, tmp, contSize = 0; //garbageFileOpen = 0;//By MB 17/06/09
            
			struct tm pdh; 
	time_t intps;
			            
            
            for(;;)
            {
                //By MB 17/06/09
                sleep(180);
                
                TRACE(DEBUG_CRITICAL, "Inicio del bucle de iteración del Garbage Collector\n");
                writeLogHilo(DEBUG_CRITICAL, "Inicio del bucle de iteración del Garbage Collector\n");
                intps=time(NULL); 
				localtime_r(&intps, &pdh);
		
				
				            
#ifndef HYBROAD                 //MB Abril 2011
#ifdef YUXING
                fp=fopen("/root/cnf/clean","r");
                if (pdh.tm_hour == GCSTART)
                {
                    if(fp!=NULL)
                    {
                        fclose(fp);
                        
                        if ((fp = fopen("/root/cnf/scan", "w+")) != NULL) 
                        {
                            fprintf(fp, "%d\n",1);
                            fflush(fp);
                            fsync(fileno(fp));
                            fclose(fp);
                            system("rm /root/cnf/clean");
                        }
                        writeLogConexion("4 am existe clean borramos, creamos scan y reiniciamos", 1);
                        system("reboot");
                    }
                }
#endif
#endif
                pthread_mutex_lock(&purgeLock);
                if ((pdh.tm_hour == GCSTART)||purge||(getFreeHDSpace()<=6291456))
                {
                    //hdd = 85;
                    //obj = 80;
                    //Junio 2010 MB
                    /*hdd = 6291456;
                     obj = 8388608;*/
                    
                    //MB octubre 2010
                    hdd = 8388608;
                    obj = 10485760;
                    
                    pthread_mutex_unlock(&purgeLock);
                    
                    if ((fp = fopen(OCUFILE, "r"))!=NULL)
                    {
                        readLine(fp, lineBuffer, &lineCounter, NULL);
                        ptr = strstr(lineBuffer, "HDD=");
                        if ((ptr!=NULL)&&(strlen(lineBuffer)>9))
                        {
                            ptr+=8;
                            for(i=0;i<strlen(lineBuffer);i++) tmpBuff[i] = *(++ptr);
                            tmpBuff[i] = '\0';
                            tmp = atoi(tmpBuff);
                            //if ((tmp>50)&&(tmp<100)) hdd = tmp;
                            //if ((tmp>6291456)&&(tmp<8388608)) hdd = tmp;MB octubre 2010
                            if ((tmp>8388608)&&(tmp<10485760)) hdd = tmp;
                        }
                        readLine(fp, lineBuffer, &lineCounter, NULL);
                        ptr = strstr(lineBuffer, "OBJ=");
                        if ((ptr!=NULL)&&(strlen(lineBuffer)>9))
                        {
                            ptr+=8;
                            for(i=0;i<strlen(lineBuffer);i++) tmpBuff[i] = *(++ptr);
                            tmpBuff[i] = '\0';
                            tmp = atoi(tmpBuff);
                            //if ((tmp>50)&&(tmp<100))
                            if ((tmp>8388608)&&(tmp<10485760))
                            {
                                obj = tmp;
                                if (obj>=hdd)
                                {
                                    //hdd = 85;
                                    //obj = 80;
                                    hdd = 8388608;
                                    obj = 10485760;
                                }
                            }
                        }
                        fclose(fp);
                    }
                    
                    TRACE(DEBUG_CRITICAL, "hdd = %i\n obj = %i\n", hdd, obj);
                    
                    currentHdd = getFreeHDSpace();
                    
                    //MB Octubre2010
                    if (currentHdd <=6291456)
                    {
                        percentLimit = 1;
                        TRACE(DEBUG_CRITICAL, "percentLimit 1.\n");
                    }
                    else if (pdh.tm_hour == GCSTART)
                    {
                        percentLimit = 0;
                        TRACE(DEBUG_CRITICAL, "percentLimit 0.\n");
                    }
                    
                    TRACE(DEBUG_CRITICAL, "currentHdd = %i\n",currentHdd);
                    
                    if (currentHdd <= hdd || purge)//MB Mayo 2010
                    {
                        
                        if (purge)//MB Enero 2010
                        {
                            TRACE(DEBUG_CRITICAL, "Se ha lanzado el proceso de purgado remoto.\n");
                            purge = 0;/// Una vez se ha ejecutado el comando de purgar remoto, se resetea esta variable
                            //MB Abril 2010
                            if(debugOn)
                            {
                                strcpy(msgDebug,"Se ha lanzado el proceso de purgado remoto");
                                sendDebug(NULL, config[4],msgDebug);
                            }
                        }
                        //Añadimos fichero para saber que existe borrado
                        
                        //if ((GarbageFile = fopen(GARBAGEFILE, "w+")) != NULL) 
                        //	{
                        //		fprintf(GarbageFile, "%d\n",1);
                        //		fflush(GarbageFile);
                        //		fsync(fileno(GarbageFile));
                        //		fclose(GarbageFile);
                        //		TRACE(DEBUG_CRITICAL,"Creado Fichero de borrado!!!!!!!");
                        //	}//
                        
                        
                        //MB Septiembre 2010
                        if (currentHdd >= 0)
                        {
                            writeLogHilo(DEBUG_CRITICAL,"Garbage antes de limpiar el disco duro\n");
                            TRACE(DEBUG_CRITICAL,"Garbage antes de limpiar el disco duro\n");
                            
                            cleanHardDisk();
                            
#ifndef HYBROAD                             //MB Abril 2011
#ifdef YUXING
                            
                            if ((garbageFile = fopen("/root/cnf/clean", "w+")) != NULL) 
                            {
                                fprintf(garbageFile, "%d\n",1);
                                fflush(garbageFile);
                                fsync(fileno(garbageFile));
                                fclose(garbageFile);
                                TRACE(DEBUG_CRITICAL,"Creado Fichero de borrado!!!!!!!");
                            }
#endif
#endif
                            
                            writeLogHilo(DEBUG_CRITICAL,"Garbage despues de limpiar el disco duro y antes de finalizar el programa\n");
                            TRACE(DEBUG_CRITICAL,"Garbage despues de limpiar el disco duro y antes de finalizar el programa\n");
                            
                            sync();
                            
                            clearExit();
                        }
#ifdef YUXING
                        else
                        {
                            //sendHddSize(NULL, config[4]);
							//5.99X Mostrar en pantalla Plat
							contSize++;
							sendError(config[4], "HHD SIZE INCORRECTO", "REINICIAR PARA REPARAR");
							showMessage(-1,0,"ERR-441:HDD", "Restart box to repair", 5, 6);
							if (contSize == 10)
								system("reboot");
                        }
                        
#endif
                        
                    }
                    
                }
                pthread_mutex_unlock(&purgeLock);
                
                sleep(900);
            }
        }
        
        /***************************************************/
        /* Funcion para eliminar los ficheros incompletos  */
        /* al limpiar configuracion (cec 05/05/2005)	   */
        /***************************************************/
        void cleanUncompleteFiles()
        {
            char uncFile[100];
            FILE *fp;
            
            rename(UNCOMPFILETMP, UNCOMPFILE);
            
            if ((fp = fopen(UNCOMPFILE, "r")) != NULL)
            {
                while (fscanf(fp, "%s\n", uncFile) != EOF) {
                    snprintf(tmpStrA, 128, "%s%s", musicDir, uncFile);
                    TRACE(DEBUG_CRITICAL, "Eliminando %s\n", tmpStrA);
                    remove(tmpStrA);
                }
                fflush(fp);
                fsync(fileno(fp));
                fclose(fp);
            }
        }
        
        /****************************************************************/
        /*				 Funciones Menu Configuraci¢n				 */
        /****************************************************************/
        
        void cleanBox()
        {
            //char cmd[128];
            //char *argv[] = {"/bin/sh", "-c", cmd, NULL};
            struct stat st;
            struct dirent *d;
            DIR *dir;
            char buf[256];
			int i = 0;
			char fileList[17];
			char fileListsec[20];//5.98
			char fileIndex[24];
			char fileIndexsec[27];
            
            //cleanUncompleteFiles();
            //MB borramos directamente incompletos ya que se dan casos que el fichero esta corrupto
            
			sprintf(buf,"%s*.MP3.NEW",musicDir);
            printf("%s \n", buf);
            remove(buf);

			for(i=0;i<channelCount;i++)
			{
				snprintf(fileList, 17, "%s%s", CHNPLAYLISTFILE, channelList[i]);
				//TRACE(DEBUG_CRITICAL,"archivo a borrarrr%s\n", fileList);
				remove(fileList);
				snprintf(fileIndex, 24, "%s%s", INDEXLIST, channelList[i]);
				//TRACE(DEBUG_CRITICAL,"archivo a borrarrrr %s\n", fileIndex);
				remove(fileIndex);
				snprintf(fileList, 20, "%s%ssec", CHNPLAYLISTFILE, channelList[i]);
				//TRACE(DEBUG_CRITICAL,"archivo a borrarrr%s\n", fileList);
				remove(fileList);
				snprintf(fileIndex, 27, "%s%ssec", INDEXLIST, channelList[i]);
				//TRACE(DEBUG_CRITICAL,"archivo a borrarrrr %s\n", fileIndex);
				remove(fileIndex);
				usleep(100);
			}
			//5.99O
			deleteCorMenu();

			
            /*snprintf(cmd, 128, "rm -f %s*", pubDir);
            TRACE(DEBUG_CRITICAL, "Eliminando %s\n", cmd);
            runCmd(argv);*/
		
            /*snprintf(cmd, 128, "rm -f %s*", logDir);
            TRACE(DEBUG_CRITICAL, "Eliminando %s\n", cmd);
            runCmd(argv);*/
			
           /* snprintf(cmd, 128, "rm -f %s*.MP3.NEW", musicDir);
            TRACE(DEBUG_CRITICAL, "Eliminando %s\n", cmd);
            runCmd(argv);
            */
			

            if (stat(BOOTFILE, &st) == 0) {
                remove(CONFIG_FILE);
                remove(SERVERS_FILE);
				remove(SERVERS_FILE2);
				remove(SERVERS_FILE3);
				remove(SERVERS_FILE4);
                remove(USER_DEF_FILE);
                remove(RTB_CONFIG);
                remove(MODEFTP);//MB Noviembre 2011
            }
            remove(LASTCHNFILE);
			remove(LASTNUMCHNFILECAN);//5.99H
            remove(FREESPACEFILE);
            remove(OCUFILE);
            remove(MP3FILELIST);
            remove(BLOCKFILE);
            remove(BOOTFILE);
            remove(CONNFILE);
            remove(STBYFILE);
            remove(VOLFILE);
            remove(PUBFILE);
            remove(CFGFILE);
			remove(CFGFILETMP);//Marzo 2013 borra el temporal
            remove(LANG_CONF);
            remove(CONNSTART_FILE);//Borrado fichero de hora antigua BY MB Abril 2009
            remove(CANFILE);//MB septiembre 2009 borrado de My.can
            remove(DOWNLOADEDCMP3);//MB febrero 2010 
            remove(DOWNLOADEDAMP3);//MB febrero 2010
            remove(LASTNUMCHNFILE);//MB Noviembre 2011
            remove(ULTEMISION);//MB Noviembre 2011
            remove(MODEFTP1);
			remove(WIFI_CONFIG);
			remove(MOBILE_CONFIG);
			remove(CONNENDFILE);
			remove(DOWNLOADEDCMP3COUNT); 
            remove(DOWNLOADEDAMP3COUNT);
			remove(IFCONFIG_FILE);
			remove(AUTO_CNF_FILE);
			
#if YUXING
            remove(SIZEMP3);
            remove(SIZEMP3F);
            remove(MD5_FILE);
            remove(MD5_FILE2);
            remove(MD5_FILE3);
            remove(NETTEST_FILE);
            remove(NETTEST_FILE2);
#endif
            remove(IP_FILE);
			remove(REG_XML);
			remove(REG_XMLERR);
			
            
            dir = opendir(ordDir);
            while( (d = readdir(dir)) != NULL)
            {
                sprintf(buf,"%s%s",ordDir,d->d_name);
                printf("%s \n", buf);
                remove(buf);
            }
            
            //MB Marzo 2010 para borrado de carpeta cunias
            dir = opendir(pubDir);
            while( (d = readdir(dir)) != NULL)
            {
                sprintf(buf,"%s%s",pubDir,d->d_name);
                printf("%s \n", buf);
                remove(buf);
            }

			dir = opendir(logDir);
            while( (d = readdir(dir)) != NULL)
            {
                sprintf(buf,"%s%s",logDir,d->d_name);
                printf("%s \n", buf);
                remove(buf);
            }
            
            //if(connectedBox == 2){
            remove(PPP_BOX);
            remove(PPP_PAP);
            remove(PPP_CHAP);
            remove(PPP_RESOLV);
            remove(PPP_CONFIG);
            remove("/etc/ppp/pap-secrets");
            remove("/etc/ppp/chap-secrets");
            //}
            remove("/etc/resolv.conf");
            remove(BLOCKCHN);
            remove(UNCOMPFILE);
            remove(UNCOMPFILETMP);
            
            sync();
            
            //5.99MshowMessage(-1, 0, MSG_REINICIO, " ", 5, 6);
            sleep(1);
            
            clearExit();
        }


int copyFile(char *file1, char *file2)
 {
     int c, ret = 1;
     FILE *f1, *f2;
     char buf[1024];
 
    if ((f1=fopen(file1, "r"))!=NULL)
     {
         if ((f2=fopen(file2, "w"))!=NULL)
         {
			 usleep(1);
             while (!feof(f1))
             {
                 c = fread(buf,1,sizeof(buf),f1);
                 //usleep(1000);
                 fwrite(buf,1,c,f2);
             }
			 usleep(1);
             fclose(f2);
             ret = 0;
         }
         fclose(f1);
     }
     TRACE(DEBUG_CRITICAL, "copiando arcivo ret vale??? %d\n", ret);
     return ret;
 } 
        
        
        void downloadLocalFiles(char *usbDir, int MP3Dir)//MB Junio09
        {
            FILE *fp;
            struct stat st;
            char *result, *tmpBuff, lineBuffer[128], usbFilePath[128], localFilePath[128], *name;
            struct Lista *ficherosLocal;
            struct Lista *ficherosUSB;
            struct dirent *d;
            DIR *fdDir;
            DIR *fdUSBDir;
            
            int i, tabCount, lineCounter;
            struct tm pdh;
            Date localDate, usbDate;
            TRACE(DEBUG_CRITICAL, "El directorio que monta es %s\n", usbDir);
            TRACE(DEBUG_CRITICAL, "Leyendo el directorio de musica\n");
            ficherosLocal = generaLista();
            ficherosUSB = generaLista();
            
            /*Leemos todos los ficheros del directorio de musica y los metemos en ficherosLocal*/
            /*	fdDir = opendir(musicDir);
             if(fdDir == NULL){
             TRACE(DEBUG_CRITICAL, "Error1\n");
             return;
             }
             //ficherosLocal = generaLista(ficherosLocal);
             while( (d = readdir(fdDir)) != NULL)
             inserta(ficherosLocal, d->d_name);	
             TRACE(DEBUG_CRITICAL, "Directorio de musica leido, ficheros: %d\n", ficherosLocal->size);
             closedir(fdDir);
             */
            
            TRACE(DEBUG_CRITICAL, "Leyendo el directorio de USB\n");
            /*Leemos todos los ficheros del directorio USB y los metemos en FicherosUSB*/	
            TRACE(DEBUG_CRITICAL, "El directorio que monta es %s\n", usbDir);
            fdUSBDir = opendir(usbDir);
            
            if(fdUSBDir == NULL){
                TRACE(DEBUG_CRITICAL, "Error2\n");
                return;
            }
            //ficherosUSB = generaLista(ficherosUSB);
            
            //si no existe el directorio multiidioma lo creo
            if(opendir(PATH_LANGS) == NULL)
                mkdir(PATH_LANGS, S_IRUSR | S_IWUSR | S_IRGRP | S_IROTH);
            while( (d = readdir(fdUSBDir)) != NULL){
                if((strncmp(d->d_name, "mensajesHY.", 11) == 0) && (strlen(d->d_name) <= 14)){
                    //copio los ficheros multiidiomas en el disco
                    snprintf(usbFilePath, 128, "%s%s", usbDir, d->d_name);
					toUpperString(d->d_name);
                    snprintf(localFilePath, 128, "%s/%s", PATH_LANGS, d->d_name);
                    TRACE(DEBUG_CRITICAL, "Copiando %s\n", localFilePath);
                    copyFile(usbFilePath, localFilePath);
                }
                else if((strncmp(d->d_name, "MENSAJESHY.", 11) == 0) && (strlen(d->d_name) <= 14)){
                    //copio los ficheros multiidiomas en el disco
                    snprintf(usbFilePath, 128, "%s%s", usbDir, d->d_name);
					toUpperString(d->d_name);
                    snprintf(localFilePath, 128, "%s/%s", PATH_LANGS, d->d_name);
                    TRACE(DEBUG_CRITICAL, "Copiando %s\n", localFilePath);
                    copyFile(usbFilePath, localFilePath);
                }

                inserta(ficherosUSB, d->d_name);
				
            }
            closedir(fdUSBDir);
            TRACE(DEBUG_CRITICAL, "Directorio de USB leido, ficheros: %d\n", ficherosUSB->size);
            
            for(i = 0; i < ficherosUSB->size; i++)
                TRACE(DEBUG_CRITICAL, "Fichero: %s\n", ficherosUSB->l[i]);
            
            if(MP3Dir)//MB Junio 09 para diferenciar entre publicidad y canciones.
            {
                /*Leemos todos los ficheros del directorio de musica y los metemos en ficherosLocal*/
                fdDir = opendir(musicDir);
                if(fdDir == NULL){
                    TRACE(DEBUG_CRITICAL, "Error1\n");
                    return;
                }
                //ficherosLocal = generaLista(ficherosLocal);
                while( (d = readdir(fdDir)) != NULL)
                    inserta(ficherosLocal, d->d_name);	
                TRACE(DEBUG_CRITICAL, "Directorio de musica leido, ficheros: %d\n", ficherosLocal->size);
                closedir(fdDir);//
				

				//5.98
				 for(i = 0; i < ficherosUSB->size; i++)
				 {
					TRACE(DEBUG_CRITICAL, "Fichero1: %s\n", ficherosUSB->l[i]);
					 //5.98
					
					if (strstr(ficherosUSB->l[i], ".MP3")!=NULL)
					{
					 
					if((strncmp(ficherosUSB->l[i], "H", 1) == 0) && (strlen(ficherosUSB->l[i]) <= 17))
					{
						TRACE(DEBUG_CRITICAL, "Fichero MP3 insertado \n");
						
					
				     snprintf(usbFilePath, 128, "%s%s", usbDir,ficherosUSB->l[i]);
                     snprintf(localFilePath, 128, "%s%s", musicDir, ficherosUSB->l[i]);
					if (stat(usbFilePath, &st)!=-1 && st.st_size <= 31457280)
					{       
                            /* Uso la nueva funci¢n para comprobar si la canci¢n del COR se encuentra en el HD */
                            if (!pertenece(ficherosLocal, ficherosUSB->l[i])) {
                                if (pertenece(ficherosUSB, ficherosUSB->l[i])){
                                    pthread_mutex_lock(&memLock);
									TRACE(DEBUG_CRITICAL, "COPIANDO Fichero: %s\n", ficherosUSB->l[i]);
                                    copyFile(usbFilePath, localFilePath);
                                    pthread_mutex_unlock(&memLock);
                                }
                            }
                            else /*El fichero esta en el disco duro, comprobamos si el del usb es mas nuevo*/
                                if(pertenece(ficherosUSB, ficherosUSB->l[i])){ 
                                    if(stat(localFilePath, &st) == 0){
                                        localtime_r(&(st.st_mtime), &pdh);
										 localDate.day = pdh.tm_mday; 
										 localDate.month = pdh.tm_mon+1;
										 localDate.year = pdh.tm_year+1900;
										 localDate.hour =  pdh.tm_hour;
										 localDate.minute = pdh.tm_min;
										 localDate.second = pdh.tm_sec;	
                                    }
                                    else
                                        localDate.hour = -1;
                                    
                                    if (stat(usbFilePath, &st)==0){
                                       localtime_r(&(st.st_mtime), &pdh);
										 usbDate.day = pdh.tm_mday; 
										 usbDate.month = pdh.tm_mon+1;
										 usbDate.year = pdh.tm_year+1900;
										 usbDate.hour =  pdh.tm_hour;
										 usbDate.minute = pdh.tm_min;
										 usbDate.second = pdh.tm_sec;
                                    }
                                    else
                                        usbDate.hour = -1;
                                    
                                    if((usbDate.hour != -1) && (localDate.hour != -1)){
                                        if (checkDates(&usbDate, &localDate)<0) {
                                            pthread_mutex_lock(&memLock);
											TRACE(DEBUG_CRITICAL, "COPIANDO Fichero: %s\n", ficherosUSB->l[i]);
                                            copyFile(usbFilePath, localFilePath);
                                            pthread_mutex_unlock(&memLock);
                                        }
                                        else 
                                            if (checkDates(&usbDate, &localDate)==0)
                                                if (checkTime(&usbDate, &localDate)<0){
                                                    pthread_mutex_lock(&memLock);
													TRACE(DEBUG_CRITICAL, "COPIANDO Fichero: %s\n", ficherosUSB->l[i]);
                                                    copyFile(usbFilePath, localFilePath);
                                                    pthread_mutex_unlock(&memLock);
                                                }
                                    }
                                    
                                }
				 }
					}
					}
				 }
                
    //            if((fp = fopen(CHNFILE, "r")) != NULL)
				//{	 
    //                while(readLine(fp, lineBuffer, &lineCounter, NULL)>0)
    //                { 
    //                    //TRACE(DEBUG_CRITICAL, "En el bucle\n"); 
    //                    tabCount = 0;
    //                    for (i=0; i<strlen(lineBuffer); i++)
    //                    {
    //                        if (lineBuffer[i]=='\t')
    //                            tabCount++;
    //                    }
    //                    
    //                    if (tabCount==5 || tabCount==3)
				//		{
    //                        result = strtok_rr(lineBuffer, '\t', &tmpBuff);
    //                        result = strtok_rr(NULL, '\t', &tmpBuff);
    //                        TRACE(DEBUG_CRITICAL, "El fichero a buscar es: %s\n", result);
    //                        
    //                        snprintf(usbFilePath, 128, "%s%s", usbDir, getElementIgnoringCase(ficherosUSB, result));
    //                        snprintf(localFilePath, 128, "%s%s", musicDir, result);
    //                        
    //                        /* Uso la nueva funci¢n para comprobar si la canci¢n del COR se encuentra en el HD */
    //                        if (!pertenece(ficherosLocal, result)) {
    //                            if (pertenece(ficherosUSB, result)){
    //                                pthread_mutex_lock(&memLock);
    //                                copyFile(usbFilePath, localFilePath);
    //                                pthread_mutex_unlock(&memLock);
    //                            }
    //                        }
    //                        else /*El fichero esta en el disco duro, comprobamos si el del usb es mas nuevo*/
    //                            if(pertenece(ficherosUSB, result)){ 
    //                                if(stat(localFilePath, &st) == 0){
    //                                    localtime_r(&(st.st_mtime), &pdh);
				//						 localDate.day = pdh.tm_mday; 
				//						 localDate.month = pdh.tm_mon+1;
				//						 localDate.year = pdh.tm_year+1900;
				//						 localDate.hour =  pdh.tm_hour;
				//						 localDate.minute = pdh.tm_min;
				//						 localDate.second = pdh.tm_sec;	
    //                                }
    //                                else
    //                                    localDate.hour = -1;
    //                                
    //                                if (stat(usbFilePath, &st)==0){
    //                                   localtime_r(&(st.st_mtime), &pdh);
				//						 usbDate.day = pdh.tm_mday; 
				//						 usbDate.month = pdh.tm_mon+1;
				//						 usbDate.year = pdh.tm_year+1900;
				//						 usbDate.hour =  pdh.tm_hour;
				//						 usbDate.minute = pdh.tm_min;
				//						 usbDate.second = pdh.tm_sec;
    //                                }
    //                                else
    //                                    usbDate.hour = -1;
    //                                
    //                                if((usbDate.hour != -1) && (localDate.hour != -1)){
    //                                    if (checkDates(&usbDate, &localDate)<0) {
    //                                        pthread_mutex_lock(&memLock);
    //                                        copyFile(usbFilePath, localFilePath);
    //                                        pthread_mutex_unlock(&memLock);
    //                                    }
    //                                    else 
    //                                        if (checkDates(&usbDate, &localDate)==0)
    //                                            if (checkTime(&usbDate, &localDate)<0){
    //                                                pthread_mutex_lock(&memLock);
    //                                                copyFile(usbFilePath, localFilePath);
    //                                                pthread_mutex_unlock(&memLock);
    //                                            }
    //                                }
    //                                
    //                            }
    //                    }
    //                }
    //                
    //                fclose(fp);
    //            }
            }
            else if(!MP3Dir)//MB Junio 09 para publicidad
            {
                /*Leemos todos los ficheros del directorio de publicidad y los metemos en ficherosLocal*/
                fdDir = opendir(pubDir);
                if(fdDir == NULL){
                    TRACE(DEBUG_CRITICAL, "Error1\n");
                    return;
                }
                
                while( (d = readdir(fdDir)) != NULL)
                    inserta(ficherosLocal, d->d_name);	
                TRACE(DEBUG_CRITICAL, "Directorio de musica leido, ficheros: %d\n", ficherosLocal->size);
                closedir(fdDir);
                
                
                
                if((fp = fopen(PUBFILE, "r")) != NULL)
                {	 
                    while(readLine(fp, lineBuffer, &lineCounter, NULL)>0)
                    { 
                        //TRACE(DEBUG_CRITICAL, "En el bucle\n"); 
                        tabCount = 0;
                        for (i=0; i<strlen(lineBuffer); i++)
                        {
                            if (lineBuffer[i]=='\t')
                                tabCount++;
                        }
                        
                        if (tabCount==8)
                        {
                            result = strtok_rr(lineBuffer, '\t', &tmpBuff);
                            result = strtok_rr(NULL, '\t', &tmpBuff);
                            result = strtok_rr(NULL, '\t', &tmpBuff);
                            TRACE(DEBUG_CRITICAL, "El fichero a buscar es: %s\n", result);
                            
                            snprintf(usbFilePath, 128, "%s%s", usbDir, getElementIgnoringCase(ficherosUSB, result));
                            snprintf(localFilePath, 128, "%s%s", pubDir, result);
                            
                            /* Uso la nueva funci¢n para comprobar si el mp3 del CUN se encuentra en el HD */
                            if (!pertenece(ficherosLocal, result)) {
                                if (pertenece(ficherosUSB, result)){
                                    pthread_mutex_lock(&memLock);
                                    copyFile(usbFilePath, localFilePath);
                                    pthread_mutex_unlock(&memLock);
                                }
                            }
                            else /*El fichero esta en el disco duro, comprobamos si el del usb es mas nuevo*/
                                if(pertenece(ficherosUSB, result)){ 
                                    if(stat(localFilePath, &st) == 0){
                                        localtime_r(&(st.st_mtime), &pdh);
										 localDate.day = pdh.tm_mday; 
										 localDate.month = pdh.tm_mon+1;
										 localDate.year = pdh.tm_year+1900;
										 localDate.hour =  pdh.tm_hour;
										 localDate.minute = pdh.tm_min;
										 localDate.second = pdh.tm_sec;	
                                    }
                                    else
                                        localDate.hour = -1;
                                    
                                    if (stat(usbFilePath, &st)==0){
                                        localtime_r(&(st.st_mtime), &pdh);
										 usbDate.day = pdh.tm_mday; 
										 usbDate.month = pdh.tm_mon+1;
										 usbDate.year = pdh.tm_year+1900;
										 usbDate.hour =  pdh.tm_hour;
										 usbDate.minute = pdh.tm_min;
										 usbDate.second = pdh.tm_sec;
                                    }
                                    else
                                        usbDate.hour = -1;
                                    
                                    if((usbDate.hour != -1) && (localDate.hour != -1)){
                                        if (checkDates(&usbDate, &localDate)<0) {
                                            pthread_mutex_lock(&memLock);
                                            copyFile(usbFilePath, localFilePath);
                                            pthread_mutex_unlock(&memLock);
                                        }
                                        else 
                                            if (checkDates(&usbDate, &localDate)==0)
                                                if (checkTime(&usbDate, &localDate)<0){
                                                    pthread_mutex_lock(&memLock);
                                                    copyFile(usbFilePath, localFilePath);
                                                    pthread_mutex_unlock(&memLock);
                                                }
                                    }
                                    
                                }
                        }
                    }
                    
                    fclose(fp);
                }
                
            }
            /*Liberamos recursos alocatados por las listas*/
            eliminaLista(ficherosLocal);
            eliminaLista(ficherosUSB);
        }
        
        void uploadLog(char *usbDir)
        {
            int i;
            struct stat st;
            char logName[128], logUSBName[128];
            
            pthread_mutex_lock(&logFileAccessLock); 
            for(i=0;i<LOGFILES;i++)
            {
                snprintf(logName, 128, "%s.%d", LOGFILE, i);
                
                pthread_mutex_lock(&iniFileAccessLock);
                snprintf(logUSBName, 128, "%s%s.log.%d", usbDir, config[4], i);
                pthread_mutex_unlock(&iniFileAccessLock);
                
                if (stat(logName, &st)==0)
                {
                    //copyFile(logName, logUSBName);
                    //MB febrero 2010
                    if (copyFile(logName, logUSBName) == 0)
                        remove(logName);
                }
            }
            
            currentLogFile = 0;
            snprintf(logFileName, 128, "%s.%d", LOGFILE, currentLogFile);
            
            //By MB Julio 2009 actualizacion local de logs de conexión
            snprintf(logName, 128, "%s", UDPLOG);
            pthread_mutex_lock(&iniFileAccessLock);
            snprintf(logUSBName, 128, "%s%s.log.udp", usbDir, config[4]);
            pthread_mutex_unlock(&iniFileAccessLock);
            
            if (stat(logName, &st)==0)
            {
                //copyFile(logName, logUSBName);
                //MB Febrero 2010
                if(copyFile(logName, logUSBName))
                    remove(logName);
            }
            
            initLogConexion();
            pthread_mutex_unlock(&logFileAccessLock);
        }
        
        int localUpdate()
		{
            char localCorFile[64];
            char localHiloFile[64];
            char localIniFile[64];//By MB Junio 09
            char localCunFile[64];//By MB Junio 09
            char localCanFile[64];//By MB Septiembre 09
            char localFtpFile[64];//By MB Febrero 2012
            char *puntoMontaje;
            int ret = 0, isCor = 1, isHilo = 0, isIni = 1, isCun = 1, isCan = 1, isFtp = 1;//By MB nuevas variables ini y cun Junio 09, febrero 2012 actualizacion ftpservers
            struct stat st;//MB Enero2010
            FILE *fp;
            char ftpIP[64]="", udpIP[64]="";
            
            puntoMontaje = damePuntoMontaje(); /*by JCC*/
            TRACE(DEBUG_CRITICAL, "Entrando\n");
            if (puntoMontaje != NULL)
            {
                //newCor = 1;//MB Septiembre 2009
                snprintf(localCorFile, 64, "%sMy.cor", puntoMontaje);
                if (checkFile(localCorFile)==0)
                {
                    snprintf(localCorFile, 64, "%smy.cor", puntoMontaje);
                    if (checkFile(localCorFile)==0)
                    {
                        TRACE(DEBUG_CRITICAL, "El COR esta presente\n");
                        isCor = 0;
                        //newCor = 0;//MB Septiembre 2009
                        //ret = 2;
                    }
                }
                
                //By MB Junio 09 para ini y cun
                snprintf(localIniFile, 64, "%sMy.ini", puntoMontaje);
                if (checkFile(localIniFile)==0)
                {
                    snprintf(localIniFile, 64, "%smy.ini", puntoMontaje);
                    if (checkFile(localIniFile)==0)
                    {
                        TRACE(DEBUG_CRITICAL, "El INI esta presente\n");
                        isIni = 0;
                    }
                }
                
                
                snprintf(localCunFile, 64, "%sMy.cun", puntoMontaje);
                if (checkFile(localCunFile)==0)
                {
                    snprintf(localCunFile, 64, "%smy.cun", puntoMontaje);
                    if (checkFile(localCunFile)==0)
                    {
                        TRACE(DEBUG_CRITICAL, "El CUN esta presente\n");
                        isCun = 0;
                    }
                }
                
                //MB Septiembre 2009
                snprintf(localCanFile, 64, "%sMy.can", puntoMontaje);
                if (checkFile(localCanFile)==0)
                {
                    snprintf(localCanFile, 64, "%smy.can", puntoMontaje);
                    if (checkFile(localCanFile)==0)
                    {
                        TRACE(DEBUG_CRITICAL, "El CAN esta presente\n");
                        isCan = 0;
                    }
                }
                
                //MB Febrero 2012
                snprintf(localFtpFile, 64, "%sserversConfig", puntoMontaje);
                if (checkFile(localFtpFile)==0)
                {
                    
                    TRACE(DEBUG_CRITICAL, "El Ftp esta presente\n");
                    isFtp = 0;
                    
                }
                else
                {
                    if ((fp = fopen(ftpIP, "r")))
                    {
                        fscanf(fp, "FTP=%s\n",ftpIP);
                        if (strcmp(ftpIP,"hmservice.onthespot.com")!=0)
                        {
                            TRACE(DEBUG_CRITICAL, "dominio incorrecto\n");
                            if (!esIPCorrecta(ftpIP))
                            {
                                TRACE(DEBUG_CRITICAL, "ip incorrecta\n");
                                isFtp = 0;
                            }
                        }
                        fscanf(fp, "UDP=%s\n",udpIP);
                        if (strcmp(udpIP,"hmservice.onthespot.com")!=0) 
                        {
                            TRACE(DEBUG_CRITICAL, "dominio incorrecto udp\n");
                            if (!esIPCorrecta(udpIP))
                            {
                                TRACE(DEBUG_CRITICAL, "ip incorrecta udp\n");
                                isFtp = 0;
                            }
                        }
                        fclose(fp);
                    }
                }
                
                if(!isCor)
                { 
                    ret = 2;
                    if(!isIni)
                    {
                        ret = 5;
                        if(!isCun)
                        {
                            ret = 8;
                            if(!isCan)
                                ret = 16;
                        }
                        else if(!isCan)
                        {
                            ret = 10;
                        }
                    }
                    else if(!isCun)
                    {
                        ret = 6;
                        if(!isCan)
                            ret = 11;
                    }
                    else if(!isCan)
                    {
                        ret = 9;
                    }
                }
                else if (!isIni) 
                {
                    ret = 3;
                    if(!isCun)
                    {
                        ret = 7;
                        if(!isCan)
                            ret = 13;
                    }
                    else if(!isCan)
                    {
                        ret = 12;
                    }
                }
                else if (!isCun)
                {
                    ret = 4;
                    if(!isCan)
                    {
                        ret = 14;
                    }
                }
                else if(!isCan)
                {
                    ret = 15;
                }
                //MB
                //By MB para ftp Febrero 2012
                if ((isFtp))
                {
                    if (copyFile(localFtpFile, SERVERS_FILE1)==0) {
                        
                        TRACE(DEBUG_CRITICAL,"serversConfig actualizado por USB\n");
                    }
                    
                }
                
                if ((isCor) &&((getChannelList(localCorFile, 1))>0))
                    //	 if (isCor)
                    //	 {
                    //	 	deleteChannelList(); 			//Nuevo para actualizar listado de los .COR 23-09
                    //	 	if ((getChannelList(localCorFile,0))==0)// Nuevo para actualizar listado de los .COR 23-09
                {
					TRACE(DEBUG_CRITICAL,"COR EN USB¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡\n");
					newCor = 1;
                    pthread_mutex_lock(&chnFileAccessLock);
                    if (copyFile(localCorFile, CHNFILE)==0)
                    {
                        pthread_mutex_unlock(&chnFileAccessLock);
                        debo_procesar = 1;
                        
                        pthread_mutex_lock(&boxBlockedLock);
                        if (!boxBlocked)
                        {
                            //pthread_mutex_unlock(&boxBlockedLock);
                            //TRACE(DEBUG_CRITICAL, "Antes silenciar\n");
                            //pthread_mutex_lock(&stopMusicLock);
                            //stopMusic = 1;
                            //pthread_mutex_unlock(&stopMusicLock);
                            //
                            //pthread_mutex_lock(&endStopMusicLock);
                            //while(endStopMusic==0)   
                            //{
                            //    pthread_mutex_unlock(&endStopMusicLock);
                            //    
                            //    pthread_mutex_lock(&pauseAudioLock);
                            //    if (pauseAudioFlag)
                            //    {
                            //        pthread_mutex_unlock(&pauseAudioLock);
                            //        pauseAudio(1);
                            //    }
                            //    pthread_mutex_unlock(&pauseAudioLock);
                            //    
                            //    sleep(1);
                            //}
                            //endStopMusic = 0;
                            //pthread_mutex_unlock(&endStopMusicLock);
                            //TRACE(DEBUG_CRITICAL, "Tras silenciar\n");
                            //
                            //pthread_mutex_lock(&volumeLock);
                            //setRefVol();
                            //pthread_mutex_unlock(&volumeLock);
                            //
                            ///*TRACE(DEBUG_CRITICAL, "Start downloadLocalFiles\n");
                            //downloadLocalFiles(puntoMontaje,1);
                            //TRACE(DEBUG_CRITICAL, "downloadLocalFiles completado\n");
                            //uploadLog(puntoMontaje);
                            //TRACE(DEBUG_CRITICAL, "uploadLog completado\n");*/
                            //
                            //pthread_mutex_lock(&stopMusicLock);
                            //stopMusic = 0;
                            //pthread_mutex_unlock(&stopMusicLock);

							pthread_mutex_unlock(&boxBlockedLock);

							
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
								
	                        changeChannelFlag = 1;    
							
							pthread_mutex_unlock(&stopMusicLock);
				
							endStopMusic = 0;
							pthread_mutex_unlock(&endStopMusicLock);

							pthread_mutex_lock(&volumeLock);
							setRefVol();
							pthread_mutex_unlock(&volumeLock);


							pthread_mutex_lock(&stopMusicLock);
							stopMusic = 0;
							pthread_mutex_unlock(&stopMusicLock);
							lanzarBusqueda = 1;

                        }
                        else pthread_mutex_unlock(&boxBlockedLock);
                        
                    }
                    else pthread_mutex_unlock(&chnFileAccessLock);
                }
			/*	else{
                    pthread_mutex_lock(&boxBlockedLock);
                    if (!boxBlocked){
                        pthread_mutex_unlock(&boxBlockedLock);
                        TRACE(DEBUG_CRITICAL, "Antes silenciar\n");
                        pthread_mutex_lock(&stopMusicLock);
                        stopMusic = 1;
                        pthread_mutex_unlock(&stopMusicLock);
                        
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
                        TRACE(DEBUG_CRITICAL, "Tras silenciar\n");
                        
                        pthread_mutex_lock(&volumeLock);
                        setRefVol();
                        pthread_mutex_unlock(&volumeLock);
                        
                        TRACE(DEBUG_CRITICAL, "Start downloadLocalFiles\n");
                        downloadLocalFiles(puntoMontaje,1);
                        TRACE(DEBUG_CRITICAL, "downloadLocalFiles completado\n");
                        uploadLog(puntoMontaje);
                        TRACE(DEBUG_CRITICAL, "uploadLog completado\n");
                        
                        pthread_mutex_lock(&stopMusicLock);
                        stopMusic = 0;
                        pthread_mutex_unlock(&stopMusicLock);
                    }
                    else pthread_mutex_unlock(&boxBlockedLock);
                }*/
                
                // ret = 2;
                //	 }
                //	 else ret = 2;
                
                //By MB septiembre 2009
                if((isCan))
                {		
                    //if ((parseCanFile(tmpStrA, 1)) > 0)
                    TRACE(DEBUG_CRITICAL,"CAN EN USB¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡\n");
                    if ((parseCanFile(localCanFile, 0)) != 1)
                    {
                        pthread_mutex_lock(&chnFileAccessLock);
                        TRACE(DEBUG_CRITICAL,"CAN PARSE OK\n");
                        if (copyFile(localCanFile, CANFILE)==0) 
                        {/////
                            
                            pthread_mutex_unlock(&chnFileAccessLock);
                            TRACE(DEBUG_CRITICAL,"CAN actualizado por USB\n");
                        }
                    }
                    
                    /*pthread_mutex_lock(&chnFileAccessLock);
                     TRACE(DEBUG_CRITICAL,"CAN PARSE OK\n");
                     copyFile(localCanFile, CANFILE);
                     pthread_mutex_unlock(&chnFileAccessLock);*/
                    

#ifdef YUXING
                        if (canThread != 0)
                            

#endif
                        {
                            pthread_mutex_lock(&boxBlockedLock);
                            if (!boxBlocked)
                            {
                                pthread_mutex_lock(&stopCanLock);
                                TRACE(DEBUG_CRITICAL,"Borramos lista de eventos de horarios\n");
                                //stopCan = 1;
                                
                                deleteCanEventList();
                                deleteCanList();
                                TRACE(DEBUG_CRITICAL,"Borrada lista de horarios canal\n");
                                errorDisp  = parseCanFile(CANFILE, 0);
                                
                              
                                generateCanEventList();
                                /*pthread_join(canThread, NULL);
                                 canThread = NULL;
                                 pthread_create(&canThread, NULL, (void*) &canEventDispatcher, NULL);*/
                                //#else
                                //#ifdef YUXING
                                
                                /*pthread_join(canThread, NULL);
                                 canThread = 0;
                                 pthread_create(&canThread, NULL, (void*) &canEventDispatcher, NULL);*/
                                //#endif
                                //#endif
                                //downloadLocalFiles(puntoMontaje,0);
                                //TRACE(DEBUG_CRITICAL, "downloadLocalFiles horarioscanal completado\n");
                                changeChannelHour = 1;//MB Julio 2009 para cambio de canal por rango horario
                                //TRACE(DEBUG_CRITICAL,"Despues de generar la nueva lista de eventos de horarios\n");
                                //}
                                
                                pthread_mutex_unlock(&stopCanLock);
                            }
                            
                            pthread_mutex_unlock(&boxBlockedLock);
                        }
                    
                    
                        else
                            pthread_mutex_unlock(&chnFileAccessLock);
                    
                    
                }
                
                //By MB para ini Junio 09
                if ((isIni))
                {
					TRACE(DEBUG_CRITICAL,"INI EN USB¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡\n");
                    if (checkINIFile(localIniFile))
                    {
                        pthread_mutex_lock(&iniFileAccessLock);
                        if (copyFile(localIniFile, CFGFILE)==0) {
                            
                            TRACE(DEBUG_CRITICAL,"Antes de parsear el nuevo fichero\n");
                            clearConfigParser();
                            //MB Ebero 2011
                            iniUpdate = 1;
                            parseConfigFile();
                            iniUpdate = 0;
                            TRACE(DEBUG_CRITICAL,"Tras parsear el nuevo fichero\n");
                            //sendFichIni(NULL, config[4], ord);
                            //TRACE(DEBUG_CRITICAL,"Trama UDP enviada\n");
                            
                            pthread_mutex_lock(&changeIniLock);
                            changeIni = 1;
                            pthread_mutex_unlock(&changeIniLock);
                            
	   			
					
					/*pthread_mutex_lock(&endStopMusicLock);

					pthread_mutex_lock(&stopMusicLock);	
	
					if (pubPlaying)
					{
								while(pubPlaying)
								{
									usleep(10);
								}

					}
								
                    changeChannelFlag = 1;    
        
												
					pthread_mutex_unlock(&stopMusicLock);
					
					
					endStopMusic = 0;
					pthread_mutex_unlock(&endStopMusicLock);

					pthread_mutex_lock(&volumeLock);
					setRefVol();
					pthread_mutex_unlock(&volumeLock);


					pthread_mutex_lock(&stopMusicLock);
					stopMusic = 0;
					pthread_mutex_unlock(&stopMusicLock);
					lanzarBusqueda = 1;*/
                        }
                        //else
                        pthread_mutex_unlock(&iniFileAccessLock);
                    }
                    else if (checkConnLog()) showMessage(-1, 0, MSG_DESC_INI, MSG_INI_ERR, 5, 6);
                    TRACE(DEBUG_CRITICAL,"Ini actualizado por USB\n");
                }
                //By MB para cun Junio 09
                if ((isCun))
                {
					TRACE(DEBUG_CRITICAL,"CUN EN USB¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡¡\n");
                    if ((parsePubFile(localCunFile, 1))>0)
                    {
                        pthread_mutex_lock(&pubFileAccessLock);
                        if (copyFile(localCunFile, PUBFILE)==0)
                        {
                            pthread_mutex_unlock(&pubFileAccessLock);

#ifdef YUXING
                                if (mainThread != 0)
                                    
#endif

                                {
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
                                        
                                        generatePubEventList();
                                        /*downloadLocalFiles(puntoMontaje,0);
                                        TRACE(DEBUG_CRITICAL, "downloadLocalFiles publicidad completado\n");*/
                                        pthread_mutex_lock(&stopPubLock);
                                        stopPub = 0;
                                        pthread_mutex_unlock(&stopPubLock);
                                        
                                    }
                                    pthread_mutex_unlock(&boxBlockedLock);
                                }
                            
                            //pthread_mutex_lock(&iniFileAccessLock);
                            //sendPublicidad(config[4], ord);
                            //downloadPub();
                            TRACE(DEBUG_CRITICAL,"CUN actualizado por USB\n");
                        }
                        else
                            pthread_mutex_unlock(&pubFileAccessLock);
                    }
                }
     //           else 
     //           {
				 //   pthread_mutex_lock(&boxBlockedLock);
					//if (!boxBlocked)
					//{
     //                   pthread_mutex_unlock(&boxBlockedLock);
     //                   
     //                   pthread_mutex_lock(&stopPubLock);
     //                   stopPub = 1;
     //                   pthread_mutex_unlock(&stopPubLock);
     //                   
     //                   pthread_mutex_lock(&endStopPubLock);
     //                   while(endStopPub==0)	   
     //                   {
     //                       pthread_mutex_unlock(&endStopPubLock);
     //                       sleep(1);
     //                   }
     //                   endStopPub = 0;
     //                   pthread_mutex_unlock(&endStopPubLock);
     //                   
     //                   //generatePubEventList();
     //                   downloadLocalFiles(puntoMontaje,0);
     //                   TRACE(DEBUG_CRITICAL, "downloadLocalFiles publicidad completado\n");
     //                   pthread_mutex_lock(&stopPubLock);
     //                   stopPub = 0;
     //                   pthread_mutex_unlock(&stopPubLock);
     //                   
					//}
					//else
   		//				pthread_mutex_unlock(&boxBlockedLock);
     //               
     //           }
                TRACE(DEBUG_CRITICAL, "Start downloadLocalFiles\n");
                downloadLocalFiles(puntoMontaje,1);
                TRACE(DEBUG_CRITICAL, "downloadLocalFiles completado\n");
                uploadLog(puntoMontaje);
                TRACE(DEBUG_CRITICAL, "uploadLog completado\n");
                
                
                /*******************************************/
                /*	Actualizaci¢n local del software	 */
                /*******************************************/

#ifdef YUXING
                //MB Enero 2010 para borrar .new si existe
                
                if (stat("/root/BIN/HiloIP.new", &st)!=-1)
                {
                    remove("/root/BIN/HiloIP.new");
                    printf("HiloIP.new borrado ya existia \n");
                }
                snprintf(localHiloFile, 64, "%sHiloIPHY", puntoMontaje);
                if (checkFile(localHiloFile))
                {
                    if (copyFile(localHiloFile, "/root/BIN/HiloIP.new") == 0)
                    {
                        if (chmod("/root/BIN/HiloIP.new", S_IRUSR | S_IWUSR| S_IRGRP | S_IWGRP | S_IXUSR | S_IXGRP | S_IXOTH)==0)
                        {
                            //if (rename("/root/bin/HiloIP.new","/root/bin/HiloIP")==0) isHilo=1;
                            //Pruebas ejecutable
                            FILE *fp;
                            char command[64];
                            char read[6];
                            int i;
                            strcpy(command, "/root/BIN/HiloIP.new");
                            
                            strcat(command, " -v");
                            fp = popen(command, "r");
                            fgets(read, 6, fp);
                            pclose(fp);
                            TRACE(DEBUG_CRITICAL, "ACTUALIZACION DE SFW READ VALE !!!!!!!!!!!!!!!!!!!! %s\n",read);
                            TRACE(DEBUG_CRITICAL, "VERSION VALE !!!!!!!!!!!!!!!!!!!! %s\n",version);
                            i=strcmp(read, version);
                            TRACE(DEBUG_CRITICAL, "strcmp VALE !!!!!!!!!!!!!!!!!!!! %d\n",i);
                            TRACE(DEBUG_CRITICAL, "strncmp VALE !!!!!!!!!!!!!!!!!!!! %d\n", strncmp(read, "v", 1));
                            TRACE(DEBUG_CRITICAL, "strlen VALE !!!!!!!!!!!!!!!!!!!! %d\n", strlen(read));
                            //printf("Devuelve: %s", read);
                            //if(strcmp(read, "")!=0)
                            if(strcmp(read, version)==0 || (strlen(read)==5 && strncmp(read, "v", 1)==0))
                            { 
                                TRACE(DEBUG_CRITICAL, "SFW DE USB CORRECTO PARA YUXING !!!!!!!!!!!!!!!!!!!!\n");
                                if (rename("/root/BIN/HiloIP.new","/root/BIN/HiloIP")==0) isHilo=1;
                            }
                            else
                                remove("/root/BIN/HiloIP.new");
                            
                        }
                    }
                }
                
                snprintf(localHiloFile, 64, "%spppdHY", puntoMontaje);
                if (checkFile(localHiloFile))
                {
                    if (copyFile(localHiloFile, "/root/BIN/pppd.new") == 0)
                    {
                        
                        if (chmod("/root/BIN/pppd.new", S_IRUSR | S_IWUSR| S_IRGRP | S_IWGRP | S_IXUSR | S_IXGRP | S_IXOTH)==0)
                            rename("/root/BIN/pppd.new","/root/BIN/pppd");
                    }
                }
                
                snprintf(localHiloFile, 64, "%schatHY", puntoMontaje);
                if (checkFile(localHiloFile))
                {
                    if (copyFile(localHiloFile, "/root/BIN/chat.new") == 0)
                    {
                        stat("/root/BIN/chat.new", &st);
                        if (chmod("/root/BIN/chat.new", S_IRUSR | S_IWUSR| S_IRGRP | S_IWGRP | S_IXUSR | S_IXGRP | S_IXOTH)==0)
                            rename("/root/BIN/chat.new","/root/BIN/chat");
                        showMessage(-1,0,"%cChat actualizado", "%cEspere por favor", 5, 6);
                        /*if (chmod("/root/bin/chat.new", S_IRUSR | S_IWUSR| S_IRGRP | S_IWGRP | S_IXUSR | S_IXGRP | S_IXOTH)==0)
                         {
                         //MB Septiembre 2009
                         FILE *fpC;
                         char commandC[64];
                         char readC[10];
                         strcpy(commandC, "/root/bin/chat.new");
                         
                         strcat(commandC, " -v");
                         fpC = popen(commandC, "r");
                         fgets(readC, 10, fpC);
                         pclose(fpC);
                         TRACE(DEBUG_CRITICAL, "ACTUALIZACION DE SFW READ VALE !!!!!!!!!!!!!!!!!!!! %s\n",readC);
                         //printf("Devuelve: %s", read);
                         if(strcmp(readC, "")!=0)
                         { 
                         TRACE(DEBUG_CRITICAL, "CHAT DE USB CORRECTO PARA YUXING !!!!!!!!!!!!!!!!!!!!\n");
                         rename("/root/bin/chat.new","/root/bin/chat");
                         }
                         }*/
                    }
                }
                
                

#endif
                
            }
            else ret =  1;
            
            //if (!isHilo) isHilo = updateVersion(puntoMontaje);
            
            if(puntoMontaje != NULL) /*liberamos pointer alocatado by JCC*/
                free(puntoMontaje);
            sync(); 
            
            if (isHilo) clearExit();
            
            return ret;
        }
        
        
        int forceConnection(int type)
        {
            char lcd_buffer[LCD_LINES][256];
            //int i;
            
            connError = 0;
            
            TRACE(DEBUG_CRITICAL,"Inicio de la funcion de control de la conexión forzada\n");
            writeLogHilo(DEBUG_CRITICAL,"Inicio de la funcion de control de la conexión forzada\n");
            
            //Guardamos lo que se encuentra en el lcd previamente
            /*for(i=0; i<LCD_LINES;i++)
            {*/
                //strncpy(lcd_buffer[0], getLCD(0), 256);
				strncpy(lcd_buffer[5], getLCD(5), 256);
				strncpy(lcd_buffer[6], getLCD(6), 256);
                //	  TRACE(DEBUG_CRITICAL,"Valor almacenado LCD: %s\n", lcd_buffer[i]);
            //}
            
            // Se ha quitado el error de conexiÂ›n. Ahora esta funciÂ›n devuelve un entero y es menuConfig quien muestra el
            // posible error de conexion.
            if (connectedBox == 0) return 1;
            
            if (connectionProcess) return 4;
            
            logConnection = 1;
            TRACE(DEBUG_CRITICAL,"Valor del flag: %d\n", forceConnectionFlag);
            pthread_mutex_lock(&forceConnectionLock);
            if (forceConnectionFlag == 0){
                forceConnectionFlag = 1;

				if (type==1)
					sendConexion(NULL, config[4], "Conexion_COMANDO");//6.00 PLAT 520
				else if(type==2)
					sendConexion(NULL, config[4], "Conexion_NORMAL");//6.00 PLAT 520
				else if(type==3)
					sendConexion(NULL, config[4], "Conexion_IDIOMA");//6.00 PLAT 520
				else if(type==4)
					sendConexion(NULL, config[4], "Conexion_FORZADA");//6.00 PLAT 520
				else
					sendConexion(NULL, config[4], "Conexion_BOTON");//6.00 PLAT 520

                writeLogConexion("Dentro de conexion forzada", 1);
                //MB Abril 2010
                if(debugOn)
                {
                    strcpy(msgDebug,"Dentro de conexion forzada");
                    sendDebug(NULL, config[4],msgDebug);
                }
            }
            pthread_mutex_unlock(&forceConnectionLock);
            TRACE(DEBUG_CRITICAL,"Valor del flag: %d\n", forceConnectionFlag);
            
            //showMessage(-1, 0, MSG_CONECTA, MSG_WAIT);
            showMessage(-1, 0, MSG_PROCESANDO, MSG_WAIT, 5, 6);//MB Abril 2011
            
            Semaforolog(FORCECONNECTIONLOG, "Intento bloquear logConnectionLock\n");
            //MB Noviembre 2011 para poder hacer reboot.
            while (logConnection)
            {
                sleep(1);
            }
            /*pthread_mutex_lock(&logConnLock);
             Semaforolog(FORCECONNECTIONLOG, "logConnectionLock bloqueado\n");
             while (logConnection)
             {
             pthread_mutex_unlock(&logConnLock);
             Semaforolog(FORCECONNECTIONLOG, "logConnectionLock desbloqueado\n");
             sleep(1);
             }
             pthread_mutex_unlock(&logConnLock);
             Semaforolog(FORCECONNECTIONLOG, "logConnectionLock desbloqueado\n");*/
            
            TRACE(DEBUG_CRITICAL,"Final de la conexi¢n forzada\n");
            writeLogHilo(DEBUG_CRITICAL,"Final de la conexi¢n forzada\n");
			forceConnectionFlag = 0;//prueba desconexion
            
            //Volvemos a dejar el display como estaba
            /*for(i=0;i<LCD_LINES;i++)
            {*/
                //setline(0,lcd_buffer[0]);
			if(!conUdp)
			{
				TRACE(DEBUG_CRITICAL,"Fin1\n");
				setline(5,lcd_buffer[5]);
				setline(6,lcd_buffer[6]);
			}
			else
			{
				TRACE(DEBUG_CRITICAL,"Fin2\n");
				conUdp = 0;
				//pthread_mutex_lock(&displayAccessLock);
				setline(5, " ");
				setline(6, " ");
				//pthread_mutex_unlock(&displayAccessLock);
				
			}
            //}
            
            return connError;
        }
        
        /***************************************************************/
        /*					Funci¢n Error Fatal					  */
        /***************************************************************/
        
        void fatalErrorMsg()
        {
            writeLogHilo(DEBUG_CRITICAL, "Funci¢n fatal error\n");
            
            pthread_mutex_lock(&iniFileAccessLock);
            snprintf(line1, 22, "%%c%s", config[52]);//MB Septiembre 2011
            if (strlen(config[52])>20) snprintf(line2, 22, "%%c%s", &config[52][20]);//MB Septiembre 2011 token
            pthread_mutex_unlock(&iniFileAccessLock);
            showMessage(tty_fd, 0, line1, line2, 5, 6);
            clearExit();
        }
        
        /*********************************************************************
         @brief Hilo que se encarga de la reproducción de música y publicidad.
         @returns void
         
         @see main
         *********************************************************************/
        void threadManager()
        {	
            for(;;)
            {
                pthread_mutex_lock(&stopMusicLock);
                //TRACE(DEBUG_CRITICAL, "ThreadManager, stopMusic = %d\n", stopMusic);
                if (stopMusic==1)
                {
                    pthread_mutex_unlock(&stopMusicLock);

#ifdef YUXING
                        if (playThread != 0)
                        {
                            if(decodifThread != 0)
                            {
#endif

                                TRACE(DEBUG_CRITICAL,"Joining playThread...\n");fflush(stdin);
                                writeLogHilo(DEBUG_CRITICAL,"Joining playThread...\n");	   			
                                pthread_join(playThread, NULL);///Este hilo se duerme hasta que el hilo playThread termine
#ifdef YUXING
                                TRACE(DEBUG_CRITICAL,"Joining decodifThread...\n");fflush(stdin);
                                writeLogHilo(DEBUG_CRITICAL,"Joining decodifThread...\n");
                                pthread_join(decodifThread, NULL);
#endif

#ifdef YUXING
                                playThread = 0;
                                decodifThread = 0;
#endif

                                TRACE(DEBUG_CRITICAL,"Finish decodifThread..\n");fflush(stdin);
                                writeLogHilo(DEBUG_CRITICAL,"Finish decodifThread...\n");
                                TRACE(DEBUG_CRITICAL,"Finish playThread...\n");fflush(stdin);
                                writeLogHilo(DEBUG_CRITICAL,"Finish playThread...\n");
#ifdef YUXING
                            }
#endif
                        }
                        pthread_mutex_lock(&endStopMusicLock);
                        TRACE(DEBUG_CRITICAL,"EndStopMusic = 1\n");fflush(stdin);
                        writeLogHilo(DEBUG_CRITICAL,"EndStopMusic = 1\n");
                        endStopMusic = 1;
                        pthread_mutex_unlock(&endStopMusicLock);
                        stopMusic = -1;
                    }
                    else if (stopMusic==0)
                    {
                        TRACE(DEBUG_CRITICAL, "Ahora deberia lanzar el nuevo proceso\n");

#ifdef YUXING
                            if (playThread == 0)
                            {
                                if(decodifThread == 0)
                                {
#endif

                                    pthread_mutex_lock(&endStopMusicLock);
                                    endStopMusic = 0;
                                    pthread_mutex_unlock(&endStopMusicLock);
                                    pthread_create(&playThread, NULL, (void*) &playAudio, NULL);/// Se crea el hilo con la función playAudio
									usleep(100000);//6.00B
#ifdef YUXING
                                    /*pthread_attr_init(&attr11);
									pthread_attr_setschedpolicy(&attr11, SCHED_RR);
									param.sched_priority = 98;
									pthread_attr_setschedparam(&attr11, &param);
									pthread_create(&decodifThread, &attr11, (void*) &decodificar, NULL);/// Se crea el hilo con la funcion decodificar
									pthread_attr_destroy(&attr11);*/
 
									
									pthread_create(&decodifThread, NULL, (void*) &decodificar, NULL);/// Se crea el hilo con la función decodificar
									usleep(100000);//6.00B
#endif
                                    stopMusic = -1;
                                }
#ifdef YUXING
                            }
#endif
                        }
                        pthread_mutex_unlock(&stopMusicLock);
                        
                        pthread_mutex_lock(&stopPubLock);
                        if (stopPub==1)
                        {
                            pthread_mutex_unlock(&stopPubLock);

#ifdef YUXING
                                if (pubThread != 0)
                                {
#endif

                                    pthread_join(pubThread, NULL);

#ifdef YUXING
                                    pubThread = 0;
#endif

                                }
                                pthread_mutex_lock(&endStopPubLock);
                                endStopPub = 1;
                                pthread_mutex_unlock(&endStopPubLock);
                                stopPub = -1;
                            }
                            else if (stopPub==0)
                            {

#ifdef YUXING
                                    if (pubThread == 0)
                                    {
#endif
			
                                        pthread_mutex_lock(&endStopPubLock);
                                        endStopPub = 0;
                                        pthread_mutex_unlock(&endStopPubLock);

										/*pthread_attr_init(&attr12);
										pthread_attr_setschedpolicy(&attr12, SCHED_RR);
										param.sched_priority = 99;
										pthread_attr_setschedparam(&attr12, &param);
										pthread_create(&pubThread, &attr12, (void*) &pubEventDispatcher, NULL);
										pthread_attr_destroy(&attr12);*/
 

                                        pthread_create(&pubThread, NULL, (void*) &pubEventDispatcher, NULL);
										usleep(100000);//6.00B
                                        stopPub = -1;
                                    }
                                }
                                pthread_mutex_unlock(&stopPubLock);
                                
                                
                                //By MB Julio 2009 para cambio de canal por rango horario
                                pthread_mutex_lock(&stopCanLock);
                                //Mayo 2010
                                if (stopCan==1)
                                {
                                    pthread_mutex_unlock(&stopCanLock);

#ifdef YUXING
                                        if (canThread != 0)
                                        {
#endif

                                            pthread_join(canThread, NULL);

#ifdef YUXING
                                            canThread = 0;
#endif

                                        }
                                        TRACE(DEBUG_CRITICAL, "stopCan a 1 ponemos endStopCan a 1\n");
                                        pthread_mutex_lock(&endStopCanLock);
                                        endStopCan = 1;
                                        pthread_mutex_unlock(&endStopCanLock);
                                        stopCan = -1;//Cambio 090710
                                    }
                                    else if (stopCan==0)
                                    {
                                        

#ifdef YUXING
                                            if (canThread == 0)
                                            {
#endif

                                                //Mayo 2010
                                                TRACE(DEBUG_CRITICAL, "stopCan a 0 ponemos endStopCan a 0\n");
                                                pthread_mutex_lock(&endStopCanLock);
                                                endStopCan = 0;
                                                pthread_mutex_unlock(&endStopCanLock);//
                                                
                                                pthread_create(&canThread, NULL, (void*) &canEventDispatcher, NULL);
												usleep(100000);//6.00B
                                                stopCan = -1;//cambio 090810
                                            }
                                        }
                                        pthread_mutex_unlock(&stopCanLock);
                                        
                                        //By MB Febrero 2010 
                                        pthread_mutex_lock(&stopEstatusLock);

#ifdef YUXING
                                            if (estatusThread == 0)
                                            {
#endif

                                                pthread_create(&estatusThread, NULL, (void*) &estatusControl, NULL);
												usleep(100000);//6.00B
                                            }
                                            pthread_mutex_unlock(&stopEstatusLock);
                                            
                                            
                                            sleep(1);
                                        }
                                    }
                                    
                                    void pubManager()
                                    {
										usleep(100000);
                                        
										/*pthread_attr_init(&attr12);
										pthread_attr_setschedpolicy(&attr12, SCHED_RR);
										param.sched_priority = 99;
										pthread_attr_setschedparam(&attr12, &param);
										pthread_create(&pubThread, &attr12, (void*) &pubEventDispatcher, NULL);
										pthread_attr_destroy(&attr12);*/
										pthread_create(&pubThread, NULL, (void*) &pubEventDispatcher, NULL);
										usleep(100000);//6.00B
                                        
                                        for(;;)
                                        {
                                            pthread_mutex_lock(&stopPubLock);
                                            if (stopPub==1)
                                            {
                                                pthread_mutex_unlock(&stopPubLock);
                                                if (pubThread != 0)
                                                {
                                                    pthread_join(pubThread, NULL);
                                                    pubThread = 0;
                                                }
                                                pthread_mutex_lock(&endStopPubLock);
                                                endStopPub = 1;
                                                pthread_mutex_unlock(&endStopPubLock);
                                                stopPub = -1;
                                            }
                                            else if (stopPub==0)
                                            {
                                                if (pubThread == 0)
                                                {
                                                    pthread_mutex_lock(&endStopPubLock);
                                                    endStopPub = 0;
                                                    pthread_mutex_unlock(&endStopPubLock);
                                                    /*pthread_attr_init(&attr12);
													pthread_attr_setschedpolicy(&attr12, SCHED_RR);
													param.sched_priority = 99;
													pthread_attr_setschedparam(&attr12, &param);
													pthread_create(&pubThread, &attr12, (void*) &pubEventDispatcher, NULL);
													pthread_attr_destroy(&attr12);*/
													pthread_create(&pubThread, NULL, (void*) &pubEventDispatcher, NULL);
													usleep(100000);//6.00B
                                                    stopPub = -1;
                                                }
                                            }
                                            pthread_mutex_unlock(&stopPubLock);
                                            /*sleep(1);*/
											 usleep(100000);
                                        }
                                    }
                                    
                                    
                                    //MB Junio 2010 canManager
                                    void canManager()
                                    {
                                        TRACE(DEBUG_CRITICAL, "canmanagerrrrrr\n");
                                        pthread_create(&canThread, NULL, (void*) &canEventDispatcher, NULL);
										usleep(100000);//6.00B
                                        
                                        for(;;)
                                        {
                                            pthread_mutex_lock(&stopCanLock);
                                            if (stopCan==1)
                                            {TRACE(DEBUG_CRITICAL, "canmanagerrrrrr1\n");
                                                pthread_mutex_unlock(&stopCanLock);
                                                if (canThread != 0)
                                                {TRACE(DEBUG_CRITICAL, "canmanagerrrrrr2\n");
                                                    pthread_join(canThread, NULL);
                                                    canThread = 0;
                                                    TRACE(DEBUG_CRITICAL, "canmanagerrrrrr3\n");
                                                }
                                                pthread_mutex_lock(&endStopCanLock);
                                                TRACE(DEBUG_CRITICAL, "canmanagerrrrrr6\n");
                                                endStopCan = 1;
                                                pthread_mutex_unlock(&endStopCanLock);
                                                TRACE(DEBUG_CRITICAL, "canmanagerrrrrr7\n");
                                                //stopCan = 0;
                                            }
                                            else if (stopCan==0)
                                            {
                                                if (canThread == 0)
                                                {TRACE(DEBUG_CRITICAL, "canmanagerrrrrr4\n");
                                                    pthread_mutex_lock(&endStopCanLock);
                                                    endStopCan = 0;
                                                    pthread_mutex_unlock(&endStopCanLock);
                                                    pthread_create(&canThread, NULL, (void*) &canEventDispatcher, NULL);
													usleep(100000);//6.00B
                                                    //stopCan = -1;
                                                    TRACE(DEBUG_CRITICAL, "canmanagerrrrrr5\n");
                                                }
                                            }
                                            pthread_mutex_unlock(&stopCanLock);
                                            sleep(1);
                                        }
                                    }
                                    
                                    
                                    
                                    void clearExit()
                                    {
                                        struct stat existe;
                                        if (estaPPPConectado()){ 
                                            TRACE(DEBUG_CRITICAL, "Desconectando en la linea 7538\n");
                                            desconectaPPP();
                                        }
                                        while(stat(rutaEjecutable, &existe) == -1){
                                            showMessage(-1, 0, MSG_NO_FILE0, MSG_WAIT, 5, 6);
                                            sleep(10);
                                        }
                                        TRACE(DEBUG_CRITICAL,"CTR+C\n");fflush(stdin);
                                        fflush(NULL);
                                        sync();
                                        
                                        deleteChannelList();
                                        deletePubEventList();
                                        clearConfigParser();
                                        deleteCanList();//MB SEPTIEMBRE 2009
                                        deleteCanEventList();
                                        
                                        TRACE(DEBUG_CRITICAL,"ANTES SEMAFOROS\n");fflush(stdin);
                                        fflush(NULL);
                                        sync();
                                        

                                        

                                        
                                        uninit_lcd();
										

                                        
#ifdef YUXING
                                        sleep(1);
#endif
                                        

                                        
#ifdef YUXING
                                        pthread_mutex_lock(&stopMusicLock);
                                        stopMusic = 1;
                                        pthread_mutex_unlock(&stopMusicLock);
                                        sleep(2);
/*#ifndef HYBROAD */                                       
                                       /* clear_dsp_yuxing();*/
//#endif
#endif
                                        
                                        pthread_mutex_lock(&logFileAccessLock);
                                        closeLog();
                                        pthread_mutex_unlock(&logFileAccessLock);
                                        
                                        sync();
                                        killDHCP();
                                        sleep(1);
                                        
                                        exit(0);
                                    }
                                    
                                    void configureBox()
                                    {
                                        FILE *fp, *aux;
                                        struct stat st;
										struct dirent *d;
										DIR *dir;
										char buf[256];
                                        int haveOrdFile = 0, lineCounter = 0, ret = -1, regOK = 0, i, tmp, tipo_error = 1;//MB Diciembre 2011
                                        char passwd[6], lineBuffer[128], pattern[128], passwdA[6], passwdB[6]; 
                                        //MB Noviembre 2011
                                        char modeFtp[2]="";
#ifdef YUXING
                                        char idMac[7];//MB Noviembre 2011
                                        int retMac = 1;//MB Diciembre 2011
                                        int cnt = 0;
#endif	
                                        char udpServer[128]="", ftpServer[128]="", nSerie[128]="", clienteLocal[128]="", tmpCL[128]="", clienteLocalorig[128]="", clienteLocal2[128]="", ftpServerNew[128] = "";
                                        char r1[6], r2[6] ,r3[5], r4[4], tmpStr[128], digit[2];
                                        char strNomServer[128]="", strIdService[128]="", strFTPmode[128]="", strIpFtp[128]="", strFtpPort[128]="", strUser[128]="", strPassw[128]="", strModeFtp[128]="", strIdioma[128]="", strIdServiceNew[128] = "";//5.99M
										extern volatile int endStopMusic;
										
										
                                        
                                        registrando = 1;
                                        //By JCC 17/01/08
                                        endStopMusic = 1;
                                        strncpy(passwd, config[51], 5);//MB Septiembre 2011 token
                                        passwd[5] = '\0';
                                        CaesarDecrypt(passwd, 1);
                                        
                                        //MB Enero 2011
                                        strncpy(passwdA, config[68], 5);//MB Septiembre 2011 token
                                        passwdA[5] = '\0';
                                        CaesarDecrypt(passwdA, 1);
                                        
                                        //MB Noviembre 2011
                                        strncpy(passwdB, config[69], 5);
                                        passwdB[5] = '\0';
                                        CaesarDecrypt(passwdB, 1);
                                        
                                        pthread_mutex_lock(&displayAccessLock);
                                        //ret = firstConfig(tty_fd, passwd, version, ftpServer, 128, udpServer, 128, nSerie, 128, clienteLocal, 128);
                                        modeLCD = 1;
                                        //ret = firstConfig(tty_fd, passwd, passwdA, passwdB, version, ftpServer, 128, udpServer, 128, nSerie, 128, clienteLocal, 128, clearConfigParser, parseConfigFile, modeFtp);//MB Noviembre  2011
                                        ret = firstConfig(tty_fd, passwd, passwdA, passwdB, version, ftpServer, 128, udpServer, 128, nSerie, 128, clienteLocal, 128, clearConfigParser, parseConfigFile, modeFtp, 1);//5.99M
                                        if (stat(USER_DEF_FILE, &st)==0) parseConfigFile();
                                        
                                        strncpy(clienteLocalorig, clienteLocal, 128);
                                        
                                        pthread_mutex_unlock(&displayAccessLock);
#ifdef YUXING
                                        //MB Diciembre 2011 para registro por MAC http
										TRACE(DEBUG_CRITICAL, "RET 11111 %d\n", ret);
                                        if (ret == 5 || ret == 6)
										{
											TRACE(DEBUG_CRITICAL, "RET 11111.1 %d\n", ret);
                                            if(ret == 6)
											{
												TRACE(DEBUG_CRITICAL, "RET 11111.2 %d\n", ret);
												//5.99m  Ver parte wifi 26 nov error
												showMessage(-1, 0, " ", MSG_WAIT,  0, 4);
                                                showMessage(-1, 0, MSG_AUTOMAC_12, MSG_AUTOMAC_13, 2, 3);
												
												sleep(10);
												
												
												retMac = 1;
												while(retMac)
												{
												
												//5.99Q Parte registro Wifi
													//Lamar a wifi desde aqui en modo registro cuando devuelva 
																if(YX_API_WIFI_Set_DevName("rausb0") == 0 )
																{
																	showMessage(-1, 0, " ", " ", 0, 1);
																	showMessage(-1, 0, " ", " ", 0, 4);
																	showMessage(-1, 0, MSG_AUTOMAC_14, MSG_AUTOMAC_15, 2, 3); //6.00G
																	if (showMessage(tty_fd, 1, " ", MSG_AUTOMAC_16, 5, 6) == KEY_PAUSE)
																	{
																		showMessage(-1, 0, " ", " ", 0, 2);
																		showMessage(-1, 0, MSG_WIFI_3, MSG_WIFI_4, 0, 1);
																		showMessage(-1, 0, MSG_WAIT, " ", 3, 4);
																		showMessage(-1, 0, " ", " ", 5, 6);
																		//5.99 W
																		if (connectedBox == 2)
																		{
																			connectedBox == 0;
																			TRACE(DEBUG_CRITICAL, "connectedBox chg2 %d\n", retMac);
																		}
																		TRACE(DEBUG_CRITICAL, "ANTES SACN WIFI 111 \n");
																		tipo_error = scanWifi(tty_fd);
																		if (!tipo_error) {
																			showMessage(-1, 0, " ", " ", 0, 1);
																			showMessage(-1, 0, " ", " ", 4, 5);
																			showMessage(-1, 0, " ", " ", 6, 7);
																			showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17, 2, 3);
																			sleep(5);
																			int keyw = 1;
																			TRACE(DEBUG_CRITICAL, "PETICION CORE1\n");
																			retMac = peticionCore(ftpServer, idMac, strNomServer, strIdService, strFTPmode, strIpFtp, strFtpPort, strUser, strPassw, strModeFtp, strIdioma, cnt);
																			//en caso de error preguntar reinitento si hacer peticion no ir a manual
																			TRACE(DEBUG_CRITICAL, "RET 2222 %d\n", retMac);
																			if (retMac)
																			{
																				TRACE(DEBUG_CRITICAL, "Devuelve cfmmmmmmmmm %d\n", retMac);
																				while (keyw)
																				{

																					showMessage(-1, 0, " ", " ", 0, 4);
																					//showMessage(-1, 0, MSG_AUTOMAC_21, " ", 2, 3);
																					showMessage(-1, 0, " ", " ", 4, 6);

																					if (showMessage(tty_fd, 1, MSG_AUTOMAC_20, MSG_AUTOMAC_16, 5, 7) != KEY_MENU)//febrero 2013 cambio KEY_MENU por KEY_PAUSE
																					{
																						keyw = 1;
																						showMessage(-1, 0, " ", " ", 0, 1);
																						showMessage(-1, 0, MSG_AUTOMAC_4, MSG_REGOK_0, 2, 3);//5.99Q
																						TRACE(DEBUG_CRITICAL, "PETICION CORE2\n");
																						retMac = peticionCore(ftpServer, idMac, strNomServer, strIdService, strFTPmode, strIpFtp, strFtpPort, strUser, strPassw, strModeFtp, strIdioma, 0);
																						TRACE(DEBUG_CRITICAL, "RET 3333 %d\n", retMac);
																					}
																					else
																					{
																						keyw = 0;
																						retMac = 1;
																						TRACE(DEBUG_CRITICAL, "Devuelve Core1 %d\n", retMac);
																						break;
																					}
																					TRACE(DEBUG_CRITICAL, "Devuelve Core2 %d\n", retMac);
																					if (retMac == 0)
																						break;

																				}
																			}
																		}
																		else
																		{
																			TRACE(DEBUG_CRITICAL, "ELSE R111111 %d\n");
																			showMessage(-1, 0, " ", MSG_WIFI_5, 2, 3);
																			showMessage(-1, 0, " ", " ", 0, 5);
																			showMessage(-1, 0, " ", " ", 1, 7);
																			showMessage(tty_fd, 1, " ", MSG_PRESS_KEY, 4, 6);
																			sleep(5);
																			retMac = 1;

																		}
																		showMessage(-1, 0, " ", " ", 6, 7);
																	}
																	else {
																		TRACE(DEBUG_CRITICAL, "ELSE SIN WIFI %d\n");
																		showMessage(-1, 0, " ", MSG_WIFI_5, 2, 3);
																		showMessage(-1, 0, " ", " ", 0, 5);
																		showMessage(-1, 0, " ", " ", 1, 7);
																		showMessage(tty_fd, 1, " ", MSG_PRESS_KEY, 4, 6);
																		sleep(1);
																		retMac = 1;
																		showMessage(-1, 0, " ", " ", 6, 7);
																	}
																}
																	
																										

												//Vamos a menu de instalacion
												
												
												if(retMac)
												{
												showMessage(-1, 0, " ", " ",  1, 4);
												showMessage(-1, 0, " ", " ",  2, 3);
												TRACE(DEBUG_CRITICAL, "VAMOS MENU INSTALACION\n");
												ret = firstConfig(tty_fd, passwd, passwdA, passwdB, version, ftpServer, 128, udpServer, 128, nSerie, 128, clienteLocal, 128, clearConfigParser, parseConfigFile, modeFtp, 0);//5.99J
												TRACE(DEBUG_CRITICAL, "RET 4444 %d\n", ret);
												if(ret == 10)
												{
													
													showMessage(-1, 0, MSG_AUTOMAC_22, MSG_AUTOMAC_23, 0, 2);
													if (showMessage(tty_fd, 1, MSG_AUTOMAC_24, MSG_LIST_INFO_3, 3, 7)!=KEY_PAUSE)
													  cleanBox();
													else
													{
														 if ((fp = fopen(BOOTFILE, "w"))!=NULL)
														{
															fsync(fileno(fp));
															fclose(fp);
														}
	                                                    
														if (stat(CONNFILE, &st)==0) remove(CONNFILE);
	                                                    
														pthread_mutex_lock(&connectedBoxLock);
														connectedBox = 0;
														pthread_mutex_unlock(&connectedBoxLock);
														regOK = 1;
														modeLCD = 0;
														remove(AUTO_CNF_FILE);
														break;
														
													}
												}

												showMessage(-1, 0, " ", " ",  0, 1);
												showMessage(-1, 0, " ", " ",  4, 5);
												showMessage(-1, 0, " ", " ",  6, 7);
												showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17,  2, 3);
						
												strncpy(idMac, nSerie, strlen(nSerie));
												idMac[6] = '\0';
												TRACE(DEBUG_CRITICAL, "numero de SERIEEEEEE %s\n", idMac);
												strncpy(strIdService, clienteLocal, strlen(clienteLocal));
												strIdService[14] = '\0';
												TRACE(DEBUG_CRITICAL, "numero de sERVICIO %s\n", strIdService);
												TRACE(DEBUG_CRITICAL, "PETICION CORE3\n");
												retMac=peticionCore(ftpServer, idMac, strNomServer, strIdService, strFTPmode, strIpFtp, strFtpPort, strUser, strPassw, strModeFtp, strIdioma, 3);
												TRACE(DEBUG_CRITICAL, "RET 5555555 %d\n", retMac);
												//6.00G para comprobar que el error existe
												if (retMac)
												{
													int keyS = 1;
													switch (retMac)
													{
													TRACE(DEBUG_CRITICAL, "RET 5555555.10 %d\n", retMac);
													case 1:
													case 10:
													case 13:
													case 16:
															while (keyS)
															{
																showMessage(-1, 0, " ", " ", 0, 4);
																showMessage(-1, 0, " ", " ", 4, 6);

																if (showMessage(tty_fd, 1, MSG_AUTOMAC_20, MSG_AUTOMAC_16, 5, 7) != KEY_MENU)//febrero 2013 cambio KEY_MENU por KEY_PAUSE
																{
																	keyS = 1;
																	showMessage(-1, 0, " ", " ", 0, 1);
																	showMessage(-1, 0, MSG_AUTOMAC_4, MSG_REGOK_0, 2, 3);//5.99Q
																	TRACE(DEBUG_CRITICAL, "PETICION CORE3.1\n");
																	retMac = peticionCore(ftpServer, idMac, strNomServer, strIdService, strFTPmode, strIpFtp, strFtpPort, strUser, strPassw, strModeFtp, strIdioma, 3);
																	TRACE(DEBUG_CRITICAL, "RET 5555555.1 %d\n", retMac);
																	if (retMac == 0)
																	{
																		TRACE(DEBUG_CRITICAL, "CFM CORRECTO VOY MODO CFM\n");
																		ret = 5;
																		break;
																	}
																}
																else
																{
																	cleanBox();
																}
															}
															break;
													default:
														break;
													}

												}

												TRACE(DEBUG_CRITICAL,"Devuelve cfmmmmmmmmm2 %d\n", retMac);
												if (retMac == 0)
												{
													//6.00F plat 888
													TRACE(DEBUG_CRITICAL, "CFM CORRECTO VOY MODO CFM\n");
													ret = 5;
													break;
												}

												//5.99W Plat 659
												TRACE(DEBUG_CRITICAL,"Devuelve connectedBox %d\n", connectedBox);
												if(connectedBox == 2)
												{
													int retRTB;
													desconectaPPP();
													if (estaPPPConectado())
													{
														showMessage(-1, 0, "            UDP REGISTER", " ", 1, 2);
														showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17, 3, 4);
														TRACE(DEBUG_CRITICAL, "RTBBBBBBBB\n");
														ret = 0;
														regOK = 0;
														retMac = 0;
														break;

													}
													else
													{
														pthread_mutex_lock(&logConnLock);
														logConnection = 1;
														pthread_mutex_unlock(&logConnLock);
														showMessage(-1, 0, " ", " ", 1, 2);
														
														retRTB = conectaPPP(3, 4);
														
														while(retRTB != PPP_CONNECTED)
														{
															//febrero 2013 cambio KEY_MENU por KEY_PAUSE
															if(showMessage(tty_fd, 1, MSG_MENU_REIN, MSG_PAUSA_CAM, 3, 4) != KEY_PAUSE)
															{
																connectedBox == 0;
																break;
															}
															else
															{//pulsamos reintentar
																showMessage(-1, 0, " ", " ", 1, 2);
																retRTB = conectaPPP(3, 4);
																if(retRTB == PPP_CONNECTED)
																{
																	break;
																}
															}
														}
														if(retRTB == PPP_CONNECTED)
														{
															showMessage(-1, 0, "            UDP REGISTER", " ", 1, 2);
															showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17, 3, 4);
															TRACE(DEBUG_CRITICAL, "RTBBBBBBBB2\n");
															ret = 0;
															regOK = 0;
															retMac = 0;
															break;
														}
														pthread_mutex_lock(&logConnLock);
														logConnection = 0;
														pthread_mutex_unlock(&logConnLock);
													}
												}
												//5.99X plat 694
												else
												{
													showMessage(-1, 0, "            UDP REGISTER", " ", 1, 2);
													showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17, 3, 4);
													TRACE(DEBUG_CRITICAL, "UDP REGISTERRRRRRR\n");
													ret = 0;
													regOK = 0;
													retMac = 0;
													break;

												}
												//else
												//{
												//	showMessage(-1, 0, " ", " ", 0, 2);
												//	showMessage(-1, 0, MSG_INST_0, " ", 4, 6);
												//	TRACE(DEBUG_CRITICAL, "PREGUNTA REINTENTO 1\n");
												//	if (showMessage(tty_fd, 1, MSG_AUTOMAC_20, MSG_AUTOMAC_16, 5, 7)!=KEY_PAUSE) // VER REINTENTO
												//	 cleanBox();
												//}
												}
												else //5.99Q
												{
													TRACE(DEBUG_CRITICAL,"Devuelve Core3 %d\n", retMac);
													ret = 5;
													regOK = 0;
													retMac = 0;
													break;
																										
												}
													
												}
															
											}
												
										                                            
                                            else
											{
												TRACE(DEBUG_CRITICAL, "RET 11111.22 %d\n", ret);
												int key = 1;
													TRACE(DEBUG_CRITICAL, "PETICION CORE4\n");
												  retMac=peticionCore(ftpServer, idMac, strNomServer, strIdService, strFTPmode, strIpFtp, strFtpPort, strUser, strPassw, strModeFtp, strIdioma, cnt);
												  TRACE(DEBUG_CRITICAL, "RETMAC1 ESSS %d\n", retMac);
												  if (retMac == 4)
												  {
													  ret = 0;
													  regOK = 0;
													  retMac = 0;
													  strncpy(nSerie, idMac, strlen(idMac));
													  strncpy(modeFtp, strFTPmode, strlen(strFTPmode));
													  TRACE(DEBUG_CRITICAL, "nSerie %s\n", nSerie);
													  TRACE(DEBUG_CRITICAL, "modeFtp %s\n", nSerie);
												  }
												  else if(retMac)
												  {TRACE(DEBUG_CRITICAL,"Devuelve cfmmmmmmmmm %d\n", retMac);
													    while(key)
														{//ver msg a mostrarrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrrr
														
															showMessage(-1, 0, " ", " ", 0, 4);
															//showMessage(-1, 0, MSG_AUTOMAC_21, " ", 2, 3);
															showMessage(-1, 0, " ", " ", 4, 6);
														
														if (showMessage(tty_fd, 1, MSG_AUTOMAC_20, MSG_AUTOMAC_16, 5, 7)!=KEY_MENU)//febrero 2013 cambio KEY_MENU por KEY_PAUSE
														{
															key=1;
															showMessage(-1, 0, MSG_AUTOMAC_1, " ",  0, 1);
															showMessage(-1, 0, MSG_AUTOMAC_4, MSG_REGOK_0,  2, 3);//5.99Q
															retMac=peticionCore(ftpServer, idMac, strNomServer, strIdService, strFTPmode, strIpFtp, strFtpPort, strUser, strPassw, strModeFtp, strIdioma, 0);
															TRACE(DEBUG_CRITICAL, "RETMAC2 ESSS %d\n", retMac);
														}
														else
														{
															while(retMac)
															{
															key=0;
															showMessage(-1, 0, " ", " ",  0, 1);
															ret = firstConfig(tty_fd, passwd, passwdA, passwdB, version, ftpServer, 128, udpServer, 128, nSerie, 128, clienteLocal, 128, clearConfigParser, parseConfigFile, modeFtp, 0);//5.99J
															TRACE(DEBUG_CRITICAL, "RET1 ESSS %d\n", ret);
															if(ret == 10)
															{
																
																showMessage(-1, 0, MSG_AUTOMAC_22, MSG_AUTOMAC_23, 0, 2);
																if (showMessage(tty_fd, 1, MSG_AUTOMAC_24, MSG_LIST_INFO_3, 3, 7)!=KEY_PAUSE)
																  cleanBox();
																else
																{
																	 if ((fp = fopen(BOOTFILE, "w"))!=NULL)
																	{
																		fsync(fileno(fp));
																		fclose(fp);
																	}
				                                                    
																	if (stat(CONNFILE, &st)==0) remove(CONNFILE);
				                                                    
																	pthread_mutex_lock(&connectedBoxLock);
																	connectedBox = 0;
																	pthread_mutex_unlock(&connectedBoxLock);
																	regOK = 1;
																	modeLCD = 0;
																	remove(AUTO_CNF_FILE);
																	break;
																	
																}
															}

															showMessage(-1, 0, " ", " ",  0, 1);
															showMessage(-1, 0, " ", " ",  4, 5);
															showMessage(-1, 0, " ", " ",  6, 7);
															showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17,  2, 3);
															strncpy(idMac, nSerie, strlen(nSerie));
															idMac[6] = '\0';
															TRACE(DEBUG_CRITICAL, "numero de SERIEEEEEE %s\n", idMac);
															strncpy(strIdService, clienteLocal, strlen(clienteLocal));
															strIdService[14] = '\0';
															TRACE(DEBUG_CRITICAL, "numero de sERVICIO %s\n", strIdService);
															TRACE(DEBUG_CRITICAL, "PETICION CORE5\n");
															retMac=peticionCore(ftpServer, idMac, strNomServer, strIdService, strFTPmode, strIpFtp, strFtpPort, strUser, strPassw, strModeFtp, strIdioma, 3);
															TRACE(DEBUG_CRITICAL, "RETMAC3 ESSS %d\n", retMac);
															TRACE(DEBUG_CRITICAL,"Devuelve cfmmmmmmmmm2 %d\n", retMac);
															if (retMac == 0)
															{
																//6.00F plat 888
																TRACE(DEBUG_CRITICAL, "CFM CORRECTO VOY MODO CFM\n");
																ret = 5;
																break;
															}

															//5.99W Plat 659
															TRACE(DEBUG_CRITICAL,"Devuelve connectedBox %d\n", connectedBox);
															if(connectedBox == 2)
															{
																int retRTB;
																desconectaPPP();
																if (estaPPPConectado())
																{
																	showMessage(-1, 0, "            UDP REGISTER", " ", 1, 2);
																	showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17, 3, 4);
																	TRACE(DEBUG_CRITICAL, "RTBBBBBBBB2\n");
																	ret = 0;
																	regOK = 0;
																	retMac = 0;
																	break;

																}
																else
																{
																	pthread_mutex_lock(&logConnLock);
																	logConnection = 1;
																	pthread_mutex_unlock(&logConnLock);
																	showMessage(-1, 0, " ", " ", 1, 2);
																	
																	retRTB = conectaPPP(3, 4);
																	
																	while(retRTB != PPP_CONNECTED)
																	{
																		//febrero 2013 cambio KEY_MENU por KEY_PAUSE
																		if(showMessage(tty_fd, 1, MSG_MENU_REIN, MSG_PAUSA_CAM, 3, 4) != KEY_PAUSE)
																		{
																			connectedBox == 0;
																			break;
																		}
																		else
																		{//pulsamos reintentar
																			showMessage(-1, 0, " ", " ", 1, 2);
																			retRTB = conectaPPP(3, 4);
																			if(retRTB == PPP_CONNECTED)
																			{
																				break;
																			}
																		}
																	}
																	if(retRTB == PPP_CONNECTED)
																	{
																		showMessage(-1, 0, "            UDP REGISTER", " ", 1, 2);
																		showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17, 3, 4);
																		TRACE(DEBUG_CRITICAL, "RTBBBBBBBB2\n");
																		ret = 0;
																		regOK = 0;
																		retMac = 0;
																		break;
																	}
																	pthread_mutex_lock(&logConnLock);
																	logConnection = 0;
																	pthread_mutex_unlock(&logConnLock);
																}
															}
															//5.99X plat 694
															else
															{
																showMessage(-1, 0, "            UDP REGISTER", " ", 1, 2);
																showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17, 3, 4);
																TRACE(DEBUG_CRITICAL, "UDP REGISTERRRRRRR\n");
																ret = 0;
																regOK = 0;
																retMac = 0;
																break;

															}
															/*else
															{
															showMessage(-1, 0, " ", " ", 0, 2);
															showMessage(-1, 0, MSG_INST_0, " ", 4, 6);
															TRACE(DEBUG_CRITICAL, "PREGUNTA REINTENTO 2\n");
															if (showMessage(tty_fd, 1, MSG_AUTOMAC_20, MSG_AUTOMAC_16, 5, 7)!=KEY_PAUSE)
																 cleanBox();
															}*/
															}
															
														}
												        //retMac=peticionCore(ftpServer, idMac, strNomServer, strIdService, strFTPmode, strIpFtp, strFtpPort, strUser, strPassw, strModeFtp, strIdioma, cnt);
														if(retMac==0)
															break;
														}
												  }

                                            }
                                        }
#endif
                                        /*Se ha cambiado el punto de inicio del bucle para que no sea necesario introducir de nuevo todos
                                         los parámetros en caso de problemas durante el registro. Cambios realizados por cec*/
                                        if(!regOK)
										{
                                        for (;;)
										{
                                            if (ret != 5)
                                            {
												TRACE(DEBUG_CRITICAL, "RET 66666 %d\n", ret);
												strncpy(clienteLocal, strIdService, 128);
                                                //strncpy(clienteLocal2, clienteLocalorig, 128);
                                                haveOrdFile = 0;
                                                lineCounter = 0;
                                                regOK = 0;
                                                tipo_error = 0;
                                                //5.99m
												showMessage(-1, 0, " ", " ", 0, 1);
												showMessage(-1, 0, " ", " ", 4, 5);
												
												showMessage(-1, 0, " ", " ",  6, 7);
                                                showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17, 2, 3);//5.99M
												//showMessage(-1, 0, "", MSG_AUTOMAC_11, 6, 7);
												strcpy(ftpServerNew, ftpServer);//6.00F plat 888
                                                snprintf(ftpServer, 128, "%s:21", ftpServer);
                                                
                                                strncpy(r1, &clienteLocal[0], 5);
                                                r1[5]='\0';
                                                strncpy(r2, &clienteLocal[5], 5);
                                                r2[5]='\0';
												TRACE(DEBUG_CRITICAL, "RET 66666 strlen %d\n", strlen(clienteLocal));
												if (strlen(clienteLocal) == 13)
												{
													strncpy(r4, &clienteLocal[10], 4);
													r3[0] = '0';
													strcat(r3, r4);
													TRACE(DEBUG_CRITICAL, "R3 cliente %s\n", r3);
													r3[4] = '\0';
													strcpy(strIdServiceNew, r1);
													strcat(strIdServiceNew, r2);
													strcat(strIdServiceNew, r3);
													TRACE(DEBUG_CRITICAL, "R3 strIdServiceNew %s\n", strIdServiceNew);
													strncpy(clienteLocal, strIdServiceNew, 128);
													TRACE(DEBUG_CRITICAL, "R3 clienteLocal %s\n", clienteLocal);


												}
												else
												{
													strncpy(r3, &clienteLocal[10], 4);
													r3[4] = '\0';
													strcpy(strIdServiceNew, strIdService);
													TRACE(DEBUG_CRITICAL, "R3 strIdServiceNew %s\n", strIdServiceNew);

												}
                                                
                                                if (ret == 1)
                                                {
                                                    if ((fp = fopen(BOOTFILE, "w"))!=NULL)
                                                    {
                                                        fsync(fileno(fp));
                                                        fclose(fp);
                                                    }
                                                    
                                                    if (stat(CONNFILE, &st)==0) remove(CONNFILE);
                                                    
                                                    pthread_mutex_lock(&connectedBoxLock);
                                                    connectedBox = 0;
                                                    pthread_mutex_unlock(&connectedBoxLock);
                                                    //showMessage(tty_fd, 1, MSG_REGOK_0, MSG_TECLA_CONF, 3, 4);
													showMessage(-1, 0, MSG_REGOK_0, MSG_REGOK_1, 1, 2);//5.99M
													modeLCD = 0;
                                                    break;
                                                }
                                                else if ((strcmp(ftpServer, "0.0.0.0")==0)||(strcmp(udpServer, "0.0.0.0")==0))
                                                {
													TRACE(DEBUG_CRITICAL, "000000\n");
                                                }
                                                else if (ret == 0)
                                                {
                                                    if ((fp = fopen(CONNFILE, "w"))!=NULL)
                                                    {
                                                        fsync(fileno(fp));
                                                        fclose(fp);
                                                    }
                                                    //5.99W Plat 659
													TRACE(DEBUG_CRITICAL,"Devuelve connectedBoxUDP %d\n", connectedBox);
													TRACE(DEBUG_CRITICAL, "RET 7777777 %d\n", retMac);
													if (connectedBox !=2)
													{
                                                    pthread_mutex_lock(&connectedBoxLock);
                                                    connectedBox = 1;
                                                    pthread_mutex_unlock(&connectedBoxLock);
													}
                                                    TRACE(DEBUG_CRITICAL,"Devuelve connectedBoxUDP2 %d\n", connectedBox);
                                                    TRACE(DEBUG_CRITICAL,"Antes de mandar trama UDP de conexion\n");
                                                    //pthread_mutex_lock(&iniFileAccessLock);
                                                    //TRACE(DEBUG_CRITICAL,"Despues lock iniFileAccesLock");
                                                    
                                                    //sendConexion(udpServer, nSerie);
                                                    //sendConexion(udpServer, nSerie, "Conexion_NORMAL");//6.00 PLAT 293
                                                    //TRACE(DEBUG_CRITICAL,"Mandada trama UDP de conexion");
                                                    //
                                                    ////Se pasa NULL a la funcion sendRegister ya que tenemos el gethostbyname hecho del sendConexion (cec 13/12/04)
                                                    ////sendRegister(udpServer, nSerie, clienteLocal, getControlCode(((atol(r1)%23 * 20) + (atol(r2)%23 * 18) + (atol(r3)%23)%23))); 
                                                    //sendRegister(NULL, nSerie, clienteLocal, getControlCode(((atol(r1)%23 * 20) + (atol(r2)%23 * 18) + (atol(r3)%23)%23)), modeFtp);//MB Noviembre 2011 modo ftp
                                                    //memset(tmpCL, '\0', 128);
                                                    //for(i=0;i<strlen(clienteLocal);i++)
                                                    //{
                                                    //    strncpy(&digit[0], &clienteLocal[i], 1);
                                                    //    digit[1] = '\0';
                                                    //    tmp = atoi(digit);
                                                    //    if (tmp!=0) tmp = 10 - tmp;
                                                    //    sprintf(tmpCL, "%s%d", tmpCL, tmp);
                                                    //}
                                                    //strncpy(&clienteLocal[0], &tmpCL[0], strlen(tmpCL));
                                                    //
                                                    //strncpy(r1, &clienteLocal[0], 5);
                                                    //r1[5]='\0'; 
                                                    //strncpy(r2, &clienteLocal[5], 5);
                                                    //r2[5]='\0';
                                                    //strncpy(r3, &clienteLocal[10], 4);
                                                    //r3[4]='\0';
                                                    //
                                                    //sleep(FTPWAITTIME);
                                                    
                                                    //MB Noviembre 2011
                                                    
													////5.99M
             //                                       registroCfm(ftpServer, idMac, strIdService);

													//////Plat 659 5.99W
													////int regCfm = 0;
													////TRACE(DEBUG_CRITICAL,"Devuelve connectedBox33 %d\n", connectedBox);
													////if(connectedBox == 2)
													////{
													////	regCfm = 1;
													////}
													////else
													////{
													////	regCfm = registroCfm(ftpServerNew, idMac, strIdService); //6.00F plat 888
													////	switch (regCfm)
													////	{
													////		
													////	case 1:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_MACERROR_0, MSG_WAIT, 3, 4);//6.00F plat 888
													////		//Equipo ya registrado
													////		break;
													////	case 2:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_MACERROR_1, MSG_WAIT, 3, 4);
													////		//No existe MAC
													////		break;
													////	case 3:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_MACERROR_2, MSG_WAIT, 3, 4);
													////		//Numero de serie erroneo
													////		break;
													////	case 4:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_RED_ERR_7, MSG_WAIT, 3, 4);
													////		break;
													////	case 5:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_CON_ERR_8, MSG_WAIT, 3, 4);
													////		//Firewall
													////		break;
													////	case 6:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_CON_ERR_7, MSG_WAIT, 3, 4);
													////		//Puerto
													////		break;
													////	case 7:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_CON_ERR_3, MSG_WAIT, 3, 4);
													////		//Cable de Red
													////		break;
													////	case 8:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_CON_ERR_3, MSG_WAIT, 3, 4);
													////		//Imposible conectar
													////		break;
													////	case 9:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_RED_ERR_7, MSG_WAIT, 3, 4);
													////		break;
													////	case 10:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_NO_EXISTE, MSG_WAIT, 3, 4);
													////		//No existe fichero
													////		break;
													////	
													////	case 13:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_MACERROR_8, MSG_WAIT, 3, 4);
													////		//NO EXISTE CONTRATO
													////		break;
													////	case 14:
													////		showMessage(-1, 0, MSG_ERRORSDK, MSG_MACERROR_8, 1, 2);
													////		showMessage(-1, 0, MSG_MACERROR_4, MSG_WAIT, 3, 4);
													////		//NO EXISTE ID servicio
													////		break;
													////	case 15:
													////		showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////		showMessage(-1, 0, MSG_RED_ERR_1, MSG_WAIT, 3, 4);
													////		//NO EXISTE IP CFM
													////		break;
													////	case 16: //5.99R
													////			 /*showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
													////			 showMessage(-1, 0, MSG_RED_ERR_1, MSG_WAIT, 3, 4);
													////			 sleep(5);  */
													////			 //NO EXISTE IP CFM
													////		break;
													////	default:
													////		showMessage(-1, 0, MSG_BADREG_0, MSG_WAIT, 3, 4);
													////		break;
													////	}
													////	regCfm = 0;
													////	if (showMessage(tty_fd, 1, MSG_AUTOMAC_20, MSG_AUTOMAC_16, 6, 7) != KEY_PAUSE)
													////		cleanBox();
													////	else
													////		cleanBox();
													////}
													
													if(1)
													{
														TRACE(DEBUG_CRITICAL,"Intentamos registor UDP1\n");														
														TRACE(DEBUG_CRITICAL,"Mandada trama UDP de conexion para registroooo\n");
														sendConexion(udpServer, nSerie, "Conexion_NORMAL");//6.00 PLAT 293
														//Se pasa NULL a la funcion sendRegister ya que tenemos el gethostbyname hecho del sendConexion (cec 13/12/04)
														//sendRegister(udpServer, nSerie, clienteLocal, getControlCode(((atol(r1)%23 * 20) + (atol(r2)%23 * 18) + (atol(r3)%23)%23))); 
														TRACE(DEBUG_CRITICAL, "Antes register2: S%s L%s M%s  \n",nSerie, strIdServiceNew, modeFtp);
														//sendRegister(NULL, nSerie, strIdService, getControlCode(((atol(r1)%23 * 20) + (atol(r2)%23 * 18) + (atol(r3)%23)%23)), modeFtp);//MB Noviembre 2011 modo ftp
														//6.00G
														TRACE(DEBUG_CRITICAL, "RET ftpnewww %s\n", ftpServerNew);
														sendRegister(ftpServerNew, nSerie, strIdServiceNew, getControlCode(((atol(r1) % 23 * 20) + (atol(r2) % 23 * 18) + (atol(r3) % 23) % 23)), modeFtp);
														memset(tmpCL, '\0', 128);
														for(i=0;i<strlen(clienteLocal);i++)
														{
															strncpy(&digit[0], &clienteLocal[i], 1);
															digit[1] = '\0';
															tmp = atoi(digit);
															if (tmp!=0) tmp = 10 - tmp;
															sprintf(tmpCL, "%s%d", tmpCL, tmp);
														}
														strncpy(&clienteLocal[0], &tmpCL[0], strlen(tmpCL));
	                                                    
														strncpy(r1, &clienteLocal[0], 5);
														r1[5]='\0'; 
														strncpy(r2, &clienteLocal[5], 5);
														r2[5]='\0';
														strncpy(r3, &clienteLocal[10], 4);
														r3[4]='\0';
	                                                    
														sleep(FTPWAITTIME);
	                                                    

													}


                                                    fp = fopen(MODEFTP, "r");
                                                    if(fp != NULL){
                                                        fscanf(fp, "MODE=%s\n", modeFtp);
                                                    }
                                                    fclose(fp);
                                                    TRACE(DEBUG_CRITICAL, "El modo FTP es %s\n", modeFtp);

													
                                                    sleep(5);
                                                    if (ftpConnect(ftpServer))
                                                    {
                                                        TRACE(DEBUG_CRITICAL, "configureBox: Despues del ftpConnect\n");
                                                        strncpy(tmpStr, config[49], 128);//MB Septiembre 2011 token
                                                        TRACE(DEBUG_CRITICAL, "configureBox: Despues del strncpy\n");
                                                        CaesarDecrypt(tmpStr, 1);//MB Enero 2012
                                                        TRACE(DEBUG_CRITICAL, "configureBox: Despues caesardecrypt\n");
														TRACE(DEBUG_CRITICAL, "USUARIO Y CLAVE 11: %s %s %s\n",config[48], config[49], tmpStr);
                                                        if (FtpLogin(config[48], tmpStr, netBuf))//MB Septiembre 2011 token
                                                        {
                                                            TRACE(DEBUG_CRITICAL, "configureBox: Depues del login\n");
                                                            fixPath(config[10], tmpPath);
                                                            
                                                            if (FtpChdir(tmpPath, netBuf))
                                                            {
                                                                snprintf(tmpStrB, 128, "%s.ord", nSerie);
                                                                snprintf(tmpStr, 128, "%s%s.ord", ordDir, nSerie);
                                                                TRACE(DEBUG_CRITICAL, "SERIE PETICION: %s \n",nSerie);
                                                                if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
                                                                {
                                                                    //MB Noviembre 2011
                                                                    if (strcmp(modeFtp,"P")==0)
                                                                    {
                                                                        FtpOptions(1, 1, netBuf);
                                                                    }
                                                                    if (FtpGet(tmpStr, tmpStrB, FTPLIB_TEXT, netBuf))
																	{
																		haveOrdFile = 1;
																		TRACE(DEBUG_CRITICAL, "SERIE PETICION haveOrdFile: %d \n", haveOrdFile);
																	}
																	else//Marzo 2013 probamos con el otro modo
																	{
																		ftpDisconnect();
																		tipo_error = 1;
																		//strncpy(clienteLocal, clienteLocal2, 128);
																		strncpy(clienteLocal, strIdService, 128);
																		strncpy(r1, &clienteLocal[0], 5);
																		r1[5]='\0';
																		strncpy(r2, &clienteLocal[5], 5);
																		r2[5]='\0';
																		strncpy(r3, &clienteLocal[10], 4);
																		r3[4]='\0';
																		if (strcmp(modeFtp,"A")==0)
																		{																			
																			strcpy(modeFtp, "A");
																		}
																		else if (!estaPPPConectado())
																		{
																			strcpy(modeFtp, "A");
																		}
																		else
																		{
																			strcpy(modeFtp, "P");
																		}
																		TRACE(DEBUG_CRITICAL, "RET ftpnewww 888888\n");
																		sendRegister(NULL, nSerie, strIdService, getControlCode(((atol(r1)%23 * 20) + (atol(r2)%23 * 18) + (atol(r3)%23)%23)), modeFtp);
																		memset(tmpCL, '\0', 128);
																		for(i=0;i<strlen(clienteLocal);i++)
																		{
																			strncpy(&digit[0], &clienteLocal[i], 1);
																			digit[1] = '\0';
																			tmp = atoi(digit);
																			if (tmp!=0) tmp = 10 - tmp;
																			sprintf(tmpCL, "%s%d", tmpCL, tmp);
																		}
																		strncpy(&clienteLocal[0], &tmpCL[0], strlen(tmpCL));
					                                                    
																		strncpy(r1, &clienteLocal[0], 5);
																		r1[5]='\0'; 
																		strncpy(r2, &clienteLocal[5], 5);
																		r2[5]='\0';
																		strncpy(r3, &clienteLocal[10], 4);
																		r3[4]='\0';
					                                                    
																		sleep(FTPWAITTIME);
																		if (ftpConnect(ftpServer))
																		{
																			TRACE(DEBUG_CRITICAL, "configureBox: Despues del ftpConnect\n");
																			strncpy(tmpStr, config[49], 128);//MB Septiembre 2011 token
																			TRACE(DEBUG_CRITICAL, "configureBox: Despues del strncpy\n");
																			CaesarDecrypt(tmpStr, 1);//MB Enero 2012
																			TRACE(DEBUG_CRITICAL, "configureBox: Despues caesardecrypt\n");
																			TRACE(DEBUG_CRITICAL, "USUARIO Y CLAVE12: %s %s %s\n",config[48], config[49], tmpStr);
																			if (FtpLogin(config[48], tmpStr, netBuf))//MB Septiembre 2011 token
																			{
																				TRACE(DEBUG_CRITICAL, "configureBox: Depues del login\n");
																				fixPath(config[10], tmpPath);
					                                                            
																				if (FtpChdir(tmpPath, netBuf))
																				{
																					TRACE(DEBUG_CRITICAL, "SERIE PETICION2: %s \n",nSerie);
																					snprintf(tmpStrB, 128, "%s.ord", nSerie);
																					snprintf(tmpStr, 128, "%s%s.ord", ordDir, nSerie);
					                                                                
																					if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
																					{
																						//MB Noviembre 2011
																						if (strcmp(modeFtp,"P")==0)
																						{
																							FtpOptions(1, 1, netBuf);
																						}
																						if (FtpGet(tmpStr, tmpStrB, FTPLIB_TEXT, netBuf))
																						{
																							haveOrdFile = 1;
																							tipo_error = 0;
																						}
																						else
																						 tipo_error = 1;
																					}
																					else tipo_error = 2;
																				}
																				else tipo_error = 3;
																			}
																			else tipo_error = 4;
																		}
																	}
																}
                                                                else tipo_error = 2;
                                                            }
                                                            else tipo_error = 3;
                                                        }
                                                        else tipo_error = 4;
                                                        TRACE(DEBUG_CRITICAL, "configureBox: Despues bloque ftpLogin\n");
                                                        ftpDisconnect();
													}
													
                                                    else tipo_error = 5;
                                                    
                                                    if (haveOrdFile)
                                                    {
														TRACE(DEBUG_CRITICAL, "Antes register5 tmpStr:%s  \n", tmpStr);
                                                        if ((fp = fopen(tmpStr, "r"))!=NULL)
                                                        {
                                                            
															TRACE(DEBUG_CRITICAL, "Antes register5: S%s L%s CL%s M%s  \n",nSerie, strIdService, clienteLocal, modeFtp);
																						
															snprintf(pattern, 128, "REGISTER#%s#%c#%s#%c#", nSerie, getControlCode(atol(nSerie)), clienteLocal,
                                                                     getControlCode(((atol(r1)%23 * 20) + (atol(r2)%23 * 18) + (atol(r3)%23)%23)));
															TRACE(DEBUG_CRITICAL, "Antes register5 patternr:%s  \n", pattern);
                                                            while(readLine(fp, lineBuffer, &lineCounter, NULL)>0)
                                                            {
																TRACE(DEBUG_CRITICAL, "Antes register888  \n");
                                                                if (strstr(lineBuffer, pattern)!=NULL)
                                                                {
																	TRACE(DEBUG_CRITICAL, "Antes register888  \n");
                                                                    regOK = 1;
                                                                    //Se pasa NULL a la funcion sendRegister ya que tenemos el gethostbyname hecho del sendConexion (cec 13/12/04)
                                                                    //pthread_mutex_lock(&iniFileAccessLock);
                                                                    sendDesconex(NULL, nSerie);
                                                                    /*if ((aux = fopen(BOOTFILE, "w"))!=NULL)
                                                                    {
                                                                        fsync(fileno(aux));
                                                                        fclose(aux);
                                                                    }*/
                                                                    if(estaPPPConectado()){	
																		if(connectedBox3G == 1)
																		{
																			pthread_mutex_lock(&connectedBoxLock);
																			connectedBox = 4;
																			pthread_mutex_unlock(&connectedBoxLock);

																		}
																		else
																		{
																			aux = fopen(PPP_BOX, "w");
																			if(aux) fclose(aux);
																			pthread_mutex_lock(&connectedBoxLock);
																			connectedBox = 2;
																			pthread_mutex_unlock(&connectedBoxLock);
																		}
                                                                    }
                                                                    break;
                                                                }
                                                            }
                                                            if (!regOK)
															{
																dir = opendir(ordDir);
																while( (d = readdir(dir)) != NULL)
																{
																	sprintf(buf,"%s%s",ordDir,d->d_name);
																	printf("%s \n", buf);
																	remove(buf);
																}
																tipo_error = 6;
															}
                                                            
                                                            fclose(fp);
                                                        }
                                                    }
                                                    
                                                    if (regOK)
                                                    {
                                                        TRACE(DEBUG_CRITICAL, "processOrdFile222: idddddd%c \n", idMac);
                                                        if (!processOrdFile(tmpStr, ftpServer, udpServer, nSerie))
														{
                                                            synchronizeDate();//MB Marzo 2011 para actualizar hora en el registro
                                                            /*if (estaPPPConectado()){
                                                                TRACE(DEBUG_CRITICAL, "Desconectando en la linea 7798\n");
                                                                desconectaPPP();
                                                            }*/
                                                            
                                                            if( stat(CFGFILE, &st) == 0 ){ //se descargo el fichero INI	
																//Marzo 2013 para que solo cree el archivo de arranque si el registro es correcto
																if ((fp = fopen(BOOTFILE, "w"))!=NULL)
																{
																	fsync(fileno(fp));
																	fclose(fp);
																}
																if (estaPPPConectado()){
																	TRACE(DEBUG_CRITICAL, "Desconectando en la linea 7798\n");
																	desconectaPPP();
																}
																remove(AUTO_CNF_FILE);
                                                                //showMessage(tty_fd, 1, MSG_REGOK_0, MSG_TECLA_CONF, 3, 4);
																//5.99M
																//Lamar a wifi desde aqui en modo registro cuando devuelva 
																if(!connectedWifi)//5.99Q llamar solo si no lo hemos registrado por wifi
																{
																if(YX_API_WIFI_Set_DevName("rausb0") == 0 )
																{
																	showMessage(-1, 0, " ", " ", 0, 1);
																	showMessage(-1, 0, MSG_AUTOMAC_14, MSG_AUTOMAC_15, 2, 3);
																	
																	if (showMessage(tty_fd, 1, " ", MSG_AUTOMAC_16, 5, 6)==KEY_PAUSE)
																	{
																		showMessage(-1, 0, " ", " ", 0, 2);
																		showMessage(-1, 0, MSG_WIFI_3, MSG_WIFI_4, 0, 1);
																		showMessage(-1, 0, MSG_WAIT, " ", 3, 4);
																		showMessage(-1, 0, " ", " ", 5, 6);
																		//5.99 W
																		if(connectedBox == 2)
																		{
																			connectedBox == 0;
																			TRACE(DEBUG_CRITICAL,"connectedBox chg22 %d", retMac);
																		}
																		tipo_error=scanWifi(tty_fd);
																		if(!tipo_error){
																		showMessage(-1, 0, " ", " ",  0, 1);
																		showMessage(-1, 0, " ", " ",  4, 5);
																		showMessage(-1, 0, " ", " ",  6, 7);
																		showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17, 2, 3);
																		sleep(5);
																		}
																		showMessage(-1, 0, " ", " ",  6, 7);
																	}
																	else
																	{
																		showMessage(-1, 0, " ", MSG_WIFI_5, 2, 3);
																		showMessage(-1, 0, " ", " ", 0, 5);
																		showMessage(tty_fd, 1, " ", MSG_PRESS_KEY, 4, 6);
																		 

																	}
																}
																}
																
															
															showMessage(-1, 0, " ", " ", 0, 1);																
															showMessage(-1, 0, MSG_REGOK_0, MSG_REGOK_1, 2, 3);
															showMessage(-1, 0, MSG_REGOK_2, "", 4, 5);

															sleep(5);
															showMessage(-1, 0, " ", " ", 2, 3);
															showMessage(-1, 0, " ", " ", 4, 5);

																modeLCD = 0;
                                                                break;
                                                            }
                                                            else{
                                                                TRACE(DEBUG_CRITICAL, "El registro fue bien, pero la caja no se descargo ningun INI");
                                                                regOK = 0;
                                                                tipo_error = 3;
																remove(BOOTFILE);//Marzo 2013
                                                            }
                                                        }
                                                    }
                                                    
                                                    /*Añadido para que el registro se reintente en caso de que se pulse menu cuando ha habido errores. Realizado por cec*/
                                                    switch(tipo_error)
                                                    {
														//febrero 2013 cambio KEY_MENU por KEY_PAUSE
                                                        case 1: if (showMessage(tty_fd, 1, MSG_CON_ERR_4, MSG_BADREG_1, 3, 4)!=KEY_PAUSE) cleanBox();
                                                            break;
                                                        case 2:if (showMessage(tty_fd, 1, MSG_NO_EXISTE, MSG_BADREG_1, 3, 4)!=KEY_PAUSE) cleanBox();
                                                            break;
                                                        case 3:if (showMessage(tty_fd, 1, MSG_NO_EXISTE_1, MSG_BADREG_1, 3, 4)!=KEY_PAUSE) cleanBox();
                                                            break;
                                                        case 4: if (showMessage(tty_fd, 1, MSG_RTB_ERR1, MSG_BADREG_1, 3, 4)!=KEY_PAUSE) cleanBox();
                                                            break;
                                                        case 5: if (showMessage(tty_fd, 1, MSG_CON_ERR_3, MSG_BADREG_1, 3, 4)!=KEY_PAUSE) cleanBox();
                                                            break;
                                                        case 6: if (showMessage(tty_fd, 1, MSG_DATA_ERR, MSG_BADREG_1, 3, 4)!=KEY_PAUSE) cleanBox();
                                                            break;
                                                        default: if (showMessage(tty_fd, 1, MSG_BADREG_0, MSG_BADREG_1, 3, 4)!=KEY_PAUSE) cleanBox();
                                                            break;
                                                    }
                                                }
											}
#ifdef YUXING
                                            else if (ret == 5)
                                            {
                                                if ((fp = fopen(CONNFILE, "w"))!=NULL)
                                                {
                                                    fsync(fileno(fp));
                                                    fclose(fp);
                                                }
												TRACE(DEBUG_CRITICAL, "RET 9999 \n");
                                                pthread_mutex_lock(&connectedBoxLock);
                                                connectedBox = 1;
                                                pthread_mutex_unlock(&connectedBoxLock);

                                                 fp = fopen(MODEFTP, "r");
                                                    if(fp != NULL){
                                                        fscanf(fp, "MODE=%s\n", modeFtp);
                                                    }
                                                    fclose(fp);
                                                    TRACE(DEBUG_CRITICAL, "El modo FTP es %s \n", modeFtp);
													if (estaPPPConectado())
													{
														strcpy(modeFtp, "A");
														TRACE(DEBUG_CRITICAL, "RTB El modo FTP cambia a %s \n", modeFtp);
													}
												sleep(10); //6.00F plat 888
                                                if (ftpConnect(ftpServer))
												{
                                                    TRACE(DEBUG_CRITICAL, "configureBox: Despues caesardecrypt\n");
													TRACE(DEBUG_CRITICAL, "FTP ORD1\n");
													strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
													CaesarDecrypt(tmpStrA, 1);
													TRACE(DEBUG_CRITICAL, "USUARIO Y CLAVE: %s %s %s\n",config[48], config[49], tmpStr);
                                                    if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
                                                    {
                                                        TRACE(DEBUG_CRITICAL, "configureBox: Depues del login\n");
                                                        
                                                        if (FtpChdir("./HMSIP2/ord/", netBuf))
                                                        {
															
															TRACE(DEBUG_CRITICAL, "SERIE PETICION3: %s \n",idMac);
                                                            snprintf(tmpStrB, 128, "%s.ord", idMac);
                                                            snprintf(tmpStr, 128, "%s%s.ord", ordDir, idMac);
                                                            
                                                            if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
                                                            {
																TRACE(DEBUG_CRITICAL, "FTP ORD1 size\n");
																if (strcmp(modeFtp,"P")==0)
                                                                {
                                                                        FtpOptions(1, 1, netBuf);
                                                                }
                                                                if (FtpGet(tmpStr, tmpStrB, FTPLIB_TEXT, netBuf))
																{
																	haveOrdFile = 1;
																}
													                                                         	
															} //6.00F plat 888
															else 
															{
																TRACE(DEBUG_CRITICAL, "FTP ORD2\n");
																TRACE(DEBUG_CRITICAL, "connectedBox es %d\n", connectedBox);
																tipo_error = 2;
																sleep(10);
																tipo_error = ConFtpReintento(ftpServer, idMac, modeFtp, tmpStr);
																TRACE(DEBUG_CRITICAL, "FTP ORD2 tipo error %d\n", tipo_error);
																if (tipo_error == 0)
																{
																	haveOrdFile = 1;
																}
																else
																{
																	if (strcmp(modeFtp, "P") == 0)
																	{
																		strcpy(modeFtp, "A");
																	}
																	else
																	{
																		strcpy(modeFtp, "P");
																	}
																	TRACE(DEBUG_CRITICAL, "FTP ORD3\n");
																	sleep(10);
																	tipo_error = ConFtpReintento(ftpServer, idMac, modeFtp, tmpStr);
																	TRACE(DEBUG_CRITICAL, "FTP ORD3 tipo error %d\n", tipo_error);
																	if (tipo_error == 0)
																	{
																		haveOrdFile = 1;
																	}
																	else
																	{
																		TRACE(DEBUG_CRITICAL, "FTP ORD4\n");
																		sleep(10);
																		tipo_error = ConFtpReintento(ftpServer, idMac, modeFtp, tmpStr);
																		TRACE(DEBUG_CRITICAL, "FTP ORD4 tipo error %d\n", tipo_error);
																		if (tipo_error == 0)
																		{
																			haveOrdFile = 1;
																		}
																	}
																}

															}
                                                        }
                                                        else tipo_error = 3;
                                                    }
                                                    else tipo_error = 4;
                                                    TRACE(DEBUG_CRITICAL, "configureBox: Despues bloque ftpLogin\n");
                                                    ftpDisconnect();
													TRACE(DEBUG_CRITICAL, "processOrdFile1: idddddd%s \n", idMac);
													if (haveOrdFile)
													{
														TRACE(DEBUG_CRITICAL, "RET 10000 \n");
                                                    if (!processOrdFile(tmpStr, ftpServer, udpServer, idMac))
													{
                                                        synchronizeDate();//MB Marzo 2011 para actualizar hora en el registro
                                                        if( stat(CFGFILE, &st) == 0 )
                                                        { //se descargo el fichero INI					  
                                                           // showMessage(tty_fd, 1, MSG_REGOK_0, MSG_TECLA_CONF, 3, 4);
															modeLCD = 0;
                                                            if ((fp = fopen(BOOTFILE, "w"))!=NULL)
                                                            {
                                                                fsync(fileno(fp));
                                                                fclose(fp);
                                                            }
															remove(AUTO_CNF_FILE);
															//5.99M
															//Lamar a wifi desde aqui en modo registro cuando devuelva 
															if(!connectedWifi)//5.99Q llamar solo si no lo hemos registrado por wifi
															{
																TRACE(DEBUG_CRITICAL, "RET 11111 \n");
																if(YX_API_WIFI_Set_DevName("rausb0") == 0 )
																{
																	
																	showMessage(-1, 0, " ", " ", 0, 1);
																	showMessage(-1, 0, MSG_AUTOMAC_14, MSG_AUTOMAC_15, 2, 3);
													
																	if (showMessage(tty_fd, 1, " ", MSG_AUTOMAC_16, 5, 6)==KEY_PAUSE)
																	{
																		showMessage(-1, 0, " ", " ", 0, 2);
																		showMessage(-1, 0, MSG_WIFI_3, MSG_WIFI_4, 0, 1);
																		showMessage(-1, 0, MSG_WAIT, " ", 3, 4);
																		showMessage(-1, 0, " ", " ", 5, 6);
																		//5.99 W
																		if(connectedBox == 2)
																		{
																			connectedBox == 0;
																			TRACE(DEBUG_CRITICAL,"connectedBox chg222 %d \n", retMac);
																		}
																		tipo_error=scanWifi(tty_fd);
																		if(!tipo_error){
																		showMessage(-1, 0, " ", " ",  0, 1);
																		showMessage(-1, 0, " ", " ",  4, 5);
																		showMessage(-1, 0, " ", " ",  6, 7);
																		showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_17, 2, 3);
																		sleep(5);
																		}
																		showMessage(-1, 0, " ", " ",  6, 7);
																	}
																	else
																	{
																		showMessage(-1, 0, " ", MSG_WIFI_5, 2, 3);
																		showMessage(-1, 0, " ", " ", 0, 5);
																		showMessage(tty_fd, 1, " ", MSG_PRESS_KEY, 4, 6);
																		 

																	}
																}
															}
														
															showMessage(-1, 0, " ", " ", 0, 1);																
															showMessage(-1, 0, MSG_REGOK_0, MSG_REGOK_1, 2, 3);
															showMessage(-1, 0, MSG_REGOK_2, " ", 4, 5);
															sleep(5);
															showMessage(-1, 0, " ", " ", 2, 3);
															showMessage(-1, 0, " ", " ", 4, 5);
															modeLCD = 0;
                                                            break;
														}
                                                        else
                                                        {
                                                            TRACE(DEBUG_CRITICAL, "El registro fue bien, pero la caja no se descargo ningun INI");
                                                            regOK = 0;
															remove(BOOTFILE);//Marzo 2013
                                                            //tipo_error = 2;
                                                        }
                                                    }
													}
                                                }
                                                else tipo_error = 5;
                                                
                                                
                                                /*Añadido para que el registro se reintente en caso de que se pulse menu cuando ha habido errores. Realizado por cec*/
												
												switch(tipo_error)
                                                {
													TRACE(DEBUG_CRITICAL, "TIPO ERROR ES %d \n", tipo_error);
                                                    case 1:
														showMessage(-1, 0, " ", MSG_ERRORSDK, 0, 1);
                                                        showMessage(-1, 0, MSG_CON_ERR_4, MSG_MACERROR_4, 2, 3);
                                                        if (showMessage(tty_fd, 1, MSG_MACERROR_4, MSG_LIST_INFO_4, 3, 6)!=KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE
                                                            cleanBox();
                                                        else
                                                            cleanBox();
                                                        break;
                                                    case 2:
														showMessage(-1, 0, " ", MSG_ERRORSDK, 0, 1);
                                                        showMessage(-1, 0, MSG_NO_EXISTE, MSG_MACERROR_4, 2, 3);
                                                        if (showMessage(tty_fd, 1, MSG_MACERROR_4, MSG_LIST_INFO_4, 3, 6)!=KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE
                                                            cleanBox();
                                                        else
                                                            cleanBox();
                                                        break;
                                                    case 3:
														showMessage(-1, 0, " ", MSG_ERRORSDK, 0, 1);
                                                        showMessage(-1, 0, MSG_NO_EXISTE_1, MSG_MACERROR_4, 2, 3);
                                                       
                                                        if (showMessage(tty_fd, 1, MSG_MACERROR_4, MSG_LIST_INFO_4, 3, 6)!=KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE
                                                            cleanBox();
                                                        else
                                                            cleanBox();
                                                        break;
                                                    case 4:
                                                        showMessage(-1, 0, " ", MSG_ERRORSDK, 0, 1);
														showMessage(-1, 0, MSG_RTB_ERR1, MSG_MACERROR_4, 2, 3);
                                                        
                                                        if (showMessage(tty_fd, 1, MSG_MACERROR_4, MSG_LIST_INFO_4, 3, 6)!=KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE
                                                            cleanBox();
                                                        else
                                                            cleanBox();
                                                        break;
                                                    case 5:
                                                        showMessage(-1, 0, " ", MSG_ERRORSDK, 0, 1);
														showMessage(-1, 0, MSG_CON_ERR_3, MSG_MACERROR_4, 2, 3);
                                                        
                                                        if (showMessage(tty_fd, 1, MSG_MACERROR_4, MSG_LIST_INFO_4, 3, 6)!=KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE
                                                            cleanBox();
                                                        else
                                                            cleanBox();
                                                        break;
                                                    case 6:
                                                        showMessage(-1, 0, " ", MSG_ERRORSDK, 0, 1);
														showMessage(-1, 0, MSG_DATA_ERR, MSG_MACERROR_4, 2, 3);
                                                       
                                                        if (showMessage(tty_fd, 1, MSG_MACERROR_4, MSG_LIST_INFO_4, 3, 6)!=KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE
                                                            cleanBox();
                                                        else
                                                            cleanBox();
                                                        break;
                                                    default:
                                                        showMessage(-1, 0, " ", MSG_ERRORSDK, 0, 1);
														showMessage(-1, 0, MSG_BADREG_0, MSG_MACERROR_4, 2, 3);
                                                        
                                                        if (showMessage(tty_fd, 1, MSG_MACERROR_4, MSG_LIST_INFO_4, 3, 6)!=KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE
                                                            cleanBox();
                                                        else
                                                            cleanBox();
                                                        break;
                                                }
                                            }
#endif
                                        }
										}
                                        
                                        registrando = 0;
                                    }
                                    

                                    
#ifdef YUXING
                                    
#define NETWORK_STATE_FILE "/root/CNF/netState"
                                    
#endif
                                    
                                    int checkNetworkConfig()
                                    {
                                        FILE *fp;
                                        int ethState = 0, lineCounter = 0;
                                        char lineBuffer[128];
                                        /*char *cmd[] = {"/bin/sh", "-c", "ifconfig > " NETWORK_STATE_FILE, NULL};*/
                                        
                                        //runCmd(cmd);

										char buf[128];
										snprintf(buf, 128, "ifconfig > /root/CNF/netState");
										if(yos_systemcall_runSystemCMD(buf,NULL)==0)
										{
                                        
											if ((fp=fopen(NETWORK_STATE_FILE, "r"))!=NULL)
											{
												while(readLine(fp, lineBuffer, &lineCounter, NULL)>0)
												{
													if ((strstr(lineBuffer, "eth0"))!=NULL)
													{
														ethState = 1;
														break;	  
													}
												}
												fclose(fp);
												remove(NETWORK_STATE_FILE);
											}
										}
                                        
                                        return ethState;
                                    }
                                    
                                    /****************************************************************/
                                    /*   Función para el menú de bloqueo de canales (cec - 9/2/05)  */
                                    /****************************************************************/
                                    
                                    void bloqueoCanales()
                                    {
                                        char buf[41], mensaje[40], key;
                                        int i=0, bExit=0, nRet, bExit2=0;
                                        
                                        getBlockChannels();
                                        
                                        while (!bExit)
                                        {
                                            strcpy(mensaje, MSG_ADMIN_MENU_5_1_1);
                                            if(canalesBloqueados[i].bloqueado) strcat(mensaje, "%hS2SN_");
                                            else strcat(mensaje, "%hN2NS_");
											//Marzo 2013 cambio mostrar nombre canal
											 if (channelNames)//By MB marzo 2009 para mostrar mensaje con nombres de canales
											 {
												 nRet = showMessageExt(tty_fd, -1, channelListNames[i], mensaje, 6, buf, 41, 5, 6);
						
											 }
											 else
											 {
												 nRet = showMessageExt(tty_fd, -1, canalesBloqueados[i].nombreCanal, mensaje, 6, buf, 41, 5, 6);
											 }
                                            //nRet = showMessageExt(tty_fd, -1, canalesBloqueados[i].nombreCanal, mensaje, 6, buf, 41, 5, 6);
                                            switch(nRet)
                                            {
                                                case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
                                                    if(buf[strlen(buf)-1] == 'S') {
                                                        canalesBloqueados[i].bloqueado = 1;
														TRACE(DEBUG_CRITICAL,"bloqueo DE CANAL MSG\n");
														//Marzo 2013 cambiamos de acanal si bloqueamos el actual
                                                        if (pthread_mutex_trylock(&chnFileAccessLock) == 0) {
															TRACE(DEBUG_CRITICAL,"bloqueo2 DE CANAL MSG\n");
                                                            pthread_mutex_unlock(&chnFileAccessLock);
															TRACE(DEBUG_CRITICAL,"bloqueo3 DE CANAL MSG\n");

                                                                showMessage(-1, 0, MSG_CAMBIO_0, MSG_WAIT, 5, 6);
																TRACE(DEBUG_CRITICAL,"CAMBIO DE CANAL MSG\n");

																//pthread_mutex_unlock(&pauseAudioLock);
																changeChannel(1, 0);
																TRACE(DEBUG_CRITICAL,"bloqueo4 DE CANAL MSG\n");
																lastChannelChange = 1;
																sleep(1);
																
															TRACE(DEBUG_CRITICAL,"bloqueo5 DE CANAL MSG\n");
                                                            
                                                        }
                                                      TRACE(DEBUG_CRITICAL,"bloqueo6 DE CANAL MSG\n");
                                                        showMessage(-1, 0, MSG_ADMIN_MENU_5_1, MSG_ADMIN_MENU_5_3, 5, 6);
													}
                                                    else {
                                                        canalesBloqueados[i].bloqueado = 0;
                                                        showMessage(-1, 0, MSG_ADMIN_MENU_5_2, MSG_ADMIN_MENU_5_3, 5, 6);
                                                    }
                                                    
                                                    bExit2 = 0;
                                                    while(!bExit2)
                                                    {
                                                        bExit2 = -1;

#ifdef YUXING
                                                        key = capturaTeclaYuxing();
#endif

                                                        switch(key)
                                                        {
                                                            case KEY_CHANNEL_MINUS:
                                                                i--;
                                                                if(i < 0) i = channelCount - 1;
                                                                break;
                                                            case KEY_CHANNEL_PLUS:
                                                                i++;
                                                                if(i == channelCount) i = 0;
                                                                break;
                                                            case KEY_MENU: bExit = -1; break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
                                                            default: bExit2 = 0; break;
                                                        }
                                                    }
                                                    break;
                                                case KEY_MENU: bExit = -1; break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
                                            }
                                        }
                                        writeBlockChannels();
                                    }
                                    
                                    /****************************************************************/
                                    /*		  Thread de control para rebotar la caja			  */
                                    /****************************************************************/
                                    
                                    void rebootcontrol(void *arg)
                                    {
                                        char cmd[128];
                                        //char *argv[] = {"/bin/sh", "-c", cmd, NULL};
                                        int tiempo_rebote;
                                        int tiempo_conexion;
                                        int contador = 0;
                                        
                                        char *tmpBuff, *ptr, tmpStrBuff[20], info_traza[100];
                                        int tmpHour, tmpMin, tmp;
                                        
                                       
										struct tm pdh;
										time_t intps;
                                        
                                        for(;;)
                                        {
                                          
											
											intps = time(NULL);
 											localtime_r(&intps, &pdh);
											sprintf(info_traza, "Inicio Hora actual\t%i:%i\n",pdh.tm_hour,pdh.tm_min);
                                            Semaforolog(REBOOTLOG, info_traza);
                                            Semaforolog(REBOOTLOG, "Inicio del bucle\n");
                                            pthread_mutex_lock(&iniFileAccessLock);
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
                                            
                                            tiempo_conexion = (tmpHour*60) + tmpMin;
                                            tiempo_rebote = atoi(config[53])*24;//MB Septiembre 2011 token
                                            
                                            
											intps = time(NULL);
 											localtime_r(&intps, &pdh);
 											sprintf(info_traza, "Despues lectura parametros Hora actual\t%i:%i\n",pdh.tm_hour,pdh.tm_min);
																				Semaforolog(REBOOTLOG, info_traza);
                                            sprintf(info_traza, "tiempo de conexion: %i\ttiempo de rebote: %i\n",tiempo_conexion,tiempo_rebote);
                                            Semaforolog(REBOOTLOG, info_traza);
                                            
                                            if (tiempo_rebote > 0) {
                                           
												
												
											intps = time(NULL);
 											localtime_r(&intps, &pdh);
 											sprintf(info_traza, "No es cero Hora actual\t%i:%i\n",pdh.tm_hour,pdh.tm_min);
                                                Semaforolog(REBOOTLOG, info_traza);
                                                Semaforolog(REBOOTLOG, "Inicio espera temporal\n");
                                                
                                                for(contador = 0; contador < tiempo_rebote; contador++) sleep(3600);
                                                
                                                if (tiempo_rebote == (atoi(config[53])*24)) {//MB Septiembre 2011 token
                                                    do {
                                                        contador = 0;
                                                        
                                                        while (connectionProcess && (contador < tiempo_conexion))
                                                        {
                                                           
															
															intps = time(NULL);
 															localtime_r(&intps, &pdh);
 															sprintf(info_traza, "Hora actual\t%i:%i\n",pdh.tm_hour,pdh.tm_min);
                                                            Semaforolog(REBOOTLOG, info_traza);
                                                            Semaforolog(REBOOTLOG, "Hay thread de conexion no rebotar\n");
                                                            contador++;
                                                            sleep(60);
                                                        }
                                                        
                                                        if (contador >= tiempo_conexion)
                                                        {
                                                           
															
															intps = time(NULL);
															localtime_r(&intps, &pdh);
															sprintf(info_traza, "Hora actual\t%i:%i\n",pdh.tm_hour,pdh.tm_min);
                                                            Semaforolog(REBOOTLOG, info_traza);
                                                            Semaforolog(REBOOTLOG, "thread de conexion colgado\n");
                                                        }
                                                        
                                                        do {
                                                           
															
															intps = time(NULL);
 															localtime_r(&intps, &pdh);
 															if (pdh.tm_hour < 8) break;
 															sprintf(info_traza, "Hora actual\t%i:%i\n",pdh.tm_hour,pdh.tm_min);
                                                            Semaforolog(REBOOTLOG, info_traza);
                                                            Semaforolog(REBOOTLOG, "Son mas de las 8 de la ma¤ana, no rebotar.\n");
                                                            sleep(60);
                                                        }
                                                        while (1);
                                                        
                                                        if(connectionProcess && (contador < tiempo_conexion))
                                                        {
                                                           
															
															intps = time(NULL);
 															localtime_r(&intps, &pdh);
															sprintf(info_traza, "Hora actual\t%i:%i\n",pdh.tm_hour,pdh.tm_min);
																								Semaforolog(REBOOTLOG, info_traza);
                                                            Semaforolog(REBOOTLOG, "Conexion relanzada\n");
                                                        }
                                                        else {
                                                            
															
															intps = time(NULL);
 															localtime_r(&intps, &pdh);
															sprintf(info_traza, "Hora actual\t%i:%i\n",pdh.tm_hour,pdh.tm_min);
                                                            Semaforolog(REBOOTLOG, info_traza);
                                                            Semaforolog(REBOOTLOG, "A rebotar\n");
                                                            
                                                            /*Esperamos 30 segundos por si el último ftp está en curso*/
                                                            sleep(30);
                                                            
                                                            if (estaPPPConectado()){ 
                                                                TRACE(DEBUG_CRITICAL, "Desconectando en la linea 7965\n");
                                                                desconectaPPP();
                                                            }
                                                            
                                                            snprintf(cmd, 128, "reboot");
															//5.99O
															sendAliveSP(config[4]);
                                                            pthread_create(&dhcpTestThread, NULL, (void*) &ejecutar, cmd);
															usleep(100000);//6.00B
                                                        }
                                                    }
                                                    while(1);
                                                }
                                            }
                                           
											
											intps = time(NULL);
 											localtime_r(&intps, &pdh);
											sprintf(info_traza, "Hora actual\t%i:%i\n",pdh.tm_hour,pdh.tm_min);
                                            Semaforolog(REBOOTLOG, info_traza);
                                            Semaforolog(REBOOTLOG, "No rebotar\n");
                                            sleep(600);
                                        }
                                    }
                                    
                                    
                                    /**************************************************************
                                     Thread de Comprobacion de Conexi¢n			  
                                     ***************************************************************/
                                    
                                    void compruebaConexion(void *arg)
                                    {
                                        int dhcp_pid;
                                        char cmd[128];
                                        //char *argv[] = {"/bin/sh", "-c", cmd, NULL};
                                        FILE *fp;
                                        
                                        if (connectedBox) {
                                            pthread_mutex_lock(&checkConnectionLock);
                                            checkConnection = 1;
                                            pthread_mutex_unlock(&checkConnectionLock);
                                            pthread_create(&connThread, NULL, (void*) &connectionControl, NULL);
											usleep(100000);//6.00B
                                        }
                                        while (1)
										{
                                            TRACE(DEBUG_CRITICAL,"Compruebo red\n");
                                           
                                            if (connectedBox == 2)
												{
												pthread_join(connThread, NULL);
												break;
												}
                                            while (!checkConnection)
											{
												if (connectedBox == 2)
												{
													break;
												}
												TRACE(DEBUG_CRITICAL,"Compruebo red1\n");
												pthread_mutex_lock(&checkConnectionLock);
                                                TRACE(DEBUG_CRITICAL,"No hay red\n");
												if (connectedBox != 2)
												{
													TRACE(DEBUG_CRITICAL,"connectedBox voy a poner a 0\n");
													pthread_mutex_lock(&connectedBoxLock);
													connectedBox = 0;
													pthread_mutex_unlock(&connectedBoxLock);
												}
												if (connectedBox == 3)
												{
													if ((fp = fopen("/var/dhcpc/dhcpcd-rausb0.pid", "r"))!=NULL)
													{
                                                    TRACE(DEBUG_CRITICAL,"Elimino proceso y ficheros\n");
                                                    fscanf(fp, "%d", &dhcp_pid);
                                                    fclose(fp);
                                                    snprintf(cmd, 128, "kill -9 %i", dhcp_pid);
													pthread_create(&dhcpTestThread, NULL, (void*) &ejecutar, cmd);
													usleep(100000);//6.00B
                                                    pthread_join(dhcpTestThread, NULL);
                                                    snprintf(cmd, 128, "rm /var/dhcpc/dhcpcd*");
											        pthread_create(&dhcpTestThread, NULL, (void*) &ejecutar, cmd);
													usleep(100000);//6.00B
                                                    pthread_join(dhcpTestThread, NULL);
													}

												}
                                                else if ((fp = fopen("/var/dhcpc/dhcpcd-eth0.pid", "r"))!=NULL)
                                                {
                                                    TRACE(DEBUG_CRITICAL,"Elimino proceso y ficheros\n");
                                                    fscanf(fp, "%d", &dhcp_pid);
                                                    fclose(fp);
                                                    snprintf(cmd, 128, "kill -9 %i", dhcp_pid);
													pthread_create(&dhcpTestThread, NULL, (void*) &ejecutar, cmd);
													usleep(100000);//6.00B
                                                    pthread_join(dhcpTestThread, NULL);
                                                    snprintf(cmd, 128, "rm /var/dhcpc/dhcpcd*");
											        pthread_create(&dhcpTestThread, NULL, (void*) &ejecutar, cmd);
													usleep(100000);//6.00B
                                                    pthread_join(dhcpTestThread, NULL);
                                                }
                                                TRACE(DEBUG_CRITICAL,"Configuro red\n");
                                                configNetworkFromFile();
                                                TRACE(DEBUG_CRITICAL, "ACCEDIENDO A DISCO\n");
                                                if (connectedBox != 2)
												{
													
													if (checkNetworkConfig()) {
														checkConnection = 1;
														pthread_mutex_lock(&connectedBoxLock);
														connectedBox = 1;
														pthread_mutex_unlock(&connectedBoxLock);
														TRACE(DEBUG_CRITICAL,"Red conectada\n");
														//5.99X Plat 685 Madamo trama INFO
														sendStatus();
													}
												}
												pthread_mutex_unlock(&checkConnectionLock);
                                                sleep(10);
                                            }
											TRACE(DEBUG_CRITICAL,"Compruebo red2\n");
                                            

#ifdef YUXING
                                                if ((connThread == 0) && (connectedBox))
                                                {
#endif

													TRACE(DEBUG_CRITICAL,"Compruebo red3\n");
                                                    pthread_create(&connThread, NULL, (void*) &connectionControl, NULL);
													usleep(100000);//6.00B
													TRACE(DEBUG_CRITICAL,"Compruebo red4\n");
													if (connectedBox != 2)
													{
														TRACE(DEBUG_CRITICAL,"Compruebo red41\n");
														pthread_mutex_lock(&connectedBoxLock);
														connectedBox = 1;
														pthread_mutex_unlock(&connectedBoxLock);
														pthread_mutex_lock(&checkConnectionLock);
														checkConnection = 1;
														pthread_mutex_unlock(&checkConnectionLock);
													}
                                                }
                                                sleep(60);
										}
										TRACE(DEBUG_CRITICAL,"Compruebo redfin\n");
										/*usleep(100);*/
										usleep(1);//6.00B
                                        }
                                        

									///****************************************************************/
///*		  Thread de control para tiempo de reproduccion de la caja			  */
///****************************************************************/

void reproControl(void *arg)
{
		
	char *tmpBuff, *tmpBuff2, *ptr, tmpStrBuff[20], tmpStrBuff2[20];
	int tmpHourIni, tmpMinIni, tmpHourEnd, tmpMinEnd, tmp;
	
 	struct tm pdh;
	time_t intps;
	Date reproStart, reproEnd, reproCurrent;
	
    sleep(20);
	for(;;)
	{
		//usleep(100);//6.00B
	 	intps = time(NULL);
 		localtime_r(&intps, &pdh);
		//TRACE(DEBUG_CRITICAL,"Hora de inicio reproduccion \t%i:%i\n",pdh.tm_hour,pdh.tm_min);
 		
		pthread_mutex_lock(&iniFileAccessLock);
		strncpy(tmpStrBuff, config[75], 20);
		strncpy(tmpStrBuff2, config[76], 20);
		pthread_mutex_unlock(&iniFileAccessLock);
			
		tmpHourIni = 0;
		tmpMinIni = 0;
		tmpHourEnd = 23;
		tmpMinEnd = 59;
		// Leemos variable inicio de reproduccion
		if ((ptr = strtok_rr(tmpStrBuff, ':', &tmpBuff))!=NULL)
		{
			
	 		if (strlen(ptr)>0)
	 		{
		  		tmp = atoi(ptr);
		  		if ((tmp>=0)&&(tmp<24)) tmpHourIni = tmp;
	 		}
			TRACE(DEBUG_CRITICAL,"Hora de inicio reproduccion %i\n", tmpHourIni);
		}
	
		if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
		{
	 		if (strlen(ptr)>0)
	 		{
		  		tmp = atoi(ptr);
	  			if ((tmp>=0)&&(tmp<60))
	  			{
		   			tmpMinIni = tmp;
	  			}
	 		}	
			TRACE(DEBUG_CRITICAL,"minuto de inicio reproduccion %i\n", tmpMinIni);
		}
		// Leemos variable fin de reproduccion	
		if ((ptr = strtok_rr(tmpStrBuff2, ':', &tmpBuff2))!=NULL)
		{
	 		if (strlen(ptr)>0)
	 		{
		  		tmp = atoi(ptr);
		  		if ((tmp>=0)&&(tmp<24)) tmpHourEnd = tmp;
	 		}
			TRACE(DEBUG_CRITICAL,"Hora de fin reproduccion %i\n", tmpHourEnd);
		}
	
		if ((ptr = strtok_rr(NULL, ':', &tmpBuff2))!=NULL)
		{
	 		if (strlen(ptr)>0)
	 		{
		  		tmp = atoi(ptr);
	  			if ((tmp>=0)&&(tmp<60))
	  			{
		   			tmpMinEnd = tmp;
	  			}
	 		}
			TRACE(DEBUG_CRITICAL,"minuto de fin reproduccion %i\n", tmpMinEnd);
		}

			reproStart.hour = tmpHourIni;
			reproStart.minute = tmpMinIni;
			reproStart.second = 0;
			reproStart.day = pdh.tm_mday;
			reproStart.month = pdh.tm_mon+1;
			reproStart.year = pdh.tm_year+1900;

			reproEnd.hour = tmpHourEnd;
			reproEnd.minute = tmpMinEnd;
			reproEnd.second = 0;
			reproEnd.day = pdh.tm_mday;
			reproEnd.month = pdh.tm_mon+1;
			reproEnd.year = pdh.tm_year+1900;

			reproCurrent.hour = pdh.tm_hour;
			reproCurrent.minute = pdh.tm_min;
			reproCurrent.second = pdh.tm_sec;
			reproCurrent.day = pdh.tm_mday;
			reproCurrent.month = pdh.tm_mon+1;
			reproCurrent.year = pdh.tm_year+1900;

		
		if (checkTimeSeconds(&reproStart, &reproCurrent, &reproEnd) != 1)
		{
			if(!reproTime)
			{
			TRACE(DEBUG_CRITICAL,"PAUSA!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!! Control ini\n");
			if (pauseAudioFlag==0)
			{
				pthread_mutex_lock(&pauseAudioLock);
				chgn = 1;
				usleep(10000);
				pauseAudioFlag=1;
				StandPause = 1;
				snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PAUSE);

				//5.99A
			    sendPauseON(config[4]);
				sendStatus();//6.00B
				//pthread_mutex_unlock(&pauseAudioLock);
			
			}
			setline(7, line8);
			strcpy(line7, MSG_HREPRO_0);
			setline(6, line7);
														
				reproPause = 1;

				
			}
			// muestra mensaje y bloquea		
			while ((checkTimeSeconds(&reproStart, &reproCurrent, &reproEnd)!=1))
			{
				TRACE(DEBUG_CRITICAL,"Fuera horario de reporduccion\n");
				intps = time(NULL);
 				localtime_r(&intps, &pdh);

				reproCurrent.hour = pdh.tm_hour;
				reproCurrent.minute = pdh.tm_min;
				reproCurrent.second = pdh.tm_sec;
				reproCurrent.day = pdh.tm_mday;
				reproCurrent.month = pdh.tm_mon+1;
				reproCurrent.year = pdh.tm_year+1900;

				reproStart.day = pdh.tm_mday;
				reproStart.month = pdh.tm_mon+1;
				reproStart.year = pdh.tm_year+1900;

				reproEnd.day = pdh.tm_mday;
				reproEnd.month = pdh.tm_mon+1;
				reproEnd.year = pdh.tm_year+1900;
				//si pulsa tecla on/off sale repro = 1;
				if(reproTime)
				{
				  reproTime = 0;
				  reproPause = 0;
				}
				sleep(CONNCHKINTERVAL);
					
			}
			if(reproPause)
			{
			reproPause = 0;
			reproTime = 0;
			if (pauseAudioFlag!=0)
			{
			pthread_mutex_unlock(&pauseAudioLock);
			pauseAudioFlag=0;
			StandPause = 0;
			snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
		
			setline(5, " ");
			setline(6, " ");
			setline(7, line8);
			TRACE(DEBUG_CRITICAL, "PAUSE OFF fuera de horario 33333\n");
			//5.99A
		    sendPauseOFF(config[4]);
			sendStatus();//6.00B
			//5.99UParcheV
			showMessage(-1, 0, MSG_INICIO_2, MSG_INICIO_3, 5, 6);
			dateChanged();
			showMessage(-1, 0, " ", " ", 5, 6);
			}
			}
		
		}
		
			sleep(CONNCHKINTERVAL);				
	
		}
		
}
                                        /*
                                         * bad_signal - We've caught a fatal signal.  Clean up state and exit.MB-YX Diciembre 2010 solucion al problema broken pipe.
                                         */
                                        static void
                                        bad_signal(sig)
                                        int sig;
                                        {
                                            char logLine[64];
                                            printf("sig=%d", sig);
                                            snprintf(logLine, 64, "SIGBROKENPIPE#%d", sig);
											printf("sigggggggggggggggggggggggggggg");
											pthread_mutex_unlock(&logFileAccessLock);
                                            writeLog(logLine, 1, 0);
											printf("sigggggggggggggggggggggggggggg");                                        
                                        }
                                        
                                        /*int main(void)
                                         {
                                         FILE *fp;
                                         unsigned char buf[2];
                                         struct stat st;
                                         char logLine[64], passwd[6];
                                         struct tm pdh;
                                         time_t intps;*/
                                        
                                        //MB Septiembre 2009 
                                        int main(int argc, char* argv[])
                                        {
                                            FILE *fp;
                                            unsigned char buf[2];
                                            struct stat st;
                                            char logLine[64], passwd[6], passwdA[6], passwdB[6];	
                                            
                                         	TimeStruct b;
											struct tm pdh;
											time_t intps;
											int blockPulseCanal = 0;//5.99c
											//int i = 0, j = 0;
                                            //5.99T
											int iniCont = 0;
                                            //#ifdef YUXING
                                            //	char dv[]={"/dev/hda5"};//MB diciembre 2010
                                            //#endif
                                            signal(SIGPIPE, bad_signal);
                                            
/*#ifndef HYBROAD*/                                            
#ifdef YUXING
                                            int initAudio;
#endif
//#endif
                                            
                                            switch(argc){
                                                case 2:
                                                    if(strcmp(argv[1], "-v")==0){
                                                        printf("%s\n", version);

                                                        //TRACE(DEBUG_CRITICAL, "DOS ARGUMENTOS");
                                                        exit((int)(atof(&version[1])*10));
                                                    }
                                                    break;
                                                    
                                                case 3:
                                                    if(strcmp(argv[1], "-t")==0){
                                                        char command[64];
                                                        char read[6];
                                                        strcpy(command, argv[2]);
                                                        //TRACE(DEBUG_CRITICAL, "TRES ARGUMENTOS");
#ifdef YUXING
                                                        strcat(command, " -v");
                                                        fp = popen(command, "r");
                                                        fgets(read, 6, fp);
                                                        pclose(fp);
                                                        printf("Devuelve: %s", read);
#endif

                                                        exit(0);
                                                    }
                                                    break;
                                            }
                                            
                                            
#ifdef YUXING
											if (estaPPPConectado()) 
											{
												TRACE(DEBUG_CRITICAL,"Desconectando ppp!!!!");
												desconectaPPP();
											}
											killDHCP();
											sleep(1);
											inicializaSemaforos();
									        init_lcd(DEV_LCD);
											usleep(10);
                                            sync();
										   
                                            YX_API_LCD_Clear_Screen(0x00302f2f);
                                            sleep(2);
											
#ifndef HYBROAD
                                            char dv[]={"/dev/hda5"};//MB diciembre 2010
                                            //inicializaSemaforos();
                                            fp=fopen("/root/cnf/scan","r");
                                            if(fp!=NULL)
                                            {
                                                fclose(fp);
                                                system("rm /root/cnf/scan");
                                                
                                                TRACE(DEBUG_CRITICAL,"START dofsck");
                                                snprintf(line1, 20, "%%c%s", "SCANDISK");
                                                snprintf(line2, 20, "%%c%s", "........");
                                                showMessage(-1, 0, line1, line2);
                                                
                                                dosfsck_main(dv);
                                                
                                                
                                            }
#endif
#endif
                                            //head = NULL;//inicializacion de inicio de memoria a cargar
//#ifndef HYBROAD Comentado
#ifdef YUXING
											int tc;
											
                                            if((tc=YX_API_Timer_Init()) != 0)
                                                TRACE(DEBUG_ERROR, "ERROR AL INICIALIZAR EL RELOJ %d\n", tc);
                                            //inicializaSemaforos();
											
                                            /*killDHCP();*/
											
                                            initAudio = initialize_audio_yuxing();
											
                                            //MB Noviembre 2010 problema de decoder
                                            if (initAudio == -1)
                                            {
                                                sleep(3);
                                                writeLogConexion("Error en initialize_audio_yuxing 1", 1);
                                                initAudio = initialize_audio_yuxing();
                                                if (initAudio == -1)
                                                {
                                                    writeLogConexion("Error en initialize_audio_yuxing 2", 1);
                                                    sync();
                                                    system("reboot");
                                                }
                                            }
#endif

                                           
                                            fp = fopen("/var/run/HiloIP.pid", "w");
                                            if(fp){
                                                fprintf(fp, "%d", getpid());
                                                fclose(fp);
                                            }
											
                                            else TRACE(DEBUG_CRITICAL, "MAIN: No puedo escribir mi PID\n");
											
                                            //printf("Probando %s\n", CHNFILE);
                                            sync();
                                            TRACE(DEBUG_CRITICAL, "main: Antes del time()\n");
                                                                                 
											
											YX_API_Timer_Get_Time(&b);
											
											intps=time(NULL); 
											localtime_r(&intps, &pdh);
											

											//printf("year is %d,month is %d,date is %d\n",pdh.tm_year+1900,pdh.tm_mon,pdh.tm_mday);
										    //printf("year2 is %d,month2 is %d,date2 is %d,hour2 is %d,minute is %d\n",b.year+2000,b.month,b.day,b.hour,b.minute);
 
                                            if(((pdh.tm_year+1900)!=(b.year+2000)) || (pdh.tm_mon!=b.month))
											{
												 struct timeval tv;
												 time_t t_of_day;
 
												 pdh.tm_year=b.year+100;
												 pdh.tm_mon=b.month-1;
												 pdh.tm_mday=b.day;
												 pdh.tm_hour=b.hour;
												 pdh.tm_min=b.minute;
												 pdh.tm_sec=b.second;
												 pdh.tm_isdst=0;
												 t_of_day=mktime(&pdh);
												 tv.tv_sec = t_of_day;
												 tv.tv_usec = 0;

												 if(settimeofday (&tv, (struct timezone *) 0) < 0)
												 {
													 printf("Set system datatime error!\n");
												 } 
 
 

											}
 
                                            inicializa(&lMsgs); //inicializamos la lista de mensajes de idioma
											
                                            TRACE(DEBUG_CRITICAL, "main: Antes del stat\n");
                                            sync();
                                            while (stat(HDMP, &st)!=0) sleep(1);
                                            TRACE(DEBUG_CRITICAL, "main: Despues del stat\n");
                                            sync();
                                            
                                            initLog();
											
                                            initCan();//BY MB Julio 2009 inicializar directorio canales.
											
                                            leeConfIdioma();	//Sistema de internacionalizacion
											
                                            unlink("/var/run/ftpThread.pid");
                                            sync();
											
                                            
//                                            if (initHDDStandby()!=0)///Se inicializa el tiempo de ahorro de energía del disco duro
//                                            {
//                                                TRACE(DEBUG_CRITICAL, "Error: no se ha podido cambiar el tiempo de ahorro de energía del disco duro\n");
//                                                ///Se muestra un error en las trazas si no se ha podido cambiar el tiempo de ahorro de energía
//                                            }
//                                            /** 
//                                             *  @details Esta directiva de compilación puede eliminarse en este punto una vez se implemente la funcionaliad de ahorro
//                                             *	     de energía para el modelo de NetGem
//                                             **/
//#ifdef YUXING
//                                            else
//                                            {
//                                                TRACE(DEBUG_CRITICAL, "El tiempo de apagado del disco duro se ha cambiado satisfactoriamente a 5 minutos\n");
//                                            }
//#endif
                                            

#ifdef YUXING
                                            tty_fd = 20; //Para yuxing no se lee de un tty, pero mejor tener esta variable con un valor positivo
#endif

                                            
                                            TRACE(DEBUG_CRITICAL, "main: Antes del setRefVol\n"); sync();
                                            setRefVol();
                                            TRACE(DEBUG_CRITICAL, "main: Antes del parseConfig\n"); sync();
                                            parseConfigFile();
                                            TRACE(DEBUG_CRITICAL, "main: despues del parseConfigFile\n"); sync();
                                            
                                            /*if (estaPPPConectado()) desconectaPPP();*/
                                            
                                            if (stat(BOOTFILE, &st)!=0) {
                                                
                                                configureBox();
                                            }
                                            
                                            if (stat(CONNFILE, &st)==0)
                                            {
                                                pthread_mutex_lock(&connectedBoxLock);
                                                if (stat(PPP_BOX, &st) == 0) {
                                                    connectedBox = 2; //estamos conectados usando RTB
                                                    symlink(PPP_PAP, "/etc/ppp/pap-secrets");
                                                    symlink(PPP_CHAP, "/etc/ppp/chap-secrets");
                                                    if(stat(PPP_RESOLV, &st) == 0) //manual
                                                        symlink(PPP_RESOLV, "/etc/resolv.conf");
                                                }
												else if(stat(WIFI_CONFIG, &st)==0){

                                                    connectedBox = 3;

                                                }

                                                else if(stat(MOBILE_CONFIG, &st)==0){

                                                    connectedBox = 4;

                                                }
                                                else connectedBox = 1;
                                                pthread_mutex_unlock(&connectedBoxLock);
                                            }
                                            
                                            clearConfigParser();
                                            parseConfigFile();
                                            
                                            rename(UNCOMPFILETMP, UNCOMPFILE);
                                            initBack();
                                            pthread_mutex_lock(&iniFileAccessLock);
                                            if ((!checkINIFile(CFGFILE)) && (connectedBox != 0))
                                            {
                                                if (pthread_mutex_trylock(&displayAccessLock)==0)
                                                {
                                                    showMessage(-1, 0, MSG_INI_ERR, MSG_VAL_DEF, 0, 1);
                                                    pthread_mutex_unlock(&displayAccessLock);
                                                    sleep(2);
                                                }
                                            }
                                            
                                            pthread_mutex_unlock(&iniFileAccessLock);
                                            
                                            
                                            //MB Marzo 2010
                                            snprintf(logLine, 64, "ARRANQUE");
											
											
                                            
											 //5.99X plat 699 matamos telnet
												if(strcmp("S",config[80])==0)
												{
													//Matamos telnettttttttt
													killProcessName("telnetd");
												}


                                            writeLog(logLine, 1, 0);
                                            
                                            pthread_create(&rebootThread, NULL, (void*) &rebootcontrol, NULL);
											usleep(100000);//6.00B
                                            
                                            pthread_create(&gcThread, NULL, (void*) &garbageCollector, NULL);
											usleep(100000);//6.00B
                                            
                                            //strcpy(tmpNotif, config[49]);
                                            
                                            ///By DVMC: hilo de control de los comandos remotos:
                                            //if(strstr(tmpNotif, "UDP"))//MB Abril 2010.
                                            pthread_create(&listenerThread, NULL, (void*) &listenerControl, NULL);
											usleep(100000);//6.00B
                                            pthread_create(&listenerThreadB, NULL, (void*) &listenerControlB, NULL);
											usleep(100000);//6.00B
                                            //MB Abril 2010 hilo comandos http
                                            //if(strstr(tmpNotif, "TCP"))//MB Abril 2010.
                                            {
                                                TRACE(DEBUG_CRITICAL, "Voy a crear el hilo listenerControl Http\n");
                                                pthread_create(&listenerHttpThread, NULL, (void*) &listenerControlHttp, NULL);
												usleep(100000);//6.00B
                                            }
                                            
                                            
                                            pthread_mutex_lock(&connectedBoxLock);
                                            if (connectedBox == 1)
                                            {
                                                pthread_mutex_lock(&displayAccessLock);
                                                showMessage(-1, 0, MSG_CON_RED, " ", 0, 1);
                                                pthread_mutex_unlock(&displayAccessLock);
												pthread_mutex_lock(&checkConnectionLock);
                                                configNetworkFromFile();
												pthread_mutex_unlock(&checkConnectionLock);
                                                if (checkNetworkConfig()) {
                                                    pthread_mutex_lock(&displayAccessLock);
                                                    showMessage(-1, 0, MSG_CON_RED, MSG_OK, 0, 1);
                                                    pthread_mutex_unlock(&displayAccessLock);
                                                }
                                                else
                                                {
                                                    pthread_mutex_lock(&displayAccessLock);
                                                    showMessage(-1, 0, MSG_CON_RED, MSG_ERROR, 0, 1);
                                                    pthread_mutex_unlock(&displayAccessLock);
                                                    connectedBox = 0;
                                                }
												setline(0, "CH : ");
                                                pthread_create(&testconnThread, NULL, (void*) &compruebaConexion, NULL);
												usleep(100000);//6.00B
												//Marzo 2013 Hilo conexion cada 5 dias
												pthread_create(&fiveConnThread, NULL, (void*) &fiveconnectionControl, NULL);
												usleep(100000);
                                            }
                                            if (connectedBox == 2)
											{
												pthread_create(&connThread, NULL, (void*) &connectionControl, NULL);
												usleep(100000);//6.00B
												//Marzo 2013 Hilo conexion cada 5 dias
												pthread_create(&fiveConnThread, NULL, (void*) &fiveconnectionControl, NULL);
												usleep(100000);
											}
                                            // Si la caja se conecta mediante RTB se lanza el thread "conectionControl" y no el "compruebaConexion"
											  if (connectedBox == 3){

                                                pthread_mutex_lock(&displayAccessLock);

                                                showMessage(-1, 0, MSG_CON_RED, " ", 0, 1);

                                                pthread_mutex_unlock(&displayAccessLock);
												int retWifi = 0;
												retWifi = connectWifi();

                                                if(retWifi == 1){

                                                    pthread_mutex_lock(&displayAccessLock);

                                                    showMessage(-1, 0, MSG_CON_RED, MSG_OK, 0, 1);

                                                    pthread_mutex_unlock(&displayAccessLock);

                                                    connectedBox = 1;
													connectedWifi = 1;
													pthread_create(&connThread, NULL, (void*) &connectionControl, NULL);
													usleep(100000);//6.00B
													//Marzo 2013 Hilo conexion cada 5 dias
													pthread_create(&fiveConnThread, NULL, (void*) &fiveconnectionControl, NULL);
													usleep(100000);

                                                }

                                                else{

													
                                                        //Muestra el mensaje de error
													pthread_mutex_lock(&displayAccessLock);

                                                        switch(retWifi)
                                                        {
															
															
                                                            case 0:
																showMessage(-1, 0, MSG_CON_RED, MSG_ERROR, 0, 1);
                                                                /*showMessage(-1, 0, MSG_MACERROR_0, MSG_WAIT, 3, 4);
                                                                sleep(30);
                                                                if (showMessage(tty_fd, 1, MSG_MACERROR_4, MSG_MACERROR_5, 3, 4)!=KEY_MENU)
                                                                   
                                                                else*/
                                                                //Error inteface    
                                                                
                                                                break;
                                                            case 2:
																//Error Dispositivo
																showMessage(-1, 0, MSG_CON_RED, MSG_WIFI_0, 0, 1);
																break;
												
															default:
																break;
														}

                                                    
                                                   

                                                    pthread_mutex_unlock(&displayAccessLock);

                                                    connectedBox = 0;

                                                }
												setline(0, "CH : ");

											  }
											    if (connectedBox == 4){
                                                pthread_mutex_lock(&displayAccessLock);
                                                showMessage(-1, 0, MSG_CON_RED, " ", 0, 1);
                                                pthread_mutex_unlock(&displayAccessLock);
                                                if(connectMobile()){
                                                    pthread_mutex_lock(&displayAccessLock);
                                                    showMessage(-1, 0, MSG_CON_RED, MSG_OK, 0, 1);
                                                    pthread_mutex_unlock(&displayAccessLock);
                                                    connectedBox = 1;
													connectedBox3G = 1;
                                                }
                                                else{
                                                    pthread_mutex_lock(&displayAccessLock);
                                                    showMessage(-1, 0, MSG_CON_RED, MSG_ERROR, 0, 1);
                                                    pthread_mutex_unlock(&displayAccessLock);
                                                    connectedBox = 0;
                                                }
												setline(0, "CH : ");
												pthread_create(&connThread, NULL, (void*) &connectionControl, NULL);
												usleep(100000);//6.00B
												//Marzo 2013 Hilo conexion cada 5 dias
											    pthread_create(&fiveConnThread, NULL, (void*) &fiveconnectionControl, NULL);
												usleep(100000);
                                            }

                                            pthread_mutex_unlock(&connectedBoxLock);
                                            
                                            if (stat(STBYFILE, &st)==0)
                                            {
                                                pthread_mutex_lock(&standByLock);
                                                standByState = 1;
                                                pthread_mutex_unlock(&standByLock);
                                                //febrero 2013
                                                /*pthread_mutex_lock(&displayAccessLock);
                                                showWelcomeMsg(version);
                                                pthread_mutex_unlock(&displayAccessLock);*/
												YX_API_FRP_Control_PowerLed(0);
												YX_API_LCD_Set_Display(0);//febrero 2013
                                            }
                                            else
                                            {
												//5.99T
		
												if ((fp = fopen(INITFILE, "r")) != NULL) 
												{
													TRACE(DEBUG_CRITICAL, "LEE NUMERO DE REINICIOSSSSSSSS\n");
													fscanf(fp, "%d\n",&iniCont);
													fflush(fp);
													fsync(fileno(fp));
													fclose(fp);
												}
												TRACE(DEBUG_CRITICAL, "NUMERO DE REINICIOSSSSSSSS %d\n", iniCont);
												if (iniCont <3)
												{
													iniCont++;
												if ((fp = fopen(INITFILE, "w+")) != NULL) 
												{
													fprintf(fp, "%d\n",iniCont);
													fflush(fp);
													fsync(fileno(fp));
													fclose(fp);
												}
												}
												else
												{
													if (iniCont == 3)
													{
														TRACE(DEBUG_CRITICAL, "NUMERO DE REINICIOSSSSSSSS MAXIMO BORRAMOS LISTAS %d\n", iniCont);
														sendError(config[4], "ARRANQUE", "3"); //5.99T
														snprintf(logLine, 64, "ARRANQUE 3");

														writeLog(logLine, 1, 0);
														deleteCorMenu();
													}
													if (iniCont < 5)
													{
														iniCont++;
														if ((fp = fopen(INITFILE, "w+")) != NULL)
														{
															fprintf(fp, "%d\n", iniCont);
															fflush(fp);
															fsync(fileno(fp));
															fclose(fp);
														}
													}
													if (iniCont == 5)
													{
														TRACE(DEBUG_CRITICAL, "NUMERO DE REINICIOSSSSSSSS 5 BORRAMOS CAN %d\n", iniCont);
														sendError(config[4], "CAN BORRADO", "ARRANQUE"); //5.99T
														snprintf(logLine, 64, "CAN BORRADO ARRANQUE");

														writeLog(logLine, 1, 0);
														remove(CANFILE);
														remove(INITFILE);//5.99T
														sync();
													}
													

												}
                                                pthread_mutex_lock(&standByLock);
                                                standByState = 0;
                                                pthread_mutex_unlock(&standByLock);	 
                                                
                                                pthread_mutex_lock(&systemRunningLock);
                                                systemRunning = 1;
                                                pthread_mutex_unlock(&systemRunningLock);
                                                

#ifdef YUXING
                                                pthread_create(&playThread, NULL, (void*) &playAudio, NULL);/// Se crea el hilo con la función playAudio
												 usleep(100000);
                                                /*pthread_attr_init(&attr11);
												pthread_attr_setschedpolicy(&attr11, SCHED_RR);
												 param.sched_priority = 98;
												 pthread_attr_setschedparam(&attr11, &param);
												 pthread_create(&decodifThread, &attr11, (void*) &decodificar, NULL);/// Se crea el hilo con la funcion decodificar
												 pthread_attr_destroy(&attr11);*/
										 
												 pthread_create(&decodifThread, NULL, (void*) &decodificar, NULL);/// Se crea el hilo con la función decodificar
												 usleep(100000);
                                                pthread_create(&mainThread, NULL, (void*) &pubManager, NULL);// Se crea el hilo del manager de publicidad
												 usleep(100000);
                                                //pthread_create(&canThread, NULL, (void*) &canEventDispatcher, NULL);// Se crea el hilo del horario de canales MB Julio 2009
                                                pthread_create(&canThread, NULL, (void*) &canManager, NULL);// Se crea el hilo del horario de canales MB Julio 2009
												 usleep(100000);
                                                pthread_create(&estatusThread, NULL, (void*) &estatusControl, NULL);// Se crea el hilo de CONTROL DE LA TRAMA INFO MB Febrero 2010
												 usleep(100000);

#endif
												 if (strcmp("S", config[74]) == 0)
												 {
													 pthread_create(&reproControlThread, NULL, (void*)&reproControl, NULL);
													 usleep(100000);//6.00B
												 }
                                            }
                                            
                                            /***********PRUEBAS MIAS PARA LO DE LA CAJA BLOQUEADA******************/
                                            
                                            if (stat(BLOCKFILE, &st)==0)
                                            {
                                                procStop(NULL);
                                                
                                                pthread_mutex_lock(&displayAccessLock);
                                                showMessage(-1, 0, MSG_BAJA_0, MSG_BAJA_1, 0, 1);
                                                pthread_mutex_unlock(&displayAccessLock);	 
                                            }
                                            
                                            /************************************************************/
                                            //6.00 trama de arranque
											//sendArranque(config[4]);
											//sendAliveS(config[4]);
											if (stat(PAUSEFILE, &st)==0)//5.99c para que no arranque en pause
											{
												pausaControl();
												initPause = 1;
											}

											//6.00 Comprobamos que id es correcto
											listenerControlHttpId();
											
											//5.99c
											int nforce;
											if (stat(BOOTLANGFILE, &st) == 0)
											{
													TRACE(DEBUG_CRITICAL, "main: Conectaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa\n");
													nforce = forceConnection(3);
													setline(5, " ");
													setline(6, " ");
											}									
											

											sendAliveS(config[4]);

                                            for(;;) 
											{
                                                //TRACE(DEBUG_CRITICAL,"Valor de ForceConnflag: %d, boxBlocked: %d, standByState: %d\n", forceConnectionFlag, boxBlocked, standByState);
                                                
                                                if(!forceConnectionFlag || updateSDK) //De esta manera si se nos envia un CONECTATE no se puede interactuar con las teclas pulsadas.
                                                {
													
														
#ifdef YUXING
                                                        if( (buf[0] = capturaTeclaYuxing()) )
#endif

                                                        {
                                                            TRACE(DEBUG_CRITICAL,"Tecla pulsada\n");
															//5.99C
															if(initPause)
															{
																pthread_mutex_unlock(&standByLock);
																initPause = 0;
															}

                                                            pthread_mutex_lock(&boxBlockedLock);
                                                            if ((boxBlocked) && (buf[0]!=KEY_MENU)) buf[0]=0;//febrero 2013 key menu por keymenu 5.99T
                                                            pthread_mutex_unlock(&boxBlockedLock);
                                                            TRACE(DEBUG_CRITICAL,"Tecla pulsada2\n");
															
                                                            pthread_mutex_lock(&standByLock);
                                                            if (standByState)
                                                            {
                                                                if (buf[0] != KEY_STANDBY) buf[0] = 0;
                                                            }
                                                            pthread_mutex_unlock(&standByLock);
															
                                                            TRACE(DEBUG_CRITICAL,"Tecla pulsada3\n");
                                                            if (pthread_mutex_trylock(&processKeyLock)==0)
															{
                                                                TRACE(DEBUG_CRITICAL,"Procesando Tecla %d\n", buf[0]);
                                                                switch (buf[0])
                                                                {
                                                                    case KEY_MENU:// Menu
                                                                        TRACE(DEBUG_CRITICAL,"MENU\n");
                                                                        pthread_mutex_lock(&iniFileAccessLock);
                                                                        strncpy(passwd, config[51], 5);//MB Septiembre 2011 token
                                                                        //MB Enero 2011
                                                                        strncpy(passwdA, config[68], 5);//MB Septiembre 2011 token
                                                                        //MB Noviembre 2011
                                                                        strncpy(passwdB, config[69], 5);
                                                                        
                                                                        pthread_mutex_unlock(&iniFileAccessLock);
                                                                        passwd[5] = '\0';
                                                                        CaesarDecrypt(passwd, 1);
                                                                        //MB Enero 2011
                                                                        passwdA[5] = '\0';
                                                                        CaesarDecrypt(passwdA, 1);
                                                                        //MB Noviembre 2011
                                                                        passwdB[5] = '\0';
                                                                        CaesarDecrypt(passwdB, 1);
                                                                        
                                                                        pthread_mutex_lock(&displayAccessLock);
                                                                        //menuConfig(tty_fd, passwd, NULL, 0, NULL, 0, (void*) &forceConnection, (void*) &localUpdate, (void*) cleanBox, (void*) clearExit, (void*) bloqueoCanales, (void*) dateChanged);
                                                                        //MB enero 2011
                                                                        menuConfig(tty_fd, passwd, passwdA, passwdB, NULL, 0, NULL, 0, version, (void*) &forceConnection, (void*) &localUpdate, (void*) cleanBox, (void*) clearExit, (void*) bloqueoCanales, (void*) dateChanged, (void*) deleteOrdMenu, (void*) deleteCunMenu, (void*) deleteCanMenu, (void*)purgarCunMenu, (void*) cleanHardDisk, (void*) clearConfigParser,  (void*) parseConfigFile);
                                                                      
                                                                        pthread_mutex_lock(&standByLock);
																		
																		//febrero 2013
                  //                                                      if (standByState==1) showWelcomeMsg(version);
                  //                                                      else //showMessage(-1, 0, line1, line2, 5, 6);
																		//{
																		////	/*snprintf(line5, 20, " ");
																		////	snprintf(line6, 20, " ");*/
														
																		//	setline(5, " ");
																		//	setline(6, " ");
																		//}
																		if (standByState==0)
																		{
																			setline(5, " ");
																			setline(6, " ");
																		}
																			
                                                                        
                                                                        pthread_mutex_unlock(&standByLock);
																		TRACE(DEBUG_CRITICAL,"eeeeeeTecla pulsada\n");
                                                                        pthread_mutex_unlock(&displayAccessLock);
																		TRACE(DEBUG_CRITICAL,"fffffffffffffTecla pulsada\n");
                                                                        break;
                                                                    case KEY_PAUSE: // Pause
                                                                        TRACE(DEBUG_CRITICAL,"PAUSA\n");
																		//if (pauseAudioFlag==0)
                  //                                                      {
                  //                                                          YX_API_AUDIO_Resume(0);//VUELVE
																		//	pauseAudio(0);
                  //                                                      }
																		//else
																		//{
																		//	stopPlaying = 0;
																		//	YX_API_AUDIO_Pause(0);
																		//	pauseAudio(1);
																		//}
																		//pthread_mutex_unlock(&pauseAudioLock);
																		/*if (pauseAudioFlag)
																		{*/
																			//pthread_mutex_unlock(&pauseAudioLock);
																			//pauseAudio(0);
																	/*	}
																		else
																		{
																			pauseAudio(1);
																		}*/
																		
																			//pauseAudio(0);


																		//5.99A movido a pausaControl
																		pausaControl();
																		//if(reproPause)
																		//{
																		//   reproTime = 1;
																		//   strcpy(line7, " ");
																		//   setline(6, line7);
																		//}
																		//if (pauseAudioFlag==0)
																		//{
																		//	pthread_mutex_lock(&pauseAudioLock);
																		//	chgn = 1;
																		//	usleep(10000);
																		//	pauseAudioFlag=1;
																		//	StandPause = 1;
																		//	snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PAUSE);
																		//	//5.99A
																		//	 sendPauseON(config[4]);
																		//
																		//}
																		//else
																		//{
																		//	pthread_mutex_unlock(&pauseAudioLock);
																		//	pauseAudioFlag=0;
																		//	StandPause = 0;
																		//	snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
																		//	//5.99A
																		//	sendPauseOFF(config[4]);
																		//
																		//}
																		//setline(7, line8);

																		
																		break;
                                                                    case KEY_CHANNEL_PLUS: // Channel++

                                                                        TRACE(DEBUG_CRITICAL,"CANAL+\n");
																		//5.99C
																		blockPulseCanal = atoi(config[77]);
																		if(blockPulseCanal==1)
																		{
																			pthread_mutex_lock(&displayAccessLock);
																			showMessage(-1, 0, "           BLOCKED!!!      ", "           FUNCTION        ", 5, 6);
																			sleep(3);
																			setline(5, " ");
																			setline(6, " ");
																			pthread_mutex_unlock(&displayAccessLock);

																		}
																		else
																		{
																			if (channelCount == 0) break;
																			if (pthread_mutex_trylock(&chnFileAccessLock) == 0) {
																				pthread_mutex_unlock(&chnFileAccessLock);
																				pthread_mutex_lock(&pubPlayingLock);
																				if (pubPlaying)
																				{
																					pthread_mutex_unlock(&pubPlayingLock);
																					break;
																				}
																				pthread_mutex_unlock(&pubPlayingLock);
	                                                                            
																				//pthread_mutex_lock(&pauseAudioLock);
																				if (!pauseAudioFlag)
																				{
																					pthread_mutex_lock(&displayAccessLock);
																					showMessage(-1, 0, MSG_CAMBIO_0, MSG_WAIT, 5, 6);
																					TRACE(DEBUG_CRITICAL,"CAMBIO DE CANAL MSG\n");
																					pthread_mutex_unlock(&displayAccessLock);
	                                                                            
																					//pthread_mutex_unlock(&pauseAudioLock);
																					changeChannel(1, 0);
																					lastChannelChange = 1;
																					sleep(1);
																					pthread_mutex_lock(&displayAccessLock);
																					setline(5, " ");
																					setline(6, " ");
																					pthread_mutex_unlock(&displayAccessLock);
																				}
																				//memLoadClean();
																			}
																			else {
																				pthread_mutex_lock(&displayAccessLock);
																				showMessage(-1, 0, MSG_PROCESANDO, MSG_WAIT, 5, 6);//5.99C
																				sleep(3);
																				setline(5, " ");
																				setline(6, " ");
																				//showMessage(-1, 0, line1, line2, 5, 0);
																				pthread_mutex_unlock(&displayAccessLock);
																			}
																		}
                                                                        break;
                                                                    case KEY_CHANNEL_MINUS: // Channel--
                                                                        TRACE(DEBUG_CRITICAL,"CANAL-\n");
																		//5.99C
																		blockPulseCanal = atoi(config[77]);
																		if(blockPulseCanal==1)
																		{
																			pthread_mutex_lock(&displayAccessLock);
																			showMessage(-1, 0, "           BLOCKED!!!      ", "           FUNCTION        ", 5, 6);
																			sleep(3);
																			setline(5, " ");
																			setline(6, " ");
																			pthread_mutex_unlock(&displayAccessLock);

																		}
																		else
																		{
																			if (channelCount == 0) break;
																			if (pthread_mutex_trylock(&chnFileAccessLock) == 0) {
																				pthread_mutex_unlock(&chnFileAccessLock);
																				pthread_mutex_lock(&pubPlayingLock);
																				if (pubPlaying)
																				{
																					pthread_mutex_unlock(&pubPlayingLock);
																					break;
																				}
																				pthread_mutex_unlock(&pubPlayingLock);
	                                                                            
																				//pthread_mutex_lock(&pauseAudioLock);
																				if (!pauseAudioFlag)
																				{
																					pthread_mutex_lock(&displayAccessLock);
																					showMessage(-1, 0, MSG_CAMBIO_0, MSG_WAIT, 5, 6);
																					TRACE(DEBUG_CRITICAL,"CAMBIO DE CANAL MSG\n");
																					pthread_mutex_unlock(&displayAccessLock);
	                                                                            
																				//pthread_mutex_unlock(&pauseAudioLock);
																					changeChannel(-1, 0);
																					lastChannelChange = -1;
																					sleep(1);
																					pthread_mutex_lock(&displayAccessLock);
																					setline(5, " ");
																					setline(6, " ");
																					pthread_mutex_unlock(&displayAccessLock);
																				}
																				//memLoadClean();
																			}
																			else {
																				pthread_mutex_lock(&displayAccessLock);
																				showMessage(-1, 0, MSG_PROCESANDO, MSG_WAIT, 5, 6);//5.99C
																				sleep(3);
																				//showMessage(-1, 0, line1, line2, 5, 0);
																				setline(5, " ");
																				setline(6, " ");
																				pthread_mutex_unlock(&displayAccessLock);
																			}
																		}
                                                                        break;
                                                                    case KEY_VOL_PLUS: // Vol++
																		
                                                                        TRACE(DEBUG_CRITICAL,"VOLUMEN+\n");
                                                                        changeVolume(5);
																		 if (!pauseAudioFlag)
																		 {
                                                                      		snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
																																					 
																		 }
																		 else
																			snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PAUSE);
																		 modeVOL = 1;
																		 //memset(volCont, '\0', 41);
																		 /*j= currentVolume/5;
																		 TRACE(DEBUG_CRITICAL,"barras vol %i\n", j);
																		for(i=0; i<j; i++)
																		{
																			volCont[i]=SPECIAL_CHAR_STOP;
																			
																			 TRACE(DEBUG_CRITICAL,"INC vol\n");
																			  TRACE(DEBUG_CRITICAL,"i vol %i\n", i);
																			 
																		}*/
																		
																		/*snprintf(line7, 128, "%s",volCont);*/
															
																			// TRACE(DEBUG_CRITICAL,"VOLUMEN+7\n");
																		 setline(7, line8);
																		  //TRACE(DEBUG_CRITICAL,"VOLUMENset\n");
																		/* setline(6, line7);
																		 sleep(1);
																		 setline(6, " ");*/
																		

																		 break;
                                                                    case KEY_VOL_MINUS: // Vol--
																		
                                                                        TRACE(DEBUG_CRITICAL,"VOLUMEN-\n");
                                                                        changeVolume(-5);
																		 if (!pauseAudioFlag)
																		 {
                                                                      		snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
																			
																		 }
																		 else
																			snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PAUSE);
																		 modeVOL = 1;
																		/* j= currentVolume/5;
																		TRACE(DEBUG_CRITICAL,"barras vol %i\n", j);
																		memset(volCont, '\0', 41);
																		for(i=0; i<j; i++)
																		{
																			volCont[i]=SPECIAL_CHAR_STOP;
																			 TRACE(DEBUG_CRITICAL,"INC vol\n");
																			 TRACE(DEBUG_CRITICAL,"i vol %i\n", i);
																		}
																		
																		snprintf(line7, 128, "%s",volCont);
																		 TRACE(DEBUG_CRITICAL,"VOLUMEN+7\n");*/
																		 setline(7, line8);
																		/* setline(6, line7);
																		 sleep(1);
																		 setline(6, " ");*/
																		
																		 break;
                                                                    case KEY_STANDBY: //StandBy
                                                                        TRACE(DEBUG_CRITICAL,"StandBy\n");
                                                                        pthread_mutex_lock(&systemRunningLock);
                                                                        if (!systemRunning)
                                                                        {
                                                                            pthread_mutex_unlock(&systemRunningLock);
                                                                            //pthread_create(&mainThread, NULL, (void*) &threadManager, NULL);
																			//5.99X plat 683
																			pthread_create(&playThread, NULL, (void*) &playAudio, NULL);/// Se crea el hilo con la función playAudio
																			usleep(100000);//6.00B
																			pthread_create(&decodifThread, NULL, (void*) &decodificar, NULL);/// Se crea el hilo con la función decodificar
																			usleep(100000);//6.00B
																			pthread_create(&mainThread, NULL, (void*) &pubManager, NULL);// Se crea el hilo del manager de publicidad
																			usleep(100000);//6.00B
																			pthread_create(&canThread, NULL, (void*) &canManager, NULL);// Se crea el hilo del horario de canales MB Julio 2009
																			usleep(100000);//6.00B
																			pthread_create(&estatusThread, NULL, (void*) &estatusControl, NULL);// Se crea el hilo de CONTROL DE LA TRAMA INFO MB Febrero 2010
																			usleep(100000);//6.00B
																			if (strcmp("S", config[74]) == 0)
																			{
																				pthread_create(&reproControlThread, NULL, (void*)&reproControl, NULL);
																				usleep(100000);//6.00B
																			}
																			systemRunning = 1;
                                                                            if (stat(STBYFILE, &st)==0) remove(STBYFILE);
                                                                            
                                                                            pthread_mutex_lock(&standByLock);
                                                                            standByState = 0;
                                                                            pthread_mutex_unlock(&standByLock);
																			YX_API_FRP_Control_PowerLed(1);
																			YX_API_LCD_Set_Display(1);//febrero 2013
																			
                                                                        }
                                                                        else
																		{
                                                                            pthread_mutex_unlock(&systemRunningLock);
                                                                            
                                                                            pthread_mutex_lock(&standByLock);
                                                                            if (standByState==0)
																			{
                                                                                sendAliveC(config[4]);
																				sendStatus();//6.00B
                                                                                standByState = 1;
                                                                                pthread_mutex_unlock(&standByLock);
                                                                                
                                                                               /* pthread_mutex_lock(&pauseAudioLock);
                                                                                if (pauseAudioFlag==0)
                                                                                {*/
                                                                                    /*pthread_mutex_unlock(&pauseAudioLock);
                                                                                    pauseAudio(1);*/

                                                                                //}
                                                                               // pthread_mutex_unlock(&pauseAudioLock);
																				if (pauseAudioFlag==0)
																				{
																					pthread_mutex_lock(&pauseAudioLock);
																					chgn = 1;
																					usleep(10000);
																					pauseAudioFlag=1;
																				}

                                                                                
                                                                                if ((fp = fopen(STBYFILE, "w"))!=NULL)
                                                                                {
                                                                                    fsync(fileno(fp));
                                                                                    fclose(fp);
                                                                                }
                                                                                //febrero 2013
                                                                               /* pthread_mutex_lock(&displayAccessLock);
                                                                                showWelcomeMsg(version);
                                                                                pthread_mutex_unlock(&displayAccessLock);*/
                                                                                YX_API_FRP_Control_PowerLed(0);
																				YX_API_LCD_Set_Display(0);//febrero 2013
                                                                            }
                                                                            else
																			{
																				/*pthread_mutex_unlock(&pauseAudioLock);
                                                                                pauseAudio(1);*/
																				if(!StandPause)
																				{
																					pthread_mutex_unlock(&pauseAudioLock);
																					pauseAudioFlag=0;
																				}																			
	
                                                                                pthread_mutex_lock(&displayAccessLock);
                                                                                 setline(5, " ");
																				 setline(6, " ");
                                                                                pthread_mutex_unlock(&displayAccessLock);
                                                                                
                                                                                if (stat(STBYFILE, &st)==0) remove(STBYFILE);
                                                                                
                                                                                standByState = 0;
                                                                                pthread_mutex_unlock(&standByLock);
                                                                                sendAliveA(config[4]);
																				sendStatus();//6.00B
                                                                                YX_API_FRP_Control_PowerLed(1);
																				YX_API_LCD_Set_Display(1);//febrero 2013

                                                                            }
																		
																		}
                                                                        break;
                                                                        
                                                                }
															}
                                                            else{
                                                                TRACE(DEBUG_CRITICAL, "No entro en el switch\n");
                                                            }
                                                            pthread_mutex_unlock(&processKeyLock);
                                                        }
                                                    
                                                    if (boxBlocked)
                                                    {
                                                        pthread_mutex_lock(&displayAccessLock);
                                                        showMessage(-1, 0, MSG_BAJA_0, MSG_BAJA_1, 0, 1);
                                                        pthread_mutex_unlock(&displayAccessLock);
                                                    }
                                                }//if forceConnection
											usleep(100);
                                            }//for

                                            
                                            return 0;
                                        }
                                        
                                        /*Esta funcion devuelve el punto de montaje en el que se encuentra montado
                                         un dispositivo USB; devuelve NULL si no hay dispositivos USB, By JCC*/
                                        
                                        char *damePuntoMontaje(void)
                                        {
                                            FILE *fp;
                                            char *linea;
                                            char *devolver;
                                            char *aux1;
                                            char *aux2;
											char * mnt;
                                            
                                            linea = (char *)malloc(sizeof(char) * 512);
                                            if(linea == NULL)
                                                return NULL;
                                            fp = fopen("/proc/mounts", "r");
                                            if(fp != NULL){
                                                while(fgets(linea, 512, fp) != NULL){ /*leemos fichero de texto*/


                                                       // if(strncmp(linea, "/mnt/usb2", 9) == 0){ /*es un disp USB*/
														mnt = strstr (linea,"/mnt/usb2");
														if(mnt != NULL){
															
															aux1 = strchr(linea, ' ');
                                                            aux1++;
                                                            aux2 = strchr(aux1, ' ');
                                                            devolver = (char *)malloc(sizeof(char) * (aux2 - aux1 + 1));
                                                            strncpy(devolver, aux1, aux2 - aux1);
                                                            *(devolver + (aux2 - aux1)) = '/';
                                                            *(devolver + (aux2 - aux1 + 1)) = '\0';
                                                            return devolver;
                                                        }
                                                    }
                                                    fclose(fp);
                                                    if(linea)
                                                        free(linea);
                                                }
                                                return NULL;
                                            }
                                            
                                            
                                            //Hilo de control Trama info MB febrero 2010
                                            void estatusControl(void *arg)
                                            {
                                                
                                                Date infoDate;
												
												struct tm pdh;
												time_t intps;
                                                
                                                for(;;)
                                                {
                                                    
													
													intps = time(NULL);
													localtime_r(&intps, &pdh);
													infoDate.minute = pdh.tm_min;
											                                                    
                                                    //if (infoDate.minute%15 == 0)
                                                    //if (timeHb.tm_min == 0 || timeHb.tm_min == 15 || timeHb.tm_min == 30 || timeHb.tm_min == 45)
                                                    {
                                                        sendStatus();
                                                        //writeLogConexion("Estatus enviado", 1);
                                                        TRACE(DEBUG_CRITICAL,"enviada la informacion de status al servidor!!!!!!.\n");
                                                        sleep(900);
                                                        
                                                    }
                                                    
                                                }
                                            }
                                            
                                            //MB Noviembre 2009 para guardar el valor de la zona horaria
                                            
                                            /* @brief lee el valor de la zona horario y lo guarda en la variable global hourZone
                                             */
                                            
                                            void dameHourZone(void)
                                            {
                                                char tmpHourZone[4];
                                                TRACE(DEBUG_CRITICAL, "Dentro de dame Hour zone\n");
                                                pthread_mutex_lock(&iniFileAccessLock);
                                                TRACE(DEBUG_CRITICAL, "Antes de copy config Hour zone\n");
                                                strncpy(tmpHourZone, config[64], 4);//MB Septiembre 2011 token
                                                TRACE(DEBUG_CRITICAL, "Despues de copy config Hour zone\n");
                                                pthread_mutex_unlock(&iniFileAccessLock);
                                                TRACE(DEBUG_CRITICAL, "Despues de copy2 config Hour zone\n");
                                                if (strlen(tmpHourZone)>0)
                                                {
                                                    hourZone = atoi(tmpHourZone);
                                                    TRACE(DEBUG_CRITICAL, "Hour zone dameHour %d\n", hourZone);
                                                    hourZone = hourZone * 3600;
                                                    TRACE(DEBUG_CRITICAL, "Hour zone en segundos dameHour %d\n", hourZone);
                                                }
                                                
                                            }
                                            
                                            //MB Octubre 2010 para purgado turbo
                                            
                                            /* @brief borra todos los mp3 que no esten en el fichreo my.cor sin limite de parada*/
                                            
                                            int clearNoProgFilesT(char* ord)
                                            {
                                                
                                                DIR *fdDir;
                                                struct dirent *d;
                                                char  fileName[128];
                                                struct stat st;
                                                struct tm pdh; 
                                                ErasableItem *item; 
                                                int i, elementosAlocatados = 0;
                                                int firsttime = 1;

												
                                                
                                                
                                                TRACE(DEBUG_CRITICAL, "Limpiando los ficheros no programados turbo\n");
                                                sendIniPurgado(NULL, config[4]);
                                                
                                                if(debugOn)
                                                {
                                                    strcpy(msgDebug,"Limpiando los ficheros no programados turbo");
                                                    sendDebug(NULL, config[4],msgDebug);
                                                }
                                                
                                                firstErasableItem = NULL;
                                                lastErasableItem = NULL;
                                                erasableItemCount = 0;
                                                
                                                fdDir = opendir(musicDir);
                                                
                                                if(fdDir == NULL){
                                                    TRACE(DEBUG_CRITICAL, "Error1\n");
                                                    return 0;
                                                }
                                                TRACE(DEBUG_CRITICAL, "Antes de entrar en el directorio %s\n", musicDir);
                                                
                                                do{
                                                    int limit = 100, insert = 1;
                                                    erasableItemCount = 0;
                                                    item = firstErasableItem;
                                                    while( (d = readdir(fdDir)) != NULL && limit){
                                                        
                                                        snprintf(fileName, 128, "%s%s", musicDir, d->d_name);
                                                        
                                                        TRACE(DEBUG_CRITICAL, "Archivo %s\n", fileName);
                                                        

                                                        if(insert)
                                                        {
                                                            if (stat(fileName, &st)==0){
                                                                localtime_r(&(st.st_mtime), &pdh);       
                                                                if(firsttime){ 
                                                                    elementosAlocatados++;
                                                                    if(limit != 100) item = item->nextItem;
                                                                    item = malloc(sizeof(ErasableItem));
                                                                }
                                                                
                                                                 item->insertDate.day = pdh.tm_mday;      
																 item->insertDate.month = pdh.tm_mon+1;   
																 item->insertDate.year = pdh.tm_year+1900;
																 item->insertDate.hour =  pdh.tm_hour;   
																 item->insertDate.minute = pdh.tm_min;   
																 item->insertDate.second = pdh.tm_sec;    
                                                                //strncpy(item->fileName, d->d_name, 25);
                                                                strncpy(item->fileName, d->d_name, 18);//MB septiembre 2010 para liberar memoria
                                                                item->programmed = 0;
                                                                
                                                                
                                                                insertErasableItem(item);
                                                                
                                                                limit--;
                                                            }
                                                        }
                                                    }
                                                    
                                                    TRACE(DEBUG_CRITICAL, "Fin lectura archivos!!!!!!!!\n");
                                                    
                                                    
                                                    checkProgrammedItems();
                                                    
                                                    item = firstErasableItem;
                                                    
                                                    TRACE(DEBUG_CRITICAL, "erasableItemCount!!!!!!!! %d\n",erasableItemCount);
                                                    
                                                    for (i=0;i<erasableItemCount;i++)
                                                    {
                                                        if (item->programmed == 0)
                                                        {
                                                            
                                                            snprintf(fileName, 128, "%s%s", musicDir, item->fileName);
                                                            
                                                            if (stat(fileName, &st)==0)
                                                            {
                                                                TRACE(DEBUG_CRITICAL, "Eliminando %s\n", fileName);
                                                                remove(fileName);
                                                            }
                                                        }
                                                        
#ifdef YUXING
                                                        TRACE(DEBUG_CRITICAL, "!!!!!!!!!!!!!!!!!!!!!!!!!!!Liberando fichero, numero: %d\n", i);
                                                        free(item);
                                                        TRACE(DEBUG_CRITICAL, "!!!!!!!!!!!!!!!!!!!!!!!!!!!Fichero liberado, numero: %d\n", i);
#endif
                                                        item = item->nextItem;
                                                        
                                                    }
                                                    
                                                    firstErasableItem = NULL;
                                                    lastErasableItem = NULL;//
                                                    
                                                } while(d != NULL);
                                                
                                                closedir(fdDir);
                                                
                                                TRACE(DEBUG_CRITICAL, "Terminando de limpiar los ficheros no programados\n");
                                                
                                                writeLogConexion("Borrados todos los ficheros no programados", 1);
                                                
                                                if(debugOn)
                                                {
                                                    strcpy(msgDebug,"Borrados ficheros con PURGARMP3");
                                                    sendDebug(NULL, config[4], msgDebug);
                                                }
                                                
                                                sendFinPurgado(NULL, config[4]);
                                                
                                                sync();
                                                
                                                if (!haveRegenprog)
                                                {
                                                    TRACE(DEBUG_CRITICAL,"Se va a enviar la trama UDP de Purgadomp3");
                                                    
                                                    pthread_mutex_lock(&iniFileAccessLock);
                                                    sendPurgadoMp3(config[4], ord);
                                                    writeLogConexion("PURGADOMP3 procesado", 1);
                                                    pthread_mutex_unlock(&iniFileAccessLock);
                                                    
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
                                                    
                                                    Semaforolog(ORDENESLOG,"Fin del procesado de ordenes\n\n\n");
                                                    
                                                    TRACE(DEBUG_CRITICAL,"Final de processOrdFile\n");
                                                    writeLogHilo(DEBUG_CRITICAL,"Final de processOrdFile\n");
                                                    
                                                    //MB Abril 2010
                                                    if(debugOn)
                                                    {
                                                        strcpy(msgDebug,"Final de processOrdFile");
                                                        sendDebug(NULL, config[4],msgDebug);
                                                    }
                                                    
                                                    sync();
                                                    system("reboot");
                                                }
                                                
                                                return 1;
                                                
                                            }
                                            
                                            //MB Noviembre 2010 para borrar archivo My.ord desde menu
                                            
                                            /* @brief Elimina todos los archivos de la carpeta ord
                                             */
                                            
                                            void deleteOrdMenu(void)
                                            {
                                                DIR *dir;
                                                char buf[256];
                                                struct dirent *d;
                                                dir = opendir(CNFORD);
                                                while((d=readdir(dir)))
                                                {
                                                    sprintf(buf,"%s%s",CNFORD,d->d_name);
                                                    printf("%s \n", buf);
                                                    remove(buf);
                                                }
                                                
                                                //Escribir borrado en log
                                                sync();
                                                
                                            }
                                            
                                            //MB Noviembre 2010 para borrar archivo My.cun desde menu
                                            
                                            /* @brief Elimina todos los archivos de la carpeta cun
                                             */
                                            
                                            void deleteCunMenu(void)
                                            {
                                                DIR *dir;
                                                char buf[256];
                                                struct dirent *d;
                                                dir = opendir(PUBDIR);
                                                while((d=readdir(dir)))
                                                {
                                                    sprintf(buf,"%s%s",PUBDIR,d->d_name);
                                                    printf("%s \n", buf);
                                                    remove(buf);
                                                }
                                                
                                                //Escribir borrado en log
                                                sync();
                                                
                                            }
											//5.99O Eliminamos todas las listas de la carpeta cor menos MY.COR

											/* @brief Elimina todos los archivos de la carpeta COR
											*/

											void deleteCorMenu(void)
											{
												DIR *dir;
												char buf[256];
												struct dirent *d;
												dir = opendir(CHNPLAYLISTFILE);
													while((d=readdir(dir)))
													{
													sprintf(buf,"%s%s",CHNPLAYLISTFILE,d->d_name);
													printf("%s \n", buf);
													if(strcmp(CHNFILE, buf)!=0)
														remove(buf);
													}
												
												dir = opendir(INDEXDIR);
													while((d=readdir(dir)))
													{
													sprintf(buf,"%s%s",INDEXDIR,d->d_name);
													printf("%s \n", buf);
													if(strncmp(INDEXLIST, buf, 17)==0)
														remove(buf);
													}
												
													sync();
												
											}
                                            
                                            //MB Noviembre 2010 para borrar archivo My.can desde menu
                                            
                                            /* @brief Elimina todos los archivos de la carpeta can
                                             */
                                            
                                            void deleteCanMenu(void)
                                            {
                                                DIR *dir;
                                                char buf[256];
                                                struct dirent *d;
                                                dir = opendir(CANDIRDLT);
                                                while((d=readdir(dir)))
                                                {
                                                    sprintf(buf,"%s%s",CANDIRDLT,d->d_name);
                                                    printf("%s \n", buf);
                                                    remove(buf);
                                                }
                                                remove(LASTNUMCHNFILECAN);//5.99O
                                                //Escribir borrado en log
                                                sync();
                                                
                                            }
                                            
                                            //MB Noviembre 2010 para borrar archivo My.can desde menu
                                            
                                            /* @brief Elimina todos los archivos de la carpeta can
                                             */
                                            
                                            void purgarCunMenu(void)
                                            {
                                                pthread_mutex_lock(&purgeLock);
                                                purgeCun = 1;
                                                clearNoProgFiles(0);
                                                pthread_mutex_unlock(&purgeLock);
                                                purgeCun = 0;
                                                //Escribir log
                                                sync();
                                            }

											int connectWifi(void){

                                            char strSSID[1024], strAuthMode[256], strEncryptType[256], strPwd[63]="";/*5.99astrPwd[20]="";*/

                                            FILE *fp;

                                            if((fp = fopen(WIFI_CONFIG, "r")))

                                            {

                                                fscanf(fp, "SSID=%s\n", strSSID);

                                                fscanf(fp, "AUTH=%s\n", strAuthMode);

                                                fscanf(fp, "ENCR=%s\n", strEncryptType);

                                                /*if(strcmp(strAuthMode, "OPEN")!=0)*/
												if(strcmp(strEncryptType, "NONE")!=0)

                                                    fscanf(fp, "PWD=%s\n", strPwd);

                                                fclose(fp);

                                            }

                                            else return 0;

                                            


                                            system("dhcpcd rausb0 -k");

                                            


                                            if(Yx_Set_Wifi_Devname("rausb0") <0 ){

                                                TRACE(DEBUG_CRITICAL, "Yx_Set_Wifi_Devname ERROR\n");

                                                return 0;

                                            }

                                            
											
											
                                            if(YX_API_WIFI_Net_InitWLAN()==-1){

                                                TRACE(DEBUG_CRITICAL, "No se encuentra dispositivo WIFI\n");

                                                return 0;

                                            }
											sleep(5);
											//5.99M Comentado para que localice una red oculta
											//int i, wlan_count, wlan_local = -2, wlan_exit = 0;
											//char ssid[1024];
											//char auth_mode[256];
											//char encrypt_type[256];
											//int signal_strength;
											//while(wlan_local<=0)
											//{
											//YX_API_WIFI_Net_ScanWLAN();
											//YX_API_WIFI_Net_GetWLANCount(&wlan_count);
											//if(wlan_count<=0){

											//	TRACE(DEBUG_CRITICAL, "No se encuentran redes WIFI\n");

           //                                     return 2;
											//}
											//
											//TRACE(DEBUG_CRITICAL, "wlan_count = %d\n", wlan_count);
											//TRACE(DEBUG_CRITICAL, "\n\nScan Result:\n");
											///*printf("wlan_count = %d\n", wlan_count);
											//printf("\n\nScan Result:\n");*/
											//
											//for(i = 0; i < wlan_count; i++){
											//	YX_API_WIFI_Net_GetWLANResult(i, ssid, &signal_strength, auth_mode, encrypt_type);
											//	TRACE(DEBUG_CRITICAL, "\n\n==== %d\n", i);
											//	TRACE(DEBUG_CRITICAL, "\tssid = %s\n", ssid);
											//	/*printf("\n\n==== %d\n", i);
											//	printf("\tssid = %s\n", ssid);*/
											//	if(strcmp(strSSID, ssid)==0){
											//		wlan_local = 1;
											//		wlan_exit = 1;
											//		break;
											//	}						

										
											//}
											//wlan_local++;
											//TRACE(DEBUG_CRITICAL, "wlan_count = %d\n", wlan_local);
											////printf("wlan_count = %d\n", wlan_local);
											//}


                                            
											/*if (wlan_exit)
											{*/

												YX_API_WIFI_Net_ConfigWLAN(strSSID, strPwd, strAuthMode, strEncryptType);

												if(YX_API_WIFI_Net_ConnectWLAN() == -1){

													TRACE(DEBUG_CRITICAL, "Imposible conectar a la wifi\n");

													return 0;

												}

	                                            
												system("dhcpcd rausb0 -d");
												if (!compruebaRedWifi()) 
												{
													TRACE(DEBUG_CRITICAL, "Error ip dhcp\n");
													return 0;

												}

												return 1;
											//}
											/*else
											{
												TRACE(DEBUG_CRITICAL, "No se encuentra la red wifi\n");

													return 2;
											}*/
                                        }


										int connectMobile(void){
                                            char usuario[51]="", password[51]="", telefono[10]="", dialComand[10]="";//5.99A
											char linea[512];
                                            FILE *fp;
											int error=0;
											char aux[100];
											char *res="\0";
                                            
                                       		/*if ((fp = fopen(MOBILE_CONFIG, "r")) != NULL)
											{
												while (fscanf(fp, "%s\n", aux) != EOF)
												{
													res = strstr(aux, "=");
													res++;
													switch (aux[0])
													{
														case 'U': strcpy(usuario, res); break;
														case 'C': 
														if (aux[1]=='A') strcpy(init, res);
														else strcpy(password, res);
														break;
														default: break;
													}
												}
												error = 1;
												fclose(fp);
											}*/
											//5.99A
											if ((fp = fopen(MOBILE_CONFIG, "r")) != NULL)
											{
  											while (fscanf(fp, "%s\n", aux) != EOF)
  											{
												res = strstr(aux, "=");
													res++;
												switch (aux[0])
												{
													case 'U': strcpy(usuario, res); break;
													case 'C': 
															strcpy(password, res);
													break;
													case 'T': strcpy(telefono, res); break;
													case 'L': strcpy(dialComand, res); break;
													

													default: break;
												}
											}
												error = 1;
    											fclose(fp);
											}

                                            else return 0;
											remove(PPP_LOG3G);
											sleep(1);
                                            char command[240];
                                            //sprintf(command, "/root/BIN/pppd file /root/CNF/Telefonica.3g connect '/root/BIN/schat -v \"\" \"AT\" \"\" \"ATDT*99***1# CONNECT\"' logfile /root/3g.log debug user \"%s\" password \"%s\"", usuario, password);
                                            //5.99A
											sprintf(command, "/root/BIN/pppd file /root/CNF/Telefonica.3g connect '/root/BIN/schat -v \"\" \"AT\" \"\" \"%s%s CONNECT\"' logfile /root/3g.log debug user \"%s\" password \"%s\"", dialComand, telefono, usuario, password);
											 TRACE(DEBUG_CRITICAL, "%s\n", command);
											system(command);
											sleep(1);
											fp = fopen(PPP_LOG3G, "r");
      										if(fp){
        										while(fgets(linea, 512, fp) != NULL){
							          				
          											if(strstr(linea, "LCP: timeout sending Config-Requests")) error = 0;
        										}
        										fclose(fp);
      										}

                                            return error;
                                        }

										//Hilo de control dias de conexion
                                            void fiveconnectionControl(void *arg)
											{
                                                
                                                int nforce;
												extern Date connCurrent;
												Date connDateStop;
												
	
												struct tm pdh;
												time_t intps;
												FILE *HourConFile;
												int changeDateCon = 0, connFive = 0;
												char *tmpBuff, *ptr, tmpStrBuff[FILEBUFFSIZE], lineBuffer[FILEBUFFSIZE];
												int tmp = 1, lineCounter = 0, waitF = 0;
                                                
                                                for(;;)
                                                {
													intps = time(NULL);
													localtime_r(&intps, &pdh);
												
													connCurrent.hour = pdh.tm_hour;
													connCurrent.minute = pdh.tm_min;
													connCurrent.second = pdh.tm_sec;
													connCurrent.day = pdh.tm_mday;
													connCurrent.month = pdh.tm_mon+1;
													connCurrent.year = pdh.tm_year+1900;

													

													////Marzo 2013
													//if(dateConnEnd)
													{
														if ((HourConFile= fopen(CONNENDFILE, "r")) != NULL)
														{
																pthread_mutex_lock(&iniFileAccessLock);
																
																if (readLine(HourConFile, lineBuffer, &lineCounter, NULL)>0)
																{
																	
																	strncpy(tmpStrBuff, lineBuffer, 41);
																}
																
																fclose(HourConFile);
																pthread_mutex_unlock(&iniFileAccessLock);

																dateConnEnd = 0;
																changeDateCon = 1;
														
														TRACE(DEBUG_CRITICAL, "tmpStrBuff : %s\n",tmpStrBuff);
												
														if ((ptr = strtok_rr(tmpStrBuff, ':', &tmpBuff))!=NULL)
														{
															
															if (strlen(ptr)>0)
															{
																tmp = atoi(ptr);
																TRACE(DEBUG_CRITICAL, "TMP : %d\n",tmp);
																if ((tmp>=0)&&(tmp<24)){ 							
																	connDateStop.hour = tmp;
																}
																TRACE(DEBUG_CRITICAL, "!!!!!!!!!!!!!!VALOR LEIDO,HORA ACTUALIZACION: %d\n",connDateStop.hour);
															}
														}
												
														if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
														{
															
															if (strlen(ptr)>0)
															{
																			
																tmp = atoi(ptr);
																if ((tmp>=0)&&(tmp<60)) 
																{
																	connDateStop.minute = tmp;
																}
																
															}
														}
														TRACE(DEBUG_CRITICAL, "!!!!!!!!!!!!!!VALOR LEIDO,HORA ACTUALIZACION: %d\n",connDateStop.minute);
														if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
														{
															
															if (strlen(ptr)>0)
															{
																			
																tmp = atoi(ptr);
																if ((tmp>=0)&&(tmp<60)) 
																{
																	connDateStop.second = tmp;
																
																}
																
															}
														}
														if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
														{
															
															if (strlen(ptr)>0)
															{
																			
																tmp = atoi(ptr);
																if ((tmp>0)&&(tmp<=31)) 
																{
																	connDateStop.day = tmp;
																
																}
																
															}
														}
														TRACE(DEBUG_CRITICAL, "!!!!!!!!!!!!!!VALOR LEIDO,HORA ACTUALIZACION: %d\n",connDateStop.day);
														if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
														{
															
															if (strlen(ptr)>0)
															{
																			
																tmp = atoi(ptr);
																if ((tmp>0)&&(tmp<=12)) 
																{
																	connDateStop.month = tmp;
																
																}
																
															}
														}
														TRACE(DEBUG_CRITICAL, "!!!!!!!!!!!!!!VALOR LEIDO,HORA ACTUALIZACION: %d\n",connDateStop.month);
														if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
														{
															
															if (strlen(ptr)>0)
															{
																			
																tmp = atoi(ptr);
																connDateStop.year = tmp;
																
																
															}
														}
														TRACE(DEBUG_CRITICAL, "!!!!!!!!!!!!!!VALOR LEIDO,HORA ACTUALIZACION: %d\n",connDateStop.year);


														}
														
													}
													
													if (checkTimeSecondsTwo(&connDateStop, &connCurrent)>= 172800 && (connCurrent.hour>=10 && connCurrent.hour<14 ))
													{
																
															
															TRACE(DEBUG_CRITICAL,"Mas de cinco diasssssssss\n");
																

																changeDateCon = 0;
																connFive = 1;
																//5.99X plat 683
																srand(time(NULL));
																waitF = rand()%61;
																sleep(waitF);
																waitF = 0;
													}	
																								
													
											        

													//Marzo 2013 para control de conexion 5 dias
														if(connFive == 1)
														{
															nforce = forceConnection(4);
															TRACE(DEBUG_CRITICAL,"Dos dias conexion nforce es %d\n", nforce);
															//5.99X plat 683
															if(nforce == 1)
															{
																//Sin conexion
																TRACE(DEBUG_CRITICAL,"Sin conexionnnnnnns\n");
															}
															else if(nforce == 4)
															{
																//En proceso de conexion
																pthread_mutex_unlock(&stopConnLock);
																pthread_mutex_unlock(&logConnLock);
																pthread_mutex_unlock(&forceConnectionLock);
																pthread_mutex_unlock(&changeIniLock);
																pthread_mutex_unlock(&connectionProcessLock);
																pthread_mutex_unlock(&iniFileAccessLock);
																pthread_mutex_unlock(&endConnWorkLock);
																
																stopConn = 1;
																
																TRACE(DEBUG_CRITICAL,"Dos dias salimos conexion nforce es %d\n", nforce);
																sleep(120);
																nforce = forceConnection(4);
																TRACE(DEBUG_CRITICAL,"22222222222Dos dias forzamos conexion nforce es %d\n", nforce);
															}
															// Si no podemos forzar conexion matamos hilo y volvemos a conectar
															TRACE(DEBUG_CRITICAL,"Esperando a que termineeeeeeeeeeeeeeeeeeeeee\n");
															connFive = 0;
															//pthread_mutex_lock(&displayAccessLock);
															setline(5, " ");
															setline(6, " ");
															//pthread_mutex_unlock(&displayAccessLock);
														}
                                                    sleep(600);
                                                    
												}
											}

//Para guardar el indice lista en memoria
void writeIndex(void)
{
	FILE *indexList;
	char fileIndex[24];
	char fileIndexsec[27];
	if(strcmp("SEC",config[73])==0)
	{
		snprintf(fileIndexsec, 27, "%s%ssec", INDEXLIST, currentChannel.id);
		indexList = fopen(fileIndexsec, "w+");
	}
	else
	{
		snprintf(fileIndex, 24, "%s%s", INDEXLIST, currentChannel.id);
		indexList = fopen(fileIndex, "w+");
		
	}
	if(indexList != NULL)
		{
			TRACE(DEBUG_CRITICAL,"Indexxxxxxxxxxxxxxxxxiepkmfk\n");
			//TRACE(DEBUG_CRITICAL,"dentro de DOWNLOADEDAMP3\n");
			fprintf(indexList, "%d\n",numPlayList[atoi(currentChannel.id)].indice);
			fflush(indexList);
			fsync(fileno(indexList));
			fclose(indexList);
			//writeLogConexion("Escrito el numero de ficheros musicales que faltan por decargar", 1);
			TRACE(DEBUG_CRITICAL, "index vuelta0\n");
		}
	TRACE(DEBUG_CRITICAL,"Indexxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx\n");
	
}


//Para leer el indice lista en memoria
int readIndex(void)
{
	FILE *indexList;
	char fileIndex[24];
	char fileIndexsec[27];
	newIndexFile = 0;
	if(strcmp("SEC",config[73])==0)
	{
		snprintf(fileIndexsec, 27, "%s%ssec", INDEXLIST, currentChannel.id);
		indexList = fopen(fileIndexsec, "r");
	}
	else
	{
		snprintf(fileIndex, 24, "%s%s", INDEXLIST, currentChannel.id);
		indexList = fopen(fileIndex, "r");
	}
	int read = 0;
	if(indexList != NULL)
	{
		fscanf(indexList, "%d", &read);
		TRACE(DEBUG_CRITICAL,"number %d\n",read);
		fclose(indexList);
	}
	else//5.99G
	{
		newIndexFile = 1;
	}

	return read;
}

//5.99M Funcion que llama al core y cfm
//return 0 OK 1 error
int peticionCore(char *ftpServer, char *idMac, char *strNomServer, char *strIdService, char *strFTPmode, char *strIpFtp, char *strFtpPort, char *strUser, char *strPassw, char *strModeFtp, char *strIdioma, int cnt)
{
	char *MAC;
	int nIntentos;
	int retMac;
	int error = 0;
    MAC = getMAC("eth0");
    if(MAC != NULL){
    CaesarCrypt(MAC, 0);
	retMac = listenerControlHttpMAC(MAC, ftpServer, idMac, strNomServer, strIdService, strFTPmode, strIpFtp, strFtpPort, strUser, strPassw, strModeFtp, strIdioma, cnt); 
    printf("vuelve maccccc 4\n");
	TRACE(DEBUG_CRITICAL, "RETMACCC  es %d\n", retMac);
	if (retMac)
	{
        //Muestra el mensaje de error y vamos al principio
        switch(retMac)
        {
			
            case 1:
                showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
				showMessage(-1, 0, MSG_MACERROR_0, MSG_WAIT, 3, 4);//6.00F plat 888
				sleep(5);
				//showMessage(tty_fd, 1, MSG_MACERROR_4, MSG_MACERROR_5, 3, 4);
				error = 1;
                //Equipo ya registrado
                break;
            case 2:
                showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
				showMessage(-1, 0, MSG_MACERROR_1, MSG_WAIT, 3, 4);
                sleep(5);
				error = 2;
                //No existe MAC
                break;
            case 3:
                showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
				showMessage(-1, 0, MSG_MACERROR_2, MSG_WAIT, 3, 4);
                sleep(5);
				error = 3;
                //Numero de serie erroneo
                break;
            case 4:
				showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
				showMessage(-1, 0, MSG_RED_ERR_7, MSG_WAIT, 3, 4);
                sleep(5);
				error = 4;
                //HTTP
                break;
            case 5:
                showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
				showMessage(-1, 0, MSG_CON_ERR_8, MSG_WAIT, 3, 4);
                sleep(5);
				error = 5;
                //Firewall
                break;
            case 6:
                showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
				showMessage(-1, 0, MSG_CON_ERR_7, MSG_WAIT, 3, 4);
                sleep(5);
				error = 6;
                //Puerto
                break;
            case 7:
                showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
				showMessage(-1, 0, MSG_CON_ERR_3, MSG_WAIT, 3, 4);
                sleep(5);
				error = 7;
                //Cable de Red
                break;
            case 8:
				showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
                showMessage(-1, 0, MSG_CON_ERR_3, MSG_WAIT, 3, 4);
                sleep(5);
				error = 8;
                //Imposible conectar
                break;
            case 9:
                showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
				showMessage(-1, 0, MSG_RED_ERR_7, MSG_WAIT, 3, 4);
                sleep(5);
				error = 9;

                break;
            case 10:
                showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
				showMessage(-1, 0, MSG_NO_EXISTE, MSG_WAIT, 3, 4);
                sleep(5);
				error = 10;
                //No existe fichero
                break;
			case 11:
				
                showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
				showMessage(-1, 0, MSG_MACERROR_6, MSG_WAIT, 3, 4);
                sleep(5);
				error = 11;
                //E_SC0028
                break;
			case 12:
				
				showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
                showMessage(-1, 0, MSG_MACERROR_7, MSG_WAIT, 3, 4);
                sleep(5);
				error = 12;
                //E_SC0029
                break;
			case 13:
				showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
                showMessage(-1, 0, MSG_MACERROR_8, MSG_WAIT, 3, 4);
                sleep(5);
				error = 13;
                //NO EXISTE CONTRATO
                break;
			case 14:
				showMessage(-1, 0, MSG_ERRORSDK, MSG_MACERROR_8, 1, 2);
				showMessage(-1, 0, MSG_MACERROR_4, MSG_WAIT, 3, 4);
                 sleep(5);
				 error = 14;
                //NO EXISTE ID servicio
                break;
			case 15:
				showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
                showMessage(-1, 0, MSG_RED_ERR_1, MSG_WAIT, 3, 4);
                 sleep(5); 
				 error = 15;
                //NO EXISTE IP CFM
                break;
			case 16: //5.99R
				/*showMessage(-1, 0, MSG_ERRORSDK, " ", 1, 2);
                showMessage(-1, 0, MSG_RED_ERR_1, MSG_WAIT, 3, 4);
                 sleep(5);  */           
                //NO EXISTE IP CFM
				error = 16;
                break;
            default:
                showMessage(-1, 0, MSG_BADREG_0, MSG_WAIT, 3, 4);
                sleep(5);
				error = 1;
                break;
        }
		return error;
    }
	return 0;

	}
}

//5.99x PLAT 699

int killProcessName(char *pName)
{
  DIR *dirp;
  struct dirent *d;
  char cmdName[256], binario[256];
  
  FILE *fp;

  dirp = opendir("/proc");
  if(dirp == NULL){
    TRACE(DEBUG_CRITICAL, "Error abriendo proc\n");
    return -1;
  }
  while( ( d = readdir(dirp)) != NULL ){
    int i;
    for(i = 0; i < strlen(d->d_name); i++)
      if( !isdigit(d->d_name[i]) )
	 break;
    sprintf(cmdName, "/proc/%s/cmdline", d->d_name);
    fp = fopen(cmdName, "r");
    if( fp ){
      if( fscanf(fp, "%s", binario) ){
	if( strstr(binario, pName) ){
	  if( kill(atoi(d->d_name), 9) == 0 ){
	    TRACE(DEBUG_CRITICAL, "!!!Proceso %s con PID %s matado con exito!!!\n", pName, d->d_name);
	    sprintf(cmdName, "/proc/%s", d->d_name);
		remove(cmdName);
		sleep(1);
	  }
	}
      }
      fclose(fp);
    }
  }
  closedir(dirp);
  return 0;
}

int seekProcessName(char *pName) 
{
   DIR *dirp;
  struct dirent *d;
  char cmdName[256], binario[256];
  
  FILE *fp;

  dirp = opendir("/proc");
  if(dirp == NULL){
    TRACE(DEBUG_CRITICAL, "Error abriendo proc\n");
    return -1;
  }
  while( ( d = readdir(dirp)) != NULL ){
    int i;
    for(i = 0; i < strlen(d->d_name); i++)
      if( !isdigit(d->d_name[i]) )
	 break;
    sprintf(cmdName, "/proc/%s/cmdline", d->d_name);
    fp = fopen(cmdName, "r");
    if( fp ){
      if( fscanf(fp, "%s", binario) ){
	if( strstr(binario, pName) ){
	  
	    TRACE(DEBUG_CRITICAL, "!!!Proceso %s con PID %s Encontrado!!!\n", pName, d->d_name);
	    return 0;
	}
	  }
      fclose(fp);
	}
  }
  closedir(dirp);
  return 1;
}

//PLat 888 6.00F
int ConFtpReintento(char *ftpServer, char *idMac, char *modeFtp, char *tmpStr)
{
	int tipo_error = 0;
	ftpDisconnect();
	tipo_error = 1;
	TRACE(DEBUG_CRITICAL, "CON REINTENTO ftp %s idMac %s modoFtp %s\n", ftpServer, idMac, modeFtp);
	if (ftpConnect(ftpServer))
	{
		TRACE(DEBUG_CRITICAL, "configureBox: Despues caesardecrypt\n");
		strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
		CaesarDecrypt(tmpStrA, 1);
		TRACE(DEBUG_CRITICAL, "USUARIO Y CLAVE: %s %s %s\n", config[48], config[49], tmpStr);
		if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
		{
			TRACE(DEBUG_CRITICAL, "configureBox: Depues del login\n");

			if (FtpChdir("./HMSIP2/ord/", netBuf))
			{

				TRACE(DEBUG_CRITICAL, "SERIE PETICION3: %s \n", idMac);
				snprintf(tmpStrB, 128, "%s.ord", idMac);
				snprintf(tmpStr, 128, "%s%s.ord", ordDir, idMac);
				TRACE(DEBUG_CRITICAL, "tmpStrB: %s \n", tmpStrB);
				TRACE(DEBUG_CRITICAL, "tmpStr: %s \n", tmpStr);

				if (FtpSize(tmpStrB, &size, FTPLIB_TEXT, netBuf))
				{
					if (strcmp(modeFtp, "P") == 0)
					{
						FtpOptions(1, 1, netBuf);
					}
					if (FtpGet(tmpStr, tmpStrB, FTPLIB_TEXT, netBuf))
					{
						tipo_error = 0;
					}
					else
						tipo_error = 1;
				}
				else tipo_error = 2;
			}
			else tipo_error = 3;
		}
		else tipo_error = 4;
	}
	else tipo_error = 5;

	return tipo_error;
}
                                            
