/*********************************************************************
 * @file udp.c
 * @brief Gestiona el envio de tramas UDP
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

#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <netdb.h>
#include <time.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

#include "udp.h"
#include "libLCD/liblcd.h"
#include "ppp.h"
#include "HiloIP.h"
#include "tratamientos.h"
#include "ethernet.h"
#include "logs.h"

/*Declaraciones globales*/
//char CLASENOTIF;

/*Variables globales pertenecientes a otros modulos*/

extern pthread_mutex_t connectedBoxLock, iniFileAccessLock, checkConnectionLock;

extern volatile int connectedBox, checkConnection, connectionProcess, dirEstatico, connectedBox3G, connectedWifi;

extern int registrando;

extern struct hostent *host;

extern char *config[TOKENS];

extern char *version;

/** @brief Envia una trama udp con un mensaje de texto a un servidor
    @param server Direccion del servidor
    @param data Mensaje de texto a enviar
    @returns Cero en caso de exito
    @details

    @see
*/

int sendUDPData(char *server, char* data)
{
	int sd, error = 0;
	//char tmpNotif[4];
	//strcpy(tmpNotif, config[49]);
	//if(strstr(tmpNotif, "UDP"))//MB Abril 2010.
	//{
	struct sockaddr_in localAddr, remoteAddr;
	//struct hostent *host;
	
	TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData\n");
	TRACE(DEBUG_CRITICAL, "Trama a enviar %s\n", data);
	if (!registrando) {
		if ((!connectionProcess) && (connectedBox == 2)) return 0; //MB Marzo 2010 si es RTB y no esta conectado no envia las tramas.
		if (atoi(config[50]) < 1) return 0;	// No se envía la trama si el nivel de LOG es menor que 1.//MB Septiembre 2011 token
		//if ((atoi(config[32]) == 3) && (!connectionProcess)) return 0; //Si nivel=3 solo se envían durante la conexión.
	}
	
	TRACE(DEBUG_CRITICAL, "Registr: %i, nivel: %i, con: %i\n", registrando, atoi(config[50]), connectionProcess);//MB Septiembre 2011 token
	
	pthread_mutex_lock(&connectedBoxLock);
	if (connectedBox == 0)		// Si la caja es no conectada no es necesario enviar trama UDP
	{
		pthread_mutex_unlock(&connectedBoxLock);
		return 0;
	}
	
	if (connectedBox == 2) {		// Si la caja es conectada por RTB solo se envia la trama si:
		if (!estaPPPConectado()){	// La caja esta conectada en este momento. cec (30-12-04)
			pthread_mutex_unlock(&connectedBoxLock);
			return 0;
		}
	}
	pthread_mutex_unlock(&connectedBoxLock);

	TRACE(DEBUG_CRITICAL, "Buscando host: %s\n", config[0]);

	if (server==NULL) host = gethostbyname(config[0]);
	else host = gethostbyname(server);
	TRACE(DEBUG_CRITICAL,"Antes del gethostbyname\n");
	//if (server!=NULL) {
	//	host = gethostbyname(server); // Busqueda de host cuando este es especificado (cec 13/12/04).
	//	if (host == NULL) {TRACE(DEBUG_CRITICAL, "Ha fallado el gethostbyname\n");}
	//	TRACE(DEBUG_CRITICAL, "gethostbyname realizado\n");
	//}
	//else TRACE(DEBUG_CRITICAL,"gethostbyname no realizado\n");
	
	if(host==NULL)
	{
		writeLog("sendUDPData() ERROR: Host UDP Destino Desconocido", 4, 1);
		TRACE(DEBUG_CRITICAL, "LMQLP\n");
		error = 1;
	}
	else
	{
		inet_ntoa(*(struct in_addr *)host->h_addr_list[0]);
		remoteAddr.sin_family = host->h_addrtype;
		memcpy((char *) &remoteAddr.sin_addr.s_addr, host->h_addr_list[0], host->h_length);
		remoteAddr.sin_port = htons(UDPPORT);

		sd = socket(AF_INET,SOCK_DGRAM,0);
		if(sd<0) 
		{
			writeLog("sendUDPData() ERROR: Error Creando Socket", 4, 1);
			error = 1;
		}
		else {
			localAddr.sin_family = AF_INET;
			localAddr.sin_addr.s_addr = htonl(INADDR_ANY);
			localAddr.sin_port = htons(0);

			if (bind(sd, (struct sockaddr *) &localAddr, sizeof(localAddr))<0)
			{
				writeLog("sendUDPData() ERROR: Error en Bind", 4, 1);
				error = 1;
			}
			else
			{
				if (sendto(sd, (void*) data, strlen(data), 0, (struct sockaddr *) &remoteAddr, sizeof(remoteAddr))<0)
				{
					writeLog("sendUDPData() ERROR: No es posible enviar el mensaje UDP", 4, 1);
					error = 1;
				}
				else TRACE(DEBUG_CRITICAL, "Trama UDP enviada\n");
			}
			close(sd);
		}
	}
	
	pthread_mutex_lock(&connectedBoxLock);
	if ((error) && (connectedBox != 2) && (checkConnection) && (!dirEstatico))	// Control de errores solo cuando la caja es conectada por ADSL.
	{
		connectedBox = 0;
		pthread_mutex_unlock(&connectedBoxLock);
		if (pthread_mutex_trylock(&checkConnectionLock)==0) {
			checkConnection = 0;
			pthread_mutex_unlock(&checkConnectionLock);
		}
		TRACE(DEBUG_CRITICAL,"No hay conexion");
	}
	else pthread_mutex_unlock(&connectedBoxLock);
	//}
	return error;
}	

