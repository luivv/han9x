/********************************************************************
 ********************************************************************
 * @file AudioCom.c
 * @brief Funciones de audio comunes
 * @author dvmc
 * @date 30-VIII-07
 * @details Funciones extraídas de HiloIP.c para la versión 4.0 del
 *	    proyecto HILO
 *          
 ********************************************************************
 ********************************************************************/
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
#include "mixer.h"
#include "ppp.h"
#include "Lista-Estatica.h"
#include "udp.h"

/** VARIABLES GLOBALES **/

///Movidas desde HiloIP.h
static int dsp_speed, dsp_stereo, dsp_format;
int audio;

/** @brief "Inicializa el screen del aparato con ciertosatributos, obteniendo la configuración resultante en la estructura: struct fb_var_screeninfo
    @returns   -1 si error
                0 si exito
    @details Deja de ser static para ser visible desde otro modulos

    @see 
*/
int scart_on(void)
{
#ifdef NETGEM
	int fb_handle;
	int val;
	struct fb_var_screeninfo fb_var;
	
	fb_handle = open("/dev/fb0", O_RDWR);
	if (fb_handle == -1) 
	{
	 	fprintf(stderr, "open /dev/fb0: %m\n");
	 	return -1;
	}

	val = SCART_OFF;
	if (ioctl(fb_handle, FBIOSSCART, &val) < 0) perror("ioctl");
	val = SCART_FULL;
	if (ioctl(fb_handle, FBIOSSCART, &val) < 0) perror("ioctl");

	if ((ioctl(fb_handle, FBIOGET_VSCREENINFO, &fb_var) < 0) || (ioctl(fb_handle, FBIOPUT_VSCREENINFO, &fb_var) < 0)) 
	{
	 	perror("ioctl FBIO[GS]ET_VSCREENINFO");
	 	fatalErrorMsg();
	}

	close(fb_handle);
	return 0;
#else
#ifdef YUXING
	return 0;
#endif
#endif
}




/** @brief Pone valores a los atributos del dispositivo de audio: SNDCTL_DSP_SETFMT, SNDCTL_DSP_STEREO, SNDCTL_DSP_SPEED,SNDCTL_DSP_SETFRAGMENT
    @returns   -1 si error
                0 si exito
    @details Deja de ser static para ser visible desde otro modulos

    @see 
*/
int audio_param(void)
{
	int samplesize = 16; /* Other values not supported by driver */
	int nb_fragments = (32 * 1024) >> DSP_FRAGSHIFT;
	int frag = (nb_fragments << 16) | DSP_FRAGSHIFT;
	
	if (ioctl(audio, SNDCTL_DSP_SETFMT, &dsp_format) < 0) 
	{
	 	fprintf(stderr, "Unable to set format : %m\n");
	 	return -1;
	}

	if (ioctl(audio, SNDCTL_DSP_STEREO, &dsp_stereo) < 0) 
	{
	 	fprintf(stderr, "Unable to set mono/stereo : %m\n");
	 	return -1;
	}

	if (ioctl(audio, SNDCTL_DSP_SPEED, &dsp_speed) < 0) 
	{
	 	fprintf(stderr, "Unable to set audio speed : %m\n");
	 	return -1;
	}

	if (ioctl(audio, SNDCTL_DSP_SETFRAGMENT, &frag) < 0) 
	{
	 	fprintf(stderr, "Set fragment : %m\n");
	 	return -1;
	}

	fprintf(stderr, "Speed %d Hz (%s)\n", dsp_speed, dsp_stereo ? "stereo" : "mono");
	fprintf(stderr, "%d bits per sample\n", samplesize);

	return 0;
}

/** @brief Inicializa el dispositivo de audio /dev/dsp, inicializando sus atributos llamando a audio_param
    @returns   -1 si error
                0 si exito
    @details Deja de ser static para ser visible desde otro modulos

    @see 
*/
int init_dsp(void)
{
	audio = open(DEV_DSP, O_WRONLY | O_NONBLOCK);
	if (audio == -1) 
	{
	 	perror(DEV_DSP);
	 	fprintf(stderr, "open failed\n");
	 	return -1;
	}
	
	fsync(audio);

	dsp_stereo = 1;
	dsp_speed = 44100; /* 48000, 22050 are known to work too */
	dsp_format=AFMT_S16_BE;
	audio_param();

	return 0;
}


/** @brief Cierra el dispositivo
    @returns   -1 si error
                0 si exito
    @details Deja de ser static para ser visible desde otro modulos

    @see 
*/
int close_dsp(void)
{
	fsync(audio);
	return close(audio);
}


/** @brief Sirve para escribir de manera segura en el dispositivo de audio (comprobando previamente el espacio que queda en el dispositivo  -SNDCTL_DSP_GETOSPACE-) el audio a escuchar. Se trabaja con la estructura: audio_buf_info 
    @returns   -1 si error
                0 si exito
    @details typedef struct audio_buf_info {
                         int fragments;   # of available fragments(partially usend ones not counted) 
                         int fragstotal;  Total # of fragments allocated 
                         int fragsize;    Size of a fragment in bytes 
                         int bytes;       Available space in bytes(includes partially used fragments) 
                          Note! 'bytes' could be more thanfragments*fragsize 
                 } audio_buf_info; 
                 
		Deja de ser static para ser visible desde otro modulos

    @see 
*/
int safe_write(int fd, const unsigned char *buf, int s)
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

int size = 0;
static unsigned char audiobuf[AUDIO_BUFSIZE];
static unsigned char *rptr = audiobuf, *wptr = audiobuf;


/** @brief Limpia el buffer de audio
    @returns void
    @details Deja de ser static para ser visible desde otro modulos

    @see 
*/
void clear_dsp_buf()
{
	memset(audiobuf, '\0', AUDIO_BUFSIZE);
	size = 0;
	rptr = audiobuf;
	wptr = audiobuf;
}



/** @brief Envia al dispositivo, trozo a trozo si es necesario,la cadena de audio
    @returns void
    @details 

    @see 
*/
void send_dsp(unsigned char c)
{
	unsigned char * audiobuf_end = audiobuf + AUDIO_BUFSIZE;
	int l;
	int ret;

	*wptr++ = c;
	size++;
	if (wptr == audiobuf_end)
	 wptr = audiobuf;
	
	resend:
	 if (rptr > wptr) 
	  l = audiobuf_end - rptr;
	 else 
	 {
	  l = wptr - rptr;
	  if (l < AUDIO_CHUNK) 
	   return;
	 }
	 
	 if (l > AUDIO_CHUNK)
	 l = AUDIO_CHUNK;
	 ret = safe_write(audio, rptr, l);
	 if (ret > 0) 
	 {
	  size -= ret;
	  rptr +=ret;
	  if (rptr == audiobuf_end)
	   rptr = audiobuf;
	 } 
	
	 if (size > AUDIO_BUFSIZE - AUDIO_CHUNK) 
	  goto resend;
}
