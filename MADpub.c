/*********************************************************************
 * @file MADpub.c
 * @brief Funciones de descodificacion de publicidad
 * @author Javier Chico
 * @date 08-30-2007
 * @details
 *
 *
 * @version
 * @date
 * @author
 * @note
 *
 ********************************************************************/

#include "MADpub.h"

#include "HiloIP.h"
#include "AudioCom.h"
#include "MADcom.h"
#include "MADmus.h"
#include "id3parser.h"
#include "encriptacion.h"
#include "tratamientos.h"
#include "parserConfig.h"
#include "publicidad.h"
#include "mixer.h"
#include "ppp.h"
#include "Lista-Estatica.h"
#include "udp.h"
#include "logs.h"

#ifdef YUXING

#include <mad.h>
#include <audio.h>

//Funcion para enviar comandos a la tarjeta de sonido (PLAY, INIT, CONFIG)
extern audio_ctlfunc_t *command;

//Necesario para que no pete
extern struct audio_stats stats;

#endif


/* Variables globales */

static int sizePub = 0;
static unsigned char audiobufPub[AUDIO_BUFSIZE];
static unsigned char *rptrPub = audiobufPub, *wptrPub = audiobufPub;
static int checkPubkHz = 0;

/*Variables gloables pertenecientes a otros modulos*/

extern pthread_mutex_t stopPubLock, standByLock;
extern volatile int standByState, stopPub;

extern int audio;//< del módulo Audio.c

/** @brief Se envian los datos de publicidad al decodificador (mad_stream_buffer), comprobando previamente si hay info a mandar safeWritePub Se comprueba Si se tiene espacio en el dispositivo de audio para seguir enviandole datos 
    @param 
    @returns 
    @details 

    @see 
*/


static enum mad_flow inputPub(void *data, struct mad_stream *stream)
{
	Buffer *buffer = data;
	
	if (buffer->length==0){
#ifdef YUXING
	  //clear_dsp_yuxing();
#endif
	  return MAD_FLOW_STOP;
	}
	
	checkPubkHz = 1;
	 
	mad_stream_buffer(stream, buffer->start, buffer->length);

	buffer->length = 0;
	
	return MAD_FLOW_CONTINUE;
}



/** @brief Se comprueba si se tiene espacio en el dispositivo de audio para seguir enviandole datos
    @param 
    @returns 
    @details 

    @see 
*/

static int safeWritePub(int fd, const unsigned char *buf, int s)
{
	int ret;
	int total = 0;
	audio_buf_info abinfo;

	if (ioctl(fd, SNDCTL_DSP_GETOSPACE, &abinfo) < 0) 
	{
	 fprintf(stderr, "ioctl getospace:%m\n");
	 return -1;
	}
	
	if (abinfo.bytes < s) 
	 return 0;
	
	while (s > 0) 
	{
	 ret = write(fd, buf, s);
	 if (ret < 0) 
	 {
	  if (errno == EINTR || errno == EAGAIN)
	   continue;
	  else
	   return -1;
	 } 
	total += ret;
	s -= ret;
	}

	return total;
}




/** @brief Limpia el buffer de publicidad
    @details 

    @see 
*/


void clear_dsp_buf_pub()
{
	memset(audiobufPub, '\0', AUDIO_BUFSIZE);
	sizePub = 0;
	rptrPub = audiobufPub;
	wptrPub = audiobufPub;
}


/** @brief Se envian los datos de publicidad para que sean troceados en el tamaño máximo que acepta el dispositivo y se llama a safeWritePub para ello.
    @details 

    @see 
*/

void sendDspPub(unsigned char c)
{
	unsigned char * audiobuf_end = audiobufPub + AUDIO_BUFSIZE;
	int l;
	int ret;
	
	*wptrPub++ = c;
	sizePub++;
	if (wptrPub == audiobuf_end)
	 wptrPub = audiobufPub;
	
	resend:
	 if (rptrPub > wptrPub) 
	  l = audiobuf_end - rptrPub;
	 else 
	 {
	  l = wptrPub - rptrPub;
	  if (l < AUDIO_CHUNK) 
	   return;
	 }
	 
	 if (l > AUDIO_CHUNK)
	 l = AUDIO_CHUNK;
	 ret = safeWritePub(audio, rptrPub, l);
	 if (ret > 0) 
	 {
	  sizePub -= ret;
	  rptrPub +=ret;
	  if (rptrPub == audiobuf_end)
	   rptrPub = audiobufPub;
	 } 
	
	 if (sizePub > AUDIO_BUFSIZE - AUDIO_CHUNK) 
	  goto resend;
}


