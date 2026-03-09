#ifndef _LISTENER_CONTROL_H_
#define _LISTENER_CONTROL_H_

#define MAXBUFRECV 256
#define CONTROLPORT 6776
#define CONTROLPORTB 6775
/** @enum
 *  @brief codigos de error durante el procesado de los comandos
 **/
typedef enum
{
	COMMAND_ERROR,	///< Error procesando el comando
	COMMAND_OK	///< Comando procesado correctamente
}tProcessCommandResult;
void listenerControl(void *arg);
//MB febrero 2010
int getDownloadedCMP3(int *cMp3Count);
int getDownloadedAMP3(int *aMp3Count);
void getCnfIni(void);
void listenerControlHttp(void *arg);//MB Abril 2010.
int getUltPub(char *date, char *name);//MB Febrero 2011
//int listenerControlHttpMAC(char *Mac, char *strFtpIP, char *idMac); //MB Diciembre 2011
//int listenerControlHttpMAC(char *Mac, char *strFtpIP, char *idMac, int nIntentos);//5.98
int listenerControlHttpMAC(char *Mac, char *strFtpIP, char *idMac, char *strNomServer, char *strIdService, char *strFTPmode, char *strIpFtp, char *strFtpPort, char *strUser, char *strPassw,char *strModeFtp, char *strIdioma, int nIntentos); //5.99M
/**************************************************************************************
    @brief envia el mensaje de estatus al servidor, en respuesta al comando ESTATUS
    @returns COMMAND_OK si correcto, codigo de error en otro caso

    @see processCommand
    @see getHDDInfo
    @see sendUDPResponse
**************************************************************************************/
tProcessCommandResult sendStatus();
/**********************************************************************************
    @brief busca un canal en la lista de canales cargados
    @param numero del canal a buscar
    @returns indice del canal en la lista, o CHANNEL_UNKNOWN si no se encuentra

    @see processCommand
    @see remoteChannelChange
    @see channelsInterval
**********************************************************************************/
int getChannelIndex(char *);
/**************************************************************************************
    @brief calcula el intervalo entre el canal actual y al que se quiere cambiar
    @param canal nuevo
    @returns diferencia entre el canal actual y el nuevo
    @details	se necesita esta funcion para realizar el cambio de canal. Se calcula
    		el intervalo entre el canal actual y el nuevo y se realizan tantas
    		llamadas consecutivas a la funcion de cambio de canal como indique el
    		valor devuelto por esta funcion. Se busca el camino más corto entre los
    		dos canales (sentido positivo o negativo). Si el valor devuelto es 0,
    		el nuevo canal es igual al actual, así que no se ejecuta ningun cambio
    		de canal

    @see remoteChannelChange
    @see getChannelIndex
**************************************************************************************/
int channelsInterval(int);
//int streamFile(char *filename, char *strFtpIP, char *idMac);//5.98
int streamFile(char *filename, char *strFtpIP, char *idMac, char *strNomServer, char *strIdService, char *strFTPmode, char *strIpFtp, char *strFtpPort, char *strUser, char *strPassw, char *strModeFtp, char *strIdioma); //5.99M
int registroCfm(char *tmpUrl, char *idMac, char *strIdService);//5.99M
void listenerControlB(void *arg);//5.99X plat 683
void getCnf(void);//6.00 Plat 658
int changeDateTime(char *datetime);
//6.00 
void listenerControlHttpId(void);
void changeConfigId(char *id, char *ftp);
void changeConfigIdFile(void);

#endif
