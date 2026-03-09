#include "listenerControl.h"
#include "libLCD/liblcd.h"
#include "libLCD/liblcdmsg.h"
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <fcntl.h>
/** @brief define la funcion gethostbyname() y la estructura hostent
 **/
#include <netdb.h>
/** @brief para la informacion del disco duro (funcion statfs() y estructura statfs)
 **/
#include <sys/vfs.h>
#include <curl/curl.h>//5.98
#include "HiloIP.h"
#include "MADcom.h"///definidos varios hilos
#include "parserConfig.h"
#include "tratamientos.h"/// para la funcion getControlCode
#include "udp.h"
#include "publicidad.h"
#include "HiloIP.h"
#include "ftp.h"
#include "encriptacion.h"
#include "logs.h"
#include "mixer.h"




/** @brief Fichero temporal para almacenar la informacion de capacidad y espacio del disco duro
 **/
#define HDINFOFILE	HDMP"CNF/HDinfo"

/** @brief Comando para escribir el fichero con la info del disco duro
 **/
#define WRITE_DISK_INFO_TEMP_FILE_COMMAND "df "HDMP" > "HDINFOFILE

/** @brief El caracter almohadilla (#) es el separador de los campos del mensaje (tanto recibido como enviado)
 **/
#define FIELD_SPLITTER "#"

 /** @brief (ID:) es el separador de los campos del mensaje core id
 **/
#define FIELD_ID ":"

 /** @brief (IPserver:) es el separador de los campos del mensaje core ftp
 **/
#define FIELD_FTP "IPserver:"

///** @brief Path del fichero ejecutable HiloIP
//    
//    @details Para poder acceder al sistema de ficheros se necesita un fichero cualquiera en él.
//    	     El propio ejecutable es imposible que no esté, así que lo utilizo como fichero a
//    	     leer (ver función getHDDInfo())
// **/
//#define ANYFILE HDMP"bin/HiloIP"

/** @brief Indice del ID de la caja en la variable config[]
 **/
#define BOX_ID 4

/** @brief Indice de la IP del servidor que recibe las respuestas en la variable config[]
 **/
#define UDP_LISTENER 0

/** @brief Longitud maxima del mensaje de respuesta al comando ESTATUS
 **/
#define MAX_LENGTH_RESPONSE 200 //MB febrero 2010 ampliamos el tamaño de la trama

/** DEFINICION DE TIPOS DE DATO **/

/** @enum
 *  @brief tipo devuelto por la funcion verifyRemoteAddress
 **/
typedef enum
{
	INVALID_ADDRESS,///< El servidor que envia la trama no es un servidor FTP reconocido
	VALID_ADDRESS   ///< El servidor que envia la trama es un servidor FTP reconocido
}tRemoteAddressOK;

/** @enum
 *  @brief codigos de error durante el procesado de las tramas UDP
 **/
typedef enum
{
	RECIPIENT_NOT_FOUND,	///< No se ha podido obtener el destinatario del mensaje
	WRONG_FORMAT,		///< Error en el formato del mensaje procesado
	COMMAND_UNKNOWN,	///< Comando no se ha podido identificar
	MESSAGE_OK		///< El mensaje se ha procesado correctamente
}tProcessMessageResult;



/** @enum
 *  @brief comandos leidos de los mensajes UDP
 **/
typedef enum
{
	CONECTATE,
	ESTATUS,
	REBOOT,//Aqui estaba RESETEAR
	CANAL,
	PURGAR,
	CUNIA,
	RESETEAR,//MB ENERO 2010
	PURGARCUN,//MB ENERO 2010
	DELETEORD,//MB FEBRERO 2010
	GETINI,//MB Febrero 2010
	DELETECAN,//MB Marzo 2010
	DEBUGON, //MB Abril 2010
	DEBUGOFF,//MB Abril 2010
	PAUSA, //MB Diciembre 2011
	VOLPLAYER, //DEMO 5.99P
	SNTP,   // TAREA 25 6.00 PLAT 293
	CONFIG, // 6.00 PLAT 658
	N_COMMANDS ///< Este valor indica siempre el numero de comandos diferentes que se pueden recibir (si se añaden
}tCommand;	   ///  nuevos comandos no será necesario redefinirla, pero siempre hay que dejarla en último lugar)

/** @enum
 *  @brief comandos leidos de los mensajes UDP 6775 5.99X plat 683
 **/
typedef enum
{
	MMDReset,
	TELNET,
	N_COMMANDSB ///< Este valor indica siempre el numero de comandos diferentes que se pueden recibir (si se añaden
}tCommandB;	   ///  nuevos comandos no será necesario redefinirla, pero siempre hay que dejarla en último lugar)

/** @enum
 *  @brief codigos de error en el procesado del cambio de canal
 **/
typedef enum
{
	CHANNEL_LIST_EMPTY,	///< La lista de canales esta vacia (no se ha procesado el cambio de canal)
	SAME_CHANNEL,		///< El nuevo canal es el mismo que el actualmente sintonizado
	CHANNEL_CHANGE_OK	///< Se ha realizado correctamente el cambio de canal
}tChannelChangeResult;
//MB Diciembre 2011
char *stringCommands[N_COMMANDS] = {"CONECTATE","ESTATUS","REBOOT","CANAL","PURGAR","CUNIA","RESETEAR","PURGARCUN","DELETEORD","GETINI","DELETECAN","DEBUGON","DEBUGOFF", "PAUSA", "VOLPLAYER", "SNTP", "CONFIG"};///< Cadenas de posibles comandos recibidos
//5.99X plat 683
char *stringCommandsB[N_COMMANDSB] = {"MMDReset", "TELNET"};///< Cadenas de posibles comandos recibidos
bool requiresParameter[] =
{
	FALSE, ///< CONECTATE
	FALSE, ///< ESTATUS
	FALSE, ///< REBOOT
	TRUE,  ///< CANAL
	FALSE,  ///< PURGAR
	TRUE,   ///< CUNIA
	FALSE,	///< RESETEAR
	FALSE,	///< PURGARCUN
	FALSE,	///< DELETEORD
	FALSE,  ///< GETINI
	FALSE,	///< DELETECAN
	FALSE,  ///< DEBUGON
	FALSE,	///< DEBUGOFF
	TRUE,    ///< PAUSA
	TRUE,	///< VOLPLAYER
	TRUE,	//< SNTP
	FALSE	// CONFIG 6.00 PLAT 658
};///< Indica si un comando recibido requiere ademas extraer un parametro del mensaje

//5.99X plat 683
bool requiresParameterB[] =
{

	FALSE,	///< MMDReset
	FALSE	///< TELNET

};///< Indica si un comando recibido requiere ademas extraer un parametro del mensaje

const int CHANNEL_UNKNOWN = -1;///< Codigo de error devuelto por la funcion translateChannel si el canal no se encuentra en la lista de canales
int conUdp = 0;
//5.98
const char data[]="this is what we post to the silly web server";//5.98
struct WriteThis {
  const char *readptr;
  long sizeleft;
};

/** FIN DEFINICION DE TIPOS DE DATO **/

/** DECLARACION DE VARIABLES DE OTROS MODULOS **/
extern char *config[];/// Definida en parserConfig.c

/// VARIABLES PARA EL MANEJO DE CAMBIO DE CANAL:
extern pthread_mutex_t chnFileAccessLock;
extern pthread_mutex_t pubPlayingLock;
extern pthread_mutex_t pauseAudioLock;
extern pthread_mutex_t displayAccessLock;
extern pthread_mutex_t iniFileAccessLock; //MB Febrero 2010
extern pthread_mutex_t endConnWorkLock; //MB Febrero 2010
extern pthread_mutex_t volumeLock; //MB Enero 2011

extern int lastChannelChange;
extern int pauseAudioFlag;
extern int pubPlaying;
extern int currentVolume, lastVolume, modeVOL;//MB Enero 2011

extern volatile int activeChannel;///< canal sintonizado actualmente (en MADcom.c)
extern volatile int purgeCun;
extern volatile int endConnWork;//MB Febrero 2010

extern char channelList[MAXCHN][CHNLEN+1];
extern char tmpStrA[128], tmpStrB[128], tmpPath[128];//MB Febrero 2010
extern int channelCount;
extern char msgDebug[64];//MB Abril 2010
extern int configRR[];//MB Mayo 2011
extern int checkHz;//MB Diciembre 2011
extern volatile int stopPlaying;
extern char line8[];

/** FIN DECLARACION DE VARIABLES DE OTROS MODULOS **/

/** DEFINICION DE VARIABLES GLOBALES **/
unsigned short int purge = 0;///< Su valor indica si hay que purgar el disco duro, por indicación del comando remoto.
unsigned short int debugOn = 0;//MB Abril 2010 para control tramas debug.
static int configIndex ;//MB Mayo 2011
pthread_mutex_t purgeLock = PTHREAD_MUTEX_INITIALIZER;///< Mutex para controlar el acceso a la variable purge

/** DECLARACION DE FUNCIONES **/

/*********************************************************************
    @brief comprueba que el servidor que envia la trama es valido
    @param serverIP IP del servidor a comprobar
    @returns VALID_ADDRESS / INVALID_ADDRESS

    @see listenerControl
    @see isServer
*********************************************************************/
tRemoteAddressOK verifyRemoteAddress(struct in_addr);

/*********************************************************************
    @brief compara una IP con un servidor FTP valido
    @param IP a chequear
    @param servidor de referencia, leido del fichero de configuracion
    @returns true si es el servidor, false si no lo es o hay error

    @see verifyRemoteAddress
*********************************************************************/
bool isServer(char *, char *);

/**********************************************************************************
    @brief obtiene el destinatario de la trama UDP a partir de la misma
    @param trama UDP a procesar. Se retorna el mensaje sin el destinatario (E/S)
    @param valor donde se devolvera el ID del destinatario (salida)
    @returns MESSAGE_OK si correcto, codigo de error en otro caso

    @see listenerControl
**********************************************************************************/
tProcessMessageResult extractRecipient(char **, char *);

//MB Diciembre 2011
/**********************************************************************************
    @brief obtiene el destinatario de la trama HTTP a partir de la misma
    @param trama UDP a procesar. Se retorna el mensaje sin el destinatario (E/S)
    @param valor donde se devolvera el ID del destinatario (salida)
    @returns MESSAGE_OK si correcto, codigo de error en otro caso

    @see listenerControl
**********************************************************************************/
tProcessMessageResult extractRecipientMAC(char **, char *);

//6.00 PLAT
/**********************************************************************************
@brief obtiene el destinatario de la trama HTTP a partir de la misma
@param trama UDP a procesar. Se retorna el mensaje sin el destinatario (E/S)
@param valor donde se devolvera el ID del destinatario (salida)
@param valor donde se devolvera el FTP del destinatario (salida)
@returns MESSAGE_OK si correcto, codigo de error en otro caso

@see listenerControl
**********************************************************************************/
tProcessMessageResult extractRecipientCore(char **, char *, char *);


//5.99R
/**********************************************************************************
    @brief obtiene el mensaje de error de la trama generica a partir de la misma
    @param trama UDP a procesar. Se retorna el mensaje sin el destinatario (E/S)
    @param valor donde se devolvera el mensaje del destinatario (salida)
    @returns MESSAGE_OK si correcto, codigo de error en otro caso

    @see listenerControl
**********************************************************************************/
tProcessMessageResult extractRecipientGenerica(char **, char *);

/*****************************************************************************
    @brief compara el ID del destinatario del mensaje con el de la caja
    @param ID del destinatario extraido del mensaje
    @returns true si es esta caja es el destinatario, false en caso contrario

    @see listenerControl
    @see extractRecipient
*****************************************************************************/
bool verifyRecipient(char *);

/**********************************************************************************
    @brief procesa el mensaje, extrayendo el comando y parametro (si procede)
    @param mensaje a procesar
    @param comando extraido del mensaje (salida)
    @param parametro extraido del mensaje (NULL si no hay parametro) (salida)
    @returns MESSAGE_OK si correcto, codigo de error en otro caso

    @see listenerControl
    @see extractRecipient
**********************************************************************************/
//tProcessMessageResult processMessage(char *, tCommand *, char *);
tProcessMessageResult processMessage(char *, tCommand *, char *, char *, int type);//5.99X plat 683
/**********************************************************************************
    @brief procesa el comando
    @param comando a procesar
    @param parametro del comando (NULL si no procede)
    @returns COMMAND_OK si correcto, codigo de error en otro caso

    @see listenerControl
    @see processMessage
**********************************************************************************/
//tProcessCommandResult processCommand(tCommand, char *);
tProcessCommandResult processCommand(tCommand, char *, char *);//MB Enero 2011
tProcessCommandResult processCommandB(tCommand, char *, char *);//5.99X plat 683

/**********************************************************************************
    @brief realiza las operaciones necesarias para hacer un cambio de canal
    @param nuevo canal
    @returns CHANNEL_CHANGE_OK si correcto, codigo de error en otro caso

    @see processCommand
    @see getChannelIndex
    @see channelsInterval
**********************************************************************************/
//tChannelChangeResult remoteChannelChange(int);
tChannelChangeResult remoteChannelChange(int, int);//MB Enero 2011

/**************************************************************************************
    @brief recupera los datos del disco duro (tamaño y porcentaje libre)
    @param tamaño del disco duro (salida)
    @param porcentaje de disco duro libre (salida)
    @returns 0 si se obtiene la informacion correctamente, o -1 si ha habido error

    @see sendStatus
**************************************************************************************/
int getHDDInfo(long *, float *);

/**************************************************************************************
    @brief indica que se tiene que hacer una purga remota del disco duro
    @returns void

    @see processCommand
    @see garbageCollector
**************************************************************************************/
void remotePurge(void);

//5.98
static size_t write_callback(void *ptr, size_t size, size_t nmemb, FILE *stream)
{
  //static int first_time=1;
  char outfilename[FILENAME_MAX] ="body.out";
  static FILE *outfile;
  size_t written;
  printf("body1\n");
  printf("body1\n");
  printf("body1\n");
  //if(first_time)
  {
	  printf("body2\n");
	  //first_time=0;
	  outfile=fopen(REG_XML, "w+");
	  printf("body3\n");
	  if(outfile == NULL)
	  {
		  return -1;
	  }
	  fprintf(stderr,"The body is <%s>\n", outfilename);
  }
  printf("body4\n");
  written = fwrite(ptr,size,nmemb,outfile);
  fclose(outfile);
  return written;

}


/** FIN DECLARACION DE FUNCIONES **/


void listenerControl(void *arg)
{
  int sockfd;
  struct sockaddr_in my_addr;
  struct sockaddr_in remote_addr;
  socklen_t addr_len;
  int bytes_recv;
  char buf[MAXBUFRECV], tmpNotif[4];

  strcpy(tmpNotif, config[67]);////MB Septiembre 2011 token
  if(strstr(tmpNotif, "UDP"))//MB Abril 2010.
  {

  if( (sockfd = socket(AF_INET, SOCK_DGRAM, 0)) == -1){
    perror("socket");
  }
  
  TRACE(DEBUG_CRITICAL, "Inicializando listenerControl(), sockfd = %d\n", sockfd);

  my_addr.sin_family = AF_INET;
  my_addr.sin_port = htons(CONTROLPORT);
  my_addr.sin_addr.s_addr = htonl(INADDR_ANY);
  memset(my_addr.sin_zero, '\0', sizeof my_addr.sin_zero);
  
  TRACE(DEBUG_CRITICAL, "Inicializando socket de recepción de comandos remotos.\n");

  if( bind(sockfd, (struct sockaddr *) &my_addr, sizeof my_addr) == -1 ){
    perror("bind");
  }
  
  TRACE(DEBUG_CRITICAL, "Socket de recepción de comandos remotos inicializado.\n");

  while(1){
    TRACE(DEBUG_CRITICAL, "Esperando llegada de paquetes.\n");
    
    addr_len = sizeof(remote_addr);

#ifdef YUXING
    if( (bytes_recv = recvfrom(sockfd, buf, MAXBUFRECV - 1, 0, (struct sockaddr *) &remote_addr, &addr_len)) == -1)
#endif

    {
    	TRACE(DEBUG_CRITICAL, "Error en recv_from.\n");
        perror("recvfrom");
    }
    else
    {
	char recipientID[7];	///< ID del terminal destino de la trama recibida (se comprobara si este terminal es el destinatario de esa trama)
	char *message = buf;	///< Puntero al mensaje (para poder operar y extraer los campos)
	tCommand command;	///< Para almacenar el comando extraido del mensaje
	char param[20] = "";// Cambiado para  TAREA 25 6.00 PLAT 293, debe caber un formato de fecha v‡lida
				/// ****ATENCIÓN**** La longitud maxima puede ser insuficiente si se especifican nuevos tipos de parametro.
	char paramVol[4] = "";//MB Enero 2011
	
	//tRemoteAddressOK validServer;
	
	TRACE(DEBUG_CRITICAL, "Recibido paquete desde %s con longitud de %d bytes\n", inet_ntoa(remote_addr.sin_addr), bytes_recv);
	buf[bytes_recv] = '\0';
	TRACE(DEBUG_CRITICAL, "El contenido del paquete es %s\n", buf);
	//5.99X plat 417 no comprueba ip
	//validServer = verifyRemoteAddress(remote_addr.sin_addr);
	/////Se comprueba que la IP del servidor es valida, y si no es así se ignora el mensaje
	//if(validServer!=VALID_ADDRESS)
	//{
	//	TRACE(DEBUG_CRITICAL, "La IP %s no se reconoce como un servidor FTP valido. Trama ignorada.\n", inet_ntoa(remote_addr.sin_addr));
	//	//MB Abril 2010
	//	if(debugOn)
	//	{
	//	snprintf(msgDebug, 48, "La IP %s no es un FTP valido", inet_ntoa(remote_addr.sin_addr));
	//	msgDebug[strlen(msgDebug)-1] = '\0';
	//	sendDebug(NULL, config[4],msgDebug);
	//	}
	//	continue;
	//}

	/////El mensaje procede de un servidor conocido. Se comienza su procesado
	//TRACE(DEBUG_CRITICAL, "La trama proviene de un servidor conocido. Procesando el mensaje.\n");
	
	///Se intenta extraer el ID del destinatario de la trama
	if(extractRecipient(&message, recipientID)!=MESSAGE_OK)
	{
		///No se ha podido extraer (el formato del mensaje es erroneo)
		TRACE(DEBUG_CRITICAL, "Error al intentar extraer el destinatario de la trama UDP.\n");
		continue;
	}
	
	///El mensaje procede de un servidor conocido. Se comienza su procesado
	TRACE(DEBUG_CRITICAL, "ID del destinatario encontrado: %s. Procesando el mensaje %s.\n", recipientID, message);
	
	//5.99X plat 417
	if(strcmp("S",config[79])==0)
	{
		///Se comprueba si este terminal es el destinatario de la trama recibida
		if(!verifyRecipient(recipientID))
		{
			TRACE(DEBUG_CRITICAL, "Este terminal no se corresponde con el destinatario de la trama (%s). Trama ignorada.\n", recipientID);
			//MB Abril 2010
			if(debugOn)
			{
			snprintf(msgDebug, 48, "El terminal no es el destinatario(%s)", recipientID);
			msgDebug[strlen(msgDebug)-1] = '\0';
			sendDebug(NULL, config[4],msgDebug);
			}
			continue;
		}
	}
	
	///Una vez se ha verificado que la trama va destinada a esta caja, se extrae el comando.
	//if(processMessage(message, &command, param)!=MESSAGE_OK)
	if(processMessage(message, &command, param, paramVol, 0)!=MESSAGE_OK)//MB Enero 2011
	{
		TRACE(DEBUG_CRITICAL, "Error procesando el mensaje. Comando \"%s\" ignorado.\n", message);
		continue;
	}
	
	///Se tiene el mensaje procesado, separando comando y parametro
	TRACE(DEBUG_CRITICAL, "Mensaje procesado. Encontrados comando: %s y parametro: %s. Procesando comando remoto.\n", stringCommands[command], param);
	//MB Abril 2010
	if(debugOn)
	{
	snprintf(msgDebug, 48, "Comando:%s parametro:%s", stringCommands[command], param);
	msgDebug[strlen(msgDebug)-1] = '\0';
	sendDebug(NULL, config[4],msgDebug);
	}
	///Se procesa el comando recibido
	//if(processCommand(command,param)!=COMMAND_OK)
	if(processCommand(command,param, paramVol)!=COMMAND_OK)//MB Enero 2011
	{
		TRACE(DEBUG_CRITICAL, "Error procesando el comando %s. Operaciones no completadas.\n", stringCommands[(int)command]);
		continue;
	}	
    }
	usleep(100);
  }
  }
}//fin funcion listenerControl

