#ifndef _FTP_H_
#define _FTP_H_
//By MB para definir la ruta del nuevo fichero de hora antigua.

#ifdef YUXING
#define CONNSTART_FILE    "/root/CNF/HoraConexion"
#endif


void fixPath(char *oldPath, char newPath[]);

int ftpConnect(char *server);

void ftpDisconnect();

int checkINIFile(char* file);

int updateVersion(char* puntoUSB);

void procFichini(char* ord);

int procFichiniReg(char* ord, char *ftpServer, char *udpServer, char *nSerie);

//void procRegenprog(char* ord);
void procRegenprog(char* ord, char* key, char* auxChat, char* auxPppd);//MB Marzo 2010 para incuir md5

void procPublicidad(char* ord);

//void procBasemusical(char* ord);
void procBasemusical(char* ord, char *auxMd5);//5.99A

//void procDelete(char *ord, char *fileName);MB Octubre 2011
void procDelete(char *ord, char *fileName, int type);

void procGetlog(char* ord);

void procStop(char* ord);

void procStart(char* ord);

int processOrdFile(char *file, char *ftp, char *udp, char *serial);

void deleteOrdFile();
//Marzo 2013
int processSdkFile(char *file, char *ftp, char *udp, char *serial);

void deleteSdkFile();

void downloadUncompleteFiles();

int isFileOnDownloadList(char *file);

void downloadPub();

void downloadMusic();

int checkConnLog();

void ftpConnection();

void updateStartConnTime();

void updateEndConnTime();

void initConnStart();

void dateChanged();

void procIdioma(char* ord, char* key);//MB Julio 2009.

void procHorariosCanal(char* ord);

void procGetIni(char* ord);//MB Febrero 2010.

void procGetF(char *ord, char *patchName, char *fileName);//MB Septiembre 2011.

//Marzo 2013
int procUptec(char* ord);
int procUpsdk(char* ord);

//MB Noviembre 2011
//Cambio a modo FTP
void ftpMode();

void procReboot(char* ord);

static void * Progress_Display_TaskSdk(void *args);
static void * Progress_Display_TaskTec(void *args);

#ifdef YUXING

int getMp3FreeSpace();//MB Septiembre 2010.

#endif

void writeAMP3(); //MB Julio 2011

void writeCMP3(); //MB Julio 2011

int procIdiomaMd5(char* file, char* auxmd5);//5.99C

int procIdiomaSw(char* ord);//5.99C

void downloadLang();//5.99C

//5.99X Plat 683
void insertOrd(char *order);
//5.99X Plat 683
void processOrdBack();
#endif
