/********************************************************************
 ********************************************************************
 * @file MADcom.c
 * @brief Funciones MAD comunes
 * @author dvmc
 * @date 30-VIII-07
 * @details Funciones extraídas de HiloIP.c para la versión 4.0 del
 *	    proyecto HILO
 *          
 ********************************************************************
 ********************************************************************/
#include "MADcom.h"

#include "id3parser.h"
#include "HiloIP.h"
#include "mixer.h"
#include "AudioCom.h"
#include "logs.h"

# include "player.h"




extern int genPlayListBlock;
extern inMemory *tail;

#ifdef YUXING

#include <mad.h>
#include <audio.h>

//Funcion para enviar comandos a la tarjeta de sonido (PLAY, INIT, CONFIG)
audio_ctlfunc_t *command;

//Necesario para que no pete
struct audio_stats stats;

#endif

/** INICIAILIZACIÓN DE VARIABLES**/

int lengthSeconds;

/** HILOS **/
//pthread_t fadeOutThread = NULL;///< ejecuta el proceso de Fade Out para transiciones (entre audio y publicidad, por ejemplo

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

/** Declaracion de variables globales de otros modulos **/
/** VARIABLES GLOBALES DE HiloIP.c **/
extern pthread_t fadeOutThread;
extern char audioLength[];
extern char line1[], line2[], line3[], line4[], line5[], line6[], line7[], line8[];
extern char channelList[MAXCHN][CHNLEN+1];
extern char channelListNames[MAXCHN][CHNNAMELEN+3];//By MB Marzo2009 esta en HiloIP.c


/** VARIABLES GLOBALES DE listaReproduccion.c **/
extern int channelNames;//By MB para el control de nombres de canal Marzo2009
extern int currentVolume, updateSDK;


/** VARIABLES GLOBALES DE CONDICIÓN (MOVIDAS DESDE HiloIP.c) **/
volatile int changeAudio = 0;
volatile int stopPlaying = 0;
volatile int endFaddingOut = 0;
volatile int changeChannelFlag = 0;
volatile int endChangeChannel = 1;
volatile int pauseAudioFlag = 0;
volatile int faddingOut = 0;
volatile int isPubLocked = 0;
int checkHz = 0;
int fileLength;

volatile int stopMusic = 0;
volatile int endStopMusic = 0;
volatile int standByState = 0;
volatile int killFadeOut = 0;
volatile int connectionProcess = 0;

volatile int activeChannel = 0;

int musicHasLock = 0;
int chgn=0;
int canalchangeFlag = 0;
//int reprosec = 0;
//int repromin = 0;
char timeCont;



enum mad_flow error(void *data, struct mad_stream *stream, struct mad_frame *frame)
{
	struct buffer *buffer = data;

	fprintf(stderr, "\n\n\n\n\nDECODING ERROR 0x%04x (%s) AT BYTE OFFSET %u\n\n\n\n\n",
		stream->error, mad_stream_errorstr(stream),
		stream->this_frame - buffer->start);
	
	return MAD_FLOW_CONTINUE;
}


/*
By jcc:

Returns mp3 duration in seconds

*/


/*
By jcc:

Returns mp3 duration in seconds

*/

int getDuration(unsigned char const *mp3Frames, long size){
  struct mad_header header;
  struct mad_stream stream;
  mad_timer_t timer = mad_timer_zero;

  mad_stream_init(&stream);
  mad_header_init(&header);

  mad_stream_buffer(&stream, mp3Frames, size);

  while(mad_header_decode(&header, &stream) == 0){
    mad_timer_add(&timer, header.duration);
  }
  
  if(timer.seconds == 0){
    mad_stream_sync(&stream);
    while(mad_header_decode(&header, &stream) == 0){
      mad_timer_add(&timer, header.duration);
    }
  }

  mad_stream_finish(&stream);

  return timer.seconds;
}






#ifdef YUXING

int clear_dsp_yuxing()
{
  union audio_control control;

  audio_control_init(&control, AUDIO_COMMAND_STOP); 
  control.stop.flush = 1;
  
  return command(&control);
}

