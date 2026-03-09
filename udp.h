#ifndef _UDP_H_
#define _UDP_H_

//Puerto destino de las tramas UDP enviadas al Servidor
#define	UDPPORT			6768

int sendUDPData(char *server, char* data);

//int sendConexion(char *server, char *id);

int sendConexion(char *server, char *id, char *type);//6.00 PLAT 293 plat 520

int sendDesconex(char *server, char *id);

int sendRegister(char *server, char *id, char *local, char cc, char *mode);//MB Noviembre 2011

int sendSoftware(char *id, char *key);

int sendDelete(char *id, char *fileName, char *key);

int sendStart(char *id, char *key);

int sendStop(char *id, char *key);

int sendFichIni(char *server, char *id, char *key, int bandwidth);

int sendBaseMusical(char *id, char *key, int bandwidth);

int sendPublicidad(char *id, char *key, int bandwidth);

int sendDownload(char *id, char *fileName, int bandwidth);

int sendFaltaMP3(char *id, char *fileName);

int sendGetLog(char *id, char *key);

int sendAliveP(char *id, char *fileName);

int sendAliveB(char *id, char *fileID, char *fileName, char *channel);

int sendAliveC(char *id);

int sendAliveA(char *id);

int sendUDPResponse(char *server, char* data);

int sendFaltaMP3Local(char *id, char *fileName);

int sendIdioma(char *id, char *lang, char *key, int bandwidth);//MB Julio 2009.

int sendHorariosCanal(char *id, char *key, int bandwidth);//MB Agosto 2009.

int sendErrorHorariosCanal(char *id, char *key);//MB Agosto 2009.

int sendCuniaCorrupta(char *id, char *fileName);//MB Agosto 2009.

int sendReboot(char *server, char *id);//MB Enero 2010.

int sendReset(char *server, char *id);//MB Enero 2010.

int sendIniPurgado(char *server, char *id);//MB Enero 2010.

int sendFinPurgado(char *server, char *id);//MB Enero 2010.

int sendFinDelOrd(char *server, char *id);//MB Febrero 2010.

int sendGetINI(char *server, char *id);//MB Febrero 2010.

int sendFinDelCan(char *server, char *id);//MB Marzo 2010.

int sendDebug(char *server, char *id, char *data);//MB Abril 2010.

int sendHddLimit(char *server, char *id); //MB Junio 2010.

int sendHddSize(char *server, char *id); //MB Septiembre 2010.

int sendPurgadoMp3(char *id, char *key); //MB Octubre 2010.

int sendID3V2(char *id, char *fileName); //MB Octubre 2010.

int sendGetIniOrd(char *id, char *key); //MB Junio 2011.

int sendError(char *id, char *data, char *file); //MB Junio 2011

int sendGet(char *id, char *fileName, char *key);//MB Octubre 2011

int sendRebootOrd(char *id, char *key);

int sendNadaProg(char *id);

int sendUpSdk(char *id, char *key); //Marzo 2013

int sendUptec(char *id, char *key); //Marzo 2013

int sendSoftwareError(char *id, char *key, char *fileName); //ABRIL 2013

int sendBaseMusicalNo(char *id, char *key, int bandwidth);//5.99

int sendArranque(char *id);//5.99

int sendEntidad(char *id, char *entidad, char *valent, char *param, int valor); //5.99A

int sendCambioCanal(char *id, char *canal, char *tipo); //5.99A

int sendAdd(char *id, char *fileName, int idFile); //5.99A

int sendPauseON(char *id);//5.99A

int sendPauseOFF(char *id);//5.99A

int sendAliveS(char *id);//5.99O

int sendAliveSP(char *id);//5.99O

int sendDownloadPub(char *id, char *fileName, int bandwidth);//5.99O

int sendAliveR(char *id); //5.99X Plat 683

int sendPublicidadError(char *id, char *key); //6.00 plat 338

int sendFichIniError(char *server, char *id, char *key); //6.00 plat 338

int sendIdiomaError(char *id, char *lang, char *key); //6.00 plat 338

int sendGetIniOrdError(char *id, char *key); //6.00 plat 338

int sendSNTPError(char *id); // 6.00 PLAT 293 

int sendYaestaba(char *id, char *fileName); //6.00 PLAT 297

int sendAck(char *id, char *name);//6.00

#endif
