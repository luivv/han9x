/********************************************************************
 ********************************************************************
 * @file AudioCom.h
 * @brief Cabecera de AudioCom.c
 * @author dvmc
 * @date 30-VIII-07
 *          
 ********************************************************************
 ********************************************************************/
#ifndef __AUDIOCOM_H__
#define __AUDIOCOM_H__

int scart_on(void);
int audio_param(void);
int init_dsp(void);
int close_dsp(void);
int safe_write(int fd, const unsigned char *buf, int s);
void clear_dsp_buf();
void send_dsp(unsigned char c);

#endif
