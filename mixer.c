/********************************************************************
 ********************************************************************
 * @file mixer.c
 * @brief Funciones mixer (control de volumen, fade in & out, etc)
 * @author dvmc
 * @date 31-VIII-07
 * @details Funciones extraídas de HiloIP.c para la versión 4.0 del
 *	    proyecto HILO
 *          
 ********************************************************************
 ********************************************************************/
#include "mixer.h"

#include "AudioCom.h"
#include "HiloIP.h"
#include "MADcom.h"
#include "MADmus.h"
#include "MADpub.h"
#include "id3parser.h"
#include "encriptacion.h"
#include "tratamientos.h"
#include "parserConfig.h"
#include "publicidad.h"
#include "ppp.h"
#include "Lista-Estatica.h"
#include "udp.h"

#ifdef YUXING
#include <audio.h>
#endif

/** VARIABLES GLOBALES **/

///Movidas desde HiloIP.h
int mixerFD;///< descriptor de fichero que apunta al control de volumen
int currentVolume, lastVolume;///< para manejar el cambio de volumen

pthread_mutex_t volumeLock = PTHREAD_MUTEX_INITIALIZER;

/** Declaracion de variables globales de otros modulos **/
/** VARIABLES GLOBALES DE MADcom.c **/
extern volatile int killFadeOut;
extern volatile int endFaddingOut;

extern pthread_mutex_t killFadeOutLock;
extern pthread_mutex_t endFadOutLock;

/** Fin declaracion de variables globales de otros modulos **/

/** @brief Abre el mezlador indicado el fd de /dev/mixer indicandole una configuración
    @returns  1 si ha habido error
              0 si no ha existido error
    @details Movida desde HiloIP.c

    @see 
*/
int openMixer()
{	 
   	int error = 0, devmask = 0, recmask = 0, recsrc = 0;
	
	if ((mixerFD = open(MIXER, O_RDWR)) < 0) error = 1;
	else
	{
	 	if (ioctl(mixerFD, SOUND_MIXER_READ_DEVMASK, &devmask) == -1) error = 1;
	 	else
	 	{
	  		if (ioctl(mixerFD, SOUND_MIXER_READ_RECMASK, &recmask) == -1) error = 1;
	  		else
	  		{ 
	   			if (ioctl(mixerFD, SOUND_MIXER_READ_RECSRC, &recsrc) == -1) error = 1;
	  		}
	 	}
	}

	return error;
}


/** @brief Cierra el mezlador indicado el fd de /dev/mixer
    @returns 
    @details Movida desde HiloIP.c

    @see 
*/
void closeMixer()
{
	if (mixerFD >=0) 
	 close(mixerFD);
}





/** @brief  Indica al reproductor cual es el valor del volumen que debe introducir
    @returns valor devuelto por ioctl
    @details Movida desde HiloIP.c

    @see 
*/
int setVolume(int vol, int save)
{
	FILE *fp;
	int arg;
	currentVolume = vol;
	
	if (currentVolume > 100) currentVolume = 100;
	if (currentVolume < 0) currentVolume = 0;
	
	if (save)
	{
		if ((fp = fopen(VOLFILE, "w")) != NULL)
	 	{
	  		fprintf(fp, "%d", currentVolume);
	  		fflush(fp);
	  		fsync(fileno(fp));
	  		fclose(fp);
	 	}
	}
	

	
	/*return audio_setDACvolume(&arg);*/
	//return YX_API_AUDIO_SetVolume(currentVolume);
	return ys_audio_set_volume(currentVolume);


}



/** @brief  Si existe /tmp/mnt/hda2/CNF/volumeLevel se obtiene el valor del último volumen de ahí, si no, el de referencia (50)
    @returns valor devuelto por setVolume
    @details Movida desde HiloIP.c

    @see 
*/
void setRefVol()
{
	FILE *fp;
	struct stat st;
	int lastVol;
	
	if (stat(VOLFILE, &st)==0)
	{
		if ((fp = fopen(VOLFILE, "r"))!=NULL)
	 	{
	  		fscanf(fp, "%d", &lastVol);
	  		fclose(fp); 
	  		setVolume(lastVol, 1);
			currentVolume = lastVol;
	 	}
	}
	else setVolume(REFVOL, 1);
}



