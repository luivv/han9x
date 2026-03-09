#ifndef __ID3PARSER_H__
#define __ID3PARSER_H__

#include <stdio.h>
#include <sys/types.h>
#include <unistd.h>
#include <math.h>
#include <string.h>
#include <stdlib.h>

#include <id3tag.h>

//Etiqueta id3 v1
typedef struct id3v1tag
{
	char track[31];
	char artist[31];
	char album[31];
	char year[5];
	char comment[31];
	char genre[2];

} ID3v1Tag;



int parseID3Tag(int fd, int parsear);
int parseID3V2Tag(int fd);
int id3v1(int fd);


// Nuevo para ID3V2

typedef struct id3FileInfo
{
    unsigned int size;      // -1 = error
    unsigned int version;   // 0 = mpeg 2, 1 = mpeg 1
    unsigned int layer;     // 1 = layer 3, 2 = layer 2, untested: 3 = layer 1
    unsigned int bitrate;
    unsigned int frequency;
    unsigned int time;      // in miliseconds
} ID3FileInfo;

typedef struct id3HeaderInfo{
    char track[128];
    char artist[128];
    char album[128];
    char year[5];
} ID3HeaderInfo;

ID3FileInfo id3_file_info(char *filename);
ID3HeaderInfo id3_header_info(struct id3_tag const *tag);

#endif