enum mad_flow output(void *data, struct mad_header const *header,
			    struct mad_pcm *pcm)
{
  mad_fixed_t const *ch1, *ch2;
  unsigned int nchannels;
  union audio_control control;
  static int i = 0;
  //int filefdxx;
  //struct player *player = (struct player *)data;

  if (!faddingOut)
    {
      pthread_mutex_lock(&playLock);
      musicHasLock = 1;
    }
//#ifdef HYBROAD  
////  filefdxx = (int)player->input.fd;
//printf(" ------- fd = %d\n", filefdxx);
////  ys_audio_setfd(filefdxx);
//#endif
  ch1 = pcm->samples[0];
  ch2 = pcm->samples[1];

  switch (nchannels = pcm->channels) {
  case 1:
    ch2 = 0;
    break;
  case 2:
    break;
  default:
    ch2 = 0;
    nchannels = 1;
    break;
  }
  
  if(i == 0){
  
    audio_control_init(&control, AUDIO_COMMAND_CONFIG);

    control.config.channels  = nchannels;
    control.config.speed     = pcm->samplerate;
    control.config.precision = 0;
    
    
    if( command(&control) == -1){
      TRACE(DEBUG_ERROR, "Error %s\n", audio_error);
	  //MB Noviembre 2010 problema de decoder
	  TRACE(DEBUG_CRITICAL, "Error en MadCOM 1\n");
	  writeLogConexion("Error en MadCOM 1", 1);
	  sync();
	  fflush(NULL);
	  exit(-1); //system("reboot");
      return -1;
    }

    i++;
  }

  if((chgn) || (canalchangeFlag))
	{
	if(chgn)
    {
		pthread_mutex_lock(&pauseAudioLock);
        //printf("------> re play\n");
    	chgn = 0;
		TRACE(DEBUG_CRITICAL, "Error en MadCOMMMMMMM1\n");
		usleep(10000);
		pthread_mutex_unlock(&pauseAudioLock);
    }
   
     audio_control_init(&control, AUDIO_COMMAND_CONFIG);
 
     control.config.channels = nchannels;
     control.config.speed = pcm->samplerate;
     control.config.precision = 0;
     
     
     if( command(&control) == -1){
       TRACE(DEBUG_ERROR, "Error %s\n", audio_error);
       //MB Noviembre 2010 problema de decoder
       TRACE(DEBUG_CRITICAL, "Error en MadCOM 1\n");
       writeLogConexion("Error en MadCOM 1", 1);
       sync();
       fflush(NULL);
       exit(-1); //system("reboot");
       return -1;
     }
 
    /*if(chgn)
    {
    	chgn = 0;
    }*/
    if(canalchangeFlag)
    {
    	canalchangeFlag = 0;
    }
   } 


  audio_control_init(&control, AUDIO_COMMAND_PLAY);
  
  control.play.nsamples = pcm->length;
  control.play.samples[0] = ch1;
  control.play.samples[1] = ch2;
  control.play.mode = AUDIO_MODE_DITHER;

  control.play.stats = &stats;
 
  if( command(&control) == -1){
    TRACE(DEBUG_ERROR, "Error %s\n", audio_error);
	//MB Noviembre 2010 problema de decoder
	TRACE(DEBUG_CRITICAL, "Error en MadCOM 2\n");
	writeLogConexion("Error en MadCOM 2", 1);
	sync();
	fflush(NULL);
	system("reboot");
    return -1;
  }

	if (!faddingOut)
	{
		if (musicHasLock)
		{
			musicHasLock = 0;
			pthread_mutex_unlock(&playLock);
		}
	}

