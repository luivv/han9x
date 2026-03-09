#ifndef __HILOIP_H__
#define __HILOIP_H__

//#define NETGEM
#include "./libFTP/ftplib.h"

#ifdef YUXING
#include <mad.h>
#endif

#include "./libLCD/liblcd.h"
#include "./libLCD/liblcdmsg.h"

#include "Lista.h"
#include "Internacionalizacion.h"
#include "horas.h"

#include <stdlib.h>

#include <dirent.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#include <sys/soundcard.h>
#include <sys/ioctl.h>



#include <linux/fb.h>

#include <termios.h>
#include <signal.h>


//Variables de control de reproduccion de las canciones
typedef struct infoFileList
{
    char artist[128];
    char track[128];
    char audioLength[6];
    char album[128];
    char year[5];
	//int secondsLength;
    int index;
    char playListID[10];
    char filename[128];
    int size;
    int headSize;
    void *fdm;
    struct infoFileList *next;
}inMemory;




#ifdef YUXING
#define HDMP "/root/"
#endif


///Tiempo por defecto de parada del disco duro para la funcionalidad de ahorro de energía:
#ifdef YUXING
#define DEFAULT_HDD_STANDBY 300
#endif



//Punto de montaje del dispositivo USB BY JCC
//char *USBMP;

//Fichero de Canales Musicales
#define CHNFILE			HDMP"COR/MY.COR"
//5.98
//playList de Canales Musicales
#define CHNPLAYLISTFILE			HDMP"COR/"
//Fichero temporal de canales de música
#define CHNFILETMP		HDMP"COR/My.cor.new" //MB enero 09
//Fichero de software teclado
#define UPHEX			HDMP"spainmusicbox.hex"
//Fichero de software sdk
#define UPYCF			HDMP"upgrade.ycf"
//Fichero para almacenar el último canal reproducido
#define LASTCHNFILE		HDMP"CNF/lastChannel"
//Fichero para almacenar el numero del último canal reproducido MB Noviembre 2011
#define LASTNUMCHNFILE		HDMP"CNF/lastNumChannel"
//Fichero para almacenar el numero del último canal del can 5.99H
#define LASTNUMCHNFILECAN		HDMP"CNF/lastNumChannelCan"
//Fichero temporal para almacenar el espacio libre en disco
#define FREESPACEFILE	HDMP"CNF/freeSpace"
//Fichero con los porcentajes máximo y objetivo de ocupación del disco
#define OCUFILE			HDMP"CNF/MY.OCU"
//Fichero temporal para almacenar la lista de ficheros MP3
#define MP3FILELIST		HDMP"CNF/fileList"
//Fichero con mensaje de error
#define ERRFILE			HDMP"CNF/MY.ERR"
//Fichero temporal durante borrado de disco
#define GARBAGEFILE		HDMP"CNF/Garbage.gb" //MB 17/06/09
//Fichero de mp3 descargados de publicidad
#define DOWNLOADEDCMP3		HDMP"CNF/downloadedCMP3" //MB Febrero 2010
//Fichero de mp3 descargados de musica
#define DOWNLOADEDAMP3		HDMP"CNF/downloadedAMP3" //MB Febrero 2010
//Fichero de mp3 descargados de publicidad
#define DOWNLOADEDCMP3COUNT		HDMP"CNF/downloadedCountCMP3" //5.98
//Fichero de mp3 descargados de musica
#define DOWNLOADEDAMP3COUNT		HDMP"CNF/downloadedCountAMP3" //5.98
//Fichero temporal para almacenar el tamaño de la carpeta mp3 MB septiembre de 2010
#define SIZEMP3	HDMP"CNF/mp3Size"
//Fichero temporal para almacenar el tamaño de la carpeta mp3 MB septiembre de 2010
#define SIZEMP3F HDMP"CNF/mp3SizeF"
//Fichero temporal para almacenar el tamaño en disco MB Septiembre 2010
#define	SPACEHDD	HDMP"CNF/HddSpace"
//Archivo de modo de conexion FTP
#define MODEFTP1 	HDMP"CNF/modeFtp"//MB NOVIEMBRE 2011
//Archivo configuracion server
#define SERVERS_FILE1 HDMP"CNF/serversConfig"
//5.98
#define SERVERS_FILE2 HDMP"CNF/serversConfigOld"
#define SERVERS_FILE3 HDMP"CNF/serversConfigClient"
#define SERVERS_FILE4 HDMP"CNF/serversConfigOnthespot"
#ifdef YUXING
//Archivo md5 chat
#define MD5_FILE HDMP"CNF/md5Chat"
//Archivo md5 pppd
#define MD5_FILE2 HDMP"CNF/md5Pppd"
//Archivo md5 hilo
#define MD5_FILE3 HDMP"CNF/md5"
//Archivo test red
#define NETTEST_FILE HDMP"CNF/telnet13"
//Archivo test ftp
#define NETTEST_FILE2 HDMP"CNF/testFTP.mp3"
#endif
#define IP_FILE  HDMP"CNF/ip"