tRemoteAddressOK verifyRemoteAddress(struct in_addr serverIP)
{
	//int serverList[] = {6, 14, 22};///< Son los indices que contienen servidores FTP en la variable config
	int serverList[] = {6, 20, 34};//MB Mayo 2011 token
	int lengthServerList = 3;///< longitud de la lista de servidores (si se añade alguno en
							      ///  posteriores versiones no hace falta modificar su valor.	
	int i;
	
	TRACE(DEBUG_CRITICAL, "verificando dirección remota...\n");

	for(i=0; i<lengthServerList; i++)
	{
		TRACE(DEBUG_CRITICAL,"Se va a comparar con el servidor %s\n",config[serverList[i]]);
		if (isServer(inet_ntoa(serverIP),config[serverList[i]]))
			return VALID_ADDRESS;
	}
	
	return INVALID_ADDRESS;
}//fin funcion verifyRemoteAddress

bool isServer(char *IPtoCheck, char *referenceServer)
{
	struct hostent *resolvedServer = gethostbyname(referenceServer);
	unsigned char *readIP;///< IP a comparar en cada iteracion del bucle
	
	int i=0;///Contador para el bucle
	
	TRACE(DEBUG_CRITICAL, "Se ha resuelto el servidor %s.\n", referenceServer);
	
	///NULL indica que el nombre no se ha podido resolver, por lo tanto la comparacion se devuelve false directamente
	if(resolvedServer == NULL)
	{
/** @brief La funcion hstrerror no esta definida en la version de sys/socket.h de NetGem
 **/
#ifdef YUXING
		TRACE(DEBUG_CRITICAL,"Error al intentar resolver el nombre del servidor: %s\n",hstrerror(h_errno));
#endif

		return FALSE;
	}
	
	///Si se resuelve el nombre del servidor, se procede a comparar IPtoCheck con las IPs del servidor resuelto
	do
	{
		char referenceIP[16];///< En esta cadena se pasa el valor de la IP actual del servidor
		
		TRACE(DEBUG_CRITICAL,"Se lee la IP de orden %d del servidor.\n",i);
		readIP = (unsigned char *)resolvedServer->h_addr_list[i];///Se asigna a readIP el valor i de h_addr_list y se compara con una
									 /// cadena vacia. Si strcmp devuelve 0 es que la cadena esta vacia y
									 /// se sale del bucle.
		sprintf(referenceIP,"%u.%u.%u.%u",readIP[0],
						  readIP[1],
						  readIP[2],
						  readIP[3]);/// Se compone la IP de referencia a partir de los bytes de la IP en h_addr_list[i]
		TRACE(DEBUG_CRITICAL,"Comparando el origen de la trama recibida con la IP %s\n",referenceIP);
		if(strcmp(referenceIP,IPtoCheck)==0)
		{
			TRACE(DEBUG_CRITICAL,"Se ha encontrado coincidencia con la IP %s\n",referenceIP);
			return TRUE;
		}
		TRACE(DEBUG_CRITICAL,"No se ha encontrado coincidencia con la IP %s. Se continúa buscando.\n",referenceIP);
		i++;/// Incremento del bucle.
	}//fin do... while
	while (resolvedServer->h_addr_list[i]!=NULL);
	
	TRACE(DEBUG_CRITICAL, "El servidor %s no se reconoce como valido.\n", referenceServer);
	
	return FALSE;/// En caso de no haberse encontrado la IP entre las de este servidor, se devuelve false
}//fin funcion isServer

tProcessMessageResult extractRecipient(char **message, char *ID)
{
	char *readPointer;///< La necesito para recorrer el mensaje
	char tmpNotif[4];
	strcpy(tmpNotif, config[67]);//MB Septiembre 2011 token
	if((readPointer = strtok(*message,FIELD_SPLITTER))==NULL)/// Significa que el ID del destinatario no se ha podido obtener del mensaje
	{
		TRACE(DEBUG_CRITICAL,"No puede encontrarse el ID del destinatario en el siguiente mensaje:\n\t%s\n",*message);
		return RECIPIENT_NOT_FOUND;
	}
	
	strcpy(ID,readPointer);
	
	///El destinatario se puede encontrar, se continúa procesando
	TRACE(DEBUG_CRITICAL,"Destinatario del mensaje encontrado:%s\n",ID);
	
	if (strlen(ID)!=6)/// El formato del ID del destinatario ha de tener 6 dígitos, en otro caso es incorrecto.
	{
		TRACE(DEBUG_CRITICAL,"ID de destinatario %s con formato incorrecto.\n",ID);
		return WRONG_FORMAT;
	}
	
	///El ID tiene seis dígitos, su formato es correcto. Se continúa procesando.
	TRACE(DEBUG_CRITICAL,"Formato de mensaje correcto. Se continúa el procesado del mensaje:\n\t%s\n",*message);

	if(strstr(tmpNotif, "UDP"))//MB Abril 2010.
	{
		if ((*message = strtok(NULL,""))==NULL)	/// Se busca con un separador nulo para que se devuelva el mensaje
		{					/// en *message hasta el final a partir del segundo token.
			TRACE(DEBUG_CRITICAL,"No puede encontrarse el mensaje una vez extraído el destinatario en el mensaje.\n");
			return WRONG_FORMAT;
		}
	}
	else if(strstr(tmpNotif, "TCP"))//MB Abril 2010.
	{
		if ((*message = strtok(NULL,"\r\n"))==NULL)
		{					/// en *message hasta el final a partir del segundo token.
			TRACE(DEBUG_CRITICAL,"No puede encontrarse el mensaje una vez extraído el destinatario en el mensaje.\n");
			return WRONG_FORMAT;
		}
	}
	
	TRACE(DEBUG_CRITICAL,"Destinatario extraído correctamente. Mensaje resultante: %s\n", *message);
			
	/// En caso de no haber encontrado ningun error se devuelve un codigo de que se ha extraido correctamente
	return MESSAGE_OK;/// el ID del destinatario
}//fin funcion extractRecipient

bool verifyRecipient(char *recipient)
{
	
	TRACE(DEBUG_CRITICAL,"Comparando destinatario del mensaje (%s) con ID local: %s.\n", recipient, config[BOX_ID]);
	
	if (strcmp(recipient,config[BOX_ID])==0)
	{
		TRACE(DEBUG_CRITICAL,"Identificado como destinatario del mensaje.\n");
		return TRUE;
	}
	
	TRACE(DEBUG_CRITICAL,"Este descodificador no es el destinatario del mensaje.\n");
	return FALSE;
}//fin funcion verifyRecipient

//tProcessMessageResult processMessage(char *message, tCommand *command, char *param)
tProcessMessageResult processMessage(char *message, tCommand *command, char *param, char *paramVol, int type)//MB Enero 2011
{
	char *readPointer = strtok(message,FIELD_SPLITTER);/// Se leen las partes del mensaje en readPointer
	bool identified=FALSE;///< Indica si se ha identificado el comando leído
	char fileName[16] = "";
	char playInmediato[1] = "";

	tCommand i;
	
	/// Si el comando no se ha podido leer, se devuelve error
	if (readPointer==NULL)
	{
		TRACE(DEBUG_CRITICAL,"No puede encontrarse el comando en el mensaje.\n");
		return WRONG_FORMAT;
	}
	
	/// En este bucle se busca si hay coincidencia entre la cadena recibida y alguna de las definidas
	/// como comandos validos
	//5.99X plat 683
	TRACE(DEBUG_CRITICAL,"tYPEEEEEEEE %d\n", type);
	if(type)
	{
		for (i=0; (i<N_COMMANDSB)&&!identified; i++)
		{
			TRACE(DEBUG_CRITICAL,"Valor con que comparamosB: %s - Valor recibidoB: %s\n", stringCommandsB[i], readPointer);
			if(strcmp(readPointer, stringCommandsB[i])==0)
			{
				TRACE(DEBUG_CRITICAL,"Comando identificadoB: %s\n", readPointer);
				*command = i;
				identified = TRUE;
			}
		}//fin for (i=0...)
	}
	else
	{
		for (i=0; (i<N_COMMANDS)&&!identified; i++)
		{
			TRACE(DEBUG_CRITICAL,"Valor con que comparamos: %s - Valor recibido: %s\n", stringCommands[i], readPointer);
			if(strcmp(readPointer, stringCommands[i])==0)
			{
				TRACE(DEBUG_CRITICAL,"Comando identificado: %s\n", readPointer);
				*command = i;
				identified = TRUE;
			}
		}//fin for (i=0...)
	}
	
	///Si el comando no ha podido ser identificado se devuelve un error
	if (!identified)
	{
		TRACE(DEBUG_CRITICAL,"No se ha podido identificar el comando %s.\n", readPointer);
		return COMMAND_UNKNOWN;
	}
	
	///Si el comando identificado necesita un parametro, se continua procesando el mensaje
	if ((!type) && requiresParameter[*command])//5.99X
	{
		/*if ((readPointer = strtok(NULL,FIELD_SPLITTER))==NULL)
		{
			TRACE(DEBUG_CRITICAL,"Parametro no encontrado.\n");
			return WRONG_FORMAT;
		}
		
		strcpy(param,readPointer);
		TRACE(DEBUG_CRITICAL,"Parametro encontrado: %s.\n", param);*/

		switch(*command)
		{
		case 5://5.99X plat 417
			if ((readPointer = strtok(NULL,FIELD_SPLITTER))==NULL)
			{
				TRACE(DEBUG_CRITICAL,"Parametro no encontrado.\n");
				return WRONG_FORMAT;
			}

			else
			{
				strcpy(fileName,readPointer);
				fileName[16]='\0';
				TRACE(DEBUG_CRITICAL,"Valor de parámetro: %s\n", fileName);
				strcpy(param, fileName);
				if ((readPointer = strtok(NULL,FIELD_SPLITTER))==NULL)
				{
					TRACE(DEBUG_CRITICAL,"Parametro volumen  no encontrado.\n");
					//return WRONG_FORMAT;
				}
				else
				{
				
				strcpy(playInmediato,readPointer);
			    playInmediato[1]='\0';
				strcpy(paramVol, playInmediato);
				TRACE(DEBUG_CRITICAL,"Parametro volumen encontrado: %s.\n", playInmediato);
				TRACE(DEBUG_CRITICAL,"Valor de parámetro: %s\n", fileName);


				}
			}
			
			//strcpy(param, fileName);
			/*strcpy(paramVol, playInmediato);*/
			TRACE(DEBUG_CRITICAL,"Parametro encontrado: %s.\n", param);
			break;

		case 3:
			if ((readPointer = strtok(NULL,FIELD_SPLITTER))==NULL)
			{
				TRACE(DEBUG_CRITICAL,"Parametro no encontrado.\n");
				return WRONG_FORMAT;
			}
			else
			{
				strcpy(param,readPointer);
				TRACE(DEBUG_CRITICAL,"Valor de parámetro: %s\n", param);

				if ((readPointer = strtok(NULL,FIELD_SPLITTER))==NULL)
				{
					TRACE(DEBUG_CRITICAL,"Parametro volumen  no encontrado.\n");
					//return WRONG_FORMAT;
				}
				else
				{
			
				strcpy(paramVol,readPointer);
				TRACE(DEBUG_CRITICAL,"Parametro volumen encontrado: %s.\n", paramVol);

				}
			}
			break;
			//MB Diciembre 2011
		case 13:
		case 15://  TAREA 25 6.00
				if ((readPointer = strtok(NULL,FIELD_SPLITTER))==NULL)
				{
					TRACE(DEBUG_CRITICAL,"Parametro no encontrado.\n");
					return WRONG_FORMAT;
				}
				
				strcpy(param,readPointer);
				TRACE(DEBUG_CRITICAL,"Parametro encontrado: %s.\n", param);
			break;

		case 14://5.99PDEMO
			if ((readPointer = strtok(NULL,FIELD_SPLITTER))==NULL)
			{
				TRACE(DEBUG_CRITICAL,"Parametro no encontrado.\n");
				return WRONG_FORMAT;
			}
			else
			{
				strcpy(param,readPointer);
				TRACE(DEBUG_CRITICAL,"Valor de parámetro: %s\n", param);

				if ((readPointer = strtok(NULL,FIELD_SPLITTER))==NULL)
				{
					TRACE(DEBUG_CRITICAL,"Parametro volumen  no encontrado.\n");
					//return WRONG_FORMAT;
				}
				else
				{
			
				strcpy(paramVol,readPointer);
				TRACE(DEBUG_CRITICAL,"Parametro volumen encontrado: %s.\n", paramVol);

				}
			}
			break;

		default:
			break;

		}
	}
	else
	{
		TRACE(DEBUG_CRITICAL,"Parametro no requerido.\n");
	}
	
	TRACE(DEBUG_CRITICAL,"Valor final de parámetro: %s\n", param);
	
	return MESSAGE_OK;
}//fin funcion processMessage