	/**Parte de control en la que se controlan todos los semáforos y mutex necesarios antes de iniciar
	el proceso de reproducción de la pista de audio que se ha enviado al dsp, y se comprueba que no se haya
	pulsado alguna tecla que detenga la reproducción. **/
	pthread_mutex_lock(&stopMusicLock);
	if (stopMusic==1)
	{
		
		if (fadeOutThread!=0)
		{
			pthread_mutex_lock(&killFadeOutLock);
			killFadeOut = 1;
			pthread_mutex_unlock(&killFadeOutLock);
			/*Creado el dia 15/03/05 por cec evita la creacion del thread fadeOut cada vez que se necesita*/
			/*pthread_mutex_lock(&fadeOutworkingLock);
			while(fadeOutworking) {
				pthread_mutex_unlock(&fadeOutworkingLock);
				sleep(1);
				pthread_mutex_lock(&fadeOutworkingLock);
			}
			pthread_mutex_unlock(&fadeOutworkingLock);*/
			pthread_join(fadeOutThread, NULL);
			fadeOutThread = 0;

			if (musicHasLock)
			{
				musicHasLock = 0;
				pthread_mutex_unlock(&playLock);
			}
			faddingOut = 0;

			pthread_mutex_lock(&endFadOutLock);
			endFaddingOut = 0;
			pthread_mutex_unlock(&endFadOutLock);
		}
		pthread_mutex_unlock(&stopMusicLock);
		stopPlaying = 0;
		//clear_dsp_buf(); TODO
		/*6.00if(clear_dsp_yuxing() == -1){
                  TRACE(DEBUG_ERROR, "Error clearing DSP %s\n", audio_error);
		}*/

		pthread_mutex_lock(&changeAudioLock);
		changeAudio = 0;
		pthread_mutex_unlock(&changeAudioLock);

		pthread_mutex_lock(&changeChannelLock);	
		changeChannelFlag = 0;
		pthread_mutex_unlock(&changeChannelLock);

		TRACE(DEBUG_CRITICAL,"StopMusic Detected! Exiting...\n");
		fflush(stdin);
		pthread_mutex_lock(&endStopMusicLock);
		endStopMusic = 1;
		pthread_mutex_unlock(&endStopMusicLock);
		return MAD_FLOW_STOP;	
	}
	pthread_mutex_unlock(&stopMusicLock);

	/** En este bloque se pasa la información del nombre ya la duración al LCD**/
	if (checkHz)
	{
		checkHz = 0;
		if (pcm->samplerate != 44100)/// pcm->samplerate contains the sampling frequency
		{
		  //clear_dsp_buf();
		 /* 6.00if(clear_dsp_yuxing() == -1){
		    TRACE(DEBUG_ERROR, "Error clearing DSP %s\n", audio_error);
		  }*/
		  return MAD_FLOW_STOP;
		}

		if (header->bitrate == 0) lengthSeconds = 0;	 	 
		else lengthSeconds = (int) (fileLength*8)/(header->bitrate);
		snprintf(audioLength, 6, "%02d:%02d", (int) (lengthSeconds/60), lengthSeconds%60);
		TRACE(DEBUG_CRITICAL, "Poniendo tag\n");
		//pthread_mutex_lock(&activeChannelLock);
		//if ((strlen(trim(tail->artist)) + strlen(trim(tail->track))) < 10)
		//	snprintf(line1, 128, "%%c%s - %s - %s", trim(tail->artist), trim(tail->track), audioLength);
		//else snprintf(line1, 128, "%%y%s - %s - %s - ", trim(tail->artist), trim(tail->track), audioLength);
		//
		//if (!connectionProcess)
		//{
		//	if (channelNames)//By MB Marzo2009.Para mostrar mensaje con Nombre si existe.
		//	{
		//	        //snprintf(line2, 20, "%%t%%1 %s", channelListNames[activeChannel]);
		//		snprintf(line2, 128, "CH : %s", channelListNames[activeChannel]);
		//		TRACE(DEBUG_CRITICAL,"Mensaje en pantalla \n");
		//	}
		//	else
		//	{
		//	        //snprintf(line2, 20, "%%t%%1 %s", channelList[activeChannel]);				
		//		snprintf(line2, 128, "CH : %s", channelList[activeChannel]);
		//		TRACE(DEBUG_CRITICAL,"Mensaje en pantalla codigo \n");
		//	}
		//}
		//else 
		//{
		//	if (channelNames)//By MB Marzo2009.Para mostrar mensaje con Nombre si existe.
		//	{
		//	   snprintf(line2, 128, "#CH - %s", channelListNames[activeChannel]);
		//		//snprintf(line2, 20, "%%t%%1#%s", channelListNames[activeChannel]);
		//		TRACE(DEBUG_CRITICAL,"Mensaje en pantalla \n");
		//	}
		//	else
		//	{
		//	        //snprintf(line2, 20, "%%t%%1#%s", channelList[activeChannel]);
		//		snprintf(line2, 128, "#CH - %s", channelList[activeChannel]);
		//		TRACE(DEBUG_CRITICAL,"Mensaje en pantalla codigo\n");
		//	}
		//}
		//pthread_mutex_unlock(&activeChannelLock);
	
		if (pthread_mutex_trylock(&standByLock)==0)
		{
			if (standByState == 0)
			{
				if (pthread_mutex_trylock(&displayAccessLock)==0)
				{
					//showMessage(-1, 0, line1, line2);
					pthread_mutex_unlock(&displayAccessLock);
				}
			}
			pthread_mutex_unlock(&standByLock);
		}
		TRACE(DEBUG_CRITICAL, "Saliendo de poner el tag\n");
	}
	