//Fichero registro xml
#define REG_XML	HDMP"CNF/reg.xml"
#define REG_XMLERR	HDMP"CNF/registro"
//5.99M FICHERO conf autoinstalable recibida de core
#define AUTO_CNF_FILE	HDMP"CNF/autoCnf"
//Fichero de ultima cuña emitida
#define ULTEMISION		HDMP"CUN/emision" //MB Febrero 2011
//Identificador de canal
#define CHNID		 "CANAL"
//Identificador de canl2
#define CHNID2		 "CANAL="
//Identificador de nombre2 5.99A
#define CHNAME		 "NOMBRE="
//Identificador de lock2 5.99A
#define CHLOCK		 "LOCK="
//Identificador de horario canal MB Julio 2009
#define CHNIDHC		 "[HORARIOS]"
//Logitud del identificador de canal
#define CHNIDLEN	 4
///Movido a listaReproduccion.h
//Logitud de los códigos de los canales
#define CHNLEN		 6
//By MB Marzo 2009. Para nombre de los canales
//Identificador de nombre de canal
#define CHNMID		 "NOMBRE"
//Logitud del identificador de los nombres de los canales
#define CHNIDNAMELEN 5 
//Logitud de los nombres de los canales
#define CHNNAMELEN	 112
//MB Septiembre 2009. Para bloqueo de canales en .cor
//Identificador de bloqueo de canal
#define CHNLOCK		 "LOCK"
//Logitud del identificador de bloqueo de los canales
#define CHNLOCKLEN 4 

//Fichero de indice playList 5.98
#define INDEXLIST	"/mnt/hd/indexList" 
//Directorio de indice playList 5.99O
#define INDEXDIR	"/mnt/hd/"

//Directorio de canales
#define CANDIR					HDMP"CAN"//MB Julio 2009
#define CANDIRDLT					HDMP"CAN/"//MB Marzo 2010

//Directorio de LOG
#define LOGDIR					HDMP"LOG"
//Nombre base de los ficheros de log
#define DEBUGLOGLEVELHILO		DEBUG_CRITICAL
#define LOGFILEHILO				HDMP"LOG/HILOThread.log"
#define LOGFILE 				HDMP"LOG/HiloIP.log"
#define CONNECTIONCONTROLLOG	HDMP"LOG/ConnectionControl.log"
#define FORCECONNECTIONLOG		HDMP"LOG/forceConnection.log"
#define WRITELOGLOG				HDMP"LOG/WriteLog.log"
#define FTPCONNECTIONLOG		HDMP"LOG/FtpConnection.log"
#define REBOOTLOG				HDMP"LOG/Reboot.log"
#define ORDENESLOG				HDMP"LOG/Ordenes.log"
#define UDPLOG				    HDMP"LOG/log.udp" //By MB Julio  2009. Ruta archivo de log de conexión.
#define REPLOG				    HDMP"LOG/log.rep" //5.99T

//Directorio de bakcup
#define BACKDIR					HDMP"BACK"//PLAT 658 6.00
#define BKLOG				    HDMP"BACK/bk.tar"

//Tamaño máximo de cada fichero de log
#define LOGSIZE			102400
//Múero máximo de ficheros de log
#define LOGFILES		10

//Número máximo de canales
#define MAXCHN			50
//Número máximo de canciones por canal
#define MAXMP3CHN		5000
//Número máximo de contenidos publicitarios
#define MAXPUBITEMS		500
//Múmero máximo de descargas por conexión
#define MAXDOWNLOADS	5000
//Número máximo de ficheros a borrar por el Grabage Collector
#define MAXERASE		25000