//tProcessCommandResult processCommand(tCommand command, char *param)
tProcessCommandResult processCommand(tCommand command, char *param, char *paramVol)//MB Enero 2011
{
	int	returnCode,///Para el valor devuelto por el comando system
		channelIndex;///Indice correspondiente al numero de canal indicado en el parametro del commando CANAL


	//MB febrero 2010
	DIR *dir;
	char buf[256];
	struct dirent *d;
	int volUdp;//MB Enero 2011
	char lastVolcad[3];
	int valCunia = 0;


	switch(command)
	{
		case CONECTATE:/// Forzar la conexion al servidor
			conUdp = 1;
			//6.00
			sendAck(config[4], "CONECTATE");
			if(forceConnection(1)!=0)
			{
				TRACE(DEBUG_CRITICAL,"Error: no ha sido posible realizar la conexion con el servidor.\n");
				//MB Abril 2010
				if(debugOn)
				{
				strcpy(msgDebug,"Conectate imposible realizar la conexion");
				sendDebug(NULL, config[4],msgDebug);
				}

				return COMMAND_ERROR;
			}
			break;
		case ESTATUS:/// Envio de informacion al servidor
			//6.00
			sendAck(config[4], "ESTATUS");
			if(sendStatus()!=COMMAND_OK)
			{
				TRACE(DEBUG_CRITICAL,"Error: no ha sido posible enviar la informacion de status al servidor.\n");
				//MB Abril 2010
				if(debugOn)
				{
				strcpy(msgDebug,"Status imposible enviar");
				sendDebug(NULL, config[4],msgDebug);
				}
				return COMMAND_ERROR;
			}
			break;
		case REBOOT:/// Reinicio de la caja
			//6.00
			sendAck(config[4], "REBOOT");
			sendReboot(NULL, config[4]);
			sync();
			returnCode=system("reboot");
			if((returnCode==127)||(returnCode==-1))/// Posibles codigos de error que puede devolver la funcion system()
			{
				TRACE(DEBUG_CRITICAL,"Error al rebotar la caja.\n");
				//MB Abril 2010
				if(debugOn)
				{
				strcpy(msgDebug,"Reboot Error al rebotar la caja");
				sendDebug(NULL, config[4],msgDebug);
				}
				return COMMAND_ERROR;
			}
			break;
		case CANAL:/// Cambio de canal remoto
			//6.00
			sendAck(config[4], "CANAL");
			//5.99UParcheV si estamos en pausa ignoramos el cambio
			if (!pauseAudioFlag)
			{
		        TRACE(DEBUG_CRITICAL, "Cambiando de canal\n");
			channelIndex = getChannelIndex(param);/// Se encuentra el indice del canal a sintonizar en el array de canales
			if (channelIndex==CHANNEL_UNKNOWN)
			{
				TRACE(DEBUG_CRITICAL,"Error: Canal %s no encontrado.\n", param);
				//MB Abril 2010
				if(debugOn)
				{
				snprintf(msgDebug, 48, "Canal %s no encontrado.\n", param);
				msgDebug[strlen(msgDebug)-1] = '\0';
				sendDebug(NULL, config[4],msgDebug);
				}
				return COMMAND_ERROR;
			}
			//MB Enero 2011
			if(strstr(paramVol, "M") == NULL)
			{
				if ((strlen(paramVol)>0))
				{
					//TRACE(DEBUG_CRITICAL, "Dentro de if case 5!!!!!!!!!\n");
					volUdp = atoi(paramVol);
					
					if ((volUdp<0)||(volUdp>100)||(volUdp%5 != 0))
					{
						
						volUdp= currentVolume;
					}		
				
				}
				else
					volUdp= currentVolume;
			}
			else 
			{
				volUdp= 0;
						
			}
			 TRACE(DEBUG_CRITICAL, "Volumen a cambiar %d\n", volUdp);
			if(remoteChannelChange(channelIndex, volUdp)!=CHANNEL_CHANGE_OK)/// Se lanza el cambio de canal indicado en el mensaje
			{
				TRACE(DEBUG_CRITICAL,"Ha ocurrido un error al cambiar de canal. No se ha realizado la operacion.\n");
				//MB Abril 2010
				if(debugOn)
				{
				strcpy(msgDebug,"Error al cambiar de canal.");
				sendDebug(NULL, config[4],msgDebug);
				}
				return COMMAND_ERROR;
			}

			}
			else
			{//5.99UParcheV
				TRACE(DEBUG_CRITICAL,"Ignoramos cambio estamos en pausa.\n");
				sendEntidad(config[4], "CAMBIOCANAL", "NO REALIZADO" , "ESTAMOS EN PAUSA",  1);
			}
			break;
		case PURGAR:/// Borrado de los contenidos de la caja
			//6.00
			sendAck(config[4], "PURGAR");
			remotePurge();
			break;
		case CUNIA:
			 //6.00
			 sendAck(config[4], "CUNIA");
			 TRACE(DEBUG_CRITICAL, "He recibido el comando cunya con el parametro %s % s\n", param, paramVol);
			 //TRACE(DEBUG_CRITICAL, "La funcion devuelve %d\n", playPubEvent(param));
			 //5.99X PLAT 417
			 valCunia = atoi(paramVol);
			 playPubEvent(param, valCunia);
			break;

	  //MB ENERO 2010 se hace como reboot porque reset deja procesos zombies.
		case RESETEAR:/// Reinicio de la caja
			//6.00
			 sendAck(config[4], "RESETEAR");
			//sendReset(NULL, config[4]);
			//5.99X plat 683
			sendAliveR(config[4]);
			sync();
			returnCode=system("reboot");
			if((returnCode==127)||(returnCode==-1))/// Posibles codigos de error que puede devolver la funcion system()
			{
				TRACE(DEBUG_CRITICAL,"Error al rebotar la caja.\n");
				//MB Abril 2010
				if(debugOn)
				{
				strcpy(msgDebug,"Reboot Error al rebotar la caja");
				sendDebug(NULL, config[4],msgDebug);
				}
				return COMMAND_ERROR;
			}


	
		break;

	case PURGARCUN:
		//6.00
		sendAck(config[4], "PURGARCUN");
		pthread_mutex_unlock(&purgeLock);
		sendIniPurgado(NULL, config[4]);//MB Enero 2010
		purgeCun = 1;
		clearNoProgFiles(0);
		pthread_mutex_unlock(&purgeLock);
		sendFinPurgado(NULL, config[4]);
		purgeCun = 0;
		sync();

		break;
	case DELETEORD: //MB Febrero 2010
		//6.00
		sendAck(config[4], "DELETEORD");
		dir = opendir(CNFORD);
		while((d=readdir(dir)))
		{
		sprintf(buf,"%s%s",CNFORD,d->d_name);
		printf("%s \n", buf);
		remove(buf);
		}

		sendFinDelOrd(NULL, config[4]);
		sync();

		break;

	case GETINI: //MB Febrero 2010
		//6.00
		sendAck(config[4], "GETINI");
		getCnfIni();
		break;

	case DELETECAN://MB Marzo 2010
		//6.00
		sendAck(config[4], "DELETECAN");
		dir = opendir(CANDIRDLT);
		while((d=readdir(dir)))
		{
		sprintf(buf,"%s%s",CANDIRDLT,d->d_name);
		printf("%s \n", buf);
		remove(buf);
		}
		remove(LASTNUMCHNFILECAN);//5.99O
		sendFinDelCan(NULL, config[4]);
		sync();

		break;

	case DEBUGON:
		//6.00
		sendAck(config[4], "DEBUGON");
		debugOn = 1;
		break;
	case DEBUGOFF:
		//6.00
		sendAck(config[4], "DEBUGOFF");
		debugOn = 0;
		break;
	case PAUSA:
		//6.00
		sendAck(config[4], "PAUSA");
		if((strcmp(param,"1")==0) || (strcmp(param,"0")==0))
		{			
			pausaControl();
		}
		
		break;

	case VOLPLAYER: //5.99PDEMO
		//6.00
		sendAck(config[4], "VOLPLAYER");
		volUdp = atoi(paramVol);
		TRACE(DEBUG_CRITICAL," parámetro: %s\n", param);
		TRACE(DEBUG_CRITICAL," volUdp: %d\n", volUdp);
		TRACE(DEBUG_CRITICAL," currentVolume: %d\n", currentVolume);
		sprintf(lastVolcad, "%d", currentVolume);
		if ((volUdp<0)||(volUdp>100)||(volUdp%5 != 0))
		{
			//LIMTES INCORRECTOS
			sendEntidad(config[4], "VOLPLAYER", lastVolcad, "ERROR LIMITE",  volUdp);
			break;
		}
 		if((strcmp(param, "U")==0))
		{				
				if (currentVolume >= volUdp)
				{
					//VOLMAXIMO
					sendEntidad(config[4], "VOLPLAYER", lastVolcad, "U",  volUdp);
					break;
				}
				else
				{
					TRACE(DEBUG_CRITICAL," else\n");
					changeVolume(5);
					 
				}
		}
		else if((strcmp(param, "D")==0))
		{
			if (currentVolume <= volUdp)
				{
					//VOLMINIMO
					sendEntidad(config[4], "VOLPLAYER", lastVolcad, "D",  volUdp);
					break;
				}
				else
				{
					TRACE(DEBUG_CRITICAL," else\n");
					changeVolume(-5);
					 
				}

		}
		else
		{
			break;
		}
		if (!pauseAudioFlag)
		{
			snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
																					 
		}
		else
		{
			snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PAUSE);
		}
		modeVOL = 1;
		setline(7, line8);
		lastVolume = volUdp;
			
		break;
	
	case SNTP: //  TAREA 25 6.00 PLAT 293
		//6.00
		sendAck(config[4], "SNTP");
		TRACE(DEBUG_CRITICAL, "He recibido el comando SNTP con el parametro %s\n", param);
		if(changeDateTime(param)==0){  // Hora cambiada correctamente
	        
		}
		else{
			sendSNTPError(config[4]);
		}
		break;

	case CONFIG: //6.OO plat 658
		//6.00
		sendAck(config[4], "CONFIG");
		getCnf();
		break;

	default:/// Aunque no puede llegar ningun otro comando (en principio) se mete esto por si acaso, y para evitar warnings
	  TRACE(DEBUG_CRITICAL,"ERROR: comando no reconocido.\n");
	  //MB Abril 2010
	  if(debugOn)
	  {
	  strcpy(msgDebug,"comando udp no reconocido");
	  sendDebug(NULL, config[4],msgDebug);
	  }
	  return COMMAND_ERROR;
	}//fin switch(command)
	
	return COMMAND_OK;
}//fin funcion processCommand

int getChannelIndex(char *channelNumber)
{
	int i;
	FILE *fd;
	
	TRACE(DEBUG_CRITICAL,"Buscando canal %s.", channelNumber);
	
	//for(i=0; i<CHNLEN; i++)//Cambiar solo tiene 6 canales
	for(i=0; i<channelCount; i++)
	{
		TRACE(DEBUG_CRITICAL,"ChannelCount %d\n", channelCount);
		TRACE(DEBUG_CRITICAL,"Comparando canal %s con canal %s de índice %d\n", channelNumber, channelList[i], i);
		
		if(strcmp(channelNumber,channelList[i])==0)
		{
			TRACE(DEBUG_CRITICAL,"Canal %s encontrado. Indice correspondiente: %d\n", channelNumber, i);
			return i;
		}
	}//fin for(int i=0...)
	
	TRACE(DEBUG_CRITICAL,"El canal %s no se encuentra en la lista de canales disponible.\n", channelNumber);
	
	//5.99I
	sendEntidad(config[4], "CANAL", channelNumber, "NO DISPONIBLE EN LISTA",  1);

	//MB Abril 2010
	if(debugOn)
	{
	snprintf(msgDebug, 48, "Canal %s no esta en la lista disponibles", channelNumber);
	msgDebug[strlen(msgDebug)-1] = '\0';
	sendDebug(NULL, config[4],msgDebug);
	}

	//5.99H
	 if ((fd = fopen(LASTNUMCHNFILECAN, "w"))!=NULL)
	{
		fprintf(fd, "CANAL=%s\n", channelNumber);
		fflush(fd);
		fsync(fileno(fd));
		fclose(fd);
	}
	
	return CHANNEL_UNKNOWN;
}//fin funcion getChannelIndex

//tChannelChangeResult remoteChannelChange(int channel)
tChannelChangeResult remoteChannelChange(int channel, int volUdp)//MB Enero 2011
{
	int interval = channelsInterval(channel);
	char logLine[128];//5.99Parchedemo
	FILE *fd;
	/********** EL CODIGO DE ESTA FUNCION ESTA CASI LITERALMENTE COPIADO DE HiloIP.c LINEAS 4158-4180 **********/
	TRACE(DEBUG_CRITICAL,"Cambiando al canal %d. Intervalo: %d\n", channel, interval);
	
	/// Se comprueba que existen canales
	if (channelCount == 0)
	{
		TRACE(DEBUG_CRITICAL,"No se puede cambiar el canal: lista de canales vacía.\n");
		//MB Abril 2010
		if(debugOn)
		{
		strcpy(msgDebug,"Imposible cambiar canal lista de canales vacía");
		sendDebug(NULL, config[4],msgDebug);
		}
		return CHANNEL_LIST_EMPTY;
	}
	
	if(interval==0)
	{
		TRACE(DEBUG_CRITICAL,"El canal de índice %d ya está sintonizado.\n", channel);
		//5.99I
		sendEntidad(config[4], "CAMBIOCANAL C", channelList[channel], "YA ESTA SINTONIZADO",  1);
		//MB Abril 2010
		if(debugOn)
		{
		snprintf(msgDebug, 48, "El canal de índice %d ya está sintonizado", channel);
		msgDebug[strlen(msgDebug)-1] = '\0';
		sendDebug(NULL, config[4],msgDebug);
		}

		//MB Enero 2011
		lastVolume = volUdp;
		pthread_mutex_lock(&volumeLock);
		sleep(1);
		setVolume(lastVolume, 1);
		pthread_mutex_unlock(&volumeLock);
		pthread_mutex_lock(&displayAccessLock);
		snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
		setline(7, line8);
        pthread_mutex_unlock(&displayAccessLock);
		return SAME_CHANNEL;
	}

	//MB Enero 2011 para no cambiar cuando el canal esta bloqueado
	if(canalesBloqueados[channel].bloqueado)
	{
		TRACE(DEBUG_CRITICAL,"El canal de índice %d está bloqueado.\n", channel);
		//5.99I
		sendEntidad(config[4], "CAMBIOCANAL C", channelList[channel], "ESTA BLOQUEADO",  1);
		//MB Abril 2010
		if(debugOn)
		{
		snprintf(msgDebug, 48, "El canal de índice %d está bloqueado", channel);
		msgDebug[strlen(msgDebug)-1] = '\0';
		sendDebug(NULL, config[4],msgDebug);
		}
		return SAME_CHANNEL;

	}
	
	
	for(;;)
	{
		/// Operaciones de cambio de canal: control de semáforos
		if (pthread_mutex_trylock(&chnFileAccessLock) == 0)/// Intento de acceso al fichero de canales
		{
			//int i; JALP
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
        	
			pthread_mutex_lock(&pauseAudioLock);
			if (!pauseAudioFlag)
			{
				//pthread_mutex_lock(&displayAccessLock);//5.99T
				showMessage(-1, 0, MSG_CAMBIO_0, MSG_WAIT, 5, 6);
				//pthread_mutex_unlock(&displayAccessLock);
			}
			pthread_mutex_unlock(&pauseAudioLock);
			
			changeChannel(interval, 1); //JALP

			//5.99ParcheDemo
			snprintf(logLine, 128, "CAMBIOCANAL#%s#C", channelList[activeChannel]);
			writeLog(logLine, 1,0);

			sendCambioCanal(config[4], channelList[activeChannel] , "C");
			//5.99I
			sendEntidad(config[4], "CAMBIOCANAL C", channelList[activeChannel], "CAMBIO POR COMANDO",  1);

			//5.99H
			if ((fd = fopen(LASTCHNFILE, "w"))!=NULL)
				  {
					fprintf(fd, "%d", channel);
					fflush(fd);
					fsync(fileno(fd));
					fclose(fd);
				  }
			if ((fd = fopen(LASTNUMCHNFILE, "w"))!=NULL)
			  {
				 fprintf(fd, "CANAL=%s\n", channelList[activeChannel]);
				 fflush(fd);
				 fsync(fileno(fd));
				 fclose(fd);
			  }
			//changeChannel(channel, 1);

/*			///Una vez se tiene el intervalo se llama iterativamente a changeChannel,
			///tantas veces y en el sentido indicado por interval
			for (i=0; i < abs(interval); i++)
			{
				TRACE(DEBUG_CRITICAL,"Llamada a changeChannel numero %d.\n", i);
				if (interval > 0)
				{
					changeChannel(1, 1);
					sleep(1);//Necesario pq el changeChannel necesita tiempo para realizar el cambio JALP
				}
				else
				{
					changeChannel(-1, 1);
					sleep(1);
				}
			}//fin for(int i=0...)
*/
			//TRACE(DEBUG_CRITICAL,"ACABAMOS DE MOVER AL CANAL %d\n", channel); //JALP
			lastChannelChange = (interval > 0)?1:(-1);/// Por ultimo se da el valor adecuado a lastChannelChange

		//	memLoadClean();  Esto sobra!!! JALP
		
			//MB Enero 2011
			lastVolume = volUdp;
			pthread_mutex_lock(&volumeLock);
			sleep(1);
//#ifdef YUXING
//MB Febrero 2012 daba error en limpieza de dsp con publicidad
//		 clear_dsp_yuxing();
//#endif

			setVolume(lastVolume, 1);
			pthread_mutex_unlock(&volumeLock);
			pthread_mutex_lock(&displayAccessLock);
		    setline(5, " ");
			setline(6, " ");
			snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
			setline(7, line8);
            pthread_mutex_unlock(&displayAccessLock);

			return CHANNEL_CHANGE_OK;
		}//fin if (&pthread_mutex_trylock)
		else
		{
			sleep(0.1);/// Espera 100 milisegundos antes de intentar el cambio de canal nuevamente
			continue;/// Si no se puede acceder al fichero de cambio de canal, se sigue intentando hasta que sea posible.
		}
	}//fin for(;;)
}//fin funcion remoteChannelChange

int channelsInterval(int newChannel)
{
	int interval = newChannel - activeChannel;///< sera el valor retornado; se inicializa como la diferencia en un principio
						  /// entre el nuevo canal y el anterior (puede ser positiva o negativa)
	
	if ((channelCount-abs(interval)) < abs(interval))/// se comprueba por que lado el intervalo es menor ()
		/// Si es menor el intervalo por el lado contrario al inicial, se invierte el sentido:
		///	modulo del nuevo intervalo  * signo intervalo original * inversion del signo
		return (channelCount-abs(interval)) * (abs(interval)/interval) * (-1);
	
	return interval;/// Si es menor el intervalo inicial, se devuelve este (esto incluye el caso 0)
}//fin funcion channelsInterval

tProcessCommandResult sendStatus()
{
	char message[MAX_LENGTH_RESPONSE];/// Cadena donde se va a componer el mensaje
	//MB Abril 2010 añadimos ultcanal.
	//char format[] = "%s#%c#INFO#HDD=%li#PHDDLIBRE=%5.2f#ULTCANAL=%s#CMP3=%d#AMP3=%d";/// Formato del mensaje de respuesta
	//char format[] = "%s#%c#INFO#HDD=%li#PHDDLIBRE=%5.2f#ULTCANAL=%s#CMP3=%06d#AMP3=%06d";/// Formato del mensaje de respuesta
	//6.00E cambio de 6 a 5 tamaño archivos descargados
	char format[] = "%s#%c#INFO#HDD=%li#PHDDLIBRE=%5.2f#ULTCANAL=%s#VOL=%03d#CMP3=%05d#AMP3=%05d#ULTIMAEMISION=%s#FICULTIMAEMISION=%s#PS=%d";/// Formato del mensaje de respuesta MB ENERO 2011
	char controlCode=getControlCode(atol(config[BOX_ID]));/// Letra de control (se calcula a partir del ID del terminal
	long int HDDSize;/// Tamaño del disco duro en MB
	float HDDFree;/// Porcentaje de disco duro libre
	int aMp3disc, cMp3disc;//Numero de mp3 que altan por descargar.
	char name[128], date[128];

	TRACE(DEBUG_CRITICAL,"Buscando informacion del disco duro.\n");
	
	if(getHDDInfo(&HDDSize,&HDDFree)!=0)/// Se obtiene en las variables HDDSize y HDDFree la informacion del disco duro
	{
		TRACE(DEBUG_CRITICAL,"No se ha podido recuperar la informacion del disco duro.\n");
		//MB Abril 2010
		if(debugOn)
		{
		strcpy(msgDebug,"Imposible recuperar la informacion del disco duro");
		sendDebug(NULL, config[4],msgDebug);
		}
		return COMMAND_ERROR;
	}
	
	TRACE(DEBUG_CRITICAL,"Información de disco curo recuperada. Tamaño = %li; Porcentaje libre = %5.2f.\n", HDDSize, HDDFree);
	
	//mb FEBRERO 2010
	if(getDownloadedCMP3(&cMp3disc)!=0)/// Se obtiene en las variables HDDSize y HDDFree la informacion del disco duro
	{
		TRACE(DEBUG_CRITICAL,"No se ha podido recuperar la informacion de ficheros de publicidad.\n");
		//MB Abril 2010
		if(debugOn)
		{
		strcpy(msgDebug,"Imposible recuperar la informacion publicidad");
		sendDebug(NULL, config[4],msgDebug);
		}
		//return COMMAND_ERROR;
		//Si hay error lo pone a cero
		cMp3disc=0;
	}
	if(getDownloadedAMP3(&aMp3disc)!=0)/// Se obtiene en las variables HDDSize y HDDFree la informacion del disco duro
	{
		TRACE(DEBUG_CRITICAL,"No se ha podido recuperar la informacion de ficheros de audio.\n");
		//MB Abril 2010
		if(debugOn)
		{
		strcpy(msgDebug,"Imposible recuperar la informacion audio");
		sendDebug(NULL, config[4],msgDebug);
		}
		//return COMMAND_ERROR;
		aMp3disc=0;
	}

	if(getUltPub(date, name)!=0)/// Se obtiene la ultima emision de publicidad
	{
		TRACE(DEBUG_CRITICAL,"No se ha podido recuperar la informacion de ultima reproduccion.\n");
		//MB Abril 2010
		if(debugOn)
		{
		strcpy(msgDebug,"Imposible recuperar la informacion de ultima reproduccion");
		sendDebug(NULL, config[4],msgDebug);
		}
		//return COMMAND_ERROR;
	/*	strcpy(name,"");
		date=0;*/
		
	}

	TRACE(DEBUG_CRITICAL,"Información de MP3. CMP3 = %d; AMP3 = %d\n", cMp3disc, aMp3disc);

	/// Se escribe la respuesta en el buffer de salida (message)
	//sprintf(message,format,config[BOX_ID],controlCode,HDDSize,HDDFree,channelList[activeChannel]);
	//sprintf(message,format,config[BOX_ID],controlCode,HDDSize,HDDFree,channelList[activeChannel],cMp3disc,aMp3disc);
	sprintf(message,format,config[BOX_ID],controlCode,HDDSize,HDDFree,channelList[activeChannel],currentVolume,cMp3disc,aMp3disc,date,name, pauseAudioFlag);//5.99UParcheV
	
	/// Se envia el mensaje de ESTATUS al servidor UDP (¡¡¡¡¡¡¡¡ATENCIÓN: PUEDE QUE SE REQUIERA MODIFICAR ESTO!!!!!!!!)
	if(sendUDPResponse(config[UDP_LISTENER],message)!=0)
	{
		TRACE(DEBUG_CRITICAL,"Error al intentar enviar el mensaje de ESTATUS de respuesta.\n");
		//MB Abril 2010
		if(debugOn)
		{
		strcpy(msgDebug,"Error al intentar enviar el mensaje de ESTATUS");
		sendDebug(NULL, config[4],msgDebug);
		}
		return COMMAND_ERROR;
	}
	
	return COMMAND_OK;
}//fin funcion sendStatus


