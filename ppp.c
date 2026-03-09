#include "ppp.h"
#include "libLCD/liblcdmsg.h"
#include "libLCD/liblcd.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <stdlib.h>
#include <sys/socket.h>
#ifdef NETGEM //Cabecera propietaria de NETGEM
#include <libng/nresolv.h>
#endif
#include <pthread.h>
#include "pppTimer.h"

int checkConnLog(void);

#ifdef YUXING

int capturaTeclaYuxing();

#endif

/*
  Editamos los archivos de configuracion necesarios para el demonio pppd
*/

void configuraEnlacePPP(char *usuario, char *password, char *dns1, char *dns2, char *modo, char *modoDNS)
{
  FILE *fp;

  fp = fopen(PPP_CONFIG, "w");
  if(fp != NULL){
    fprintf(fp, "hide-password\n");
    fprintf(fp, "noauth\n");

#ifdef YUXING
    fprintf(fp, "connect \"/root/BIN/chat -V\"\n");
    fprintf(fp, "/dev/ttyAMA1\n");
#endif

    fprintf(fp, "115200\n");
    fprintf(fp, "defaultroute\n");
    fprintf(fp, "noipdefault\n");
    fprintf(fp, "user %s\n", usuario);
    if(strcmp(modoDNS, MSG_DNS_0) == 0)
      fprintf(fp, "usepeerdns\n");
    fflush(fp);
    fsync(fileno(fp));
    fclose(fp);
  }

  if(strcmp(modo, "CHAP") == 0){
    fp = fopen(PPP_CHAP, "w");
    if(fp != NULL){
      fprintf(fp, "\"%s\" * \"%s\"\n", usuario, password);
      fflush(fp);
      fsync(fileno(fp));
      fclose(fp);
    }
    fp = fopen(PPP_PAP, "w"); //borramos el contenido del otro archivo
    if(fp != NULL) {
      fsync(fileno(fp));
      fclose(fp);
    }
  }
  else{
    fp = fopen(PPP_PAP, "w");
    if(fp != NULL){
      fprintf(fp, "\"%s\" * \"%s\"\n", usuario, password);
      fflush(fp);
      fsync(fileno(fp));
      fclose(fp);
    }
    fp = fopen(PPP_CHAP, "w"); //borramos el contenido del otro archivo
    if(fp != NULL) {
      fsync(fileno(fp));
      fclose(fp);
    }
  }

  if(strcmp(modoDNS, MSG_DNS_1) == 0){
    fp = fopen(PPP_RESOLV, "w");
    if(fp != NULL){
      fprintf(fp, "nameserver %s\nnameserver %s\n", dns1, dns2);
      fclose(fp);
    }
  }
}

//5.99A Enlace ppp 3G
void configuraEnlacePPP3G(char *usuario, char *password,  char *telefono,  char *dialComand, char *opcionBaud)
{
  FILE *fp;

   
  fp = fopen(MOBILE_CONFIG, "w+");
  if(fp != NULL){
    fprintf(fp, "USUARIO_3G=%s\n", usuario);
    fprintf(fp, "CLAVE_3G=%s\n", password);
    fprintf(fp, "TELEFONO=%s\n", telefono);
    fprintf(fp, "LCOMAND=%s\n", dialComand);
    
    fflush(fp);
    fsync(fileno(fp));
    fclose(fp);
  }
  else{
    TRACE(DEBUG_CRITICAL, "MobileConfig: No se pudo abrir "MOBILE_CONFIG);
   
  }
  
// TELEFONICA_3G
	
	  fp = fopen(TELEFONICA_3G, "w+");
	  if(fp != NULL){
		fprintf(fp, "/dev/ttyUSB3\n");
		/*fprintf(fp, "460800\n");*/
		fprintf(fp, "%s\n", opcionBaud);
		fprintf(fp, "noauth\n");
		fprintf(fp, "noipdefault\n");
		fprintf(fp, "defaultroute\n");
		//if(strcmp(modoDNS, MSG_DNS_0) == 0)
			fprintf(fp, "usepeerdns\n");
		fprintf(fp, "hide-password\n");
		fflush(fp);
		fsync(fileno(fp));
		fclose(fp);
	  }
	

}

