/********************************************************************
 ********************************************************************
 * @file logs.c
 * @brief Funciones de escritura de logs
 * @author dvmc
 * @date 05-IX-07
 * @details Funciones extraídas de HiloIP.c para la versión 4.0 del
 *	    proyecto HILO
 *          
 ********************************************************************
 ********************************************************************/
#include "logs.h"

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
#include "listaReproduccion.h"
#include "ftp.h"

/** DEFINICIÓN DE VARIABLES GLOBALES **/
pthread_mutex_t iniFileAccessLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t logFileAccessLock = PTHREAD_MUTEX_INITIALIZER;

/** VARIABLES GLOBALES DE parserConfig.c **/
extern char *config[];

FILE *logfileUDP;
//5.99T
FILE *logfileREP;
char fileAudit[128];
int currentLogFileRep;

/** @brief Crea el fichero de log. Iniciliación del mismo
    @details 

    @see 
*/
void initLog()
{
	struct stat st;
	int i;
	
	logFile = NULL;
	
	currentLogFile = 0;
	for(i=0;i<LOGFILES;i++)
	{
	 	snprintf(logFileName, 128, "%s.%d", LOGFILE, i);
	 	if (stat(logFileName, &st)!=0)
	 	{
	  		if (i>0) currentLogFile = i-1;
	  		break;
	 	}
	}
	snprintf(logFileName, 128, "%s.%d", LOGFILE, currentLogFile);
	
	if (stat(LOGDIR, &st)==-1)
	{
	 	while (mkdir(LOGDIR, 0700) < 0)
	 	{
	  		TRACE(DEBUG_CRITICAL,"initLog() ERROR: Imposible crear Directorio de Log\n");
	  		fflush(stdin);
	  		sleep(1);
	 	}
	}
	pthread_mutex_lock(&logFileAccessLock);
	while ((logFile = fopen(logFileName, "a+"))==NULL)
	{
	 	TRACE(DEBUG_CRITICAL,"initLog() ERROR: Imposible crear Fichero de Log\n");
	 	fflush(stdin);
	 	sleep(1);
	}
	pthread_mutex_unlock(&logFileAccessLock);
	initLogConexion();
	initLogAudit(); //5.99T
}

/** @brief Cierra el fichero de log
    @details 

    @see 
*/
void closeLog()
{	
	fclose(logFile);
	logFile = NULL;	
}
	
void writeLog(char *info, int level, int debug)
{	
	struct stat st;

	//MB MArzo 2010 para control de fechas
	time_t hora_t;
	struct tm hora_tm;
  
	time(&hora_t);
	localtime_r(&hora_t, &hora_tm);
	


	Semaforolog(WRITELOGLOG, "writeLog\t Intento bloquear el semaforo logFileAccessLock\n");
	
	pthread_mutex_lock(&logFileAccessLock);

	Semaforolog(WRITELOGLOG, "writeLog\t logFileAccessLock bloqueado\n");
 	
	if (stat(logFileName, &st)!=0)
	{
	 	closeLog();
	 	logFile = fopen(logFileName, "w");
	}
	else if (st.st_size>=LOGSIZE)
	{
	 	closeLog();
	 	currentLogFile = (currentLogFile + 1)%LOGFILES;
	 	snprintf(logFileName, 128, "%s.%d", LOGFILE, currentLogFile);  
	 	logFile = fopen(logFileName, "w");
	}
	 
	if (logFile != NULL)
	{
		Semaforolog(WRITELOGLOG, "writeLog\t Intento bloquear iniFileAccessLock\n");
	 	pthread_mutex_lock(&iniFileAccessLock);
	 	Semaforolog(WRITELOGLOG, "writeLog\t iniFileAccessLock bloqueado\n");
	 	if (level<=atoi(config[50]))//MB Septiembre 2011
	 	{
	  		pthread_mutex_unlock(&iniFileAccessLock);
	  		Semaforolog(WRITELOGLOG, "writeLog\t iniFileAccessLock desbloqueado\n");
	  		//fprintf(logFile, "%s\n", info);//MB Marzo 2010
			if (debug)
				
				fprintf(logFile, "%02d/%02d/%d %02d:%02d:%02d#%s#DEBUG#%s\n", hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,
				hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec, config[4], info);
			else
				
				fprintf(logFile, "%02d/%02d/%d %02d:%02d:%02d#%s\n", hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,
				hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec, info);

	  		fflush(logFile);
	  		fsync(fileno(logFile));
	 	}
	 	else {
	 		pthread_mutex_unlock(&iniFileAccessLock);
	 		Semaforolog(WRITELOGLOG, "writeLog\t iniFileAccessLock desbloqueado\n");
	 	}
	}
	pthread_mutex_unlock(&logFileAccessLock);

	Semaforolog(WRITELOGLOG, "writeLog\t logFileAccessLock desbloqueado\n");
}