//Número de contenidos por cada lista de reproducción
//#define PLAYLISTLEN		500
//#define PLAYLISTLEN		400 //MB Julio 2011 optimización de temas comentado 5.99A
//Longitud máxima del nombre de los ficheros
#define FILENAMELEN		64

//Fichero de cortes publicitarios
#define	PUBFILE			HDMP"CUN/MY.CUN"
//Fichero temporal de cortes publicitarios
#define	PUBFILETMP			HDMP"CUN/MY.CUN.new"//MB enero 09
//Ficheros de /cun
#define PUBDIR			HDMP"CUN/" //MB Noviembre 2010
//Fichero de horario de cambio de canal y volumen
#define	CANFILE			HDMP"CAN/MY.CAN"
//Fichero temporal de horario de cambio de canal y volumen
#define	CANFILETMP			HDMP"CAN/MY.CAN.new"//MB enero10

//Puerto destino de las tramas UDP enviadas al Servidor
#define	UDPPORT			6768

//Volumen máximo del sistema
#define MAXVOL			100
//Volumen de referencia
#define REFVOL			50
//Volumen mínimo
#define MINVOL			0
//Duracón en segundos del efecto Fade-Out
#define FADETIME		8//5
//Dispositivo mezclador
#define MIXER			"/dev/mixer"

//Dispositivo de Audio y parámetros asociados
#define DEV_DSP			"/dev/dsp"
#define DSP_FRAGSHIFT	10
#define AUDIO_CHUNK	( 1 << (DSP_FRAGSHIFT))
#define AUDIO_BUFSIZE	((AUDIO_CHUNK) * 32)

//Dispositivo LCD para la gestión del Display
#define DEV_LCD			"/dev/lcd"
//Dispositivo Terminal 0 para gestión de Botones
#define DEV_TERM		"/dev/tty0"

//Intervalo de tiempo en segundos entre las comprobaciones 
//de hora de comienzo de conexión
#define CONNCHKINTERVAL	20
// Tiempo de espera entre el envío de la trama CONEXION
// al servidor UDP y la conexión al servidor FTP
#define FTPWAITTIME		20  //10 Se cambia el valor de 10 a 20 tal y como se pide en las especificaciones del combo
//Tiempo de espera en milisengundos entre dos conexiones
//consecutivas al servidor FTP
#define FTPKEEPALIVE	250000

//Número de órdenes procesables
#define SERVERORDERS	14 //MB Octubre. Añadimos una nueva orden
#define SERVERORDERSSDK	3  //Marzo 2013 para ordenes de actualizacion SDK 

//Fichero para identificar si el equipo está bloqueado
#define BLOCKFILE		HDMP"CNF/block"
//Fichero para identificar si el equipo está registrado
#define BOOTFILE		HDMP"CNF/boot"
//Fichero para identificar si el regenprog idiomas 5.99c
#define BOOTLANGFILE		HDMP"CNF/idiomasDown"
//Fichero para identificar si el equipo es conectado
#define CONNFILE		HDMP"CNF/connectedBox"
//Fichero que identifica si el equipo está en estado de standBy
#define STBYFILE		HDMP"CNF/standBy"
//Fichero que identifica si el equipo está en estado de pausa 5.99c
#define PAUSEFILE		HDMP"CNF/pause"
//Fichero que almacena el nivel de volumen actual
#define VOLFILE			HDMP"CNF/volumeLevel"
//Fichero que almacena los canales que se encuentran bloqueados
#define BLOCKCHN		HDMP"CNF/blockedChannels"
//Almacena los nombres de las canciones descargadas de forma incompleta
#define UNCOMPFILE		HDMP"CNF/uncompletedFiles"
//Almacena temporalmente las canciones incompletas para evitar problemas por cortes de ejecución
#define UNCOMPFILETMP	HDMP"CNF/uncompletedFiles.tmp"
//Almacena la ultima fecha de conexion
#define CONNENDFILE     HDMP"CNF/endConnection"
//5.99T  fichero contador de arranques
#define INITFILE     HDMP"CNF/initBox"
//6.00 Archivo identificador stb
#define IDFILE     HDMP"CNF/serial"
//Directorio del servidor FTP donde se encuentran
// las nuevas versiones de software en el servidor
#define SRVSWDIR		"./HMSIP2/sw"
//Directorio del servidor donde los equipos almacenan los logs
#define SRVLOGDIR		"./HMSIP2/log"
//Directorio del servidor donde se encuentran las nuevas versiones de idiomas.
#define SRVMENDIR		"./HMSIP2/MEN"
//Directorio del servidor donde se encuentran las nuevas versiones del archivo My.can.
#define SRVCANDIR		"./HMSIP2/CAN"
//Directorio del servidor donde se encuentran las nuevas versiones del archivo My.ini que contiene el equipo.MB Febrero 2010
#define SRVUPLOADCNF	"./HMSIP2/uploadini"
//Directorio del servidor donde los equipos almacenan los logs DE AUDITORIA 5.99T
#define SRVUPLOGAUDIT	"./HMSIP2/rep/"