	/** Otro bloque de control de semáforos, para controlar el fade out entre pistas. **/
	pthread_mutex_lock(&changeAudioLock);
	if (changeAudio)
	{
		faddingOut = 1;
		pthread_mutex_lock(&playLock);
		musicHasLock = 1;
		/*Creado el dia 15/03/05 por cec evita la creacion del thread fadeOut cada vez que se necesita*/
		/*pthread_mutex_lock(&fadeOutworkingLock);
		fadeOutworking = 1;
		pthread_mutex_unlock(&fadeOutworkingLock);*/
		pthread_create(&fadeOutThread, NULL, (void*) &fadeOut, NULL);
		
		changeAudio = 0;
	}
	pthread_mutex_unlock(&changeAudioLock);
	
	/** Bloque que entre pista y pista de audio comprueba si se está reproduciendo publicidad.
	De ser así, se espera a que termine la cuña publicitaria, comprobando si se está reproduciendo
	cada segundo. **/
	pthread_mutex_lock(&endFadOutLock);
	if (endFaddingOut)
	{
		if (fadeOutThread != 0)
		{
			/*Creado el dia 15/03/05 por cec evita la creacion del thread fadeOut cada vez que se necesita*/
			/*pthread_mutex_lock(&fadeOutworkingLock);
			while(fadeOutworking) {
				pthread_mutex_unlock(&fadeOutworkingLock);
				sleep(1);
				pthread_mutex_lock(&fadeOutworkingLock);
			}
			pthread_mutex_unlock(&fadeOutworkingLock);*/
			pthread_join(fadeOutThread, NULL);
			fadeOutThread = 0;
			
		}
	
		if (musicHasLock)
		{
			musicHasLock = 0;
			pthread_mutex_unlock(&playLock);
		}
	
		faddingOut = 0;
		endFaddingOut = 0;
		pthread_mutex_unlock(&endFadOutLock);

		for(;;)
		{
			//TRACE(DEBUG_CRITICAL, "Bucle de espera de publicidad, isPubLocked = %d\n", isPubLocked);
			pthread_mutex_lock(&pubLockedLock);
			if (isPubLocked==0)
			{
			//TRACE(DEBUG_CRITICAL, "No deberia!!\n");
				pthread_mutex_unlock(&pubLockedLock);
				//TRACE(DEBUG_CRITICAL, "Antes de acabar el bucle infinito de espera de publicidad\n");
				TRACE(DEBUG_CRITICAL, "Error en MadCOMMMMMMM2\n");
				//sleep(3);
				usleep(10000);//6.00
				break;
			}
			else pthread_mutex_unlock(&pubLockedLock);
			usleep(10000);
		}
		//return MAD_FLOW_STOP; Se tiene que seguir reproduciendo el mp3 actual
	}
	else pthread_mutex_unlock(&endFadOutLock);

