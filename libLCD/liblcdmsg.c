/*! \file liblcdmsg.c
 *  \brief 
 *
 *  Detailed description should go here
 *
 */

#include <stdlib.h>
#include <time.h>
#include <errno.h>
#include <sys/time.h>
#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <signal.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <math.h>
#include <sys/stat.h>
#include "liblcd.h"
#include "liblcdmsg.h"
//FIXME --- SOLO DE MOMENTO PARA PRUEBAS, SI NO ES NECESARIO LUGO QUITAR
#include "../ppp.h"
#include <pthread.h>
#include <stdlib.h>
//MB Noviembre 2011
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include "../libFTP/ftplib.h"
#include "logs.h"
#include "HiloIP.h"
#include "yxapi.h"

#include <stdarg.h>
#include <string.h>
#include <ctype.h>

#ifdef YUXING
#ifndef HYBROAD

#include <ystimer.h>
#endif

#include <net/if.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <bits/types.h>
#include <linux/types.h>

#endif
int iniUpt = 1;
int control = 0;
int rtb = 0;//MB Marzo 2011
int autoinst = 0;//MB Febrero 2012
extern volatile int dirEstatico, connectedBox3G, connectedBox, connectedWifi;
extern char modeFtpG[2];//Marzo 2013

/*! \def MIN(a, b)
 *  \brief Min function
 *  \param a First number to be compared
 *  \param b Second number to be compared
 *
 *  Returns the min value between a and b.
 *
 */
#ifndef MIN
#define MIN(a, b) a < b ? a : b
#endif

#define WRITE_DISK_INFO_TEMP_FILE_COMMAND "df /root > "HDINFOFILE//5.98
#define HDINFOFILE	HDMP"CNF/HDinfo"

int existsFile(char *fileName)
{
	struct stat st;
	
	if (stat(fileName, &st)==0) if (st.st_size>0) return 1;
	return 0;
}

int cpFile(char *file1, char *file2)
{
	int c, ret = 1;
	FILE *f1, *f2;
	
	if ((f1=fopen(file1, "r"))!=NULL)
	{
	 	if ((f2=fopen(file2, "w"))!=NULL)
	 	{
	  		while ((c = getc(f1)) != EOF) putc(c, f2);
	  		fsync(fileno(f2));
	  		fclose(f2);
	  		ret = 0;
	 	}
	 	fclose(f1);
	}
	return ret;
}

/*! \fn static int isIPValid(char *ip)
 *  \brief
 *  \param ip
 *
 *  Detailed description should go here
 *
 *  Return values:
 *    - 0 Ok
 *    - -1 Invalid param
 *
 */
static int isValidIP(char *ip)
{
  int retVal = 0;
  char strTmp[LCD_ROWS + 1];

  if(ip)
  {
    strncpy(strTmp, ip, MIN(LCD_ROWS + 1, safeStrLen(ip)));
    strtok(strTmp, ".");
    if(atoi(strTmp) > 255)
      retVal++;
    while(strtok(NULL, "."))
      if(atoi(strTmp) > 255)
        retVal++;
  }
  else
    retVal = -1;

  TRACE(DEBUG_TRACE, "isValidIP(): retVal = %d\n", retVal);

  return retVal;
}

/*! \fn static int trimZeroes(char *strIP)
 *  \brief Trims zeroes in a string with a IP address
 *  \param strIP
 *
 *  Trims not significative zeroes in a str with a IP address.
 *
 *  For example: 001.010.100.000 whould be transformed into 1.10.100.0
 *
 *  Return value: This functio returns the length of the string after be trimmed
 *
 *  \note Double dot will remain unaltered. For example: 100.000..009 will became 100.0..9
 *
 *  \note '\0' will be inserted at the end of the string
 *
 */
static int trimZeroes(char *strIP)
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

  if(nState == 2)
    strIP[j++] = '0';

  strIP[j] = '\0';

  return j;
}

/*long int bin(int num)
{
  long int bin;
  char valor[8];
  char *finalPtr;

  //while (num != 0)
  //{
   // itoa(num, bin, 2);
   // num = num /2;
  //}
  sprintf(valor, "%d", num); 
  TRACE(DEBUG_CRITICAL, "Valor a pasar: %s\n", valor);
  bin = strtol(valor, &finalPtr, 2);
  TRACE(DEBUG_CRITICAL, "Calculo del binario: %ld\n ", bin);
  return bin;
} 


void bin(int num, char *ret)
{
  int res = 0;
  int k = 0, n = 0;
  char tmp[33];

  //TRACE(DEBUG_CRITICAL, "Valor a pasar: %d\n", num); 

  do
  {
    res = num % 2;
    num = num / 2;
    tmp[k++] = res + '0';
  }
  while(num > 0);

  while (k >= 0)
    ret[n++] = tmp[--k];
  ret[n-1] = 0;

  //TRACE(DEBUG_CRITICAL, "Retorno: %s\n", ret);
}

void charToBin(char *dato, char * res)
{
  int ip[4];
  char b[33];

  sscanf(dato, "%d.%d.%d.%d", &ip[0], &ip[1], &ip[2], &ip[3]);
  //sprintf(res, "%d%d%d%d", bin(ip[0]), bin(ip[1]), bin(ip[2]), bin(ip[3]));
  bin(ip[0], b);
  strcat(res, b);
  bin(ip[1], b);
  strcat(res, b);
  bin(ip[2], b);
  strcat(res, b);
  bin(ip[3], b);
  strcat(res, b);
  TRACE(DEBUG_CRITICAL, "Binarios: %s\n ", res);
}

char *getBufferAsBinaryString(void *in)
{
	int pos=0, i = 31;
	char result;
	char bitstring[256];
	memset(bitstring, 0, 256);
	unsigned int *input= (unsigned int *)in;
	for(i;i>=0;i--)
	{
		if (((*input >> i) & 1)) result = '1';
		else result = '0';
		bitstring[pos] = result;
		if ((i>0) && ((i)%4)==0)
		{
			pos++;
			bitstring[pos] = ' ';
		}
		pos++;
	}
	return bitstring;
}
*/

int sameSubnet(char *ip, char *mascara, char *gw)
{
  int auxIP1, auxIP2, auxIP3, auxIP4;
  int auxMask1, auxMask2, auxMask3, auxMask4;
  int auxGW1,auxGW2, auxGW3, auxGW4;
  u_int8_t mask[4], IP[4], GW[4];

  //MB Marzo 2011
  if (strcmp(ip, gw)==0)
  {
	  TRACE(DEBUG_CRITICAL, "IGUALES IP: %s, GW: %s\n", ip, gw);
	  return 1;
  }

  TRACE(DEBUG_CRITICAL, "IP: %s, GW: %s, mask: %s\n", ip, gw, mascara);


  //TRACE(DEBUG_CRITICAL, "IP: %s, GW: %s, mask: %s", ip, gw, mascara);

  sscanf(ip, "%d.%d.%d.%d", &auxIP1, &auxIP2, &auxIP3, &auxIP4);
  IP[0] = auxIP1;
  IP[1] = auxIP2;
  IP[2] = auxIP3;
  IP[3] = auxIP4;

  sscanf(mascara, "%d.%d.%d.%d", &auxMask1, &auxMask2, &auxMask3, &auxMask4);
  mask[0] = auxMask1;
  mask[1] = auxMask2;
  mask[2] = auxMask3;
  mask[3] = auxMask4;

  sscanf(gw, "%d.%d.%d.%d", &auxGW1, &auxGW2, &auxGW3, &auxGW4);
  GW[0] = auxGW1;
  GW[1] = auxGW2;
  GW[2] = auxGW3;
  GW[3] = auxGW4;

  //TRACE(DEBUG_CRITICAL, "%x, %x, %x, %x, %x, %d\n", IP[3], mask[3], GW[3], IP[3] & mask[3], GW[3] & mask[3], (IP[3] & mask[3]) != (GW[3] & mask[3]) );

  //MB Marzo 2011
  if( ((IP[3] & mask[3]) == (GW[3] & mask[3])) &&
      ((IP[2] & mask[2]) == (GW[2] & mask[2])) &&
      ((IP[1] & mask[1]) == (GW[1] & mask[1])) &&
      ((IP[0] & mask[0]) == (GW[0] & mask[0])) )
  {
	  TRACE(DEBUG_CRITICAL, "ESTAN EN LA MISMA RED\n");
	  if( ((IP[3] & mask[3]) == IP[3]) && ((IP[2] & mask[2]) == IP[2]) && ((IP[1] & mask[1]) == IP[1]) && ((IP[0] & mask[0]) == IP[0]) )
	  {
		   TRACE(DEBUG_CRITICAL, "IGUALES IP Y RED\n");
			return 2;
	  }

	  if( (GW[3] == (GW[3] & mask[3])) && (GW[2] == (GW[2] & mask[2])) && (GW[1] == (GW[1] & mask[1])) && (GW[0]== (GW[0] & mask[0])))
	  {
			TRACE(DEBUG_CRITICAL, "IGUALES GW Y RED\n");
			return 3;

	  }

	  if( ((IP[3] || mask[3]) == IP[3]) && ((IP[2] || mask[2]) == IP[2]) && ((IP[1] || mask[1]) == IP[1]) && ((IP[0] || mask[0]) == IP[0]) )
	  {
		   TRACE(DEBUG_CRITICAL, "IGUALES IP Y DIFUSION\n");
			return 4;
	  }

	  if( (GW[3] == (GW[3] || mask[3])) && (GW[2] == (GW[2] || mask[2])) && (GW[1] == (GW[1] || mask[1])) && (GW[0]== (GW[0] || mask[0])))
	  {
			 TRACE(DEBUG_CRITICAL, "IGUALES GW Y DIFUSION\n");
			return 5;

	  }

  }
  else
  {
	  TRACE(DEBUG_CRITICAL, "ESTAN EN DISTINTA RED\n");
	  return 6;
  }



  /*if( ((IP[3] & mask[3]) != (GW[3] & mask[3])) ||
      ((IP[2] & mask[2]) != (GW[2] & mask[2])) ||
      ((IP[1] & mask[1]) != (GW[1] & mask[1])) ||
      ((IP[0] & mask[0]) != (GW[0] & mask[0])) )*///MB Marzo 2011
    return 0;
  /*else
    return 1;*/
}

/*! \fn static int checkIPAddr(char *ip, char *mask, int gw, char *dns1, char *dns2)
 *  \brief
 *  \param ip
 *  \param mask
 *  \param gw
 *  \param dns1
 *  \param dns2
 *
 *  Detailed description should go here
 *
 *  \note Return values are a a bitmask
 *
 *  Return values:
 *    - 0 Parameters are OK
 *    - 0x01 Invalid IP address
 *    - 0x02 Invalid Mask
 *    - 0x04 Invalid default gateway address
 *    - 0x08 Invalid DNS1 address
 *    - 0x10 Invalid DNS2 address
 *    - 0x20 IP address, mask and default gw address are not coherent
 *    - 0x40 IP address and mask are not coherent
 *    - 0x80 GW address and mask are not coherent
 *
 */

#ifdef YUXING
int checkIPAddrNetmask(char *ip, char *ipMask, int mask, char *gw, char *dns1, char *dns2)
{
  int retVal = 0;
  struct in_addr myIP, myGw, myDns1, myDns2;
  unsigned long nMask;
  //char resIP[33];
  //char resGW[33];

  if(ip)
  {
        trimZeroes(ip);
    //TRACE(DEBUG_CRITICAL, "checkIPAddr(): ip = %s\n", ip);
    if(!inet_aton(ip, &myIP) || isValidIP(ip)) retVal |= 0x01;
    //TRACE(DEBUG_CRITICAL, "checkIPAddr(): myIP = %s\n", inet_ntoa(myIP));
  }

  if(gw)
  {
        trimZeroes(gw);
    //TRACE(DEBUG_CRITICAL, "checkIPAddr(): gw = %s\n", gw);
    if(!inet_aton(gw, &myGw) || isValidIP(gw)) retVal |= 0x02;
    //TRACE(DEBUG_CRITICAL, "checkIPAddr(): myGw = %s\n", inet_ntoa(myGw));
  }

  if(dns1)
  {
        trimZeroes(dns1);
    TRACE(DEBUG_CRITICAL, "checkIPAddr(): dns1 = %s\n", dns1);
    if(!inet_aton(dns1, &myDns1) || isValidIP(dns1)) retVal |= 0x08;
  }

  if(dns2)
  {
        trimZeroes(dns2);
    TRACE(DEBUG_CRITICAL, "checkIPAddr(): dns2 = %s\n", dns2);
    if(!inet_aton(dns2, &myDns2) || isValidIP(dns2)) retVal |= 0x10;
  }

  //nMask = (unsigned long)ceil((exp(log(2) * mask) - 1)); //Modificada la instrucción para arreglar el error de
  //TRACE(DEBUG_CRITICAL, "checkIPAddr(): mask: %d\n", mask);
  nMask = (unsigned long)(pow(2, mask) - 1);   //cálculo del valor decimal de la máscara (cec 20/01/05)
  //TRACE(DEBUG_CRITICAL, "checkIPAddr(): nMask1: %ld\n", nMask);
  if(ip && nMask != 0)
    if(!(myIP.s_addr & nMask))
    {
      TRACE(DEBUG_CRITICAL, "checkIPAddr(): IP && Mask is 0\n");
      retVal |= 0x40;
    }
    //TRACE(DEBUG_CRITICAL, "checkIPAddr(): myIP despues del AND con mask = %s\n", inet_ntoa(myIP));

  if(gw && nMask != 0)
    if(!(myGw.s_addr & nMask))
    {
      TRACE(DEBUG_CRITICAL, "checkIPAddr(): GW && Mask is 0\n");
      retVal |= 0x80;
    }
  //TRACE(DEBUG_CRITICAL, "checkIPAddr(): mask: %d\n", mask);
  nMask = nMask * (unsigned long)ceil((exp(log(2) * (32 - mask))));
  //TRACE(DEBUG_CRITICAL, "checkIPAddr(): nMask2: %ld\n", nMask);
  if(ip && gw)
    TRACE(DEBUG_CRITICAL, "checkIPAddr(): Valor de IP = %s, valor de Gw = %s\n", ip, gw);
    if(!(retVal & 0x03))
    //  TRACE(DEBUG_CRITICAL, "checkIPAddr(): Valor de myIP = %s, valor de myGw = %s\n", inet_ntoa(myIP), inet_ntoa(myGw));
    //  TRACE(DEBUG_CRITICAL, "checkIPAddr(): Valor de myIP = %u, valor de myGw = %u\n", (uint32_t)myIP.s_addr,(uint32_t) myGw.s_addr);
    //  TRACE(DEBUG_CRITICAL, "checkIPAddr(): BinaryIP = %s, BinaryGw = %s\n", getBufferAsBinaryString(&ip), getBufferAsBinaryString(&gw));
    //  charToBin(ip, resIP);
    //  charToBin(gw, resGW);
    //  TRACE(DEBUG_CRITICAL, "BinarioIP: %s, BinarioGW: %s\n", resIP, resGW);
      if(!sameSubnet(ip, ipMask, gw))
      {
        TRACE(DEBUG_CRITICAL, "checkIPAddr(): IP and GW are not in the same network\n");
        retVal |= 0x20;
      }

  return retVal;
}
#endif

int checkIPAddr(char *ip, int mask, char *gw, char *dns1, char *dns2)
{
  int retVal = 0;
  struct in_addr myIP, myGw, myDns1, myDns2;
  unsigned long nMask;
  //char resIP[33];
  //char resGW[33];
  
  if(ip)
  {
  	trimZeroes(ip);
    //TRACE(DEBUG_CRITICAL, "checkIPAddr(): ip = %s\n", ip);
    if(!inet_aton(ip, &myIP) || isValidIP(ip)) retVal |= 0x01;
    //TRACE(DEBUG_CRITICAL, "checkIPAddr(): myIP = %s\n", inet_ntoa(myIP));
  }

  if(gw)
  {
  	trimZeroes(gw);
    //TRACE(DEBUG_CRITICAL, "checkIPAddr(): gw = %s\n", gw);
    if(!inet_aton(gw, &myGw) || isValidIP(gw)) retVal |= 0x02;
    //TRACE(DEBUG_CRITICAL, "checkIPAddr(): myGw = %s\n", inet_ntoa(myGw));
  }

  if(dns1)
  {
  	trimZeroes(dns1);
    TRACE(DEBUG_CRITICAL, "checkIPAddr(): dns1 = %s\n", dns1);
    if(!inet_aton(dns1, &myDns1) || isValidIP(dns1)) retVal |= 0x08;
  }

  if(dns2)
  {
  	trimZeroes(dns2);
    TRACE(DEBUG_CRITICAL, "checkIPAddr(): dns2 = %s\n", dns2);
    if(!inet_aton(dns2, &myDns2) || isValidIP(dns2)) retVal |= 0x10;
  }

  //nMask = (unsigned long)ceil((exp(log(2) * mask) - 1)); //Modificada la instrucción para arreglar el error de
  //TRACE(DEBUG_CRITICAL, "checkIPAddr(): mask: %d\n", mask);
  nMask = (unsigned long)(pow(2, mask) - 1);   //cálculo del valor decimal de la máscara (cec 20/01/05)
  //TRACE(DEBUG_CRITICAL, "checkIPAddr(): nMask1: %ld\n", nMask);
  if(ip && nMask != 0)
    if(!(myIP.s_addr & nMask))
    {
      TRACE(DEBUG_CRITICAL, "checkIPAddr(): IP && Mask is 0\n");
      retVal |= 0x40;
    }
    //TRACE(DEBUG_CRITICAL, "checkIPAddr(): myIP despues del AND con mask = %s\n", inet_ntoa(myIP));

  if(gw && nMask != 0)
    if(!(myGw.s_addr & nMask))
    {
      TRACE(DEBUG_CRITICAL, "checkIPAddr(): GW && Mask is 0\n");
      retVal |= 0x80;
    }
  //TRACE(DEBUG_CRITICAL, "checkIPAddr(): mask: %d\n", mask);
  nMask = nMask * (unsigned long)ceil((exp(log(2) * (32 - mask))));
  //TRACE(DEBUG_CRITICAL, "checkIPAddr(): nMask2: %ld\n", nMask);
  if(ip && gw)
    TRACE(DEBUG_CRITICAL, "checkIPAddr(): Valor de IP = %s, valor de Gw = %s\n", ip, gw);
    if(!(retVal & 0x03))
    //  TRACE(DEBUG_CRITICAL, "checkIPAddr(): Valor de myIP = %s, valor de myGw = %s\n", inet_ntoa(myIP), inet_ntoa(myGw));
    //  TRACE(DEBUG_CRITICAL, "checkIPAddr(): Valor de myIP = %u, valor de myGw = %u\n", (uint32_t)myIP.s_addr,(uint32_t) myGw.s_addr);
    //  TRACE(DEBUG_CRITICAL, "checkIPAddr(): BinaryIP = %s, BinaryGw = %s\n", getBufferAsBinaryString(&ip), getBufferAsBinaryString(&gw));
    //  charToBin(ip, resIP);
    //  charToBin(gw, resGW);
    //  TRACE(DEBUG_CRITICAL, "BinarioIP: %s, BinarioGW: %s\n", resIP, resGW);
//#ifdef NETGEM
      TRACE(DEBUG_CRITICAL, "checkIPAddr(): myIP.s_addr & nMask = %lu, myGw.s_addr & nMask = %lu\n", myIP.s_addr & nMask, myGw.s_addr & nMask);
      if((myIP.s_addr & nMask) != (myGw.s_addr & nMask))
//#endif
//#ifdef YUXING
 //     if(!sameSubnet(ip, ipMask, gw))
//#endif
      {
        TRACE(DEBUG_CRITICAL, "checkIPAddr(): IP and GW are not in the same network\n");
        retVal |= 0x20;
      }

  return retVal;
}

/*! \fn static char getControlCode(long int number)
 *  \brief
 *  \param number
 *
 *  Detailed description goes here
 *
 */
static char getControlCode(long int number)
{
  char codes[] = {'T', 'R', 'W', 'A', 'G', 'M', 'Y', 'F', 'P', 'D', 'X', 'B', 'N', 'J', 'Z', 'S', 'Q', 'V', 'H', 'L', 'C', 'K', 'E'};
  return codes[number%23];
}

/*! \fn static void run(char **argv)
 *  \brief
 *  \param argv
 *
 *  Detailed description should go here
 *
 */
//static void run(char **argv)
//{
//  pid_t pid;
//    
//  pid = fork();
//  if (pid < 0)
//  {
//    perror("fork");
//    return;
//  }
//  if (pid == 0)
//  {
//    /* FIXME : Close all open fds except 0,1,2 */
//    execv(argv[0], argv);
//  }
//  else
//  {
//    waitpid(pid, NULL, 0);
//    return;
//  }
//}

/*Funcion de lectura de una linea de un fichero*/