/** @brief Envia una trama UDP de conexion al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendConexion(char *server, char *id, char *type)//6.00 PLAT 293 plat 520
{
	char msg[128];
	
	pthread_mutex_unlock(&iniFileAccessLock);

	if(!estaPPPConectado())	{ //Conexion ethernet
	  char *MAC;
	  if (connectedBox == 1)
	  {
		  if (connectedWifi == 1)
		  {
			  MAC = getMAC("rausb0");
			  if(MAC != NULL){
				//snprintf(msg, 64, "%s#%c#CONEXION#HMIP%sWIFI#%s", id, getControlCode(atol(id)), version, MAC);
				snprintf(msg, 128, "%s#%c#CONEXION#HMIP%sWIFI#%s#%s", id, getControlCode(atol(id)), version, type, MAC);
				free(MAC);
			  }
			  else
			  {
				//snprintf(msg, 64, "%s#%c#CONEXION#HMIP%sWIFI", id, getControlCode(atol(id)), version);
				snprintf(msg, 128, "%s#%c#CONEXION#HMIP%sWIFI#%s", id, getControlCode(atol(id)), version, type);
			  }
		  }
		 
		  else
		  {
			  MAC = getMAC("eth0");
			  if(MAC != NULL){
				//snprintf(msg, 64, "%s#%c#CONEXION#HMIP%sADSL#%s", id, getControlCode(atol(id)), version, MAC);
				snprintf(msg, 128, "%s#%c#CONEXION#HMIP%sADSL#%s#%s", id, getControlCode(atol(id)), version, type, MAC);
				free(MAC);
			  }
			  else{
				//snprintf(msg, 64, "%s#%c#CONEXION#HMIP%sADSL", id, getControlCode(atol(id)), version);
				  snprintf(msg, 128, "%s#%c#CONEXION#HMIP%sADSL#%s", id, getControlCode(atol(id)), version, type);
			  }
		  }
	  }
	  
	}
	else if (connectedBox == 2)
	{
		
		//snprintf(msg, 64, "%s#%c#CONEXION#HMIP%sRTB", id, getControlCode(atol(id)), version);
		snprintf(msg, 128, "%s#%c#CONEXION#HMIP%sRTB#%s", id, getControlCode(atol(id)), version, type);
		
	}
	else if (connectedBox == 4 || connectedBox3G == 1)//5.99B
	{
		//snprintf(msg, 64, "%s#%c#CONEXION#HMIP%s-3G", id, getControlCode(atol(id)), version);
		snprintf(msg, 64, "%s#%c#CONEXION#HMIP%s-3G#%s", id, getControlCode(atol(id)), version, type);
	}
	writeLogConexion(msg,0);
	 //5.99T
   if (atoi(config[78]) == 1)
   {
	  writeLogAudit(msg);//5.99T
   }
	return sendUDPData(server, msg);
}

/** @brief Envia una trama UDP de desconexion al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendDesconex(char *server, char *id)
{
	char msg[64];
	
	struct tm pdh; 
	time_t intps;
	
	pthread_mutex_unlock(&iniFileAccessLock);
	

	intps=time(NULL);
	localtime_r(&intps, &pdh);
 	
	snprintf(msg, 64, "%s#%c#DESCONEX#%02d/%02d/%d %02d:%02d:%02d", id, getControlCode(atol(id)),
		 pdh.tm_mday, pdh.tm_mon+1, pdh.tm_year+1900, pdh.tm_hour, pdh.tm_min, pdh.tm_sec);
	writeLogConexion(msg, 0);
	 //5.99T
    if (atoi(config[78]) == 1)
    {
	  writeLogAudit(msg);//5.99T
    }
	return sendUDPData(server, msg);
}

/** @brief Envia una trama UDP de registro al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/
//MB Noviembre 2011 para indocar modo de conexion FTP
int sendRegister(char *server, char *id, char *local, char cc, char *mode)
{
	char msg[64];
	
	snprintf(msg, 64, "%s#%c#REGISTER#%s#%c#%s", id, getControlCode(atol(id)), local, cc, mode);
	return sendUDPData(server, msg);
}

/** @brief Envia una trama UDP de regenproc al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendSoftware(char *id, char *key)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#REGENPROG#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}


/** @brief Envia una trama UDP de borrado al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendDelete(char *id, char *fileName, char *key)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#DELETE#%s#%s", id, getControlCode(atol(id)), fileName, key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

/** @brief Envia una trama UDP de start al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendStart(char *id, char *key)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#START#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

/** @brief Envia una trama UDP de stop al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendStop(char *id, char *key)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#STOP#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

/** @brief Envia una trama UDP de fichini al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendFichIni(char *server, char *id, char *key, int bandwidth)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#FICHINI#%s#%d", id, getControlCode(atol(id)), key, bandwidth);
	writeLogConexion(msg, 0);
	return sendUDPData(server, msg);
}

//6.00 plat 338
/** @brief Envia una trama UDP de fichini error al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendFichIniError(char *server, char *id, char *key)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#FICHINI##ERROR#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(server, msg);
}

/** @brief Envia una trama UDP de basemusical al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendBaseMusical(char *id, char *key, int bandwidth)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#BASEMUSICAL#%s#%d", id, getControlCode(atol(id)), key, bandwidth);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//5.99
/** @brief Envia una trama UDP de basemusicalnp al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendBaseMusicalNo(char *id, char *key, int bandwidth)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#BASEMUSICAL#ERROR#%s#%d", id, getControlCode(atol(id)), key, bandwidth);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

/** @brief Envia una trama UDP de publicidad al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendPublicidad(char *id, char *key, int bandwidth)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#PUBLICIDAD#%s#%d", id, getControlCode(atol(id)), key, bandwidth);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//6.00 plat 338
/** @brief Envia una trama UDP de publicidad error al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendPublicidadError(char *id, char *key)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#PUBLICIDAD#ERROR#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//MB Julio 2009.

/** @brief Envia una trama UDP de idioma al servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendIdioma(char *id, char *lang, char *key, int bandwidth)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#IDIOMA#%s#%s#%d", id, getControlCode(atol(id)), lang, key, bandwidth);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//6.00 plat 338
/** @brief Envia una trama UDP de error idioma al servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendIdiomaError(char *id, char *lang, char *key)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#IDIOMA##ERROR#%s#%s", id, getControlCode(atol(id)), key, lang);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}


//MB Agosto 2009.

/** @brief Envia una trama UDP de Horarios canal al servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendHorariosCanal(char *id, char *key, int bandwidth)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#HORARIOSCANAL#%s#%d", id, getControlCode(atol(id)), key, bandwidth);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//MB Agosto 2009.

/** @brief Envia una trama UDP de  error Horarios canal al servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendErrorHorariosCanal(char *id, char *key)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#HORARIOSCANAL#ERROR#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//MB Junio 2011
/** @brief Envia una trama UDP de GETINI de la orden al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendGetIniOrd(char *id, char *key)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#GETINI#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//6.00 plat 338
/** @brief Envia una trama UDP de GETINI error de la orden al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendGetIniOrdError(char *id, char *key)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#GETINI#ERROR#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}
//MB Octubre 2011
/** @brief Envia una trama UDP de GET de la orden al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/
int sendGet(char *id, char *fileName, char *key)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#GET#%s#%s", id, getControlCode(atol(id)), fileName, key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);

}
/** @brief Envia una trama UDP de download al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendDownload(char *id, char *fileName, int bandwidth)
{
	char msg[64];
	//MB Diciembre 2009 para borrar la ruta de la carpeta y dejar solo el nombre del fichero.
	char *file = strrchr(fileName,'/');
	if (file == NULL)
		file = fileName;
	else
		file++;
	pthread_mutex_unlock(&iniFileAccessLock);
	
	//snprintf(msg, 64, "%s#%c#DOWNLOAD#%s", id, getControlCode(atol(id)), fileName);
	snprintf(msg, 64, "%s#%c#DOWNLOAD#%s#%d", id, getControlCode(atol(id)), file, bandwidth);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}
//5.99O
/** @brief Envia una trama UDP de download cuñas al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendDownloadPub(char *id, char *fileName, int bandwidth)
{
	char msg[64];
	//MB Diciembre 2009 para borrar la ruta de la carpeta y dejar solo el nombre del fichero.
	char *file = strrchr(fileName,'/');
	if (file == NULL)
		file = fileName;
	else
		file++;
	pthread_mutex_unlock(&iniFileAccessLock);
	
	//snprintf(msg, 64, "%s#%c#DOWNLOAD#%s", id, getControlCode(atol(id)), fileName);
	snprintf(msg, 64, "%s#%c#DOWNLOAD#%s#%d#ID:-1", id, getControlCode(atol(id)), file, bandwidth);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

/** @brief Envia una trama UDP de faltanmp3 al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendFaltaMP3(char *id, char *fileName)
{
	char msg[64];
	//MB Diciembre 2009 para borrar la ruta de la carpeta y dejar solo el nombre del fichero.
	char *file = strrchr(fileName,'/');
	if (file == NULL)
		file = fileName;
	else
		file++;
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	//snprintf(msg, 64, "%s#%c#FALTAMP3#%s", id, getControlCode(atol(id)), fileName);
	snprintf(msg, 64, "%s#%c#FALTAMP3#%s", id, getControlCode(atol(id)), file);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

/** @brief Envia una trama UDP de faltanmp3 local al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendFaltaMP3Local(char *id, char *fileName)
{
	char msg[64];
	//MB Diciembre 2009 para borrar la ruta de la carpeta y dejar solo el nombre del fichero.
	char *file = strrchr(fileName,'/');
	if (file == NULL)
		file = fileName;
	else
		file++;
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	//snprintf(msg, 64, "%s#%c#FALTAMP3LOCAL#%s", id, getControlCode(atol(id)), fileName);
	snprintf(msg, 64, "%s#%c#FALTAMP3LOCAL#%s", id, getControlCode(atol(id)), file);
	return sendUDPData(config[0], msg);
}

/** @brief Envia una trama UDP de getlog al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendGetLog(char *id, char *key)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#GETLOG#%s", id, getControlCode(atol(id)), key);
	return sendUDPData(NULL, msg);
}

/** @brief Envia una trama UDP de la orden reboot al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendRebootOrd(char *id, char *key)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#REBOOT#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//MB Agosto 2009.

/** @brief Envia una trama UDP de archivo corrupto en publicidad
    @param id Identificador de la caja
	@param fileName nombre de archivo corrupto
    @returns Cero en caso de exito
    @details

    @see
*/