	/** Se borra el búfer del DSP **/
	
	//if (pauseAudioFlag)
	{
		/*pthread_mutex_lock(&pauseAudioLock);
		pthread_mutex_unlock(&pauseAudioLock);*/
		/*if (fadeOutThread != 0)
		{
			pthread_mutex_lock(&killFadeOutLock);
			killFadeOut = 1;
			pthread_mutex_unlock(&killFadeOutLock);

			pthread_join(fadeOutThread, NULL);
			fadeOutThread = 0;
	
			if (musicHasLock)
			{
				musicHasLock = 0;
				pthread_mutex_unlock(&playLock);
			}
			faddingOut = 0;

			pthread_mutex_lock(&endFadOutLock);
			endFaddingOut = 0;	
			pthread_mutex_unlock(&endFadOutLock);
		}
	
		pthread_mutex_unlock(&pauseAudioLock);
		stopPlaying = 0;
                if(clear_dsp_yuxing() == -1){
                  TRACE(DEBUG_ERROR, "Error clearing DSP %s\n", audio_error);
                  return MAD_FLOW_STOP;
                }
		return MAD_FLOW_STOP;*/
	}
	//pthread_mutex_unlock(&pauseAudioLock);

	/** Realiza las operaciones necesarias para un cambio de canal **/
	pthread_mutex_lock(&changeChannelLock);	
	if (changeChannelFlag)
	{
		if (fadeOutThread != 0)
		{
			pthread_mutex_lock(&killFadeOutLock);
			killFadeOut = 1;
			pthread_mutex_unlock(&killFadeOutLock);

			pthread_join(fadeOutThread, NULL);
			fadeOutThread = 0;

			if (musicHasLock)
			{
				musicHasLock = 0;
				pthread_mutex_unlock(&playLock);
			}
			faddingOut = 0;
			pthread_mutex_lock(&endFadOutLock);
			endFaddingOut = 0;
			pthread_mutex_unlock(&endFadOutLock);
		}
		pthread_mutex_unlock(&changeChannelLock);
		stopPlaying = 0;
		genPlayListBlock = 1;
		if(clear_dsp_yuxing() == -1){
		  TRACE(DEBUG_ERROR, "Error clearing DSP %s\n", audio_error);
		  return MAD_FLOW_STOP;
		}
		canalchangeFlag = 1;
		memLoadClean();		
		TRACE(DEBUG_CRITICAL, "Saliendo\n");
		return MAD_FLOW_STOP;
	}
	pthread_mutex_unlock(&changeChannelLock);
	
	return MAD_FLOW_CONTINUE;
}

int initialize_audio_yuxing(void){
  union audio_control control;
printf("--------- run to initialize_audio_yuxing\n");
//#if 0 //def HYBROAD
#ifdef HYBROAD
   if(ys_audio_module_init() < 0) {
    TRACE(DEBUG_ERROR, "initialize_audio_yuxing: %s\n", audio_error);
    return -1;
  }
#endif

  audio_control_init(&control, AUDIO_COMMAND_INIT);


  if( (command = audio_output(0)) == NULL ){
    TRACE(DEBUG_ERROR, "initialize_audio_yuxing: no puedo encontrar la funcion OSS\n");
    return -1;
  }
//#ifndef HYBROAD
  if( command(&control) == -1){
    TRACE(DEBUG_ERROR, "initialize_audio_yuxing: %s\n", audio_error);
    return -1;
  }
//#endif
  stats.clipped_samples = 0;
  stats.peak_clipping   = 0;
  stats.peak_sample     = 0;
  
  return 0;
}

#endif

