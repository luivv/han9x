/********************************************************************
 ********************************************************************
 * @file MADmus.h
 * @brief Cabecera de MADcom.c
 * @author dvmc
 * @date 30-VIII-07
 *          
 ********************************************************************
 ********************************************************************/
#ifndef __MADCOM_H__
#define __MADCOM_H__

#include <pthread.h>
#include <stdio.h>


#ifdef YUXING
#include <mad.h>
#endif


#include "./libLCD/liblcd.h"//Si incluyo HiloIP.h habrá problemas...
#include "./libLCD/liblcdmsg.h"

/** PROTOTIPOS DE FUNCIONES **/

enum mad_flow output(void *data, struct mad_header const *header, struct mad_pcm *pcm);

enum mad_flow error(void *data, struct mad_stream *stream, struct mad_frame *frame);

int getDuration(unsigned char const *mp3Frames, long size);

#ifdef YUXING

int initialize_audio_yuxing(void);

int clear_dsp_yuxing();

#endif

/*********************************************************************
    @brief Escala hasta 16 bits los datos que se le envia
    @param 
    @param 
    @returns 
    @details Copiada de algún programa de tratamiento de tarjetas de audio.
             

    @see 
*********************************************************************/
static inline signed int scale(mad_fixed_t sample)
{
	/// round
	sample += (1L << (MAD_F_FRACBITS - 16));

	/// clip
	if (sample >= MAD_F_ONE)
	 sample = MAD_F_ONE - 1;
	else if (sample < -MAD_F_ONE)
	 sample = -MAD_F_ONE;

	/// quantize
	return sample >> (MAD_F_FRACBITS + 1 - 16);
}

/*
#ifdef YUXING
static enum mad_flow decode_header(void *data, struct mad_header const *header);
#endif
*/

#ifdef HYBROAD
void hybroad_output();
#endif

#endif