int getHDDInfo(long *size, float *percentageFree)
{
	int lineCnt, returnCode;
	char line[128], *ptr;
	FILE *fp;
	
	returnCode = system(WRITE_DISK_INFO_TEMP_FILE_COMMAND);/// Se llama al comando que crea el fichero temporal de informacion del disco duro
	if ((returnCode == -1)||(returnCode == 127))/// Posibles errores en la llamada a system()
	{
		TRACE(DEBUG_CRITICAL,"Error en la llamada al comando de creación del fichero temporal de información del disco duro.\n");
		return -1;
	} 
	
	if (checkFile(HDINFOFILE)!=1)
	{
		TRACE(DEBUG_CRITICAL,"Error: fichero temporal de información del disco duro no creado correctamente.\n");
		return -1;
	}
	
	TRACE(DEBUG_CRITICAL,"Fichero de información del disco duro creado.\n");
	//MB Abril 2010
	if(debugOn)
	{
	strcpy(msgDebug,"Fichero de información del disco duro creado");
	sendDebug(NULL, config[4],msgDebug);
	}
	
	memset(line, '\0', 128);
	
	if ((fp = fopen(HDINFOFILE, "r"))==NULL)
	{
		TRACE(DEBUG_CRITICAL,"Error abriendo el fichero de información del disco duro.\n");
		remove(HDINFOFILE);
		return -1;
	}
	
	readLine(fp, line, &lineCnt, NULL);/// Se lee la primera linea, que tiene la cabecera de las entradas de las tablas
	readLine(fp, line, &lineCnt, NULL);/// Se lee la linea en la que están los datos del disco duro


	/// Se busca el primer espacio en la linea leida
	ptr = strchr(line, ' ');
	while (*ptr == ' ')/// Se recorre la linea buscando el primer caracter distinto de un espacio
	{
		ptr++;
		if (*ptr == '\0')
		{
			TRACE(DEBUG_CRITICAL,"Error: formato del fichero de información del disco duro incorrecto. No se ha podido leer el tamaño del disco duro.\n");
			fclose(fp);
			remove(HDINFOFILE);
			return -1;/// Si se llega al final de linea hay un error en el formato de archivo, se devuelve error
		}
	}
	*size = atol(ptr);/// Una vez llegado a la capacidad del disco, se pasa lee el tamaño (en KB)
	
	/// Se busca el siguiente espacio...
	ptr = strchr(ptr, ' ');
	while (*ptr == ' ')/// ...y se sigue recorriendo la linea en busca del siguiente campo (espacio ocupado en disco)
	{
		ptr++;
		if (*ptr == '\0')
		{
			TRACE(DEBUG_CRITICAL,"Error: formato del fichero de información del disco duro incorrecto. No se ha podido encontrar el volumen de disco duro ocupado.\n");
			fclose(fp);
			remove(HDINFOFILE);
			return -1;
		}
	}
	/// Se continua buscando hasta llegar al espacio libre en disco
	ptr = strchr(ptr, ' ');
	while (*ptr == ' ')
	{
		ptr++;
		if (*ptr == '\0')
		{
			TRACE(DEBUG_CRITICAL,"Error: formato del fichero de información del disco duro incorrecto. No se ha podido encontrar el volumen de disco duro libre.\n");
			fclose(fp);
			remove(HDINFOFILE);
			return -1;
		}
	}
	
	///		= espacio libre / total	  * %
	*percentageFree = atof(ptr)	/ (*size) * 100;/// Se calcula el porcentaje de espacio libre
	*size /= 1024;/// Se divide el tamaño total entre 1024 para pasarlo a MB
	
	fclose(fp);
	remove(HDINFOFILE);
	
	return 0;
}

void remotePurge(void)
{
	pthread_mutex_lock(&purgeLock);
	purge = 1;///< En la siguiente iteracion del hilo garbageCollector se lanzara el proceso de purgado del disco duro.
	TRACE(DEBUG_CRITICAL,"Se ha cambiado el estado de la variable purge a %d.\n", purge);
	pthread_mutex_unlock(&purgeLock);
	
	return;
}//fin funcion remotePurge

//MB febrero 2010

/** @brief Obtiene el numero de mp3 de publicidad que faltan por descargar.
    @details Si no puede abrir el fichero, devuelve -1

    @see
*/
int getDownloadedCMP3(int *cMp3Count)
{
	FILE *downloadCMP3;
	int read;
	TRACE(DEBUG_CRITICAL,"Dentro de getDownloaded.\n");

	if ((downloadCMP3= fopen(DOWNLOADEDCMP3, "r")) != NULL)
	{
		fscanf(downloadCMP3, "%d", &read);
		TRACE(DEBUG_CRITICAL,"number %d\n",read);
		*cMp3Count=read;
		fclose(downloadCMP3);
	TRACE(DEBUG_CRITICAL,"Fichero cerrado\n");
	}
	else 
		return -1;
	TRACE(DEBUG_CRITICAL,"despues del else\n");

	return 0;
}

//MB febrero 2010

/** @brief Obtiene el numero de mp3 de contenidos musicales que faltan por descargar.
    @details Si no puede abrir el fichero, devuelve -1

    @see
*/
int getDownloadedAMP3(int *aMp3Count)
{
	FILE *downloadAMP3;
	int read;

	if ((downloadAMP3= fopen(DOWNLOADEDAMP3, "r")) != NULL)
	{
		fscanf(downloadAMP3, "%d", &read);
		TRACE(DEBUG_CRITICAL,"number %d\n",read);
		*aMp3Count=read;
		fclose(downloadAMP3);
	}
	else return -1;

	return 0;
}

//MB febrero 2010

/** @brief Obtiene el numero de mp3 de contenidos musicales que faltan por descargar.
    @details Si no puede abrir el fichero, devuelve -1

    @see
*/

void getCnfIni(void)
{
	int error = 1;
	char confIni[128];
	snprintf(confIni, 128, "%s", CFGFILE);
	TRACE(DEBUG_CRITICAL,"!!!!!!!!!!CFGFILE es %s\n",CFGFILE);
	if (checkFile(confIni)==1)
	{
		pthread_mutex_lock(&iniFileAccessLock);
		snprintf(tmpStrB, 128, "%s.ini", config[4]);
		TRACE(DEBUG_CRITICAL,"tmpStrB es %s\n",tmpStrB);
		pthread_mutex_unlock(&iniFileAccessLock);

		if (ftpConnect(NULL)) {
			pthread_mutex_lock(&endConnWorkLock);
			endConnWork = 1;
			pthread_mutex_unlock(&endConnWorkLock);
			TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			pthread_exit(0);
		}
		pthread_mutex_lock(&iniFileAccessLock);
		strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
		pthread_mutex_unlock(&iniFileAccessLock);
		CaesarDecrypt(tmpStrA, 1);
		fixPath(config[configRR[configIndex]+12], tmpPath);//MB Mayo 2011 la ruta estaba fija
		pthread_mutex_lock(&iniFileAccessLock);
		if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
		{
			
			if (FtpChdir(tmpPath, netBuf))
			{

				TRACE(DEBUG_CRITICAL,"!!!!!!!!!!config es %s\n",confIni);
				if ((FtpPut(confIni, tmpStrB, FTPLIB_TEXT, netBuf))==1)
				{
					if (error == 1) error = 0;
					TRACE(DEBUG_CRITICAL,"PUT INI %s\n",confIni);
				}
				pthread_mutex_unlock(&iniFileAccessLock); 
			}
		}
		else pthread_mutex_unlock(&iniFileAccessLock);

		ftpDisconnect();
		usleep(FTPKEEPALIVE);
	}

	if (!error)
	{
		TRACE(DEBUG_CRITICAL,"Se va a enviar la trama UDP de GetIni");
		sendGetINI(NULL, config[4]);	 
		writeLogConexion("GETINI procesado", 1);
	}

	else
	{
		writeLogConexion("GETINI no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
		strcpy(msgDebug,"GETINI no procesado");
		sendDebug(NULL, config[4],msgDebug);
		}
	}
}


//MB Abril 2010

/** @brief Lanza el hilo de control TCP para descarga de ordenes
    @details 

    @see
*/

void listenerControlHttp(void *arg)
{
	//TRACE(DEBUG_CRITICAL, "Dentro de listenerControl Http\n");
	struct sockaddr_in skt; //estructura del cliente
	int sockfd, bytes; //socket, estado
	char buf[1024],urlGet[1024], tcpOrd[1024];
	struct hostent *host;
	int tmpMin = 60, tmp = 1, i, j, nSerie;
	char tmpStrBuff[20], tmpNserie[7], tmpEndSerial[4];


	char tmpStr[15], serialOrd[8], tmpNotif[4], tmpUrl[50];
	char *result, *result2, *tmpBuff, *httpResponse;
	int error=1;

	for(;;)
	{
		pthread_mutex_lock(&iniFileAccessLock);
		strncpy(tmpNserie, config[4], 7);
		pthread_mutex_unlock(&iniFileAccessLock);
		
		if (strlen(tmpNserie) == 6)
		{
			j=2;
			for(i=5;i>=3;i--)
			{
				tmpEndSerial[j] = tmpNserie[i];
				TRACE(DEBUG_CRITICAL, "tmpNserie[i] %c\n", tmpNserie[i]);
				TRACE(DEBUG_CRITICAL, "tmpEndSerial[j] %c\n", tmpEndSerial[j]);
				j--;
			}
			nSerie = atoi(tmpEndSerial);
			TRACE(DEBUG_CRITICAL, "EndSerial %d\n", nSerie);
			tmp = (nSerie%30);
			TRACE(DEBUG_CRITICAL, "EndSerial modulo %d\n", tmp);
		}

		pthread_mutex_lock(&iniFileAccessLock);
		strncpy(tmpStrBuff, config[66], 20);//MB Septiembre 2011 token
		pthread_mutex_unlock(&iniFileAccessLock);
	
		if (strlen(tmpStrBuff)>0)
		{
	 		tmpMin = atoi(tmpStrBuff);
	 		if (tmpMin < 0) tmpMin = 60;
		}

		tmp += (tmpMin*60);
		TRACE(DEBUG_CRITICAL, "Tmp quedaria %d\n", tmp);

	strcpy(tmpNotif, config[67]);//MB Septiembre 2011 token
	if(strstr(tmpNotif, "TCP"))//MB Septiembre 2011 2010.
	{
	strcpy(tmpUrl, config[65]);//MB Septiembre 2011 token
	TRACE(DEBUG_CRITICAL, "Dentro de listenerControl2 Http\n");
	if (strlen(tmpUrl)>0)
	{
		TRACE(DEBUG_CRITICAL, "listenerControl2 Http mayor que 0\n");
	result = strtok_rr(tmpUrl, '/', &tmpBuff);
	strcpy(tmpStr, result);
	TRACE(DEBUG_CRITICAL, "ip %s\n", tmpStr);


	host= gethostbyname(tmpStr);
	//host= gethostbyname("213.98.254.186");//Config
	//host= gethostbyname("213.98.254.168");//Config
	if (host == NULL) {TRACE(DEBUG_CRITICAL, "Ha fallado el gethostbyname\n");}
		TRACE(DEBUG_CRITICAL, "gethostbyname realizado\n");

	//TRACE(DEBUG_CRITICAL, "h_name %s\n", host->h_name);
	TRACE(DEBUG_CRITICAL, "Dentro de listenerControl3 Http\n");
	if (host)
	{
	TRACE(DEBUG_CRITICAL, "h_name %s\n", host->h_name);
	memset(&skt, 0, sizeof(skt));
	skt.sin_family= AF_INET; //familia de direcciones
	skt.sin_port= htons(80); //puerto
	TRACE(DEBUG_CRITICAL, "Dentro de listenerControl4 Http\n");
	//skt.sin_addr.s_addr = ((struct in_addr *)(host->h_addr))->s_addr;
	//skt.sin_addr.s_addr = htonl(INADDR_ANY);
	TRACE(DEBUG_CRITICAL, "Dentro de listenerControl5 Http\n");
	//memset( skt.sin_zero, '\0', 8 ); //rellenando estructura
	TRACE(DEBUG_CRITICAL, "Dentro de listenerControl6 Http\n");
	memcpy(&skt.sin_addr.s_addr, host->h_addr_list[0], host->h_length);
	
  //memset(my_addr.sin_zero, '\0', sizeof my_addr.sin_zero);


	//system( "clear" );
	TRACE(DEBUG_CRITICAL, "Dentro de listenerControl if Http\n");
	if( (sockfd=socket( AF_INET, SOCK_STREAM, 0 ))==-1 ) //error al cerar socket
		fprintf( stderr, "[ERROR] No es posible crear el socket :: %s.\n\r", strerror(errno) ); //error
	else
	{
		//conectando al servidor
		printf( "-- %s --", inet_ntoa(skt.sin_addr) );
		//if(connect( sockfd, (struct sockaddr *)&skt, sizeof(struct sockaddr) )==-1 ) //error al escuchar
		if(connect( sockfd, (struct sockaddr *)&skt, sizeof(skt) )==-1 )
			//if( connect(sockfd, "radios.akimusica.com/hmadsl/",80)==-1 )
				//if( connect(sockfd, "radios.akimusica.com/hmadsl/812011.udp",80)==-1 )
		{
			fprintf( stderr, "[ERROR] No es posible conectar al servidor :: %s.\n\r", strerror(errno) ); //error
			close(sockfd);
		}
		else
			{
			printf( "\nCONNECT[%s]\t[OK]", inet_ntoa(skt.sin_addr) );
			TRACE(DEBUG_CRITICAL, "Dentro de listenerControl conect Http\n");
			memset( buf, '\0', 1024 ); //inicializacion del buffer
			memset( urlGet, '\0', 1024 ); //inicializacion del buffer
			
			result2 = strtok_rr(NULL, '/', &tmpBuff);
			while(result2!=NULL)
			{
				strcat(urlGet,"/");
				strcat(urlGet,result2);
				TRACE(DEBUG_CRITICAL, "urlGet1 es %s\n", urlGet);
				result2 = strtok_rr(NULL, '/', &tmpBuff);
			}
			strcat(urlGet,"?id=");//Junio 2010 cambian forma peticion archivo
			strcat(urlGet,config[4]);
			//strcat(urlGet,".udp");
			TRACE(DEBUG_CRITICAL, "urlGet2 es %s\n", urlGet);
			strcat(buf,"GET ");
			strcat(buf,urlGet);
			strcat(buf," HTTP/1.0\r\nHost: ");
			strcat(buf, tmpStr);
			strcat(buf, "\r\nUser-Agent:USERAGENT\r\n\r\n");
			//strcat( buf, "GET /ws/Comandos.aspx?id=123456.UDP HTTP/1.0\r\nHost: 213.98.254.168\r\nUser-Agent:USERAGENT\r\n\r\n");
			TRACE(DEBUG_CRITICAL, "BUF es %s\n", buf);

			if( send( sockfd, buf, strlen(buf), 0 )==-1 ) //enviando saludo al servidor
			{
				printf( "[IP: %s] No pudo completar sincronizacion inicial (hola error).\n\r", inet_ntoa(skt.sin_addr) );
				close(sockfd);
			}
			else
				{
				printf( "\nEnviando GET\t[OK]" );
				TRACE(DEBUG_CRITICAL, "Dentro de listenerControl get Http\n");
				bytes= recv( sockfd, buf, 1024, 0 ); //recepcionando saludo del servidor
				//bytes = read(sockfd, buf,sizeof(buf));
				TRACE(DEBUG_CRITICAL,  "BYTES recibidossssssssssss%i", bytes );
 
				if( bytes==-1 ) //error del socket
				{
					printf( "[IP: %s] Error en el socket.\n\r", inet_ntoa(skt.sin_addr) );
					TRACE(DEBUG_CRITICAL, "[IP: %s] Error en el socket.\n\r", inet_ntoa(skt.sin_addr));
					close(sockfd);
				}
				else if( bytes==0 ) //cierre de conexion por el cliente
				{
					printf( "[IP: %s] Cliente cerro la conexion.\n\r", inet_ntoa(skt.sin_addr) );
				TRACE(DEBUG_CRITICAL, "[IP: %s] Cliente cerro la conexion.\n\r", inet_ntoa(skt.sin_addr));
				close(sockfd);
				}
				else
					{
					close(sockfd);
					TRACE(DEBUG_CRITICAL, "\n---- RESULTADO \n" );
					TRACE(DEBUG_CRITICAL, "El contenido del paquete http es %s\n", buf);
					strcpy(serialOrd, config[4]);
					strcat(serialOrd, "#");
					httpResponse = strtok_rr(buf, '\r\n', &tmpBuff);
					memset( tcpOrd, '\0', 1024 ); //inicializacion del buffer
					strcpy(tcpOrd, httpResponse);
					//TRACE(DEBUG_CRITICAL, "Orden 1 es %s\n", tcpOrd);
					
					
					while(httpResponse!=NULL)
					{
						strcpy(tcpOrd, httpResponse);
						TRACE(DEBUG_CRITICAL, "Orden siguiente es %s\n", tcpOrd);
						if(strstr(tcpOrd,serialOrd)!=NULL)
						{
							TRACE(DEBUG_CRITICAL, "Orden correcta %s\n", tcpOrd);
							/*TRACE(DEBUG_CRITICAL, "i vale %d\n", i);
							rcvCommands[i]=tcpOrd;
							TRACE(DEBUG_CRITICAL, "rcvC %s\n", rcvCommands[i]);
							i++;*/
							//TRACE(DEBUG_CRITICAL, "i vale %d\n", i);

							{
					//TRACE(DEBUG_CRITICAL, "j valef %d\n", j);
					char recipientID[7];	///< ID del terminal destino de la trama recibida (se comprobara si este terminal es el destinatario de esa trama)
							char *message = tcpOrd;	///< Puntero al mensaje (para poder operar y extraer los campos)
							tCommand command;	///< Para almacenar el comando extraido del mensaje
							char param[16] = "";	///< Para apuntar al parametro del comando extraido del mensaje.
										/// ****ATENCIÓN**** La longitud maxima puede ser insuficiente si se especifican nuevos tipos de parametro.
							
							char paramVol[4] = "";//MB Enero 2011
							//tRemoteAddressOK validServer;
							///Se intenta extraer el ID del destinatario de la trama
							TRACE(DEBUG_CRITICAL, "mensaje %s\n", message);
							if(extractRecipient(&message, recipientID)!=MESSAGE_OK)
							{
								///No se ha podido extraer (el formato del mensaje es erroneo)
								TRACE(DEBUG_CRITICAL, "Error al intentar extraer el destinatario de la trama UDP.\n");
								error=0;
							}
							
							TRACE(DEBUG_CRITICAL, "ID del destinatario encontrado: %s. Procesando el mensaje %s.\n", recipientID, message);
							if(error)
							{
							///Se comprueba si este terminal es el destinatario de la trama recibida
							if(!verifyRecipient(recipientID))
							{
								TRACE(DEBUG_CRITICAL, "Este terminal no se corresponde con el destinatario de la trama (%s). Trama ignorada.\n", recipientID);
								//MB Abril 2010
								if(debugOn)
								{
								snprintf(msgDebug, 48, "El terminal no es el destinatario(%s)", recipientID);
								msgDebug[strlen(msgDebug)-1] = '\0';
								sendDebug(NULL, config[4],msgDebug);
								}
								error=0;
							}
							}
							if(error)
							{
							///Una vez se ha verificado que la trama va destinada a esta caja, se extrae el comando.
							//(processMessage(message, &command, param)!=MESSAGE_OK)
							if(processMessage(message, &command, param, paramVol, 0)!=MESSAGE_OK)//MB Enero 2011
							{
								TRACE(DEBUG_CRITICAL, "Error procesando el mensaje. Comando \"%s\" ignorado.\n", message);
								error=0;
							}
							}
								
							///Se tiene el mensaje procesado, separando comando y parametro
							TRACE(DEBUG_CRITICAL, "Mensaje procesado. Encontrados comando: %s y parametro: %s. Procesando comando remoto.\n", stringCommands[command], param);
							//MB Abril 2010
							if(debugOn)
							{
							snprintf(msgDebug, 48, "Comando:%s parametro:%s", stringCommands[command], param);
							msgDebug[strlen(msgDebug)-1] = '\0';
							sendDebug(NULL, config[4],msgDebug);
							}
							///Se procesa el comando recibido
							//if(processCommand(command,param)!=COMMAND_OK)
							if(processCommand(command,param,paramVol)!=COMMAND_OK)//MB Enero 2011
							{
								TRACE(DEBUG_CRITICAL, "Error procesando el comando %s. Operaciones no completadas.\n", stringCommands[(int)command]);
								error=0;
							}	
					}
							
						}
					
						httpResponse = strtok_rr(NULL, '\r\n', &tmpBuff);
						error=1;
					}
					
					
				}
			}
			}
	//Aqui modificar el Lunes si falla socket
	}
	}
	}
	else
	{
		TRACE(DEBUG_CRITICAL,"URLUDP VACIA\n");
		writeLogHilo(DEBUG_CRITICAL,"URLUDP VACIA\n");

	}
	}
	sleep(tmp);
	}

}//fin funcion listenerControlHttp


