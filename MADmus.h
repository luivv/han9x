/********************************************************************
 ********************************************************************
 * @file MADmus.h
 * @brief Cabecera de MADmus.c
 * @author dvmc
 * @date 30-VIII-07
 *          
 ********************************************************************
 ********************************************************************/
#ifndef __MADMUS_H__
#define __MADMUS_H__


#ifdef YUXING
#include <mad.h>
#endif


enum mad_flow input(void *data, struct mad_stream *stream);

int decode(unsigned char const *start, unsigned long length);

#endif
