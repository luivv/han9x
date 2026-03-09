#include "parserConfig.h"
#include "encriptacion.h"
#include "HiloIP.h"
#include "ftp.h"

/** VARIABLES GLOBALES **/
static char *defaultTokens[TOKENS] = {  "hmservice.onthespot.com", "24:00", "1", "N", "000000", "1:00",
					"hmservice.onthespot.com", "21", "\\HMSIP2\\mp3\\", "\\HMSIP2\\cunias\\",
					"\\HMSIP2\\ord\\", "\\HMSIP2\\cor\\", "\\HMSIP2\\cun\\", "\\HMSIP2\\ini\\",
					"\\HMSIP2\\sw\\","\\HMSIP2\\can\\","\\HMSIP2\\MEN\\","\\HMSIP2\\log\\","\\HMSIP2\\uploadini\\","\\HMSIP2\\uploadfiles\\",
					"hmservice.onthespot.com", "21", "\\HMSIP2\\mp3\\", "\\HMSIP2\\cunias\\",
					"\\HMSIP2\\ord\\", "\\HMSIP2\\cor\\", "\\HMSIP2\\cun\\", "\\HMSIP2\\ini\\",
					"\\HMSIP2\\sw\\","\\HMSIP2\\can\\","\\HMSIP2\\MEN\\","\\HMSIP2\\log\\","\\HMSIP2\\uploadini\\","\\HMSIP2\\uploadfiles\\",
					"hmservice.onthespot.com", "21", "\\HMSIP2\\mp3\\", "\\HMSIP2\\cunias\\",
					"\\HMSIP2\\ord\\", "\\HMSIP2\\cor\\", "\\HMSIP2\\cun\\", "\\HMSIP2\\ini\\",
					"\\HMSIP2\\sw\\","\\HMSIP2\\can\\","\\HMSIP2\\MEN\\","\\HMSIP2\\log\\","\\HMSIP2\\uploadini\\","\\HMSIP2\\uploadfiles\\",
					"sthilodes", "GH40", "1", "PPXPP", "--- Error Fatal --- Reinicie el Equipo",
					"7", "mizarrtb@hilomusical", "rtbmizar", "909200080", "",
					"%%cAUTOMATICO", "", "", "CHAP", "", "00:05", "0","","60","UDP","XXPXX", "XOOOX", "P", "PXOOO", "PXPOO", "ALT", "N", "09:00", "22:00", "0", "1", "N", "N"};// ""TELNET"" 5.99X config 80, nuevo token.
//MB Mayo 2011 Inserci髇 de nuevos tokens para rutas sw,can,men,log y uploadini, se desplazan los tokens de detras.//MB Septiembre 2011 nserci髇 de nuevos tokens para rutas uploadfiles//MB NOVIEMBRE 2011 NUEVA CLAVE

char *tokens[TOKENS] = { "UDPLISTENER", "CONEXIONNORMAL", "PERIODO", "SEPARARCANALES", "ID", "MAXTIEMPODESCARGA",
				"FTP1", "PORT1", "PATH1", "PATHCUNIAS1", "PATHORD1", "PATHPLAYLIST1", 
				"PATHPLAYLISTCUNIAS1", "PATHINI1", "PATHSW1", "PATHCAN1", "PATHMEN1", "PATHLOG1", "PATHUPINI1", "PATHUPLOADFILES1", "FTP2", "PORT2", "PATH2", "PATHCUNIAS2", "PATHORD2",
				"PATHPLAYLIST2", "PATHPLAYLISTCUNIAS2", "PATHINI2", "PATHSW2", "PATHCAN2", "PATHMEN2", "PATHLOG2", "PATHUPINI2", "PATHUPLOADFILES2", "FTP3", "PORT3", "PATH3",
				"PATHCUNIAS3", "PATHORD3","PATHPLAYLIST3", "PATHPLAYLISTCUNIAS3", "PATHINI3", "PATHSW3", "PATHCAN3", "PATHMEN3", "PATHLOG3", "PATHUPINI3", "PATHUPLOADFILES3", "FTPUSER",
				"FTPPWD", "NIVELLOG", "PASSWD", "ERRMSG", "REINICIO", "USUARIO_RTB", "CLAVE_RTB",
				"TELEFONO", "PREFIJO", "MODO_DNS", "DNS", "DNS2", "MODO_AUT", "CADENA_INIT", "MAXTIEMPOFORZADA", "ZONAHORARIA", "URLUDP", "TURLUDP", "CLASENOTIF", "PASSWDAUT", "PASSWDTEST", "MODOFTP", "PASSMAC", "PASSMACS", "CLASEREPRO", "ONOFF", "ENCENDIDO", "APAGADO", "KEYBLOCK", "NIVELREP", "UDPID", "TELNET" };// """TELNET""" 5.99X config 80, nuevo token.

					
