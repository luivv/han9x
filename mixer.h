/********************************************************************
 ********************************************************************
 * @file mixer.h
 * @brief Cabecera de mixer.c
 * @author dvmc
 * @date 31-VIII-07
 *          
 ********************************************************************
 ********************************************************************/
#ifndef __MIXER_H__
#define __MIXER_H__

//#include "./libMAD/mad.h"

int openMixer();

void closeMixer();

int setVolume(int vol, int save);

void setRefVol();

int getVolume();

void changeVolume(int offset);

void fadeIn();

void fadeOut();

int GetVolumeIni();

#endif
