#ifndef __TRATAMIENTOS_H__
#define __TRATAMIENTOS_H__

#include <stdio.h>
#include <sys/mman.h>
#include <unistd.h>
#include <sys/wait.h>
#include <pthread.h>
#include <sys/stat.h>
#include <dirent.h>
#include <string.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/stat.h>
#include <ctype.h>

//Fichero mapeado en memoria
typedef struct mappedFile
{
	int fd;
	void *fdm;
	struct stat st;
} MappedFile;

#define FILEBUFFSIZE	128

void runCmd(char **argv);
void ejecutar(void *arg);
int mapFile(char *fileName, MappedFile *mf);
void unmapFile(MappedFile *mf);
int readMapLine(MappedFile *mf, char *buff, int *lineCounter, char *fakeRead, int *br);
int quickCheckFile(char *fileName);
int checkFile(char *fileName);
char* strtok_rr (char *s, char sep, char **nextp);
char* trim(char *line);
int check_mounted (const unsigned char *directory);
char getControlCode(long int number);

void runCmdPid(char **argv);//MB diciembre 2010

void toUpperString(char *s);

#endif