void initLogConexion(){

  char filename[256];

  snprintf(filename, 128, "%s/log.udp", LOGDIR);

  TRACE(DEBUG_CRITICAL, "El fichero en el que se van a escribir las trazas udp es: %s\n", filename);
 
  while ((logfileUDP = fopen(filename, "a+")) == NULL)
    {
	 	TRACE(DEBUG_CRITICAL,"initLogConexion() ERROR: Imposible crear Fichero de Log\n");
	 	fflush(stdin);
	 	sleep(1);
    }
  
}

//5.99T log auditoria
void initLogAudit(){

  struct stat st;
  int i;
  currentLogFileRep = 0;
  for(i=0;i<LOGFILES;i++)
	{
	 	snprintf(fileAudit, 128, "%s.%d", REPLOG, i);
	 	if (stat(fileAudit, &st)!=0)
	 	{
	  		if (i>0) currentLogFileRep = i-1;
	  		break;
	 	}
	}
	snprintf(fileAudit, 128, "%s.%d", REPLOG, currentLogFileRep);
 

  TRACE(DEBUG_CRITICAL, "El fichero en el que se van a escribir las trazas udp es: %s\n", fileAudit);

  while ((logfileREP = fopen(fileAudit, "a+")) == NULL)
    {
	 	TRACE(DEBUG_CRITICAL,"initLogConexion() ERROR: Imposible crear Fichero de Logrep\n");
	 	fflush(stdin);
	 	sleep(1);
    }
}

//5.99T archivo de auditoria
void writeLogAudit(char *info)
{	
	struct stat st;

	//MB MArzo 2010 para control de fechas
	time_t hora_t;
	struct tm hora_tm;
	
	
	time(&hora_t);
	localtime_r(&hora_t, &hora_tm);

	Semaforolog(WRITELOGLOG, "writeLog\t Intento bloquear el semaforo logFileAccessLock\n");
	
	pthread_mutex_lock(&logFileAccessLock);

	Semaforolog(WRITELOGLOG, "writeLog\t logFileAccessLock bloqueado\n");
 	
	 
	 
	if (stat(fileAudit, &st)!=0)
	{
	 	closeLog();
	 	logfileREP = fopen(fileAudit, "w");
	}
	else if (st.st_size>=LOGSIZE)
	{
	 	closeLog();
	 	currentLogFile = (currentLogFile + 1)%LOGFILES;
	 	snprintf(fileAudit, 128, "%s.%d", REPLOG, currentLogFile);  
	 	logfileREP = fopen(fileAudit, "w");
	}

	if (logfileREP != NULL)
	{
		Semaforolog(WRITELOGLOG, "writeLog\t Intento bloquear iniFileAccessLock\n");
	 	pthread_mutex_lock(&iniFileAccessLock);
	 	Semaforolog(WRITELOGLOG, "writeLog\t iniFileAccessLock bloqueado\n");
	 
	  		pthread_mutex_unlock(&iniFileAccessLock);
	  		Semaforolog(WRITELOGLOG, "writeLog\t iniFileAccessLock desbloqueado\n");
	  				
			fprintf(logfileREP, "%02d/%02d/%d %02d:%02d:%02d#%s\n", hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,
				hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec, info);
	  		fflush(logfileREP);
	  		fsync(fileno(logfileREP));
	 	
	}
	pthread_mutex_unlock(&logFileAccessLock);

	Semaforolog(WRITELOGLOG, "writeLog\t logFileAccessLock desbloqueado\n");
}

  
void writeLogConexion(char *info, int debug)
{
  struct stat st;
  char filename[256];
  //char hora[50];
  time_t hora_t;
  struct tm hora_tm;
  
  time(&hora_t);
  localtime_r(&hora_t, &hora_tm);
  //asctime_r(&hora_tm, hora);//MB Marzo 2010 para formato español

  /*if(*(hora + strlen(hora) - 1) == '\n')
    *(hora + strlen(hora) - 1) = '\0';*/




  snprintf(filename, 128, "%s/log.udp", LOGDIR);

  pthread_mutex_lock(&logFileAccessLock);
  
  if(stat(filename, &st) != 0){
    logfileUDP = fopen(logFileName, "w");
  }
  else if (st.st_size >= LOGSIZE){
    fclose(logfileUDP);
    logfileUDP = NULL;
    logfileUDP = fopen(filename, "w");
  }
  
  if(logfileUDP != NULL){
    //fprintf(logfileUDP, "%s: %s\n", hora, info);
    if (debug)
		
		fprintf(logfileUDP, "%02d/%02d/%d %02d:%02d:%02d#%s#DEBUG#%s\n", hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,
		hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec, config[4], info);
	else
		
		fprintf(logfileUDP, "%02d/%02d/%d %02d:%02d:%02d#%s\n", hora_tm.tm_mday, hora_tm.tm_mon+1, hora_tm.tm_year+1900,
		hora_tm.tm_hour, hora_tm.tm_min, hora_tm.tm_sec, info);
    fflush(logfileUDP);
    fsync(fileno(logfileUDP));
  }

  pthread_mutex_unlock(&logFileAccessLock);

}