/** @brief Si está puesto el flag de stopPub o el de StandBy se llama a clear_dsp_buf_pub y se para el flujo de emisión de publicidad.Según el número de canales a enviar, se escala y se usa sendDspPub para enviarla
    @returns 
    @details 

    @see 
*/


#ifdef YUXING

static enum mad_flow outputPub(void *data, struct mad_header const *header, struct mad_pcm *pcm)
{
	unsigned int nchannels, nsamples;
	mad_fixed_t const *left_ch, *right_ch;
	union audio_control control;
	static int i = 0;
	
	pthread_mutex_lock(&stopPubLock);
	if (stopPub==1)
	{
	 pthread_mutex_unlock(&stopPubLock);
	 //clear_dsp_yuxing();
	 return MAD_FLOW_STOP;
	}
	pthread_mutex_unlock(&stopPubLock);

	pthread_mutex_lock(&standByLock);
	if (standByState==1)
	{
	 pthread_mutex_unlock(&standByLock);
	 //clear_dsp_yuxing();
	 return MAD_FLOW_STOP;
	}
	pthread_mutex_unlock(&standByLock);
	
	/* pcm->samplerate contains the sampling frequency */
	if (checkPubkHz)
	{
	 checkPubkHz = 0;
	 if (pcm->samplerate != 44100)
	 {
	  //clear_dsp_yuxing();
	  return MAD_FLOW_STOP;
	 }
	} 
	
	nchannels = pcm->channels;
	nsamples  = pcm->length;
	left_ch   = pcm->samples[0];
	right_ch  = pcm->samples[1];

	if(i == 0){
  
	  audio_control_init(&control, AUDIO_COMMAND_CONFIG);
	  
	  control.config.channels  = nchannels;
	  control.config.speed     = pcm->samplerate;
	  control.config.precision = 0;
	  
	  
	  if( command(&control) == -1){
	    TRACE(DEBUG_ERROR, "Error %s\n", audio_error);
		writeLogConexion("Error en MadPub 1", 1);
	    return -1;
	  }
	  
	  i++;
	}
	
	audio_control_init(&control, AUDIO_COMMAND_PLAY);
	
	control.play.nsamples = pcm->length;
	control.play.samples[0] = left_ch;
	control.play.samples[1] = right_ch;
	control.play.mode = AUDIO_MODE_DITHER;
	
	control.play.stats = &stats;
	
	if( command(&control) == -1){
	  TRACE(DEBUG_ERROR, "Error %s\n", audio_error);
	   writeLogConexion("Error en MadPub 2", 1);
	  return -1;
	}
	
	
	return MAD_FLOW_CONTINUE;
}
#endif

/** @brief En esta función se inicializa el descodificador MP3,lo reproduce y lo finaliza
    @returns 
    @details 

    @see 
*/


int decodePub(unsigned char const *start, unsigned long length)
{
	struct buffer buffer;
	struct mad_decoder decoder;
	int result;

	/* initialize our private message structure */

	buffer.start  = start;
	buffer.length = length;

	/* configure input, output, and error functions */

	TRACE(DEBUG_CRITICAL, "Antes de mad_decoder_init en decodePub\n");
	
	mad_decoder_init(&decoder, &buffer,
			inputPub, 0 /* header */, 0 /* filter */, outputPub,
			error, 0 /* message */);
	
	/* start decoding */
	
	TRACE(DEBUG_CRITICAL, "Antes de mad_decoder_run en decodePub\n");
	
	result = mad_decoder_run(&decoder, MAD_DECODER_MODE_SYNC);

	/* release the decoder */
	
	TRACE(DEBUG_CRITICAL, "Antes de mad_decoder_finish en decodePub\n");

	mad_decoder_finish(&decoder);
	
	return result;
}