int sendCuniaCorrupta(char *id, char *fileName)
{
	char msg[128];
	

	struct tm pdh; 
	time_t intps;
	
	pthread_mutex_unlock(&iniFileAccessLock);
	snprintf(msg, 128, "%s#%c#CUÑACORRUPTA#%s#%02d/%02d/%d %02d:%02d:%02d", id, getControlCode(atol(id)), fileName, pdh.tm_mday, pdh.tm_mon+1, pdh.tm_year+1900, pdh.tm_hour, pdh.tm_min, pdh.tm_sec);
	writeLogConexion(msg, 0);
	return sendUDPData(config[0], msg);
}

//MB Enero 2010

/** @brief Envia una trama UDP de Reboot al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendReboot(char *server, char *id)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	if(!estaPPPConectado())	{ //Conexion ethernet
	  char *MAC;
	  
	  MAC = getMAC("eth0");
	  if(MAC != NULL){
	    snprintf(msg, 64, "%s#%c#REBOOT#HMIP%s#%s", id, getControlCode(atol(id)), version, MAC);
	    free(MAC);
	  }
	  else{
	    snprintf(msg, 64, "%s#%c#REBOOT#HMIP%s", id, getControlCode(atol(id)), version);
	  }
	}
	else
	  snprintf(msg, 64, "%s#%c#REBOOT#%sRTB", id, getControlCode(atol(id)), version);
	
	writeLogConexion(msg, 0);
	return sendUDPData(server, msg);
}

//MB Enero 2010

/** @brief Envia una trama UDP de Reset al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendReset(char *server, char *id)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	if(!estaPPPConectado())	{ //Conexion ethernet
	  char *MAC;
	  
	  MAC = getMAC("eth0");
	  if(MAC != NULL){
	    snprintf(msg, 64, "%s#%c#RESET#HMIP%s#%s", id, getControlCode(atol(id)), version, MAC);
	    free(MAC);
	  }
	  else{
	    snprintf(msg, 64, "%s#%c#RESET#HMIP%s", id, getControlCode(atol(id)), version);
	  }
	}
	else
	  snprintf(msg, 64, "%s#%c#RESET#%sRTB", id, getControlCode(atol(id)), version);
	
	writeLogConexion(msg, 0);
	return sendUDPData(server, msg);
}

//MB Enero 2010

/** @brief Envia una trama UDP de Purgado al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendIniPurgado(char *server, char *id)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#PURGADO#INI#", id, getControlCode(atol(id)));
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//MB Enero 2010

/** @brief Envia una trama UDP de Purgado al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendFinPurgado(char *server, char *id)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#PURGADO#FIN#", id, getControlCode(atol(id)));
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//MB Febrero 2010

/** @brief Envia una trama UDP de fin de borrado al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendFinDelOrd(char *server, char *id)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	if(!estaPPPConectado())	{ //Conexion ethernet
	  char *MAC;
	  
	  MAC = getMAC("eth0");
	  if(MAC != NULL){
	    snprintf(msg, 64, "%s#%c#DELETEORD#HMIP%s#%s", id, getControlCode(atol(id)), version, MAC);
	    free(MAC);
	  }
	  else{
	    snprintf(msg, 64, "%s#%c#DELETEORD#HMIP%s", id, getControlCode(atol(id)), version);
	  }
	}
	else
	  snprintf(msg, 64, "%s#%c#DELETEORD#%sRTB", id, getControlCode(atol(id)), version);
	
	writeLogConexion(msg, 0);
	return sendUDPData(server, msg);
}


//MB Febrero 2010

/** @brief Envia una trama UDP de upload ini
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendGetINI(char *server, char *id)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	if(!estaPPPConectado())	{ //Conexion ethernet
	  char *MAC;
	  
	  MAC = getMAC("eth0");
	  if(MAC != NULL){
	    snprintf(msg, 64, "%s#%c#GETINI#HMIP%s#%s", id, getControlCode(atol(id)), version, MAC);
	    free(MAC);
	  }
	  else{
	    snprintf(msg, 64, "%s#%c#GETINI#HMIP%s", id, getControlCode(atol(id)), version);
	  }
	}
	else
	  snprintf(msg, 64, "%s#%c#GETINI#%sRTB", id, getControlCode(atol(id)), version);
	
	writeLogConexion(msg, 0);
	return sendUDPData(server, msg);
}

//MB Febrero 2010

/** @brief Envia una trama UDP de fin de borrado al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendFinDelCan(char *server, char *id)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	if(!estaPPPConectado())	{ //Conexion ethernet
	  char *MAC;
	  
	  MAC = getMAC("eth0");
	  if(MAC != NULL){
	    snprintf(msg, 64, "%s#%c#DELETECAN#HMIP%s#%s", id, getControlCode(atol(id)), version, MAC);
	    free(MAC);
	  }
	  else{
	    snprintf(msg, 64, "%s#%c#DELETECAN#HMIP%s", id, getControlCode(atol(id)), version);
	  }
	}
	else
	  snprintf(msg, 64, "%s#%c#DELETECAN#%sRTB", id, getControlCode(atol(id)), version);
	
	writeLogConexion(msg, 0);
	return sendUDPData(server, msg);
}

//MB Abril 2010

/** @brief Envia una trama UDP DEBUG al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendDebug(char *server, char *id, char *data)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#DEBUG#%s", id, getControlCode(atol(id)), data);
	return sendUDPData(NULL, msg);
}

//5.99a

/** @brief Envia una trama UDP ENTIDAD al servidor id_terminal#letra#ENTIDAD=CANAL#PARAM=TOTAL#VALOR=num_total_de_mp3_fisicos
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendEntidad(char *id, char *entidad, char *valent, char *param, int valor)
{
	char msg[128];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 128, "%s#%c#ENT=%s#VALENT=%s#PARAM=%s#VAL=%d", id, getControlCode(atol(id)), entidad, valent, param, valor);
	writeLogConexion(msg, 0);

	return sendUDPData(NULL, msg);
}

/** @brief Envia una trama UDP de indicando el estado del disco
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendHddLimit(char *server, char *id)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	if(!estaPPPConectado())	{ //Conexion ethernet
	  char *MAC;
	  
	  MAC = getMAC("eth0");
	  if(MAC != NULL){
	    snprintf(msg, 64, "%s#%c#HDDLIMIT#HMIP%s#%s", id, getControlCode(atol(id)), version, MAC);
	    free(MAC);
	  }
	  else{
	    snprintf(msg, 64, "%s#%c#HDDLIMIT#HMIP%s", id, getControlCode(atol(id)), version);
	  }
	}
	else
	  snprintf(msg, 64, "%s#%c#HDDLIMIT#%sRTB", id, getControlCode(atol(id)), version);
	
	writeLogConexion(msg, 0);
	return sendUDPData(server, msg);
}

//MB Septiembre 2010

/** @brief Envia una trama UDP de indicando que el estado del disco es incorrecto
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendHddSize(char *server, char *id)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	if(!estaPPPConectado())	{ //Conexion ethernet
	  char *MAC;
	  
	  MAC = getMAC("eth0");
	  if(MAC != NULL){
	    snprintf(msg, 64, "%s#%c#HDD SIZE INCORRECTO#HMIP%s#%s", id, getControlCode(atol(id)), version, MAC);
	    free(MAC);
	  }
	  else{
	    snprintf(msg, 64, "%s#%c#HDD SIZE INCORRECTO#HMIP%s", id, getControlCode(atol(id)), version);
	  }
	}
	else
	  snprintf(msg, 64, "%s#%c#HDD SIZE INCORRECTO#%sRTB", id, getControlCode(atol(id)), version);
	
	writeLogConexion(msg, 0);
	return sendUDPData(server, msg);
}

//MB Octubre 2010.

/** @brief Envia una trama UDP de con la orden purgar mp3
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendPurgadoMp3(char *id, char *key)
{
	char msg[64];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#PURGARMP3#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}


//MB Octubre 2010

/** @brief Envia una trama UDP ID3V2
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendID3V2(char *id, char *fileName)
{
	char msg[64];
	char *file = strrchr(fileName,'/');
	if (file == NULL)
		file = fileName;
	else
		file++;
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#ID3V2#%s", id, getControlCode(atol(id)), file);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);

}

//MB Junio 2011
/** @brief Envia una trama UDP de Error al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendError(char *id, char *data, char *file)
{
	char msg[128];//5.99A
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 128, "%s#%c#ERROR#%s#%s", id, getControlCode(atol(id)), data, file);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

/** @brief Envia una trama UDP de regenproc al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendSoftwareError(char *id, char *key, char *fileName)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#ERRORMD5#%s#%s", id, getControlCode(atol(id)), fileName, key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//5.99
/** @brief Envia una trama UDP de ARRANQUE al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendArranque(char *id)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#ARRANQUE", id, getControlCode(atol(id)));
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//5.99A
/** @brief Envia una trama UDP de CAMBIOCANAL al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendCambioCanal(char *id, char *canal, char *tipo)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#CAMBIOCANAL#%s#%s", id, getControlCode(atol(id)), canal, tipo);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

/** @brief Envia una trama UDP de alive al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendAliveP(char *id, char *fileName)
{
	char msg[128];
	//MB Diciembre 2009 para borrar la ruta de la carpeta y dejar solo el nombre del fichero.
	char *file = strrchr(fileName,'/');
	if (file == NULL)
		file = fileName;
	else
		file++;
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	//snprintf(msg, 128, "%s#%c#ALIVE#P#%s", id, getControlCode(atol(id)), fileName);
	snprintf(msg, 128, "%s#%c#ALIVE#P#%s", id, getControlCode(atol(id)), file); 
	return sendUDPData(config[0], msg);
}

//5.99A
/** @brief Envia una trama UDP ADD: Emisión de fichero multimedia
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendAdd(char *id, char *fileName, int idFile)
{
	char msg[128];
	struct tm pdh; 
	time_t intps;
	
	char *file = strrchr(fileName,'/');
	if (file == NULL)
		file = fileName;
	else
		file++;
	
	pthread_mutex_unlock(&iniFileAccessLock);

	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	snprintf(msg, 128, "%s#%c#ADD#%s#ID:%d#%02d/%02d/%d %02d:%02d:%02d", id, getControlCode(atol(id)), file, idFile,  pdh.tm_mday, pdh.tm_mon+1, pdh.tm_year+1900, pdh.tm_hour, pdh.tm_min, pdh.tm_sec); 
	return sendUDPData(config[0], msg);
}

/** @brief Envia una trama UDP de alive al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendAliveB(char *id, char *fileID, char *fileName, char *channel)
{
	char msg[128];
	struct tm pdh; 
	time_t intps;

	//MB Diciembre 2009 para borrar la ruta de la carpeta y dejar solo el nombre del fichero.
	char *file = strrchr(fileName,'/');
	if (file == NULL)
		file = fileName;
	else
		file++;
		
	pthread_mutex_unlock(&iniFileAccessLock);
		
	
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	
	snprintf(msg, 128, "%s#%c#ALIVE#B#%s#%s#%s#%02d/%02d/%d %02d:%02d:%02d", id, getControlCode(atol(id)), fileID,
		 file, channel, pdh.tm_mday, pdh.tm_mon+1, pdh.tm_year+1900, pdh.tm_hour, pdh.tm_min, pdh.tm_sec);
	return sendUDPData(config[0], msg);
}

/** @brief Envia una trama UDP de alive al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendAliveC(char *id)
{
	char msg[128];
	
	struct tm pdh; 
	time_t intps;
		
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	
	snprintf(msg, 128, "%s#%c#ALIVE#C#%02d/%02d/%d %02d:%02d:%02d", id, getControlCode(atol(id)), pdh.tm_mday,
		 pdh.tm_mon+1, pdh.tm_year+1900, pdh.tm_hour, pdh.tm_min, pdh.tm_sec);
	 //5.99T
   if (atoi(config[78]) == 1)
   {
	  writeLogAudit(msg);//5.99T
   }

	return sendUDPData(config[0], msg);
}

/** @brief Envia una trama UDP de alive al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendAliveA(char *id)
{
	char msg[128];
	
	struct tm pdh; 
	time_t intps;
		
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	
	snprintf(msg, 128, "%s#%c#ALIVE#A#%02d/%02d/%d %02d:%02d:%02d", id, getControlCode(atol(id)), pdh.tm_mday,
		 pdh.tm_mon+1, pdh.tm_year+1900, pdh.tm_hour, pdh.tm_min, pdh.tm_sec);
	//5.99T
   if (atoi(config[78]) == 1)
   {
	  writeLogAudit(msg);//5.99T
   }
	return sendUDPData(config[0], msg);
}
//5.990
/** @brief Envia una trama UDP de alive arranque tras reboot programado al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendAliveSP(char *id)
{
	char msg[128];
	
	struct tm pdh; 
	time_t intps;
		
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	
	snprintf(msg, 128, "%s#%c#ALIVE#SP#%02d/%02d/%d %02d:%02d:%02d", id, getControlCode(atol(id)), pdh.tm_mday,
		 pdh.tm_mon+1, pdh.tm_year+1900, pdh.tm_hour, pdh.tm_min, pdh.tm_sec);
	return sendUDPData(config[0], msg);
}
//5.990
/** @brief Envia una trama UDP de alive arranque al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendAliveS(char *id)
{
	char msg[128];
	
	struct tm pdh; 
	time_t intps;
		
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	
	snprintf(msg, 128, "%s#%c#ALIVE#S#%02d/%02d/%d %02d:%02d:%02d", id, getControlCode(atol(id)), pdh.tm_mday,
		 pdh.tm_mon+1, pdh.tm_year+1900, pdh.tm_hour, pdh.tm_min, pdh.tm_sec);
	return sendUDPData(config[0], msg);
}

//5.99x PLAT 683
/** @brief Envia una trama UDP de alive arranque ANTES RESET al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendAliveR(char *id)
{
	char msg[128];
	
	struct tm pdh; 
	time_t intps;
		
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	
	snprintf(msg, 128, "%s#%c#ALIVE#R#%02d/%02d/%d %02d:%02d:%02d", id, getControlCode(atol(id)), pdh.tm_mday,
		 pdh.tm_mon+1, pdh.tm_year+1900, pdh.tm_hour, pdh.tm_min, pdh.tm_sec);
	return sendUDPData(config[0], msg);
}
//5.99A PAUSE
/** @brief Envia una trama UDP de pausa al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendPauseON(char *id)
{
	char msg[128];
	struct tm pdh; 
	time_t intps;
		
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	
	snprintf(msg, 128, "%s#%c#PAUSA#ON", id, getControlCode(atol(id)));
	 //5.99T
   if (atoi(config[78]) == 1)
   {
	  writeLogAudit(msg);//5.99T
   }
	return sendUDPData(config[0], msg);
}

/** @brief Envia una trama UDP de Terminación de pausa al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendPauseOFF(char *id)
{
	char msg[128];
	struct tm pdh; 
	time_t intps;
		
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	
	snprintf(msg, 128, "%s#%c#PAUSA#OFF", id, getControlCode(atol(id)));
	 //5.99T
   if (atoi(config[78]) == 1)
   {
	  writeLogAudit(msg);//5.99T
   }
	return sendUDPData(config[0], msg);
}

/** @brief Envia una trama UDP de nada programado al servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendNadaProg(char *id)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#NADAPROGRAMADO", id, getControlCode(atol(id)));
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}
//Marzo 2013
/** @brief Envio a una trama UDP de UPTEC de la orden al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendUptec(char *id, char *key)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#UPTEC#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}
//Marzo 2013
/** @brief Envio a una trama UDP de UPTEC de la orden al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendUpSdk(char *id, char *key)
{
	char msg[32];
	
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 32, "%s#%c#UPSDK#%s", id, getControlCode(atol(id)), key);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}
/** @brief Envia una trama udp con un mensaje de texto a un servidor
    @param server Direccion del servidor
    @param data Mensaje de texto a enviar
    @returns Cero en caso de exito
    @details	Esta funcion es similar a sendUDPData, excepto que no tiene en cuenta el nivel de trazas para enviar
    		la respuesta. Esta se envia siempre que la caja este conectada, y se utiliza para enviar la respuesta
    		a la peticion de informacion de estatus por parte del servidor (en comandos remotos UDP)

    @see sendStatus
    @see sendUDPData
    @see listenerControl
*/
int sendUDPResponse(char *server, char* data)
{
	int sd, error = 0;
	struct sockaddr_in localAddr, remoteAddr;
	//struct hostent *host;
	
	TRACE(DEBUG_CRITICAL, "Entrando en SendUDPResponse\n");
	///dvmc: el codigo de esta funcion esta copiado de sendUDPData. Las siguientes 4 lineas se eliminan para que siempre
	/// se envie la respuesta al servidor, independientemente del nivel de LOG.
/*	if (!registrando) {
		if (atoi(config[32]) < 1) return 0;	// No se envía la trama si el nivel de LOG es menor que 1.
		if ((atoi(config[32]) == 3) && (!connectionProcess)) return 0; //Si nivel=3 solo se envían durante la conexión.
	}*/
	
	TRACE(DEBUG_CRITICAL, "Registr: %i, nivel: %i, con: %i\n", registrando, atoi(config[50]), connectionProcess);//MB Septiembre 2011 token
	pthread_mutex_lock(&connectedBoxLock);
	if (connectedBox == 0)		// Si la caja es no conectada no es necesario enviar trama UDP
	{
		pthread_mutex_unlock(&connectedBoxLock);
		return 0;
	}
	
	if (connectedBox == 2 || connectedBox == 4) {		// Si la caja es conectada por RTB solo se envia la trama si:
		if (!estaPPPConectado()){	// La caja esta conectada en este momento. cec (30-12-04)
			pthread_mutex_unlock(&connectedBoxLock);
			return 0;
		}
	}
	pthread_mutex_unlock(&connectedBoxLock);

	TRACE(DEBUG_CRITICAL, "Buscando host: %s\n", config[0]);

//	if (server==NULL) host = gethostbyname(config[0]);
//	else host = gethostbyname(server);
	TRACE(DEBUG_CRITICAL,"Antes del gethostbyname\n");
	if (server!=NULL) {
		host = gethostbyname(server); // Busqueda de host cuando este es especificado (cec 13/12/04).
		if (host == NULL) {TRACE(DEBUG_CRITICAL, "Ha fallado el gethostbyname\n");}
		TRACE(DEBUG_CRITICAL, "gethostbyname realizado\n");
	}
	else TRACE(DEBUG_CRITICAL,"gethostbyname no realizado\n");
	
	if(host==NULL)
	{
		writeLog("sendUDPResponse() ERROR: Host UDP Destino Desconocido", 4, 1);
		TRACE(DEBUG_CRITICAL, "LMQLP\n");
		error = 1;
	}
	else
	{
		inet_ntoa(*(struct in_addr *)host->h_addr_list[0]);
		remoteAddr.sin_family = host->h_addrtype;
		memcpy((char *) &remoteAddr.sin_addr.s_addr, host->h_addr_list[0], host->h_length);
		remoteAddr.sin_port = htons(UDPPORT);

		sd = socket(AF_INET,SOCK_DGRAM,0);
		if(sd<0) 
		{
			writeLog("sendUDPData() ERROR: Error Creando Socket", 4, 1);
			error = 1;
		}
		else {
			localAddr.sin_family = AF_INET;
			localAddr.sin_addr.s_addr = htonl(INADDR_ANY);
			localAddr.sin_port = htons(0);

			if (bind(sd, (struct sockaddr *) &localAddr, sizeof(localAddr))<0)
			{
				writeLog("sendUDPResponse() ERROR: Error en Bind", 4, 1);
				error = 1;
			}
			else
			{
				if (sendto(sd, (void*) data, strlen(data), 0, (struct sockaddr *) &remoteAddr, sizeof(remoteAddr))<0)
				{
					writeLog("sendUDPResponse() ERROR: No es posible enviar el mensaje UDP", 4, 1);
					error = 1;
				}
				else TRACE(DEBUG_CRITICAL, "Trama UDP enviada\n");
			}
			close(sd);
		}
	}
	
	pthread_mutex_lock(&connectedBoxLock);
	if ((error) && (connectedBox != 2) && (checkConnection) && (!dirEstatico))	// Control de errores solo cuando la caja es conectada por ADSL.
	{
		connectedBox = 0;
		pthread_mutex_unlock(&connectedBoxLock);
		if (pthread_mutex_trylock(&checkConnectionLock)==0) {
			checkConnection = 0;
			pthread_mutex_unlock(&checkConnectionLock);
		}
		TRACE(DEBUG_CRITICAL,"No hay conexion");
	}
	else pthread_mutex_unlock(&connectedBoxLock);

	return error;
}//fin funcion sendUDPResponse()

