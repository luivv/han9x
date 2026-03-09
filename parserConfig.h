#ifndef __PARSERCONFIG_H__
#define __PARSERCONFIG_H__

#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "tratamientos.h"

void clearConfigParser();
int quitaCeros(char *strIP);
int compruebaToken(int i);
int parseConfigFile();

#endif