int leeLinea(FILE *filePtr, char *buff, int *lineCounter, char *fakeRead)
{
	int chr;
	int  count = 0;
	
	
	if (fakeRead==NULL)
	{
	 memset(buff, '\0', 128);
	
	 do
	 {
	  chr = fgetc(filePtr);

	  if (count < 128)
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
	 strncpy(buff, fakeRead, 128);
	 count = strlen(buff);
   	}
		
	return count;
}

int compruebaRed()
{
	FILE *fp;
	int ethState = 0, lineCounter = 0;
	char lineBuffer[128];

//#ifdef YUXING
//	char *cmd[] = {"/bin/sh", "-c", "ifconfig > /root/CNF/netState", NULL};
//#endif
	
	/*run(cmd);*/
	char buf[128];
    snprintf(buf, 128, "ifconfig > /root/CNF/netState");
	if(yos_systemcall_runSystemCMD(buf,NULL)==0)
	{


#ifdef YUXING
	  if ((fp=fopen("/root/CNF/netState", "r"))!=NULL)
#endif
	{
	  while(leeLinea(fp, lineBuffer, &lineCounter, NULL)>0)
	  {
	    if ((strstr(lineBuffer, "eth0"))!=NULL)
	    {
	      ethState = 1;
	      break;	  
	    }
	  }
	  fclose(fp);

	  
#ifdef YUXING
	  remove("/root/CNF/netState");
#endif

	}
	}
	return ethState;
}

#ifdef YUXING
int dhcpCompletado(void)
{
  //FILE *aux;
  struct ifconf iconf;
  struct ifreq *interfaces;
  struct sockaddr ip;
  //struct in_addr ipaddr;
  char buf[sizeof(struct ifreq)*20];
  int fd, i = 0;

  //aux = fopen(PPP_SIGNAL_CONNECTED, "r");
  //if(aux){
  //  fclose(aux);
  iconf.ifc_len = sizeof(struct ifreq)*20;
  iconf.ifc_buf = buf;
  if((fd = socket(AF_INET, SOCK_DGRAM, 0)) == -1){
    printf("dhcpCompletado():Error al abrir el socket\n");
    return 1; //ante la duda...
  }
  if(ioctl(fd, SIOCGIFCONF, &iconf) < 0){
    printf("dhcpCompletado():Error al hacer el ioctl\n");
    close(fd);
    return 1;
  }
  if(iconf.ifc_len == sizeof(struct ifreq)*20){
    printf("dhcpCompletado():Buffer insuficiente\n");
    return 1;
  }
  interfaces = iconf.ifc_req;
  for(i = 0; i < iconf.ifc_len/sizeof(struct ifreq); i++){
    if(strcmp(interfaces->ifr_name, "eth0") == 0){
      ip = interfaces->ifr_addr;
      /*memset(&ipaddr, 0, sizeof(struct in_addr));
      ipaddr.s_addr = ((unsigned char)(ip.sa_data[5] << 24) ) |
	((unsigned char)(ip.sa_data[4] << 16)) |
	((unsigned char)(ip.sa_data[3] << 8)) |
	((unsigned char)(ip.sa_data[2]));*/
      
      
      //printf("Direccion IP: %s\n", inet_ntoa(ipaddr));
      //printf("Direccion IP: %s\n", inet_ntoa(ip));
      
      close(fd);
      return 1;
    }
    interfaces++;
  }
  close(fd);
  return 0;
}

#endif

/*! \fn static void network_dhcp()
 *  \brief
 *
 *  Detailed description should go here
 *
 */
static void network_dhcp()
{

#ifdef YUXING
  //char *argv[] = {"/sbin/dhcpcd", "-h", "hybroad-620030", NULL};
  int timeouts = 0;
  char buf[128];
  snprintf(buf, 128, "dhcpcd -h hybroad-620030 -t 40");//5.99Q
  if(yos_systemcall_runSystemCMD(buf,NULL)==0)
  {

  //system("/bin/dhcpcd -d -l 86400 eth0 &");
  //Prueba para mandar nombre de equipo y fijar leasetime como el del servidor MB Noviembre 2009
  // run(argv);
   //system("dhcpcd -h yuxing-620030 &");
  do{
    timeouts++;
    TRACE(DEBUG_CRITICAL, "Configurando red, timeout %d\n", timeouts);
    sleep(1);
  }while(!dhcpCompletado() && timeouts < 5);
  }
  
#endif

  
}

/*! \fn static void network_manual(char *me, char *mask, char *gw, char *ns1, char *domain)
 *  \brief
 *  \param me
 *  \param mask
 *  \param gw
 *  \param ns1
 *  \param domain
 *
 *  Detailed description should go here
 *
 */
static void network_manual(char *me, char *mask, char *gw, char *ns1, char *domain)
{
  char ifconfig_cmd[512];
  /*char *ifconfig_argv[] = {"/bin/sh", "-c", ifconfig_cmd, NULL};*/
  //char *ifconfig_argv[] = {ifconfig_cmd};
  char routedown_cmd[512];
  /*char *route_down[] = {"/bin/sh", "-c", routedown_cmd, NULL};*/
  //char *route_down[] = {routedown_cmd};
  char routeup_cmd[512];
 /* char *route_up[] = {"/bin/sh", "-c", routeup_cmd, NULL};*/
   //char *route_up[] = {routeup_cmd};
  char route_cmd[512];
 /* char *route_argv[] = {"/bin/sh", "-c", route_cmd, NULL};*/
   //char *route_argv[] = {route_cmd};
  FILE *f;
  
  
  snprintf(ifconfig_cmd, sizeof(ifconfig_cmd), "ifconfig eth0 %s netmask %s", me, mask);
  TRACE(DEBUG_CRITICAL, "\n\n->%s\n\n", ifconfig_cmd);
  //run(ifconfig_argv);
  yos_systemcall_runSystemCMD(ifconfig_cmd,NULL);
  snprintf(routedown_cmd, sizeof(routedown_cmd), "ifconfig eth0 down");
  //TRACE(DEBUG_CRITICAL, "\n\n->%s\n\n", route_down[2]);
  //run(route_down);
  yos_systemcall_runSystemCMD(routedown_cmd,NULL);
  snprintf(routeup_cmd, sizeof(routeup_cmd), "ifconfig eth0 up");
  //TRACE(DEBUG_CRITICAL, "\n\n->%s\n\n", route_up[2]);
  //run(route_up);
  yos_systemcall_runSystemCMD(routeup_cmd,NULL);
  snprintf(route_cmd, sizeof(route_cmd), "route add -net 0.0.0.0 gw %s eth0", gw);
  TRACE(DEBUG_CRITICAL, "\n\n->%s\n\n", route_cmd);
  //run(route_argv);
  yos_systemcall_runSystemCMD(route_cmd,NULL);


#ifdef YUXING
  f = fopen("/etc/resolv.conf.sv", "w");
#endif


  if (f)
  {
    fprintf(f, "nameserver %s\nsearch %s\n", ns1, domain);
    fflush(f);
    fsync(fileno(f));
    fclose(f);
  }
}

/*! \fn int registerMenuConfig(int keypad, char *strReg1, int nReg1, char *strReg2, int nReg2)
 *  \brief
 *  \param keypad
 *  \param strReg1
 *  \param nReg2
 *  \param strReg2
 *  \param nReg2
 *
 *  Detailed description should go here
 *
 */
//int registerMenuConfig(int keypad, char *strReg1, int nReg1, char *strReg2, int nReg2)
int registerMenuConfig(int keypad, char *strReg1, int nReg1, char *strReg2, int nReg2, char *strNserie, char *strIdService)
{
  char buf[41];
  char reg1[7];
  char reg21[5];
  char reg22[6];
  char reg23[6];
  char serieLcd[30];
  char servicioLcd[30];
  int bExit = 0;
  int nRet = 0;

  while(!bExit)
  {
    //Poner SN si ya esta en archivo 5.99M   AQUI DIA 24 DE NOVIEMBRE
	  TRACE(DEBUG_CRITICAL, "strlen de serie %d\n", strlen(strNserie));
    if ((strlen(strNserie)==6) && (strcmp(strNserie, "SC0000")!= 0))
	{
		bzero(serieLcd, 30);
		sprintf(serieLcd, "                 %s     ", strNserie);
		showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
		showMessage(-1, 0, MSG_INST_1, MSG_LIST_INFO_7, 2, 7);
        strncpy(strReg1, strNserie, safeStrLen(strNserie));
		nRet = showMessage(keypad, 1, MSG_INST_2, serieLcd, 3, 4);
		switch(nRet)
		{
		  case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
			
			  bExit = -1;
			  break;
		  case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
		  case 0:
			bExit = -1;
			break;
		}
	}
	else
	{
		
		showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
		showMessage(-1, 0, MSG_INST_1, MSG_LIST_INFO_7, 2, 7);//5.99M
		showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
	
		nRet = showMessageExt(keypad, -1, MSG_REG1_0, MSG_REG1_1, 4, buf, 41, 3, 4);
    switch(nRet)
    {
      case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
        /*strncpy(reg1, &buf[0], 6);*/
		strncpy(reg1, &buf[16], 6);
        reg1[6] = '\0';
		TRACE(DEBUG_CRITICAL, "numero de serie %s\n", reg1);
        /*if(getControlCode(atoi(reg1)) == buf[7])*/
		if(getControlCode(atoi(reg1)) == buf[23])
        {
          if(strReg1)
          {
            memset(strReg1, 0, nReg1);
            strncpy(strReg1, reg1, MIN(nReg1, safeStrLen(reg1)));
			strNserie[7] = '\0';
			strncpy(strNserie, reg1, strlen(reg1));
			TRACE(DEBUG_CRITICAL, "numero de serie strNserie %s\n", strNserie);
          }
          bExit = -1;
        }
        else
		{
		  showMessage(-1, 0, " ", " " , 2, 7);//5.99M
          showMessage(keypad, -1, MSG_BADNUMREG_0, MSG_TECLA_CONF, 3, 4);
		}
        break;
      case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
      case 0:
        bExit = -1;
        break;
    }
	}
  }

  bExit = nRet == KEY_MENU ? -1 : 0;//febrero 2013 cambio KEY_PAUSE por KEY_MENU

  while(!bExit)
  {
	  //5.99M
	  TRACE(DEBUG_CRITICAL, "strlen de idservicio %d\n", strlen(strIdService));
	  //TRACE(DEBUG_CRITICAL, "strlen de strIdService %s\n", strIdService);
	 if (((strlen(strIdService)>=8)&&(strlen(strIdService)<=13)) && (strcmp(strIdService, "SC0000")!= 0))
	{
		bzero(servicioLcd, 30);
		sprintf(servicioLcd, "         %s              ", strIdService);
        strncpy(strReg2, strIdService, safeStrLen(strIdService));
		showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
		nRet = showMessage(keypad, 1, MSG_INST_3, servicioLcd, 3, 4);
		switch(nRet)
		{
		  case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
			
			  bExit = -1;
			  break;
		  case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
		  case 0:
			bExit = -1;
			break;
		}
	}
	else
	{
		
		showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
		showMessage(-1, 0, MSG_INST_1, MSG_LIST_INFO_7, 2, 7);//5.99M
		showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
		
		nRet = showMessageExt(keypad, -1, MSG_INST_3, MSG_REG2_1, 4, buf, 41, 3, 4);
		switch(nRet)
		{
		  case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
			bzero(reg21, 5);
			bzero(reg22, 6);
			bzero(reg23, 6);

			/*strncpy(reg21, &buf[11], 4);*/
			strncpy(reg21, &buf[17], 4);
			reg22[4] = '\0';
			/*strncpy(reg22, &buf[5], 5);*/
			strncpy(reg22, &buf[11], 5);
			reg21[5] = '\0';
			/*strncpy(reg23, &buf[0], 5);*/
			strncpy(reg23, &buf[6], 5);
			reg21[5] = '\0';

			// E9%23 = 20
			// E4%23 = 18
			/*if(getControlCode(((atoi(reg23)%23 * 20) + (atoi(reg22)%23 * 18) + atoi(reg21)%23)%23) == buf[16])*/
			if(getControlCode(((atoi(reg23)%23 * 20) + (atoi(reg22)%23 * 18) + atoi(reg21)%23)%23) == buf[22])
			{
			  if(strReg1)
			  {
				memset(strReg2, 0, nReg2);
				strncpy(strReg2, reg23, MIN(nReg2, safeStrLen(reg23)));
				strncat(strReg2, reg22, MIN(nReg2 + safeStrLen(reg23), safeStrLen(reg22)));
				strncat(strReg2, reg21, MIN(nReg2 + safeStrLen(reg23) + safeStrLen(reg22), safeStrLen(reg21)));
				 
				strIdService[20] = '\0';
				strncpy(strIdService, reg23, safeStrLen(reg23)); 
				strncat(strIdService, reg22, safeStrLen(reg22));
				strncat(strIdService, reg21, safeStrLen(reg21));
				TRACE(DEBUG_CRITICAL, "numero de serv strIdService %s\n", strIdService);
			  }
			  bExit = -1;
			}
			else
			{
			  showMessage(-1, 0, MSG_INST_1, MSG_LIST_INFO_7, 2, 7);//5.99M
			  showMessage(keypad, -1, MSG_BADNUMREG_0, MSG_TECLA_CONF, 3, 4);
			}
			break;
		  case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
		  case 0:
			bExit = -1;
			break;
		}
	 }
  }

  return nRet;
}

static char* strtok_rr (char *s, char sep, char **nextp)
{
        char *result;

        if (s == NULL)
         s = *nextp;
        while (*s == sep)
         ++s;
        result = NULL;
        if (*s != '\0')
        {
         result = s++;
         while (*s != '\0')
         if (*s++ == sep)
         {
          s[-1] = '\0';
          break;
         }
         *nextp = s;
        }

        return result;
}

/*! \fn int registerServersMenuConfig(int keypad, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer)
 *  \brief
 *  \param keypad
 *  \param strFTPServer Points to a buffer where the FTPServer IP will be copied
 *  \param nFTPServer Length of the strFTPServer buffer
 *  \param strUDPServer Points to a buffer where the UDPServer IP will be copied
 *  \param nUDPServer Length of the strUDPServer buffer
 *
 *  Detailed description should go here
 *
 *  Return values:
 *
 */

/* Llamada a la funcion modificada para almacenar las direcciones de los servidores en un fichero */
/* Cambio realizado por cec. Las variables strFTPServer y strUDPServer pasan a llamarse strFTP y strUDP */

//int registerServersMenuConfig(int keypad, char *strFTP, int nFTPServer, char *strUDP, int nUDPServer, char *mode)
int registerServersMenuConfig(int keypad, char *strFTP, char *nFTPServer, char *strUDP, char *nUDPServer, char *mode, char *strIpFtp, char *strFTPmode)
{
  int retVal = 0;
  char buf[41];
  int nMenu = 0;
  int bExit = 0;


  /*Variables auxiliares creadas para trabajar con los datos de fichero*/

  FILE *fp = NULL;
  char strTmp[STRLEN] = "\0";
  char *res = "\0", *tmpBuff = "\0", tmpStrIP[16] = "\0";
  char tmpstrFTP[128], tmpstrUDP[128];
  //MB Noviembre 2011 prear ftp
  char opcionesFtp[15][21] = {"ACT", "PASV"}, opcionFtp[5]="";  
  char *seleccion;

  /*Direcciones por defecto*/

  strcpy(strFTP,"213.098.254.172");
  strcpy(strUDP,"213.098.254.172");
  strcpy(tmpstrFTP,"213.098.254.172");
  strcpy(tmpstrUDP,"213.098.254.172");

  /*Lectura de los valores del fichero de configuracion en caso de que exista*/


  //5.99M
 TRACE(DEBUG_CRITICAL, "strlen de strIpFtp %d\n", strlen(strIpFtp));
 TRACE(DEBUG_CRITICAL, "strlen de strIpFtp %s\n", strIpFtp);
 if(!checkIPAddr(strIpFtp, 0, NULL, NULL, NULL))
 {
  if ((strlen(strIpFtp)<=16) && (strcmp(strIpFtp, "SC0000")!= 0))
  {
	
	  strcpy(strFTP, strIpFtp);
	  strcpy(strUDP, strIpFtp);
	  strcpy(tmpstrFTP, strIpFtp);
	  strcpy(tmpstrUDP, strIpFtp);

  }
 }
  else
  {	
	  TRACE(DEBUG_CRITICAL, "ENTRANDO");
	  if ((fp = fopen(SERVERS_FILE, "r")))
	  {
  		fscanf(fp, "FTP=%s\n",strFTP);
  		if (!esIPCorrecta(strFTP))
		{
			strcpy(strFTP,"213.098.254.172");
			strcpy(tmpstrFTP,"213.098.254.172");
		}
		trimZeroes(strFTP);
  		fscanf(fp, "UDP=%s\n",strUDP);
  		if (!esIPCorrecta(strUDP))
		{
			strcpy(strUDP,"213.098.254.172");
			strcpy(tmpstrUDP,"213.098.254.172");
		}
  		fclose(fp);
	  }
 }
  
  while(!bExit)
  {
    switch(nMenu)
    {
      case 0:

	/*Los valores se modifican para que aparezcan correctamente en el display*/
	
      	bzero(strTmp, STRLEN);
      	strncpy(tmpStrIP, strFTP, 16);
      	res = strtok_rr(tmpStrIP, '.', &tmpBuff);
      	if (res != NULL)
      	{
      		snprintf(strFTP, 16, "%03d", atoi(res));
      		while ((res = strtok_rr(NULL, '.', &tmpBuff)) != NULL)
      			snprintf(strFTP, 16, "%s.%03d", strFTP, atoi(res));
      	}
      	snprintf(strTmp, STRLEN, "       IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_", 
      		strFTP[0], strFTP[1], strFTP[2], strFTP[4], strFTP[5], strFTP[6],
      		strFTP[8], strFTP[9], strFTP[10], strFTP[12], strFTP[13], strFTP[14]);
		if (mode)
		{
			showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
			showMessage(-1, 0, MSG_INST_1, MSG_LIST_INFO_7, 2, 7);//5.99M
			showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
			
		}
        retVal = showMessageExt(keypad, -1, MSG_RED8_0, strTmp, 4, buf, 41, 3, 4);
        switch(retVal)
        {
          case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
            if(strFTP)
            {
            	strFTP[0] = '\0';
              	/*strncat(strFTP, &buf[3], MIN(15, nFTPServer));*/
				strncat(strFTP, &buf[10], MIN(15, nFTPServer));
				TRACE(DEBUG_CRITICAL, "strlen de strFTP %s\n", strFTP);
            	if(checkIPAddr(strFTP, 0, NULL, NULL, NULL))
            	{
              		showMessage(keypad, 0, MSG_RED_ERR_1, MSG_PRESS_KEY, 3, 4);
              		break;
            	}
              	trimZeroes(strFTP);
            }
            nMenu = 1;
            break;
          case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
            bExit = -1;
            break;
        }
        break;
      case 1://MB Noviembre 2011 modos de ftp
		

					    //5.99M
		  TRACE(DEBUG_CRITICAL, "strlen de strFTPmode %d\n", strlen(strFTPmode));
		  TRACE(DEBUG_CRITICAL, "strlen de strFTPmode %s\n", strFTPmode);
		    if (((strlen(strFTPmode)>=2) && (strcmp(strFTPmode, "SC0000")!= 0))&&((strstr(strFTPmode, "A"))||(strstr(strFTPmode, "P"))))
			{
				//5.99W plat 659
				if((estaPPPConectado()) || strstr(strFTPmode, "A"))
				{
  				strcpy(opcionFtp, "ACT");
				strcpy(mode, "A");
				 TRACE(DEBUG_CRITICAL, "strlen de opcionFtp %s\n", opcionFtp);
				  TRACE(DEBUG_CRITICAL, "strlen de mode %s\n", mode);
				}
				else if(strstr(strFTPmode, "P"))
				{
  				strcpy(opcionFtp, "PASV");
				strcpy(mode, "P");
				TRACE(DEBUG_CRITICAL, "strlen de opcionFtp %s\n", opcionFtp);
				  TRACE(DEBUG_CRITICAL, "strlen de mode %s\n", mode);
				}
				
				showMessage(keypad, 1, MSG_FTP_2, opcionFtp, 3, 4);
			
			}
			else
			{

	        //5.99W PLat659
				if(estaPPPConectado())
				{
					strcpy(opcionesFtp[0], MSG_FTP_0);
  					strcpy(opcionesFtp[1], MSG_FTP_1);
				}
				else
				{				
					strcpy(opcionesFtp[0], MSG_FTP_1);
  					strcpy(opcionesFtp[1], MSG_FTP_0);
				}
			
			showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
			
		showMessage(-1, 0, " ", MSG_LIST_INFO_1, 5, 6);//5.99M
			
			seleccion = selecciona(keypad, MSG_FTP_2, "", opcionesFtp, 2, 3, 4);//Modificacion para Hybroad numero de linea
			if (seleccion == NULL) {
  				nMenu = 0;
  				break;
  			}
			if(strstr(seleccion, "ACT"))
			{
  			strcpy(opcionFtp, "ACT");
			strcpy(mode, "A");
			}
			else if(strstr(seleccion, "PASV"))
			{
  			strcpy(opcionFtp, "PASV");
			strcpy(mode, "P");
			}
			}
			fp = fopen(MODEFTP, "w+");
			  if(fp != NULL){
				fprintf(fp, "MODE=%s\n", mode);
				fflush(fp);
				fsync(fileno(fp));
				fclose(fp);
			  }
  			nMenu = 2;	
		  
	  break;
      case 2:
		  //5.99M
      
        bzero(strTmp, STRLEN);
       	//strncpy(tmpStrIP, strUDP, 16);
		//MB Abril 2011
		if (strcmp(strUDP, "213.098.254.172")==0)
		{
			strncpy(tmpStrIP, strFTP, 16);//MB Abril 2011
			strncpy(strUDP, strFTP, 16);
		}

		else
			strncpy(tmpStrIP, strUDP, 16);
      	res = strtok_rr(tmpStrIP, '.', &tmpBuff);
      	if (res != NULL)
      	{
      		snprintf(strUDP, 16, "%03d", atoi(res));
      		while ((res = strtok_rr(NULL, '.', &tmpBuff)) != NULL)
      			snprintf(strUDP, 16, "%s.%03d", strUDP, atoi(res));
      	}
      	snprintf(strTmp, STRLEN, "       IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_", 
      		strUDP[0], strUDP[1], strUDP[2], strUDP[4], strUDP[5], strUDP[6],
      		strUDP[8], strUDP[9], strUDP[10], strUDP[12], strUDP[13], strUDP[14]);
		
		showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
		showMessage(-1, 0, MSG_INST_1, MSG_LIST_INFO_7, 2, 7);//5.99M
		showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
		retVal = showMessageExt(keypad, -1, MSG_RED9_0, strTmp, 4, buf, 41, 3, 4);
        switch(retVal)
		{
          case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
            if(strUDP)
            {
              	strUDP[0] = '\0';
              	/*strncat(strUDP, &buf[3], MIN(15, nUDPServer));*/
				strncat(strUDP, &buf[10], MIN(15, nUDPServer));
				TRACE(DEBUG_CRITICAL, "strlen de strUDP %s\n", strUDP);
                if(checkIPAddr(strUDP, 0, NULL, NULL, NULL))
            	{
              		showMessage(keypad, 0, MSG_RED_ERR_1, MSG_PRESS_KEY,3 , 4);
              		break;
            	}
              	trimZeroes(strUDP);
            }
		}
		
	    
	    /*Almacenamiento en el fichero*/

   	    if ((fp = fopen(SERVERS_FILE, "w")))
  	    {
		  trimZeroes(strFTP);
		  trimZeroes(strUDP);
	      fprintf(fp, "FTP=%s\n",strFTP);
	      fprintf(fp, "UDP=%s\n",strUDP);
	      fflush(fp);
	      fsync(fileno(fp));
  	      fclose(fp);
  	    }
		//5.98
		if((fp = fopen(SERVERS_FILE4, "w")))
		{
    		
			fprintf(fp, "FTP=213.98.254.172\n");
			fprintf(fp, "UDP=213.98.254.172\n");
			TRACE(DEBUG_CRITICAL, "file written\n");
			fflush(fp);
			fsync(fileno(fp));
			fclose(fp);
		}
           // bExit = -1;
		nMenu = 3;
            break;


	case 3://5.98

	/*Los valores se modifican para que aparezcan correctamente en el display*/
		 //5.99J


	TRACE(DEBUG_CRITICAL, "strlen de strFTPE1 %s\n", tmpstrFTP);
		bzero(strTmp, STRLEN);
      	strncpy(tmpStrIP, tmpstrFTP, 16);
      	res = strtok_rr(tmpStrIP, '.', &tmpBuff);
		TRACE(DEBUG_CRITICAL, "strlen de strFTPE2 %s\n", tmpstrFTP);
      	if (res != NULL)
      	{
      		snprintf(tmpstrFTP, 16, "%03d", atoi(res));
      		while ((res = strtok_rr(NULL, '.', &tmpBuff)) != NULL)
      			snprintf(tmpstrFTP, 16, "%s.%03d", tmpstrFTP, atoi(res));
      	}
		TRACE(DEBUG_CRITICAL, "strlen de strFTPE3 %s\n", tmpstrFTP);
      	snprintf(strTmp, STRLEN, "       IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_", 
      		tmpstrFTP[0], tmpstrFTP[1], tmpstrFTP[2], tmpstrFTP[4], tmpstrFTP[5], tmpstrFTP[6],
      		tmpstrFTP[8], tmpstrFTP[9], tmpstrFTP[10], tmpstrFTP[12], tmpstrFTP[13], tmpstrFTP[14]);
		showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
			showMessage(-1, 0, MSG_INST_1, MSG_LIST_INFO_7, 2, 7);//5.99M
			showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
        retVal = showMessageExt(keypad, -1, MSG_RED10_0, strTmp, 4, buf, 41, 3, 4);
		
        switch(retVal)
        {
          case KEY_PAUSE:
            if(tmpstrFTP)
            {
            	tmpstrFTP[0] = '\0';
              	/*strncat(strFTP, &buf[3], MIN(15, nFTPServer));*/
				strncpy(tmpstrFTP, &buf[10], 15);
				TRACE(DEBUG_CRITICAL, "strlen de strFTPE %s\n", tmpstrFTP);
            	if(checkIPAddr(tmpstrFTP, 0, NULL, NULL, NULL))
            	{
              		showMessage(keypad, 0, MSG_RED_ERR_1, " ", 3, 4);
              		break;
            	}
              	trimZeroes(tmpstrFTP);
            }
            nMenu = 4;
            break;
          case KEY_MENU:
            bExit = -1;
            break;
        }
		
        break;

	case 4://5.98

        bzero(strTmp, STRLEN);
       	//strncpy(tmpStrIP, strUDP, 16);
		//MB Abril 2011
		if (strcmp(strUDP, "213.098.254.172")==0)
		{
			strncpy(tmpStrIP, tmpstrFTP, 16);//MB Abril 2011
			strncpy(strUDP, tmpstrUDP, 16);
		}

		else
			strncpy(tmpStrIP, tmpstrFTP, 16);
      	res = strtok_rr(tmpStrIP, '.', &tmpBuff);
      	if (res != NULL)
      	{
      		snprintf(tmpstrUDP, 16, "%03d", atoi(res));
      		while ((res = strtok_rr(NULL, '.', &tmpBuff)) != NULL)
      			snprintf(tmpstrUDP, 16, "%s.%03d", tmpstrUDP, atoi(res));
      	}
      	snprintf(strTmp, STRLEN, "       IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_", 
      		tmpstrUDP[0], tmpstrUDP[1], tmpstrUDP[2], tmpstrUDP[4], tmpstrUDP[5], tmpstrUDP[6],
      		tmpstrUDP[8], tmpstrUDP[9], tmpstrUDP[10], tmpstrUDP[12], tmpstrUDP[13], tmpstrUDP[14]);
		showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
			showMessage(-1, 0, MSG_INST_1, MSG_LIST_INFO_7, 2, 7);//5.99M
			showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
		retVal = showMessageExt(keypad, -1, MSG_RED11_0, strTmp, 4, buf, 41, 3,4);
        switch(retVal)
        {
          case KEY_PAUSE:
            if(tmpstrUDP)
            {
              	tmpstrUDP[0] = '\0';
              	/*strncat(strUDP, &buf[3], MIN(15, nUDPServer));*/
				strncpy(tmpstrUDP, &buf[10], 15);
				TRACE(DEBUG_CRITICAL, "strlen de strUDPE %s\n", tmpstrUDP);
                if(checkIPAddr(tmpstrUDP, 0, NULL, NULL, NULL))
            	{
              		showMessage(keypad, 0, MSG_RED_ERR_1, MSG_PRESS_KEY, 3, 4);
              		break;
            	}
              	trimZeroes(tmpstrUDP);
            }
	    
	    /*Almacenamiento en el fichero*/

   	    if ((fp = fopen(SERVERS_FILE3, "w")))
  	    {
		  trimZeroes(strFTP);
		  trimZeroes(strUDP);
	      fprintf(fp, "FTP=%s\n",strFTP);
	      fprintf(fp, "UDP=%s\n",strUDP);
	      fflush(fp);
	      fsync(fileno(fp));
  	      fclose(fp);
  	    }
		
          bExit = -1;
            break;



          case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
            nMenu = 0;
            break;
		}
		
        break;
    }
  }
  
  return retVal;
}

/*! \fn int networkMenuConfig(int keypad)
 *  \brief
 *  \param keypad
 *
 *  Detailed description should go here
 *
 *  Return codes:
 *    - 0 No error
 *
 */
int networkMenuConfig(int keypad, int mode)// Cambio para Hybroad en modo 1 registrando o 0 menu configuración
{
  int retVal = 0;
  int nRet = 0;
  char key;
  char buf[64];
  char strLocalIP[64] = "000.000.000.000";
  char strNetmask[64] = "255.255.255.255";
  int nNetMask = 32;
 

#ifdef YUXING
  //char *argv[] = {"/sbin/dhcpcd", "-k", NULL};
  char argv[] = "dhcpcd -k";
  char aNetMask[64][64] = { MSG_NETMASK_00, MSG_NETMASK_01, MSG_NETMASK_02, MSG_NETMASK_03, MSG_NETMASK_04,
			    MSG_NETMASK_05, MSG_NETMASK_06, MSG_NETMASK_07, MSG_NETMASK_08, MSG_NETMASK_09,
			    MSG_NETMASK_10, MSG_NETMASK_11, MSG_NETMASK_12, MSG_NETMASK_13, MSG_NETMASK_14,
			    MSG_NETMASK_15, MSG_NETMASK_16, MSG_NETMASK_17, MSG_NETMASK_18, MSG_NETMASK_19,
			    MSG_NETMASK_20, MSG_NETMASK_21, MSG_NETMASK_22, MSG_NETMASK_23, MSG_NETMASK_24,
			    MSG_NETMASK_25, MSG_NETMASK_26, MSG_NETMASK_27, MSG_NETMASK_28, MSG_NETMASK_29,
			    MSG_NETMASK_30, MSG_NETMASK_31, MSG_NETMASK_32};
#endif

  char strDefaultgw[64] = "000.000.000.000";
  char strDNS1[64] = "000.000.000.000";
  char strDNS2[64] = "000.000.000.000";
  char cDHCP = 'S';
  char strTmp[256];
  FILE *fp;
  int nMenu = 0;
  int bExit = 0;
  int bExit2 = 0;
  char *res, *tmpBuff, tmpStrIP[256], *opcion;
  
  if((fp = fopen(CONFIG_FILE, "r")))
  {
    fscanf(fp, "DHCP=%c\n", &cDHCP);
    if(cDHCP == 'N')
    {
      fscanf(fp, "IP=%s\n", strLocalIP);
      fscanf(fp, "MASK=%s\n", strNetmask);
      fscanf(fp, "MASK=%d\n", &nNetMask);
      fscanf(fp, "GW=%s\n", strDefaultgw);
      fscanf(fp, "DNS1=%s\n", strDNS1);
      fscanf(fp, "DNS2=%s\n", strDNS2);
    }
    fclose(fp);
  }
  
  while(!bExit)
  {
    TRACE(DEBUG_CRITICAL, "networkMenuConfig(): Menu %d\n", nMenu);
    switch(nMenu)
    {
      case 0:
        bzero(strTmp, STRLEN);
        //snprintf(strTmp, STRLEN, "¿Usar DHCP?: %%h%c2SN_", cDHCP);
        snprintf(strTmp, STRLEN, MSG_RED1_1, cDHCP);
        TRACE(DEBUG_TRACE, "networkMenuConfig(): ->\"%s\"<-\n", strTmp);
		if(mode)
		{
			showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
			showMessage(-1, 0, " ", MSG_LIST_INFO_7, 5, 7);//5.99M
			retVal = showMessageExt(keypad, -1, MSG_RED1_0, strTmp, 4, buf, 41, 3, 4);
		}
		else
		{
			retVal = showMessageExt(keypad, -1, MSG_RED1_0, strTmp, 6, buf, 41, 5, 6);
		}
        switch(retVal)
        {
          case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
            opcion = strstr(buf, ":");
            cDHCP = opcion[2];
            if(cDHCP == 'S' || cDHCP == 'Y')//MB Junio 2011 para Ingles
			{
              if((fp = fopen(CONFIG_FILE, "w")))
              {
				if (cDHCP == 'S')
					fprintf(fp, "DHCP=S\n");//MB Junio 2011 para Ingles
				else
					fprintf(fp, "DHCP=Y\n");
               	fflush(fp);
	  	fsync(fileno(fp));
                fclose(fp);
              }

	      /* Bucle creado por cec para poder relanzar la petición DHCP en caso de que esta falle */

	      do {
			  if(mode)
			  {
				showMessage(-1, 0, " ", " ", 1, 2);
				showMessage(-1, 0, " ", " ", 5, 6);
				showMessage(-1, 0, MSG_INST_0, " ", 0, 7);
				showMessage(-1, 0, MSG_REDA_0, MSG_WAIT, 3, 4);
			  }
			  else
			  {
				showMessage(-1, 0, MSG_REDA_0, MSG_WAIT, 5, 6);
			  }
	
		#ifdef YUXING
		//run(argv);
        yos_systemcall_runSystemCMD(argv,NULL);
		//system("/bin/dhcpcd -k");
		sleep(5);
		#endif
		network_dhcp();
		//nop();
		//#endif
		if (!compruebaRed()) {
			//febrero 2013 cambio KEY_PAUSE por KEY_MENU 
			if(mode)
			{
				if ((retVal = showMessage(keypad, 1, MSG_NETERROR_0, MSG_BADREG_1, 3, 4)) == KEY_MENU ) break;
			}
			else
			{
				if ((retVal = showMessage(keypad, 1, MSG_NETERROR_0, MSG_BADREG_1, 5, 6)) == KEY_MENU ) break;
			}
		}
		else break;
	      }
	      while(!compruebaRed()); /* El bucle se repite mientras no se obtenga red y no se pulse PAUSA para modificar los datos. */
              bExit = -1;
            }
            else
            {
              nMenu = 1;
            }
            break;
          case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
            bExit = -1;
            retVal = KEY_MENU;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
            break;
        }
        break;

      // Local IP menu
      case 1:
        TRACE(DEBUG_TRACE, "networkMenuConfig(): Get local IP\n");
        bzero(strTmp, STRLEN);
	strncpy(tmpStrIP, strLocalIP, 16);
	res = strtok_rr(tmpStrIP, '.', &tmpBuff);
	if (res!=NULL)
	{
	 snprintf(strLocalIP, 16, "%03d", atoi(res));
	 while ((res = strtok_rr(NULL, '.', &tmpBuff))!=NULL)
		snprintf(strLocalIP, 16, "%s.%03d", strLocalIP, atoi(res));
	}	
	snprintf(strTmp, STRLEN, "IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_", 
                  strLocalIP[0],  strLocalIP[1],  strLocalIP[2],
                  strLocalIP[4],  strLocalIP[5],  strLocalIP[6],
                  strLocalIP[8],  strLocalIP[9],  strLocalIP[10],
                  strLocalIP[12], strLocalIP[13], strLocalIP[14]);
        TRACE(DEBUG_TRACE, "networkMenuConfig(): ->\"%s\"<-\n", strTmp);
        if(mode)
		{
			
			retVal = showMessageExt(keypad, -1, MSG_RED2_0, strTmp, 4, buf, 41, 3, 4); 
			
		}
		else
		{
			 retVal = showMessageExt(keypad, -1, MSG_RED2_0, strTmp, 6, buf, 41, 5, 6); 
			
		}     
    
        switch(retVal)
        {
          case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
            bzero(strLocalIP, 16);
            strncat(strLocalIP, &buf[3], 15);
            if(checkIPAddr(strLocalIP, 0, NULL, NULL, NULL))
            {

			 if(mode)
			{
			
				showMessage(keypad, 0, MSG_RED_ERR_1, MSG_PRESS_KEY,3 ,4);
	
			}
			else
			{
				 showMessage(keypad, 0, MSG_RED_ERR_1, MSG_PRESS_KEY, 5, 6); 
			
			}     
              
              TRACE(DEBUG_TRACE, "networkMenuConfig(): Invalid IP\n");
            }
            else
              nMenu = 2;
            break;
          case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
            nMenu = 0;
            break;
        }
        break;

      // Netmask menu
      case 2:
       /* 
        bzero(strTmp, STRLEN);
        snprintf(strTmp, STRLEN, "Mask:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_", 
                  strNetmask[0],  strNetmask[1],  strNetmask[2],
                  strNetmask[4],  strNetmask[5],  strNetmask[6],
                  strNetmask[8],  strNetmask[9],  strNetmask[10],
                  strNetmask[12], strNetmask[13], strNetmask[14]);
        bzero(strNetmask, 16);
        retVal = showMessageExt(keypad, -1, MSG_RED3_0, strTmp, 1, buf, 21);
        */
        TRACE(DEBUG_CRITICAL, "networkMenuConfig(): Get netmask\n");
        bExit2 = 0;
        while(!bExit2)
        {
		 if(mode)
		 {
			
			 showMessageExt(-1, 0, MSG_RED3_0, aNetMask[nNetMask], 4, buf, 41, 3, 4);
			
		 }
		 else
		 {
			  showMessageExt(-1, 0, MSG_RED3_0, aNetMask[nNetMask], 6, buf, 41, 5, 6); 
			
		 }      
         

#ifdef YUXING
	  key = capturaTeclaYuxing();
#endif

          switch(key)
          {
            case KEY_CHANNEL_PLUS:    // Channel+ (Right)
              break;
            case KEY_CHANNEL_MINUS:   // Channel- (Left)
              break;
            case KEY_VOL_PLUS:        // Volume+ (Up)
              nNetMask += nNetMask < 32 ? 1 : 0;
              break;
            case KEY_VOL_MINUS:       // Volume- (Down)
              nNetMask -= nNetMask > 0 ? 1 : 0;
              break;
            case KEY_MENU:   //febrero 2013 cambio KEY_PAUSE por KEY_MENU   // Ok
              nMenu = 1;
              bExit2 = -1;
              break;
            case KEY_STANDBY:   // On/Off
            case KEY_PAUSE: //febrero 2013 cambio KEY_MENU por KEY_PAUSE     // Menu
              //strncat(strNetmask, &buf[5], 15);
			  //MB Abril 2011
			  strncpy(strNetmask, &buf[5], 15);
              nMenu = 3;
              bExit2 = -1;
              break;
            case 0:             // EoF
              bExit2 = -1;
              break;
            default:            // ¿uh?
              break;
          }
        }
        break;

      // Default GW menu
      case 3:
        TRACE(DEBUG_TRACE, "networkMenuConfig(): Get default gw\n");
        bzero(strTmp, STRLEN);
	
	strncpy(tmpStrIP, strDefaultgw, 16);
	res = strtok_rr(tmpStrIP, '.', &tmpBuff);
	if (res!=NULL)
	{
	 snprintf(strDefaultgw, 16, "%03d", atoi(res));
	 while ((res = strtok_rr(NULL, '.', &tmpBuff))!=NULL)
	  snprintf(strDefaultgw, 16, "%s.%03d", strDefaultgw, atoi(res));
	}
		
        snprintf(strTmp, STRLEN, "IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_", 
                  strDefaultgw[0],  strDefaultgw[1],  strDefaultgw[2],
                  strDefaultgw[4],  strDefaultgw[5],  strDefaultgw[6],
                  strDefaultgw[8],  strDefaultgw[9],  strDefaultgw[10],
                  strDefaultgw[12], strDefaultgw[13], strDefaultgw[14]);
        TRACE(DEBUG_TRACE, "networkMenuConfig(): ->\"%s\"<-\n", strTmp);
        TRACE(DEBUG_TRACE, "networkMenuConfig(): ->\"%s\"<-\n", strDefaultgw);

	if(mode)
		 {
			
			 retVal = showMessageExt(keypad, -1, MSG_RED4_0, strTmp, 4, buf, 41, 3, 4);
			
		 }
		 else
		 {
			   retVal = showMessageExt(keypad, -1, MSG_RED4_0, strTmp, 6, buf, 41, 5, 6); 
			
		 }      
       
        switch(retVal)
        {
		case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE 
            bzero(strDefaultgw, 16);
            strncat(strDefaultgw, &buf[3], 15);

#ifdef YUXING
            //nRet = checkIPAddrNetmask(strLocalIP, strNetmask, nNetMask, strDefaultgw, NULL, NULL);
			trimZeroes(strDefaultgw);
			TRACE(DEBUG_CRITICAL, "ANTES strLocalIP %s\n", strLocalIP);
			TRACE(DEBUG_CRITICAL, "ANTES strNetmask %s\n", strNetmask);
			TRACE(DEBUG_CRITICAL, "ANTES strDefaultgw %s\n", strDefaultgw);
			TRACE(DEBUG_CRITICAL, "ANTES nNetMask %d\n", nNetMask);
	    nRet = sameSubnet(strLocalIP, strNetmask, strDefaultgw);
#endif
            if(nRet)
            {

#ifdef YUXING
          switch(nRet)
			{
				
				case 1:
					if(mode)
						showMessage(keypad, 0, MSG_RED_ERR_3, MSG_PRESS_KEY, 3, 4);
					else
						showMessage(keypad, 0, MSG_RED_ERR_3, MSG_PRESS_KEY, 5, 6);
				break;
				case 2:
					if(mode)
						showMessage(keypad, 0, MSG_RED_ERR_9, MSG_PRESS_KEY, 3, 4);
					else
						showMessage(keypad, 0, MSG_RED_ERR_9, MSG_PRESS_KEY, 5, 6);
				break;
				case 3:
					if(mode)
						showMessage(keypad, 0, MSG_RED_ERR_10, MSG_PRESS_KEY, 3, 4);
					else
						showMessage(keypad, 0, MSG_RED_ERR_10, MSG_PRESS_KEY, 5, 6);
				break;
				case 4:
					if(mode)
						showMessage(keypad, 0, MSG_RED_ERR_11, MSG_PRESS_KEY, 3, 4);
					else
						showMessage(keypad, 0, MSG_RED_ERR_11, MSG_PRESS_KEY, 5, 6);
				break;
				case 5:
					if(mode)
						   showMessage(keypad, 0, MSG_RED_ERR_12, MSG_PRESS_KEY, 3, 4);
					else
						showMessage(keypad, 0, MSG_RED_ERR_12, MSG_PRESS_KEY, 5, 6);
				break;
				case 6:
					if(mode)
						showMessage(keypad, 0, MSG_RED_ERR_13, MSG_PRESS_KEY, 3, 4);
					else
						showMessage(keypad, 0, MSG_RED_ERR_13, MSG_PRESS_KEY, 5, 6);
				break;	
				
				default:
				break;
			}
	      //showMessage(keypad, 0, MSG_RED_ERR_3, MSG_PRESS_KEY);
	      TRACE(DEBUG_TRACE, "networkMenuConfig(): Invalid GW\n");
#endif


            }
            else
              nMenu = 4;
            break;
          case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
            nMenu = 2;
            break;
        }
        break;

      // DNS1 menu
      case 4:
        TRACE(DEBUG_CRITICAL, "networkMenuConfig(): Get DNS1\n");
        bzero(strTmp, STRLEN);
	
	strncpy(tmpStrIP, strDNS1, 16);
	res = strtok_rr(tmpStrIP, '.', &tmpBuff);
	if (res!=NULL)
	{
	 snprintf(strDNS1, 16, "%03d", atoi(res));
	 while ((res = strtok_rr(NULL, '.', &tmpBuff))!=NULL)
	  snprintf(strDNS1, 16, "%s.%03d", strDNS1, atoi(res));
	}	
	
        snprintf(strTmp, STRLEN, "IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_", 
                  strDNS1[0],  strDNS1[1],  strDNS1[2],
                  strDNS1[4],  strDNS1[5],  strDNS1[6],
                  strDNS1[8],  strDNS1[9],  strDNS1[10],
                  strDNS1[12], strDNS1[13], strDNS1[14]);

	TRACE(DEBUG_CRITICAL, "networkMenuConfig(): Tamanyo strTmp %d\n", sizeof(strTmp));
        TRACE(DEBUG_CRITICAL, "networkMenuConfig(): ->\"%s\"<-\n", strTmp);

		if(mode)
		 {
			
			 retVal = showMessageExt(keypad, -1, MSG_RED5_0, strTmp, 4, buf, 41, 3, 4);
			
		 }
		 else
		 {
			 retVal = showMessageExt(keypad, -1, MSG_RED5_0, strTmp, 6, buf, 41, 5, 6); 
			
		 }  

        
        switch(retVal)
        {
          case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
            bzero(strDNS1, 16);
            strncat(strDNS1, &buf[3], 15);
            if(checkIPAddr(NULL, 0, NULL, strDNS1, NULL))
            {
			 if(mode)
			 {
				showMessage(keypad, 0, MSG_RED_ERR_5, MSG_PRESS_KEY, 3, 4);
			 }
			 else
		     {
			    showMessage(keypad, 0, MSG_RED_ERR_5, MSG_PRESS_KEY, 5, 6);
			 }
              TRACE(DEBUG_CRITICAL, "networkMenuConfig(): Invalid DNS1\n");
            }
            else
              nMenu = 5;
            break;
          case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
            nMenu = 3;
            break;
        }
        break;

      // DNS2 menu
      case 5:
        TRACE(DEBUG_CRITICAL, "networkMenuConfig(): Get DNS2\n");
        bzero(strTmp, STRLEN);

	strncpy(tmpStrIP, strDNS2, 16);
	res = strtok_rr(tmpStrIP, '.', &tmpBuff);
	if (res!=NULL)
	{
	 snprintf(strDNS2, 16, "%03d", atoi(res));
	 while ((res = strtok_rr(NULL, '.', &tmpBuff))!=NULL)
	  snprintf(strDNS2, 16, "%s.%03d", strDNS2, atoi(res));
	}		
	
        snprintf(strTmp, STRLEN, "IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_", 
                  strDNS2[0],  strDNS2[1],  strDNS2[2],
                  strDNS2[4],  strDNS2[5],  strDNS2[6],
                  strDNS2[8],  strDNS2[9],  strDNS2[10],
                  strDNS2[12], strDNS2[13], strDNS2[14]);
        TRACE(DEBUG_CRITICAL, "networkMenuConfig(): ->\"%s\"<-\n", strTmp);

			if(mode)
		 {
			
			 retVal = showMessageExt(keypad, -1, MSG_RED6_0, strTmp, 4, buf, 41, 3, 4);
			
		 }
		 else
		 {
			 retVal = showMessageExt(keypad, -1, MSG_RED6_0, strTmp, 6, buf, 41, 5, 6);
			
		 }  
        

        switch(retVal)
        {
          case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
          	if(strcmp(strDNS1, "000.000.000.000") == 0 && strcmp(strDNS2, "000.000.000.000") == 0) {
			if (mode)
			{
	  			showMessage(keypad, -1, MSG_BAD_DNS, MSG_TECLA_CONF, 3, 4);
			}
			else
			{
				showMessage(keypad, -1, MSG_BAD_DNS, MSG_TECLA_CONF, 5, 6);
			}
			nMenu = 4;
	  		break;
		}
            	bzero(strDNS2, 16);
            	strncat(strDNS2, &buf[3], 15);
            	if(checkIPAddr(NULL, 0, NULL, strDNS2, NULL))
            	{
					if (mode)
					{
              		showMessage(keypad, 0, MSG_RED_ERR_6, MSG_PRESS_KEY, 3, 4);
					}
					else
					{
					showMessage(keypad, 0, MSG_RED_ERR_6, MSG_PRESS_KEY, 5, 6);
					}
              		TRACE(DEBUG_CRITICAL, "networkMenuConfig(): Invalid DNS2\n");
            	}
            	else
            	{
              		TRACE(DEBUG_CRITICAL, "trim zeroes\n");
              		trimZeroes(strLocalIP);
              		trimZeroes(strNetmask);
              		trimZeroes(strDefaultgw);
              		trimZeroes(strDNS1);
	      		trimZeroes(strDNS2);
              		TRACE(DEBUG_TRACE, "try to write the file\n");
              		if((fp = fopen(CONFIG_FILE, "w")))
              		{
                		fprintf(fp, "DHCP=N\n");
                		fprintf(fp, "IP=%s\n", strLocalIP);
                		fprintf(fp, "MASK=%s\n", &aNetMask[nNetMask][5]);
                		fprintf(fp, "MASK=%d\n", nNetMask);
                		fprintf(fp, "GW=%s\n", strDefaultgw);
                		fprintf(fp, "DNS1=%s\n", strDNS1);
                		fprintf(fp, "DNS2=%s\n", strDNS2);
                		TRACE(DEBUG_TRACE, "file written\n");
                		fflush(fp);
	  			fsync(fileno(fp));
                		fclose(fp);
              		}

			#ifdef YUXING
			//system("/bin/dhcpcd -k");
			/*run(argv);*/
			yos_systemcall_runSystemCMD(argv,NULL);
			sleep(5);
			#endif
              		TRACE(DEBUG_TRACE, "conf network\n");
              		network_manual(strLocalIP, &aNetMask[nNetMask][5], strDefaultgw, strDNS1, "");
			bExit = -1;
            	}
            break;
          case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
            nMenu = 4;
            break;
        }
        break;
    }
  }
 
  return retVal;
}

/*! \fn int dateMenuConfig(int keypad)
 *  \brief
 *  \param keypad
 *
 *  Detailed decription should go here
 *
 *  Return codes:
 *    - >0 Success
 *    - -1 Error reading from keypad
 *
 */
int dateMenuConfig(int keypad)
{
  int retVal = 0, error;
  char buf[40];
  char strDate[40];
  int month1, month2, day1, day2, year1, year2, year3, hour1, hour2, minutes1, minutes2;
  time_t tmpTime;
  struct tm actTime;

  char aux[3];  
  //TimeStruct b;
  do{
  memset(strDate, 0, 40);

  //#ifdef YUXING La siguiente linea no sirve para nada asi que se puede borrar
  //gettimeofday(&tmpTime, NULL);

  tmpTime = time(NULL);
  localtime_r(&tmpTime, &actTime);
 
  day1 = actTime.tm_mday / 10;
  day2 = actTime.tm_mday % 10;
  month1 = (actTime.tm_mon + 1) / 10;
  month2 = (actTime.tm_mon + 1) % 10;
  year1 = 20;
  year2 = (actTime.tm_year + 1900) / 10 % 10;
  year3 = (actTime.tm_year + 1900) % 10;
  hour1 = actTime.tm_hour / 10;
  hour2 = actTime.tm_hour % 10;
  minutes1 = actTime.tm_min / 10;
  minutes2 = actTime.tm_min % 10;
  

  sprintf(strDate, "%%i%d03_%%i%d09_/%%i%d01_%%i%d09_/%d%%i%d09_%%i%d09_     %%i%d02_%%i%d09_:%%i%d05_%%i%d09_", day1, day2, month1, month2, year1, year2, year3, hour1, hour2, minutes1, minutes2);
  

  //do {
  	error = 0;
  	retVal = showMessageExt(keypad, -1, MSG_CONF_0, strDate, 6, buf, 41, 5, 6);
  	//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
	if (retVal == KEY_PAUSE) {
  		strncpy(aux, &buf[0], 2);
  		aux[2]='\0';
  		if (atoi(aux) > 31) error = 1;
  		strncpy(aux, &buf[3], 2);
  		aux[2]='\0';
  		if (atoi(aux) > 12) error = 1;
  		strncpy(aux, &buf[15], 2);
  		aux[2]='\0';
  		if (atoi(aux) > 23) error = 1;
  		if (error) showMessage(keypad, 0, MSG_DATA_ERR, MSG_TECLA_CONF, 5, 6);
  	}

  }
  while ((retVal == KEY_PAUSE) && (error == 1));//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
 
  if(retVal == KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
  {

#ifdef YUXING
	int dia, mes, anyo, hora, minuto;
	TimeStruct TSHora;

	sscanf(buf, "%d/%d/%d     %d:%d", &dia, &mes, &anyo, &hora, &minuto);
	TRACE(DEBUG_CRITICAL, "%d/%d/%d     %d:%d\n", dia, mes, anyo, hora, minuto);
	actTime.tm_year = anyo - 1900;
	actTime.tm_mon = mes - 1;
	actTime.tm_mday = dia;
	actTime.tm_hour = hora;
	actTime.tm_min = minuto;

	tmpTime = mktime(&actTime);
	localtime_r(&tmpTime, &actTime);
	
	TRACE(DEBUG_CRITICAL, "Hora introducida %s\n", asctime(&actTime));

	/*TSHora.year = actTime.tm_year - 100;
	TSHora.month = actTime.tm_mon + 1;
	TSHora.day = actTime.tm_mday;

	TSHora.hour = hora;
	TSHora.minute = minuto;
	TSHora.second = 0;

	TSHora.dayofweek = actTime.tm_wday + 1;*/

	TSHora.year = (actTime.tm_year-100)%2000;
	TSHora.month = actTime.tm_mon + 1;
	TSHora.day = actTime.tm_mday;

	TSHora.hour = hora;
	TSHora.minute = minuto;
	TSHora.second = 0;

	TSHora.dayofweek = actTime.tm_wday + 1;
    TRACE(DEBUG_CRITICAL, "%d/%d/%d     %d:%d\n", TSHora.day, TSHora.month, TSHora.year, TSHora.hour, TSHora.minute)
	if(YX_API_Timer_Set_Time(&TSHora) != 0)
	  TRACE(DEBUG_ERROR, "FALLO AL PONER LA HORA EN EL RELOJ DEL SISTEMA\n");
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

	//TRACE(DEBUG_CRITICAL, "Hora devuelta: %d %d %d %d %d\n", dia, mes, anyo, hora, minuto);
#endif

  }

  return retVal;
}

/*! \fn static int passwordMenu(int keypad, char *passwd)
 *  \brief Shows the password menu
 *  \param keypad
 *  \param passwd 5 char long password
 *
 *  Ask for a password to the user and the return value indicates if it's valid.
 *
 *  Return codes:
 *    - >0 Passwd ok
 *    - -1 Error reading the keyboard
 *    - -2 Bad password
 *    - -3 Null password
 *    - -4 Bad sized password
 *
 *  \note The password is exactly 5 chars long
 *
 */
//static int passwordMenu(int keypad, char *passwd)

#ifdef YUXING
static int passwordMenu(int keypad, char *passwd, char *passwdA, char *passwdB, int nLine, int nLine1)//MB Noviembre 2011

{
  int retVal = 0;
  char buf[41];
  char strPasswd[6];
  int nRet = 0;

  //if(passwd == NULL)
  if(passwd == NULL || passwdA == NULL || passwdB == NULL)//MB Noviembre 2011
    retVal = -3;
  //else if(strlen(passwd) != 5)
   else if(strlen(passwd) != 5 || strlen(passwdA) != 5 || strlen(passwdB) != 5)//MB Noviembre 2011
    retVal = -4;
  else
  {
    //nRet = showMessageExt(keypad, -1, MSG_PASSWD_0, MSG_PASSWD_1, 1, buf, 21);
	  nRet = showMessageExt(keypad, -1, "PASSWORD", MSG_PASSWD_1, nLine1, buf, 41, nLine, nLine1);//MB Marzo 2011
    switch(nRet)
    {
      case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE 
        memcpy(strPasswd, &buf[0], 5);
        strPasswd[5] = '\0';
		TRACE(DEBUG_CRITICAL, "claveeeeeeeeeeeeeeeeeeee %s\n", strPasswd)
        if(!strcmp(strPasswd, passwd))
          retVal = KEY_PAUSE;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
		else if(!strcmp(strPasswd, passwdA))//MB ENERO 2011
          retVal = 5;
		else if(!strcmp(strPasswd, passwdB))//MB NOVIEMBRE 2011
          retVal = 6;
		else
          retVal = -2;
        break;
      case 0:
      case -1:
        retVal = -1;
        break;
      case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
      default:
        retVal = nRet;
        break;
    }
  }

  return retVal;
}

#endif
int esIPCorrecta(char *ip)
{
	int ind, indice;
	char aux[50];
	char num[50];
	char dir[11];
	char *f;

	strcpy(dir, "0123456789.");
	strcpy(aux, ip);
	
	if ((strstr(aux, "..") != NULL) || (aux[strlen(aux)] == dir[10]) || (aux[0] == dir[10])) return 0;
	
   	for (ind = 0; ind < strlen(aux); ind++) {
		f = &aux[ind];
		strncpy(num, f, 1);
		num[1]='\0';
		for (indice = 0; indice < 11; indice++) if (num[0] == dir[indice]) break;
		if (indice == 11) return 0;
	}

	if (strtok(aux, ".") == NULL) return 0;
	if((atoi(aux) < 0) || (atoi(aux) > 255)) return 0;

	ind = 0;
    	while ((f = strtok(NULL, ".")) != NULL) {
		if((atoi(f) < 0) || (atoi(f) > 255)) return 0;
    		ind ++;
    	}
    			
    	if (ind != 3) return 0;
    	
    	return 1;   
}


/*Esta funcion lo que hace es mostrar en el LCD el menu de configuracion para la conexion de
  modem y escribir en los ficheros de configuracion*/

int RTBMenuConfig(int keypad, int mode)// Cambio para Hybroad en modo 1 registrando o 0 menu configuración
{
  char usuario[51]="", password[51]="", telefono[10]="909200080", prefijo[3]="", dnsPri[30]="", dnsSec[30]="", init[20]="";
  char telefonoDef[10]="000000000";
  char dnsPriDef[16]="000.000.000.000";
  char dnsSecDef[16]="000.000.000.000";
  char opcionesPassword[15][21] = {"PAP", "CHAP"}, opcionPassword[21]=""; 
  char opcionesDNS[15][21], opcionDNS[21]="";
  char aux[100];
  char *seleccion;
  char *res="\0", *tmpBuff="\0", tmpStrIP[16]="\0";
  FILE *fp;
  int bExit = 0, nMenu = 0;

  // Lectura de los paràmetros por defecto de configuración del modem (Fichero RTBConfig).
  // Estos valores serán iguales a RTB.INI la primera vez que se configure la caja.
  TRACE(DEBUG_CRITICAL, "RTB2\n");
  if (existsFile(RTB_CONFIG))
  {
    fp = fopen(RTB_CONFIG, "r");
  	while (fscanf(fp, "%s\n", aux) != EOF)
  	{
		TRACE(DEBUG_CRITICAL, "RTB3\n");
		res = strstr(aux, "=");
	        res++;
		switch (aux[0])
		{
			case 'U': strcpy(usuario, res); break;
			case 'C': 
				if (aux[1]=='A') strcpy(init, res);
				else strcpy(password, res);
			break;
			case 'T': strcpy(telefono, res); break;
			case 'P': strcpy(prefijo, res); break;
			case 'M': 
				if (aux[5]=='A') strcpy(opcionPassword, res);
				else strcpy(opcionDNS, res);
			break;
			case 'D': 
			  if (aux[3]=='2' && esIPCorrecta(res)) strcpy(dnsSecDef, res);
				else {
					if (esIPCorrecta(res)) strcpy(dnsPriDef, res);
					else strcpy(opcionDNS, MSG_DNS_0);
				}
			break;
			default: break;
		}
		TRACE(DEBUG_CRITICAL, "RTB4\n");
	}
    	fclose(fp);
  }
  
  TRACE(DEBUG_CRITICAL, "El nombre de usuario introducido es --%s--\n", usuario);  
  TRACE(DEBUG_CRITICAL, "La clave de acceso es --%s--\n", password);
  TRACE(DEBUG_CRITICAL, "El telefono es --%s--\n", telefono);
  TRACE(DEBUG_CRITICAL, "El prefijo es --%s--\n", prefijo);
  TRACE(DEBUG_CRITICAL, "La opcion de DNS es --%s--\n", opcionDNS);
  TRACE(DEBUG_CRITICAL, "El dns primario es --%s--\n", dnsPriDef);
  TRACE(DEBUG_CRITICAL, "El dns secundario es --%s--\n", dnsSecDef);
  TRACE(DEBUG_CRITICAL, "El modo de autenticacion es --%s--\n", opcionPassword);
  TRACE(DEBUG_CRITICAL, "La cadena de inicializacion del modem es --%s--\n", init);
  
  if ((strcmp(opcionDNS, MSG_DNS_0)) == 0) {
  	strcpy(opcionesDNS[0], MSG_DNS_0);
  	strcpy(opcionesDNS[1], MSG_DNS_1);
  }
  else {
  	strcpy(opcionesDNS[0], MSG_DNS_1);
  	strcpy(opcionesDNS[1], MSG_DNS_0);
  	strcpy(opcionDNS, MSG_DNS_1);
  }
  
  if ((strcmp(opcionPassword, "CHAP")) == 0) {
  	strcpy(opcionesPassword[0], "CHAP");
  	strcpy(opcionesPassword[1], "PAP");
  }
  else {
  	strcpy(opcionesPassword[0], "PAP");
  	strcpy(opcionesPassword[1], "CHAP");
  }
  
  while(!bExit)
  {
  	switch(nMenu)
  	{
  		case 0:
			if(mode)
			{
  			if(leeParametro(keypad, usuario, 51, MSG_RTB_0, ALFANUMERICO, 3, 4) == -1) return -1;
			}
			else
			{
			if(leeParametro(keypad, usuario, 51, MSG_RTB_0, ALFANUMERICO, 5, 6) == -1) return -1;
			}

  			nMenu = 1;
  		break;
  		case 1:
			if(mode)
			{
  			if(leeParametro(keypad, password, 51, MSG_RTB_1, ALFANUMERICO, 3, 4) == -1) nMenu = 0;
  			else nMenu = 2;
			}
			else
			{
			if(leeParametro(keypad, password, 51, MSG_RTB_1, ALFANUMERICO, 5, 6) == -1) nMenu = 0;
  			else nMenu = 2;
			}
  		break;
  		case 2:
  	//		sprintf(aux, "               %%i%c09_%%i%c09_%%i%c09_%%i%c09_%%i%c09_%%i%c09_%%i%c09_%%i%c09_%%i%c09_", telefonoDef[0], telefonoDef[1], telefonoDef[2], telefonoDef[3], telefonoDef[4], telefonoDef[5], telefonoDef[6], telefonoDef[7], telefonoDef[8]);
  	//		if(mode)
			//{
   //   			
			//	if(showMessageExt(keypad, -1, MSG_RTB_2, aux, 4, telefono, 9, 3, 4) == KEY_MENU) nMenu = 1;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
  	//			else nMenu = 3;
   // 				telefonoDef[9] = '\0';
   // 			break;
			//}
			//else
			//{
			//	
			//	if(showMessageExt(keypad, -1, MSG_RTB_2, aux, 6, telefono, 9, 5, 6) == KEY_MENU) nMenu = 1;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
  	//			else nMenu = 3;
   // 				telefonoDef[9] = '\0';
   // 			break;
			//}
			
  			if(mode)
			{
			showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
  			if(leeParametro(keypad, telefono, 10, MSG_RTB_2, PREFIJO, 3 , 4) == -1) nMenu = 1;
  			else nMenu = 3;
			}
			else
			{
			if(leeParametro(keypad, telefono, 10, MSG_RTB_2, PREFIJO, 5 , 6) == -1) nMenu = 1;
  			else nMenu = 4;
			}
			break;
			
    		case 3:
			if(mode)
			{
  			if(leeParametro(keypad, prefijo, 4, MSG_RTB_3, PREFIJO, 3 , 4) == -1) nMenu = 2;
  			else nMenu = 4;
			}
			else
			{
			if(leeParametro(keypad, prefijo, 4, MSG_RTB_3, PREFIJO, 5 , 6) == -1) nMenu = 2;
  			else nMenu = 4;
			}
  		break;
  		case 4:
			if(mode)
			{
      			seleccion = selecciona(keypad, MSG_RTB_4, "", opcionesDNS, 2, 3, 4);
			}
			else
			{
				seleccion = selecciona(keypad, MSG_RTB_4, "", opcionesDNS, 2, 5, 6);
			}
  			if (seleccion == NULL) {
  				nMenu = 3;
  				break;
  			}
  			strcpy(opcionDNS, seleccion);
  
  			if(strcmp(opcionDNS, MSG_DNS_1) == 0){ //manual
    				bzero(aux, STRLEN);
    				strncpy(tmpStrIP, dnsPriDef, 16);
    				res = strtok_rr(tmpStrIP, '.', &tmpBuff);
    				if (res != NULL) {
    					snprintf(dnsPriDef, 16, "%03d", atoi(res));
    					while ((res = strtok_rr(NULL, '.' ,&tmpBuff)) != NULL )
    						snprintf(dnsPriDef, 16, "%s.%03d", dnsPriDef, atoi(res));
    				}
    				snprintf(aux, STRLEN, "       IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_",
	    				dnsPriDef[0], dnsPriDef[1], dnsPriDef[2], dnsPriDef[4], dnsPriDef[5], dnsPriDef[6],
	    				dnsPriDef[8], dnsPriDef[9], dnsPriDef[10], dnsPriDef[12], dnsPriDef[13], dnsPriDef[14]);
					if(mode)
					{
						//febrero 2013 cambio KEY_PAUSE por KEY_MENU
      					if(showMessageExt(keypad, -1, MSG_RED5_0, aux, 4, dnsPri, 15, 3, 4) == KEY_MENU) {
    					nMenu = 3;
    					break;
    				}
					}
					else
					{
						//febrero 2013 cambio KEY_PAUSE por KEY_MENU
						if(showMessageExt(keypad, -1, MSG_RED5_0, aux, 6, dnsPri, 15, 5, 6) == KEY_MENU) {
    					nMenu = 3;
    					break;
    				}
					}
    				
    				dnsPri[18] = '\0';
    
       				bzero(aux, STRLEN);
    				strncpy(tmpStrIP, dnsSecDef, 16);
    				res = strtok_rr(tmpStrIP, '.', &tmpBuff);
    				if (res != NULL) {
    					snprintf(dnsSecDef, 16, "%03d", atoi(res));
    					while ((res = strtok_rr(NULL, '.' ,&tmpBuff)) != NULL )
    						snprintf(dnsSecDef, 16, "%s.%03d", dnsSecDef, atoi(res));
    				}
    				snprintf(aux, STRLEN, "       IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_",
	    				dnsSecDef[0], dnsSecDef[1], dnsSecDef[2], dnsSecDef[4], dnsSecDef[5], dnsSecDef[6],
	    				dnsSecDef[8], dnsSecDef[9], dnsSecDef[10], dnsSecDef[12], dnsSecDef[13], dnsSecDef[14]);

					if(mode)
					{
						//febrero 2013 cambio KEY_PAUSE por KEY_MENU
      					if(showMessageExt(keypad, -1, MSG_RED6_0, aux, 4, dnsSec, 15, 3, 4) == KEY_MENU) {
    					nMenu = 3;
    					break;
    				}
					}
					else
					{
						//febrero 2013 cambio KEY_PAUSE por KEY_MENU
						if(showMessageExt(keypad, -1, MSG_RED6_0, aux, 6, dnsSec, 15, 5, 6) == KEY_MENU) {
    					nMenu = 3;
    					break;
    				}
					}
    				
    				dnsSec[18] = '\0';
    				if(strcmp(dnsPri + 3, "000.000.000.000") == 0 && strcmp(dnsSec + 3, "000.000.000.000") == 0)
					{
						if(mode)
						{
                        showMessage(keypad, -1, " ", " ", 1, 2);
      					showMessage(keypad, -1, MSG_BAD_DNS, MSG_LIST_INFO_7, 3, 7);
						}
						else
						{
						showMessage(keypad, -1, MSG_BAD_DNS, MSG_TECLA_CONF, 5, 6);
						}

					}
      				else nMenu = 5;
      	    		}
      	    		else nMenu = 5;
      	    	break;
      	    	case 5:
					if(mode)
					{
      					seleccion = selecciona(keypad, MSG_RTB_5, "", opcionesPassword, 2, 3, 4);
					}
					else
					{
						seleccion = selecciona(keypad, MSG_RTB_5, "", opcionesPassword, 2, 5, 6);
					}
  			if (seleccion == NULL) {
  				nMenu = 4;
  				break;
  			}
  			strcpy(opcionPassword, seleccion);
  			nMenu = 6;
  		break;
  		case 6:
  			//opcionPassword = selecciona(keypad, MSG_RTB_5, "", opcionesPassword, 2);
  			//if(opcionPassword == NULL) return -1;
			if(mode)
			{
  			if(leeParametro(keypad, init, 8, MSG_RTB_6, CADENA, 3, 4) == -1) nMenu = 5;
  			else bExit = -1;
			}
			else
			{
			if(leeParametro(keypad, init, 8, MSG_RTB_6, CADENA, 5, 6) == -1) nMenu = 5;
  			else bExit = -1;
			}

    		break;
    		default:
    		break;
	}
  }  
  if(strcmp(opcionDNS, MSG_DNS_1) == 0){ //manual
    trimZeroes(dnsPri+3); //quitamos los ceros de delante de las ips
    trimZeroes(dnsSec+3);
  }
  
  TRACE(DEBUG_CRITICAL, "El nombre de usuario introducido es --%s--\n", usuario);  
  TRACE(DEBUG_CRITICAL, "La clave de acceso es --%s--\n", password);
  TRACE(DEBUG_CRITICAL, "El telefono es --%s--\n", telefono);
  TRACE(DEBUG_CRITICAL, "El prefijo es --%s--\n", prefijo);
  TRACE(DEBUG_CRITICAL, "La opcion de DNS es --%s--\n", opcionDNS);
  if(strcmp(opcionDNS, MSG_DNS_1) == 0){
    TRACE(DEBUG_CRITICAL, "El dns primario es --%s--\n", dnsPri+3);
    TRACE(DEBUG_CRITICAL, "El dns secundario es --%s--\n", dnsSec+3);
  }
  TRACE(DEBUG_CRITICAL, "El modo de autenticacion es --%s--\n", opcionPassword);
  TRACE(DEBUG_CRITICAL, "La cadena de inicializacion del modem es --%s--\n", init);
  
  fp = fopen(RTB_CONFIG, "w+");
  if(fp != NULL){
    fprintf(fp, "USUARIO_RTB=%s\n", usuario);
    fprintf(fp, "CLAVE_RTB=%s\n", password);
    fprintf(fp, "TELEFONO=%s\n", telefono);
    fprintf(fp, "PREFIJO=%s\n", prefijo);
    fprintf(fp, "MODO_DNS=%s\n", opcionDNS);
    if(strcmp(opcionDNS, MSG_DNS_1) == 0){ //manual
      fprintf(fp, "DNS=%s\n", dnsPri+3);
      fprintf(fp, "DNS2=%s\n", dnsSec+3);
    }
    else{
      fprintf(fp, "DNS=\n");
      fprintf(fp, "DNS2=\n");
    }
    fprintf(fp, "MODO_AUT=%s\n", opcionPassword);
    fprintf(fp, "CADENA_INIT=%s\n", init);
    fflush(fp);
    fsync(fileno(fp));
    fclose(fp);
  }
  else{
    TRACE(DEBUG_CRITICAL, "RTBMenuConfig: No se pudo abrir "RTB_CONFIG);
    return -1;
  }
  
  configuraEnlacePPP(usuario, password, dnsPri+3, dnsSec+3, opcionPassword, opcionDNS); //escribo los archivos de configuracion necesarios

  symlink(PPP_PAP, "/etc/ppp/pap-secrets");
  symlink(PPP_CHAP, "/etc/ppp/chap-secrets");
  if(strcmp(opcionDNS, MSG_DNS_1) == 0) //manual

#ifdef YUXING
  symlink(PPP_RESOLV, "/var/resolv.conf");
#endif

  
  return 0;
}

/* Permite introducir el usuario y el password de conexión con el servidor FTP de registro */

//int configuraConexion(int keypad)

int configuraConexion(int keypad, char *strUser, char *strPassw)//5.99M
{
	char usuario[51]="", password[51]="", aux[100];
	FILE *fp;
	int nMenu = 0, bExit = 0;
	char *res="\0";
	//5.99M
  if ((strlen(strUser)>=1) && (strcmp(strUser, "SC0000")!= 0)&&((strlen(strPassw)>=1) && (strcmp(strPassw, "SC0000")!= 0)))
  {
	  strcpy(usuario, strUser); 
	  strcpy(password, strPassw); 
	 
	  
  }
  else
  {
	if ((fp = fopen(USER_DEF_FILE, "r")) != NULL)
	{
		while (fscanf(fp, "%s\n", aux) != EOF)
		{
			res = strstr(aux, "=");
			res++;
			switch (aux[0])
			{
				case 'U': strcpy(usuario, res); 
					
					break;
				case 'C': strcpy(password, res); 
					
					break;
				default: break;
			}
		}
		fclose(fp);
	}
  }
	TRACE(DEBUG_CRITICAL, "El nombre de usuario introducido es --%s--\n", usuario);
	TRACE(DEBUG_CRITICAL, "La clave de acceso es --%s--\n", password);
	
	while(!bExit)
	{
		switch(nMenu)
		{
			case 0:
				TRACE(DEBUG_CRITICAL, "El nombre de usuario introducido es --%s--\n", usuario); 
				showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
				showMessage(-1, 0, MSG_INST_1, MSG_LIST_INFO_7, 2, 7);//5.99M
				if(leeParametro(keypad, usuario, 30, MSG_RTB_0, ALFANUMERICO, 3, 4) == -1) return -1;
				nMenu = 1;
			break;
			case 1:
				TRACE(DEBUG_CRITICAL, "La clave de acceso es --%s--\n", password);
				if(leeParametro(keypad, password, 30, MSG_RTB_1, ALFANUMERICO, 3, 4) == -1) return -1;
				else
					bExit = -1;
				showMessage(-1, 0, " ", " ", 2, 4);//5.99M
				showMessage(-1, 0, MSG_WAIT, " ", 3, 7);//5.99M
			break;
			default:
			break;
		}
	}
  

	fp = fopen(USER_DEF_FILE, "w+");
	if(fp != NULL){
		fprintf(fp, "USUARIO_FTP=%s\n", usuario);
		fprintf(fp, "CLAVE_FTP=%s\n", password);
		fflush(fp);
		fsync(fileno(fp));
		fclose(fp);
	}
	else return -1;
	return 0;
}

/*! \fn int firstConfig(int keypad, char *passwd, char *strVersion, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, char *strReg1, int nReg1, char *strReg2, int nReg2)
 *  \brief Shows the first configuration menu
 *  \param keypad
 *  \param passwd 6 char-long password
 *  \param passwdA 6 char-long passwordA //MB Enero 2011
 *	\param strVersion
 *  \param strFTPServer Points to a buffer where the FTPServer IP will be copied
 *  \param nFTPServer Length of the strFTPServer buffer
 *  \param strUDPServer Points to a buffer where the UDPServer IP will be copied
 *  \param nUDPServer Length of the strUDPServer buffer
 *  \param strReg1 Points to a buffer there the 1st register string will be copied
 *  \param nReg1 Length of strReg1
 *  \param strReg2 Points to a buffer there the 2nd register string will be copied
 *  \param nReg2 Length of strReg2
 *  
 *  Detailed description should go here
 *
 *  Return values:
 *    - 0 Connected box
 *    - 1 Unconnected box
 *    - -1 Error
 *
 */
//int firstConfig(int keypad, char *passwd, char *strVersion, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, char *strReg1, int nReg1, char *strReg2, int nReg2)

//int firstConfig(int keypad, char *passwd, char *passwdA, char *passwdB, char *strVersion, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, char *strReg1, int nReg1, char *strReg2, int nReg2, void(fnClearConfigParser)(),  int(fnParseConfigFile)(), char *modeFTP)
int firstConfig(int keypad, char *passwd, char *passwdA, char *passwdB, char *strVersion, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, char *strReg1, int nReg1, char *strReg2, int nReg2, void(fnClearConfigParser)(),  int(fnParseConfigFile)(), char *modeFTP, int modeAuto)//5.99M
{
	char buf[41], *aux;
	char modos[15][21];
	int nModos;
	//char strFirstMsg[safeStrLen(MSG_INICIO_0) + 1];
	int nRet = 0, ret;
	int nMenu = 1;//MB Abril 2011
	int bExit = 0;
	int retVal = 0;
	int nIdiomas;
	char idiomas[10][21];
	extern int logConnection;
	extern pthread_mutex_t logConnLock;
	FILE *fp;
	//5.99M
	char strNserie[7]="", strNomServer[128]="", strFtpIP[16]="", strIdService[20]="", strFTPmode[2]="", strIpFtp[16]="", strFtpPort[10]="", strUser[51]="", strPassw[51]="", strIdioma[3]="";
	
	
#ifdef YUXING
    char *opcion ,buf2[41];
#endif

	
	//if(YX_API_WIFI_Net_InitWLAN()==-1)
	if(YX_API_WIFI_Set_DevName("rausb0") != 0 )
	{
		strcpy(modos[0], "ADSL");
		strcpy(modos[1], "RTB");
		if(YX_API_3G_Net_Detect()<0)
		{
			TRACE(DEBUG_CRITICAL, "Modulo 3g desactivado %i valor\n", YX_API_3G_Net_Detect());
			nModos=2;
		}
		else
		{
			TRACE(DEBUG_CRITICAL, "Modulo 3g activado\n");
			strcpy(modos[2], "3G");
			nModos=3;
		}
		//modos[15][41] = {"RTB", "ADSL"};
	}
	else
	{
		strcpy(modos[0], "ADSL");
		strcpy(modos[1], "RTB");
		strcpy(modos[2], "WIFI");
		nModos=3;
		//modos[15][41] = {"RTB", "ADSL", "WIFI", "3G"};
	}
	// Primero es necesario copiar el fichero inicial de configuracion RTB.INI en el fichero que se
	// utilizará para almacenar los parámetros de configuracion de la conexion RTB en caso de que este exista.
	if (existsFile(RTB_INI_FILE)) cpFile(RTB_INI_FILE, RTB_CONFIG);


	//MB Febrero 2012 primero mostramos la opcion autoinstalable

//#ifdef YUXING
	nIdiomas = dameIdiomas(idiomas);
	if(nIdiomas > 0){ 
	fp = fopen(LANG_CONF, "w+");
			if(fp != NULL){
				fprintf(fp, "IDIOMA=ENGLISH");
				fflush(fp);
				fclose(fp);
				leeConfIdioma(); //showMessage(keypad, -1, MSG_MULTI_2_1, MSG_MULTI_2_0, 3, 4);
			}
	}
//	retVal = showMessageExt(keypad, -1, MSG_MENU_INFOAUT, MSG_AUTOMAC, 4, buf2, 41, 3, 4);
//    if (retVal == KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
//	{
//		opcion = strstr(buf2, ":");
//		if(opcion[2] == 'N') 
//		{
//			nMenu = 1;
//			autoinst = 0;
//			
//		}
//		else
//		{
//			nMenu = 14;
//			autoinst = 1;
//		}
//	}
//	else
//	{
//		nMenu = 1;
//		autoinst = 0;
//	}

//#endif

	//5.99M
	/// directamente va a buscar red menu 14
	autoinst = modeAuto;
	if(autoinst)
	{
		nMenu = 14;
	}

	else if(!autoinst)
	{
	nMenu = 2;
	autoinst = 0;
	TRACE(DEBUG_CRITICAL, "MODO MANUALLLLLLLLLLLLLLLLLLLLLLLLLLLLLL\n");
	//Leemos los ficheros de idioma que hay en la caja
	nIdiomas = dameIdiomas(idiomas);
	//Si no esta el castellano, lo incluimos (por defecto!)
	//for(i = 0; i < nIdiomas; i++)
	//if(strcmp(idiomas[i], "CASTELLANO") == 0 || strcmp(idiomas[i], "ESPAÑOL") == 0)
	//encontrado = 1;
	//if(!encontrado)
	//strcpy(idiomas[nIdiomas++], "CASTELLANO");
	if(nIdiomas > 0){ //que por lo menos haya uno que mostrar
		//5.99Q
		showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
		showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_7, 6, 7);
		aux = selecciona(keypad, MSG_MULTI_3, MSG_MULTI_4, idiomas, nIdiomas, 3, 4);
		if(aux != NULL){
			fp = fopen(LANG_CONF, "w+");
			if(fp != NULL){
				fprintf(fp, "IDIOMA=%s", aux);
				fflush(fp);
				fclose(fp);
				if(leeConfIdioma() != 0) showMessage(keypad, -1, MSG_MULTI_2_1, MSG_MULTI_2_0, 3, 4);
			}
		}
		else {
			remove(LANG_CONF);
			leeConfIdioma();
		}
	}
	//5.99M Leemos archivo de datos core si existe
	


	if((fp = fopen(AUTO_CNF_FILE, "r")))
	  {
		
		fscanf(fp, "SN=%s\n", strNserie);
		fscanf(fp, "NOMSR=%s\n", strNomServer);
		fscanf(fp, "IPSR=%s\n", strFtpIP);
		fscanf(fp, "IDSV=%s\n", strIdService);
		fscanf(fp, "MODEFTP=%s\n", strFTPmode);
		fscanf(fp, "IPFTP=%s\n", strIpFtp);
		fscanf(fp, "PORTFTP=%s\n", strFtpPort);
		fscanf(fp, "UFTP=%s\n", strUser);
		fscanf(fp, "PWFTP=%s\n", strPassw);
		fscanf(fp, "IDIOMA=%s\n", strIdioma);
  		fclose(fp);
	  }
	}
    //MB Abril 2011 quitamos mensaje de inicio
	/*bzero(strFirstMsg, safeStrLen(MSG_INICIO_0) + 1);
	strncpy(strFirstMsg, MSG_INICIO_0, safeStrLen(MSG_INICIO_0));
	memcpy(&strFirstMsg[9], strVersion, safeStrLen(strVersion));

	while(showMessage(keypad, -1, strFirstMsg, MSG_INICIO_1) != KEY_STANDBY);*/
	while(!bExit)
	{
		switch(nMenu)
		{
			case 0:
				nRet = dateMenuConfig(keypad);
				switch(nRet)
				{
					case KEY_PAUSE: //febrero 2013 cambio KEY_MENU por KEY_PAUSE /*nMenu = 1;*/nMenu = 12; break;//MB Abril 2011
					case KEY_MENU: break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
				}
			break;
			case 1:
				/*nRet = passwordMenu(keypad, passwd);
				switch(nRet){
					case KEY_MENU: nMenu = 2;  break;
					case KEY_PAUSE: nMenu = 0; break;
					default: showMessage(keypad, -1, MSG_BAD_PASSWD_0, MSG_TECLA_CONF);break;
				}*/
					//MB Enero 2011

					//nRet = passwordMenu(keypad, passwd, passwdA, passwdB, 3, 4);//MB Noviembre 2011

					//TRACE(DEBUG_CRITICAL, "nret vale %d\n", nRet);
					//switch(nRet)
					//{
					//	case KEY_PAUSE: //febrero 2013 cambio KEY_MENU por KEY_PAUSE 
					//		/*langs(keypad);*/
					//		TRACE(DEBUG_CRITICAL, "11911 %d\n", nRet);
					//		nMenu = 2;  
					//		break;
					//	case KEY_MENU: //febrero 2013 cambio KEY_PAUSE por KEY_MENU
					//		nMenu = 1;
					//		break;
					//	case 5:
					//		/*langs(keypad);*/
					//		TRACE(DEBUG_CRITICAL, "99199 %d\n", nRet);
					//		nMenu = 8; 
					//		TRACE(DEBUG_CRITICAL, "Contraseña 99199\n");
					//		break;//MB Enero 2011
					//	case 6://MB Noviembre 2011
					//		TRACE(DEBUG_CRITICAL, "90009 %d\n", nRet);
					//		nMenu = 13; 
					//		TRACE(DEBUG_CRITICAL, "Contraseña 90009\n");
					//		break;

					//	default: showMessage(keypad, -1, MSG_BAD_PASSWD_0, MSG_TECLA_CONF, 3, 4);
					//			 nMenu = 1; //Marzo 2013
					//		break;
					//}5.99M
				
			break;
			case 2:
				//nRet = registerMenuConfig(keypad, strReg1, nReg1, strReg2, nReg2);
				//5.99M
				nRet = registerMenuConfig(keypad, strReg1, nReg1, strReg2, nReg2, strNserie, strIdService);
				switch(nRet){
					case KEY_PAUSE: nMenu = 3;  break;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
					case KEY_MENU: nMenu = 2; break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
				}
			break;
			case 3:
				//Aqui se indica si hay conexion: S/N
				showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
				showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_7, 5, 7);
			    showMessage(-1, 0, " ", " ", 1, 6);//5.99M
				nRet = showMessageExt(keypad, -1, MSG_RED1_0, MSG_RED7_1, 4, buf, 41, 3, 4);
				switch(nRet)
				{
					case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE 
						//for(i = 0; i < 21; i++)
						//TRACE(DEBUG_CRITICAL, "Vale %c\n", buf[i]);
						//MB Junio 2011 para mensajes en INGLES
						if(buf[strlen(buf)-1] == 'S' || buf[strlen(buf)-1] == 'Y'){
							retVal = 0;
							nMenu = 4;
						}
						else
						{
							retVal = 10;
							/*nMenu = 8;*/
							nMenu = 12;//MB Enero 2011
						}
					break;
					case KEY_MENU: nMenu = 2; break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
				}
				//Aqui se indica el modo: RTB o LAN
				if(retVal == 0 && nMenu == 4){
					TRACE(DEBUG_CRITICAL, "Entrando\n");
					TRACE(DEBUG_CRITICAL, "modos 1%s 2%s 3%s\n", modos[0], modos[1], modos[2]);
					aux = selecciona(keypad, MSG_RED1_0, MSG_CONEX_0, modos, nModos, 3, 4);
					if(aux != NULL){
						TRACE(DEBUG_CRITICAL, "Entrando2 %s\n", aux);
						if(strcmp(aux, "RTB") == 0) nMenu = 7; //menu de configuracion RTB
						else if(strcmp(aux, "WIFI") == 0) 
						{
							showMessage(-1, 0, MSG_CON_RED, " ", 3, 4);
							nMenu = 15;
						}
						else if(strcmp(aux, "3G") == 0) nMenu = 16;
						else nMenu = 4;
					}
					else nMenu = 2; //otra vez a introducir los codigos
				}
			break;
			case 4:
				nRet = networkMenuConfig(keypad, 1);
				switch(nRet)
				{
					case KEY_PAUSE: nMenu = 5; break;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
					case KEY_MENU: nMenu = 3; break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
				}
			break;
			case 5:
				//nRet = registerServersMenuConfig(keypad, strFTPServer, nFTPServer, strUDPServer, nUDPServer, modeFTP);
				nRet = registerServersMenuConfig(keypad, strFTPServer, nFTPServer, strUDPServer, nUDPServer, modeFTP, strIpFtp, strFTPmode);//5.99M
				switch(nRet){
					case KEY_PAUSE: nMenu = 6; break;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
					case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
						nMenu = 3;
						if(estaPPPConectado())
						{
							desconectaPPP();
							connectedBox = 0;
						}
					break;
				}
			break;
			case 6:
				// Configuración del password de acceso al servidor FTP
				showMessage(-1, 0, " ", MSG_LIST_INFO_7, 2, 7);//5.99M
				showMessage(-1, 0, " ", " ", 2, 6);//5.99M
				showMessage(-1, 0, MSG_INST_0, MSG_LIST_INFO_7, 0, 7);
				nRet = showMessageExt(keypad, -1, MSG_PASS_FTP, MSG_PASS_FTP_1, 4, buf, 41, 3, 4);
				switch(nRet)
				{
					//MB Junio 2011 para idiomas
					case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE 
						if(buf[strlen(buf)-1] == 'S' || buf[strlen(buf)-1] == 'Y') {
							if(configuraConexion(keypad, strUser, strPassw) == -1) nMenu = 5;//5.99M
							else nMenu = 12;/*nMenu = 8;*///MB Enero 2011
						}
						else nMenu = 12;//MB Enero 2011 nMenu= 8;
					break;
					case KEY_MENU: nMenu = 5; break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
				}
				break;
			case 7:
				// Menu de configuracion de RTB
				TRACE(DEBUG_CRITICAL, "RTB\n");
				if(RTBMenuConfig(keypad, 1) == -1){
					nMenu = 3; //volvemos atras a partir de con conexion
					TRACE(DEBUG_CRITICAL, "Nos salimos y vamos al 3\n");
				}
				else
				{
					//nos conectamos con el servidor remoto
					pthread_mutex_lock(&logConnLock);
					logConnection = 1;
					pthread_mutex_unlock(&logConnLock);
					showMessage(-1, 0, " ", " ",  1, 2);
				    showMessage(-1, 0, " ", " ",  3, 4);
					showMessage(-1, 0, " ", " ",  5, 6);
					ret = conectaPPP(3, 7);
					if(ret == PPP_CONNECTED)
					{
						nMenu = 5; //configuramos los servidores tcp y udp
						connectedBox = 2;
					}
					while(ret != PPP_CONNECTED)
					{
						//febrero 2013 cambio KEY_MENU por KEY_PAUSE
						if(showMessage(keypad, 1, MSG_MENU_REIN, MSG_PAUSA_CAM, 3, 4) != KEY_PAUSE)
						{
							nMenu = 3; //volvemos atras
							ret = PPP_CONNECTED; //salimos del bucle
						}
						else
						{//pulsamos reintentar
							showMessage(-1, 0, " ", " ",  1, 2);
							showMessage(-1, 0, " ", " ",  3, 4);
							ret = conectaPPP(3, 7);
							if(ret == PPP_CONNECTED)
							{
								nMenu = 5; //configuramos los servidores tcp y udp
								connectedBox = 2;
							}
						}
					}
					pthread_mutex_lock(&logConnLock);
					logConnection = 0;
					pthread_mutex_unlock(&logConnLock);
				}
			break;
			//MB ENERO 2011
			case 8: 
				//Usuario introducce numero de serie
				nRet = registerMenuConfigA(keypad, strReg1, nReg1, strReg2, nReg2);
					TRACE(DEBUG_CRITICAL, "digito control int %d\n", control);
				switch(nRet){
							case KEY_PAUSE: //febrero 2013 cambio KEY_MENU por KEY_PAUSE 
								//Procesos mandar y recibir del server
								nMenu = 9;
								break;
								
								case KEY_MENU: nMenu = 1; break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
							}
				break;

			case 9:
				TRACE(DEBUG_CRITICAL, " vamos al 9\n");
				nRet = networkMenuConfigA(keypad);
				switch(nRet){
						case KEY_PAUSE: //febrero 2013 cambio KEY_MENU por KEY_PAUSE 
								nMenu = 10;
								break;

						case KEY_MENU: nMenu = 1; break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
						case 0: 
								nMenu = 10;
								break;
					default:
					break;
				}
			break;

			case 10:  
				//Aqui se indica si hay wan con servidor: S/N
				TRACE(DEBUG_CRITICAL, " vamos al 10\n");
				TRACE(DEBUG_CRITICAL, "digito control int %d\n", control);
				if ( control >= 0 && control < 2)
				{
					
					nRet = networkDefaultFTP(keypad, strFTPServer, strUDPServer);
					if(!nRet)
					{
							
						if (control==1)
							nMenu = 11;
						else
							nMenu = 12;//Falta defecto password
					}
					else
					{
						if (rtb)
						{
							nMenu = 3;
							rtb = 0;
							if(estaPPPConectado()) desconectaPPP();
						}
						nMenu = 8;
					}
									
				}
				else if (control >=2 && control < 4)
				{
					retVal = 0;
					TRACE(DEBUG_CRITICAL, "Antes de llamada\n");
					nRet=networkMenuFTP(keypad, strFTPServer, strUDPServer, 1);
					switch(nRet)
					{
						case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE 
							if (control==2)
								nMenu = 11;
							else
								nMenu = 12;//Falta defecto password
							break;
						case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU 
							if (rtb)
							{
								nMenu = 3;
								rtb = 0;
								if(estaPPPConectado()) desconectaPPP();
							}
							else
							{
								nMenu = 8;
							}
							break;
					}
					
				}
				else
				{
					nMenu = 8;
				}

				break;

			case 11:
				// Configuración del password de acceso al servidor FTP				
				 
				if(configuraConexion(keypad, strUser, strPassw) == -1)//5.99M
				{
				 if (control >=2 && control < 4)
					nMenu = 10;
				 else
					 nMenu = 8;
				}
				else nMenu = 12;

			break;
			case 12: bExit = -1; break;
			//case 13://MB Noviembre 2011
			//	//Menu-dhcp? 1Test UDP-2Test FTP-3Salir
			//	nRet = networkMenuConfig(keypad, 1);
			//	switch(nRet)
			//	{
			//		case KEY_MENU: nMenu = 1; break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
			//		case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE 
			//		//nRet = registerServersMenuConfig(keypad, strFTPServer, nFTPServer, strUDPServer, nUDPServer, modeFTP);
			//		nRet = registerServersMenuConfig(keypad, strFTPServer, nFTPServer, strUDPServer, nUDPServer, modeFTP, strIpFtp, strFTPmode);//5.99M
			//		switch(nRet){
			//
			//		case KEY_MENU: nMenu = 13;break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
			//		case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE 
			//			menuTest(keypad);
			//			break;
			//		}
			//		break;
			//			

			//	}
			//	
			//	break;5.99M
#ifdef YUXING
			//MB Diciembre 2011 registro por MAC
			case 14:
				// Configurar como DHCP y 190
				nRet = networkMenuConfigA(keypad);
				
				switch(nRet){
						case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE  
									break;

						case KEY_MENU: nMenu = 14; break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
						case 0: 
							break;
						case -1: 
							return 6;
							break;
					default:
					break;
				}
				nRet = networkDefaultFTPMAC(keypad, strFTPServer, strUDPServer);
				retVal= 5;
				nMenu = 12;
			break;
			
#endif 
			case 15:

                		

                		// Escaneamos lista de WIFIS

                		//nRet = scanWifi(keypad, 0);
						nRet = scanWifi(keypad);//5.99M

                		switch(nRet)

                		{

                    			case 0: nMenu = 5; break;

								//Sin wifi
								case 1:
									showMessage(keypad, 0, MSG_CON_ERR_2, MSG_TECLA_CONF,  3, 4);
									nMenu = 3; 
									break;
									
								//Redes no detectadas
								case 2: 
									showMessage(keypad, 0, MSG_WIFI_0, MSG_TECLA_CONF,  3, 4);
									nMenu = 3; 
									break;
								//Error Clave
								case 3:
									showMessage(keypad, 0, MSG_RTB_ERR1, MSG_TECLA_CONF,  3, 4);
									nMenu = 3;
									break;
								//Error password
								case 4: 
									showMessage(keypad, 0, MSG_RTB_ERR1, MSG_TECLA_CONF,  3, 4);
									nMenu = 3;
									break;

                    			default: nMenu = 3; break;

                		}

                	break;

			 case 16:

						nRet = MobileMenuConfig(keypad, 1);

                		switch(nRet)

                		{

                    			case 0: nMenu = 5; break;

                    			default: nMenu = 3; break;

                		}

                	break;

			default:
			break;
		}
	}
	TRACE(DEBUG_CRITICAL, "SALIENDO!!!!!!\n");
	return retVal;
}