/*
  Esta funcion me conecta a internet usando ppp, devuelve:
  PPP_CONNECTED - En caso de que todo vaya bien
  PPP_NODIALTONE - En caso de que no haya tono de marcado
  PPP_BADACCOUNT - En caso de error con el username/password
  PPP_UNDEFINED - Error no definido
*/

int conectaPPP(int nLine, int nLine1)
{
  int timeouts = 65, error = -66;

  FILE *fp, *aux;
  char linea[512];
  extern pthread_mutex_t forceConnectionLock;
  extern int forceConnectionFlag;
  int pidHijo;

  TRACE(DEBUG_CRITICAL, "Entrando en la funcion conectaPPP\n");
  //vaciamos el fichero de log
  fp = fopen(PPP_LOG, "w");

#ifdef YUXING
  if(!fp) return PPP_UNDEFINED;
  else {
    fsync(fileno(fp));
    fclose(fp);
  }

#endif

  desconectaPPP(); //si ya hay un demonio corriendo lo matamos
  if(checkConnLog()) showMessage(-1, 0, MSG_RTB_7, MSG_WAIT, nLine, nLine1);
  /*pidHijo = fork();
  switch(pidHijo){*/
//  	case 0: //somos el proceso hijo
//
//
//#ifdef YUXING
//		execl("/root/BIN/pppd", "/root/BIN/pppd", "file", PPP_CONFIG, "logfile", PPP_LOG, NULL);
//#endif


 //   		exit(0);
 //   	break;
	//case -1:
	//	
	//	printf("Error PID DEL HIJO ES %d\n", pidHijo + 1);
	//	//return PPP_UNDEFINED;
	//	system("reboot");
	//	break;
 // 	default: //somos el proceso padre
   char buf[]="/root/BIN/pppd file /root/CNF/Telefonica logfile /root/pppd.log";
   if(yos_systemcall_runSystemCMD(buf,NULL)==0)
   {
    		//signal(SIGCHLD, SIG_IGN); //no queremos saber nada del hijo
    		while(timeouts > 0 && error == -66){
      			//comprobamos si ya estamos conectados
		  if(estaPPPConectado()){
		    creaPPPTimer();


		    pthread_mutex_lock(&forceConnectionLock);
		    if(checkConnLog() && forceConnectionFlag == 0){
		      showMessage(-1, 0, MSG_RTB_8, MSG_LIST_INFO_7, nLine, nLine1);//5.99M

#ifdef YUXING
		      capturaTeclaYuxing();
#endif

		      showMessage(-1, 0, " ", " ", nLine, nLine1);
		    }
		    pthread_mutex_unlock(&forceConnectionLock);

		    return PPP_CONNECTED;
		  }
		  //comprobamos si ha habido algun error
      			aux = fopen(PPP_LOG, "r");
      			if(aux){
        			while(fgets(linea, 512, aux) != NULL){
          				if(strstr(linea, "NO DIALTONE")) error = PPP_NODIALTONE;
          				if(strstr(linea, "CHAP authentication failed")) error = PPP_BADACCOUNT;
          				if(strstr(linea, "PAP authentication failed")) error = PPP_BADACCOUNT;
          				if(strstr(linea, "BUSY")) error = PPP_UNDEFINED;
          				if(strstr(linea, "NO ANSWER")) error = PPP_UNDEFINED;

          				if(strstr(linea, "DELAYED")) error = PPP_UNDEFINED;
          				if(strstr(linea, "BLACKLISTED")) error = PPP_UNDEFINED;
          				if(strstr(linea, "BLACKLISTED_FULL")) error = PPP_UNDEFINED;
        			}
        			fclose(aux);
      			}
      			timeouts--;
      			TRACE(DEBUG_CRITICAL, "Quedan %d timeouts de conexion ppp\n", timeouts);
      			sleep(1);
    		}
    		if(timeouts == 0) error = PPP_UNDEFINED;
    		desconectaPPP();
		///*printf("PID DEL HIJO %d\n", pidHijo + 1);
		//if(pidHijo + 1 > 0)
		//{
		//printf("PID DEL HIJO DES %d\n", pidHijo + 1);
		//desconectaPPPArg(pidHijo + 1);

		//}*/
		
    		switch(error){
    			case PPP_NODIALTONE:
      				if(checkConnLog()) {
      					showMessage(-1, 0, MSG_RTB_ERR0, MSG_LIST_INFO_7, nLine, nLine1);//5.99M

#ifdef YUXING
					capturaTeclaYuxing();
#endif

      				}
      			break;
    			case PPP_BADACCOUNT:
      				if(checkConnLog()) {
      					showMessage(-1, 0, MSG_RTB_ERR1, MSG_LIST_INFO_7, nLine, nLine1);//5.99M

#ifdef YUXING
					capturaTeclaYuxing();
#endif

      				}
      			break;
			default:
      				if(checkConnLog()) {
      					showMessage(-1, 0, MSG_RTB_ERR2, MSG_LIST_INFO_7, nLine, nLine1);//5.99M

#ifdef YUXING
					capturaTeclaYuxing();
#endif
      				}
      			break;
    		}

    		return error;
    	//break;
 // }//switch
   }
  return PPP_UNDEFINED;
}