//MB febrero 2011

/** @brief Obtiene la última emision de publicidad.
    @details Si no puede abrir el fichero, devuelve -1

    @see
*/
int getUltPub(char *date, char *name)
{
	FILE *UltPub;
	int lineCount;
	TRACE(DEBUG_CRITICAL,"Dentro de getDownloaded.\n");

	if ((UltPub= fopen(ULTEMISION, "r")) != NULL)
	{
		//fscanf(UltPub, "%s\n", date);
		readLine(UltPub, date, &lineCount, NULL);
		date[strlen(date)-1]= '\0';
		TRACE(DEBUG_CRITICAL,"date %s\n",date);
		//fscanf(UltPub, "%s\n", name);
		readLine(UltPub, name, &lineCount, NULL);
		name[strlen(name)-1]= '\0';
		TRACE(DEBUG_CRITICAL,"date %s\n",name);
		fclose(UltPub);
	TRACE(DEBUG_CRITICAL,"Fichero cerrado\n");
	}
	else 
	{
		strcpy(date, "");
		strcpy(name, "");
		return -1;
	}
	TRACE(DEBUG_CRITICAL,"despues del else\n");

	return 0;
}


//MB Diciembre 2011

/** @brief Lanza el hilo de control TCP para registro por MAC
    @details 

    @see
*/
#ifdef YUXING
//int listenerControlHttpMAC(char *Mac, char *strFtpIP, char *idMac, int nIntentos)
//5.99M
int listenerControlHttpMAC(char *Mac, char *strFtpIP, char *idMac, char *strNomServer, char *strIdService, char *strFTPmode, char *strIpFtp, char *strFtpPort, char *strUser, char *strPassw, char *strModeFtp, char *strIdioma, int nIntentos) 
{
	//TRACE(DEBUG_CRITICAL, "Dentro de listenerControl Http\n");
	//struct sockaddr_in skt; //estructura del cliente
	//int sockfd, bytes, i; //socket, estado
	char /*buf[1024],urlGet[1024], tcpOrd[1024],*/ request[1024];
	//struct hostent *host;
	//char /*serialOrd[14],*/ tmpUrl[128]/*, serialOrd2[14], serialOrd3[16], serialOrd4[14]*/;
	//char *tmpBuff, *httpResponse;
	int error=0;
    //char *MacCore;
	//5.99M
	/*unsigned char bufTec[2];
	char *IdservCryp, *serialCryp;*/
	int intentosCore = 0, intentosCfm = 0, ret = 0;
	FILE *fp;
	if(nIntentos < 2)
	{
		/*CURL *curl;
		CURLcode res;
		struct WriteThis pooh;

		pooh.readptr = data;
		pooh.sizeleft = (long)strlen(data);*/
		
		
		//const char *request =  "<?xml version='1.0' encoding='utf-8'?><soap:Envelope xmlns:xsi='http://www.w3.org/2001/XMLSchema-instance' xmlns:xsd='http://www.w3.org/2001/XMLSchema\' xmlns:soap='http://schemas.xmlsoap.org/soap/envelope/'><soap:Body><GetSTBinfo xmlns='http://tempuri.org/'><strMAC>00-07-67-32-23-98</strMAC></GetSTBinfo></soap:Body></soap:Envelope>";
		//5.99M
		intentosCore = 0;
		while(intentosCore!=2)
		{
        CURL *curl;
		CURLcode res;
		struct WriteThis pooh;

		pooh.readptr = data;
		pooh.sizeleft = (long)strlen(data);
		struct curl_slist *slist = NULL;
		remove(REG_XML);
		remove(REG_XMLERR);
		remove(AUTO_CNF_FILE);
		////Cambio simbolo MAC
		//MacCore = getMAC("eth0");//cambiar mac por MAcCore si encriptan
		//MacCore[17]='\0';
		//TRACE(DEBUG_CRITICAL,"MacCore %s \n", MacCore);
        printf("http1\n");
		TRACE(DEBUG_CRITICAL,"MacCore %s \n", Mac);
		memset( request, '\0', 1024 ); //inicializacion del buffer
		printf("http11\n");
		strcat(request, "<?xml version='1.0' encoding='utf-8'?><soap:Envelope xmlns:xsi='http://www.w3.org/2001/XMLSchema-instance' xmlns:xsd='http://www.w3.org/2001/XMLSchema\' xmlns:soap='http://schemas.xmlsoap.org/soap/envelope/'><soap:Body><GetSTBinfo2 xmlns='http://tempuri.org/'><strMAC>'");
		printf("http12\n");
		strcat(request, Mac);
		printf("http13\n");
		strcat(request,"'</strMAC></GetSTBinfo2></soap:Body></soap:Envelope>");
		//MacCore = getMAC("eth0");
		//char *request;
		printf("http2\n");
		TRACE(DEBUG_CRITICAL,"MACCOREEEE \n");
		//sprintf(request, "<?xml version='1.0' encoding='utf-8'?><soap:Envelope xmlns:xsi='http://www.w3.org/2001/XMLSchema-instance' xmlns:xsd='http://www.w3.org/2001/XMLSchema\' xmlns:soap='http://schemas.xmlsoap.org/soap/envelope/'><soap:Body><GetSTBinfo xmlns='http://tempuri.org/'><strMAC>%s</strMAC></GetSTBinfo></soap:Body></soap:Envelope>", Mac);
		TRACE(DEBUG_CRITICAL,"request %s \n", request);
		TRACE(DEBUG_CRITICAL,"MACCOREEEEappen\n");
		printf("http3\n");
		slist = curl_slist_append(slist,"Content-type: text/xml;charset=utf-8 Accept: application/xml Cache-Control: no-cache Pragma: no-cache SOAPAction: http://tempuri.org/GetSTBinfo Content-length: 335");
		TRACE(DEBUG_CRITICAL,"MACCOREEEE1\n");
		printf("http4\n");
		curl_global_init(CURL_GLOBAL_ALL);
		TRACE(DEBUG_CRITICAL,"MACCOREEEE2\n");
		  curl = curl_easy_init();
		  TRACE(DEBUG_CRITICAL,"MACCOREEEE3\n");
	  if(curl) {

		FILE *dr=fopen(REG_XMLERR,"w+");
		if(dr !=0)
		{
			curl_easy_setopt(curl,CURLOPT_STDERR,dr);
		}
		//printf(stderr, "curl 1\n");
		/*curl_easy_setopt(curl, CURLOPT_URL, "http://213.98.254.178:50288/hmcore/service.asmx?WSDL");*/
		//produccioncurl_easy_setopt(curl, CURLOPT_URL, "http://core.onthespot.com:50288/service.asmx?WSDL");
		//curl_easy_setopt(curl, CURLOPT_URL, "http://88.6.111.26:50288/service.asmx?WSDL");//prueba
		//curl_easy_setopt(curl, CURLOPT_URL, "http://myonthespot.es:50288/hmcore/service.asmx?WSDL");
		//6.00G plat....
		if(intentosCore==0)
		{
			//curl_easy_setopt(curl, CURLOPT_URL, "http://88.6.111.26:50288/service.asmx?WSDL");//prueba
			curl_easy_setopt(curl, CURLOPT_URL, "http://213.98.254.178:80/service.asmx?WSDL");
		}
		else
		{
			//curl_easy_setopt(curl, CURLOPT_URL, "http://88.6.111.26:50288/service.asmx?WSDL");//prueba
			/*curl_easy_setopt(curl, CURLOPT_URL, "http://core.onthespot.com:50288/service.asmx?WSDL");*/
			curl_easy_setopt(curl, CURLOPT_URL, "http://core.onthespot.com:80/service.asmx?WSDL");//5.99T cambio al puerto 80
		}
	//    /* Now specify the POST data */ 
		curl_easy_setopt(curl, CURLOPT_POST, 1);
		curl_easy_setopt(curl, CURLOPT_POSTFIELDS, request);
		curl_easy_setopt(curl, CURLOPT_HTTPHEADER, slist);
		printf("curl 22\n");

		curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, write_callback);
		printf("curl 23\n");

		curl_easy_setopt(curl, CURLOPT_WRITEDATA, &pooh);

	////    /* get verbose debug output please */
		curl_easy_setopt(curl, CURLOPT_VERBOSE, 1L);
		printf("curl 23\n");

		//printf(stderr, "curl 2\n");
	////    /* Perform the request, res will get the return code */ 
		res = curl_easy_perform(curl);
		printf("curl 29\n");
		fprintf(dr,"Result %d", res);
		printf("curl 30\n");
		fclose(dr);
		printf("curl 31\n");
	////    /* Check for errors */ 
		if(res != CURLE_OK)
		  fprintf(stderr, "curl_easy_perform() failed: %s\n",curl_easy_strerror(res));
		printf("curl 32\n");
		//printf(stderr, "curl 3\n");
		/* always cleanup */ 
		//curl_easy_cleanup(curl);//5.99
	  }
	  printf("curl 33\n");
	  curl_global_cleanup();
	  printf("curl 34\n");
	  curl_slist_free_all(slist);
		printf("curl 24\n");
		sleep(5);
		/*if(streamFile(REG_XML, strFtpIP, idMac))
			return 9;*/
		//5.99M
		//return 4; para prueba
		if(ret=streamFile(REG_XML, strFtpIP, idMac, strNomServer, strIdService, strFTPmode, strIpFtp, strFtpPort, strUser, strPassw, strModeFtp, strIdioma))
		//if(0)
		{
			 printf("vuelve1\n");
			
			if (ret==1)
			{
				intentosCore++;
				sleep(1);
			}
			else
			{

				if(ret == 11 || ret == 12 || ret == 13)
				{
					if((fp = fopen(AUTO_CNF_FILE, "w")))
					{
						TRACE(DEBUG_CRITICAL, "file written vacios\n");
						fprintf(fp, "SN=SC0000\n");
						fprintf(fp, "NOMSR=SC0000\n");
						fprintf(fp, "IPSR=SC0000\n");
						fprintf(fp, "IDSV=SC0000\n");
						fprintf(fp, "MODEFTP=SC0000\n");
						fprintf(fp, "IPFTP=SC0000\n");
						fprintf(fp, "PORTFTP=SC0000\n");
						fprintf(fp, "UFTP=SC0000\n");
						fprintf(fp, "PWFTP=SC0000\n");
						fprintf(fp, "IDIOMA=SC0000\n");
						
						//fflush(fp);
						//fsync(fileno(fp));
						fclose(fp);
						TRACE(DEBUG_CRITICAL, "file written\n");
					}
				}
				if(ret == 13)
				{
					intentosCore++;
					sleep(1);
				}
				else
					return ret;
			}
		}
		else
			break;

		}
		 printf("vuelve2\n");
	if(intentosCore==2)
		return 8;
	}
	intentosCfm = 0;
	 printf("vuelve3\n");
    while(intentosCfm!=3)
	{
		if(intentosCfm%2==0)
		{
			 printf("vuelve4\n");
			//strcpy(tmpUrl, strFtpIP);
			//Si ip es incorrecta ponemos por defecto
			 //strcpy(tmpUrl, "172.16.5.60");
			 TRACE(DEBUG_CRITICAL,"Ippppppppppppppp %s \n",strFtpIP);
			 TRACE(DEBUG_CRITICAL,"Tamañooooooooooo %d \n",strlen(strFtpIP));
			 if (strlen(strFtpIP)>0)
			 {
				 printf("vuelve6\n");
				 TRACE(DEBUG_CRITICAL,"SERIE %s \n",idMac);
				 TRACE(DEBUG_CRITICAL,"strIdService %s \n",strIdService);
				 TRACE(DEBUG_CRITICAL, "strFtpIP ESSSSSSS %s \n", strFtpIP);
				 error = registroCfm(strFtpIP, idMac, strIdService);//5.99M
				 TRACE(DEBUG_CRITICAL, "VAMOS A REGISTER POR IP %d\n", error);
				 
			 }
			 else
			{
				error = 9;
				TRACE(DEBUG_CRITICAL,"URLUDP VACIA\n");
				writeLogHilo(DEBUG_CRITICAL,"URLUDP VACIA\n");

			}
		}
		else
		{	 printf("vuelve5\n");
	        //Si ip es incorrecta ponemos por defecto
			//strcpy(tmpUrl, strNomServer);
		if (strlen(strNomServer)>0)
			 {
				 printf("vuelve6\n");
				 TRACE(DEBUG_CRITICAL,"SERIE %s \n",idMac);
				 TRACE(DEBUG_CRITICAL,"strIdService %s \n",strIdService);
				 error = registroCfm(strNomServer, idMac, strIdService);//5.99M
				TRACE(DEBUG_CRITICAL, "VAMOS A REGISTER POR DNS %d\n", error);
			 }
			else
			{
				error = 9;
				TRACE(DEBUG_CRITICAL,"URLUDP VACIA\n");
				writeLogHilo(DEBUG_CRITICAL,"URLUDP VACIA\n");

			}
		}
		//5.99M
		intentosCfm++;
		sleep(5);
		if (!error || (error==5))
			break;
	
	
	
	
}
return error;

}//fin funcion listenerControlHttpMAC

//MB Diciembre 2011 para encontrar ID terminal en MAC
tProcessMessageResult extractRecipientMAC(char **message, char *ID)
{
	char *readPointer;///< La necesito para recorrer el mensaje
	if((readPointer = strtok(*message,FIELD_SPLITTER))==NULL)/// Significa que el ID del destinatario no se ha podido obtener del mensaje
	{
		TRACE(DEBUG_CRITICAL,"No puede encontrarse el ID del destinatario en el siguiente mensaje:\n\t%s\n",*message);
		return RECIPIENT_NOT_FOUND;
	}
	
	strcpy(ID,readPointer);
	
	///El destinatario se puede encontrar, se continúa procesando
	TRACE(DEBUG_CRITICAL,"Destinatario del mensaje encontrado:%s\n",ID);
	
	if (strlen(ID)!=6)/// El formato del ID del destinatario ha de tener 6 dígitos, en otro caso es incorrecto.
	{
		TRACE(DEBUG_CRITICAL,"ID de destinatario %s con formato incorrecto.\n",ID);
		return WRONG_FORMAT;
	}
	
	///El ID tiene seis dígitos, su formato es correcto. Se continúa procesando.
	TRACE(DEBUG_CRITICAL,"Formato de mensaje correcto. Se continúa el procesado del mensaje:\n\t%s\n",*message);
	
	TRACE(DEBUG_CRITICAL,"Destinatario extraído correctamente. Mensaje resultante: %s\n", *message);
			
	/// En caso de no haber encontrado ningun error se devuelve un codigo de que se ha extraido correctamente
	return MESSAGE_OK;/// el ID del destinatario
}//fin funcion extractRecipient

//5.99R para encontrar Mensaje
tProcessMessageResult extractRecipientGenerica(char **message, char *generico)
{
	
	char *readPointer = strtok(*message,FIELD_SPLITTER);
	if((readPointer = strtok(NULL,FIELD_SPLITTER))==NULL)/// Significa que el ID del destinatario no se ha podido obtener del mensaje
	{
		TRACE(DEBUG_CRITICAL,"No puede encontrarse el  mensaje:\n\t%s\n",*message);
		return RECIPIENT_NOT_FOUND;
	}
	if((readPointer = strtok(NULL,FIELD_SPLITTER))==NULL)/// Significa que el ID del destinatario no se ha podido obtener del mensaje
	{
		TRACE(DEBUG_CRITICAL,"No puede encontrarse el  mensaje:\n\t%s\n",*message);
		return RECIPIENT_NOT_FOUND;
	}
	
	strncpy(generico,readPointer, 30);
	generico[30]='\0';
	
	///El destinatario se puede encontrar, se continúa procesando
	TRACE(DEBUG_CRITICAL,"Destinatario del mensaje encontrado:%s\n",generico);
	
	
	///El ID tiene seis dígitos, su formato es correcto. Se continúa procesando.
	TRACE(DEBUG_CRITICAL,"Formato de mensaje correcto. Se continúa el procesado del mensaje:\n\t%s\n",*message);
	
	TRACE(DEBUG_CRITICAL,"Destinatario extraído correctamente. Mensaje resultante: %s\n", *message);
			
	/// En caso de no haber encontrado ningun error se devuelve un codigo de que se ha extraido correctamente
	return MESSAGE_OK;/// el ID del destinatario
}//fin funcion extractRecipient