/*! \fn int menuAdminConfig(int keypad, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, int(fnForce)(), int(fnLocalUpdate)(), void(fnClean)())
 *  \brief Shows the admin config menu
 *  \param keypad
 *  \param strFTPServer
 *  \param nFTPServer
 *  \param strUDPServer
 *  \param nUDPServer
 *  \param fnForce
 *  \param fnLocalUpdate
 *  \param fnClean
 *  \param fnCanalBlock
 *
 *  Detailed description should go here
 *
 */
//int menuAdminConfig(int keypad, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, int(fnForce)(), int(fnLocalUpdate)(), void(fnClean)(), void(fnClearExit)(), void(fnCanalBlock)())
int menuAdminConfig(int keypad, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, int(fnForce)(), int(fnLocalUpdate)(), void(fnClean)(), void(fnClearExit)(), void(fnCanalBlock)(), void(fnClearConfigParser)(),  void(fnParseConfigFile)())
{
  int nOption = 0;
  int bExit = 0;
  int retVal;
  /*extern int connectedBox;*/
  char key;
  //char *aMenu[MAX_ADMIN_OPTIONS] = {MSG_ADMIN_MENU_1, MSG_ADMIN_MENU_2, MSG_ADMIN_MENU_3, MSG_ADMIN_MENU_4, MSG_ADMIN_MENU_5};
  //MB Enero 2011
  char *aMenu[MAX_ADMIN_OPTIONS] = {MSG_ADMIN_MENU_1, MSG_ADMIN_MENU_2, MSG_ADMIN_MENU_3, MSG_ADMIN_MENU_4, MSG_ADMIN_MENU_5, MSG_ADMIN_MENU_6};//Marzo 2013 modo FTP
  char strTmp[STRLEN], strLimp[STRLEN];
  char *opcion ,buf[41];
  //Marzo 2013
  char opcionesFtp[15][21] = {"ACT", "PASV"}, opcionFtp[5]="";  
  char *seleccion;
  char modeFtpC[2]="";
  FILE *fp = NULL;

  //MB Enero 2011
  char strFtpIP[64] = "213.098.254.172";
  char strUdpIP[64] = "213.098.254.172";


  showMessage(-1, 0, MSG_MENU_INFO, aMenu[nOption], 5, 6);

#ifdef YUXING
  while(!bExit && (key = capturaTeclaYuxing()) )
#endif

  {
	TRACE(DEBUG_ERROR, "Otra mas\n");
    	switch(key)
    	{
      		case KEY_CHANNEL_PLUS:    // Channel+ (Right)
        	break;
      		case KEY_CHANNEL_MINUS:   // Channel- (Left)
        	break;
      		case KEY_VOL_PLUS:        // Volume+ (Up)
        		nOption--;//febrero 2013 cambiamos orden de decremento incremeto
        		/*if(nOption >= MAX_ADMIN_OPTIONS) nOption = 0;*/
				if(nOption < 0) nOption = MAX_ADMIN_OPTIONS - 1;
        	break;
      		case KEY_VOL_MINUS:       // Volume- (Down)
        		nOption++;//febrero 2013 cambiamos orden de decremento incremeto
        		/*if(nOption < 0) nOption = MAX_ADMIN_OPTIONS - 1;*/
				if(nOption >= MAX_ADMIN_OPTIONS) nOption = 0;
        	break;
      		case KEY_PAUSE: //febrero 2013 cambio KEY_MENU por KEY_PAUSE          // Ok
        		switch(nOption)
				{
//					case 0:
//						retVal = changeConfig(keypad);
//						//bExit = -1;
//						break;
//					break;
//          			case 1://febrero 2013
//            			// Review configuration
//				  //#ifdef NETGEM
//            				if (fnClearExit)
//					  //#endif
//            				{
//	    					TRACE(DEBUG_CRITICAL, "ConnectedBox vale %d\n", connectedBox);
//	    					if (connectedBox == 0)
//	    					{
//	    						showMessage(keypad, 0, MSG_NO_CON, MSG_PRESS_KEY,  5, 6);
//	    						break;
//	    					}
//	    					if (connectedBox == 2){
//	      						retVal = RTBMenuConfig(keypad, 0);
//	      						if(retVal == 0) retVal = KEY_PAUSE;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
//	      						else retVal = KEY_MENU;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
//	    					}
//
//							if (connectedBox3G){
//
//								retVal = changepwd3G(keypad);
//
//                				if(retVal == 0) retVal = KEY_PAUSE;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
//	      						else retVal = KEY_MENU;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
//								
//
//							}
//							if ((connectedBox == 3) || connectedWifi){
//
//								showMessage(-1, 0, MSG_CON_RED, MSG_WAIT, 5, 6);
//								//retVal = scanWifi(keypad, 1);
//								retVal = scanWifi(keypad);//5.99M
//
//
//                				if(retVal == 0) retVal = KEY_PAUSE;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
//	      						else retVal = KEY_MENU;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
//								
//
//							}
//	    					else /*retVal = networkMenuConfig(keypad);*///MB Enero 2011
//							{
//								retVal = networkMenuConfig(keypad, 0);
//								switch(retVal)
//								{
//								case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
//									retVal = showMessage(keypad, 0, MSG_ADMIN_MENU_2_2, MSG_PRESS_KEY, 5, 6);
//									if (retVal != KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE  
//									{
//										//nOption = 1; 
//										break;
//									}
//									
//									break;
//								case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
//									break;
//								default:
//                  				break;
//								}
//							}
//            					//showMessage(keypad, 0, MSG_ADMIN_MENU_2_2, MSG_PRESS_KEY);//MB Enero 2011
//							if (retVal == KEY_PAUSE)//MB Abril 2011 //febrero 2013 cambio KEY_MENU por KEY_PAUSE 
//
//#ifdef YUXING
//						bExit = -1;
//
//#endif
//            				}
//            			break;
//          			case 2://febrero 2013
//            			// Local update
//				  //#ifdef NETGEM
//            				if(fnLocalUpdate)
//					  //#endif
//            				{
//						showMessage(-1, 0, MSG_ADMIN_MENU_3_1, MSG_WAIT, 5, 6);
//						//#ifdef NETGEM
//              					switch(fnLocalUpdate())
//              					{
//                					case 0:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_1, MSG_PRESS_KEY, 5, 6);
//                  					break;
//                					case 1:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_2, MSG_PRESS_KEY, 5, 6);
//                  					break;
//                					case 2:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_3, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									//By MB Julio 2009. Para mostrar mensaje en actualizacion de My.cun y My.ini
//									case 3:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_5, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 4:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_6, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 5:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_7, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 6:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_8, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 7:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_9, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 8:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_10, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									//Septiembre2009
//									case 9:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_11, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 10:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_12, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 11:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_13, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 12:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_14, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 13:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_15, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 14:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_16, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 15:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_17, MSG_PRESS_KEY, 5, 6);
//                  					break;
//									case 16:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_18, MSG_PRESS_KEY, 5, 6);
//                					default:
//                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_4, MSG_PRESS_KEY, 5, 6);
//                  					break;
//              					}
//						//#else
//              					//sleep(5);
//						//#endif
//            				}
//            			break;
//          			case 3://febrero 2013
//				// Clean
//					
//					bzero(strTmp, STRLEN);
//					//strcpy(strLimp,"%c");
//					strncat(strLimp, MSG_ADMIN_MENU_4, STRLEN);
//					snprintf(strTmp, STRLEN, MSG_LIMPIA, 'S');
//					retVal = showMessageExt(keypad, -1, MSG_ADMIN_MENU_4, strTmp, 6, buf, 41, 5, 6);
//					if (retVal != KEY_PAUSE) break; //febrero 2013 cambio KEY_MENU por KEY_PAUSE
//					opcion = strstr(buf, ":");
//            				if(opcion[2] == 'N') break;
//					//#ifdef NETGEM
//					//if(fnClean)
//					//#endif
//					{
//						showMessage(-1, 0, MSG_ADMIN_MENU_4_1, MSG_WAIT, 5, 6);
//						//#ifdef NETGEM
//						fnClean();
//						//#else
//						//sleep(5);
//						//#endif
//						showMessage(keypad, 0, MSG_ADMIN_MENU_4_2, MSG_PRESS_KEY, 5, 6);
//					}
//          			break;
//				case 4://febrero 2013
//          			// Bloquear Canales
//				  //#ifdef NETGEM
//          				if(fnCanalBlock) fnCanalBlock();
//					//#endif
//          			break;
//          			default:
//            			// ¿uh?
//            			break;
//						//MB Noviembre 2010
//				 case 5://febrero 2013
//				  // Review FTP_UDP
//				 		if (fnClearExit)
//						{
//	    					TRACE(DEBUG_CRITICAL, "ConnectedBox vale %d\n", connectedBox);
//	    					 
//								if (connectedBox == 0)
//	    						{
//	    						showMessage(keypad, 0, MSG_NO_CON, MSG_PRESS_KEY, 5, 6);
//	    						break;
//	    						}
//								
//								TRACE(DEBUG_CRITICAL, "Antes de llamada\n");
//								
//								retVal = networkMenuFTP(keypad, strFtpIP, strUdpIP, 0);
//								switch(retVal)
//								{
//								case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
//
//																		 
//									retVal = showMessage(keypad, 0, MSG_ADMIN_MENU_2_6, MSG_PRESS_KEY, 5, 6);
//									if (retVal != KEY_PAUSE) break;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
//									if (!iniUpt)
//									{
//									
//									TRACE(DEBUG_CRITICAL,"Antes de parsear ini por cambio FTP en menu\n");
//									fnClearConfigParser();
//							
//									fnParseConfigFile();
//									TRACE(DEBUG_CRITICAL,"Tras parsear el nuevo fichero FTP\n");
//									}
//
//#ifdef YUXING
//											bExit = -1;
//#endif
//
//									break;
//									case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU 
//										nOption = 5; break;
//									default:
//                  					break;
//								}
//						}
//														
//            					
//								break;
//				 case 6://Marzo 2013 modo ftp
//
//						strcpy(opcionesFtp[0], MSG_FTP_1);
//  						strcpy(opcionesFtp[1], MSG_FTP_0);
//						
//						seleccion = selecciona(keypad, MSG_FTP_2, "", opcionesFtp, 2, 5, 6);//Modificacion para Hybroad numero de linea
//						if (seleccion == NULL) {
//  							nOption = 6;
//  							break;
//  						}
//						if(strstr(seleccion, "ACT"))
//						{
//  						strcpy(opcionFtp, "ACT");
//						strcpy(modeFtpC, "A");
//						}
//						else if(strstr(seleccion, "PASV"))
//						{
//  						strcpy(opcionFtp, "PASV");
//						strcpy(modeFtpC, "P");
//						}
//						fp = fopen(MODEFTP, "w+");
//						  if(fp != NULL){
//							fprintf(fp, "MODE=%s\n", modeFtpC);
//							fflush(fp);
//							fsync(fileno(fp));
//							fclose(fp);
//							
//						  }
//						  strcpy(modeFtpG, modeFtpC);
//						  TRACE(DEBUG_CRITICAL, "El modo FTP Manual!!!! es %s\n", modeFtpG); 
//						  
//  						nOption = 6;
//					  
//				  break;

				case 0:
						retVal = changeConfig(keypad);
						//bExit = -1;
						break;
					
				case 1://5.99M
						//WiFi
					// Escaneamos lista de WIFIS
						showMessage(-1, 0, MSG_WIFI_3, MSG_WIFI_4, 5, 6);
						TRACE(DEBUG_CRITICAL, "wifi!!!!!!\n");
                		//nRet = scanWifi(keypad, 1);
						retVal = scanWifi(keypad);//5.99m

                		switch(retVal)

                		{

                    			case 0: 
									remove(CONNFILE);
									remove(CONFIG_FILE);
									remove(MOBILE_CONFIG);
									remove(RTB_CONFIG);
									showMessage(keypad, 1, MSG_ADMIN_MENU_2_2, MSG_TECLA_CONF, 5, 6);
									
                                    if ((fp = fopen(CONNFILE, "w"))!=NULL)
                                    {
                                        fsync(fileno(fp));
                                        fclose(fp);
                                    }
									connectedBox = 3;
									connectedWifi = 1;
                      				bExit = -1; break;

								//Sin wifi
								case 1:
									showMessage(keypad, 0, MSG_CON_ERR_2, MSG_TECLA_CONF,  5, 6);
									nOption = 0; 
									break;
									
								//Redes no detectadas
								case 2: 
									showMessage(keypad, 0, MSG_WIFI_0, MSG_TECLA_CONF,  5, 6);
									nOption = 0; 
									break;
								//Error Clave
								case 3:
									showMessage(keypad, 0, MSG_RTB_ERR1, MSG_TECLA_CONF,  5, 6);
									nOption = 0;
									break;
								//Error password
								case 4: 
									showMessage(keypad, 0, MSG_RTB_ERR1, MSG_TECLA_CONF,  5, 6);
									nOption = 0;
									break;

                    			default: nOption = 0; break;

                		}

                	
						break;
          	
				case 2://febrero 2013
          			// Bloquear Canales
				  //#ifdef NETGEM
          				if(fnCanalBlock) fnCanalBlock();
					//#endif
          			break;
          			default:
            			// ¿uh?
            			break;
						//MB Noviembre 2010
				 case 3://febrero 2013
				  // Review FTP_UDP
				 		if (fnClearExit)
						{
	    					TRACE(DEBUG_CRITICAL, "ConnectedBox vale %d\n", connectedBox);
	    					 
								if (connectedBox == 0)
	    						{
	    						showMessage(keypad, 0, MSG_NO_CON, MSG_PRESS_KEY, 5, 6);
								//6.00 PLAT 298
								writeLogConexion("ERRORFTP#Caja sin conexion", 1);
	    						break;
	    						}
								
								TRACE(DEBUG_CRITICAL, "Antes de llamada\n");
								
								retVal = networkMenuFTP(keypad, strFtpIP, strUdpIP, 0);
								switch(retVal)
								{
								case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE

																		 
									retVal = showMessage(keypad, 0, MSG_ADMIN_MENU_2_6, MSG_PRESS_KEY, 5, 6);
									if (retVal != KEY_PAUSE) break;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
									if (!iniUpt)
									{
									
									TRACE(DEBUG_CRITICAL,"Antes de parsear ini por cambio FTP en menu\n");
									fnClearConfigParser();
							
									fnParseConfigFile();
									TRACE(DEBUG_CRITICAL,"Tras parsear el nuevo fichero FTP\n");
									}

#ifdef YUXING
											bExit = -1;
#endif

									break;
									case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU 
										nOption = 3; break;
									default:
                  					break;
								}
						}
														
            					
								break;
				 case 4://Marzo 2013 modo ftp

						//5.99W plat 659
						if(estaPPPConectado())
						{
							strcpy(opcionesFtp[0], MSG_FTP_0);
							strcpy(opcionesFtp[1], MSG_FTP_1);

						}
					 
						else
						{
							strcpy(opcionesFtp[0], MSG_FTP_1);
  							strcpy(opcionesFtp[1], MSG_FTP_0);
						}
						
						seleccion = selecciona(keypad, MSG_FTP_2, "", opcionesFtp, 2, 5, 6);//Modificacion para Hybroad numero de linea
						if (seleccion == NULL) {
  							nOption = 6;
  							break;
  						}
						if(strstr(seleccion, "ACT"))
						{
  						strcpy(opcionFtp, "ACT");
						strcpy(modeFtpC, "A");
						}
						else if(strstr(seleccion, "PASV"))
						{
  						strcpy(opcionFtp, "PASV");
						strcpy(modeFtpC, "P");
						}
						fp = fopen(MODEFTP, "w+");
						  if(fp != NULL){
							fprintf(fp, "MODE=%s\n", modeFtpC);
							fflush(fp);
							fsync(fileno(fp));
							fclose(fp);
							
						  }
						  strcpy(modeFtpG, modeFtpC);
						  TRACE(DEBUG_CRITICAL, "El modo FTP Manual!!!! es %s\n", modeFtpG); 
						  
  						nOption = 4;
					  
				  break;

				  case 5://febrero 2013
            			// Review configuration
				  //#ifdef NETGEM
            				if (fnClearExit)
					  //#endif
            				{
	    					TRACE(DEBUG_CRITICAL, "ConnectedBox vale %d\n", connectedBox);
	    					if (connectedBox == 0)
	    					{
	    						showMessage(keypad, 0, MSG_NO_CON, MSG_PRESS_KEY,  5, 6);
								//6.00 PLAT 298
								writeLogConexion("ERRORFTP#Caja sin conexion", 1);
	    						break;
	    					}
	    					if (connectedBox == 2){
	      						retVal = RTBMenuConfig(keypad, 0);
	      						if(retVal == 0) retVal = KEY_PAUSE;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
	      						else retVal = KEY_MENU;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
	    					}

							if (connectedBox3G){

								retVal = changepwd3G(keypad);

                				if(retVal == 0) retVal = KEY_PAUSE;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
	      						else retVal = KEY_MENU;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
								

							}
							if ((connectedBox == 3) || connectedWifi){

								showMessage(-1, 0, MSG_CON_RED, MSG_WAIT, 5, 6);
								retVal = scanWifi(keypad);

                				if(retVal == 0) retVal = KEY_PAUSE;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
	      						else retVal = KEY_MENU;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
								

							}
	    					else /*retVal = networkMenuConfig(keypad);*///MB Enero 2011
							{
								retVal = networkMenuConfig(keypad, 0);
								switch(retVal)
								{
								case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
									retVal = showMessage(keypad, 0, MSG_ADMIN_MENU_2_2, MSG_PRESS_KEY, 5, 6);
									if (retVal != KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE  
									{
										//nOption = 1; 
										break;
									}
									
									break;
								case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
									break;
								default:
                  				break;
								}
							}
            					//showMessage(keypad, 0, MSG_ADMIN_MENU_2_2, MSG_PRESS_KEY);//MB Enero 2011
							if (retVal == KEY_PAUSE)//MB Abril 2011 //febrero 2013 cambio KEY_MENU por KEY_PAUSE 

#ifdef YUXING
						bExit = -1;

#endif
            				}
            			break;
				}
        	break;
		
      		case KEY_MENU:  //febrero 2013 cambio  KEY_PAUSE por KEY_MENU// Menu
		
      		case 0:   // EoF
        		bExit = -1;
        	break;
      		default:  // ¿uh?
        	break;
    	}
    	showMessage(-1, 0, MSG_MENU_INFO, aMenu[nOption], 5, 6);
  }
  return 0;
}

/*! \fn int menuConfig(int keypad, char *passwd, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, int(fnForce)(), int(fnLocalUpdate)(), void(fnClean)(), void(fnCanalBlock)())
 *  \brief Shows the main config menu
 *  \param keypad
 *  \param passwd 6 char-long password
 *  \param strFTPServer
 *  \param nFPTServer
 *  \param strUDPServer
 *  \param nUDPServer
 *  \param fnForce
 *  \param fnLocalUpdate
 *  \param fnClean
 *  \param fnCanalBlock
 *
 *  Detailed description should go here
 *
 */
//int menuConfig(int keypad, char *passwd, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, int(fnForce)(), int(fnLocalUpdate)(), void(fnClean)(), void(fnClearExit)(), void (fnCanalBlock)(), void (fnDateChanged)())
int menuConfig(int keypad, char *passwd, char *passwdA, char *passwdB, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, char *versionSw, int(fnForce)(), int(fnLocalUpdate)(), void(fnClean)(), void(fnClearExit)(), void(fnCanalBlock)(), void(fnDateChanged)(), void(fnDeleteOrdMenu)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)(), void(fnPurgarCunMenu)(), void(fnCleanHardDisk)(), void(fnClearConfigParser)(),  void(fnParseConfigFile)())//MB Noviembre 2010
{
  int nOption = 0;
  int bExit = 0, nret = 0;
  //extern int connectedBox;
  int retForce = 0;
  char key;
  char *aMenu[MAX_OPTIONS] = {MSG_MENU_1, MSG_MENU_2,  MSG_MENU_3, MSG_MENU_4, MSG_MENU_5};//5.98 menu autodiagnostico

  showMessage(-1, 0, MSG_MENU_INFO, aMenu[nOption], 5, 6);

#ifdef YUXING
    while(!bExit && (key = capturaTeclaYuxing()) )
#endif

  {
  	switch(key)
    	{
      		case KEY_CHANNEL_PLUS:  // Channel+ (Right)
        	break;
      		case KEY_CHANNEL_MINUS: // Channel- (Left)
        	break;
      		case KEY_VOL_PLUS:      // Volume+ (Up)
        		nOption--;//febrero 2013 cambiamos orden de decremento incremeto
        		//if(nOption >= MAX_OPTIONS) nOption = 0;
				if(nOption < 0) nOption = MAX_OPTIONS - 1;
        	break;
      		case KEY_VOL_MINUS:     // Volume- (Down)
        		nOption++;//febrero 2013 cambiamos orden de decremento incremeto
        		//if(nOption < 0) nOption = MAX_OPTIONS - 1;
				if(nOption >= MAX_OPTIONS) nOption = 0;
        	break;
      		case KEY_PAUSE:     //febrero 2013 cambio KEY_MENU por KEY_PAUSE     // Ok
        		switch(nOption)
				{
					case 0:// febrero 2013 movemos forzado de conexion
            			// Force conection
        				if (connectedBox == 0)
	    				{
	    					showMessage(keypad, 0, MSG_NO_CON, MSG_PRESS_KEY, 5, 6);
							//6.00 PLAT 298
							writeLogConexion("ERRORFTP#Caja sin conexion", 1);
	    					break;
	    				}
					
        				if(fnForce)
					  
        				{
							
         					retForce = fnForce();
							
							TRACE(DEBUG_CRITICAL, "despues de rettttttty\n");
														
							switch(retForce)
							{
								case 0:
									showMessage(keypad, 0, MSG_ADMIN_MENU_1_2, MSG_PRESS_KEY,  5, 6);
								break;
								case 1:
									showMessage(-1, 0, MSG_CON_ERR_1, MSG_CON_ERR_2,  5, 6);
									sleep(3);
								break;
								case 2:
									showMessage(keypad, 0, MSG_CON_ERR_3, MSG_PRESS_KEY,  5, 6);
								break;
								case 3:
									showMessage(keypad, 0, MSG_CON_ERR_4, MSG_PRESS_KEY,  5, 6);
								break;
								case 4:
									showMessage(-1, 0, MSG_CONEXION, MSG_WAIT,  5, 6);
									sleep(3);
								break;
								
								case 5:
									writeLogConexion("ERR-2320:Cable de red",1);
									showMessage(keypad, 0, MSG_CON_ERR_6, MSG_PRESS_KEY,  5, 6);
								break;
								case 6:
									writeLogConexion("ERR-2321:Puerto",1);
									showMessage(keypad, 0, MSG_CON_ERR_7, MSG_PRESS_KEY,  5, 6);
								break;
								case 7:
									writeLogConexion("ERR-2322: Firewall",1);
									showMessage(keypad, 0, MSG_CON_ERR_8, MSG_PRESS_KEY,  5, 6);
								break;
								case 8:
									writeLogConexion("ERR-2322: Sin conexion",1);
									showMessage(keypad, 0, MSG_NO_CON, MSG_PRESS_KEY,  5, 6);
								break;
								default:
									showMessage(keypad, 0, MSG_CON_ERR_5, MSG_PRESS_KEY,  5, 6);
								break;
							}
              					/*bExit = -1; */         
						}
						//bExit = -1;
            			break;
					case 1:
						//tarea 40 5.99M
     					nret = menuSettings(keypad, fnDateChanged);
     					nOption = 1;
                       
						
						//febrero 2013
						  // //febrero 2013 cambio KEY_MENU por KEY_PAUSE 
        //    				if (dateMenuConfig(keypad) == KEY_PAUSE) {
								///*if(fnDateChanged)
								//{
								//	bExit = -1;
								//}*/
								//
								//fnDateChanged();
								//bExit = -1;
								////nOption = 1; //5.99K debe salir si no ante un cambio de canal se bloquea pantalla
								//break;	
								//
        //    				}
          			break;
          			case 2://5.99M
	     				//switch(passwordMenu(keypad, passwd))

						//switch(passwordMenu(keypad, passwd, passwdA, passwdB, 5, 6))//MB Noviembre 2011   

						//{
      //        					case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE 
      //           					//menuAdminConfig(keypad, strFTPServer, nFTPServer, strUDPServer, nUDPServer, fnForce, fnLocalUpdate, fnClean, fnClearExit, fnCanalBlock);
      //           					//MB Enero 2011
									menuAdminConfig(keypad, strFTPServer, nFTPServer, strUDPServer, nUDPServer, fnForce, fnLocalUpdate, fnClean, fnClearExit, fnCanalBlock, fnClearConfigParser, fnParseConfigFile);
									bExit = -1;
              			//		break;
              			//		case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
              			//		break;
              			//		default:
                	//				showMessage(keypad, -1, MSG_BAD_PASSWD_0, MSG_TECLA_CONF, 5, 6);
              			//		break;
             				//}
						break;
          			//MB //febrero 2013
					case 3:

						switch(passwordMenu(keypad, passwd, passwdA, passwdB, 5, 6))//MB Noviembre 2011   

             				{
              					/*case 5:*/
								case KEY_PAUSE://5.99
									menuAdminDelete(keypad, versionSw, fnDeleteOrdMenu, fnLocalUpdate, fnDeleteCunMenu, fnDeleteCanMenu, fnPurgarCunMenu, fnCleanHardDisk, fnClean);
                 					bExit = -1;
              					break;
              					case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
              					break;
              					default:
                					showMessage(keypad, -1, MSG_BAD_PASSWD_0, MSG_TECLA_CONF, 5, 6);
              					break;
             				}
          			break;

					case 4://5.98

						
     						nret = menuAdminAutodiag(keypad, versionSw);//5.99M
     					nOption = 4;
          			break;
					
          			default:
            				// ¿uh?
          			break;
        		}
        	break;
		case KEY_MENU: //febrero 2013 cambio KEY_PAUSE por KEY_MENU // Menu
      	case 0:        // EoF
        	bExit = -1;
        	break;
      	default:        // ¿uh?
        	break;
		}
    	showMessage(-1, 0, MSG_MENU_INFO, aMenu[nOption], 5, 6);
  }
  return 0;
}

