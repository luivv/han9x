/********************************************************************
 ********************************************************************
 * @file 
 * @brief 
 * @author 
 * @date 
 * @details 
 *          
 *
 * @version 
 * @date 
 * @author 
 * @note 
 ********************************************************************
 ********************************************************************/

#include "horas.h"
#include "HiloIP.h"

/** DEFINICIÓN DE NUEVOS TIPOS **/

//Item mp3
typedef struct mp3Item
{
	char id[10];
	//char fileName[25];
	char fileName[18]; //MB Septiembre 2010 reducimos a 18 para liberar memoria
	Date playAllowTime, playDenyTime;
	int priority;
	int inPlayList;
	struct mp3Item *nextItem, *backItem;
	struct mp3Item *nextRndItem, *backRndItem;

} Mp3Item;

//Contenedor
typedef struct container
{
	int priority;
	Mp3Item *firstItem, *lastItem;
	Mp3Item *firstRndItem, *lastRndItem;
	int mp3Count, mp3RndCount;
	char *lastContainerSong;
} Container;

//Canal
typedef struct channel
{
	char id[CHNLEN+1];
	Container containerList[5];
	int mp3ChnCount;
	char *lastChannelSong;
	int bloqueado;
} Channel;


///Prototipos de funciones
void writeBlockChannels();
void getBlockChannels();
void deleteChannelList();
void initContainers();
void clearContainers();
void insertMp3Container(Container *container, Mp3Item *item);
int insertMp3Channel(Mp3Item *item);
int getChannelList(char *file, int checkMode);
void initRndContainer(Container* container);
void initRandomProcess();
Mp3Item* getRndMp3FileName(Container *container);
Mp3Item* getRndMp3Item();
int genPlayList(char *chn);
void initBlockChannels();//MB septiembre 2009