//Valores leidos del fichero de configuraci髇
char *config[TOKENS];
//Indica si hay valor en el fichero para un par醡etro determinado
int checkTokens[TOKENS];

//int configRR[] = {6, 14, 22};
//int configRR[] = {6, 19, 32};//MB Mayo 2011 token
int configRR[] = {6, 20, 34};//MB Septiembre 2011 token

//MB Enero 2011 para saber cuando se actualiza ini
volatile int iniUpdate = 0;

/** VARIABLES GLOBALES DE OTROS M覦ULOS **/
extern pthread_mutex_t connectedBoxLock, iniFileAccessLock;

extern volatile int connectedBox;

extern unsigned char hourExist;//BY MB

char modeFtpG[2]="";//Marzo 2013


void clearConfigParser()
{
	int i;
	TRACE(DEBUG_CRITICAL,"Entro en clearConfigparser\n");
	for(i=0; i<TOKENS; i++)
	{
	 if (checkTokens[i])
	 {
	  free(config[i]);
	  checkTokens[i] = 0;
	 }
	}
}

int quitaCeros(char *strIP)
{
  int nState = 0;
  int i, j;

  j = 0;
  for(i = 0; i < safeStrLen(strIP); i++)
  {
	switch(nState)
	{
	  case 0:
		switch(strIP[i])
		{
		  case '.':
			strIP[j++] = strIP[i];
			nState = 0;
			break;
		  case '0':
			nState = 2;
			break;
		  default:
			strIP[j++] = strIP[i];
			nState = 1;
			break;
		}
		break;
	  case 1:
		switch(strIP[i])
		{
		  case '.':
			strIP[j++] = strIP[i];
			nState = 0;
			break;
		  default:
			strIP[j++] = strIP[i];
			nState = 1;
			break;
		}
		break;
	  case 2:
		switch(strIP[i])
		{
		  case '.':
			strIP[j++] = '0';
			strIP[j++] = strIP[i];
			nState = 0;
			break;
		  case '0':
			nState = 2;
			break;
		  default:
			strIP[j++] = strIP[i];
			nState = 1;
			break;
		}
		break;
	}
  }

  if(nState == 2) strIP[j++] = '0';
  strIP[j] = '\0';
  return j;
}

// Funci贸n que comprueba que el valor obtenido del fichero .INI es v谩lido.