//Hora de ejecución del Garbage Collector. Por Defecto 4:00
#define GCSTART			4

typedef struct buffer 
{
	unsigned char const *start;
	unsigned long length;
} Buffer;

/*Estos tipos han sido movidos a listaReproduccion.h*/
/*
 //Item mp3
 typedef struct mp3Item
 {
 char id[10];
 char fileName[25];
 Date playAllowTime, playDenyTime;
 int priority;
 int inPlayList;
 struct mp3Item *nextItem, *backItem;
 struct mp3Item *nextRndItem, *backRndItem;
 
 } Mp3Item;
 
 //Contenedor
 typedef struct container
 {
 int priority;
 Mp3Item *firstItem, *lastItem;
 Mp3Item *firstRndItem, *lastRndItem;
 int mp3Count, mp3RndCount;
 char *lastContainerSong;
 } Container;
 
 //Canal
 typedef struct channel
 {
 char id[CHNLEN+1];
 Container containerList[5];
 int mp3ChnCount;
 char *lastChannelSong;
 int bloqueado;
 } Channel;
 */

//Item a descargar
typedef struct downloadItem
{
	//char fileName[25];
	char fileName[18]; //MB septiembre 2010 reducimos tamaño para liberar memoria
	int channelOwner;
} DownloadItem;


//Orden del Servidor
typedef struct serverOrder
{
	char order[16], keyCode[16], auxArg[16], mds[33], mdc[33], mdp[33];//MB mayo 2010
	int mustProcess;
} ServerOrder;

//Item a Borrar
typedef struct erasableItem
{
	Date insertDate;
	//char fileName[25];
	char fileName[18]; //MB septiembre 2010 reducimos tamaño para liberar memoria
	int programmed;
	struct erasableItem *nextItem;
} ErasableItem;


typedef struct progChannel
{
	int id;
	Date progDate;
} ProgChannel;

//Version de la Aplicación -> Movido a HiloIP.c
//static char *version = "v3.9";

FILE *logFile;
char logFileName[128];
int currentLogFile;

//Directorio de contenidos musicales
//static char *musicDir = "/tmp/mnt/hda2/MP3/";
//Directorio de contenidos de publicidad
//static char *pubDir = "/tmp/mnt/hda2/CUNIAS/";
//Directorio donde se almacena el fichero de ordenes recogido del servidor -> Movido a HiloIP.c
//static char *ordDir = "/tmp/mnt/hda2/ORD/";
//Directorio de log -> movido a hiloIP.c
//static char *logDir = "/tmp/mnt/hda2/LOG/";
//Directorio donde se monta el dispositivo USB NO ES VARIABLE GLOBAL BY JCC 
//static char *usbDir = "/tmp/mnt/sda1/";

//Fichero de Idiomas
#define LANGS 		HDMP"LANGS/MENSAJESHY."
//Fichero de configuración
#define CFGFILE 		HDMP"INI/MY.INI"
//Fichero temporal de configuración
#define CFGFILETMP 		HDMP"INI/MY.INI.new"//MB enero09
//Ficheros de /ord
#define CNFORD			HDMP"ORD/" //MB Febrero 2010
//Fichero para identificar si el regenprog idiomas 5.99X plat 683
#define ORDBACK		HDMP"ORD/localb.ord"
//Etiqueta identificativa de fichero de configuración
#define CFGTAG			"[CONFIGURACION]"
//Número de parámetros reconocidos en el fichero de configuración
#define TOKENS		81 //80 5.99X ampliamos tamaño para añadir token
#define FILEBUFFSIZE	128
#define BUFFERSIZE 131072 //1024 * 128= 131072 (262144 = 256 * 1024)

