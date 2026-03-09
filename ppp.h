#ifndef _PPP_H_
#define _PPP_H_

/*
  ESTE MODULO ES EL ENCARGADO DE CONFIGURAR TODO LO RELACIONADO CON EL DEMONIO PPPD
  ASI COMO CONTROLAR LAS CONEXIONES / DESCONEXIONES PPP
*/

/*
  Includes
*/

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <signal.h>

/*
  Constantes
*/

#ifdef NETGEM

#define PPP_CONFIG    "/tmp/mnt/hda2/CNF/Telefonica"
#define PPP_PAP       "/tmp/mnt/hda2/CNF/pap-secrets"
#define PPP_CHAP      "/tmp/mnt/hda2/CNF/chap-secrets"
#define PPP_RESOLV    "/tmp/mnt/hda2/CNF/PPPResolv.conf"
#define PPP_LOG       "/tmp/mnt/hda2/pppd.log"
//fichero que se crea automaticamente cuando la caja esta conectada via modem
#define PPP_SIGNAL_CONNECTED "/tmp/ppp0.connected"
//fichero que se crea cuando la caja se registra usando RTB
#define PPP_BOX       "/tmp/mnt/hda2/CNF/pppBOX"

#else
#ifdef YUXING

#define PPP_CONFIG    "/root/CNF/Telefonica"
#define PPP_PAP       "/root/CNF/pap-secrets"
#define PPP_CHAP      "/root/CNF/chap-secrets"
#define PPP_RESOLV    "/root/CNF/PPPResolv.conf"
#define PPP_LOG       "/root/pppd.log"
#define PPP_LOG3G     "/root/3g.log"
//fichero que se crea automaticamente cuando la caja esta conectada via modem
#define PPP_SIGNAL_CONNECTED "/tmp/ppp0.connected"
//fichero que se crea cuando la caja se registra usando RTB
#define PPP_BOX       "/root/CNF/pppBOX"

#endif
#endif

#define PPP_PID       "/var/run/ppp0.pid"
#define PPP_CONNECTED   0
#define PPP_NODIALTONE  -1
#define PPP_BADACCOUNT  -2
#define PPP_UNDEFINED   -3


/*
  Editamos los archivos de configuracion necesarios para el demonio pppd
*/

void configuraEnlacePPP(char *usuario, char *password, char *dns1, char *dns2, char *modo, char *modoDNS);

/*
  Editamos los archivos de configuracion necesarios para configuracion 3G
*/
void configuraEnlacePPP3G(char *usuario, char *password,  char *telefono,  char *dialComand, char *opcionBaud);
/*
  Esta funcion me conecta a internet usando ppp, devuelve:
  PPP_CONNECTED - En caso de que todo vaya bien
  PPP_NODIALTONE - En caso de que no haya tono de marcado
  PPP_BADACCOUNT - En caso de error con el username/password
  PPP_UNDEFINED - Error no definido
*/

int conectaPPP(int nLine, int nLine1);
int conectaPPP3G(int nLine, int nLine1);

/*
  Mata el demonio pppd y termina la conexion con la maquina remota
*/

void desconectaPPP(void);
void desconectaPPPArg(int);

/*
  Me devuelve si estamos conectados con una maquina remota
*/

int estaPPPConectado(void);


#endif