//5.99M lee xml
int streamFile(char *filename, char *strFtpIP, char *idMac, char *strNomServer, char *strIdService, char *strFTPmode, char *strIpFtp, char *strFtpPort, char *strUser, char *strPassw, char *strModeFtp, char *strIdioma) 
{

FILE *fp;
int  lineCounter = 0, i;
char lineBuffer[1024];// Ver en registro 
char  *ptr;
static char tmpBuff[128], tmpStrBuff[128], tmpStrBuff2[128], tmpStrBuff3[128], tmpStrBuff4[128], tmpStrBuff5[128], tmpStrBuff6[128], tmpStrBuff7[128], tmpStrBuff8[128], tmpStrBuff9[128];
int nIdiomas;
char idiomas[10][21];


//printf("streammmmmmmmmmm\n");
if ((fp=fopen(filename, "r"))!=NULL)
{
	//printf("streammmmmmmmmmm 2\n");
	while(readLineXML(fp, lineBuffer, &lineCounter, NULL)>0)
	{
		//printf("streammmmmmmmmmm 3\n");
		
		printf("curl 2\n");
		ptr = strstr(lineBuffer, "strSN>");//E_SCE1
        if ((ptr!=NULL))
		{
			ptr+=5;
			for(i=0;i<8;i++) tmpBuff[i] = *(++ptr);
            tmpBuff[i] = '\0';
               
			//printf("streammmmmmmmmmm 4\n");
			strncpy(tmpStrBuff, tmpBuff, 8);
			tmpStrBuff[i] = '\0';
			TRACE(DEBUG_CRITICAL,"ID de destinatario %s \n",tmpStrBuff);
			if(strcmp(tmpStrBuff, "E_SC0028")== 0)
			{
				//printf("streammmmmmmmmmm 5555555\n");
				return 11;
			}
			else if (strcmp(tmpStrBuff, "E_SC0029")== 0)
			{
				//printf("streammmmmmmmmmm 666666666\n");
				return 12;
			}
			else 
			{
				tmpStrBuff[6] = '\0';
				TRACE(DEBUG_CRITICAL,"ID de destinatario Correcto %s \n",tmpStrBuff);
			}

			strncpy(idMac, tmpStrBuff, 6);
			idMac[6] = '\0';
			TRACE(DEBUG_CRITICAL,"ID de idMac %s \n",idMac);								
			
		}
		else
			return 13;
		
		 ptr = strstr(lineBuffer, "strNomServer>");
		 if ((ptr!=NULL))
		 {
				printf("curl 3\n");
                //tmpBuff[0] = '\0';
				ptr+=12;
				for(i=0;i<128;i++) 
				{
					tmpBuff[i] = *(++ptr);
					if(tmpBuff[i] == '<')
						break;
				}
                tmpBuff[i] = '\0';
               
				//printf("streammmmmmmmmmm 6\n");
					
	
				//strcpy(tmpStrBuff2, tmpBuff);
				strcpy(strNomServer, tmpBuff);
				strNomServer[strlen(tmpBuff)] = '\0';
		
				TRACE(DEBUG_CRITICAL,"Ipname de destinatario %s \n",strNomServer);
				
		 }

		//	 //5.99J lectura de nuevo core
		 ptr = strstr(lineBuffer, "strIPserver>");
		 //printf("streammmmmmmmmmm 1\n");
		 if ((ptr!=NULL))
		 {
			 printf("curl 4\n");
                //tmpStrBuff2[0] = '\0';
				ptr+=11;
				//printf("streammmmmmmmmmm 2\n");
		//		//tmpBuff[i] = '\0';
				for(i=0;i<16;i++) 
				{
					//tmpBuff[i] = *(++ptr);
					tmpStrBuff2[i] = *(++ptr);
					//if(tmpBuff[i] == '<')
					if(tmpStrBuff2[i] == '<')
						break;
				}
               tmpStrBuff2[i] = '\0';
		//		printf("curl tmp %s\n", tmpBuff);
  //             
		//	printf("streammmmmmmmmmm 6\n");
		//			
	
		//	//strcpy(tmpStrBuff2, tmpBuff);
		
		strcpy(strFtpIP, tmpStrBuff2);
		strFtpIP[strlen(tmpStrBuff2)] = '\0';
		//
		////printf("serial es %s\n", idMac);
		////printf("ip es %s\n", strFtpIP);
		if(checkIPAddr(strFtpIP, 0, NULL, NULL, NULL))
        {
           TRACE(DEBUG_CRITICAL,"Ip de destinatario errorrrr %s \n",strFtpIP);   		
           strcpy(strIpFtp, "SC0000");
        }
		
		TRACE(DEBUG_CRITICAL,"Ip de destinatario %s \n",strFtpIP);
		

			
		 }
		 	 //5.99J lectura de nuevo core
		 ptr = strstr(lineBuffer, "strIdService>");
		 TRACE(DEBUG_CRITICAL,"Ip de destinatario5 %s \n",strFtpIP);
		 if ((ptr!=NULL))
		 {
			 printf("curl 5\n");
			 tmpStrBuff3[0] = '\0';
               TRACE(DEBUG_CRITICAL,"Ip de destinatario6 %s \n",strFtpIP); 
				ptr+=12;
				for(i=0;i<14;i++) 
				{
					tmpStrBuff3[i] = *(++ptr);
					if(tmpStrBuff3[i] == '<')
						break;
				}
				TRACE(DEBUG_CRITICAL,"Ip de destinatario7 %s \n",strFtpIP);
                tmpStrBuff3[i] = '\0';
               
			//printf("streammmmmmmmmmm 6\n");
					
	
			//strcpy(tmpStrBuff2, tmpBuff);
			strcpy(strIdService, tmpStrBuff3);
			strIdService[strlen(tmpStrBuff3)] = '\0';
		//printf("serial es %s\n", idMac);
		//printf("ip es %s\n", strFtpIP);
			TRACE(DEBUG_CRITICAL,"Idser de destinatario %s \n",strIdService);
			TRACE(DEBUG_CRITICAL,"Ip de destinatario %s \n",strFtpIP);
			
		 }
		 ptr = strstr(lineBuffer, "strFTPmode>");
		 if ((ptr!=NULL))
		 {
			 printf("curl 6\n");
                
				ptr+=10;
				for(i=0;i<1;i++) 
				{
					tmpStrBuff4[i] = *(++ptr);
					if(tmpStrBuff4[i] == '<')
						break;
				}
                tmpStrBuff4[i] = '\0';
               
			//printf("streammmmmmmmmmm 6\n");
					
			
			//strcpy(tmpStrBuff2, tmpBuff);
			strcpy(strFTPmode, tmpStrBuff4);
			strFTPmode[strlen(tmpStrBuff4)] = '\0';
		
		//printf("serial es %s\n", idMac);
		//printf("ip es %s\n", strFtpIP);
			TRACE(DEBUG_CRITICAL,"modo ftp de destinatario %s \n",strFTPmode);
TRACE(DEBUG_CRITICAL,"Ip de destinatario %s \n",strFtpIP);
			
		 }
		else
		{
			strcpy(strFTPmode, "P");
			TRACE(DEBUG_CRITICAL,"modo ftp de destinatariodef %s \n",strFTPmode);
		}
		// 	 //5.99J lectura de nuevo core
		 ptr = strstr(lineBuffer, "strIpFtp>");
		 if ((ptr!=NULL))
		 {
			 printf("curl 7\n");
				ptr+=8;
				for(i=0;i<16;i++) 
				{
					tmpStrBuff5[i] = *(++ptr);
					if(tmpStrBuff5[i] == '<')
						break;
				}
                tmpStrBuff5[i] = '\0';
               
			//printf("streammmmmmmmmmm 6\n");
					
			
			//strcpy(tmpStrBuff2, tmpBuff);
			strcpy(strIpFtp, tmpStrBuff5);
			strIpFtp[strlen(tmpStrBuff5)] = '\0';
		
		//printf("serial es %s\n", idMac);
		//printf("ip es %s\n", strFtpIP);
			TRACE(DEBUG_CRITICAL,"Ipftp de destinatario %s \n",strIpFtp);
			TRACE(DEBUG_CRITICAL,"Ip de destinatario %s \n",strFtpIP);
		 }
		 else
		{
			strcpy(strIpFtp, "213.98.254.172");
			TRACE(DEBUG_CRITICAL,"Ipftp de destinatariodef %s \n",strIpFtp);
		}
		 ptr = strstr(lineBuffer, "strFtpPort>");
		 if ((ptr!=NULL))
		 {
			 printf("curl 8\n");
               
				ptr+=10;
				for(i=0;i<10;i++) 
				{
					tmpStrBuff6[i] = *(++ptr);
					if(tmpStrBuff6[i] == '<')
						break;
				}
                tmpStrBuff6[i] = '\0';
               
			//printf("streammmmmmmmmmm 6\n");
					
			
			
			//strcpy(tmpStrBuff2, tmpBuff);
			strcpy(strFtpPort, tmpStrBuff6);
			strFtpPort[strlen(tmpStrBuff6)] = '\0';
		
		//printf("serial es %s\n", idMac);
		//printf("ip es %s\n", strFtpIP);
			TRACE(DEBUG_CRITICAL,"puerto de destinatario %s \n",strFtpPort);
TRACE(DEBUG_CRITICAL,"Ip de destinatario %s \n",strFtpIP);
			
		 }
		 else
		{
			strcpy(strFtpPort, "21");
			TRACE(DEBUG_CRITICAL,"puerto de destinatariodef %s \n",strFtpPort);

		}
		// 	 //5.99J lectura de nuevo core
		 ptr = strstr(lineBuffer, "strUser>");
		 if ((ptr!=NULL))
		 {
			 //printf("curl 9\n");
               
				ptr+=7;
				for(i=0;i<51;i++) 
				{
					tmpStrBuff7[i] = *(++ptr);
					if(tmpStrBuff7[i] == '<')
						break;
				}
                tmpStrBuff7[i] = '\0';
               
			//printf("streammmmmmmmmmm 6\n");
					
					
			
			
			//strcpy(tmpStrBuff2, tmpBuff);
			strcpy(strUser, tmpStrBuff7);
			strUser[strlen(tmpStrBuff7)] = '\0';
		
		//printf("serial es %s\n", idMac);
		//printf("ip es %s\n", strFtpIP);
			TRACE(DEBUG_CRITICAL,"user de destinatario %s \n",strUser);
TRACE(DEBUG_CRITICAL,"Ip de destinatario %s \n",strFtpIP);
			
		 }
		 else
		{
			strcpy(strUser, "sthilodes");
			TRACE(DEBUG_CRITICAL,"user de destinatariodef %s \n",strUser);
		}
		// 	 //5.99J lectura de nuevo core
		 ptr = strstr(lineBuffer, "strPassw>");
		 if ((ptr!=NULL))
		 {
			 //printf("curl 10\n");
				ptr+=8;
				for(i=0;i<51;i++) 
				{
					tmpStrBuff8[i] = *(++ptr);
					if(tmpStrBuff8[i] == '<')
						break;
				}
                tmpStrBuff8[i] = '\0';
               
			//printf("streammmmmmmmmmm 6\n");
					
		
			//strcpy(tmpStrBuff2, tmpBuff);
			strcpy(strPassw, tmpStrBuff8);
			strPassw[strlen(tmpStrBuff8)] = '\0';
		
		//printf("serial es %s\n", idMac);
		//printf("ip es %s\n", strFtpIP);
			TRACE(DEBUG_CRITICAL,"pass de destinatario %s \n",strPassw);
	TRACE(DEBUG_CRITICAL,"Ip de destinatario %s \n",strFtpIP);
			
		 }
		  else
		{
			strcpy(strPassw, "sthd");
			TRACE(DEBUG_CRITICAL,"pass de destinatariodef %s \n",strPassw);
		}
		 TRACE(DEBUG_CRITICAL,"Ippppppppppppppp1 %s \n",strFtpIP);
		// 	 //5.99J lectura de nuevo core
		 ptr = strstr(lineBuffer, "strIdioma>");
		 if ((ptr!=NULL))
		 {
			 //printf("curl 11\n");
             
				ptr+=9;
				for(i=0;i<2;i++) 
				{
					tmpStrBuff9[i] = *(++ptr);
					if(tmpStrBuff9[i] == '<')
						break;
				}
                tmpStrBuff9[i] = '\0';
               
			//printf("streammmmmmmmmmm 6\n");
					
			
			//strcpy(tmpStrBuff2, tmpBuff);
			strcpy(strIdioma, tmpStrBuff9);
			strIdioma[strlen(tmpStrBuff9)] = '\0';
		
		//printf("serial es %s\n", idMac);
		//printf("ip es %s\n", strFtpIP);
			TRACE(DEBUG_CRITICAL,"Idioma de destinatario %s \n", strIdioma);
TRACE(DEBUG_CRITICAL,"Ip de destinatario %s \n",strFtpIP);
			
		 }
		else
		{
			strcpy(strIdioma, "EN");
			TRACE(DEBUG_CRITICAL,"Idioma de destinatariodef %s \n", strIdioma);

		}
		 TRACE(DEBUG_CRITICAL,"Ippppppppppppppp2 %s \n",strFtpIP);
			 //printf("streammmmmmmmmmm 7\n");
		
		//printf("streammmmmmmmmmm 8\n");
	}
	//printf("streammmmmmmmmmm 9\n");
	fclose(fp);

}
else
{
	return 1;
}
printf("streammmmmmmmmmm 10\n");
if((fp = fopen(AUTO_CNF_FILE, "w")))
{
	printf("streammmmmmmmmmm 11\n");
	fprintf(fp, "SN=%s\n", idMac);
	fprintf(fp, "NOMSR=%s\n", strNomServer);
	fprintf(fp, "IPSR=%s\n", strFtpIP);
	fprintf(fp, "IDSV=%s\n", strIdService);
	fprintf(fp, "MODEFTP=%s\n", strFTPmode);
	fprintf(fp, "IPFTP=%s\n", strIpFtp);
	fprintf(fp, "PORTFTP=%s\n", strFtpPort);
	fprintf(fp, "UFTP=%s\n", strUser);
	fprintf(fp, "PWFTP=%s\n", strPassw);
	fprintf(fp, "IDIOMA=%s\n", strIdioma);
	TRACE(DEBUG_CRITICAL, "file written\n");
	//fflush(fp);
	//fsync(fileno(fp));
	fclose(fp);
	TRACE(DEBUG_CRITICAL, "file written\n");
}
TRACE(DEBUG_CRITICAL,"Ippppppppppppppp3 %s \n",strFtpIP);
if ((strcmp(strIpFtp, "SC0000")!= 0))
{
	if((fp = fopen(SERVERS_FILE, "w")))
	{
		
		fprintf(fp, "FTP=%s\n", strIpFtp);
		fprintf(fp, "UDP=%s\n", strIpFtp);
		TRACE(DEBUG_CRITICAL, "file written2\n");
		fflush(fp);
		fsync(fileno(fp));
		fclose(fp);
	}
}
TRACE(DEBUG_CRITICAL,"Ippppppppppppppp4 %s \n",strFtpIP);
if ((strcmp(strUser, "SC0000")!= 0) && (strcmp(strPassw, "SC0000")!= 0))
{
	if((fp = fopen(USER_DEF_FILE, "w")))
		if(fp != NULL){
			fprintf(fp, "USUARIO_FTP=%s\n", strUser);
			fprintf(fp, "CLAVE_FTP=%s\n", strPassw);
			fflush(fp);
			TRACE(DEBUG_CRITICAL, "file written3\n");
			fsync(fileno(fp));
			fclose(fp);
		}
	strncpy(config[48], strUser, strlen(strUser));
	config[48][strlen(strUser)] = '\0';
	strncpy(config[49], strPassw, strlen(strPassw));
	config[49][strlen(strPassw)] = '\0';
	CaesarCrypt(config[49], 1);
}
if ((strcmp(strIdioma, "SC0000")!= 0))
{
	
	nIdiomas = dameIdiomas(idiomas);
	if(nIdiomas > 0){ 
	fp = fopen(LANG_CONF, "w+");
		if(fp != NULL){
			TRACE(DEBUG_CRITICAL, "file writtenidioma\n");
			if((strcmp(strIdioma, "ES")== 0))
				fprintf(fp, "IDIOMA=ESPAÑOL");
			else if((strcmp(strIdioma, "EN")== 0))
				fprintf(fp, "IDIOMA=ENGLISH");
			else if ((strcmp(strIdioma, "PT")== 0))
				fprintf(fp, "IDIOMA=PORTUGUÊS");
			fflush(fp);
			fclose(fp);
			leeConfIdioma();
		}
	}

}
if ((strcmp(strIdService, "SC0000")== 0))
{
	return 14;
}
if (((strcmp(strNomServer, "SC0000")== 0)&&(strcmp(strFtpIP, "SC0000")== 0)))
{
	return 15;
}

printf("streammmmmmmmmmm 12\n");
return 0;
}