/*! \fn int configNetworkFromFile()
 *  \brief Configures the network using the config file CONFIG_FILE
 *
 *  This function should be called once the file is created each time the box boots
 *  so the network would be available.
 *
 *  Return codes:
 *    - 0 Success
 *    - 1 DHCP configured
 *    - 2 Fixed IP configured
 *    - -1 Cannot open file
 *    - -2 Invalid DHCP value in config file
 *
 */
int configNetworkFromFile()
{
  int retVal = 0;
  char cDHCP;
  char strLocalIP[16] = "";
  char strNetmask[16] = "";
  char strDefaultgw[16] = "";
  char strDNS1[16] = "";
  char strDNS2[16] = "";
  int nNetmask;
  
  FILE *fp;
//#ifdef NETGEM
  /*char *argv[] = {"/sbin/dhcpcd", "-k", NULL};*///MB Diciembre 2010 para matar en server 
//#endif
  char argv[128];
  snprintf(argv, 128, "dhcpcd -k");
  if((fp = fopen(CONFIG_FILE, "r")))
  {
    fscanf(fp, "DHCP=%c\n", &cDHCP);
    switch(cDHCP)
    {
      case 'S':
	  case 'Y':
        // DHCP
	//#ifdef NETGEM

#ifdef YUXING
		//system("dhcpcd -k");
		//run(argv);
		yos_systemcall_runSystemCMD(argv,NULL);
		sleep(2);
#endif
        network_dhcp();
	//#else
        //nop();
	//#endif
        retVal = 1;
        break;
      case 'N':
        // Fixed IP
        fscanf(fp, "IP=%s\n", strLocalIP);
        fscanf(fp, "MASK=%s\n", strNetmask);
        fscanf(fp, "MASK=%d\n", &nNetmask);
        fscanf(fp, "GW=%s\n", strDefaultgw);
        fscanf(fp, "DNS1=%s\n", strDNS1);
        fscanf(fp, "DNS2=%s\n", strDNS2);

	
	//#ifdef NETGEM
        trimZeroes(strLocalIP);
        trimZeroes(strNetmask);
        trimZeroes(strDefaultgw);
        trimZeroes(strDNS1);
        network_manual(strLocalIP, strNetmask, strDefaultgw, strDNS1, "");
	//#else
        //nop();
	//#endif
        retVal = 2;
        dirEstatico = 1;
        break;
      default:
        retVal = -2;
        break;
    }
    fclose(fp);
  }
  else
    retVal = -1;
  
  return retVal;
}