/** @brief  Obtiene el volumen del reproductor 
    @returns entero con el valor del volumen actual
    @details 

    @see 
*/
int getVolume()
{/*
	int vol = -1;	
	ioctl(mixerFD, MIXER_READ(0), &vol);	
	return vol;*/
	//return YX_API_AUDIO_GetVolume ();
	return ys_audio_get_volume();
	
}



/** @brief  ntroduce el nuevo volumen al aparato controlando que no sobrepase valores máximo y mínimo
    @returns 
    @details 

    @see 
*/
void changeVolume(int offset)
{	
	int newVol;	

	if (pthread_mutex_trylock(&volumeLock) == 0)
	{
	 newVol = currentVolume;
	 newVol+=offset;
	 if (newVol < MINVOL)
	  newVol-=offset;
	 else if (newVol > MAXVOL)
	  newVol-=offset;
	 setVolume(newVol, 1);
	 pthread_mutex_unlock(&volumeLock);
	}
	else TRACE(DEBUG_CRITICAL, "No se pudo bloquear volumeLock\n");
}



/** @brief  Incrementa el volumen del reproductor paulatina y suavemente
    @returns 
    @details 

    @see 
*/
void fadeIn()
{	
	int i, sleepTime, refVol, vol;
	
	refVol = currentVolume;

	if (refVol == 0) sleepTime = 0;
	else sleepTime = (int) ((FADETIME*1000000)/refVol);
	
	pthread_mutex_lock(&volumeLock);
	TRACE(DEBUG_CRITICAL, "Salgo en fadeIn\n");
	refVol = currentVolume;
	TRACE(DEBUG_CRITICAL, "VolumenFadein %d\n", refVol);
	
	vol = 0;
			while (vol < refVol) {
				//TRACE(DEBUG_CRITICAL, "while fadeIn\n");
				usleep(1000);
				//usleep(sleepTime);6.00B
				setVolume(++vol, 0);
				TRACE(DEBUG_CRITICAL, "VolumenFadein2 %d\n", vol);
			}
	pthread_mutex_unlock(&volumeLock);
	
	TRACE(DEBUG_CRITICAL, "Salgo en fadeIn\n");
}


/** @brief  decrementa el volumen del reproductor paulatina y suavemente
    @returns 
    @details 

    @see 
*/
void fadeOut()
{
	int i, sleepTime, refVol;

	pthread_mutex_lock(&volumeLock);
	refVol = currentVolume;
	refVol = getVolume();
	TRACE(DEBUG_CRITICAL, "Volumen %d\n", refVol);

	if (refVol == 0) sleepTime = 0;
	else sleepTime = (int) ((FADETIME*1000000)/refVol);

	//sleep(1);6.00b
	for (i=refVol; i>=0; i--)
	{
		setVolume(i, 0);
		//usleep(sleepTime);6.00b
		usleep(1000);
		pthread_mutex_lock(&killFadeOutLock);
		TRACE(DEBUG_CRITICAL, "VolumenFadeout %d\n", i);
		if (killFadeOut)
		{
			TRACE(DEBUG_CRITICAL, "VolumenFadeout2 %d\n", i);
			killFadeOut = 0;
			pthread_mutex_unlock(&killFadeOutLock);
			setVolume(refVol, 1);
			pthread_mutex_unlock(&volumeLock);
			pthread_exit(0);
		}
		pthread_mutex_unlock(&killFadeOutLock);
	}
	//sleep(2);

	pthread_mutex_unlock(&volumeLock);
	
	pthread_mutex_lock(&endFadOutLock);
	endFaddingOut = 1;
	pthread_mutex_unlock(&endFadOutLock);
	
	pthread_exit(0);
}
int GetVolumeIni()
{
	FILE *fp;
	struct stat st;
	int lastVol;
	
	if (stat(VOLFILE, &st)==0)
	{
		if ((fp = fopen(VOLFILE, "r"))!=NULL)
	 	{
	  		fscanf(fp, "%d", &lastVol);
	  		fclose(fp); 
	  		
	 	}
		return lastVol;
	}
	else
	 return REFVOL;
}