static int readLineXML(FILE *filePtr, char *buff, int *lineCounter, char *fakeRead)
{
	int chr;
	int  count = 0;
	
	
	if (fakeRead==NULL)
	{
        memset(buff, '\0', 1024);
        
        do
        {
            chr = fgetc(filePtr);
            
            if (count<1024)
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
        strncpy(buff, fakeRead, 1024);
        count = strlen(buff);
   	}
    printf("count 12 %d\n", count);
	return count;
}

//5.99M
//Funcion que llama a register.cfm del servidor que se le indica
int registroCfm(char *tmpUrl, char *idMac, char *strIdService)
{
	int error = 0;
	struct sockaddr_in skt; //estructura del cliente
	int sockfd, bytes; //socket, estado
	char buf[1024],urlGet[1024], tcpOrd[1024];
	struct hostent *host;
	char serialOrd[17], /*tmpUrl[128],*/ serialOrd2[14], serialOrd3[16], serialOrd4[14], serialOrd5[50];
	char *tmpBuff, *httpResponse;
	int  intentosCfm = 0;
	char IdservCryp[128], serialCryp[128];
	
	host= gethostbyname(tmpUrl);
	if (host == NULL) {TRACE(DEBUG_CRITICAL, "Ha fallado el gethostbyname\n");}
		TRACE(DEBUG_CRITICAL, "gethostbyname realizado\n");

	//TRACE(DEBUG_CRITICAL, "h_name %s\n", host->h_name);
	TRACE(DEBUG_CRITICAL, "Dentro de listenerControl3 Http\n");
	if (host)
	{
		TRACE(DEBUG_CRITICAL, "h_name %s\n", host->h_name);
		memset(&skt, 0, sizeof(skt));
		skt.sin_family= AF_INET; //familia de direcciones
		skt.sin_port= htons(80); //puerto

		memcpy(&skt.sin_addr.s_addr, host->h_addr_list[0], host->h_length);
		
	  //
		TRACE(DEBUG_CRITICAL, "Dentro de listenerControl if Http\n");
		if( (sockfd=socket( AF_INET, SOCK_STREAM, 0 ))==-1 ) //error al cerar socket
		{
			fprintf( stderr, "[ERROR] No es posible crear el socket :: %s.\n\r", strerror(errno) ); //error marcar
			error=4;
		}
		else
		{
			TRACE(DEBUG_CRITICAL, "Dentro de listenerControl if Httppppppp\n");
		//conectando al servidor
			printf( "-- %s --", inet_ntoa(skt.sin_addr) );
						
			if(connect( sockfd, (struct sockaddr *)&skt, sizeof(skt) )==-1 )
			{
			fprintf( stderr, "[ERROR] No es posible conectar al servidor :: %s.\n\r", strerror(errno) ); //error marcar
			close(sockfd);
				if (strstr (strerror(errno),"Connection refused")!=NULL)
				{
					//Puerto
					TRACE(DEBUG_CRITICAL, "Puerto\n");
					error=6;
				}			
				else if (strstr (strerror(errno),"No route to host")!=NULL)
				{
					//Red
					TRACE(DEBUG_CRITICAL, "Cable red\n");
					error=7;
				}			
				else if (strstr (strerror(errno),"Connection timed out")!=NULL)
				{
					//Red
					TRACE(DEBUG_CRITICAL, "Firewall\n");
					error=5;
				}
				else
				{
					error=8;
				}
			}
			else
			{
				
				printf( "\nCONNECT[%s]\t[OK]", inet_ntoa(skt.sin_addr) );
				TRACE(DEBUG_CRITICAL, "Dentro de listenerControl conect Http\n");
				memset( buf, '\0', 1024 ); //inicializacion del buffer
				memset( urlGet, '\0', 1024 ); //inicializacion del buffer
				
				strcat(urlGet,"/");
				strcat(urlGet,"mmd/ws/register2.cfm");
				TRACE(DEBUG_CRITICAL, "urlGet1 es %s\n", urlGet);
				strcpy(serialCryp, idMac);
				strcpy(IdservCryp, strIdService);
				CaesarCrypt(serialCryp, 0);
				CaesarCrypt(IdservCryp, 0);
				TRACE(DEBUG_CRITICAL, "urlGet11111 \n");
				strcat(urlGet,"?id=");
				strcat(urlGet, serialCryp);
				strcat(urlGet,"&s=");
				strcat(urlGet, IdservCryp);

				TRACE(DEBUG_CRITICAL, "urlGet2 es %s\n", urlGet);
				strcat(buf,"GET ");
				strcat(buf,urlGet);
				strcat(buf," HTTP/1.0\r\nHost: ");
				strcat(buf, tmpUrl);
				strcat(buf, "\r\nUser-Agent:USERAGENT\r\n\r\n");
				
				TRACE(DEBUG_CRITICAL, "BUF es %s\n", buf);

				if( send( sockfd, buf, strlen(buf), 0 )==-1 ) //enviando saludo al servidor
				{
					printf( "[IP: %s] No pudo completar sincronizacion inicial (hola error).\n\r", inet_ntoa(skt.sin_addr) );
					error=4;
					close(sockfd);
				}
				else
				{
					printf( "\nEnviando GET\t[OK]" );
					TRACE(DEBUG_CRITICAL, "Dentro de listenerControl get Http\n");
					bytes= recv( sockfd, buf, 1024, 0 ); //recepcionando saludo del servidor
					TRACE(DEBUG_CRITICAL,  "BYTES recibidossssssssssss%i", bytes );
	 
					if( bytes==-1 ) //error del socket
					{
						printf( "[IP: %s] Error en el socket.\n\r", inet_ntoa(skt.sin_addr) );
						TRACE(DEBUG_CRITICAL, "[IP: %s] Error en el socket.\n\r", inet_ntoa(skt.sin_addr));
						error=4;
						close(sockfd);
					}
					else if( bytes==0 ) //cierre de conexion por el cliente
					{
						printf( "[IP: %s] Cliente cerro la conexion.\n\r", inet_ntoa(skt.sin_addr) );
						TRACE(DEBUG_CRITICAL, "[IP: %s] Cliente cerro la conexion.\n\r", inet_ntoa(skt.sin_addr));
						error=4;
						close(sockfd);
					}
					else
					{
						
						
						close(sockfd);
						TRACE(DEBUG_CRITICAL, "\n---- RESULTADO \n" );
						TRACE(DEBUG_CRITICAL, "El contenido del paquete http es %s\n", buf);
						strcpy(serialOrd, "ERROR#REGISTRADO");
						strcpy(serialOrd2, "ERROR#NOEXISTE");
						strcpy(serialOrd3, "#OK");
						strcpy(serialOrd4, "ERROR#SINFICHE");
						strcpy(serialOrd5, "ERROR#GENERICO");//5.99R
						httpResponse = strtok_rr(buf, '\r\n', &tmpBuff);
						memset( tcpOrd, '\0', 1024 ); //inicializacion del buffer
						strcpy(tcpOrd, httpResponse);
						
						
						while(httpResponse!=NULL)
						{
							strcpy(tcpOrd, httpResponse);
							TRACE(DEBUG_CRITICAL, "Orden siguiente es %s\n", tcpOrd);
							if(strstr(tcpOrd,serialOrd)!=NULL)
							{
								TRACE(DEBUG_CRITICAL, "REGISTRADO\n");
									 error =  1;
									 return error;
							}
							else if (strstr(tcpOrd,serialOrd2)!=NULL)
							{
								TRACE(DEBUG_CRITICAL, "NOEXISTE\n");
									 error =  13;
									 return error;
							}
							else if (strstr(tcpOrd,serialOrd4)!=NULL)
							{
								TRACE(DEBUG_CRITICAL, "SINFICHERO\n");
									 error =  10;
									 return error;
							}
							else if (strstr(tcpOrd,serialOrd5)!=NULL)//5.99R
							{
								TRACE(DEBUG_CRITICAL, "GENERICO\n");
								
								char recipientGenerica[30]="";
								char recipientGenericaV[30]="";///< ID del terminal destino de la trama recibida (se comprobara si este terminal es el destinatario de esa trama)
								char *message = tcpOrd;	///< Puntero al mensaje (para poder operar y extraer los campos)
								///Se intenta extraer el ID del destinatario de la trama
								TRACE(DEBUG_CRITICAL, "mensaje %s\n", message);
								if(extractRecipientGenerica(&message, recipientGenerica)!=MESSAGE_OK)
								{
									///No se ha podido extraer (el formato del mensaje es erroneo)
									TRACE(DEBUG_CRITICAL, "Error al intentar extraer el destinatario de la trama UDP.\n");
									
										showMessage(-1, 0, MSG_ERRORSDK, "               GENERICO", 1, 2);
										
										showMessage(-1, 0, " ", MSG_WAIT, 3, 4);
									
									
								}
								else
								{
									strcat(recipientGenericaV, "%y");
									strcat(recipientGenericaV, recipientGenerica);
									
										showMessage(-1, 0, MSG_ERRORSDK, "               GENERICO", 1, 2);
										showMessage(-1, 0, recipientGenericaV, MSG_WAIT, 3, 4);
										
									
									TRACE(DEBUG_CRITICAL, "recipientGenerica  encontrado: %s. Procesando el mensaje %s.\n", recipientGenerica, message);
									
								}
								
								 
								error =  16;
								return error;
							}
							else if(strstr(tcpOrd,serialOrd3)!=NULL)
							{
								TRACE(DEBUG_CRITICAL, "Orden correcta %s\n", tcpOrd);
								char recipientID[7];	///< ID del terminal destino de la trama recibida (se comprobara si este terminal es el destinatario de esa trama)
								char *message = tcpOrd;	///< Puntero al mensaje (para poder operar y extraer los campos)
								///Se intenta extraer el ID del destinatario de la trama
								TRACE(DEBUG_CRITICAL, "mensaje %s\n", message);
								if(extractRecipientMAC(&message, recipientID)!=MESSAGE_OK)
								{
									///No se ha podido extraer (el formato del mensaje es erroneo)
									TRACE(DEBUG_CRITICAL, "Error al intentar extraer el destinatario de la trama UDP.\n");
									if(intentosCfm==2)
										 error =  3;
									return error;
								}
								else
								{
									strcpy(idMac, recipientID);
									TRACE(DEBUG_CRITICAL, "ID del destinatario encontrado: %s. Procesando el mensaje %s.\n", recipientID, message);
									error =  0;
									return error;
								}
							
																						
							}
							
							else
							{
								TRACE(DEBUG_CRITICAL, "ERROR ACCESO\n");
								error=4;
							}
						httpResponse = strtok_rr(NULL, '\r\n', &tmpBuff);		
						}
						
							
					}
						
						
				}
			}
			}

}
else
{
	error = 9;
}
return error;
}
#endif

//5.99X plat 680
/** @brief Lanza el hilo de control UDP para escucha prioridad alta
    @details 

    @see
*/
void listenerControlB(void *arg)
{
  int sockfdB;
  struct sockaddr_in my_addrB;
  struct sockaddr_in remote_addrB;
  socklen_t addr_lenB;
  int bytes_recvB;
  char buf[MAXBUFRECV];



  TRACE(DEBUG_CRITICAL, "Inicializando listenerControlBBBBBBBBBBBBBBBBBBBBBBBBB11111\n");

  if( (sockfdB = socket(AF_INET, SOCK_DGRAM, 0)) == -1){
    perror("socket");
  }
  
  TRACE(DEBUG_CRITICAL, "Inicializando listenerControlBBBBBBBBBBBBBBBBBBBBBBBBB(), sockfd = %d\n", sockfdB);

  my_addrB.sin_family = AF_INET;
  my_addrB.sin_port = htons(CONTROLPORTB);
  my_addrB.sin_addr.s_addr = htonl(INADDR_ANY);
  memset(my_addrB.sin_zero, '\0', sizeof my_addrB.sin_zero);
  
  TRACE(DEBUG_CRITICAL, "Inicializando socket de recepción de comandos remotosBBBBBBBB.\n");

  if( bind(sockfdB, (struct sockaddr *) &my_addrB, sizeof my_addrB) == -1 ){
    perror("bind");
  }
  
  TRACE(DEBUG_CRITICAL, "Socket de recepción de comandos remotos inicializadoBBBBBB.\n");

  while(1){
    TRACE(DEBUG_CRITICAL, "Esperando llegada de paquetesBBBBB.\n");
    
    addr_lenB = sizeof(remote_addrB);


    if( (bytes_recvB = recvfrom(sockfdB, buf, MAXBUFRECV - 1, 0, (struct sockaddr *) &remote_addrB, &addr_lenB)) == -1)
    {
    	TRACE(DEBUG_CRITICAL, "Error en recv_from.\n");
        perror("recvfrom");
    }
    else
	{
	char recipientID[7];	///< ID del terminal destino de la trama recibida (se comprobara si este terminal es el destinatario de esa trama)
	char *message = buf;	///< Puntero al mensaje (para poder operar y extraer los campos)
	tCommand command;	///< Para almacenar el comando extraido del mensaje
	char param[16] = "";	///< Para apuntar al parametro del comando extraido del mensaje.
				/// ****ATENCIÓN**** La longitud maxima puede ser insuficiente si se especifican nuevos tipos de parametro.
	char paramVol[4] = "";//MB Enero 2011
	
	//tRemoteAddressOK validServer;
	
	TRACE(DEBUG_CRITICAL, "Recibido paquete desde %s con longitud de %d bytes\n", inet_ntoa(remote_addrB.sin_addr), bytes_recvB);
	buf[bytes_recvB] = '\0';
	TRACE(DEBUG_CRITICAL, "El contenido del paquete es %s\n", buf);

	///El mensaje procede de un servidor conocido. Se comienza su procesado
	TRACE(DEBUG_CRITICAL, "La trama proviene de un servidor conocido. Procesando el mensaje.\n");
	
	///Se intenta extraer el ID del destinatario de la trama
	if(extractRecipient(&message, recipientID)!=MESSAGE_OK)
	{
		///No se ha podido extraer (el formato del mensaje es erroneo)
		TRACE(DEBUG_CRITICAL, "Error al intentar extraer el destinatario de la trama UDP.\n");
		continue;
	}
	
	///El mensaje procede de un servidor conocido. Se comienza su procesado
	TRACE(DEBUG_CRITICAL, "ID del destinatario encontrado: %s. Procesando el mensaje %s.\n", recipientID, message);
	
	///Se comprueba si este terminal es el destinatario de la trama recibida
	//5.99X plat 417
	if(strcmp("S",config[79])==0)
	{
		if(!verifyRecipient(recipientID))
		{
			TRACE(DEBUG_CRITICAL, "Este terminal no se corresponde con el destinatario de la trama (%s). Trama ignorada.\n", recipientID);
			//MB Abril 2010
			if(debugOn)
			{
			snprintf(msgDebug, 48, "El terminal no es el destinatario(%s)", recipientID);
			msgDebug[strlen(msgDebug)-1] = '\0';
			sendDebug(NULL, config[4],msgDebug);
			}
			continue;
		}
	}
	
	///Una vez se ha verificado que la trama va destinada a esta caja, se extrae el comando.
	//if(processMessage(message, &command, param)!=MESSAGE_OK)
	if(processMessage(message, &command, param, paramVol, 1)!=MESSAGE_OK)//MB Enero 2011
	{
		TRACE(DEBUG_CRITICAL, "Error procesando el mensaje. Comando \"%s\" ignorado.\n", message);
		continue;
	}
	
	///Se tiene el mensaje procesado, separando comando y parametro
	TRACE(DEBUG_CRITICAL, "Mensaje procesado. Encontrados comando: %s y parametro: %s. Procesando comando remoto.\n", stringCommandsB[command], param);
	//MB Abril 2010
	if(debugOn)
	{
	snprintf(msgDebug, 48, "Comando:%s parametro:%s", stringCommandsB[command], param);
	msgDebug[strlen(msgDebug)-1] = '\0';
	sendDebug(NULL, config[4],msgDebug);
	}
	///Se procesa el comando recibido
	//if(processCommand(command,param)!=COMMAND_OK)
	if(processCommandB(command,param, paramVol)!=COMMAND_OK)//MB Enero 2011
	{
		TRACE(DEBUG_CRITICAL, "Error procesando el comando %s. Operaciones no completadas.\n", stringCommandsB[(int)command]);
		continue;
	}	
    }
	usleep(100);//6.00B
  }
  
}//fin funcion listenerControl

//5.99X plat 680
/** @brief Procesa comandos B
    @details 

    @see
*/
tProcessCommandResult processCommandB(tCommand command, char *param, char *paramVol)
{
	int	returnCode;///Para el valor devuelto por el comando system
	int telnetA = 1;
	switch(command)
	{
				
		case MMDReset:/// Reinicio de la caja
			//sendReset(NULL, config[4]);
			sendAliveR(config[4]);
			sync();
			returnCode=system("reboot");
				if((returnCode==127)||(returnCode==-1))/// Posibles codigos de error que puede devolver la funcion system()
				{
					TRACE(DEBUG_CRITICAL,"Error al rebotar la caja.\n");
					
					if(debugOn)
					{
					strcpy(msgDebug,"Reboot Error al rebotar la caja");
					sendDebug(NULL, config[4],msgDebug);
					}
					return COMMAND_ERROR;
				}
			break;
		case TELNET ://5.99X plat 699
			telnetA = seekProcessName("telnetd");
			if(telnetA)
			{
				returnCode = system("telnetd /bin/login");
				sleep(2);
				if((returnCode==127)||(returnCode==-1))/// Posibles codigos de error que puede devolver la funcion system()
				{
						TRACE(DEBUG_CRITICAL,"Error al iniciar telnet en la caja.\n");
						return COMMAND_ERROR;
				}
				telnetA = 0;
				sendEntidad(config[4], "TELNET", "ACCESO" , "ACTIVADO",  1);
			}
			else
			{
				sendEntidad(config[4], "TELNET", "ACCESO" , " YA ESTA ACTIVADO",  1);
			}
			break;
		default:/// Aunque no puede llegar ningun otro comando (en principio) se mete esto por si acaso, y para evitar warnings
		  TRACE(DEBUG_CRITICAL,"ERROR: comando no reconocido.\n");
		  
		  if(debugOn)
		  {
		  strcpy(msgDebug,"comando udp no reconocido");
		  sendDebug(NULL, config[4],msgDebug);
		  }
		  return COMMAND_ERROR;
		  break;
	}//fin switch(command)
	
	return COMMAND_OK;
}//fin funcion processCommand2

//6.00 TAREA25 PLAT 293
int changeDateTime(char *datetime){
#ifdef YUXING
	int dia, mes, anyo, hora, minuto;
	TimeStruct TSHora;
    time_t tmpTime;
    struct tm actTime;
    
	if(sscanf(datetime, "%d/%d/%d     %d:%d", &dia, &mes, &anyo, &hora, &minuto)!=5){
        TRACE(DEBUG_ERROR, "FORMATO DE HORA ERRONEO\n");
        return -1;
    }
	TRACE(DEBUG_CRITICAL, "%d/%d/%d     %d:%d\n", dia, mes, anyo, hora, minuto);
	actTime.tm_year = anyo - 1900;
	actTime.tm_mon = mes - 1;
	actTime.tm_mday = dia;
	actTime.tm_hour = hora;
	actTime.tm_min = minuto;
	
    
	tmpTime = mktime(&actTime);
	localtime_r(&tmpTime, &actTime);
	
	TRACE(DEBUG_CRITICAL, "Hora introducida %s\n", asctime(&actTime));
    
	TSHora.year = actTime.tm_year-100;
	TSHora.month = actTime.tm_mon + 1;
	TSHora.day = actTime.tm_mday;
    
	TSHora.hour = hora;
	TSHora.minute = minuto;
	TSHora.second = 0;
    
	TSHora.dayofweek = actTime.tm_wday + 1;
	TRACE(DEBUG_CRITICAL, "%d/%d/%d     %d:%d\n", TSHora.day, TSHora.month, TSHora.year, TSHora.hour, TSHora.minute);
	if(YX_API_Timer_Set_Time(&TSHora) != TIMER_RETURN_SUCCESS){
        TRACE(DEBUG_ERROR, "FALLO AL PONER LA HORA EN EL RELOJ DEL SISTEMA\n");
        return -1;
    }
	struct timeval tv;
	time_t t_of_day;
    
    actTime.tm_isdst=0;
    t_of_day=mktime(&actTime);
    tv.tv_sec = t_of_day;
    tv.tv_usec = 0;
    
    if(settimeofday (&tv, (struct timezone *) 0) < 0)
    {
        printf("Set system datatime error!\n");
    }
    
    dateChanged();
#endif
    
    return 0;
}

//6.00 Plat 658

/** @brief Obtiene el el fichero .tar de back
    @details Si no puede abrir el fichero, devuelve -1

    @see
*/

void getCnf(void)
{
	int error = 1;
	char confBack[128];
	snprintf(confBack, 128, "%s", BKLOG);
	TRACE(DEBUG_CRITICAL,"!!!!!!!!!!CFGFILE es %s\n",BKLOG);
	if (checkFile(confBack)==1)
	{
		pthread_mutex_lock(&iniFileAccessLock);
		snprintf(tmpStrB, 128, "%s.ini", config[4]);
		TRACE(DEBUG_CRITICAL,"tmpStrB es %s\n",tmpStrB);
		pthread_mutex_unlock(&iniFileAccessLock);

		if (ftpConnect(NULL)) {
			pthread_mutex_lock(&endConnWorkLock);
			endConnWork = 1;
			pthread_mutex_unlock(&endConnWorkLock);
			TRACE(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			writeLogHilo(DEBUG_CRITICAL,"(FtpThread) Fin del hilo ftpConnect error\n");
			pthread_exit(0);
		}
		pthread_mutex_lock(&iniFileAccessLock);
		strncpy(tmpStrA, config[49], 128);//MB Septiembre 2011 token
		pthread_mutex_unlock(&iniFileAccessLock);
		CaesarDecrypt(tmpStrA, 1);
		fixPath(config[configRR[configIndex]+12], tmpPath);//MB Mayo 2011 la ruta estaba fija
		pthread_mutex_lock(&iniFileAccessLock);
		if (FtpLogin(config[48], tmpStrA, netBuf))//MB Septiembre 2011 token
		{
			
			if (FtpChdir(tmpPath, netBuf))
			{

				TRACE(DEBUG_CRITICAL,"!!!!!!!!!!configBack es %s\n",confBack);
				if ((FtpPut(confBack, tmpStrB, FTPLIB_TEXT, netBuf))==1)
				{
					if (error == 1) error = 0;
					TRACE(DEBUG_CRITICAL,"PUT BACK %s\n",confBack);
				}
				pthread_mutex_unlock(&iniFileAccessLock); 
			}
		}
		else pthread_mutex_unlock(&iniFileAccessLock);

		ftpDisconnect();
		usleep(FTPKEEPALIVE);
	}

	if (!error)
	{
		TRACE(DEBUG_CRITICAL,"Se va a enviar la trama UDP de GetBack");
		sendGetINI(NULL, config[4]);	 
		writeLogConexion("GETBACK procesado", 1);
	}

	else
	{
		writeLogConexion("GETBACK no procesado", 1);
		//MB Abril 2010
		if(debugOn)
		{
			strcpy(msgDebug,"GETBACK no procesado");
			sendDebug(NULL, config[4],msgDebug);
		}
	}
}

//6.00 Plat 658

/** @brief Llamada a core para obtener id y ftp
@details devuelve errores especificados

@see
*/
void listenerControlHttpId(void)
{
	TRACE(DEBUG_CRITICAL, "Dentro de listenerControl Http ID\n");
	struct sockaddr_in skt; //estructura del cliente
	int sockfd, bytes; //socket, estado
	char buf[1024], urlGet[1024], tcpOrd[1024];
	struct hostent *host;
	char serialOrd[14], tmpUrl[50], serialOrd2[14], serialOrd3[16];
	char *tmpBuff, *httpResponse;
	int error = 0, tmp;
	char *MAC;
	char id[7];
	char ftpId[16];

	tmp = atoi(config[4]);
	TRACE(DEBUG_CRITICAL, "ID es %d\n", tmp);
	//char recipientID2[7];	///< ID del terminal destino de la trama recibida (se comprobara si este terminal es el destinatario de esa trama)
	//char recipientFTP2[16];
//	char *message2 = "{\"ID\":\"903054\",\"IPserver\" : \"10.0.5.70\"}";
	//extractRecipientCore(&message2, recipientID2, recipientFTP2);
	if (tmp == 0)
	{
		MAC = getMAC("eth0");
		if (MAC != NULL)
		{
			CaesarCrypt(MAC, 0);

			strcpy(tmpUrl, "jcore.onthespot.com");
			//strcpy(tmpUrl, "95.122.169.66");// prueba

			if (strlen(tmpUrl) > 0)
			{
				host = gethostbyname(tmpUrl);
				if (host == NULL) { TRACE(DEBUG_CRITICAL, "Ha fallado el gethostbyname\n"); }
				TRACE(DEBUG_CRITICAL, "gethostbyname realizado\n");
				TRACE(DEBUG_CRITICAL, "Dentro de listenerControl3 Http\n");
				if (host)
				{
					TRACE(DEBUG_CRITICAL, "h_name %s\n", host->h_name);
					memset(&skt, 0, sizeof(skt));
					skt.sin_family = AF_INET; //familia de direcciones
					skt.sin_port = htons(80); //puerto PRODUCCION
					//skt.sin_port = htons(50289);

					memcpy(&skt.sin_addr.s_addr, host->h_addr_list[0], host->h_length);

					//
					TRACE(DEBUG_CRITICAL, "Dentro de listenerControl if Http id\n");
					if ((sockfd = socket(AF_INET, SOCK_STREAM, 0)) == -1) //error al cerar socket
					{
						fprintf(stderr, "[ERROR] No es posible crear el socket :: %s.\n\r", strerror(errno)); //error marcar
						error = 1;
					}
					else
					{
						//conectando al servidor
						printf("-- %s --", inet_ntoa(skt.sin_addr));
						TRACE(DEBUG_CRITICAL, "Conectandooooooo Http id\n");
						if (connect(sockfd, (struct sockaddr *)&skt, sizeof(skt)) == -1)
						{
							fprintf(stderr, "[ERROR] No es posible conectar al servidor :: %s.\n\r", strerror(errno)); //error marcar
							close(sockfd);
							if (strstr(strerror(errno), "Connection refused") != NULL)
							{
								//Puerto
								TRACE(DEBUG_CRITICAL, "Puerto\n");
								printf("\nERROR PUERTO");
								error = 1;

							}
							else if (strstr(strerror(errno), "No route to host") != NULL)
							{
								//Red
								TRACE(DEBUG_CRITICAL, "Cable red\n");
								printf("\nERROR CABLE");
								error = 1;

							}
							else if (strstr(strerror(errno), "Connection timed out") != NULL)
							{
								//Timeout
								TRACE(DEBUG_CRITICAL, "TIMEOUT\n");
								printf("\nERROR TIMEOUT");
								error = 1;

							}
							else
							{
								error = 1;
							}
						}
						else
						{
							printf("\nCONNECT[%s]\t[OK]", inet_ntoa(skt.sin_addr));
							TRACE(DEBUG_CRITICAL, "Dentro de listenerControl conect Http id\n");
							memset(buf, '\0', 1024); //inicializacion del buffer
							memset(urlGet, '\0', 1024); //inicializacion del buffer

							strcat(urlGet, "/");
							strcat(urlGet, "Service1.svc/recoverhmip/");
							TRACE(DEBUG_CRITICAL, "urlGet1 es %s\n", urlGet);
							strcat(urlGet, MAC);
							strcat(urlGet, "/");
							strcat(urlGet, "han");
							TRACE(DEBUG_CRITICAL, "urlGet3 es %s\n", urlGet);
							strcat(buf, "GET ");
							strcat(buf, urlGet);
							strcat(buf, " HTTP/1.0\r\nHost: ");
							strcat(buf, tmpUrl);
							strcat(buf, "\r\nUser-Agent:USERAGENT\r\n\r\n");

							TRACE(DEBUG_CRITICAL, "BUF es %s\n", buf);

							if (send(sockfd, buf, strlen(buf), 0) == -1) //enviando saludo al servidor
							{
								printf("[IP: %s] No pudo completar sincronizacion inicial (hola error).\n\r", inet_ntoa(skt.sin_addr));

								close(sockfd);
							}
							else
							{
								printf("\nEnviando GET\t[OK]");
								TRACE(DEBUG_CRITICAL, "Dentro de listenerControl get Http id\n");
								bytes = recv(sockfd, buf, 1024, 0); //recepcionando saludo del servidor
								TRACE(DEBUG_CRITICAL, "BYTES recibidossssssssssss%i", bytes);

								if (bytes == -1) //error del socket
								{
									printf("[IP: %s] Error en el socket.\n\r", inet_ntoa(skt.sin_addr));
									TRACE(DEBUG_CRITICAL, "[IP: %s] Error en el socket.\n\r", inet_ntoa(skt.sin_addr));
									error = 1;
									close(sockfd);
								}
								else if (bytes == 0) //cierre de conexion por el cliente
								{
									printf("[IP: %s] Cliente cerro la conexion.\n\r", inet_ntoa(skt.sin_addr));
									TRACE(DEBUG_CRITICAL, "[IP: %s] Cliente cerro la conexion.\n\r", inet_ntoa(skt.sin_addr));
									error = 1;
									close(sockfd);
								}
								else
								{
									close(sockfd);
									TRACE(DEBUG_CRITICAL, "\n---- RESULTADO \n");
									TRACE(DEBUG_CRITICAL, "El contenido del paquete http es %s\n", buf);
									strcpy(serialOrd, "\"ID\":\"E-JC0009\"");
									strcpy(serialOrd2, "\"IPserver\":\"E-JC0009\"");
									strcpy(serialOrd3, "\"ID\":");
									httpResponse = strtok_rr(buf, '\r\n', &tmpBuff);
									memset(tcpOrd, '\0', 1024); //inicializacion del buffer
									strcpy(tcpOrd, httpResponse);


									while (httpResponse != NULL)
									{
										strcpy(tcpOrd, httpResponse);
										TRACE(DEBUG_CRITICAL, "Orden siguiente es %s\n", tcpOrd);
										if (strstr(tcpOrd, serialOrd) != NULL)
										{
											TRACE(DEBUG_CRITICAL, "ERROR GENERACION ID\n");
											printf("\nERROR GENERACION ID");
											error = 1;
										}
										else if (strstr(tcpOrd, serialOrd2) != NULL)
										{
											TRACE(DEBUG_CRITICAL, "ERROR GENERACION IP\n");
											printf("\nERROR GENERACION IP");
											error = 1;
										}
										else if (strstr(tcpOrd, serialOrd3) != NULL)
										{
											TRACE(DEBUG_CRITICAL, "Orden correcta %s\n", tcpOrd);
											char recipientID[7];	///< ID del terminal destino de la trama recibida (se comprobara si este terminal es el destinatario de esa trama)
											char recipientFTP[16];
											char *message = tcpOrd;	///< Puntero al mensaje (para poder operar y extraer los campos)
																	///Se intenta extraer el ID del destinatario de la trama
											/*char *message = "{\"ID\":\"903054\",\"IPserver\" : \"10.0.5.70\"}";*/
											TRACE(DEBUG_CRITICAL, "mensaje %s\n", message);
											if (extractRecipientCore(&message, recipientID, recipientFTP) != MESSAGE_OK)
											{
												///No se ha podido extraer (el formato del mensaje es erroneo)
												TRACE(DEBUG_CRITICAL, "Error al intentar extraer el destinatario de la trama UDP.\n");
												error = 1;
											}
											else
											{
												strcpy(id, recipientID);
												strcpy(ftpId, recipientFTP);
												TRACE(DEBUG_CRITICAL, "ID del destinatario encontrado: %s. FTP del destinatario encontrado: %s. Procesando el mensaje %s.\n", recipientID, recipientFTP, message);
												changeConfigId(id, ftpId);
												error = 0;
											}


										}

										else
										{
											TRACE(DEBUG_CRITICAL, "ERROR ACCESO\n");
											error = 1;
										}
										httpResponse = strtok_rr(NULL, '\r\n', &tmpBuff);
									}


								}


							}
						}
					}

				}
				else
				{
					TRACE(DEBUG_CRITICAL, "ERROR HOST\n");
					printf("\nERROR HOST");
					error = 1;
				}
			}

			else
			{
				TRACE(DEBUG_CRITICAL, "URLUDP VACIA\n");
				printf("\n URLUDP VACIA");
				writeLogHilo(DEBUG_CRITICAL, "URLUDP VACIA\n");

			}
			if (error == 1)
			{
				TRACE(DEBUG_CRITICAL, "NO HEMOS OBTENIDO ID MIRAMOS ARCHIVO\n");
				printf("\n NO HEMOS OBTENIDO ID MIRAMOS ARCHIVO");
				changeConfigIdFile();
			}
		}
		else
		{
			TRACE(DEBUG_CRITICAL, "SIN MAC\n");
			printf("\n NO PUEDO OBTENER MI MAC");
		}
	}

}//fin funcion listenerControlHttpID

 //6.00 Plat 658

 /** @brief Extrae id y ftp del mensaje recibido de core
 @details ID (id HMPI), FTP (IP servidor ftp)

 @see
 */

tProcessMessageResult extractRecipientCore(char **message, char *ID, char *FTP)
{
	char *readPointer;///< La necesito para recorrer el mensaje
	char  *ptr;
	char tmpBuff[128], tmpBuff2[128], tmpStrBuff[128], tmpStrBuff2[128];
	int i;
	ptr = strstr(*message, "\"ID\":");
	if ((ptr != NULL))
	{
		TRACE(DEBUG_CRITICAL, "BUSCAMOSSSSSSS\n");
		ptr += 5;
		for (i = 0; i < 6; i++)
		{
			tmpBuff[i] = *(++ptr);
			if (tmpBuff2[i] == '\"')
				break;
		}
		tmpBuff[i] = '\0';
		strcpy(tmpStrBuff, tmpBuff);
		tmpStrBuff[i] = '\0';
		TRACE(DEBUG_CRITICAL, "ID de destinatario %s \n", tmpStrBuff);

	}

	ptr = strstr(*message, "\"IPserver\":");
	if ((ptr != NULL))
	{
		TRACE(DEBUG_CRITICAL, "BUSCAMOSSSSSSS2\n");
		
		ptr += 11;
		for (i = 0; i < 16; i++)
		{
			tmpBuff2[i] = *(++ptr);
			if (tmpBuff2[i] == '\"')
				break;
		}
		tmpBuff2[i] = '\0';
		strcpy(tmpStrBuff2, tmpBuff2);
		tmpStrBuff2[i] = '\0';
		TRACE(DEBUG_CRITICAL, "FTP de destinatario %s \n", tmpStrBuff2);

	}
	
	strcpy(ID, tmpStrBuff);
	strcpy(FTP, tmpStrBuff2);

	///El destinatario se puede encontrar, se continúa procesando
	TRACE(DEBUG_CRITICAL, "Destinatario del mensaje encontrado:%s\n", ID);

	///El destinatario se puede encontrar, se continúa procesando
	TRACE(DEBUG_CRITICAL, "FTP del mensaje encontrado:%s\n", FTP);

	if (strlen(ID) != 6)/// El formato del ID del destinatario ha de tener 6 dígitos, en otro caso es incorrecto.
	{
		TRACE(DEBUG_CRITICAL, "ID de destinatario %s con formato incorrecto.\n", ID);
		return WRONG_FORMAT;
	}
	

	///El ID tiene seis dígitos, su formato es correcto. Se continúa procesando.
	TRACE(DEBUG_CRITICAL, "Formato de mensaje correcto.\n");

	/// En caso de no haber encontrado ningun error se devuelve un codigo de que se ha extraido correctamente
	return MESSAGE_OK;/// el ID del destinatario
}//fin funcion extractRecipientCore

 //6.00 Plat 658

 /** @brief guarda id en memoria y archivo
 @details id(id HMPI), ftp(IP servidor ftp)

 @see
 */
void changeConfigId(char *id, char *ftp)
{
	FILE *idFile;
	FILE *cfgFile;
	int i = 0;
	TRACE(DEBUG_CRITICAL, "Cambiando ID y FTP\n");
	free(config[4]);
	config[4] = (char*)malloc(sizeof(char)*(strlen(id) + 1));
	strncpy(config[4], id, strlen(id));
	config[4][strlen(id)] = '\0';
	TRACE(DEBUG_CRITICAL, "Cambiando ID y FTP2\n");
	if ((idFile = fopen(IDFILE, "w+")) != NULL)
	{
		fprintf(idFile, "%s\n", id);
		fflush(idFile);
		fsync(fileno(idFile));
		fclose(idFile);
	}
	TRACE(DEBUG_CRITICAL, "Cambiando ID y FTP3\n");
	free(config[0]);
	config[0] = (char*)malloc(sizeof(char)*(strlen(ftp) + 1));
	strncpy(config[0], ftp, strlen(ftp));
	config[0][strlen(ftp)] = '\0';
	TRACE(DEBUG_CRITICAL, "Cambiando ID y FTP4\n");

	/*free(configRR[0]);
	TRACE(DEBUG_CRITICAL, "Cambiando ID y FTP41\n");
	config[configRR[0]] = (char*)malloc(sizeof(char)*(strlen(ftp) + 1));
	TRACE(DEBUG_CRITICAL, "Cambiando ID y FTP42\n");
	strncpy(config[configRR[0]], ftp, strlen(ftp));
	TRACE(DEBUG_CRITICAL, "Cambiando ID y FTP43\n");
	config[configRR[0]][strlen(ftp)] = '\0';*/

	TRACE(DEBUG_CRITICAL, "Cambiando IP y FTP5\n");
	if (esIPCorrecta(ftp))
	{
		if ((cfgFile = fopen(SERVERS_FILE, "w+")) != NULL) {
			fprintf(cfgFile, "FTP=%s\n", ftp);
			fprintf(cfgFile, "UDP=%s\n", ftp);
			fflush(cfgFile);
			fsync(fileno(cfgFile));
			fclose(cfgFile);
		}
		TRACE(DEBUG_CRITICAL, "Cambiando IP y FTP51\n");
	}
	TRACE(DEBUG_CRITICAL, "Cambiando ID y FTP6\n");
}

//6.00 Plat 658

/** @brief lee id de archivo y lo pone en memoria
@details
@see
*/
void changeConfigIdFile(void)
{
	FILE *idFile;
	char id[7];
	int tmp;
	if ((idFile = fopen(IDFILE, "r")) != NULL)
	{
		fscanf(idFile, "%s", id);
		fclose(idFile);
		TRACE(DEBUG_CRITICAL, "id en archivo es %s\n", id);
		tmp = atoi(id);
		if (tmp != 0)
		{
			free(config[4]);
			config[4] = (char*)malloc(sizeof(char)*(strlen(id) + 1));
			strncpy(config[4], id, strlen(id));
			config[4][strlen(id)] = '\0';
		}
	}

}