/*! \fn void showWelcomeMsg(char *strVersion)
 *	\brief
 *	\param strVersion
 *
 *	Detailed description should go here
 *
 */
//void showWelcomeMsg(char *strVersion)febrero 2013
//{
//  /*char strFirstMsg[safeStrLen(MSG_INICIO_0) + 1];*/
//  char strFirstMsg[40];
//  bzero(strFirstMsg, safeStrLen(MSG_INICIO_0) + 1);
//  strncpy(strFirstMsg, MSG_INICIO_0, safeStrLen(MSG_INICIO_0));
//  memcpy(&strFirstMsg[5], strVersion, safeStrLen(strVersion));
//  showMessage(-1, 0, strFirstMsg, MSG_INICIO_1, 5, 6);
//}


//MB Noviembre 2010
/*! \fn int menuAdminDelete(int keypad, void(fnDeleteOrdMenu)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)(), void(fnPurgarCunMenu)(), void(fnCleanHardDisk)())
 *  \brief Shows the admin config menu
 *  \param keypad
 *  \param fnDeleteOrdMenu
 *  \param fnDeleteCunMenu
 *  \param fnDeleteCanMenu
 *  \param fnPurgarCunMenu
 *  \param fnCleanHardDisk
 *  Detailed description should go here
 *
 */
int menuAdminDelete(int keypad, char *versionSw, void(fnDeleteOrdMenu)(), int(fnLocalUpdate)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)(), void(fnPurgarCunMenu)(), void(fnCleanHardDisk)(), void(fnClean)())//5.99M
{
  int nOption = 0;
  int bExit = 0;
  int retVal;
  char key;
  char *aMenuD[MAX_DELETE_OPTIONS] = {MSG_DELETE_MENU_1, MSG_DELETE_MENU_2, MSG_DELETE_MENU_3, MSG_DELETE_MENU_4, MSG_DELETE_MENU_5};//MB diciembre 2011
  char strLimp[STRLEN];
  char *opcion ,buf[41];
  int nIdiomas;
  char idiomas[10][21];
  char *aux;
  FILE *fp;
  //Variables locales para leer datos de ip
  char cmdIP[24];
  int lineCnt, i;
  char line[128], *ptr; 
  char strTmp[STRLEN]="\0", tmpStrIP[16] = "\0", *res = "\0", *tmpBuff = "\0";
  char IpStr[16];
  int k = 0;
  //char verSW = "\0";

  showMessage(-1, 0, MSG_MENU_INFODEL, aMenuD[nOption],  5, 6);

#ifdef YUXING
  while(!bExit && (key = capturaTeclaYuxing()) )
#endif

  {
	TRACE(DEBUG_ERROR, "Otra mas\n");
    	switch(key)
    	{
      		case KEY_CHANNEL_PLUS:    // Channel+ (Right)
        	break;
      		case KEY_CHANNEL_MINUS:   // Channel- (Left)
        	break;
      		case KEY_VOL_PLUS:        // Volume+ (Up)
        		nOption--;//febrero 2013 cambiamos orden de decremento incremeto
        		/*if(nOption >= MAX_DELETE_OPTIONS) nOption = 0;*/
				if(nOption < 0) nOption = MAX_DELETE_OPTIONS - 1;
        	break;
      		case KEY_VOL_MINUS:       // Volume- (Down)
        		nOption++;//febrero 2013 cambiamos orden de decremento incremeto
        		/*if(nOption < 0) nOption = MAX_DELETE_OPTIONS - 1;*/
				if(nOption >= MAX_DELETE_OPTIONS) nOption = 0;
        	break;
      		case KEY_PAUSE:           //febrero 2013 cambio KEY_MENU por KEY_PAUSE // Ok
        		switch(nOption)
				{
          			case 0:
            			//5.99M cambia de 3.3 a 4.1
						//febrero 2013
            			// Local update
				  //#ifdef NETGEM
            				if(fnLocalUpdate)
					  //#endif
            				{
						showMessage(-1, 0, MSG_ADMIN_MENU_3_1, MSG_WAIT, 5, 6);
						//#ifdef NETGEM
              					switch(fnLocalUpdate())
              					{
                					case 0:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_1, MSG_PRESS_KEY, 5, 6);
                  					break;
                					case 1:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_2, MSG_PRESS_KEY, 5, 6);
                  					break;
                					case 2:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_3, MSG_PRESS_KEY, 5, 6);
                  					break;
									//By MB Julio 2009. Para mostrar mensaje en actualizacion de My.cun y My.ini
									case 3:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_5, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 4:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_6, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 5:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_7, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 6:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_8, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 7:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_9, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 8:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_10, MSG_PRESS_KEY, 5, 6);
                  					break;
									//Septiembre2009
									case 9:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_11, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 10:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_12, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 11:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_13, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 12:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_14, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 13:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_15, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 14:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_16, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 15:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_17, MSG_PRESS_KEY, 5, 6);
                  					break;
									case 16:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_18, MSG_PRESS_KEY, 5, 6);
                					default:
                  						showMessage(keypad, 0, MSG_ADMIN_MENU_3_2_4, MSG_PRESS_KEY, 5, 6);
                  					break;
              					}
						//#else
              					//sleep(5);
						//#endif
            				}
							break;
          			case 1:
            			//5.99M cambia de 3.4 a 4.2
						// Clean
					
					bzero(strTmp, STRLEN);
					//strcpy(strLimp,"%c");
					strncat(strLimp, MSG_DELETE_MENU_2, STRLEN);
					snprintf(strTmp, STRLEN, MSG_LIMPIA, 'S');
					retVal = showMessageExt(keypad, -1, MSG_DELETE_MENU_2, strTmp, 6, buf, 41, 5, 6);
					if (retVal != KEY_PAUSE) break; //febrero 2013 cambio KEY_MENU por KEY_PAUSE
					opcion = strstr(buf, ":");
            				if(opcion[2] == 'N') break;
					//#ifdef NETGEM
					//if(fnClean)
					//#endif
					{
						showMessage(-1, 0, MSG_ADMIN_MENU_4_1, MSG_WAIT, 5, 6);
						//#ifdef NETGEM
						fnClean();
						//#else
						//sleep(5);
						//#endif
						showMessage(keypad, 0, MSG_ADMIN_MENU_4_2, MSG_PRESS_KEY, 5, 6);
					}
				   			break;
          			case 2:
            			//5.99M cambia de 4.1 a 4.3
            			// Purge
						/*bzero(strTmp, STRLEN);
						strcpy(strLimp,"%c");
						strncat(strLimp, MSG_DELETE_MENU_1, STRLEN);
						snprintf(strTmp, STRLEN, MSG_PURGA, 'S');*/
						/*retVal = showMessageExt(keypad, -1, strLimp, strTmp, 1, buf, 21);*/
						retVal = showMessageExt(keypad, -1, MSG_DELETE_MENU_3, MSG_PURGA, 6, buf, 41, 5, 6);
        				if (retVal != KEY_PAUSE) break;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
						opcion = strstr(buf, ":");
            			if(opcion[2] == 'N') break;
						//Show msg
						showMessage(-1, 0, MSG_PROCESANDO, MSG_WAIT,  5, 6);
						fnCleanHardDisk();
						//Show msg
						showMessageExt(keypad, -1, MSG_PROCESANDO, MSG_OK, 6, buf, 41, 5, 6);
        				if (retVal == KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
						break;
					case 3:
						//5.99M cambia de 4.2 a 4.4
            			// Purge cun
						/*bzero(strTmp, STRLEN);
						strcpy(strLimp,"%c");
						strncat(strLimp, MSG_DELETE_MENU_2, STRLEN);
						snprintf(strTmp, STRLEN, MSG_PURGA, 'S');
						retVal = showMessageExt(keypad, -1, strLimp, strTmp, 1, buf, 21);*/
						retVal = showMessageExt(keypad, -1, MSG_DELETE_MENU_4, MSG_PURGA, 6, buf, 41, 5, 6);
        				if (retVal != KEY_PAUSE) break;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
						opcion = strstr(buf, ":");
            			if(opcion[2] == 'N') break;
						//Show msg
						showMessage(-1, 0, MSG_PROCESANDO, MSG_WAIT,  5, 6);
						fnPurgarCunMenu();
						//Show msg
						showMessageExt(keypad, -1, MSG_PROCESANDO, MSG_OK, 6, buf, 41, 5, 6);
        				if (retVal == KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
						break;
					case 4:
						//5.99M cambia de 4.3 a 4.5
            			// Delete
						menuAdminDeleteFile(keypad, fnDeleteOrdMenu, fnDeleteCunMenu, fnDeleteCanMenu);
						break;
					
          			default:
            			
            			break;
				}
        	break;
		//#ifdef NETGEM
      		case KEY_MENU:  //febrero 2013 cambio KEY_PAUSE por KEY_MENU// Menu
		  //#endif
      		case 0:   // EoF
        		bExit = -1;
        	break;
      		default:  // ¿uh?
        	break;
    	}
    	showMessage(-1, 0, MSG_MENU_INFODEL, aMenuD[nOption],  5, 6);
  }
  return 0;
}


//MB Noviembre 2010
/*! \fn int menuAdminDeleteFile(int keypad, void(fnDeleteOrdMenu)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)())
 *  \brief Shows the admin config menu
 *  \param keypad
 *  \param fnDeleteOrdMenu
 *  \param fnDeleteCunMenu
 *  \param fnDeleteCanMenu
 *  Detailed description should go here
 *
 */
