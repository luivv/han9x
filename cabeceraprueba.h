#ifndef __CABECERAPRUEBA_H__
#define __CABECERAPRUEBA_H__

#include <pthread.h>

/** HILOS DE CONTROL DE REPRODUCCIÓN (MOVIDOS DESDE HiloIP.c) **/
pthread_mutex_t playLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t changeAudioLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t changeChannelLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t endChangeChannelLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t pauseAudioLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t activeChannelLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t pubLockedLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t endFadOutLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t stopMusicLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t endStopMusicLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t displayAccessLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t standByLock = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t killFadeOutLock = PTHREAD_MUTEX_INITIALIZER;
/** FIN HILOS DE CONTROL DE REPRODUCCIÓN **/

/** VARIABLES GLOBALES DE CONDICIÓN (MOVIDAS DESDE HiloIP.c) **/
volatile int changeAudio = 0;
volatile int stopPlaying = 0;
volatile int endFaddingOut = 0;
volatile int changeChannelFlag = 0;
volatile int endChangeChannel = 1;
volatile int pauseAudioFlag = 0;
volatile int faddingOut = 0;
volatile int isPubLocked = 0;
static int checkHz = 0;
static int fileLength;

volatile int stopMusic = 0;
volatile int endStopMusic = 0;
volatile int standByState = 0;
volatile int killFadeOut = 0;
volatile int connectionProcess = 0;

int activeChannel = 0;

int musicHasLock = 0;

/** FIN VARIABLES GLOBALES DE CONDICIÓN **/

#endif