int compruebaToken(int i)
{
	int error = 0;
	int ind, indice, valor;
	char aux[50];
	char num[50];
	char numeros[10], dir[11], hora[11];
	char *f;

	strcpy(numeros, "0123456789");
	strcpy(dir, "0123456789.");
	strcpy(hora, "0123456789:");

	strcpy(aux, config[i]);
	switch(i)
	{
		case 1:
		case 5:
		//case 60://MB Mayo 2011 token
		case 63://MB Septiembre 2011 token		
			if ((strstr(aux, "::") != NULL) || (aux[strlen(aux) - 1] == hora[10]) || (aux[0] == hora[10])) {
				error = 1;
				break;
			}

			for (ind = 0; ind < strlen(aux); ind++) {				
				f = &aux[ind];
				strncpy(num, f, 1);
				num[1]='\0';
				for (indice = 0; indice < 11; indice++) if (num[0] == hora[indice]) break;
				if (indice == 11) {
					error = 1;
					break;
				}
			}

			if (strtok(aux,":") == NULL) {
				error = 1;
				break;
			}

			if ((atoi(aux) < 0) || (atoi(aux) > 23)) {
				error = 1;
				break;
			}

			ind = 0;
			while ((f = strtok(NULL, ":")) != NULL) {
				if((atoi(f) < 0) || (atoi(f) > 59)) {
					error = 1;
					break;
				}
				ind ++;
			}

			if ((ind < 1) || (ind > 2)) error = 1;
		break;
		//case 56://MB Mayo 2011 token
		//case 57://MB Mayo 2011 token
		case 59://MB Septiembre 2011 token
		case 60://MB Septiembre 2011 token
			if ((aux[strlen(aux) - 1] == dir[10]) || (strstr(aux, "..") != NULL) || (aux[0] == dir[10])) {
				error = 1;
				break;
			}
			
			for (ind = 0; ind < strlen(aux); ind++) {
				f = &aux[ind];
				strncpy(num, f, 1);
				num[1]='\0';
				for (indice = 0; indice < 11; indice++) if (num[0] == dir[indice]) break;
				if (indice == 11) {
					error = 1;
					break;
				}
			}
			
			if (strtok(aux, ".") == NULL) {
				error = 1;
				break;
			}
			
			if((atoi(aux) < 0) || (atoi(aux) > 255)) {
				error = 1;
				break;
			}

			ind = 0;
			while ((f = strtok(NULL, ".")) != NULL) {
				if((atoi(f) < 0) || (atoi(f) > 255)) {
					error = 1;
					break;
				}
				ind ++;
			}
			
			if (ind != 3) error = 1;
			if ((!error) && (!checkTokens[58])) strcpy(config[58], MSG_DNS_1);//MB Septiembre 2011 token 55-58
		break;
		case 2:
		case 4:
		case 7:
		case 21://MB Mayo 2011 token
		//case 33://MB Mayo 2011 token
		case 35://MB Septiembre 2011 token
		//case 47://MB Mayo 2011 token
		case 50://MB Septiembre 2011 token
		//case 50://MB Mayo 2011 token
		case 53://MB Septiembre 2011 token
		//case 53://MB Mayo 2011 token
		case 56://MB Septiembre 2011 token
		//case 54://MB Mayo 2011 token
		case 57://MB Septiembre 2011 token
		//case 77://5.99C bloque canal +- mp3
		//case 78://5.99T nivel audit
			for (ind = 0; ind < strlen(aux); ind++) {
				f = &aux[ind];
				strncpy(num, f, 1);
				num[1]='\0';
				for (indice = 0; indice < 10; indice++) if (num[0] == numeros[indice]) break;
				if (indice == 10) error = 1;
			}
		break;
		//5.99UParche V solo acepte valores o o 1
		case 77:
		case 78:		
			TRACE(DEBUG_CRITICAL, "nivel rep ftp??? %s \n", aux);
			if (strncmp(aux, "1", 1) == 0) break;
			if (strncmp(aux, "0", 1) == 0) break;
			error = 1;
		break;
		//case 55://MB Mayo 2011 token
		case 58://MB Septiembre 2011 token
			if (strncmp(aux, MSG_DNS_0, strlen(MSG_DNS_0)) == 0) break;
			if (strncmp(aux, MSG_DNS_1, strlen(MSG_DNS_1)) == 0) break;
			strcpy(aux,"%%c");
			strcat(aux,config[i]);
			if (strncmp(aux, MSG_DNS_0, strlen(MSG_DNS_0)) == 0) break;
			if (strncmp(aux, MSG_DNS_1, strlen(MSG_DNS_1)) == 0) break;
			error = 1;
			break;
		//case 58://MB Mayo 2011 token
		case 61://MB Septiembre 2011 token
			if (strncmp(aux, "PAP", 3) == 0) break;
			if (strncmp(aux, "CHAP", 4) == 0) break;
			error = 1;
			break;
			//MB Marzo 2010 para comprobar n鷐ero de zona horaria
		//case 61://MB Mayo 2011 token
		case 64://MB Septiembre 2011 token
			valor = atoi(aux);
			TRACE(DEBUG_CRITICAL, "zona horaria?????????? %d \n", valor);
			if ((valor < -11) || (valor > 12)) {
				error = 1;
				break;
			}
			break;
			//MB Abril 2010
		//case 64://MB Mayo 2011 token
		case 67://MB Septiembre 2011 token
			TRACE(DEBUG_CRITICAL, "clasenotif??? %s \n", aux);
			if (strncmp(aux, "UDP", 3) == 0) break;
			if (strncmp(aux, "TCP", 3) == 0) break;
			error = 1;
			break;
		 case 70:
			 TRACE(DEBUG_CRITICAL, "modo ftp??? %s \n", aux);
			if (strncmp(aux, "A", 1) == 0) break;
			if (strncmp(aux, "P", 1) == 0) break;
			error = 1;
			break;
		case 73://5.99A
			TRACE(DEBUG_CRITICAL, "claserepro??? %s \n", aux);
			if (strncmp(aux, "ALT", 3) == 0) break;
			if (strncmp(aux, "SEC", 3) == 0) break;
			error = 1;
			break;
		case 74://version5.98
		case 79://5.99X plat 417
		case 80://version5.99X
			TRACE(DEBUG_CRITICAL, "Hora control repro??? UDPID telnet %s \n", aux);
			if (strncmp(aux, "S", 1) == 0) break;
			if (strncmp(aux, "N", 1) == 0) break;
			error = 1;
			break;
		default:
		break;
	}

	if (error) {
		TRACE(DEBUG_CRITICAL, "config[%i]: %s \t\t\t\t\t tiene error\n", i, config[i]);
		free(config[i]);
		return 0;
	}
	TRACE(DEBUG_CRITICAL, "config[%i]: %s \t\t\t\t\t NO tiene error\n", i, config[i]);
	return 1;
}