#ifdef HYBROAD
void hybroad_output(){

	char lcd_bufferC[40];	
    //int timeLengt = tail->secondsLength;
	if (updateSDK != 1)
	{
    pthread_mutex_lock(&activeChannelLock);
	TRACE(DEBUG_CRITICAL,"Mensaje en pantalla1 T %s Ar %s Al %s Añ %s Dur %s \n", (tail->track), (tail->artist), (tail->album), (tail->year), (tail->audioLength));
	TRACE(DEBUG_CRITICAL,"Mensaje en pantalla T %s Ar %s Al %s Añ %s Dur %s \n", trim(tail->track), trim(tail->artist), trim(tail->album), trim(tail->year), trim(tail->audioLength));
    //snprintf(line6, 128, "%s: %s  %s: %s", "Año", trim(tail->year), "Duracion", trim(tail->audioLength));
	//reprosec = -1;
	//repromin = 0;
	//TRACE(DEBUG_CRITICAL,"Mensaje reproces %d repromin %d \n",reprosec, repromin );

	//snprintf(line6, 128, "%s: %%p / %s", "Duracion", trim(tail->audioLength));
	/*snprintf(line6, 128, "%s: %s", "Duracion", trim(tail->audioLength));*/
	if (!connectionProcess)
	{
		//strncpy(lcd_bufferC, "CH : ", 40);
		snprintf(line6, 128, "%s: %s", MSG_DURACION_0, trim(tail->audioLength));
	}
	else
	{
		//strncpy(lcd_bufferC, "#CH : ", 40);
		
		snprintf(line6, 128, "%s: %s   CONN", MSG_DURACION_0, trim(tail->audioLength));
		
	}
	strncpy(lcd_bufferC, "CH : ", 40);
	lcd_bufferC[5] = '\0';
	setline(0, lcd_bufferC);

	
	setline(4, line6);
    /*setSplitLine(1, "Titulo: ", trim(tail->track));
    setSplitLine(2, "Artista: ", trim(tail->artist));
    setSplitLine(3, "Album: ", trim(tail->album));*/
	setSplitLine(1, MSG_TITULO_0, trim(tail->track));
    setSplitLine(2, MSG_ARTISTA_0, trim(tail->artist));
    setSplitLine(3, MSG_ALBUM_0, trim(tail->album));

	
	
	//LEER VOLUMEN
	//Marzo 2013 para cambio de canal y ok
	if (pauseAudioFlag==0)
	{
		snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
	}
	//snprintf(line8, 128, "Vol:%i%%%%         %c         %%t%%1", currentVolume, SPECIAL_CHAR_PLAY);
	setline(7, line8);
	
	//if (!connectionProcess)
	//	{
	//		
			if (channelNames)//By MB Marzo2009.Para mostrar mensaje con Nombre si existe.
			{
 //               /*snprintf(line2, 20, "%%t%%1 %s", channelListNames[activeChannel]);*/
				snprintf(line2, 128, "CH : %s", channelListNames[activeChannel]);
	//			TRACE(DEBUG_CRITICAL,"Mensaje en pantalla \n");
			}
			else
			{
 //               /*snprintf(line2, 20, "%%t%%1 %s", channelList[activeChannel]);*/
				snprintf(line2, 128, "CH : %s", channelList[activeChannel]);
	//			TRACE(DEBUG_CRITICAL,"Mensaje en pantalla codigo \n");
			}
	//	}
	//	else 
	//	{
	//		
	//		if (channelNames)//By MB Marzo2009.Para mostrar mensaje con Nombre si existe.
	//		{
 //               /*snprintf(line2, 20, "%%t%%1#%s", channelListNames[activeChannel]);*/
	//			snprintf(line2, 128, "#CH : %s", channelListNames[activeChannel]);
	//			TRACE(DEBUG_CRITICAL,"Mensaje en pantalla \n");
	//		}
	//		else
	//		{
 //              /* snprintf(line2, 20, "%%t%%1#%s", channelList[activeChannel]);*/
	//			snprintf(line2, 128, "#CH : %s", channelList[activeChannel]);
	//			TRACE(DEBUG_CRITICAL,"Mensaje en pantalla codigo\n");
	//		}
	//	}
		setline(0, line2);
		pthread_mutex_unlock(&activeChannelLock);
	}

}
#endif