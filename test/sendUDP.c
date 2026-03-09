#include <sys/socket.h>
#include <sys/types.h>
#include <netdb.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CONFIG_FILE "UDPtester.cnf"

char message[100];
char boxIP[] = "10.95.98.60";///< Valor por defecto el de mi caja
int port = 6776;///< Varlor por defecto el puerto especificado
char boxID[] = "329962";///< Valor por defecto el del MY.INI de mi caja YuXing
typedef enum
{
	BOX_IP,
	PORT,
	RECIPIENT_ID,
	N_VARS
}tVariables;

char *cadenasVariables[] = {"BOX_IP", "PORT", "RECIPIENT_ID"};

int readConfigFile();
int compoundMessage(int, char**);

int main(int argc, char *argv[])
{
	int sd, error = 0;
	struct sockaddr_in localAddr, remoteAddr;
	struct hostent *Caja;
	
	printf("Mensaje compuesto: %s\n", message);
	
	if(argc<=1)
	{
		printf("Uso:\n\tsendUDP [parametros]\n\tparametros = lista de parametros a enviar en el mensaje, separados por espacios\n");
	}

	if(readConfigFile()==0)
	{
		printf("Error en el fichero de configuracion: algunas variables pueden tener valores por defecto.\n");
	}
	
	if(compoundMessage(argc,argv)==1)
	{
		return 2;
	}
	
	Caja = gethostbyname(boxIP);
	
	if ((sd = socket(AF_INET, SOCK_DGRAM, 0))==-1)
	{
		printf("Error al crear el socket.\n");
		return 1;
	}
	
	localAddr.sin_family = AF_INET;
	localAddr.sin_addr.s_addr = htonl(INADDR_ANY);
	localAddr.sin_port = htons(INADDR_ANY);
	
	remoteAddr.sin_family = Caja->h_addrtype;
	remoteAddr.sin_port = htons(port);
	remoteAddr.sin_addr.s_addr = ((struct in_addr*)(Caja->h_addr))->s_addr;
	
	bind(sd, (struct sockaddr*)&localAddr, sizeof(localAddr));
	
	if ((error=sendto(sd, message, sizeof(message), 0, (struct sockaddr*)&remoteAddr, sizeof(remoteAddr)))==sizeof(message))
	{
		printf("Mensaje enviado: %s\n", message);
		return 0;
	}
	else if(error=-1)
	{
		printf("Error: mensaje no enviado.\n");
		return 1;
	}
	else
	{
		printf("Error: parece que el mensaje no se ha podido enviar correctamente.\n");
		return 1;
	}
}//fin funcion main

int compoundMessage(int argc, char *argv[])
{
	int i;
	
	sprintf(message,boxID);
	
	if (argc<=1)
	{
		return 1;
	}
	
	for(i=1;i<argc;i++)
	{
		strcat(message,"#");
		strcat(message,argv[i]);
	}//fin for(i=1...)
	
	return 0;
}//fin funcion compoundMessage

int readVar(char *linea)
{
	int ind;
	
	for (ind=0;ind<N_VARS;ind++)
	{
		printf("cadenasVariables[%d] = %s\n",ind, cadenasVariables[ind]);
		if(strstr(linea,cadenasVariables[ind])!=NULL)
		{
			char *nombreVar = cadenasVariables[ind];
			char *valorVar;
			
			printf("Variable %s reconocida en la cadena %s con ind=%d. Buscando valor.\n", nombreVar,linea,ind);
			
			if(strtok(linea,"=")==NULL)
			{
				printf("Error: formato de variable incorrecto (símbolo \"=\" no encontrado.");
				return 1;
			}
			
			if ((valorVar=strtok(NULL,";"))==NULL)
			{
				printf("Error: valor de la variable no encontrado.\n");
				return 1;
			}
			
			printf("Valor de %s encontrado: %s\n", nombreVar, valorVar);
			
			switch(ind)
			{
				case BOX_IP:
					strcpy(boxIP,valorVar);
					printf("Variable boxID inicializada al valor %s\n", boxIP);
					return 0;
				case PORT:
					port = atoi(valorVar);
					printf("Variable port inicializada al valor %d\n", port);
					return 0;
				case RECIPIENT_ID:
					strcpy(boxID,valorVar);
					printf("Variable boxID inicializada al valor %s\n", boxID);
					return 0;
				default:
					printf("Error: Variable leída no reconocida.\n");
					return 1;
			}//fin switch(i)
		}//fin if(strCmp...)
		else
		{
			printf("Variable %s no encontrada en la linea %sSe sigue buscando.\n",cadenasVariables[ind],linea);
		}
	}//fin for (i=0...)
	
	printf("Error: Variable de configuracion no reconocida.\n");
	return 1;
}//fin funcion readVar

int readConfigFile()
{
	char buffer[100];
	int errorCode = 0;
	
	FILE *cfgFile = fopen(CONFIG_FILE, "r");
	
	if (cfgFile!=NULL)
	{
		printf("Fichero abierto.\n");

		while(fgets(buffer, 100, cfgFile)!=NULL)
		{
			printf("Leída linea: %s\n", buffer);

			if((buffer[0]!='#')&&(buffer[0]!='\n'))
			{
				if(readVar(buffer)==1)
				{
					errorCode = 1;
				}
			}
		}
	}
	else
	{
		printf("Error: no se ha podido abrir el fichero de configuración: %s\n", CONFIG_FILE);
	}
	
	return errorCode;
}//fin funcion readConfigFile
