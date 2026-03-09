#ifndef _TIMER_H_
#define _TIMER_H_

/* Tiempo (seg) maximo de conexion RTB, pasado ese tiempo desde que 
   se invoca creaPPPTimer, se ejecuta un desconectaPPP */

#define MAX_TIME_CONEXION_RTB 3540

int creaPPPTimer(void);
int destruyePPPTimer(void);

#endif