int parseConfigFile()
{
	FILE *cfgFile;
	int i, tokenFound =0, error = 0, tokenCount = 0, lineCounter = 0, tmpId = 0;
	char lineBuffer[FILEBUFFSIZE], strUDP[FILEBUFFSIZE], strFTP[FILEBUFFSIZE];
	char *ptr;
	char id[7];
	struct stat st;//MB Abril 2011	
	TRACE(DEBUG_CRITICAL,"Entro en ParseConfigFile()\n");
	
	for(i=0; i<TOKENS; i++) checkTokens[i] = 0;
	
	if ((cfgFile = fopen(CFGFILE, "r"))!=NULL)
	{
		if (readLine(cfgFile, lineBuffer, &lineCounter, NULL)>0)
		{
			if (strstr(lineBuffer, CFGTAG)!=NULL)
			{
				while(readLine(cfgFile, lineBuffer, &lineCounter, NULL)>0)
				{
					tokenFound = 0;
					for(i=0; i<TOKENS; i++)
					{
						if (strncmp(lineBuffer, tokens[i], strlen(tokens[i])) == 0)
						{
							tokenFound = 1;
							if (lineBuffer[strlen(tokens[i])] == '=')
							{
								if (checkTokens[i]==0)
								{
									ptr = strstr(lineBuffer, "=");
									ptr++;
									if (strlen(ptr)>0)
									{
										checkTokens[i] = 1;
										tokenCount++;
										config[i] = (char *) malloc(sizeof(char)*(strlen(ptr)));
										strncpy(config[i], ptr, strlen(ptr)-1);
										config[i][strlen(ptr)-1] = '\0';
									}
								}
								else error = -1;
								break;
							}
							else error = -1;
						}
					}
					if (!tokenFound) error = -1;
				}
			}
			else error = -1;
		}
		fclose(cfgFile);
	}
	else error = -1;
 	TRACE(DEBUG_CRITICAL, "Antes de parsear RTBCONFIG\n");	
	// Es necesario coger del fichero de configuracion RTB_CONFIG los valores que se utilizaran por defecto
	// para la conexi贸n RTB en caso de que dichos par谩metros no esten en el INI (cec "12-01-2005").
	if ((cfgFile = fopen(RTB_CONFIG, "r"))!=NULL) {
	  for (i=54; i<63; i++) {//MB Septiembre 2011 token 51-60
	    memset(lineBuffer, '\0', FILEBUFFSIZE);
			/*16 Abril 2007 jcc: Segmentation fault fixed when RTBConfig file is 0 size */
	    TRACE(DEBUG_CRITICAL, "Antes fscanf\n");
			if(fscanf(cfgFile, "%s\n", lineBuffer) == EOF)
				break;
			TRACE(DEBUG_CRITICAL, "Leido ->%s<-\n", lineBuffer);
			if (checkTokens[i] == 0) {
				ptr = strstr(lineBuffer, "=");
				TRACE(DEBUG_CRITICAL, "La longitud leida es: ->%d<-\n", strlen(ptr));
				ptr++;
				config[i] = (char*) malloc( ( sizeof(char) * strlen(ptr) ) + 1 );
				strncpy(config[i], ptr, strlen(ptr));
				config[i][strlen(ptr)] = '\0';
				if (i!=58) checkTokens[i] = 1;//MB Septiembre 2011 token 55
			}
		}
		fclose(cfgFile);
	}
	TRACE(DEBUG_CRITICAL, "Despues de parsear RTBCONFIG\n");
	fflush(NULL);
	// Es necesario coger del fichero de configuracion USER_DEF_FILE los valores que se utilizaran por defecto
	// para la conexi贸n con el servidor en caso de que dichos par谩metros no esten en el INI (cec "15-06-2005").
	if ((cfgFile = fopen(USER_DEF_FILE, "r"))!=NULL) {
		for (i=48; i<50; i++) {//MB Septiembre 2011 token 45-47
			fscanf(cfgFile, "%s\n", lineBuffer);
			fflush(NULL);
			TRACE(DEBUG_CRITICAL, "Leido ->%s<-\n", lineBuffer);
			if (iniUpdate)
			{
			if (checkTokens[i] == 0) {
				ptr = strstr(lineBuffer, "=");
				TRACE(DEBUG_CRITICAL, "La longitud leida es: ->%d<-\n", strlen(ptr));
				fflush(NULL);
				ptr++;
				config[i] = (char*) malloc(sizeof(char)*(strlen(ptr) + 1 ) );
				strncpy(config[i], ptr, strlen(ptr));
				config[i][strlen(ptr)] = '\0';
				checkTokens[i] = 1;
				if (i==49) CaesarCrypt(config[i], 1);//MB Septiembre 2011 token 46
			}
			}
			else
			{
				ptr = strstr(lineBuffer, "=");
				TRACE(DEBUG_CRITICAL, "La longitud leida es: ->%d<-\n", strlen(ptr));
				fflush(NULL);
				ptr++;
				config[i] = (char*) malloc(sizeof(char)*(strlen(ptr) + 1 ) );
				strncpy(config[i], ptr, strlen(ptr));
				config[i][strlen(ptr)] = '\0';
				checkTokens[i] = 1;
				if (i==49) CaesarCrypt(config[i], 1);//MB Septiembre 2011 token 46
			}
		}
		fclose(cfgFile);
	}
	TRACE(DEBUG_CRITICAL, "Antes de parsear SERVERS_FILE\n");
        fflush(NULL);

	// Es necesario coger del fichero de configuracion SERVERS_FILE los servidores que se utilizaran por defecto
	// para la conexi贸n en caso de que dichos par谩metros no esten en el INI (cec "22-06-2005").
	if ((cfgFile = fopen(SERVERS_FILE, "r")) != NULL)
	{
		fscanf(cfgFile, "FTP=%s\n",strFTP);
		fscanf(cfgFile, "UDP=%s\n",strUDP);
		fclose(cfgFile);
		/*if (checkTokens[0] == 0) {
			config[0] = (char*) malloc(sizeof(char)*(strlen(strUDP) + 1) );
			strncpy(config[0], strUDP, strlen(strUDP));
			config[0][strlen(strUDP)] = '\0';
			checkTokens[0] = 1;
		}*/

		//MB ENERO 2011 para leer siempre del archivo

		if(iniUpdate)
		{
			if (checkTokens[0] == 0) {
			config[0] = (char*) malloc(sizeof(char)*(strlen(strUDP) + 1) );
			strncpy(config[0], strUDP, strlen(strUDP));
			config[0][strlen(strUDP)] = '\0';
			checkTokens[0] = 1;
			}
		}
		else
		{
			config[0] = (char*) malloc(sizeof(char)*(strlen(strUDP) + 1) );
			strncpy(config[0], strUDP, strlen(strUDP));
			config[0][strlen(strUDP)] = '\0';
			checkTokens[0] = 1;
		}

		for (i=0;i<3;i++) {
			//MB enero 2011
			if ( (i == 0) && (iniUpdate == 0))
			{
			//if (checkTokens[configRR[i]] == 0) {
				config[configRR[i]] = (char*) malloc(sizeof(char)*(strlen(strFTP) + 1));
				strncpy(config[configRR[i]], strFTP, strlen(strFTP));
				config[configRR[i]][strlen(strFTP)] = '\0';
				checkTokens[configRR[i]] = 1;
			//}
			}
			else
			{
				if (checkTokens[configRR[i]] == 0) {
				config[configRR[i]] = (char*) malloc(sizeof(char)*(strlen(strFTP) + 1));
				strncpy(config[configRR[i]], strFTP, strlen(strFTP));
				config[configRR[i]][strlen(strFTP)] = '\0';
				checkTokens[configRR[i]] = 1;
				}
			}
		}
	}
	TRACE(DEBUG_CRITICAL, "Despues de parsear SERVERS_FILE\n");
        fflush(NULL);
	// Cogemos por defecto los valores que no venian ni en el INI ni en RTBConfig ni en USER_DEF
	// ni en SERVERS_FILE o que eran invalidos
	for(i=0; i<TOKENS; i++)
	{
		if (checkTokens[i]==1)
			checkTokens[i] = compruebaToken(i);
		if (checkTokens[i]==0)
		{
 
			/*config[i]=(char*) malloc(sizeof(char)*(strlen(defaultTokens[i])+1));
			strcpy(config[i], defaultTokens[i]);
			TRACE(DEBUG_CRITICAL, "config[%i] default --%s--\n", i, config[i]);*/
			
			//BY MB Abril 2009 para leer la hora antigua si config[1] es erroneo.
			//pthread_mutex_lock(&iniFileAccessLock);
			if (i==1 && ((cfgFile = fopen(CONNSTART_FILE, "r")) != NULL))
			{
				
				TRACE(DEBUG_CRITICAL,"Entro en fichero de HoraConexion \n");
				if (readLine(cfgFile, lineBuffer, &lineCounter, NULL)>0)
				{
					TRACE(DEBUG_CRITICAL,"Entro en readLine \n");
					//config[1] = (char *) realloc(config[1], sizeof(char)*(strlen(lineBuffer)));
					config[1] = (char *) malloc(sizeof(char)*(strlen(lineBuffer)));
					strncpy(config[1], lineBuffer, strlen(lineBuffer)-1);
					config[1][strlen(lineBuffer)-1] = '\0';
					hourExist = 1;
					
				}


				TRACE(DEBUG_CRITICAL,"Despues readLine \n");
				fclose(cfgFile);
				TRACE(DEBUG_CRITICAL, "Despues de read line config[%i]=%s\n", i, config[i]);
				
			}
			

			else
			{	
				TRACE(DEBUG_CRITICAL,"Entro en else \n");
				config[i]=(char*) malloc(sizeof(char)*(strlen(defaultTokens[i])+1));
				TRACE(DEBUG_CRITICAL,"Malloc else \n");
				strcpy(config[i], defaultTokens[i]);
				TRACE(DEBUG_CRITICAL, "config[%i] default --%s--\n", i, config[i]);
			}
			//pthread_mutex_unlock(&iniFileAccessLock);
		}
	}
	
	if ((!checkTokens[59]) && (!checkTokens[60]))//MB Septiembre 2011 token 56-57
	{
		free(config[58]);//MB Septiembre 2011 token 55
		config[58]=(char*) malloc(sizeof(char)*(strlen(MSG_DNS_0)+1));//MB Septiembre 2011 token 55
		strcpy(config[58], MSG_DNS_0);//MB Septiembre 2011 token 55
	}
	
	pthread_mutex_lock(&connectedBoxLock);
	if (connectedBox == 0)
	{
		pthread_mutex_unlock(&connectedBoxLock);
	
		if (checkFile(ERRFILE)==1)
		{
			cfgFile = fopen(ERRFILE, "r");
			if (readLine(cfgFile, lineBuffer, &lineCounter, NULL)>0)
			{
				config[52] = (char *) realloc(config[52], sizeof(char)*(strlen(lineBuffer)));//MB Septiembre 2011 token 52
				strncpy(config[52], lineBuffer, strlen(lineBuffer)-1);//MB Septiembre 2011 token 52
				config[52][strlen(lineBuffer)-1] = '\0';//MB Septiembre 2011 token 52
			}
			fclose(cfgFile);
		}
	}
	else pthread_mutex_unlock(&connectedBoxLock);
	
	// Almacenamos en el fichero USER_DEF_FILE los valores nuevos para autentificarse en el servidor (cec "20-06-2005)
	//MB Enero 2011
	if (iniUpdate ||(stat(USER_DEF_FILE, &st)==-1))
	{
	if ((cfgFile = fopen(USER_DEF_FILE, "w+")) != NULL) {
		fprintf(cfgFile, "USUARIO_FTP=%s\n", config[48]);//MB Septiembre 2011 token 45
		CaesarDecrypt(config[49], 1);//MB Septiembre 2011 token 46
		fprintf(cfgFile, "CLAVE_FTP=%s\n", config[49]);//MB Septiembre 2011 token 46
		CaesarCrypt(config[49], 1);//MB Septiembre 2011 token 46
		fflush(cfgFile);
		fsync(fileno(cfgFile));
		fclose(cfgFile);
	}
	}
	
	// Almacenamos en el fichero SERVERS_FILE los valores nuevos de los servidores (cec "22-06-2005").
	quitaCeros(config[0]); //quitamos los ceros de delante de las ips
	quitaCeros(config[configRR[0]]);
	
	//MB Enero 2011
	if (iniUpdate ||(stat(SERVERS_FILE, &st)==-1))
	{
		copyFile(SERVERS_FILE2, SERVERS_FILE);//5.98
		sleep(1);
	if ((cfgFile = fopen(SERVERS_FILE, "w+")) != NULL) {
		fprintf(cfgFile, "FTP=%s\n", config[configRR[0]]);
		fprintf(cfgFile, "UDP=%s\n", config[0]);
		fflush(cfgFile);
		fsync(fileno(cfgFile));
		fclose(cfgFile);
	}
	if(stat(SERVERS_FILE4, &st)==-1)//5.98
		{
			if((cfgFile = fopen(SERVERS_FILE4, "w")))
  			{
        		
    			fprintf(cfgFile, "FTP=213.098.254.172\n");
    			fprintf(cfgFile, "UDP=213.098.254.172\n");
    			TRACE(DEBUG_CRITICAL, "file written\n");
    			fflush(cfgFile);
				fsync(fileno(cfgFile));
    			fclose(cfgFile);
  			}

		}
	if(stat(SERVERS_FILE3, &st)==-1)//5.98
		{
			if((cfgFile = fopen(SERVERS_FILE3, "w")))
  			{
        		
    			fprintf(cfgFile, "FTP=213.098.254.172\n");
    			fprintf(cfgFile, "UDP=213.098.254.172\n");
    			TRACE(DEBUG_CRITICAL, "file written\n");
    			fflush(cfgFile);
				fsync(fileno(cfgFile));
    			fclose(cfgFile);
  			}

		}
	}

	//6.00 Escritura id en terminal
	if (iniUpdate || (stat(IDFILE, &st) == -1))
	{
		strcpy(id, config[4]);
		tmpId = atoi(config[4]);
		TRACE(DEBUG_CRITICAL, "IDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDDD es %d\n", tmpId);
		if (tmpId != 0)
		{
			TRACE(DEBUG_CRITICAL, "IDDDDDDDDDDDDDDDDDDDDDDDDDDDDD ESCRITO es %d\n", tmpId);
			if ((cfgFile = fopen(IDFILE, "w+")) != NULL)
			{
				fprintf(cfgFile, "%s\n", id);
				fflush(cfgFile);
				fsync(fileno(cfgFile));
				fclose(cfgFile);
			}
		}
		else if (tmpId == 0)
		{
			if ((cfgFile = fopen(IDFILE, "r")) != NULL)
			{
				fscanf(cfgFile, "%s", id);
				fclose(cfgFile);
				TRACE(DEBUG_CRITICAL, "IDDDDDDDDDDDDDDDDD ERRONEO  es %d\n", tmpId);
				tmpId = atoi(id);
				TRACE(DEBUG_CRITICAL, "IDDDDDDDDDDDDDDDDD ERRONEO LEO NUEVO es %d\n", tmpId);
				if (tmpId != 0)
				{
					free(config[4]);
					config[4] = (char*)malloc(sizeof(char)*(strlen(id) + 1));
					strncpy(config[4], id, strlen(id));
					config[0][strlen(id)] = '\0';
				}
			}
		}
	}
	
	// Almacenamos en el fichero RTB_CONFIG los valores nuevos de configuracion que se utilizaran
	// para la conexi贸n RTB (cec "12-01-2005").
	quitaCeros(config[59]); //quitamos los ceros de delante de las ips //MB Septiembre 2011 token 56
	quitaCeros(config[60]);//MB Septiembre 2011 token 57
	

	if ((cfgFile = fopen(RTB_CONFIG, "w+")) != NULL) {
		fprintf(cfgFile, "USUARIO_RTB=%s\n", config[54]);//MB Septiembre 2011 token 51
		fprintf(cfgFile, "CLAVE_RTB=%s\n", config[55]);//MB Septiembre 2011 token 52
		fprintf(cfgFile, "TELEFONO=%s\n", config[56]);//MB Septiembre 2011 token 53
		fprintf(cfgFile, "PREFIJO=%s\n", config[57]);//MB Septiembre 2011 token 54
		fprintf(cfgFile, "MODO_DNS=%s\n", config[58]);//MB Septiembre 2011 token 55
		fprintf(cfgFile, "DNS=%s\n", config[59]);//MB Septiembre 2011 token 56
		fprintf(cfgFile, "DNS2=%s\n", config[60]);//MB Septiembre 2011 token 57
		fprintf(cfgFile, "MODO_AUT=%s\n", config[61]);//MB Septiembre 2011 token 58
		fprintf(cfgFile, "CADENA_INIT=%s\n", config[62]);//MB Septiembre 2011 token 59
		fflush(cfgFile);
		fsync(fileno(cfgFile));
		fclose(cfgFile);
	}

	//MB Noviembre 2011

	if (iniUpdate ||(stat(MODEFTP, &st)==-1))
	{
		if ((cfgFile = fopen(MODEFTP, "w+")) != NULL) {
			fprintf(cfgFile, "MODE=%s\n", config[70]);
			fflush(cfgFile);
			fsync(fileno(cfgFile));
			fclose(cfgFile);
		}
		//Marzo 2013
		if((cfgFile = fopen(MODEFTP, "r")) != NULL)
		{
			fscanf(cfgFile, "MODE=%s\n", modeFtpG);
			TRACE(DEBUG_CRITICAL, "El modo FTP inicial file es %s\n", modeFtpG);
			fclose(cfgFile);
		}
		else
		{
			strncpy(modeFtpG, config[70],1);
			TRACE(DEBUG_CRITICAL, "El modo FTP inicial es %s\n", modeFtpG);
		}

	}
	else
	{
		if((cfgFile = fopen(MODEFTP, "r")) != NULL)
		{
			fscanf(cfgFile, "MODE=%s\n", modeFtpG);
			TRACE(DEBUG_CRITICAL, "El modo FTP2 inicial file es %s\n", modeFtpG);
			fclose(cfgFile);
		}
		else
		{
			strncpy(modeFtpG, config[70],1);
			TRACE(DEBUG_CRITICAL, "El modo FTP2 inicial es %s\n", modeFtpG);
		}

	}

	if (connectedBox == 2) configuraEnlacePPP(config[54], config[55], config[59], config[60], config[61], config[58]);//MB Septiembre 2011 token 51-52-56-57-58-55
	//escribo los archivos de configuracion necesarios
	
	return error;
}