/*
  Mata el demonio pppd y termina la conexion con la maquina remota
*/

void desconectaPPP(void)
{
  FILE *aux;
  int pid;
  
  //cogemos el pid del demonio
  aux = fopen(PPP_PID, "r");
  if(aux){
    fscanf(aux, "%d", &pid);
    TRACE(DEBUG_CRITICAL, "Matando el proceso %d\n", pid);
    kill(pid, SIGHUP);
    sleep(3);
    fclose(aux);
  }
  //matanza sucia con su correspondiente limpieza para que parezca un accidente
  aux = fopen(PPP_PID, "r");
  if(aux){
    TRACE(DEBUG_CRITICAL, "Matando a saco el proceso %d\n", pid);
    kill(pid, SIGKILL);
    fclose(aux);
    unlink(PPP_SIGNAL_CONNECTED);
    unlink(PPP_PID);
  }
  destruyePPPTimer();
}

void desconectaPPPArg(int pid){

  //cogemos el pid del demonio
  TRACE(DEBUG_CRITICAL, "Matando el proceso %d\n", pid);
  kill(pid, SIGHUP);
  sleep(3);
  //matanza sucia con su correspondiente limpieza para que parezca un accidente
  TRACE(DEBUG_CRITICAL, "Matando a saco el proceso %d\n", pid);
  kill(pid, SIGKILL);
  destruyePPPTimer();
}


/*
  Me devuelve si estamos conectados con una maquina remota
*/

int estaPPPConectado(void)
{
  //FILE *aux;
  struct ifconf iconf;
  struct ifreq *interfaces;
  char buf[sizeof(struct ifreq)*20];
  int fd, i = 0;

  //aux = fopen(PPP_SIGNAL_CONNECTED, "r");
  //if(aux){
  //  fclose(aux);
  iconf.ifc_len = sizeof(struct ifreq)*20;
  iconf.ifc_buf = buf;
  if((fd = socket(AF_INET, SOCK_DGRAM, 0)) == -1){
    TRACE(DEBUG_CRITICAL, "estaPPPConectado():Error al abrir el socket\n");
    return 1; //ante la duda...
  }
  if(ioctl(fd, SIOCGIFCONF, &iconf) < 0){
    TRACE(DEBUG_CRITICAL, "estaPPPConectado():Error al hacer el ioctl\n");
    close(fd);
    return 1;
  }
  if(iconf.ifc_len == sizeof(struct ifreq)*20){
    TRACE(DEBUG_CRITICAL, "estaPPPConectado():Buffer insuficiente\n");
    return 1;
  }
  interfaces = iconf.ifc_req;
  for(i = 0; i < iconf.ifc_len/sizeof(struct ifreq); i++){
    if(strcmp(interfaces->ifr_name, "ppp0") == 0){
      TRACE(DEBUG_CRITICAL, "estaPPPConectado():Estamos conectados con el modem\n");
      close(fd);
      return 1;
    }
    interfaces++;
  }
  close(fd);
  return 0;
}