/* Movidos al ParserConfig.c */
//Parámetros que pueden aparecer en el fichero de configuración
/*static char *tokens[TOKENS] = { "UDPLISTENER", "CONEXIONNORMAL", "PERIODO", "SEPARARCANALES", "ID", "MAXTIEMPODESCARGA",
 "FTP1", "PORT1", "PATH1", "PATHCUNIAS1", "PATHORD1", "PATHPLAYLIST1", 
 "PATHPLAYLISTCUNIAS1", "PATHINI1", "FTP2", "PORT2", "PATH2", "PATHCUNIAS2", "PATHORD2",
 "PATHPLAYLIST2", "PATHPLAYLISTCUNIAS2", "PATHINI2", "FTP3", "PORT3", "PATH3",
 "PATHCUNIAS3", "PATHORD3","PATHPLAYLIST3", "PATHPLAYLISTCUNIAS3", "PATHINI3", "FTPUSER",
 "FTPPWD", "NIVELLOG", "PASSWD", "ERRMSG", "REINICIO", "USUARIO_RTB", "CLAVE_RTB",
 "TELEFONO", "PREFIJO", "MODO_DNS", "DNS", "DNS2", "MODO_AUT", "CADENA_INIT"};
 
 //Valores por defecto para los parámetros de configuración
 static char *defaultTokens[TOKENS] = {  "m10.hilomusical.com", "01:00", "1", "N", "000000", "1:00",
 "m10.hilomusical.com", "21", "\\HMSIP2\\mp3\\", "\\HMSIP2\\cunias\\",
 "\\HMSIP2\\ord\\", "\\HMSIP2\\cor\\", "\\HMSIP2\\cun\\", "\\HMSIP2\\ini\\",
 "m10.hilomusical.com", "21", "\\HMSIP2\\mp3\\", "\\HMSIP2\\cunias\\",
 "\\HMSIP2\\ord\\", "\\HMSIP2\\cor\\", "\\HMSIP2\\cun\\", "\\HMSIP2\\ini\\",
 "m10.hilomusical.com", "21", "\\HMSIP2\\mp3\\", "\\HMSIP2\\cunias\\",
 "\\HMSIP2\\ord\\", "\\HMSIP2\\cor\\", "\\HMSIP2\\cun\\", "\\HMSIP2\\ini\\",
 "sthilodes", "GH40", "1", "PPXPP", "--- Error Fatal --- Reinicie el Equipo",
 "7", "mizarrtb@telefonicanet", "rtbmizar", "908200220", "",
 "%%cAUTOMATICO", "", "", "CHAP", ""};
 
 //Valores leidos del fichero de configuración
 char *config[TOKENS];
 //Indica si hay valor en el fichero para un parámetro determinado
 int checkTokens[TOKENS];
 */
/*Movidos a ftp.c
 //Ordenes pocesables
 static char *serverOrders[SERVERORDERS] = { "FICHINI", "PUBLICIDAD", "BASEMUSICAL",
 "DELETE", "GETLOG", "STOP", "START", "REGENPROG" };
 ServerOrder serverOrderList[SERVERORDERS];
 int serverOrderCount;
 */

///Movidos a AudioCom.c
///static int dsp_speed, dsp_stereo, dsp_format;
///static int audio;

///Movido al HiloIP.c
///volatile int substract = 0;

//Hilos de ejecución de la aplicación:
// playThread     -> Reproducción de Música
// pubThread      -> Reproducción de Publicidad
// fadeOutThread  -> Realiza el efecto de fade-out antes de la reproducción
//		     de un corte publicitario.
// connThread     -> Comprueba los periodos de conexion (inicio y fin)
// ftpThread      -> Procesa las ordenes del servidor y realiza las descargas
//		     de contenidos.
// mainTthread    -> Gestor de Threads.
// gcThread	  -> Recolector de Basura.
// testconnThread -> Testea el estado de la red para reconectar en caso de problema
// dhcpTestThread -> Encargado de eliminar los ficheros de configuracion dhcp cuando es necesario
// rebootThread   -> Rebota el sistema cada cierto tiempo.
///Movido al HiloIP.c
///pthread_t playThread = NULL, pubThread = NULL, fadeOutThread = NULL,
///	  connThread = NULL, ftpThread = NULL, mainThread = NULL, gcThread = NULL,
///       testconnThread = NULL, dhcpTestThread = NULL, rebootThread=NULL, watchdogThread=NULL;