// tarea 25 6.00 PLAT 293

/** @brief Envia una trama UDP de  error SNTP
 @param id Identificador de la caja
 @returns Cero en caso de exito
 @details
 
 @see
 */

int sendSNTPError(char *id)
{
	char msg[64];
	snprintf(msg, 64, "%s#SNTP#ERROR", id);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//6.00 PLAT 297
/** @brief Envia una trama UDP de YAESTABA cuñas al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendYaestaba(char *id, char *fileName)
{
	char msg[64];
	//MB Diciembre 2009 para borrar la ruta de la carpeta y dejar solo el nombre del fichero.
	char *file = strrchr(fileName,'/');
	if (file == NULL)
		file = fileName;
	else
		file++;
	pthread_mutex_unlock(&iniFileAccessLock);
	
	snprintf(msg, 64, "%s#%c#YAESTABA#%s#ID:-1", id, getControlCode(atol(id)), file);
	writeLogConexion(msg, 0);
	return sendUDPData(NULL, msg);
}

//6.00
/** @brief Envia una trama UDP de ACK al servidor
    @param server Direccion del servidor
    @param id Identificador de la caja
    @returns Cero en caso de exito
    @details

    @see
*/

int sendAck(char *id, char *name)
{
	char msg[128];
	struct tm pdh; 
	time_t intps;
		
	intps=time(NULL); 
	localtime_r(&intps, &pdh);
	
	snprintf(msg, 128, "%s#%c#ACK#%s#%02d/%02d/%d %02d:%02d:%02d", id, getControlCode(atol(id)), name, pdh.tm_mday,
		 pdh.tm_mon+1, pdh.tm_year+1900, pdh.tm_hour, pdh.tm_min, pdh.tm_sec);
	
	return sendUDPData(config[0], msg);
}
