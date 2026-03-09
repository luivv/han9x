#include <sys/time.h>
#include <signal.h>
#include <stdio.h>
#include "pppTimer.h"
#include "ppp.h"
#include "libLCD/liblcd.h"


void callbackPPPTimer(sigval_t arg){
  TRACE(DEBUG_ERROR, "PPP_TIMER: Desconectando....\n");
  desconectaPPP();
}


int creaPPPTimer(void)
{
  struct timeval it_interval;
  struct timeval it_value;
  struct itimerval setting;

  it_interval.tv_sec = 0;
  it_interval.tv_usec = 0;

  it_value.tv_sec = MAX_TIME_CONEXION_RTB;
  it_value.tv_usec = 0;

  setting.it_interval = it_interval;
  setting.it_value = it_value;
  
  if(setitimer(ITIMER_REAL, &setting, NULL) != 0){
    TRACE(DEBUG_ERROR, "createPPPTimer: Error create\n");
    return -1;
  }
  signal(SIGALRM, callbackPPPTimer);

  TRACE(DEBUG_ERROR, "Timer monitorizacion PPP creado\n");
  return 0;
}

int destruyePPPTimer(void)
{
  struct timeval it_interval;
  struct timeval it_value;
  struct itimerval setting;

  it_interval.tv_sec = 0;
  it_interval.tv_usec = 0;

  it_value.tv_sec = 0;
  it_value.tv_usec = 0;

  setting.it_interval = it_interval;
  setting.it_value = it_value;

  if(setitimer(ITIMER_REAL, &setting, &setting) != 0){
    TRACE(DEBUG_ERROR, "createPPPTimer: Error create\n");
    return -1;
  }
  signal(SIGALRM, SIG_IGN);
  TRACE(DEBUG_ERROR, "Timer eliminado\n");
  return 0;
}