///Movidos a mixer.c
///int mixerFD;
///int currentVolume, lastVolume;

///Movido a MADcom.c
///int lengthSeconds;
///Movido a HiloIP.c
///char audioLength[6];

///Movido a listaReproduccion.c
///Mp3Item mp3ItemList[MAXMP3CHN];
///Movido a HiloIP.c
///char channelList[MAXCHN][CHNLEN+1];

// Estructura para almacenar el bloqueo de los canales. (cec 9/2/05)
typedef struct canalesbl
{
	int bloqueado;
	char nombreCanal[CHNLEN+1];
} Canalesbl;

Canalesbl canalesBloqueados[MAXCHN];

// Estructura para almacenar el bloqueo de los canales. 5.98
typedef struct indiceLista
{
	int indice;
} IndiceLista;
IndiceLista numPlayList[MAXCHN];//5.98

int channelIdx[MAXCHN];

ProgChannel progChnList[MAXCHN];
int progChnCount;

///Movidos a HiloIP.c o a otros .c
///FILE *lcd = NULL;
///char line1[128], line2[128];
char logLine2[128];

netbuf *netBuf;
//Movido a parserconfig.c 
//static int configRR[] = {6, 14, 22};
//Movido a ftp.c
//static int configIndex ;
//Movidos a HiloIP.c
//static char tmpStrA[128], tmpStrB[128], tmpPath[128];
volatile int endConnWork;

DownloadItem downloadTmpItemList[MAXDOWNLOADS], downloadItemList[MAXDOWNLOADS];
DownloadItem downloadMusicItemList[MAXDOWNLOADS];
int channelIndex[MAXCHN+1], channelLimit[MAXCHN+1], channelLimitCount;
int downloadFileCount;
int downloadFileCountMusic;

int hdd, obj;
ErasableItem *firstErasableItem, *lastErasableItem;
int erasableItemCount;

//void clear_dsp_buf();
//void send_dsp(unsigned char);
//int setVolume(int, int);
void clearExit();
void pauseAudio();
char* trim(char*);
void fatalErrorMsg();
int copyFile(char *file1, char *file2);
void deleteOrdFile();
int checkConnLog();
void writeLog(char *info, int level, int debug);
void writeLogHilo(int level, char traza[100]);
void Semaforolog(char fichero[100], char traza[100]);
int readLine(FILE *filePtr, char *buff, int *lineCounter, char *fakeRead);
void memLoadClean();
int getMem();
void pausaControl();//5.99A

///By DVMC: estas funciones tienen que ser visibles desde listenerControl.c
int forceConnection(int type);
void cleanBox();
void changeChannel(int offset, int origen);

//By JCC
char *damePuntoMontaje(void);
void estatusControl(void *arg);//MB febrero 2010
void dameHourZone(void);//MB Marzo 2010
void writeIndex(void);//5.98
int readIndex(void);//5.98
#ifdef YUXING
int getHDSpace(void);//MB Septiembre 2010
#endif
int clearNoProgFilesT(char* ord); //MB octubre 2010
int getFreeHDSpace(); //MB Octubre 2010 no estaba definida
int clearNoProgFiles(int type);//MB Octubre 2010 no estaba definida

void deleteOrdMenu(void);//MB Noviembre 2010
void deleteCunMenu(void);//MB Noviembre 2010
void deleteCanMenu(void);//MB Noviembre 2010
void purgarCunMenu(void);//MB Noviembre 2010

int connectMobile(void);
int connectWifi(void);
void fiveconnectionControl(void *arg);//Marzo 2013
int peticionCore(char *ftpServer, char *idMac, char *strNomServer, char *strIdService, char *strFTPmode, char *strIpFtp, char *strFtpPort, char *strUser, char *strPassw, char *strModeFtp, char *strIdioma, int cnt);//5.99M
void deleteCorMenu(void);//5.99O
int killProcessName(char *pName);
int seekProcessName(char *pName); 
int ConFtpReintento(char *ftpServer, char *idMac, char *modeFtp, char *tmpStr); //6.00F plat 888
#endif