int menuAdminDeleteFile(int keypad, void(fnDeleteOrdMenu)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)())
{
  int nOption = 0;
  int bExit = 0;
  int retVal;
  char key;
  char *aMenuDf[MAX_DELETE_FILE_OPTIONS] = {MSG_DELETE_MENU_5_1, MSG_DELETE_MENU_5_2, MSG_DELETE_MENU_5_3};
  //char strTmp[STRLEN], strLimp[STRLEN];
  char *opcion ,buf[41];


  showMessage(-1, 0, MSG_MENU_FILEDEL, aMenuDf[nOption],  5, 6);

#ifdef YUXING
  while(!bExit && (key = capturaTeclaYuxing()) )
#endif

  {
	TRACE(DEBUG_ERROR, "Otra mas\n");
    	switch(key)
    	{
      		case KEY_CHANNEL_PLUS:    // Channel+ (Right)
        	break;
      		case KEY_CHANNEL_MINUS:   // Channel- (Left)
        	break;
      		case KEY_VOL_PLUS:        // Volume+ (Up)
        		nOption--;//febrero 2013 cambiamos orden de decremento incremeto
        		/*if(nOption >= MAX_DELETE_FILE_OPTIONS) nOption = 0;*/
				if(nOption < 0) nOption = MAX_DELETE_FILE_OPTIONS - 1;
        	break;
      		case KEY_VOL_MINUS:       // Volume- (Down)
        		nOption++;//febrero 2013 cambiamos orden de decremento incremeto
        		/*if(nOption < 0) nOption = MAX_DELETE_FILE_OPTIONS - 1;*/
				if(nOption >= MAX_DELETE_FILE_OPTIONS) nOption = 0;
        	break;
      		case KEY_PAUSE:  //febrero 2013 cambio KEY_MENU por KEY_PAUSE          // Ok
        		switch(nOption)
        		{
          			case 0:
            			// Delete ord
						/*bzero(strTmp, STRLEN);
						strcpy(strLimp,"%c");
						strncat(strLimp, MSG_DELETE_MENU_3_1, STRLEN);
						snprintf(strTmp, STRLEN, MSG_BORRA, 'S');
						retVal = showMessageExt(keypad, -1, strLimp, strTmp, 1, buf, 21);*/
						retVal = showMessageExt(keypad, -1, MSG_DELETE_MENU_5_1, MSG_BORRA, 6, buf, 41, 5, 6);

        				if (retVal != KEY_PAUSE) break;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
						opcion = strstr(buf, ":");
            			if(opcion[2] == 'N') break;
						//borrar ord
						showMessage(-1, 0, MSG_PROCESANDO, MSG_WAIT,  5, 6);
						fnDeleteOrdMenu();
						showMessageExt(keypad, -1, MSG_PROCESANDO, MSG_OK, 6, buf, 41, 5, 6);
        				if (retVal == KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
            				break;	
          			case 1:
            			// Delete cun
						/*bzero(strTmp, STRLEN);
						strcpy(strLimp,"%c");
						strncat(strLimp, MSG_DELETE_MENU_3_2, STRLEN);
						snprintf(strTmp, STRLEN, MSG_BORRA, 'S');
						retVal = showMessageExt(keypad, -1, strLimp, strTmp, 1, buf, 21);*/
						retVal = showMessageExt(keypad, -1, MSG_DELETE_MENU_5_2, MSG_BORRA, 6, buf, 41, 5, 6);
        				if (retVal != KEY_PAUSE) break;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
						opcion = strstr(buf, ":");
            			if(opcion[2] == 'N') break;
						//borrar cun
						showMessage(-1, 0, MSG_PROCESANDO, MSG_WAIT,  5, 6);
						fnDeleteCunMenu();
						showMessageExt(keypad, -1, MSG_PROCESANDO, MSG_OK, 6, buf, 41, 5, 6);
        				if (retVal == KEY_PAUSE)	//febrero 2013 cambio KEY_MENU por KEY_PAUSE 	  
            				break;
          			case 2:
            			// Delete can
						///*bzero(strTmp, STRLEN);
						//strcpy(strLimp,"%c");
						//strncat(strLimp, MSG_DELETE_MENU_3_3, STRLEN);
						//snprintf(strTmp, STRLEN, MSG_BORRA, 'S');
						//retVal = showMessageExt(keypad, -1, strLimp, strTmp, 1, buf, 21);*/
						retVal = showMessageExt(keypad, -1, MSG_DELETE_MENU_5_3, MSG_BORRA, 6, buf, 41, 5, 6);
        				if (retVal != KEY_PAUSE) break;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
						opcion = strstr(buf, ":");
            			if(opcion[2] == 'N') break;
						//borrar can
						showMessage(-1, 0, MSG_PROCESANDO, MSG_WAIT,  5, 6);
						fnDeleteCanMenu();
						showMessageExt(keypad, -1, MSG_PROCESANDO, MSG_OK, 6, buf, 41, 5, 6);
        				if (retVal == KEY_PAUSE)	//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
							break;
				  
          			default:
            			
            			break;
        		}
        	break;
		//#ifdef NETGEM
      		case KEY_MENU:  //febrero 2013 cambio KEY_PAUSE por KEY_MENU// Menu
		  //#endif
      		case 0:   // EoF
        		bExit = -1;
        	break;
      		default:  // ¿uh?
        	break;
    	}
    	showMessage(-1, 0, MSG_MENU_FILEDEL, aMenuDf[nOption],  5, 6);
  }
  return 0;
}


//MB Noviembre 2010

/*! \fn networkMenuFTP(int keypad, char *strFtpIP, char *strUdpIP)
 *  \brief
 *  \param keypad
 *
 *  Detailed description should go here
 *
 *  Return codes:
 *    - 0 No error
 *
 */
int networkMenuFTP(int keypad, char *strFtpIP, char *strUdpIP, int mode)
{
	
  int retVal = 0;
  char buf[41];
  char strTmp[STRLEN]="\0";
  int nMenu = 0; 
  int bExit = 0;
  char *res = "\0", *tmpBuff = "\0", tmpStrIP[16] = "\0";
  FILE *fp = NULL;

  
  
  /*Direcciones por defecto*/

  strcpy(strFtpIP,"213.098.254.172");
  strcpy(strUdpIP,"213.098.254.172");
 
 TRACE(DEBUG_CRITICAL, "Antes de llamada2\n");
  if((fp = fopen(SERVERS_FILE, "r")))
  {
    fscanf(fp, "FTP=%s\n",strFtpIP);
  	if (!esIPCorrecta(strFtpIP)) strcpy(strFtpIP,"213.098.254.172");
  	fscanf(fp, "UDP=%s\n",strUdpIP);
  	if (!esIPCorrecta(strUdpIP)) strcpy(strUdpIP,"213.098.254.172");
  	fclose(fp);
  }
 
  TRACE(DEBUG_CRITICAL, "Antes de llamada3\n");
  
  while(!bExit)
  {
    TRACE(DEBUG_CRITICAL, "networkMenuConfig(): Menu %d\n", nMenu);
    switch(nMenu)
    {
      
      // FTP menu
      case 0:
        TRACE(DEBUG_TRACE, "networkMenuConfig(): Get local IP\n");
        bzero(strTmp, STRLEN);
	strncpy(tmpStrIP, strFtpIP, 16);
	res = strtok_rr(tmpStrIP, '.', &tmpBuff);
	if (res!=NULL)
	{
	 snprintf(strFtpIP, 16, "%03d", atoi(res));
	 while ((res = strtok_rr(NULL, '.', &tmpBuff))!=NULL)
		snprintf(strFtpIP, 16, "%s.%03d", strFtpIP, atoi(res));
	}	
	snprintf(strTmp, STRLEN, "IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_", 
                  strFtpIP[0],  strFtpIP[1],  strFtpIP[2],
                  strFtpIP[4],  strFtpIP[5],  strFtpIP[6],
                  strFtpIP[8],  strFtpIP[9],  strFtpIP[10],
                  strFtpIP[12], strFtpIP[13], strFtpIP[14]);
        //TRACE(DEBUG_TRACE, "networkMenuConfig(): ->\"%s\"<-\n", strTmp);

	if(mode)
	{
		
		 retVal = showMessageExt(keypad, -1, MSG_RED8_0, strTmp, 4, buf, 41, 3, 4);
	}
	else
	{
		 retVal = showMessageExt(keypad, -1, MSG_RED8_0, strTmp, 6, buf, 41, 5, 6);
		
	}
        
       
        switch(retVal)
        {
          case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
            bzero(strFtpIP, 16);
            strncat(strFtpIP, &buf[3], 15);
            if(checkIPAddr(strFtpIP, 0, NULL, NULL, NULL))
            {
              showMessage(keypad, 0, MSG_RED_ERR_1, MSG_PRESS_KEY,  5, 6);
              TRACE(DEBUG_TRACE, "networkMenuConfig(): Invalid IP\n");
            }
            else
              nMenu = 1;
            break;
          case KEY_MENU://febrero 2013 cambio KEY_MENU por KEY_PAUSE
			bExit = -1;
            nMenu = 0;
            break;
        }
        break;


      // UDP menu
      case 1:
   
		    bzero(strTmp, STRLEN);
			if (strcmp(strUdpIP, "213.098.254.172")==0)
			{
				strncpy(tmpStrIP, strFtpIP, 16);//MB Abril 2011
				strncpy(strUdpIP, strFtpIP, 16);//MB Abril 2011
			}
			else
				strncpy(tmpStrIP, strUdpIP, 16);
			res = strtok_rr(tmpStrIP, '.', &tmpBuff);
			if (res!=NULL)
			{
			 snprintf(strUdpIP, 16, "%03d", atoi(res));
			 while ((res = strtok_rr(NULL, '.', &tmpBuff))!=NULL)
				snprintf(strUdpIP, 16, "%s.%03d", strUdpIP, atoi(res));
			}	
			snprintf(strTmp, STRLEN, "IP:%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_.%%i%c02_%%i%c09_%%i%c09_", 
						  strUdpIP[0],  strUdpIP[1],  strUdpIP[2],
						  strUdpIP[4],  strUdpIP[5],  strUdpIP[6],
						  strUdpIP[8],  strUdpIP[9],  strUdpIP[10],
						  strUdpIP[12], strUdpIP[13], strUdpIP[14]);
				TRACE(DEBUG_TRACE, "networkMenuConfig(): ->\"%s\"<-\n", strTmp);
		   if(mode)
			{
				
				 retVal = showMessageExt(keypad, -1, MSG_RED9_0, strTmp, 4, buf, 41, 3, 4);
				
			}
			else
			{
				
				 retVal = showMessageExt(keypad, -1, MSG_RED9_0, strTmp, 6, buf, 41, 5, 6);
				
			}     
				

			switch(retVal)
			{
			  case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
				bzero(strUdpIP, 16);
				strncat(strUdpIP, &buf[3], 15);
				if(checkIPAddr(strUdpIP, 0, NULL, NULL, NULL))
				{
				  showMessage(keypad, 0, MSG_RED_ERR_1, MSG_PRESS_KEY,  5, 6);
				  TRACE(DEBUG_TRACE, "networkMenuConfig(): Invalid IP\n");
				}
	     
				else
				{
              			TRACE(DEBUG_CRITICAL, "trim zeroes\n");
              			trimZeroes(strFtpIP);
              			trimZeroes(strUdpIP);
	              		
	        
              			if((fp = fopen(SERVERS_FILE, "w")))
              			{
	                		
                			fprintf(fp, "FTP=%s\n", strFtpIP);
                			fprintf(fp, "UDP=%s\n", strUdpIP);
                			TRACE(DEBUG_CRITICAL, "file written\n");
                			fflush(fp);
	  						fsync(fileno(fp));
                			fclose(fp);
              			}

						//5.98
						if((fp = fopen(SERVERS_FILE4, "w")))
              			{
	                		
                			fprintf(fp, "FTP=213.98.254.172\n");
                			fprintf(fp, "UDP=213.98.254.172\n");
                			TRACE(DEBUG_CRITICAL, "file written\n");
                			fflush(fp);
	  						fsync(fileno(fp));
                			fclose(fp);
              			}
						
						iniUpt = 0;
	   					
				
				bExit = -1;
				}
				break;
			  case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
				nMenu = 0;
				break;
			}
			break;

    }
  }
 
 return retVal;

}

//MB Enero 2011
/*! \fn int registerMenuConfig(int keypad, char *strReg1, int nReg1, char *strReg2, int nReg2)
 *  \brief
 *  \param keypad
 *  \param strReg1
 *  \param nReg2
 *  \param strReg2
 *  \param nReg2
 *
 *  Detailed description should go here
 *
 */
//int registerMenuConfigA(int keypad, char *strReg1, int nReg1, char *strReg2, int nReg2, int usb)
int registerMenuConfigA(int keypad, char *strReg1, int nReg1, char *strReg2, int nReg2)
{
  char buf[41];
  char reg1[7];
  char reg21[5];
  char reg22[6];
  char reg23[6];
  char reg24[6];
  char reg25[6];
  char reg29[2];
  int bExit = 0;
  int nRet = 0;
  long int contract;
  long int contract2;
  char bufCont[14];
  char bufCont2[7];
  char controlD[1];

 /* FILE *fp = NULL;
  char strTmp[17] = "\0";
  char tmpStrBuff[20], lineBuffer[20];
  int lineCounter = 0;*/
  char contractH[17];


  while(!bExit)
  {

	 // if ((fp = fopen(CONTRACT_FILE, "r")))
	 // {
  //	
		///*if (readLine(fp, lineBuffer, &lineCounter, NULL)>0)
	 //   {
		//	strncpy(strTmp, lineBuffer, 17);
		//}*/

		//fscanf(fp, "%s\n",strTmp);
		// TRACE(DEBUG_CRITICAL, "leo contrato %s\n", strTmp);
  //		fclose(fp);
		//bzero(tmpStrBuff, STRLEN);
		//atoi(strTmp);
		//snprintf(tmpStrBuff, STRLEN, " %%i%c09_%%i%c09_%%i%c09_%%i%c09_%%i%c09_%%i%c09_%%i%c0F_%%i%c0F_%%i%c0F_%%i%c0F_%%i%c0F_%%i%c0F_%%i%c0F_%%i%c0F_%%i%c0F_%%i%cAZ_%%i%c03_", 
		//strTmp[0], strTmp[1], strTmp[2], strTmp[3], strTmp[4], strTmp[5], strTmp[6], strTmp[7], strTmp[8], strTmp[9], strTmp[10], strTmp[11], strTmp[12], strTmp[13], strTmp[14], strTmp[15], strTmp[16]);
  //      
		//nRet = showMessageExt(keypad, -1, MSG_REG3_0, tmpStrBuff, 1, buf, 21);
		//if (nRet==KEY_PAUSE)
		//{
		//	 TRACE(DEBUG_CRITICAL, "nRetPause %d\n", nRet);
		//	 nRet = showMessageExt(keypad, -1, MSG_REG3_0, MSG_REG3_1, 1, buf, 21);
		//}
	 // }

	 // else
	  {
		nRet = showMessageExt(keypad, -1, MSG_REG3_0, MSG_REG3_1, 4, buf, 41, 3, 4);//Cambiar mensaje para que pida nuevo codigo
	  }
    TRACE(DEBUG_CRITICAL, "nRet %d\n", nRet);

    switch(nRet)
    {
		/*TRACE(DEBUG_CRITICAL, "nRet2 %d\n", nRet);*/
      case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE 
		//Numero de serie
        //strncpy(reg1, &buf[0], 6);
        strncpy(contractH, &buf[0], 17);
		contractH[17] = '\0';
		//TRACE(DEBUG_CRITICAL, "codigo decimal %s\n", contract);
		strncpy(reg1, &buf[0], 6);
        reg1[6] = '\0';
        //if(getControlCode(atoi(reg1)) == buf[13])
		//guardar letra
        {
          if(strReg1)
          {
            memset(strReg1, 0, nReg1);
            strncpy(strReg1, reg1, MIN(nReg1, safeStrLen(reg1)));
          }
          //bExit = -1;
        }

		// Digito de control
		//strncpy(controlD, &buf[19], 1);
		strncpy(controlD, &buf[16], 1);
        controlD[1] = '\0';
		TRACE(DEBUG_CRITICAL, "digito control %s\n", controlD);
		control =  atoi(controlD);
		TRACE(DEBUG_CRITICAL, "digito control int %d\n", control);

		strncpy(reg29, &buf[15], 1);
		reg29[1] = '\0';
		TRACE(DEBUG_CRITICAL, "Letra control %s\n", reg29);

		bzero(reg21, 5);
        bzero(reg22, 6);
        bzero(reg23, 6);
		bzero(reg24, 6);
		bzero(reg25, 6);

		//Hexadecimal
		strncpy(reg24, &buf[6], 5);
		reg24[5] = '\0';
		strncpy(reg25, &buf[11], 4);
		reg25[4] = '\0';
		 TRACE(DEBUG_CRITICAL, "codigo hexadecimal %s\n", reg24);
		 TRACE(DEBUG_CRITICAL, "codigo hexadecimal %s\n", reg25);
		contract = strtol(reg24, NULL, 16);
		TRACE(DEBUG_CRITICAL, "codigo decimal %ld\n", contract);
		contract2 = strtol(reg25, NULL, 16);
		TRACE(DEBUG_CRITICAL, "codigo decimal %ld\n", contract2);
		

		sprintf(bufCont, "%06ld", contract);
		bufCont[6] = '\0';
		TRACE(DEBUG_CRITICAL, "codigo decimal1 %s\n", bufCont);
		sprintf(bufCont2, "%04ld", contract2);
		bufCont2[4] = '\0';
		TRACE(DEBUG_CRITICAL, "codigo decimal2 %s\n", bufCont2);
		strcat(bufCont, bufCont2);
		bufCont[10] = '\0';
		TRACE(DEBUG_CRITICAL, "codigo decimalF %s\n", bufCont);

		strncpy(reg22, &bufCont[5], 5);
        reg22[5] = '\0';
		TRACE(DEBUG_CRITICAL, "codigo 5 ultimos %s\n", reg22);
        strncpy(reg23, &bufCont[0], 5);
        reg23[5] = '\0';
		TRACE(DEBUG_CRITICAL, "codigo 5 primeros %s\n", reg23);
	

		if (control >=0 && control <2)
		{
			if((strcmp(reg22,"00000") == 0) && (strcmp(reg22,"00000") == 0))
				strcpy(reg21, "0000");
			else
				strcpy(reg21, "0001");
			reg21[4] = '\0';
			TRACE(DEBUG_CRITICAL, "codigo 4 ultimos %s\n", reg21);
			
		}

		else
		{
		//show mesg y copiar 4 difgitos
		nRet = showMessageExt(keypad, -1, MSG_REG4_0, MSG_REG4_1, 4, buf, 41, 3, 4);//Cambiar mensaje para que pida nuevo codigo
		switch(nRet)
		{
			/*TRACE(DEBUG_CRITICAL, "nRet2 %d\n", nRet);*/
			case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE 
				strncpy(reg21, &buf[0], 4);
				reg21[4] = '\0';
				TRACE(DEBUG_CRITICAL, "codigo 4 ultimos %s\n", reg21);
				break;
			case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
				continue;
		}
		}

		 if(getControlCode(((atoi(reg23)%23 * 20) + (atoi(reg22)%23 * 18) + atoi(reg21)%23)%23) == reg29[0])
		 {
          if(strReg1)
          {
            memset(strReg2, 0, nReg2);
            strncpy(strReg2, reg23, MIN(nReg2, safeStrLen(reg23)));
	          strncat(strReg2, reg22, MIN(nReg2 + safeStrLen(reg23), safeStrLen(reg22)));
	          strncat(strReg2, reg21, MIN(nReg2 + safeStrLen(reg23) + safeStrLen(reg22), safeStrLen(reg21)));
          }
          bExit = -1;
		 /* if ((fp = fopen(CONTRACT_FILE, "w")) != NULL) 
		  {
			fprintf(fp, "%s\n", contractH);
			fflush(fp);
			fsync(fileno(fp));
			fclose(fp);
		  }*/
	
        }
        else
          showMessage(keypad, -1, MSG_BADNUMREG_0, MSG_TECLA_CONF,  3, 4);
		
		
        break;
      case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
		  bExit = -1;
        break;
      case 0:
        bExit = -1;
        break;
	}
  }
	TRACE(DEBUG_CRITICAL, "nRet3 %d\n", nRet);
  bExit = nRet == KEY_MENU ? -1 : 0;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
TRACE(DEBUG_CRITICAL, "nRet4 %d\n", nRet);
//}
  return nRet;

}

//MB Enero 2011
/*! \fn int networkMenuConfig(int keypad)
 *  \brief
 *  \param keypad
 *
 *  Detailed description should go here
 *
 *  Return codes:
 *    - 0 No error
 *
 */
int networkMenuConfigA(int keypad)
{
  int retVal = 0;
 

 
  char strTmp[256];
  FILE *fp;
  int cont = 0;
   
  while(cont<1)
  {
 
        bzero(strTmp, STRLEN);
        
              if((fp = fopen(CONFIG_FILE, "w")))
              {
                fprintf(fp, "DHCP=S\n");
               	fflush(fp);
	  			fsync(fileno(fp));
                fclose(fp);
              }

	      /* Bucle creado por cec para poder relanzar la petición DHCP en caso de que esta falle */

	      //do {
			  
		//showMessage(-1, 0, MSG_REDA_0, MSG_WAIT,  3, 4);
	    //5.99M
		showMessage(-1, 0, MSG_AUTOMAC_1, " ",  0, 1);
		showMessage(-1, 0, MSG_AUTOMAC_2, MSG_AUTOMAC_3,  2, 3);
		#ifdef YUXING
		system("/sbin/dhcpcd -k");
		sleep(2);
		#endif
		network_dhcp();
		//nop();
		//#endif
		if (!compruebaRed()) {
		  //if ((retVal = showMessage(keypad, 1, MSG_NETERROR_0, MSG_BADREG_1)) == KEY_PAUSE) continue;

//MB Febrero 2012 para control autoinstalable
		  if(!autoinst)
		  {
			  //febrero 2013 cambio KEY_PAUSE por KEY_MENU
		  if((retVal = showMessage(keypad, 1, MSG_NETERROR_0, MSG_BADREG_1, 3, 4)) == KEY_MENU)
			cont=1;
		  else if(retVal == KEY_PAUSE)//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
			cont ++;
		   TRACE(DEBUG_CRITICAL, "dhcp intento %d\n", cont);
		  }
		  else
		  {
			cont ++;
		   TRACE(DEBUG_CRITICAL, "dhcp intento %d\n", cont);
		   if (cont ==1)
			   return -1;
		  }
		}
		else cont = 2;
		//else continue;
  }
	      //while(!compruebaRed()); /* El bucle se repite mientras no se obtenga red y no se pulse PAUSA para modificar los datos. */
		  
          //bExit = -1;
		  
		    TRACE(DEBUG_CRITICAL, "networkMenuConfig():ret val %d\n", retVal);
//}
		if (cont==1)
		{
			retVal = networkMenuConfig(keypad, 1);
		}
			
 
  return retVal;
}

//Prueba Enero 2011

/*! \fn int networkMenuConfig(int keypad)
 *  \brief
 *  \param keypad
 *
 *  Detailed description should go here
 *
 *  Return codes:
 *    - 0 No error
 *
 */
//int networkDefaultFTP(int keypad, char *strFtpIP, char *strUdpIP, int usb)
int networkDefaultFTP(int keypad, char *strFtpIP, char *strUdpIP)
{
  FILE *fp;
  int retVal = 0;
  strcpy(strFtpIP,"213.098.254.172");
  strcpy(strUdpIP,"213.098.254.172");
  
   
    if(checkIPAddr(strFtpIP, 0, NULL, NULL, NULL))
    {
  		showMessage(keypad, 0, MSG_RED_ERR_1, MSG_PRESS_KEY, 3, 4);
  		
	}
    trimZeroes(strFtpIP);
            
   
    
     if(checkIPAddr(strUdpIP, 0, NULL, NULL, NULL))
            	{
              		showMessage(keypad, 0, MSG_RED_ERR_1, MSG_PRESS_KEY, 3, 4);
              	
            	}
       trimZeroes(strFtpIP);
            
	if((fp = fopen(SERVERS_FILE, "w")))
	{
		trimZeroes(strFtpIP);
		trimZeroes(strUdpIP);
		fprintf(fp, "FTP=%s\n", strFtpIP);
		fprintf(fp, "UDP=%s\n", strUdpIP);
		TRACE(DEBUG_CRITICAL, "file written\n");
		fflush(fp);
		fsync(fileno(fp));
		iniUpt = 0;
		fclose(fp);
	}	
	else
		retVal = 1;
  
 
 return retVal;

}

//MB Noviembre 2011
/*! \fn int menuAdminDelete(int keypad, void(fnDeleteOrdMenu)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)(), void(fnPurgarCunMenu)(), void(fnCleanHardDisk)())
 *  \brief Shows the admin config menu
 *  \param keypad
 *  \param fnDeleteOrdMenu
 *  \param fnDeleteCunMenu
 *  \param fnDeleteCanMenu
 *  \param fnPurgarCunMenu
 *  \param fnCleanHardDisk
 *  Detailed description should go here
 *
 */
int menuTest(int keypad)
{
  int nOption = 0;
  int bExit = 0;
  int retTest;
  char key;
  char *aMenuD[MAX_TEST_OPTIONS] = {MSG_TEST_MENU_1, MSG_TEST_MENU_2, MSG_TEST_MENU_3, MSG_TEST_MENU_4};
  //char strTmp[STRLEN], strLimp[STRLEN];
  char buf[41];
  


  showMessage(-1, 0, MSG_MENU_INFODEL, aMenuD[nOption], 3, 4);

#ifdef YUXING
  while(!bExit && (key = capturaTeclaYuxing()) )
#endif

  {
	TRACE(DEBUG_ERROR, "Otra mas\n");
    	switch(key)
    	{
      		case KEY_CHANNEL_PLUS:    // Channel+ (Right)
        	break;
      		case KEY_CHANNEL_MINUS:   // Channel- (Left)
        	break;
      		case KEY_VOL_PLUS:        // Volume+ (Up)
        		nOption--;//febrero 2013 cambiamos orden de decremento incremeto
        		/*if(nOption >= MAX_TEST_OPTIONS) nOption = 0;*/
				if(nOption < 0) nOption = MAX_TEST_OPTIONS - 1;
        	break;
      		case KEY_VOL_MINUS:       // Volume- (Down)
        		nOption++;//febrero 2013 cambiamos orden de decremento incremeto
        		/*if(nOption < 0) nOption = MAX_TEST_OPTIONS - 1;*/
				if(nOption >= MAX_TEST_OPTIONS) nOption = 0;
        	break;
      		case KEY_PAUSE:    //febrero 2013 cambio KEY_MENU por KEY_PAUSE        // Ok
        		switch(nOption)
				{
          			case 0:
            		
						/*retVal = showMessageExt(keypad, -1, MSG_TEST_MENU_1, MSG_PROCESANDO, 1, buf, 21);
        				if (retVal != KEY_MENU) break;*/
						
						//showMessage(-1, 0, MSG_PROCESANDO, MSG_WAIT);
						retTest=testUdp();
						switch(retTest)
						{
						case 0:
							showMessageExt(keypad, -1, MSG_PROCESANDO, MSG_OK, 4, buf, 41, 3, 4);
							break;
						case 1:
							break;
						case 2:
							break;
						case 3:
							break;
						case 4:
							showMessageExt(keypad, -1, MSG_TEST_MENU_1, MSG_ERROR, 4, buf, 41, 3, 4);
							break;

							default:
            			     		break;

						}
						//Show msg
						 nOption=0;
						 break;
          			case 1:
							menuFtpOpt(keypad);
						    nOption=0;
				   			break;
          			case 2:
							retTest=testHttp();
							switch(retTest)
							{
								case 0:
								showMessageExt(keypad, -1, MSG_PROCESANDO, MSG_OK, 4, buf, 21, 3, 4);
								break;
								case 1:
								showMessageExt(keypad, -1, MSG_TEST_MENU_3, MSG_ERROR, 4, buf, 21, 3, 4);
								break;
							}
							nOption=0;
            				break;
					case 3:
							return 0;
				  
          			default:
            			
            			break;
				}
        	break;
		//#ifdef NETGEM
      		case KEY_MENU:  //febrero 2013 cambio KEY_PAUSE por KEY_MENU// Menu
		  //#endif
      		case 0:   // EoF
        		bExit = -1;
        	break;
      		default:  // ¿uh?
        	break;
    	}
    	showMessage(-1, 0, MSG_MENU_INFODEL, aMenuD[nOption], 3, 4);
  }
  return 0;
}

//MB Noviembre 2011 para test UDP

/* @brief Prueba UDP
*/

int testUdp(void)
{
	struct sockaddr_in localAddr, remoteAddr;
	struct hostent *host;
	FILE *fp = NULL;
	char data[22];
	char ftpIP[128], udpIP[128];
	int sd, error=0;
	#define	UDPPORTEST	6768
  
	TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData\n");
	snprintf(data, 22,"#PRUEBA DE ENVIO UDP#");
  strcpy(ftpIP,"213.098.254.172");
  strcpy(udpIP,"213.098.254.172");
  if((fp = fopen(SERVERS_FILE, "r")))
  {
	  TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData2\n");
    fscanf(fp, "FTP=%s\n",ftpIP);
  	//if (!esIPCorrecta(ftpIP)) strcpy(ftpIP,"213.098.254.190");
  	fscanf(fp, "UDP=%s\n",udpIP);
  	//if (!esIPCorrecta(udpIP)) strcpy(udpIP,"213.098.254.190");
  	fclose(fp);
  }
  TRACE(DEBUG_CRITICAL, "ftp %s\n",ftpIP);
  TRACE(DEBUG_CRITICAL, "udp %s\n",udpIP);
  TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData2\n");
TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData3\n");
	host = gethostbyname(udpIP);
	TRACE(DEBUG_CRITICAL, "host %s\n",host->h_name);
	TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData4\n");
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
	{TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData5\n");
		inet_ntoa(*(struct in_addr *)host->h_addr_list[0]);
		TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData6\n");
		remoteAddr.sin_family = host->h_addrtype;
		TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData7\n");
		memcpy((char *) &remoteAddr.sin_addr.s_addr, host->h_addr_list[0], host->h_length);
		TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData8\n");
		remoteAddr.sin_port = htons(UDPPORTEST);
		TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData9\n");

		sd = socket(AF_INET,SOCK_DGRAM,0);
		TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData10\n");
		if(sd<0) 
		{
			writeLog("sendUDPData() ERROR: Error Creando Socket", 4, 1);
			TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData11\n");
			error = 2;
		}
		else {
			localAddr.sin_family = AF_INET;
			localAddr.sin_addr.s_addr = htonl(INADDR_ANY);
			localAddr.sin_port = htons(0);
TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData12\n");
			if (bind(sd, (struct sockaddr *) &localAddr, sizeof(localAddr))<0)
			{
				writeLog("sendUDPData() ERROR: Error en Bind", 4, 1);
				TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData13\n");
				error = 3;
			}
			else
			{TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData14\n");
				if (sendto(sd, (void*) data, strlen(data), 0, (struct sockaddr *) &remoteAddr, sizeof(remoteAddr))<0)
				{
					writeLog("sendUDPData() ERROR: No es posible enviar el mensaje UDP", 4, 1);
					TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData15\n");
					error = 4;
				}
				else TRACE(DEBUG_CRITICAL, "Trama UDP enviada\n");
			}
			close(sd);
		}
	}
	
	return error;
}
	
int testFTP(int mode){
  int ret, size = 0, pasv;
  FILE *fp = NULL;
  char ftpIP[128];
  static netbuf *netBuf;
   
  strcpy(ftpIP,"213.098.254.172");
  if((fp = fopen(SERVERS_FILE, "r")))
  {
    TRACE(DEBUG_CRITICAL, "Entrando en SendUDPData2\n");
    fscanf(fp, "FTP=%s\n",ftpIP);
  	fclose(fp);
  }
  TRACE(DEBUG_CRITICAL, "ftp %s\n",ftpIP);

  //nthread_initialize();
  strcat(ftpIP,":21");
  
  FtpInit();
 
  ret = FtpConnect(ftpIP, &netBuf);
  printf("El ftpConnect devuelve: %d\n", ret);

  if(ret == 0)
  	return 1;
  
  ret = FtpLogin("sthilodes", "sthd", netBuf);
  printf("El ftpLogin devuelve: %d\n", ret);
  if(ret == 0)
  	return 2;
  ret = FtpChdir("./HMSIP2/test/", netBuf);
  printf("El ftpChdir devuelve: %d\n", ret);
   if(ret == 0)
  	return 3;
  ret = FtpSize("testFTP.mp3", &size, FTPLIB_BINARY, netBuf);
  printf("El ftpSize devuelve: %d, y el tamanyo es: %d\n", ret, size);
 if(ret == 0)
  	return 4;
 if (mode)
 {
	pasv=FtpOptions(1, 1, netBuf);
 }
printf("pasv devuelve: %d\n", pasv);

#ifdef YUXING
	ret = FtpGet("/root/CNF/testFTP.mp3", "testFTP.mp3", FTPLIB_BINARY, netBuf);
#endif

  printf("Finalizada descarga 1, con codigo %d\n", ret);
 
  FtpQuit(netBuf);
  printf("Finalizado con exito programa de test");
   if(ret == 0)
  	return 5;

  return 0;

}

//MB Noviembre 2011
/*! \fn int menuAdminDelete(int keypad, void(fnDeleteOrdMenu)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)(), void(fnPurgarCunMenu)(), void(fnCleanHardDisk)())
 *  \brief Shows the admin config menu
 *  \param keypad
 *  \param fnDeleteOrdMenu
 *  \param fnDeleteCunMenu
 *  \param fnDeleteCanMenu
 *  \param fnPurgarCunMenu
 *  \param fnCleanHardDisk
 *  Detailed description should go here
 *
 */
int menuFtpOpt(int keypad)
{
  int nOption = 0;
  int bExit = 0;
  int retTest;
  char key;
  char *aMenuD[MAX_FTP_OPTIONS] = {MSG_FTPOPT_MENU_1, MSG_FTPOPT_MENU_2};
  //char strTmp[STRLEN], strLimp[STRLEN];
  char buf[41];
  


  showMessage(-1, 0, MSG_MENU_INFODEL, aMenuD[nOption], 3, 4);

#ifdef YUXING
  while(!bExit && (key = capturaTeclaYuxing()) )
#endif

  {
	TRACE(DEBUG_ERROR, "Otra mas\n");
    	switch(key)
    	{
      		case KEY_CHANNEL_PLUS:    // Channel+ (Right)
        	break;
      		case KEY_CHANNEL_MINUS:   // Channel- (Left)
        	break;
      		case KEY_VOL_PLUS:        // Volume+ (Up)
        		nOption--;//febrero 2013 cambiamos orden de decremento incremeto
        		/*if(nOption >= MAX_FTP_OPTIONS) nOption = 0;*/
				if(nOption < 0) nOption = MAX_FTP_OPTIONS - 1;
        	break;
      		case KEY_VOL_MINUS:       // Volume- (Down)
        		nOption++;//febrero 2013 cambiamos orden de decremento incremeto
        		/*if(nOption < 0) nOption = MAX_FTP_OPTIONS - 1;*/
				if(nOption >= MAX_FTP_OPTIONS) nOption = 0;
        	break;
      		case KEY_PAUSE:       //febrero 2013 cambio KEY_MENU por KEY_PAUSE     // Ok
        		switch(nOption)
				{
          			case 0:
            		
						/*retVal = showMessageExt(keypad, -1, MSG_TEST_MENU_1, MSG_PROCESANDO, 1, buf, 21);
        				if (retVal != KEY_MENU) break;*/
						
						//showMessage(-1, 0, MSG_PROCESANDO, MSG_WAIT);
						retTest=testFTP(0);
					    switch(retTest)
						{
								case 0:
								showMessageExt(keypad, -1, MSG_PROCESANDO, MSG_OK, 4, buf, 41, 3, 4);
								break;
								case 1:
								showMessageExt(keypad, -1, MSG_TEST_MENU_2, MSG_CON_ERR_3, 4, buf, 41, 3, 4);
								break;
								case 2:
								showMessageExt(keypad, -1, MSG_TEST_MENU_2, MSG_RTB_ERR1, 4, buf, 41, 3, 4);
								break;
								case 3:
								showMessageExt(keypad, -1, MSG_TEST_MENU_2, MSG_NO_EXISTE_1, 4, buf, 41, 3, 4);
								break;
								case 4:
								showMessageExt(keypad, -1, MSG_TEST_MENU_2, MSG_NO_EXISTE, 4, buf, 41, 3, 4);
								break;
								case 5:
								showMessageExt(keypad, -1, MSG_TEST_MENU_2, MSG_CON_ERR_4, 4, buf, 41, 3, 4);
								break;
						}
						//Show msg
						 nOption=0;
						 break;
          			case 1:
            			
						/*retVal = showMessageExt(keypad, -1, MSG_TEST_MENU_2, MSG_PROCESANDO, 1, buf, 21);
        				if (retVal != KEY_MENU) break;*/
						
						//Show msg
						//showMessage(-1, 0, MSG_PROCESANDO, MSG_WAIT);
						retTest=testFTP(1);
						switch(retTest)
						{
								case 0:
								showMessageExt(keypad, -1, MSG_PROCESANDO, MSG_OK, 4, buf, 41, 3, 4);
								break;
								case 1:
								showMessageExt(keypad, -1, MSG_TEST_MENU_2, MSG_CON_ERR_3, 4, buf, 41, 3, 4);
								break;
								case 2:
								showMessageExt(keypad, -1, MSG_TEST_MENU_2, MSG_RTB_ERR1, 4, buf, 41, 3, 4);
								break;
								case 3:
								showMessageExt(keypad, -1, MSG_TEST_MENU_2, MSG_NO_EXISTE_1, 4, buf, 41, 3, 4);
								break;
								case 4:
								showMessageExt(keypad, -1, MSG_TEST_MENU_2, MSG_NO_EXISTE, 4, buf, 41, 3, 4);
								break;
								case 5:
								showMessageExt(keypad, -1, MSG_TEST_MENU_2, MSG_CON_ERR_4, 4, buf, 41, 3, 4);
								break;
						}
						    nOption=0;
				   			break;
				  
          			default:
            			
            			break;
				}
        	break;
		//#ifdef NETGEM
      		case KEY_MENU:  //febrero 2013 cambio KEY_PAUSE por KEY_MENU// Menu
		  //#endif
      		case 0:   // EoF
        		bExit = -1;
        	break;
      		default:  // ¿uh?
        	break;
    	}
    	showMessage(-1, 0, MSG_MENU_INFODEL, aMenuD[nOption], 3, 4);
  }
  return 0;
}

//MB Noviembre 2011 para test Http
int testHttp(void)
{
	
	struct sockaddr_in skt; 
	int sockfd, bytes; 
	char buf[1024],urlGet[1024], tcpOrd[1024];
	struct hostent *host;
	FILE *fp = NULL;
	char  serialOrd[7];
	char *tmpBuff, *httpResponse;
	int error=1;
	char ftpIP[128];
    strcpy(ftpIP,"213.098.254.172");
	if((fp = fopen(SERVERS_FILE, "r")))
	{
	TRACE(DEBUG_CRITICAL, "Entrando en lectura arrchivo ftp\n");
    fscanf(fp, "FTP=%s\n",ftpIP);
   	fclose(fp);
	}
		

	host= gethostbyname(ftpIP);
	
	if (host == NULL) {TRACE(DEBUG_CRITICAL, "Ha fallado el gethostbyname\n");}
		TRACE(DEBUG_CRITICAL, "gethostbyname realizado\n");

	if (host)
	{
	TRACE(DEBUG_CRITICAL, "h_name %s\n", host->h_name);
	memset(&skt, 0, sizeof(skt));
	skt.sin_family= AF_INET; //familia de direcciones
	skt.sin_port= htons(80); //puerto
	memcpy(&skt.sin_addr.s_addr, host->h_addr_list[0], host->h_length);
	
	if( (sockfd=socket( AF_INET, SOCK_STREAM, 0 ))==-1 ) //error al cerar socket
		fprintf( stderr, "[ERROR] No es posible crear el socket :: %s.\n\r", strerror(errno) ); //error
	else
	{
		//conectando al servidor
		printf( "-- %s --", inet_ntoa(skt.sin_addr) );
		
			if(connect( sockfd, (struct sockaddr *)&skt, sizeof(skt) )==-1 )
			fprintf( stderr, "[ERROR] No es posible conectar al servidor :: %s.\n\r", strerror(errno) ); //error
		else
		{
			printf( "\nCONNECT[%s]\t[OK]", inet_ntoa(skt.sin_addr) );
			memset( buf, '\0', 1024 ); //inicializacion del buffer
			memset( urlGet, '\0', 1024 ); //inicializacion del buffer
			
			strcat(urlGet, "/mmd/ws/testhmip.cfm");	
			TRACE(DEBUG_CRITICAL, "urlGet1 es %s\n", urlGet);
			
			strcat(buf,"GET ");
			strcat(buf,urlGet);
			strcat(buf," HTTP/1.0\r\nHost: ");
			strcat(buf, ftpIP);
			strcat(buf, "\r\nUser-Agent:USERAGENT\r\n\r\n");
			
			TRACE(DEBUG_CRITICAL, "BUF es %s\n", buf);

			if( send( sockfd, buf, strlen(buf), 0 )==-1 ) //enviando saludo al servidor
				printf( "[IP: %s] No pudo completar sincronizacion inicial (hola error).\n\r", inet_ntoa(skt.sin_addr) );
			else
			{
				printf( "\nEnviando GET\t[OK]" );
				bytes= recv( sockfd, buf, 1024, 0 ); //recepcionando saludo del servidor
				TRACE(DEBUG_CRITICAL,  "BYTES recibidossssssssssss%i", bytes );
 
				if( bytes==-1 ) //error del socket
				{
					printf( "[IP: %s] Error en el socket.\n\r", inet_ntoa(skt.sin_addr) );
					TRACE(DEBUG_CRITICAL, "[IP: %s] Error en el socket.\n\r", inet_ntoa(skt.sin_addr));
				}
				else if( bytes==0 ) //cierre de conexion por el cliente
				{
					printf( "[IP: %s] Cliente cerro la conexion.\n\r", inet_ntoa(skt.sin_addr) );
				TRACE(DEBUG_CRITICAL, "[IP: %s] Cliente cerro la conexion.\n\r", inet_ntoa(skt.sin_addr));
				}
				else
				{
					close(sockfd);
					TRACE(DEBUG_CRITICAL, "\n---- RESULTADO \n" );
					TRACE(DEBUG_CRITICAL, "El contenido del paquete http es %s\n", buf);
					strcpy(serialOrd, "http");
					strcat(serialOrd, "#OK");
					httpResponse = strtok_rr(buf, '\r\n', &tmpBuff);
					memset( tcpOrd, '\0', 1024 ); //inicializacion del buffer
					strcpy(tcpOrd, httpResponse);
									
					while(httpResponse!=NULL)
					{
						strcpy(tcpOrd, httpResponse);
						TRACE(DEBUG_CRITICAL, "Orden siguiente es %s\n", tcpOrd);
						if(strstr(tcpOrd,serialOrd)!=NULL)
						{
							TRACE(DEBUG_CRITICAL, "Orden correcta %s\n", tcpOrd);
							return 0;
							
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
		TRACE(DEBUG_CRITICAL,"URL VACIA\n");
		writeLogHilo(DEBUG_CRITICAL,"URL VACIA\n");

	}
	return error;
	}

//MB Febrero 2012
  
  /*! \fn int networkMenuConfigMAC(int keypad)
 *  \brief
 *  \param keypad
 *
 *  Detailed description should go here
 *
 *  Return codes:
 *    - 0 No error
 *
 */
#ifdef YUXING
int networkDefaultFTPMAC(int keypad, char *strFtpIP, char *strUdpIP)
{
  FILE *fp;
  int retVal = 0;
  strcpy(strFtpIP,"213.098.254.172");
  strcpy(strUdpIP,"213.098.254.172");
  
   /*Lectura de los valores del fichero de configuracion en caso de que exista*/

  TRACE(DEBUG_CRITICAL, "ENTRANDO");
  //5.99M
  showMessage(-1, 0, MSG_AUTOMAC_4, MSG_AUTOMAC_3, 2, 3);
  if ((fp = fopen(SERVERS_FILE, "r")))
  {
  	fscanf(fp, "FTP=%s\n",strFtpIP);
  	if (strcmp(strFtpIP,"hmservice.onthespot.com")!=0)
	{
		TRACE(DEBUG_CRITICAL, "dominio incorrecto\n");
		if (!esIPCorrecta(strFtpIP))
		{
			TRACE(DEBUG_CRITICAL, "ip incorrecta\n");
			strcpy(strFtpIP,"213.098.254.172");
		}
	}
  	fscanf(fp, "UDP=%s\n",strUdpIP);
    if (strcmp(strUdpIP,"hmservice.onthespot.com")!=0) 
	{
		TRACE(DEBUG_CRITICAL, "dominio incorrecto udp\n");
		if (!esIPCorrecta(strUdpIP))
		{
			TRACE(DEBUG_CRITICAL, "ip incorrecta udp\n");
			strcpy(strUdpIP,"213.098.254.172");
		}
	}
  	fclose(fp);
  }
            
	if((fp = fopen(SERVERS_FILE, "w")))
	{
		trimZeroes(strFtpIP);
		trimZeroes(strUdpIP);
		fprintf(fp, "FTP=%s\n", strFtpIP);
		fprintf(fp, "UDP=%s\n", strUdpIP);
		TRACE(DEBUG_CRITICAL, "file written\n");
		fflush(fp);
		fsync(fileno(fp));
		iniUpt = 0;
		fclose(fp);
	}	
	else
		retVal = 1;
  
 
 return retVal;

}
#endif
int scanWifi(int keypad){//5.99M

    int i = 0, wlan_count = 0, wlan_detected = 0, signal_strength;

	 char ssid[1024], auth_mode[256], encrypt_type[256], wifiList[16][21], *seleccion, strPwd[20], strEncryptType[256]="NONE", ssidcp[12], ssidcp2[21], strPwdCat[63], strPwd2[20], strPwd3[20], strPwd4[3], strPwdSize[2];//5.99A
	 bzero(auth_mode , 256);
	 bzero(encrypt_type,256);
	 bzero(strPwd, 20);
	 bzero(strPwd2, 20);
	 bzero(strPwd3, 20);
	 bzero(strPwd4, 3);
	 bzero(strPwdCat, 63);
	 bzero(strPwdSize, 2);
	 int pwdSize=0;

	 int nMenu = 0, bExit = 0;

    //char strSSID[1024], strAuthMode[256], strEncryptType[256], strPwd[20]="";

    FILE *fp;

    // Variables para ordenar las wifis
    struct _wifidata{
        int signal_strength;
        char ssid[12];
    };
    struct _wifidata wifidata[15];
    struct _wifidata wifidataaux;
    int j, k;
    
    // Variables para utilizar wifi oculta
    char strSSID[64];
    bzero(strSSID, 64);
	char encrypt_types[15][21], auth_modes[15][21];
    int n_encrypt_types, n_auth_modes;
    
    int error_code = 0, nRet = 0;


    //if((fp = fopen(WIFI_CONFIG, "r")))

    //{

    //    fscanf(fp, "SSID=%s\n", strSSID);

    //    fscanf(fp, "AUTH=%s\n", strAuthMode);

    //    fscanf(fp, "ENCR=%s\n", strEncryptType);

    //   // if(strcmp(strAuthMode, "OPEN")!=0)
	   // if(strcmp(strEncryptType, "NONE")!=0)

    //        fscanf(fp, "PWD=%s\n", strPwd);

    //    fclose(fp);

    //}

    
    

    system("dhcpcd rausb0 -k");
	
    sleep(5);    

	
    //YX_API_WIFI_Net_UninitWLAN();

    //sleep(2);

	if(Yx_Set_Wifi_Devname("rausb0") <0 ){

		TRACE(DEBUG_CRITICAL, "Yx_Set_Wifi_Devname ERROR\n");

		return 1;

	}
	//YX_API_WIFI_Net_UninitWLAN();
    if(YX_API_WIFI_Net_InitWLAN()==-1){

        TRACE(DEBUG_CRITICAL, "No se encuentra dispositivo WIFI\n");

        return 1;

    }

    sleep(5);
    
    strcpy(auth_modes[0], "NONE");
    strcpy(auth_modes[1], "WEP");
    //strcpy(auth_modes[2], "WPA"); /5.99R no acepta estos modos
	strcpy(auth_modes[2], "WPAPSK");
    //strcpy(auth_modes[4], "WPA2");/5.99R no acepta estos modos
	strcpy(auth_modes[3], "WPA2PSK");
    n_auth_modes = 4;
    
    /*strcpy(encrypt_types[0], "NONE");
    strcpy(encrypt_types[1], "WEP");
    strcpy(encrypt_types[2], "TKIP");
    strcpy(encrypt_types[3], "AES");
    strcpy(encrypt_types[4], "TKIPAES");
    n_encrypt_types = 5;*/
    
    
    YX_API_WIFI_Net_ScanWLAN();

    nMenu = 0;
    while(!bExit){
        switch(nMenu){
            case 0:
                
                YX_API_WIFI_Net_GetWLANCount(&wlan_count);
                
                if(wlan_count<0)
                {
                    YX_API_WIFI_Net_ScanWLAN();
                    
                    YX_API_WIFI_Net_GetWLANCount(&wlan_count);
                    if(wlan_count<0)
                        return 2;
                    
                }
                wlan_detected = wlan_count;
                
                //if(wlan_count>15) wlan_count = 15;
                TRACE(DEBUG_CRITICAL, "%d wlan_detected\n", wlan_detected); 
                TRACE(DEBUG_CRITICAL, "%d WIFIS encontradas\n", wlan_count);
                
                // Leemos las wifis para despuŽs ordenarlas
                for(i=0, j=0; i<wlan_count; i++){
                    YX_API_WIFI_Net_GetWLANResult(i, ssid, &signal_strength, auth_mode, encrypt_type);
                    
                    TRACE(DEBUG_CRITICAL, "ssid %s signal_strength %d auth_mode %s encrypt_type %s\n", ssid, signal_strength, auth_mode, encrypt_type);
                    
                    if(!isValidWifi(auth_mode, encrypt_type)){
                        TRACE(DEBUG_CRITICAL, "ssid %s DESECHADA\n", ssid);
                        continue;
                    }
                    
                    bzero(wifidata[j].ssid, 12);
                    strncpy(wifidata[j].ssid, ssid, 11);
                    wifidata[j].ssid[11] = '\0';
                    
                    wifidata[j].signal_strength = signal_strength;
                    
                    j++;
                    if(j>=15) break;
                }
                
                wlan_count = j;
				 TRACE(DEBUG_CRITICAL, "%d wlan_detected2\n", wlan_detected); 
                
                // Ordenamos las wifis (ordenaci—n por burbuja)
                for(i=0; i<wlan_count-1; i++){
                    for(j=i+1; j<wlan_count; j++)
                        if(wifidata[i].signal_strength < wifidata[j].signal_strength){
                            bzero(wifidataaux.ssid, 12);
                            strncpy(wifidataaux.ssid, wifidata[i].ssid, 11);
                            wifidataaux.ssid[11] = '\0';
                            wifidataaux.signal_strength = wifidata[i].signal_strength;
                            
                            bzero(wifidata[i].ssid, 12);
                            strncpy(wifidata[i].ssid, wifidata[j].ssid, 11);
                            wifidata[i].ssid[11] = '\0';
                            wifidata[i].signal_strength = wifidata[j].signal_strength;
                            
                            bzero(wifidata[j].ssid, 12);
                            strncpy(wifidata[j].ssid, wifidataaux.ssid, 11);
                            wifidata[j].ssid[11] = '\0';
                            wifidata[j].signal_strength = wifidataaux.signal_strength;
                        }
                }
                
                
                for(i = 0; i < wlan_count; i++){
                    bzero(ssidcp2,21);
                    snprintf(ssidcp2, 20, "%s SIG:%i", wifidata[i].ssid, wifidata[i].signal_strength);
                    ssidcp2[20] = '\0';
                    strncpy(wifiList[i], ssidcp2, 20);
                    wifiList[i][21] = '\0';
                    TRACE(DEBUG_CRITICAL, "wifilist %s\n", wifiList[i]);
                    
                }
                
                // A–adimos una opci—n para WIFIs ocultas
                strncpy(wifiList[wlan_count], MSG_WIFI_NEW, 20);
                wifiList[wlan_count][21] = '\0';
                wlan_count++;
                 TRACE(DEBUG_CRITICAL, "%d wlan_detected3\n", wlan_detected); 
                // Antiguo - Muestra la lista sin ordenar
                /*for(i = 0; i < wlan_count; i++){
                 
                 YX_API_WIFI_Net_GetWLANResult(i, ssid, &signal_strength, auth_mode, encrypt_type);
                 
                 bzero(ssidcp, 12);
                 bzero(ssidcp2,21);
                 TRACE(DEBUG_CRITICAL, "ssidcp %s ssi2 %s\n", ssidcp, ssidcp2);
                 strncpy(ssidcp, ssid, 11);
                 ssidcp[11] = '\0';
                 TRACE(DEBUG_CRITICAL, "ssidcp %s \n", ssidcp);
                 //wifiList[i][16] = '\0';
                 TRACE(DEBUG_CRITICAL, "signal %i\n", signal_strength);
                 snprintf(ssidcp2, 20, "%s SIG:%i", ssidcp, signal_strength);
                 ssidcp2[20] = '\0';
                 TRACE(DEBUG_CRITICAL, "ssi2 %s\n", ssidcp2);
                 //strncat(wifiList[i], ssidcp, 8);
                 strncpy(wifiList[i], ssidcp2, 20);
                 wifiList[i][21] = '\0';
                 TRACE(DEBUG_CRITICAL, "wifilist %s\n", wifiList[i]);
                 
                 }*/
                int k=0;
					  TRACE(DEBUG_CRITICAL, "%d k antes select\n", k);
                setShowMessages(0);
                forceSetline(0, MSG_WIFI_LIST);
                forceSetline(6, MSG_LIST_INFO_1);
                forceSetline(7, MSG_LIST_INFO_2);
                seleccion = seleccionaMultiple(keypad, wifiList, wlan_count, 1, 5);
                
                if (seleccion == NULL){
                    
                    TRACE(DEBUG_CRITICAL, "Pulsada tecla PAUSE\n");
                    reloadScreen();
                    return 1;
                    
                }
                if(strcmp(seleccion, MSG_WIFI_NEW)==0){
                    TRACE(DEBUG_CRITICAL, "NUEVA RED OCULTA pulsado\n");
                    nMenu = 1;
                }
                else{
					 TRACE(DEBUG_CRITICAL, "wlan_detected es %d \n", wlan_detected);
					 TRACE(DEBUG_CRITICAL, "wlan_count es %d \n", wlan_count);
					  
					  TRACE(DEBUG_CRITICAL, "%d k antes for wlan_detected i2\n", k);
					  TRACE(DEBUG_CRITICAL, "%i k antes for wlan_detected i22\n", k);
					for(k = 0; k < wlan_detected; k++){
					    
						TRACE(DEBUG_CRITICAL, "%d i dentor for wlan_detected4\n", k);
                        if(YX_API_WIFI_Net_GetWLANResult(k, ssid, &signal_strength, auth_mode, encrypt_type)==-1)
                        {
							TRACE(DEBUG_CRITICAL, "%d i dentro return1 for wlan_detected4\n", k);
                            reloadScreen();
                            return 1;
                        }
                        int ssid_len = (strlen(ssid)-1);
                        if(ssid_len>11) ssid_len = 11;
						TRACE(DEBUG_CRITICAL, "WLAN ssid:%s senal:%d  auth_mode:%s, encrypt:%s\n", ssid, signal_strength, auth_mode, encrypt_type);
                        if(strncmp(seleccion, ssid, ssid_len )==0){
                            break;
                        }
						
                    }
                    nMenu = 4;
                }
                break;
                
            case 1:
                forceSetline(0, MSG_WIFI_NEW_1);
                forceSetline(1, " ");
                forceSetline(2, " ");
                forceSetline(5, " ");
                forceSetline(6, MSG_LIST_INFO_6);
                forceSetline(7, " ");
                if(leeParametroExt(keypad, strSSID, 63, MSG_WIFI_NEW_SSID, ALFANUMERICO, 3, 4)==-1)
                {
                    /*reloadScreen();
                    return 3;*/
					nMenu = 0; break;
                }
                snprintf(ssid, 64, "%s", strSSID);
                TRACE(DEBUG_CRITICAL, "Nuevo ssid: %s\n ", ssid);
                nMenu = 2;
                break;
                
            case 2:
                forceSetline(0, MSG_WIFI_NEW_AUTH_MODE);
                seleccion = seleccionaMultiple(keypad, auth_modes, n_auth_modes, 1, 5);
                //seleccion = selecciona(keypad, MSG_WIFI_NEW_AUTH_MODE, "", auth_modes, n_auth_modes, 3, 4);
                if (seleccion == NULL){
                    nMenu = 1;
                    break;
                }
                strcpy(auth_mode, seleccion);
                TRACE(DEBUG_CRITICAL, "Nuevo auth_mode: %s\n ", auth_mode);
                if(strncmp(auth_mode, "NONE", 4)==0){
                    strcpy(auth_mode, "OPEN");
                    strcpy(encrypt_type, "NONE");
                }
                else if(strncmp(auth_mode, "WEP", 3)==0){
                    strcpy(auth_mode, "OPEN");
                    strcpy(encrypt_type, "WEP");
                }
                else
                    strcpy(encrypt_type, "");
                nMenu = 4;
                break;
                
            case 3: // Saltamos este paso
                forceSetline(0, MSG_WIFI_NEW_ENC_TYPE);
                seleccion = seleccionaMultiple(keypad, encrypt_types, n_encrypt_types, 1, 5);
                //seleccion = selecciona(keypad, MSG_WIFI_NEW_ENC_TYPE, "", encrypt_types, n_encrypt_types, 3, 4);
                if (seleccion == NULL){
                    nMenu = 2;
                    break;
                }
                strcpy(encrypt_type, seleccion);
                TRACE(DEBUG_CRITICAL, "Nuevo encrypt_type: %s\n ", encrypt_type);
                nMenu = 4;
                break;
                
            case 4:
				
                TRACE(DEBUG_CRITICAL, "%s: senal:%d  auth_mode:%s, encrypt:%s\n", ssid, signal_strength, auth_mode, encrypt_type);
                if(encrypt_type==NULL || strncmp(encrypt_type, strEncryptType, 4) !=0 ){
                    TRACE(DEBUG_CRITICAL, "Tiene pass\n");
                    forceSetline(0, seleccion);
                    forceSetline(1, " ");
                    forceSetline(2, " ");
                    forceSetline(5, " ");
                    forceSetline(6, MSG_LIST_INFO_3);
                    forceSetline(7, " ");
                    if(leeParametroExt(keypad, strPwdCat, 63, MSG_RTB_1, ALFANUMERICO, 3, 4)==-1)
                    {
                        reloadScreen();
                        return 1;
                    }
                    TRACE(DEBUG_CRITICAL, "strPwdCat:%s\n", strPwdCat);
                }
                else strcpy(strPwdCat, "");
                nMenu = 5;
                break;
                
            case 5:
				error_code = 0;
                if(strlen(encrypt_type)==0){
                        strcpy(encrypt_types[0], "TKIP");
                        strcpy(encrypt_types[1], "AES");
                        //strcpy(encrypt_types[2], "TKIPAES");5.99R no admite tipo
                        n_encrypt_types = 2;
                }
                else{
                    strcpy(encrypt_types[0], encrypt_type);
                    n_encrypt_types = 1;
                }
                
               
				for(i=0; i<n_encrypt_types; i++){
                    TRACE(DEBUG_CRITICAL, "ssid:%s, strPwd:%s,  auth_mode:%s, encrypt:%s\n", ssid, strPwdCat, auth_mode, encrypt_types[i]);
                    if(YX_API_WIFI_Net_ConfigWLAN(ssid, strPwdCat, auth_mode, encrypt_types[i])==-1)
                    {
                        TRACE(DEBUG_CRITICAL, "Error configuración\n");
                        error_code = 1;
                        continue;
                    }
                    
                    //YX_API_WIFI_Net_ConfigWLAN(ssid, "", "OPEN", "NONE");
                    
                    if(YX_API_WIFI_Net_ConnectWLAN() == -1){
                        TRACE(DEBUG_CRITICAL, "Imposible conectar a la wifi\n");
                        error_code = 4;
                        continue;
                    }
                    
                    forceSetline(1, " ");
                    forceSetline(2, " ");
                    forceSetline(5, " ");
                    forceSetline(6, " ");
                    forceSetline(7, " ");
                    showMessage(-1, 0, MSG_REDA_0, MSG_WAIT, 3, 4);
                    system("dhcpcd rausb0 -d -t 40");//5.99Q
                    
                    
                    if (!compruebaRedWifi())
                    {
                        TRACE(DEBUG_CRITICAL, "Error ip dhcp\n");
                        error_code = 1;
                        YX_API_WIFI_Net_UninitWLAN();
                        YX_API_WIFI_Net_InitWLAN();
                    }
                    else{
                        strcpy(encrypt_type, encrypt_types[i]);
                        break;
                    }
                }
                
                if(error_code==0){
                    if((fp = fopen(WIFI_CONFIG, "w")))
                        
                    {
                        
                        fprintf(fp, "SSID=%s\n", ssid);
                        
                        fprintf(fp, "AUTH=%s\n", auth_mode);
                        
                        fprintf(fp, "ENCR=%s\n", encrypt_type);
                        
                        if(strcmp(encrypt_type, "NONE")!=0)
                            
                            fprintf(fp, "PWD=%s\n", strPwdCat);
                        
                        TRACE(DEBUG_TRACE, "file written\n");
                        
                        fflush(fp);
                        
                        fsync(fileno(fp));
                        
                        fclose(fp);
                        
                    }
					reloadScreen();
                    bExit = -1;
                }
                else
                    nMenu = 6;
                
                break;
                
            case 6:
                YX_API_WIFI_Net_UninitWLAN();
                YX_API_WIFI_Net_InitWLAN();
                
                forceSetline(6, MSG_LIST_INFO_4);
                forceSetline(7, MSG_LIST_INFO_5);
                nRet = showMessage(keypad, -1, MSG_ERROR, MSG_WRONG_KEY, 3, 4);
                switch(nRet)
                {
                    case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
                        nMenu = 4;
                    break;
                    case KEY_MENU:
                        nMenu = 0;
                    break;
                    
                }
                break;
        }
    }


    /*for(i = 0; i < wlan_count; i++){

		 if(YX_API_WIFI_Net_GetWLANResult(i, ssid, &signal_strength, auth_mode, encrypt_type)==-1)
		 {
			 return 1;
		 }

        if(strncmp(seleccion, ssid, (strlen(ssid)-1) )==0){

            TRACE(DEBUG_CRITICAL, "%s: senal:%d  auth_mode:%s, encrypt:%s\n", ssid, signal_strength, auth_mode, encrypt_type);

            //if(strcmp(auth_mode, "OPEN")!=0){
			if(strncmp(encrypt_type, strEncryptType, 4) !=0 ){
				TRACE(DEBUG_CRITICAL, "Tiene pass\n");
				
					//5.99A
					while(!bExit)
					{
  
						switch(nMenu)
						{

					case 0:
							if (mode)
							{
								if(leeParametroExt(keypad, strPwdSize, 2, MSG_WIFI_2, NUMERO, 5, 6) == -1)
								{
									nMenu = 0;
									return 3;
								}
							}
							else 
							{
								if(leeParametroExt(keypad, strPwdSize, 2, MSG_WIFI_2, NUMERO, 3, 4) == -1)
								{
									nMenu = 0;
									return 3;
								}
							}
  							
							pwdSize = atoi(strPwdSize);
							TRACE(DEBUG_CRITICAL, "tamaño:%d ", pwdSize);
							nMenu = 1;
							
							 break;

					case 1:
							

								if(mode)
								{
									 if(leeParametroExt(keypad, strPwd, 20, MSG_RTB_1, ALFANUMERICO, 5, 6)==-1)
									 {
										 nMenu = 0;
										return 3;
									 }
								}				
								else 
								{
									if(leeParametroExt(keypad, strPwd, 20, MSG_RTB_1, ALFANUMERICO, 3, 4)==-1)
									{
										nMenu = 0;
										return 3;
									}
								}
						
								TRACE(DEBUG_CRITICAL, "Tiene pass2\n");
								//strcpy(strPwdCat,strPwd);
								TRACE(DEBUG_CRITICAL, "Tiene pass23333\n");
								
										//bzero(strPwd, 20);
										TRACE(DEBUG_CRITICAL, "Tiene pass2444444444444444\n");
								if(pwdSize>20)
									nMenu = 2;
								else
								{
									snprintf(strPwdCat, pwdSize+1, "%s", strPwd);
									bExit = -1;
								}
					
					 
							break;

					case 2:
							
								if(mode)
								{
									if(leeParametroExt(keypad, strPwd2, 20, MSG_RTB_1, ALFANUMERICO, 5, 6)==-1)
									{
										nMenu = 1;
										return 3;
									}
								}
								else 
								{
									if(leeParametroExt(keypad, strPwd2, 20, MSG_RTB_1, ALFANUMERICO, 3, 4)==-1)
									{
										nMenu = 1;
										return 3;
									}
								}
											
								TRACE(DEBUG_CRITICAL, "Tiene pass2\n");
								
								//strcat(strPwdCat,strPwd2);
								TRACE(DEBUG_CRITICAL, "Tiene pass23333\n");
								
									
									TRACE(DEBUG_CRITICAL, "Tiene pass2444444444444444\n");
								if(pwdSize>40)
									nMenu = 3;
								else
								{
									snprintf(strPwdCat, pwdSize+1, "%s%s", strPwd, strPwd2);
									bExit = -1;
								}
									
							
								
							 
							break;
							
					case 3:
							
								if(mode)
								{
									if(leeParametroExt(keypad, strPwd3, 20, MSG_RTB_1, ALFANUMERICO, 5, 6)==-1)
									{
										nMenu = 2;
										return 3;
									}
								}
								else 
								{
									if(leeParametroExt(keypad, strPwd3, 20, MSG_RTB_1, ALFANUMERICO, 3, 4)==-1)
									{
										nMenu = 2;
										return 3;
									}
								}
								
								TRACE(DEBUG_CRITICAL, "Tiene pass2\n");
								
								//strcat(strPwdCat,strPwd3);
								TRACE(DEBUG_CRITICAL, "Tiene pass23333\n");
								
									
									TRACE(DEBUG_CRITICAL, "Tiene pass2444444444444444\n");
								if(pwdSize>60)
									nMenu = 4;
								else
								{
									snprintf(strPwdCat, pwdSize+1, "%s%s%s", strPwd, strPwd2, strPwd3);
									bExit = -1;
								}
						
							
							break;
					
					case 4:
							
								if(mode)
								{
									if(leeParametroExt(keypad, strPwd4, 3, MSG_RTB_1, ALFANUMERICO, 5, 6)==-1)
									{
										nMenu = 3;
										return 3;
									}

								}
								else 
								{
									if(leeParametroExt(keypad, strPwd4, 3, MSG_RTB_1, ALFANUMERICO, 3, 4)==-1)
									{
										nMenu = 3;
										return 3;
									}
								}
								
								TRACE(DEBUG_CRITICAL, "Tiene pass2\n");
								//strcat(strPwdCat,strPwd4);
								TRACE(DEBUG_CRITICAL, "Tiene pass23333\n");
								
								snprintf(strPwdCat, pwdSize+1, "%s%s%s%s", strPwd, strPwd2, strPwd3, strPwd4);
														
								bExit = -1;
							
							break;
					default:
    						break;

					}
				 }
				 TRACE(DEBUG_CRITICAL, "Tiene pass999999\n");
					TRACE(DEBUG_CRITICAL, "strPwdCat:%s ", strPwdCat);
						if(strlen(strPwdCat) != pwdSize)
						{
							TRACE(DEBUG_CRITICAL, "Tiene passrrrr\n");
							return 1;
						}

			}
			

            else strcpy(strPwdCat, "");

			TRACE(DEBUG_CRITICAL, "ssid:%s, strPwd:%s,  auth_mode:%s, encrypt:%s\n", ssid, strPwdCat, auth_mode, encrypt_type);
            if(YX_API_WIFI_Net_ConfigWLAN(ssid, strPwdCat, auth_mode, encrypt_type)==-1)
			{
				TRACE(DEBUG_CRITICAL, "Error configuración\n");
				return 1;
			}

            //YX_API_WIFI_Net_ConfigWLAN(ssid, "", "OPEN", "NONE");

            if(YX_API_WIFI_Net_ConnectWLAN() == -1){

                TRACE(DEBUG_CRITICAL, "Imposible conectar a la wifi\n");

                return 4;

            }

            


            if (mode)
				showMessage(-1, 0, MSG_REDA_0, MSG_WAIT, 5, 6);
			else
				showMessage(-1, 0, MSG_REDA_0, MSG_WAIT, 3, 4);
            system("dhcpcd rausb0 -d");

			
			if (!compruebaRedWifi()) 
			{
				TRACE(DEBUG_CRITICAL, "Error ip dhcp\n");
				return 1;

			}
            


            // int wlan_state;

            // YX_API_WIFI_Net_CheckWLANState(&wlan_state);

            // TRACE(DEBUG_CRITICAL, "wlan_state = %d\n", wlan_state);

            


            if((fp = fopen(WIFI_CONFIG, "w")))

            {

                fprintf(fp, "SSID=%s\n", ssid);

                fprintf(fp, "AUTH=%s\n", auth_mode);

                fprintf(fp, "ENCR=%s\n", encrypt_type);

                if(strcmp(encrypt_type, "NONE")!=0)

                    fprintf(fp, "PWD=%s\n", strPwdCat);

                TRACE(DEBUG_TRACE, "file written\n");

                fflush(fp);

	   			fsync(fileno(fp));

                fclose(fp);

            }

            


            /*FtpInit();

            int size, ret = FtpConnect("213.98.254.190:21", &netBuf);

            printf("El ftpConnect devuelve: %d\n", ret);

            if(ret == 0)

                return -1;

            


            ret = FtpLogin("sthilodes", "sthd", netBuf);

            TRACE(DEBUG_CRITICAL, "El ftpLogin devuelve: %d\n", ret);

            


            ret = FtpChdir("/HMSIP2/sw", netBuf);

            TRACE(DEBUG_CRITICAL, "El ftpChdir devuelve: %d\n", ret);

            


            ret = FtpSize("HiloIPYX", &size, FTPLIB_ASCII, netBuf);

            TRACE(DEBUG_CRITICAL, "El ftpSize devuelve: %d, y el tamanyo es: %d\n", ret, size);

            


            ret = FtpGet("/root/testFTP", "HiloIPYX", FTPLIB_ASCII, netBuf);

            TRACE(DEBUG_CRITICAL, "Finalizada descarga 1, con codigo %d\n", ret);*//*

            


            break;

		}

    }*/

    

	connectedWifi = 1;
    return 0;

}

int isValidWifi(char *auth_mode, char *encrypt_type){
    if(strncmp(auth_mode, "OPEN", 4) ==0 ){
        if(strncmp(encrypt_type, "WEP", 3) ==0 ) return 1;
		if(strncmp(encrypt_type, "NONE", 3) ==0 ) return 1;//5.99Q
    }
    
    if(strncmp(auth_mode, "WPAPSK", 6) ==0 ){
        if(strncmp(encrypt_type, "AES", 3) ==0 ) return 1;
        if(strncmp(encrypt_type, "TKIP", 4) ==0 ) return 1;
       // if(strncmp(encrypt_type, "TKIPAES", 7) ==0 ) return 1; 5.99R no valido
    }
    
    if(strncmp(auth_mode, "WPA2PSK", 6) ==0 ){//5.99Q
        if(strncmp(encrypt_type, "AES", 3) ==0 ) return 1;
        if(strncmp(encrypt_type, "TKIP", 4) ==0 ) return 1;
        //if(strncmp(encrypt_type, "TKIPAES", 7) ==0 ) return 1;5.99R no valido
    }
    
    return 0;
}




int changepwd3G(int keypad){

  char usuario[51]="", password[51]="", init[20]="", telefono[10]="*99***1#", dialComand[10]="ATDT", ssidcp3[21], signal_3g[6]="", baud[10]="460800";//5.99A
  
  
  int retVal, signal_3g2;

  

  char command[240];

  //5.99A
  char *seleccion;


	char aux[100];
	FILE *fp;
	char *res="\0";
	int nMenu = 0, bExit = 0;

	
  char ttycat[40];
  char ttyecho[40];
  char ttykill[40], tmpBuff2[128];
  int lineCounter = 0, i;

	

	fp = fopen(MOBILE_CONFIG, "r");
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
    	fclose(fp);

	  while(!bExit)
  {
  	switch(nMenu)
  	{
		case 0:
			
			
			TRACE(DEBUG_CRITICAL, "11111111111\n");
			  showMessage(-1, 0, "", MSG_WAIT,  5, 6);	 
			  sprintf(ttycat, "cat /dev/ttyUSB0 > /root/CNF/sig3g &");
			  TRACE(DEBUG_CRITICAL, "ttycat %s\n", ttycat);
		      yos_systemcall_runSystemCMD(ttycat,NULL);
			  usleep(100);
			  sprintf(ttyecho, "/root/BIN/pppd file /root/CNF/mobile3g.cnf connect '/root/BIN/schat -v \"\" \"AT+CSQ\" \"\" \"AT\"' logfile /root/3g.log");
			  yos_systemcall_runSystemCMD(ttyecho,NULL);
			   
			  
			  
			  sleep(2);
			 
			 
			 
			  if (( fp = fopen("/root/CNF/sig3g", "r")) != NULL)
			  {
				
				TRACE(DEBUG_CRITICAL, "311111\n");
				
  				while (readLine(fp, aux, &lineCounter, NULL)>0)
				{
					res = strstr(aux, "+CSQ:");
					if ((res!=NULL))
                        {
                            res+=5;
                            for(i=0;i<2;i++) tmpBuff2[i] = *(++res);
                            tmpBuff2[i] = '\0';
                            
							strcpy(signal_3g, tmpBuff2);
							signal_3g[i] = '\0';
							signal_3g2 = atoi(signal_3g);
							TRACE(DEBUG_CRITICAL, "signal %s\n", signal_3g);
							TRACE(DEBUG_CRITICAL, "signal2 %s\n", tmpBuff2);
                            
                        }
					else
					{
						TRACE(DEBUG_CRITICAL, "11111111111876\n");
						snprintf(ssidcp3, 20, "        SIG:ERROR");
						ssidcp3[10] = '\0';

					}
					TRACE(DEBUG_CRITICAL, "322222\n");
				}
				
    				fclose(fp);
					TRACE(DEBUG_CRITICAL, "111111111114\n");
					snprintf(ssidcp3, 20, "%cSIG:%i", signal_3g2);
					ssidcp3[10] = '\0';
					TRACE(DEBUG_CRITICAL, "111111111115\n");
			
			  }
			  else
			  {
				  TRACE(DEBUG_CRITICAL, "111111111117\n");
					snprintf(ssidcp3, 20, "        SIG:ERROR");
					ssidcp3[10] = '\0';

			  }
			  sprintf(ttykill, "killall cat /dev/ttyUSB0"); 
			  TRACE(DEBUG_CRITICAL, "ttykill %s\n", ttykill);
			  yos_systemcall_runSystemCMD(ttykill,NULL);

			  if ((retVal = showMessage(keypad, 1, MSG_PRESS_KEY, ssidcp3, 5, 6)) == KEY_MENU ) return -1;
    					
			nMenu = 1;
			break;
  		

		case 1:
			
			if(leeParametro(keypad, usuario, 30, MSG_RTB_0, ALFANUMERICO, 5, 6) == -1) nMenu = 0;
			else nMenu = 2;
  		break;
			
  		case 2:
			
			if(leeParametro(keypad, password, 30, MSG_RTB_1, ALFANUMERICO, 5, 6) == -1) nMenu = 1;
  			else nMenu = 3;
			
  		break;

		case 3:
  			
			if(leeParametro(keypad, telefono, 10, MSG_RTB_2, PREFIJO, 5 , 6) == -1) nMenu = 2;
  			else nMenu = 4;
			
			
		break;
			
    	case 4:
			
			if(leeParametro(keypad, dialComand, 10, "          DIAL COMAND", ALFANUMERICO, 5 , 6) == -1) nMenu = 3;
  			else nMenu = 5;
			
  		break;    	    	
		
		case 5:
				strcpy(baud, "460800");
			  	if(leeParametro(keypad, baud, 10, "             BAUD", NUMERO, 5 , 6) == -1) nMenu = 4;
  				else 
					bExit = -1;
  		break;

  		
    	default:
    		break;
	}
  }  
 
  
  TRACE(DEBUG_CRITICAL, "El nombre de usuario introducido es --%s--\n", usuario);  
  TRACE(DEBUG_CRITICAL, "La clave de acceso es --%s--\n", password);

	configuraEnlacePPP3G(usuario, password, telefono, dialComand, baud);
	if (estaPPPConectado()) desconectaPPP();
	sleep(1);
  //sprintf(command, "/root/BIN/pppd file /root/CNF/Telefonica.3g connect '/root/BIN/schat -v \"\" \"AT\" \"\" \"ATDT*99***1# CONNECT\"' logfile /root/3g.log debug user \"%s\" password \"%s\"", usuario, password);
   
  sprintf(command, "/root/BIN/pppd file /root/CNF/Telefonica.3g connect '/root/BIN/schat -v \"\" \"AT\" \"\" \"%s%s CONNECT\"' logfile /root/3g.log debug user \"%s\" password \"%s\"", dialComand, telefono, usuario, password);
  system(command);
  

   

    return 0;

}


int MobileMenuConfig(int keypad, int mode)// Cambio para Hybroad en modo 1 registrando o 0 menu configuración
{
  char usuario[51]="", password[51]="", init[20]="", telefono[10]="*99***1#", dialComand[10]="ATDT", ssidcp3[26]="", signal_3g[6] = "", baud[10]="460800";//5.99A
  
  int retVal, signal_3g2;

 

  char aux[100];
  char *res="\0";
  char command[240];

  //5.99A
  char *seleccion;

  char ttycat[40];
  char ttyecho[40];
  char ttykill[40], tmpBuff2[128];
  int lineCounter = 0, i;


  FILE *fp;
  int bExit = 0, nMenu = 0;

	
  // Lectura de los paràmetros por defecto de configuración del modem (Fichero RTBConfig).
  // Estos valores serán iguales a RTB.INI la primera vez que se configure la caja.

  if (existsFile(MOBILE_CONFIG))
  {
    fp = fopen(MOBILE_CONFIG, "r");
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
    	fclose(fp);
  }

  // MOBILECONFIG_3G
	if (!existsFile(MOBILECONFIG_3G))
	{

	  fp = fopen(MOBILECONFIG_3G, "w");
	  if(fp != NULL){
		fprintf(fp, "/dev/ttyUSB0\n");
		fflush(fp);
		fsync(fileno(fp));
		fclose(fp);
	  }
	} 
  
  TRACE(DEBUG_CRITICAL, "El nombre de usuario introducido es --%s--\n", usuario);  
  TRACE(DEBUG_CRITICAL, "La clave de acceso es --%s--\n", password);
  TRACE(DEBUG_CRITICAL, "El telefono es --%s--\n", telefono);
  TRACE(DEBUG_CRITICAL, "El dialComand es --%s--\n", dialComand);
  TRACE(DEBUG_CRITICAL, "El opcionBaud es --%s--\n", baud);
  
  

	
   
  
  while(!bExit)
  {
  	switch(nMenu)
  	{
		case 0:
			
			
			TRACE(DEBUG_CRITICAL, "11111111111\n");
			  if(mode)
			  {
				showMessage(-1, 0, "", MSG_WAIT,  3, 4);
			  }
			  else
			  {
				showMessage(-1, 0, "", MSG_WAIT,  5, 6);
			  }	 
			  sprintf(ttycat, "cat /dev/ttyUSB0 > /root/CNF/sig3g &");
			  TRACE(DEBUG_CRITICAL, "ttycat %s\n", ttycat);
		      yos_systemcall_runSystemCMD(ttycat,NULL);
			  usleep(100);
			  sprintf(ttyecho, "/root/BIN/pppd file /root/CNF/mobile3g.cnf connect '/root/BIN/schat -v \"\" \"AT+CSQ\" \"\" \"AT\"' logfile /root/3g.log");
			  yos_systemcall_runSystemCMD(ttyecho,NULL);
			  
			  sleep(2);
			 
			 
			 
			  if (( fp = fopen("/root/CNF/sig3g", "r")) != NULL)
			  {
				
				TRACE(DEBUG_CRITICAL, "311111\n");
				
  				while (readLine(fp, aux, &lineCounter, NULL)>0)
				{
					res = strstr(aux, "+CSQ:");
					if ((res!=NULL))
                        {
                            res+=5;
                            for(i=0;i<2;i++) tmpBuff2[i] = *(++res);
                            tmpBuff2[i] = '\0';
                            
							strcpy(signal_3g, tmpBuff2);
							signal_3g[i] = '\0';
							signal_3g2 = atoi(signal_3g);
							//5.99b
							if(signal_3g2 == 99)
								signal_3g2 = 0;
							signal_3g2 = signal_3g2*3;
							TRACE(DEBUG_CRITICAL, "signal %s\n", signal_3g);
							TRACE(DEBUG_CRITICAL, "signal*3 %i\n", signal_3g2);
							TRACE(DEBUG_CRITICAL, "signal2 %s\n", tmpBuff2);
                            
                        }
					else
					{
						TRACE(DEBUG_CRITICAL, "11111111111876\n");
						snprintf(ssidcp3, 26, "        SIG:ERROR        ");
						ssidcp3[26] = '\0';

					}
					TRACE(DEBUG_CRITICAL, "322222\n");
				}
				
    				fclose(fp);
					TRACE(DEBUG_CRITICAL, "111111111114\n");
					snprintf(ssidcp3, 26, "          SIG:%i        ", signal_3g2);
					ssidcp3[26] = '\0';
					TRACE(DEBUG_CRITICAL, "111111111115\n");
			
			  }
			  else
			  {
				  TRACE(DEBUG_CRITICAL, "111111111117\n");
					snprintf(ssidcp3, 26, "        SIG:ERROR        ");
					ssidcp3[26] = '\0';

			  }
			  sprintf(ttykill, "killall cat /dev/ttyUSB0"); 
			  TRACE(DEBUG_CRITICAL, "ttykill %s\n", ttykill);
			  yos_systemcall_runSystemCMD(ttykill,NULL);
			  if(mode)
			  {
				showMessage(-1, 0, " ", " ", 1, 2);
				
				if ((retVal = showMessage(keypad, 1, MSG_INST_5, ssidcp3, 3, 4)) == KEY_MENU ) return -1;
			  }
			  else
			  {
				 if ((retVal = showMessage(keypad, 1, MSG_PRESS_KEY, ssidcp3, 5, 6)) == KEY_MENU ) return -1;
			  }
			nMenu = 1;
			break;
  		

		case 1:
			TRACE(DEBUG_CRITICAL, "El opcionBaud es --%s--\n", baud);	
			if(mode)
			{
            showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
			showMessage(-1, 0, MSG_INST_1, MSG_LIST_INFO_7, 2, 7);
  			if(leeParametro(keypad, usuario, 30, MSG_RTB_0, ALFANUMERICO, 3, 4) == -1) nMenu = 0;
			else nMenu = 2;
			}
			else
			{
			if(leeParametro(keypad, usuario, 30, MSG_RTB_0, ALFANUMERICO, 5, 6) == -1) nMenu = 2;
			else nMenu = 2;
			}

  			
  		break;
			
  		case 2:
			TRACE(DEBUG_CRITICAL, "El opcionBaud es --%s--\n", baud);	
			if(mode)
			{
			showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
  			if(leeParametro(keypad, password, 30, MSG_RTB_1, ALFANUMERICO, 3, 4) == -1) nMenu = 1;
  			else nMenu = 3;
			}
			else
			{
			if(leeParametro(keypad, password, 30, MSG_RTB_1, ALFANUMERICO, 5, 6) == -1) nMenu = 1;
  			else nMenu = 3;
			}
  		break;

		case 3:
			TRACE(DEBUG_CRITICAL, "El opcionBaud es --%s--\n", baud);	
  			if(mode)
			{
			showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
  			if(leeParametro(keypad, telefono, 10, MSG_RTB_2, PREFIJO, 3 , 4) == -1) nMenu = 2;
  			else nMenu = 4;
			}
			else
			{
			if(leeParametro(keypad, telefono, 10, MSG_RTB_2, PREFIJO, 5 , 6) == -1) nMenu = 2;
  			else nMenu = 4;
			}
			
		break;
			
    	case 4:
			TRACE(DEBUG_CRITICAL, "El opcionBaud es --%s--\n", baud);	
			if(mode)
			{
            showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
  			if(leeParametro(keypad, dialComand, 10, "          DIAL COMAND", ALFANUMERICO, 3 , 4) == -1) nMenu = 3;
  			else nMenu = 5;
			}
			else
			{
			if(leeParametro(keypad, dialComand, 10, "          DIAL COMAND", ALFANUMERICO, 5 , 6) == -1) nMenu = 3;
  			else nMenu = 5;
			}
  		break;    	    	
		
		case 5:
			strcpy(baud, "460800");
			  TRACE(DEBUG_CRITICAL, "El opcionBaud es --%s--\n", baud);	
			if(mode)
			{
            showMessage(-1, 0, MSG_LIST_INFO_1, MSG_LIST_INFO_8, 5, 6);//5.99M
  			if(leeParametro(keypad, baud, 10, "          BAUD", PREFIJO, 3 , 4) == -1) nMenu = 4;
  			else bExit = -1;
			}
			else
			{
			if(leeParametro(keypad, baud, 10, "          BAUD", PREFIJO, 5 , 6) == -1) nMenu = 4;
  			else bExit = -1;
			}
			
			
  		break;

  		
    	default:
    		break;
	}
  }  
 
  TRACE(DEBUG_CRITICAL, "El nombre de usuario introducido es --%s--\n", usuario);  
  TRACE(DEBUG_CRITICAL, "La clave de acceso es --%s--\n", password);
  TRACE(DEBUG_CRITICAL, "El telefono es --%s--\n", telefono);
  TRACE(DEBUG_CRITICAL, "El dialComand es --%s--\n", dialComand);
 
 configuraEnlacePPP3G(usuario, password, telefono, dialComand, baud);

  //sprintf(command, "/root/BIN/pppd file /root/CNF/Telefonica.3g connect '/root/BIN/schat -v \"\" \"AT\" \"\" \"ATDT*99***1# CONNECT\"' logfile /root/3g.log debug user \"%s\" password \"%s\"", usuario, password);
   
  sprintf(command, "/root/BIN/pppd file /root/CNF/Telefonica.3g connect '/root/BIN/schat -v \"\" \"AT\" \"\" \"%s%s CONNECT\"' logfile /root/3g.log debug user \"%s\" password \"%s\"", dialComand, telefono, usuario, password);
  TRACE(DEBUG_CRITICAL, "%s\n", command);
  system(command);
  
  connectedBox3G = 1;
  return 0;
}

//Cambio del modo de conexion

int changeConfig(int keypad)
{
	char buf[41], *aux;
	char modos[15][21];
	int nRet = 0, ret, nModos;
	int nMenu = 0;//MB Abril 2011
	int bExit = 0;
	int retVal = 0;
	FILE *fp;
	
	extern int logConnection;
	extern pthread_mutex_t logConnLock, connectedBoxLock;

	//if(YX_API_WIFI_Net_InitWLAN()==-1)
	if(YX_API_WIFI_Set_DevName("rausb0") != 0 )
	{
		
		strcpy(modos[0], "ADSL");
		strcpy(modos[1], "RTB");
		if(YX_API_3G_Net_Detect()<0)
		{
			TRACE(DEBUG_CRITICAL, "Modulo 3g desactivado\n");
			TRACE(DEBUG_CRITICAL, "Modulo 3g desactivado %i valor\n", YX_API_3G_Net_Detect());
			nModos=2;
		}
		else
		{
			TRACE(DEBUG_CRITICAL, "Modulo 3g activado\n");
			strcpy(modos[2], "3G");
			nModos=3;
		}
		//modos[15][41] = {"RTB", "ADSL"};
	}
	else
	{
		strcpy(modos[0], "ADSL");
		strcpy(modos[1], "RTB");
		strcpy(modos[2], "WIFI");
		nModos=3;
		//modos[15][41] = {"RTB", "ADSL", "WIFI", "3G"};
	}
	while(!bExit)
	{
		switch(nMenu)
		{
			
			
			case 0:
				//Aqui se indica si hay conexion: S/N
				showMessage(-1, 0, "", "", 1, 2);//5.99M
				nRet = showMessageExt(keypad, -1, MSG_RED1_0, MSG_RED7_1, 6, buf, 41, 5, 6);
				switch(nRet)
				{
					case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE 
						
						if(buf[strlen(buf)-1] == 'S' || buf[strlen(buf)-1] == 'Y'){
							retVal = 0;
							nMenu = 1;
						}
						else
						{
							retVal = 1;
							remove(CONNFILE);
							connectedBox = 0;
							showMessage(keypad, 1, MSG_ADMIN_MENU_2_2, MSG_TECLA_CONF, 5, 6);
							nMenu = 5;
						}
					break;
					case KEY_MENU: 
						bExit = -1;
						retVal = 0;
						break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
				}
				//Aqui se indica el modo: RTB o LAN
				if(retVal == 0 && nMenu == 1){
					TRACE(DEBUG_CRITICAL, "Entrando\n");
					aux = selecciona(keypad, MSG_RED1_0, MSG_CONEX_0, modos, nModos, 5, 6);
					if(aux != NULL){
						if(strcmp(aux, "RTB") == 0) nMenu = 2; //menu de configuracion RTB
						else if(strcmp(aux, "WIFI") == 0) 
						{
							showMessage(-1, 0, MSG_CON_RED, " ", 5, 6);
							nMenu = 3;
						}
						else if(strcmp(aux, "3G") == 0) nMenu = 4;
						else nMenu = 1;
					}
					else nMenu = 0; //otra vez a introducir los codigos
				}
			break;
			case 1:
				nRet = networkMenuConfig(keypad, 0);
				switch(nRet)
				{
					case KEY_PAUSE:
						remove(CONNFILE);
						remove(PPP_BOX);
						remove(MOBILE_CONFIG);
						remove(WIFI_CONFIG);
						
                        if ((fp = fopen(CONNFILE, "w"))!=NULL)
                        {
                            fsync(fileno(fp));
                            fclose(fp);
                        }
						showMessage(keypad, 1, MSG_ADMIN_MENU_2_2, MSG_TECLA_CONF, 5, 6);
						connectedBox = 1;
						nMenu = 5; 
						break;//febrero 2013 cambio KEY_MENU por KEY_PAUSE 
					case KEY_MENU: nMenu = 0; break;//febrero 2013 cambio KEY_PAUSE por KEY_MENU
				}
			break;
			
				
			case 2:
				// Menu de configuracion de RTB
				if(RTBMenuConfig(keypad, 0) == -1){
					nMenu = 0; //volvemos atras a partir de con conexion
					TRACE(DEBUG_CRITICAL, "Nos salimos y vamos al 3\n");
				}
				else
				{
					//nos conectamos con el servidor remoto
					pthread_mutex_lock(&logConnLock);
					logConnection = 1;
					pthread_mutex_unlock(&logConnLock);
					ret = conectaPPP(5, 6);
					
					while(ret != PPP_CONNECTED)
					{
						//febrero 2013 cambio KEY_MENU por KEY_PAUSE
						if(showMessage(keypad, 1, MSG_MENU_REIN, MSG_PAUSA_CAM, 5, 6) != KEY_PAUSE)
						{
							nMenu = 0; //volvemos atras
							ret = PPP_CONNECTED; //salimos del bucle
						}
						else
						{//pulsamos reintentar
							pthread_mutex_lock(&logConnLock);
							logConnection = 1;
							pthread_mutex_unlock(&logConnLock);
							ret = conectaPPP(5, 6);
							bExit = -1;
						}
					}
					pthread_mutex_lock(&logConnLock);
					logConnection = 0;
					pthread_mutex_unlock(&logConnLock);
					pthread_mutex_lock(&connectedBoxLock);
					connectedBox = 2;
					pthread_mutex_unlock(&connectedBoxLock);
					remove(CONNFILE);
					remove(CONFIG_FILE);
					remove(MOBILE_CONFIG);
					remove(WIFI_CONFIG);
					if ((fp = fopen(CONNFILE, "w"))!=NULL)
					{
						fsync(fileno(fp));
						fclose(fp);
					}
					//5.99W RTB
					if ((fp = fopen(PPP_BOX, "w"))!=NULL)
					{
						fsync(fileno(fp));
						fclose(fp);
					}
					if (estaPPPConectado()) desconectaPPP();
					killDHCP();
					system("route delete default");
					showMessage(keypad, 1, MSG_ADMIN_MENU_2_2, MSG_TECLA_CONF, 5, 6);
					nMenu = 5;
					
				}
			break;
			//MB ENERO 2011
							

			case 3:

                		// Escaneamos lista de WIFIS
						TRACE(DEBUG_CRITICAL, "wifi!!!!!!\n");
                		//nRet = scanWifi(keypad, 1);
						nRet = scanWifi(keypad);//5.99m

                		switch(nRet)

                		{

                    			case 0: 
									remove(CONNFILE);
									remove(CONFIG_FILE);
									remove(MOBILE_CONFIG);
									remove(RTB_CONFIG);
									showMessage(keypad, 1, MSG_ADMIN_MENU_2_2, MSG_TECLA_CONF, 5, 6);
									
                                    if ((fp = fopen(CONNFILE, "w"))!=NULL)
                                    {
                                        fsync(fileno(fp));
                                        fclose(fp);
                                    }
									connectedBox = 3;
									connectedWifi = 1;
                      				nMenu = 5; 
									break;

								//Sin wifi
								case 1:
									showMessage(keypad, 0, MSG_CON_ERR_2, MSG_TECLA_CONF,  5, 6);
									nMenu = 0; 
									break;
									
								//Redes no detectadas
								case 2: 
									showMessage(keypad, 0, MSG_WIFI_0, MSG_TECLA_CONF,  5, 6);
									nMenu = 0; 
									break;
								//Error Clave
								case 3:
									showMessage(keypad, 0, MSG_RTB_ERR1, MSG_TECLA_CONF,  5, 6);
									nMenu = 0;
									break;
								//Error password
								case 4: 
									showMessage(keypad, 0, MSG_RTB_ERR1, MSG_TECLA_CONF,  5, 6);
									nMenu = 0;
									break;

                    			default: nMenu = 0; break;

                		}

                	break;

			 case 4:
						TRACE(DEBUG_CRITICAL, "3gggggggggg!!!!!!\n");
						nRet = MobileMenuConfig(keypad, 0);
						TRACE(DEBUG_CRITICAL, "3gggg!!!!!!\n");
                		switch(nRet)

                		{

                    			case 0:
									remove(CONNFILE);
									remove(CONFIG_FILE);
									remove(WIFI_CONFIG);
									remove(RTB_CONFIG);
									showMessage(keypad, 1, MSG_ADMIN_MENU_2_2, MSG_TECLA_CONF, 5, 6);
									connectedBox = 4;
									connectedBox3G = 1;
									
                                    if ((fp = fopen(CONNFILE, "w"))!=NULL)
                                    {
                                        fsync(fileno(fp));
                                        fclose(fp);
                                    }
									nMenu = 5; 
									break;

                    			default: nMenu = 0; break;

                		}

                	break;
				case 5: bExit = -1; break;
			

			default:
			break;
		}
	}
	TRACE(DEBUG_CRITICAL, "SALIENDO!!!!!!\n");
	return retVal;
}

//Marzo 2013
int compruebaRedWifi()
{
	FILE *fp;
	int ethState = 0, lineCounter = 0;
	char lineBuffer[128];


	char buf[128];
    snprintf(buf, 128, "ifconfig > /root/CNF/netState");
	if(yos_systemcall_runSystemCMD(buf,NULL)==0)
	{


#ifdef YUXING
	  if ((fp=fopen("/root/CNF/netState", "r"))!=NULL)
#endif
	{
	  while(leeLinea(fp, lineBuffer, &lineCounter, NULL)>0)
	  {
	    if ((strstr(lineBuffer, "rausb0"))!=NULL)
	    {
	      ethState = 1;
	      break;	  
	    }
	  }
	  fclose(fp);

	  
#ifdef YUXING
	  remove("/root/CNF/netState");
#endif

	}
	}
	return ethState;
}

//5.98
/*! \fn int menuAdminAutodiag(int keypad)
 *  \brief Shows the admin config menu
 *  \param keypad
 *  Detailed description should go here
 *
 */
//int menuAdminAutodiag(int keypad)
int menuAdminAutodiag(int keypad, char *versionSw)//5.99M
{
  int nOption = 0;
  int bExit = 0;
  char key;
  char *aMenuD[MAX_AUTOD_OPTIONS] = {MSG_MENU_AUTOD_1, MSG_MENU_AUTOD_2, MSG_MENU_AUTOD_3,  MSG_MENU_AUTOD_4, MSG_MENU_AUTOD_5};//5.99M
  //char strTmp[STRLEN], strLimp[STRLEN];
  char buf[21];
  FILE *fp;
  //Variables locales para leer datos de ip
  char cmdIP[24];
  int lineCnt;
  char line[128], *ptr; 
  char IpStr[16];
  char hddInfo[24];
  long int size;
  float percentageFree;
  int error=0;
   //5.99M
  char *res = "\0", *tmpBuff = "\0", tmpStrIP[16] = "\0";
  int k = 0;
  int i = 0;
  char strTmp[STRLEN];
  int retVal;

  showMessage(-1, 0, MSG_MENU_INFO, aMenuD[nOption], 5, 6);
#ifdef NETGEM
  while(!bExit && (retVal = read(keypad, &key, 1)) > 0)
#else
#ifdef YUXING
  while(!bExit && (key = capturaTeclaYuxing()) )
#endif
#endif
  {
	TRACE(DEBUG_ERROR, "Otra mas\n");
    	switch(key)
		{
      		case KEY_CHANNEL_PLUS:    // Channel+ (Right)
        	break;
      		case KEY_CHANNEL_MINUS:   // Channel- (Left)
        	break;
      		case KEY_VOL_MINUS:        // Volume+ (Up)
        		nOption++;
        		if(nOption >= MAX_AUTOD_OPTIONS) nOption = 0;
        	break;
      		case KEY_VOL_PLUS:       // Volume- (Down)
        		nOption--;
        		if(nOption < 0) nOption = MAX_AUTOD_OPTIONS - 1;
        	break;
      		case KEY_PAUSE:           // Ok
        		switch(nOption)
				{
          			case 0:
            			menuAutoEst(keypad);
						nOption =0;
						break;	
          			case 1:
            									
						system(WRITE_DISK_INFO_TEMP_FILE_COMMAND);/// Se llama al comando que crea el fichero temporal de informacion del disco duro
						
						memset(line, '\0', 128);
						
						if ((fp = fopen(HDINFOFILE, "r"))!=NULL)
						{
							
												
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
									error = 1;
									
								}
							}
							size = atol(ptr);/// Una vez llegado a la capacidad del disco, se pasa lee el tamaño (en KB)
							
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
									error = 1;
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
									error = 1;
								}
							}
							TRACE(DEBUG_CRITICAL,"final\n");
							percentageFree = atof(ptr)	/ (size) * 100;/// Se calcula el porcentaje de espacio libre
							
							size /= 1024;/// Se divide el tamaño total entre 1024 para pasarlo a MB
							size /= 1024;
							TRACE(DEBUG_CRITICAL,"finall\n");
							fclose(fp);
							remove(HDINFOFILE);
							TRACE(DEBUG_CRITICAL,"finalll\n");
							sprintf(hddInfo, "GB:%li FREE:%5.2f%%%%", size, percentageFree);
							//strcpy(hddInfo, "SIZE:%d FREE%d ", size , percentageFree);
							if(!error)
								showMessageExt(keypad, -1, MSG_MENU_AUTOD_2, hddInfo, 6, buf, 41, 5, 6);
								
							else
								showMessageExt(keypad, -1, MSG_MENU_AUTOD_2, MSG_ERROR, 6, buf, 41, 5, 6);
							TRACE(DEBUG_CRITICAL,"finallll\n");
						}
						else
							showMessageExt(keypad, -1, MSG_MENU_AUTOD_2, MSG_ERROR, 6, buf, 41, 5, 6);
						nOption =1;
						TRACE(DEBUG_CRITICAL,"finallllllll\n");
						break;	
          			case 2:
            		
//						if (connectedBox == 1)
//						{
//					
//#ifdef NETGEM
//							strcpy(cmdIP, "ifconfig eth0 > /tmp/mnt/hda2/CNF/ip");
//#else
//#ifdef YUXING
//							strcpy(cmdIP, "ifconfig -a eth0 > /root/cnf/ip");
//#endif
//#endif
//							
//							system(cmdIP);
//							sleep(1);
//							if((fp = fopen(IFCONFIG_FILE, "r")))
//							{
//								readLine(fp, line, &lineCnt, NULL);
//							    readLine(fp, line, &lineCnt, NULL);
//								TRACE(DEBUG_CRITICAL, "line %s\n", line);
//								if (strstr(line, "inet addr:"))
//								{
//									TRACE(DEBUG_CRITICAL, "line dentro\n");
//									if(strchr(line, 'i')!= NULL)				
//    
//										showMessageExt(keypad, -1, MSG_MENU_AUTOD_3, MSG_OK, 6, buf, 41, 5, 6);
//									else
//										showMessageExt(keypad, -1, MSG_MENU_AUTOD_3, MSG_ERROR, 6, buf, 41, 5, 6);
//
//								}
//								
//							 fclose(fp);
//							 remove(IFCONFIG_FILE);//5.99A
//
//							}
//							else
//							{
//								showMessageExt(keypad, -1, MSG_MENU_AUTOD_3, MSG_ERROR, 6, buf, 41, 5, 6);
//
//							}
//						}
//						else
//						{
//							showMessageExt(keypad, -1, MSG_MENU_AUTOD_3, MSG_ERROR, 6, buf, 41, 5, 6);
//
//						}

						//5.99M
						tmpStrIP[16] = "\0";
						IpStr[16] = "\0";
						k=0;

#ifdef YUXING
							strcpy(cmdIP, "ifconfig -a eth0 > /root/CNF/ip");
#endif

							
							system(cmdIP);
							sleep(1);
							if((fp = fopen(IFCONFIG_FILE, "r")))
							{
								readLine(fp, line, &lineCnt, NULL);
							    readLine(fp, line, &lineCnt, NULL);
								TRACE(DEBUG_CRITICAL, "line %s\n", line);
								if (strstr(line, "inet addr:"))
								{
									TRACE(DEBUG_CRITICAL, "line dentro\n");
									ptr = strchr(line, 'i');
									for(i=0; i<9; i++)
									{
										ptr++;
									}
									
									while ((*ptr!=' '))
									{
										memcpy(&IpStr[k], ++ptr, 1);
										printf("%s\n", ptr);
										k++;
									}
									IpStr[k] = '\0';
									strncpy(tmpStrIP, IpStr, 16);
									res = strtok_rr(tmpStrIP, '.', &tmpBuff);
									if (res!=NULL)
									{
									 snprintf(IpStr, 16, "%03d", atoi(res));
									 while ((res = strtok_rr(NULL, '.', &tmpBuff))!=NULL)
										snprintf(IpStr, 16, "%s.%03d", IpStr, atoi(res));
									}	
									snprintf(strTmp, STRLEN, "%c%c%c.%c%c%c.%c%c%c.%c%c%c", 
									  IpStr[0],  IpStr[1],  IpStr[2],
									  IpStr[4],  IpStr[5],  IpStr[6],
									  IpStr[8],  IpStr[9],  IpStr[10],
									  IpStr[12], IpStr[13], IpStr[14]);
    
									retVal = showMessageExt(keypad, -1, "IP", strTmp, 6, buf, 41, 5, 6);
								}
								else
								{
									retVal = showMessageExt(keypad, -1, "IP", MSG_RED_ERR_9, 6, buf, 41, 5, 6);
									
								}
							 fclose(fp);

							}
							else
							{
								retVal = showMessageExt(keypad, -1, "IP", MSG_RED_ERR_9, 6, buf, 41, 5, 6);
							}
						nOption =2;
						break;	
					
					//case 3:
					//	if ((fp = fopen(SERVERS_FILE2, "r")))
					//	  {
					//		fscanf(fp, "FTP=%s\n",IpStr);
					//		fclose(fp);
					//	  }
					//	////system("/bin/telnet/");
					//	nOption =3;
					//	break;
					case 3://5.99m
						//verSW = "\0";
						printf("case3\n");
						printf("versionSw%s\n", versionSw);
						/*strcpy(verSW, versionSw);
						printf("verSW%s\n", verSW);*/
						showMessageExt(keypad, -1, MSG_MENU_AUTOD_4, versionSw, 6, buf, 41, 5, 6);
						
						break;
					//5.99M
					case 4:
						menuTest(keypad);
						break;
					
          			default:
            			
            			break;
				}
        	//break;
		
      		
		
		case KEY_MENU:  // Menu
		case 0:
			bExit = -1;
		break;
  		default:  // ¿uh?
    		break;
    	
  }
  showMessage(-1, 0, MSG_MENU_INFO, aMenuD[nOption], 5, 6);
  }
  return 0;
}


//MB Noviembre 2010
/*! \fn int menuAdminDeleteFile(int keypad, void(fnDeleteOrdMenu)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)())
 *  \brief Shows the admin config menu
 *  \param keypad
 *  Detailed description should go here
 *
 */
int menuAutoEst(int keypad)
{
  int nOption = 0;
  int bExit = 0;
  int retVal;
  char key;
  char *aMenuDf[MAX_AUTOD_OPTIONS_1] = {MSG_MENU_AUTOD_1_1, MSG_MENU_AUTOD_1_2, MSG_MENU_AUTOD_1_3, MSG_MENU_AUTOD_1_4};
  char buf[21];
  char hourCon[16];
  int tmph ,tmpm, tmps, tmpd, tmpmt, tmpy;
  char *tmpBuff, *ptr, tmpStrBuff[FILEBUFFSIZE], lineBuffer[FILEBUFFSIZE];
  int lineCounter = 0;
  int readA, readB;
  extern Date connStart;
  FILE *fp;
  struct stat st;
	
	
  showMessage(-1, 0, MSG_MENU_INFO, aMenuDf[nOption], 5, 6);
#ifdef NETGEM
  while(!bExit && (retVal = read(keypad, &key, 1)) > 0)
#else
#ifdef YUXING
  while(!bExit && (key = capturaTeclaYuxing()) )
#endif
#endif
  {
	TRACE(DEBUG_ERROR, "Otra mas\n");
    	switch(key)
		{
      		case KEY_CHANNEL_PLUS:    // Channel+ (Right)
        	break;
      		case KEY_CHANNEL_MINUS:   // Channel- (Left)
        	break;
      		case KEY_VOL_MINUS:        // Volume+ (Up)
        		nOption++;
        		if(nOption >= MAX_AUTOD_OPTIONS_1) nOption = 0;
        	break;
      		case KEY_VOL_PLUS:       // Volume- (Down)
        		nOption--;
        		if(nOption < 0) nOption = MAX_AUTOD_OPTIONS_1 - 1;
        	break;
      		case KEY_PAUSE:           // Ok
        		switch(nOption)
				{
          			case 0:
            			if (stat(CONNENDFILE, &st)==0)
						{
							if ((fp= fopen(CONNENDFILE, "r")) != NULL)
							{
									
								if (readLine(fp, lineBuffer, &lineCounter, NULL)>0)
								{
									
									strncpy(tmpStrBuff, lineBuffer, 21);
								}
								
								fclose(fp);		
						
					
								if ((ptr = strtok_rr(tmpStrBuff, ':', &tmpBuff))!=NULL)
								{
									
									if (strlen(ptr)>0)
									{
										tmph = atoi(ptr);
										TRACE(DEBUG_CRITICAL, "TMP : %d\n",tmph);
										
										
									}
								}
						
								if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
								{
									
									if (strlen(ptr)>0)
									{
													
										tmpm = atoi(ptr);
										
										
									}
								}
								
								if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
								{
									
									if (strlen(ptr)>0)
									{
											
										tmps = atoi(ptr);
										
										
									}
								}
								if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
								{
									
									if (strlen(ptr)>0)
									{
															
										tmpd = atoi(ptr);
										
										
									}
								}
								
								if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
								{
									
									if (strlen(ptr)>0)
									{
													
										tmpmt = atoi(ptr);
										
										
									}
								}
							
								if ((ptr = strtok_rr(NULL, ':', &tmpBuff))!=NULL)
								{
									TRACE(DEBUG_CRITICAL, "TMP : %s\n",ptr);
									
									if (strlen(ptr)>0)
									{
												
										tmpy = atoi(ptr);
										
										
										
									}
								}
								


							}
							
							sprintf(hourCon, "%d:%d:%d  %d/%d/%d", tmph, tmpm, tmps, tmpd, tmpmt, tmpy);
			
							showMessageExt(keypad, -1, MSG_MENU_AUTOD_1_1, hourCon, 6, buf, 41, 5, 6);
						}
						else
							showMessageExt(keypad, -1, MSG_MENU_AUTOD_1_1, MSG_ERROR, 6, buf, 41, 5, 6);
        				/*if (retVal == KEY_MENU)*/
						nOption =0;
            				break;	
          			case 1:
            			sprintf(hourCon, "%d:%d:%d  %d/%d/%d", connStart.hour, connStart.minute, connStart.second, connStart.day, connStart.month, connStart.year);
						retVal = showMessageExt(keypad, -1, MSG_MENU_AUTOD_1_2, hourCon, 6, buf, 41, 5, 6);
						nOption =0;
        				break;
          			case 2:
            			if (stat(DOWNLOADEDCMP3COUNT, &st)==0 || stat(DOWNLOADEDAMP3COUNT, &st)==0)
						{
							if ((fp= fopen(DOWNLOADEDCMP3COUNT, "r")) != NULL)
							{
								if (readLine(fp, lineBuffer, &lineCounter, NULL)>0)
								{
									
									readA = atoi(lineBuffer);
								}
							
							
								fclose(fp);
							
							}
							if ((fp= fopen(DOWNLOADEDAMP3COUNT, "r")) != NULL)
							{
								if (readLine(fp, lineBuffer, &lineCounter, NULL)>0)
								{
									
									readB = atoi(lineBuffer);
								}
								fclose(fp);
							
							}
							sprintf(hourCon, "PUB:%d  MP3:%d", readA, readB);
							showMessageExt(keypad, -1, MSG_MENU_AUTOD_1_3, hourCon, 6, buf, 41, 5, 6);
						}
						else
							showMessageExt(keypad, -1, MSG_MENU_AUTOD_1_3, MSG_ERROR, 6, buf,41, 5, 6);
							
						nOption =0;
						break;

					case 3:
						
						if (stat(DOWNLOADEDCMP3, &st)==0 || stat(DOWNLOADEDAMP3, &st)==0)
						{
							
						if ((fp= fopen(DOWNLOADEDCMP3, "r")) != NULL)
						{
							if (readLine(fp, lineBuffer, &lineCounter, NULL)>0)
								{
									
									
									readA = atoi(lineBuffer);
									
								}
							
							fclose(fp);
						
						}
						if ((fp= fopen(DOWNLOADEDAMP3, "r")) != NULL)
						{
							if (readLine(fp, lineBuffer, &lineCounter, NULL)>0)
								{
									
									
									readB = atoi(lineBuffer);
									
								}
							fclose(fp);
						
						}
						sprintf(hourCon, "PUB:%d  MP3:%d", readA, readB);
						showMessageExt(keypad, -1, MSG_MENU_AUTOD_1_4, hourCon, 6, buf, 41, 5, 6);
						TRACE(DEBUG_ERROR, " mas\n");
						}
						else
							showMessageExt(keypad, -1, MSG_MENU_AUTOD_1_4, MSG_ERROR, 6, buf, 41, 5, 6);
						nOption =0;
						break;
									  
          			default:
            			
            			break;
				}
        	/*break;*/
		
      		case KEY_MENU:  
      		case 0:   
        		bExit = -1;
        		break;
      		default: 
        		break;
		}
    	showMessage(-1, 0, MSG_MENU_INFO, aMenuDf[nOption], 5, 6);
  }
  return 0;
}

//tarea 40 5.99M
int menuSettings(int keypad, int(fnDateChanged)())
{
    int nOption = 0;
    int bExit = 0;
	int nIdiomas;
    char idiomas[10][21];
	char *aux;
    FILE *fp;
    char key;
    char *aMenuD[MAX_SETTINGS_OPTIONS] = {MSG_SETTING_1, MSG_SETTING_2};
    //char strTmp[STRLEN], strLimp[STRLEN];
    
    
    showMessage(-1, 0, MSG_MENU_INFO, aMenuD[nOption], 5, 6);
#ifdef NETGEM
    while(!bExit && (retVal = read(keypad, &key, 1)) > 0)
#else
#ifdef YUXING
        while(!bExit && (key = capturaTeclaYuxing()) )
#endif
#endif
        {
            TRACE(DEBUG_ERROR, "Otra mas\n");
            switch(key)
            {
                case KEY_CHANNEL_PLUS:    // Channel+ (Right)
                    break;
                case KEY_CHANNEL_MINUS:   // Channel- (Left)
                    break;
                case KEY_VOL_MINUS:        // Volume+ (Up)
                    nOption++;
                    if(nOption >= MAX_SETTINGS_OPTIONS) nOption = 0;
                    break;
                case KEY_VOL_PLUS:       // Volume- (Down)
                    nOption--;
                    if(nOption < 0) nOption = MAX_SETTINGS_OPTIONS - 1;
                    break;
                case KEY_PAUSE:           // Ok
                    switch(nOption)
				{
          			case 0:
                        //febrero 2013 cambio KEY_MENU por KEY_PAUSE
                        if (dateMenuConfig(keypad) == KEY_PAUSE) {
                            /*if(fnDateChanged)
                             {
                             bExit = -1;
                             }*/
                            
                            fnDateChanged();
                            //bExit = -1;
                            nOption = 0;
                            break;	
                            
                        }
						break;
          			case 1:
						//Leemos los ficheros de idioma que hay en la caja
						nIdiomas = dameIdiomas(idiomas);
						if(nIdiomas > 0){ //que por lo menos haya uno que mostrar
							aux = selecciona(keypad, MSG_MULTI_0, MSG_MULTI_1, idiomas, nIdiomas, 5, 6);
							if(aux != NULL){
								fp = fopen(LANG_CONF, "w+");
								if(fp != NULL){
									fprintf(fp, "IDIOMA=%s", aux);
									fflush(fp);
									fclose(fp);
									if(leeConfIdioma() != 0){
                                        writeLog("ERR-310", 1, 0);  // tarea 26
                                        showMessage(keypad, -1, MSG_MULTI_2_1, MSG_MULTI_2_0,  5, 6);
                                    }
								}
							}
							else {
								remove(LANG_CONF);
								leeConfIdioma();
								
							}
						}
						else
						{
							showMessage(keypad, -1, MSG_NO_EXISTE, MSG_MULTI_2_0,  5, 6);
						}
						
						nOption =1;
						break;
          			default:
            			break;
				}
                    //break;
                    
                    
                    
                case KEY_MENU:  // Menu
                case 0:
                    bExit = -1;
                    break;
                default:  // ¿uh?
                    break;
                    
            }
            showMessage(-1, 0, MSG_MENU_INFO, aMenuD[nOption], 5, 6);
        }
    return 0;
}



