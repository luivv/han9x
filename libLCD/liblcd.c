/*! \file liblcd.c
 *  \brief This library provides access to the Netgem's LCD display
 *
 *  Detailed description goes here
 *
 */

#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include "liblcd.h"
#include <sys/types.h>
#include <signal.h>
#include "tratamientos.h"
#include "tratamientos.h"

#ifdef YUXING
#include <stdbool.h>
#ifdef HYBROAD
#include <yxapi.h>
#elif defined(YUXING)
#include <lcd.h>
#endif
#endif

extern int modeLCD;
extern int modeVOL;

//extern int reprosec;
//extern int repromin;
//extern int repromilisec;
extern volatile int pauseAudioFlag, pubPlaying;


/*! \def DEFAULT_TIME
 *  \brief Default time value
 *
 *  Default time value used for any effect when no time attribute it's attached.
 *
 */
#define DEFAULT_TIME    1

/*! \def safeStrLen(str)
 *  \brief Safe strelen(char*) function
 *
 *  Prevents the strlen function fail when a NULL pointer is passed.
 *
 */
#define safeStrLen(str) strlen(str ? str : "")

/*! \def MIN(a, b)
 *  \brief Min function
 *  \param a First number to be compared
 *  \param b Second number to be compared
 *
 *  Returns the min value between a and b.
 *
 */
#ifndef MIN
#define MIN(a, b)       a > b ? a : b
#endif

/*! \struct input_field
 *  \brief Linked list with the input fields of a line
 *
 *  Each line may have a double linked list with the description of each input
 *  field of the line.
 *
 */
struct input_field
{
  int nPos;                     /*!< Position of the input field                    */
  int nChunk;                   /*!< Chunk where the input field is placed          */
  int nBlink[2];                /*!< Blink time                                     */
  char minChar;                 /*!< Min char value allowed in this input field     */
  char maxChar;                 /*!< Max char value allowed in this input field     */
  char blkChar;                 /*!< Blink char used when the filed is active       */
  char actChar;                 /*!< Current char value                             */
  char *strOptions;             /*!< String with the available options              */
  int nOption;                  /*!< Current option                                 */

  struct input_field *next;     /*!< Points to the next input_field structure       */
  struct input_field *prev;     /*!< Points to the previous input_field structure   */
};

/*! \struct line_definition
 *  \brief Linked list with the line_definition a LCD_LINE
 *
 *  Each node of this linked list describes one line that will be showed, there
 *  is also some internal information used in certain effects.
 *
 */
struct line_definition
{
  char lines;                   /*!< Number of lines                                        */
  char line;                    /*!< Actual shown line                                      */
  char time2NewLine[2];         /*!< Time in secs when the new line will be shown           */
  char time2RefreshLine;        /*!< Time in secs when the actual line will be refreshed    */
  int scroll[3];                /*!< If[0] > 0 scroll enabled with that delay               */
  int cycle[3];                 /*!< If[0] > 0 cycle enabled with that delay                */
  int blink[2];                 /*!< If[0] > 0 blink enabled with that delay                */
  int time_blink[2];            /*!< If[0] > 0 time-blink enabled with that delay           */
  int date[2];                  /*!< Offset where actual date must be placed                */
  int time[4];                  /*!< Offset where actual time must be placed                */
  struct input_field *fields;   /*!< Points to the input fields structure                   */
  char *data;                   /*!< Points to the data that will be shown                  */
  int firstChar;                /*!< Offset used for scroll and cycle                       */
  //int timeMp3[4]; //febrero 2013
  struct line_definition *next; /*!< Points to the next node with information               */
};

/*! \var static char lcd_buffer[LCD_LINES][LCD_ROWS+1]
 *  \brief Static buffer that is dumped into the LCD device
 *
 *  The original string is transformed according to the parameteres specified in the
 *  formated string and copied into this buffer. This buffer is fprinted on the
 *  display.
 *
 */
/*! \var static FILE *my_lcd = NULL
 *  \brief File pointer to the device
 *
 *  The display is accessed as a /dev file (/dev/lcd)
 *
 */
/*! \var static pthread_t mainThread
 *  \brief Main operation thread
 *
 *  This thread reads the line_definition structure and copies the string that will be
 *  showed in the display with the apropiate effects.
 *
 */
/*! \var static pthread_mutex_t safeZone = PTHREAD_MUTEX_INITIALIZER;
 *  \brief Mutex used to sync threads accesing the safeZone
 *
 *  Used to grant unique access to each thread to the safeZone (lcd_buffer and showLine vars)
 *
 */
/*! \var static char execThread = 0
 *  \brief Flag to end mainThread
 *
 *  Detailed description goes here
 *
 */
/*! \var static struct line_definition *showLine[LCD_LINES]
 *  \brief Buffers with the definition of the LCD_LINES
 *
 *  Detailed description goes here
 *
 */
/*! \var static int bInited
 *  \brief
 *
 *  Detailed description goes here
 *
 */
static char lcd_buffer[LCD_LINES][LCD_ROWS+1];
//Copia de la estructura para poder mostrarla cuando llegan comandos externos.
static char lcdBuffer[LCD_LINES][256];
static char staticLcdBuffer[LCD_LINES][256];//5.99M

static pthread_t mainThread;
static pthread_mutex_t safeZone = PTHREAD_MUTEX_INITIALIZER;
static char execThread = 0;
static struct line_definition *showLine[LCD_LINES];
static int skipLine[LCD_LINES];
static int bInited;

// Utilizado para selecci—n mœltiple // 5.99M
static int firstMultipleLine, lastMultipleLine;
static int multipleLineSel = -1;

// Utilizado para bloquear la pantalla;
static int showMessages = 1;// 5.99M

/*! \def SLEEP_TIME
 *  \brief
 *
 *  Detailed description should go here
 *
 */
/*! \def TC
 *  \brief TIME_CORRECTION
 *
 *  Detailed description should go here
 *
 */
//comentado febrero 2013#define SLEEP_TIME   250000
//#define SLEEP_TIME   500000
#define SLEEP_TIME   160366
/*! \var static int waitTimes[10]
 *  \brief waitTime[i] * SLEEP_TIME = usecs
 *
 *  Detailed description goes here
 *
 */
//static int waitTime[10] = { 0,      // 0 s.
//                            1,      // 0,5 s.
//                            0,      // 0 s.
//                            0,      // 0 s.
//                            0,      // 0 s.
//                            0,      // 0 s.
//                            0,      // 0 s.
//                            0,      // 0 s.
//                            2,      // 1 s.
//                            10 };   // 5 s. 
static int waitTime[10] = { 0,      // 0 s.
                            1,      // 0,5 s.
                            0,      // 0 s.
                            0,      // 0 s.
                            0,      // 0 s.
                            0,      // 0 s.
                            0,      // 0 s.
                            0,      // 0 s.
                            0,      // 1 s.
                            0 };   // 5 s. 



#define SPANISH		61 //32 //24
struct 
{
	char specialChar;
	int lcdCode;
	
} spaConvTable[SPANISH] = 
{
	{ 'Á', 'A' }, { 'É', 'E' }, { 'Í', 'I' }, { 'Ó', 'O' }, { 'Ú', 'U' },
	{ 'Ä', 'A' }, { 'Ë', 'E' }, { 'Ï', 'I' }, { 'Ö', 'O' }, { 'Ü', 'U' },
	{ 'À', 'A' }, { 'È', 'E' }, { 'Ì', 'Ì' }, { 'Ò', 'O' }, { 'Ù', 'U' },
	{ 'Ã', 'A' }, { 'Õ', 'O' },
	{ 'Ç', 128 }, { 'ü', 129 }, { 'é', 130 },
	{ 'â', 131 }, { 'ä', 132 }, { 'à', 133 }, { 'å', 134 }, { 'ç', 135 },
	{ 'ê', 136 }, { 'ë', 137 }, { 'è', 138 }, { 'ï', 139 }, { 'î', 140 },
	{ 'ì', 141 }, { 'Ä', 142 }, { 'Å', 143 }, { 'É', 144 }, { 'æ', 145 },
	{ 'Æ', 146 }, { 'ô', 147 }, { 'ö', 148 }, { 'ò', 149 }, { 'û', 150 },
	{ 'ù', 151 }, { 'ÿ', 152 }, { 'Ö', 153 }, { 'Ü', 154 }, { 'ñ', 155 },
	{ 'Ñ', 156 }, { '¿', 159 },
	{ 'á', 160 }, { 'í', 161 }, { 'ó', 162 }, { 'ú', 163 }, { '¡', 169 },
	{ 'ã', 171 }, { 'õ', 173 }
};

struct 
{
	char specialChar;
	int lcdCode;
	
}utf8ConvTable[SPANISH] = 
{
	/*{ 'Á', 0xC396 }, { 'É', 0xC39C }, { 'Í', 0xC380 }, { 'Ó', 0xC3B3 }, { 'Ú', 0xC38C },
	{ 'Ä', 0xC392 }, { 'Ë', 0xC399 }, { 'Ï', 0xC383 }, { 'Ö', 0xC395 }, { 'Ü', 0xC387 },
	{ 'À', 0xC3BC }, { 'È', 0xC3A9 }, { 'Ì', 0xC3A2 }, { 'Ò', 0xC3A4 }, { 'Ù', 0xC3A0 },
	{ 'Ã', 0xC3A5 }, { 'Õ', 0xC3A7 },
	{ 'Ç', 0xC3AA }, { 'ü', 0xC3AB }, { 'é', 0xC3A8 },
	{ 'â', 0xC3AF }, { 'ä', 0xC3AE }, { 'à', 0xC3AC }, { 'å', 0xC384 }, { 'ç', 0xC385 },
	{ 'ê', 0xC389 }, { 'ë', 0xC3A6 }, { 'è', 0xC386 }, { 'ï', 0xC3B4 }, { 'î', 0xC3B6 },
	{ 'ì', 0xC3B2 }, { 'Ä', 0xC3BB }, { 'Å', 0xC3B9 }, { 'É', 0xC3BF }, { 'æ', 0xC396 },
	{ 'Æ', 0xC39C }, { 'ô', 0xC3B1 }, { 'ö', 0xC391 }, { 'ò', 0xC2BF }, { 'û',0xC3A1  },
	{ 'ù', 0xC3AD }, { 'ÿ', 0xC3B3 }, { 'Ö', 0xC3BA }, { 'Ü', 0xC2A1 }, { 'ñ', 0xC3A3 },
	{ 'Ñ', 0xC3B5 }, { '¿', 0xC2BF },
	{ 'á', 0xC3A1 }, { 'í', 0xC3AD }, { 'ó', 0xC3B3 }, { 'ú', 0xC3BA }, { '¡', 0xC2A1 },
	{ 'ã', 0xC3A3 }, { 'õ', 0xC3B0 }*/

	{ 'Á', 0xC381 }, { 'É', 0xC389},  { 'Í', 0xC38D }, { 'Ó', 0xC393 }, { 'Ú', 0xC39A },
	{ 'Ä', 0xC384 }, { 'Ë', 0xC38B }, { 'Ï', 0xC38F }, { 'Ö', 0xC396 }, { 'Ü', 0xC39C },
	{ 'À', 0xC380 }, { 'È', 0xC388 }, { 'Ì', 0xC38C }, { 'Ò', 0xC392 }, { 'Ù', 0xC399 },
    { 'Â', 0xC382 }, { 'Ê', 0xC38A }, { 'Î', 0xC38E }, { 'Ô', 0xC394 }, { 'Û', 0xC39B },
	{ 'Ã', 0xC383 }, { 'Õ', 0xC395 }, { 'Ç', 0xC387 }, { 'ü', 0xC3BC }, { 'é', 0xC3A9 },
	{ 'â', 0xC3A2 }, { 'ä', 0xC3A4 }, { 'à', 0xC3A0 }, { 'å', 0xC3A5 }, { 'ç', 0xC3A7 },
	{ 'ê', 0xC3AA }, { 'ë', 0xC3AB }, { 'è', 0xC3A8 }, { 'ï', 0xC3AF }, { 'î', 0xC3AE },
	{ 'ì', 0xC3AC }, { 'Ä', 0xC384 }, { 'Å', 0xC385 }, { 'É', 0xC389 }, { 'æ', 0xC3A6 },
	{ 'Æ', 0xC386 }, { 'ô', 0xC3B4 }, { 'ö', 0xC3B6 }, { 'ò', 0xC3B2 }, { 'û', 0xC3BB },
	{ 'ù', 0xC3B9 }, { 'ÿ', 0xC3BF }, { 'Ö', 0xC396 }, { 'Ü', 0xC39C }, { 'ñ', 0xC3B1 },
	{ 'Ñ', 0xC391},  { '¿', 0xC2BF }, { 'á', 0xC3A1 }, { 'í', 0xC3AD }, { 'ó', 0xC3B3 }, 
	{ 'ú', 0xC3BA }, { '¡', 0xC2A1 }, { 'ã', 0xC3A3 }, { 'õ', 0xC3B5 }, { '´', 0xC2B4 }
};

#define PLAYERCHARS 3

struct{
	char specialChar;
	int lcdCode;
} playerChars[PLAYERCHARS] =
{
	{ SPECIAL_CHAR_PLAY, 0xE296BA },
	{ SPECIAL_CHAR_PAUSE, 0xE285A1 },
	{ SPECIAL_CHAR_STOP, 0xEFBFAD }
};

void convertSpanishChar(char *string)
{
	int i,j;
	
	if (string==NULL) return;
	
	for(i=0;i<strlen(string);i++)
	{
	 for(j=0;j<SPANISH;j++)
	 {
	  if (string[i] == spaConvTable[j].specialChar)
	  {
	   string[i] = spaConvTable[j].lcdCode;
	   break;
	  }
	 }
	}
}			    

char* convertSpaToUTF8(char *string)
{
    int i,j,k,l;
    char *retStr;
    if (string==NULL) return NULL;
    
    //retStr = malloc(strlen(string) * 2);
    //memset(retStr, 0x20, strlen(string) * 2);
    retStr = malloc(82);
    memset(retStr, 0x20, 82);
    k = 0;
    for(i=0;i<strlen(string);i++)
    {
        for(j=0;j<SPANISH;j++)
        {
            if (string[i] == utf8ConvTable[j].specialChar)
            {
                retStr[k] = utf8ConvTable[j].lcdCode >> 8;
                retStr[k+1] = utf8ConvTable[j].lcdCode & 0xFF;
                k++;
                break;
            }
         }
    if(j >= SPANISH){
            for(l=0; l<PLAYERCHARS; l++){
                if(string[i] == playerChars[l].specialChar){
                    retStr[k] = playerChars[l].lcdCode >> 16;
                    retStr[k+1] = (playerChars[l].lcdCode & 0xFF00) >> 8;
                    retStr[k+2] = playerChars[l].lcdCode & 0xFF;
                    k+=2;
                    break;
                }
            }
            if(l >= PLAYERCHARS)
                retStr[k] = string[i];
        }
         k++;
		 //if(k>80) break;
	//printf("src[%d] is 0x%2x\n",i,string[i]);

    }
    //retStr[0] = 0xC3;
    //retStr[1] = 0x96;
    //free(string);
//  retStr[k] = 0;
    return retStr;
}			    

/*! \fn static void *lcdThread(void *args)
 *  \brief Updates the content of the LCD display
 *  \param *args Is unused, must be NULL
 *
 *  This function updates every second the content of the LCD display so the visual
 *  efects are visible.
 */
static void *lcdThread(void *args)
{
  int i;
  time_t rawtime;
  struct tm *my_time;
  char strTime[6], strTime2[21];
  char strDate[11];
  char *tmpStr = NULL;
  char cColon = ':';

  
  // Critical zone beggins here
  TRACE(DEBUG_SHOW, "lcdThread(): Enter the safeZone");
  //printf("LCD\n");

  HYBO_FONT_ATTR f_attr, f_attr2, f_attr3;
   //gris 696969   
  YX_API_LCD_Set_FontAttribute(&f_attr3, 25, 0xFFFFFFFF, 0x00302f2f, FONT_NORMAL, 2);//Blanco
  YX_API_LCD_Set_FontAttribute(&f_attr2, 25, 0x00B1B4B7, 0x00302f2f, FONT_NORMAL, 2);//Gris
  YX_API_LCD_Set_FontAttribute(&f_attr, 25, 0x000183B5, 0x00302f2f, FONT_NORMAL, 2);//Azul
 

  
  pthread_mutex_lock(&safeZone);
  while(execThread)
  {
    TRACE(DEBUG_SHOW, "!\n");

    //for(i = 0; i < LCD_LINES; i++)
	for(i = LCD_LINES-1; i >= 0; i--)
	{
		usleep(50000);
      if(showLine[i])
      {
        // Blink effect is priority :-)
        if(showLine[i]->blink[0] > 0 && !showLine[i]->fields)
          showLine[i]->blink[1]++;
        if(showLine[i]->blink[0] > 0 && showLine[i]->blink[1] > showLine[i]->blink[0])
        {
          if(showLine[i]->blink[1] == showLine[i]->blink[0] * 2)
            showLine[i]->blink[1] = 0;
          memset(lcd_buffer[i], 32, LCD_ROWS);
          lcd_buffer[i][LCD_ROWS] = '\0';
        }
        else
        {
          // Update date and time before anything else O:-)
          TRACE(DEBUG_SHOW, "lcdThread(): Update time\n");
		
          time(&rawtime);
          my_time = localtime(&rawtime);

		  

          if(showLine[i]->time[0] != -1)
          {
            // : time blinks
            // 0 to time_blink[0] : is showed
            // time_blink[0] + 1 to 2*time_blink[0] : is no showed
            /*if(showLine[i]->time_blink[0] != 0)
            {
              showLine[i]->time_blink[1]++;
              cColon = showLine[i]->time_blink[1] <= showLine[i]->time_blink[0] ? ':' : ' ';

              if(showLine[i]->time_blink[1] == showLine[i]->time_blink[0] * 2)
                showLine[i]->time_blink[1] = 0;
            }*/
			 cColon = ':';//Marzo 2013 fijo
			 snprintf(strTime, 6, "%02d%c%02d", my_time->tm_hour, cColon, my_time->tm_min);
            memcpy(&showLine[i]->data[showLine[i]->time[0]], strTime, 5);
          }

		  //// febrero 2013

		  //if(showLine[i]->timeMp3[0] != -1)
    //      {
    //        
			 //if(reprosec == 59)
			 //{
				// reprosec=-1;
				// repromin++;
			 //}
			 //if(repromin == 99)
			 //{
				// repromin=0;
				// reprosec=-1;
			 //}
			 //if(pauseAudioFlag == 0 && pubPlaying == 0)
				//reprosec ++;
    //         cColon = ':';

    //       
    //            showLine[i]->time_blink[1] = 0;
    //     
			 //snprintf(strTime2, 6, "%02d%c%02d",repromin, cColon, reprosec);
    //        memcpy(&showLine[i]->data[showLine[i]->timeMp3[0]], strTime2, 5);
			 // 
		  //}

          if(showLine[i]->date[0] != -1)
          {
         
			  snprintf(strDate, 11, "%02d/%02d/%04d", my_time->tm_mday, my_time->tm_mon + 1, my_time->tm_year + 1900);
            memcpy(&showLine[i]->data[showLine[i]->date[0]], strDate, 10);
          }

          bzero(lcd_buffer[i], LCD_ROWS);

          // Scroll lines
          if(showLine[i]->scroll[0] > 0 && !showLine[i]->fields)
          {
            TRACE(DEBUG_SHOW, "lcdThread(): Line has to scroll\n");
            showLine[i]->scroll[1]--;
            if(showLine[i]->scroll[1] == 0)
            {
              showLine[i]->scroll[1] = showLine[i]->scroll[0];
              if(strlen(showLine[i]->data) > LCD_ROWS)
              {
                // Lines longer than LCD_ROWS
                TRACE(DEBUG_SHOW, "lcdThread(): Line to scroll is longer than LCD_ROWS\n");
                strncpy(lcd_buffer[i], &showLine[i]->data[showLine[i]->firstChar], LCD_ROWS);
                showLine[i]->firstChar += showLine[i]->scroll[2];
                // Right limit reached
                if((strlen(&showLine[i]->data[showLine[i]->firstChar]) <= LCD_ROWS) && (showLine[i]->scroll[2] == 1))
                  showLine[i]->scroll[2] = -1;
                // Left limit reached
                else if(&showLine[i]->data[showLine[i]->firstChar] == showLine[i]->data && showLine[i]->scroll[2] == -1)
                  showLine[i]->scroll[2] = 1;
              }
              else if(strlen(showLine[i]->data) < LCD_ROWS)
              {
                // Lines shorter than LCD_ROWS
                TRACE(DEBUG_SHOW, "lcdThread(): Line to scroll is shorter than LCD_ROWS\n");
                memset(lcd_buffer[i], 32, showLine[i]->firstChar);
                lcd_buffer[i][showLine[i]->firstChar] = '\0';
				/* memset(lcd_buffer[i], 32, LCD_ROWS);
				 lcd_buffer[i][LCD_ROWS] = '\0';*/
                strncat(lcd_buffer[i], showLine[i]->data, LCD_ROWS - showLine[i]->firstChar);
				 //strcpy(lcd_buffer[i],showLine[i]->data);
                showLine[i]->firstChar += showLine[i]->scroll[2];
                // Right limit reached
                if(strlen(showLine[i]->data) + showLine[i]->firstChar == LCD_ROWS && showLine[i]->scroll[2] == 1)
                  showLine[i]->scroll[2] = -1;
                // Left limit reached
                else if(showLine[i]->firstChar == 0 && showLine[i]->scroll[2] == -1)
                  showLine[i]->scroll[2] = 1;
              }
              else
              {
                // Lines' length equals to LCD_ROWS no scroll then
                strncpy(lcd_buffer[i], showLine[i]->data, safeStrLen(showLine[i]->data));
              }
            }
		  }
          // Cycle lines
          else if(showLine[i]->cycle[0] > 0 && !showLine[i]->fields)
          {
            if(safeStrLen(showLine[i]->data) < LCD_ROWS)
            {
              // Lines longer than LCD_ROWS
              TRACE(DEBUG_SHOW, "fill this spaces   ->%s<-\n", showLine[i]->data); 
              tmpStr = showLine[i]->data;
              showLine[i]->data = (char *) malloc(LCD_ROWS + 1);
              memset(showLine[i]->data, 32, LCD_ROWS);
              memcpy(showLine[i]->data, tmpStr, safeStrLen(tmpStr));
              showLine[i]->data[LCD_ROWS] = '\0';
              free(tmpStr);
              TRACE(DEBUG_SHOW, "filled with spaces ->%s<-\n", showLine[i]->data);
            }
            showLine[i]->cycle[1]--;
            if(showLine[i]->cycle[1] == 0)
            {
              showLine[i]->cycle[1] = showLine[i]->cycle[0];
              lcd_buffer[i][0] = '\0';
              strncpy(lcd_buffer[i], &showLine[i]->data[showLine[i]->cycle[2]], LCD_ROWS);
              memcpy(&lcd_buffer[i][safeStrLen(&showLine[i]->data[showLine[i]->cycle[2]])], showLine[i]->data, LCD_ROWS - safeStrLen(lcd_buffer[i]));
              /*showLine[i]->cycle[2]++;
              if(safeStrLen(&showLine[i]->data[showLine[i]->cycle[2]]) == 0)
                showLine[i]->cycle[2] = 0;*/
			  if((skipLine[i] + sizeOnScreen(trim(&showLine[i]->data[showLine[i]->cycle[2]]))) < 320)
                showLine[i]->cycle[2] = 0;
              else
                showLine[i]->cycle[2]++;
            }
          }
          // There are input fields
          else if(showLine[i]->fields)
          {
            TRACE(DEBUG_SHOW, "lcdThread(): Line(%d) has input fields\n", i);
            showLine[i]->fields->nBlink[1]++;
            if(showLine[i]->fields->nBlink[1] >= showLine[i]->fields->nBlink[0] && showLine[i]->fields->nBlink[1] < showLine[i]->fields->nBlink[0] * 2)
              // Show real char
              showLine[i]->data[showLine[i]->fields->nPos] = showLine[i]->fields->actChar;
            else
              // Show blink char
              showLine[i]->data[showLine[i]->fields->nPos] = showLine[i]->fields->blkChar;

            if(showLine[i]->fields->nBlink[1] >= showLine[i]->fields->nBlink[0] * 2)
              showLine[i]->fields->nBlink[1] = 0;
			/*memset(lcd_buffer[i], 32, LCD_ROWS);
				 lcd_buffer[i][LCD_ROWS] = '\0';*/
            strncpy(lcd_buffer[i], showLine[i]->data, LCD_ROWS);
          }
          else
          {
            strncpy(lcd_buffer[i], showLine[i]->data, LCD_ROWS);
          }

          // Multiple lines
          if(showLine[i]->time2NewLine[0] > 0)
          {
            TRACE(DEBUG_SHOW, "lcdThread(): Line(%d) %d, %d\n", i, showLine[i]->time2NewLine[0], showLine[i]->time2NewLine[1]);
            showLine[i]->time2NewLine[1]--;
            if(showLine[i]->time2NewLine[1] == 0)
            {
              showLine[i]->time2NewLine[1] = showLine[i]->time2NewLine[0];
              showLine[i]->firstChar = 0;
              showLine[i] = showLine[i]->next;
            }
          }
          else
          {
            TRACE(DEBUG_SHOW, "lcdThread(): Fixed line won't change\n");
          }
        }
      }
      else
      {
        memset(lcd_buffer[i], 32, LCD_ROWS);
        lcd_buffer[i][LCD_ROWS] = '\0';
      }

#ifdef YUXING
    pthread_mutex_unlock(&safeZone);//Mejora retardo  
	  /*HYBO_FONT_ATTR f_attr;
      
	  YX_API_LCD_Set_FontAttribute(&f_attr, 25, 0xFFFFFFFF, 0x000183B5, FONT_NORMAL, 2);*/
	  
	  
	  char *tmpChar = convertSpaToUTF8(lcd_buffer[i]); 
      strncpy(lcd_buffer[i], tmpChar, 40);
	  lcd_buffer[i][40]='\0';
		//YX_API_LCD_Clear_Area (0,i * 30,320,240,0x00000000);v
	  // 5.99M
        if(multipleLineSel!=-1 && i>=firstMultipleLine && i<=lastMultipleLine){
            if(i==multipleLineSel)
			{
                //YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr);
				YX_API_LCD_Write_String(0, i * 30, 320, lcd_buffer[i], 40, f_attr);
			}
            else
			{
                //YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr2);
				YX_API_LCD_Write_String(0, i * 30, 320, lcd_buffer[i], 40, f_attr2);
			}
        }
        /*else if(multipleLineSel!=-1 && (i==6 || i==7)){
            YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr3);
        }*/
      else{
	  if (i==0 || i==5 || i==6)
	  {
		//5.99M 
		if (modeLCD)
		{
			
			YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr2);
			
		}
		else
		{
			YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr);
		}
		
	  }
	  if(i==3 || i==4)
	  {
		  if (modeLCD)
		  {//5.99M
			
			  if (i==4)
			  {
				 YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr2);
			  }
			  else
				  YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr);
			
		  }
		  else
		  {
			YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr2);
		  }
	  }
	  if (i==1 || i==2)
	  {
		if (modeLCD && i==2)
		  {//5.99M
			
			YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr);
			
		  }
		 else
		YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr2);
	  }
	  else if (i==7)
	  {
		
		if (modeVOL == 1)
		{
			YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr);
			modeVOL = 0;

		}
		 if (modeLCD)
		  {//5.99M
			
			YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr);
			
		  }
		 else
			YX_API_LCD_Write_String(skipLine[i], i * 30, 320-skipLine[i], lcd_buffer[i], 40, f_attr3);
	  }
	  }
     free(tmpChar);
	 pthread_mutex_lock(&safeZone);
#endif

	}

    // Critical zone ends here
    TRACE(DEBUG_SHOW, "lcdThread(): Leave the safeZone");
    pthread_mutex_unlock(&safeZone);
    TRACE(DEBUG_SHOW, "!\n");
    TRACE(DEBUG_SHOW, "lcdThread(): Zzzzz");
    usleep(SLEEP_TIME);
	// printf("LCD1\n"); 
    TRACE(DEBUG_SHOW, "!\n");
    TRACE(DEBUG_SHOW, "lcdThread(): Enter the safeZone");
    pthread_mutex_lock(&safeZone);
    TRACE(DEBUG_SHOW, "!\n");
  }
  TRACE(DEBUG_SHOW, "lcdThread(): Leave the safeZone");
  pthread_mutex_unlock(&safeZone);
  TRACE(DEBUG_SHOW, "!\n");
  
  TRACE(DEBUG_SHOW, "lcdThread(): Thread ends\n");
  pthread_exit(NULL);
  return 0;
}

/*! \fn static int deleteFields(struct input_field **oldField)
 *  \brief Deletes every input field in a struc line_definition
 *  \param **oldField Pointer to the linked list to be deleted
 *
 *  Detailed description goes here
 *
 */
static int deleteFields(struct input_field **oldField)
{
  struct input_field *tmpField = NULL;
  struct input_field *delField = NULL;
  struct input_field *fstField = NULL;
  
  tmpField = *oldField;
  if(tmpField)
  {
    fstField = delField = tmpField;
    tmpField = tmpField->next;
    TRACE(DEBUG_SHOW, "deleteField(): This node must be deleted ->%d<-\n", delField->nPos);
    free(delField);
    while(tmpField != fstField)
    {
      delField = tmpField;
      tmpField = tmpField->next;
      TRACE(DEBUG_SHOW, "deleteField(): This node must be deletes ->%d<-\n", delField->nPos);
      free(delField);
    }
    *oldField = NULL;
  }
  return 0;
}

/*! \fn static int deleteLine(struct line_definition **oldLine)
 *  \brief Deletes a whole struct line_definition
 *  \param **oldLine Pointer to the struct line_definition to be deleted
 *
 *  Detailed description goes here
 *
 */
static int deleteLine(struct line_definition **oldLine)
{
  struct line_definition *tmpLine = NULL;
  struct line_definition *delLine = NULL;
  struct line_definition *fstLine = NULL;
  
  tmpLine = *oldLine;
  if(tmpLine)
  {
    fstLine = delLine = tmpLine;
    tmpLine = tmpLine->next;
    TRACE(DEBUG_SHOW, "deleteLine(): This node must be deleted ->%s<-\n", delLine->data);
    deleteFields(&delLine->fields);
    free(delLine->data);
    free(delLine);
    while(tmpLine != fstLine)
    {
      delLine = tmpLine;
      tmpLine = tmpLine->next;
      TRACE(DEBUG_SHOW, "deleteLine(): This node must be deleted ->%s<-\n", delLine->data);
      deleteFields(&delLine->fields);
      free(delLine->data);
      free(delLine);
    }
    *oldLine = NULL;
  }
  return 0;
}

/*! \fn int init_lcd(char *strDevice)
 *  \brief Initializes the LCD display
 *  \param *strDevice Device (file) to be used
 *
 *  This function opens strDevice in order to use the LCD display.
 *
 *  The bufferes are also flushed.
 *
 *  The function return code:
 *    - 0 in case of success
 *    - -1 strDevice could not be open
 *
 */
int init_lcd(char *strDevice)
{
  int i, j;

  for(i = 0; i < LCD_LINES; i++)
  {
    //line_buffer[i] = NULL;
    showLine[i] = NULL;
    for(j = 0; j < LCD_ROWS; j++)
      lcd_buffer[i][j] = '\0';
  }


#ifdef YUXING
  int s32Ret=0;

  /* initialize LCD */
  s32Ret = YX_API_LCD_Init();
  if (0 != s32Ret)
  {
      printf("%s: %d ErrorCode=0x%x\n", __FILE__, __LINE__, s32Ret);
      return s32Ret;
  }
  YX_API_LCD_Set_Display(1);

  s32Ret = YX_API_FRP_Init();
  if (HI_SUCCESS != s32Ret)
  {
      printf("%s: %d ErrorCode=0x%x\n", __FILE__, __LINE__, s32Ret);
      return s32Ret;
  }
  char* buf = calloc(1, 500 * 500 * 2);
  
  memset(buf, 0xFF, sizeof(buf));
  YX_API_LCD_Display_Graphics(0, 0, 320, 240,(unsigned short *)buf, 320);
  
  sleep(1);

  ys_audio_module_init();
#ifndef HYBROAD /*Comentado para pruebas software decoder*/

  if( YX_API_FRP_Init() != 0 )
    return -1;
  for(i = 0; i < LCD_LINES; i++)
    YX_API_LCD_Set_Scroll(i, false);
  YX_API_LCD_Set_Display(true);
#endif
#endif


  execThread = -1;
  pthread_create(&mainThread, NULL, lcdThread, NULL);

  bInited = -1;

  return 0;
}

/*! \fn static int killProcessByPIDFile(char *strPIDFile)
 *  \brief Kills a process by its PID file
 *  \param strPIDFile File with the process' PID to kill
 *
 *  If the strPIDFile exists...
 *
 *  Return values:
 *    - 0 Kill succeeded 
 *    - >0 Kill failed
 *    - -1 strPIDFile does not exists
 *
 */
int killProcessByPIDFile(char *strPIDFile)
{
  FILE *fpPID;
  int nPid;
  int retVal;

  if((fpPID = fopen(strPIDFile, "r")))
  {
    fscanf(fpPID, "%d", &nPid);
    fclose(fpPID);
    retVal = kill(nPid, 15);
  }
  else
    retVal = -1;

  return retVal;
}

/*! \fn int uninit_lcd()
 *  \brief Uninitializes the LCD display
 *
 *  This function closes my_lcd and flushes all the buffers
 */
int uninit_lcd()
{
  int i, j;

  killProcessByPIDFile(DHCP_PID_FILE);
  
  pthread_mutex_lock(&safeZone);
  bInited = 0;
  pthread_mutex_unlock(&safeZone);
  
 // printf("YX_API_LCD_Close_Module \n");
  if(bInited)
  {


    TRACE(DEBUG_SHOW, "uninit_lcd(): Signal thread to exit\n");
    pthread_mutex_lock(&safeZone);
    execThread = 0;
    pthread_mutex_unlock(&safeZone);

    TRACE(DEBUG_SHOW, "uninit_lcd(): Wait for thread to exit\n");
    pthread_join(mainThread, NULL);

    TRACE(DEBUG_SHOW, "uninit_lcd(): Destroy mutex\n");
    pthread_mutex_destroy(&safeZone);

    TRACE(DEBUG_SHOW, "uninit_lcd(): Delete showLine array\n");
    for(i = 0; i < LCD_LINES; i++)
    {
      TRACE(DEBUG_SHOW, "uninit_lcd(): Delete line >%s<\n", showLine[i]->data);
      if(showLine[i])
        deleteLine(&showLine[i]);

      for(j = 0; j < LCD_ROWS; j++)
        lcd_buffer[i][j] = '\0';
    }
	
  
    TRACE(DEBUG_SHOW, "uninit_lcd(): Exit, everything is gonna be ok\n");
  }
  return 0;
}

/*! \fn static int addNewLine(struct line_definition **actLine, char *strChunks[], struct line_definition *newLine, int *actualLine, int nAlign, int nCenter)
 *  \brief Adds a new line to a existing struct line_definition
 *  \param **actLine Pointer to the struct line_definition where is line will be added
 *  \param *strChunks[] Pointer to the array where the strings are located
 *  \param *newLine Pointer to the struct line_definition that will be added to actLine
 *  \param *actualLine Pointer to the line counter
 *  \param nAlign String chunks in use
 *  \param nCenter Center flag
 *
 *  A new node will be created and linked to the actLine structure, there strChunks will be copied with the apropiate
 *  transformations (center, right align, etc.) and other params will be read from newLine.
 *
 *  If *actLine == NULL a new struct line_definition is created.
 */
static int addNewLine(struct line_definition **actLine, char *strChunks[], struct line_definition *newLine, int *actualLine, int nAlign, int nCenter)
{
  struct line_definition *tmpLine = NULL;
  struct input_field *ini = NULL, *fin = NULL;
  int nSpaces = 0;
  int nTimeOffset = 0;
  int nDateOffset = 0;
  
  tmpLine = *actLine;

  if(!tmpLine)
  {
    // Create 1st node
    *actLine = (struct line_definition*) malloc(sizeof(struct line_definition));
    tmpLine = *actLine;
  }
  else
  {
    tmpLine->next = (struct line_definition*) malloc(sizeof(struct line_definition));
    tmpLine = tmpLine->next;
  }
  
  tmpLine->lines              = 0;
  tmpLine->line               = *actualLine;
  tmpLine->time2NewLine[0]    = newLine->time2NewLine[0];
  tmpLine->time2NewLine[1]    = newLine->time2NewLine[1];
  tmpLine->time2RefreshLine   = newLine->time2RefreshLine;
  tmpLine->blink[0]           = newLine->blink[0];
  tmpLine->blink[1]           = newLine->blink[1];
  tmpLine->scroll[0]          = newLine->scroll[0];
  tmpLine->scroll[1]          = newLine->scroll[1];
  tmpLine->scroll[2]          = newLine->scroll[2];
  tmpLine->cycle[0]           = newLine->cycle[0];
  tmpLine->cycle[1]           = newLine->cycle[1];
  tmpLine->cycle[2]           = newLine->cycle[2];
  tmpLine->time_blink[0]      = newLine->time_blink[0];
  tmpLine->time_blink[1]      = newLine->time_blink[1];
  tmpLine->date[0]            = newLine->date[0];
  tmpLine->date[1]            = newLine->date[1];
  tmpLine->time[0]            = newLine->time[0];
  tmpLine->time[1]            = newLine->time[1];
  tmpLine->fields             = newLine->fields;
  tmpLine->data               = NULL;
  tmpLine->firstChar          = newLine->firstChar;
  tmpLine->next               = NULL;

  //tmpLine->timeMp3[0]            = newLine->timeMp3[0];
  //tmpLine->timeMp3[1]            = newLine->timeMp3[1];//febrero 2013
#ifdef YUXING
  *actualLine++;///Esta linea da un warning para NetGem, y el valor calculado no se usa
#endif
  *actLine = tmpLine;

  // Alignment corrections should be done here O:-)
  if(nCenter && strlen(strChunks[0]) < LCD_ROWS)
  {
    // Center alignment
    nSpaces = (LCD_ROWS - strlen(strChunks[0])) / 2;
    tmpLine->data = (char *) malloc(nSpaces + safeStrLen(strChunks[0]) + 1);
    memset(tmpLine->data, 32, nSpaces);
    tmpLine->data[nSpaces] = '\0';
    strncat(tmpLine->data, strChunks[0], safeStrLen(strChunks[0]));
    tmpLine->data[nSpaces + safeStrLen(strChunks[0])] = '\0';
    nCenter = 0;
    // Date / time pointer correction
    if(tmpLine->time[0] != -1)
      tmpLine->time[0] += nSpaces;
    if(tmpLine->date[0] != -1)
      tmpLine->date[0] += nSpaces;

	////febrero 2013
	// if(tmpLine->timeMp3[0] != -1)
 //     tmpLine->timeMp3[0] += nSpaces;
 //   if(tmpLine->date[0] != -1)
 //     tmpLine->date[0] += nSpaces;

    // Input fields corrections
    if(tmpLine->fields)
    {
      ini = fin = tmpLine->fields;
      ini->nPos += nSpaces;
      ini = ini->next;
      while(ini != fin)
      {
        ini->nPos += nSpaces;
        ini = ini->next;
      }
    }
  }
  else if(nAlign == 1 && (safeStrLen(strChunks[0]) + safeStrLen(strChunks[1]) < LCD_ROWS))
  {
    // Right alignment
    nSpaces = LCD_ROWS - safeStrLen(strChunks[0]) - safeStrLen(strChunks[1]);
    tmpLine->data = (char *) malloc(LCD_ROWS + 1);
    bzero(tmpLine->data, LCD_ROWS);
    strncpy(tmpLine->data, strChunks[0], safeStrLen(strChunks[0]));
    memset(&tmpLine->data[safeStrLen(tmpLine->data)], 32, nSpaces);
    strncat(tmpLine->data, strChunks[1], safeStrLen(strChunks[1]));
    nAlign = 0;

    // Date / time pointer correction
    if(tmpLine->time[1] != -1)
      tmpLine->time[0] = safeStrLen(strChunks[0]) + nSpaces + tmpLine->time[1];
    if(tmpLine->date[1] != -1)
      tmpLine->date[0] = safeStrLen(strChunks[0]) + nSpaces + tmpLine->date[1];
////febrero 2013
//	 if(tmpLine->timeMp3[1] != -1)
//      tmpLine->timeMp3[0] = safeStrLen(strChunks[0]) + nSpaces + tmpLine->timeMp3[1];
   

    // Input fields corrections
    if(tmpLine->fields)
    {
      ini = fin = tmpLine->fields;
      if(ini->nChunk == 1)
        ini->nPos += safeStrLen(strChunks[0]) + nSpaces;
      ini = ini->next;
      while(ini != fin)
      {
        if(ini->nChunk == 1)
          ini->nPos += safeStrLen(strChunks[0]) + nSpaces;
        ini = ini->next;
      }
    }
  }
  else
  {
    tmpLine->data = (char *) malloc(safeStrLen(strChunks[0]) + safeStrLen(strChunks[1]) + 1);
    strncpy(tmpLine->data, strChunks[0], safeStrLen(strChunks[0]));
    tmpLine->data[safeStrLen(strChunks[0])] = '\0';
    strncat(tmpLine->data, strChunks[1], safeStrLen(strChunks[1]));

    // Date / time pointer correction
    if(tmpLine->time[1] != -1)
      tmpLine->time[0] = tmpLine->time[1];

	////febrero 2013
	//if(tmpLine->timeMp3[1] != -1)
 //     tmpLine->timeMp3[0] = tmpLine->timeMp3[1];

    if(tmpLine->date[1] != -1)
      tmpLine->date[0] = tmpLine->date[1];
  }
  
  nTimeOffset = nDateOffset = 0;
  if(strChunks[0]) free(strChunks[0]);
  if(strChunks[1]) free(strChunks[1]);
  strChunks[0] = strChunks[1] = NULL;

  TRACE(DEBUG_SHOW, "addNewLine(): ->%s<-\n", tmpLine->data);
  return 0;
}

/*! \fn static int append2Str(char **dst, char *str)
 *  \brief Appends one string to another
 *  \param **dst Pointer to the destination string
 *  \param *str Pointer to the string that will be appended
 *
 *  This function copies the *str string at the end of **dst string
 *
 *  New memory is allocated for **dst
 *
 */
static int append2Str(char **dst, char *str)
{
  char *strTemp = NULL;

  if(strlen(str) > 0)
  {
    if(*dst == NULL)
    {
      *dst = (char *) malloc(strlen(str) + 1);
      strncpy(*dst, str, strlen(str));
      (*dst)[strlen(str)] = '\0';
    }
    else
    {
      strTemp = *dst;
      *dst = (char *) malloc(strlen(str) + strlen(strTemp) + 1);
      strncpy(*dst, strTemp, strlen(strTemp));
      (*dst)[strlen(strTemp)] = '\0';
      strncat(*dst, str, strlen(str));
      free(strTemp);
    }
  }

  return 0;
}

/*! \fn static int getLine(int line, char *str, int len)
 *  \brief Copies the content of the struct line_definition[line]->data into *str
 *  \param line Line to be copied
 *  \param *str Pointer to a buffer
 *  \param len Length of the *str buffer
 *
 *  This function does not alloc memory
 *
 */
static int getLine(int line, char *str, int len)
{
  if(showLine[line])
  {
    // Critical zone beggins here
    pthread_mutex_lock(&safeZone);
    // Restore actual char (just-in-case is blinking)
    if(showLine[line]->fields) {
      showLine[line]->data[showLine[line]->fields->nPos] = showLine[line]->fields->actChar;
    }
      strncpy(str, showLine[line]->data, MIN(safeStrLen(showLine[line]->data), len));
      str[MIN(safeStrLen(showLine[line]->data), len)] = '\0';
      //strncpy(str, showLine[line]->data, MIN(safeStrLen(showLine[line]->data), 40));
      //str[40] = '\0';
    // Critical zone ends here
    pthread_mutex_unlock(&safeZone);
  }
  
  return safeStrLen(showLine[line]->data);
}

/*! \fn static int changeInputField(int line, char op)
 *  \brief Updates the state of the current inputfield
 *  \param line Line of the active input_field to be altered
 *  \param op Operation
 *
 *  Possible values for op are:
 *    - 'n' Selects the next input field
 *    - 'p' Selects the previus input field
 *    - 'd' Selects the next char of the current input field
 *    - 'u' Selects the previus char of the current input field
 */
static int changeInputField(int line, char op)
{
  int retVal = 0;

  if(showLine[line])
  {
    if(line >= 0 && line <= LCD_LINES && showLine[line]->fields)
    {
      // Critical zone beggins here
      pthread_mutex_lock(&safeZone);
      // Restore actual char (just-in-case is blinking)
      showLine[line]->data[showLine[line]->fields->nPos] = showLine[line]->fields->actChar;
      switch(op)
      {	
        case 'n':
          showLine[line]->fields = showLine[line]->fields->next;
          break;
        case 'p':
          showLine[line]->fields = showLine[line]->fields->prev;
          break;
        case 'd':
          if(showLine[line]->fields->strOptions)
          {
            // Multiple options
            showLine[line]->fields->nOption++;
            if(showLine[line]->fields->nOption >= safeStrLen(showLine[line]->fields->strOptions)) {
              showLine[line]->fields->nOption = 0;
            }
            showLine[line]->fields->actChar = showLine[line]->fields->strOptions[showLine[line]->fields->nOption];
          }
          else
          {
            // Range select
            showLine[line]->fields->actChar++;
            if(showLine[line]->fields->actChar > showLine[line]->fields->maxChar)
              showLine[line]->fields->actChar = showLine[line]->fields->minChar;
            }
          break;
        case 'u':
          if(showLine[line]->fields->strOptions)
          {
            // Multiple options
            showLine[line]->fields->nOption--;
            if(showLine[line]->fields->nOption < 0) {
              showLine[line]->fields->nOption = safeStrLen(showLine[line]->fields->strOptions) - 1;
            }
            showLine[line]->fields->actChar = showLine[line]->fields->strOptions[showLine[line]->fields->nOption];
          }
          else
          {
            // Range select
            showLine[line]->fields->actChar--;
            if(showLine[line]->fields->actChar < showLine[line]->fields->minChar) {
              showLine[line]->fields->actChar = showLine[line]->fields->maxChar;
            }
          }
          break;
        default:
          retVal = -1;
          break;
      }
      // Critical zone ends here
      pthread_mutex_unlock(&safeZone);
    }
    else retVal = -1;
  }

  return retVal;
}

/*! \fn static int initLine(struct line_definition *newLine)
 *  \brief Set initial values for a struct line_definition
 *  \param *newLine Pointer to the structure to be initializated
 *
 *  Detailed description goes here
 *
 */
static int initLine(struct line_definition *newLine)
{
  newLine->lines             = 0;
  newLine->line              = 0;
  newLine->time2NewLine[0]   = 0;
  newLine->time2NewLine[1]   = 0;
  newLine->time2RefreshLine  = 0;
  newLine->blink[0]          = 0;
  newLine->blink[1]          = 0;
  newLine->scroll[0]         = 0;
  newLine->scroll[1]         = 0;
  newLine->scroll[2]         = 0;
  newLine->cycle[0]          = 0;
  newLine->cycle[1]          = 0;
  newLine->cycle[2]          = 0;
  newLine->time_blink[0]     = 0;
  newLine->time_blink[1]     = 0;
  newLine->date[0]           = -1;
  newLine->date[1]           = -1;
  newLine->time[0]           = -1;
  newLine->time[1]           = -1;
  newLine->fields            = NULL;
  newLine->data              = NULL;
  newLine->firstChar         = 0;
  newLine->next              = NULL;

  //  newLine->timeMp3[0]           = -1;//febrero 2013
  //newLine->timeMp3[1]           = -1;

  return 0;
}

/*! \fn int setline(int line, char *str)
 *  \brief Sets the line buffer with a string
 *  \param line Line to be updated
 *  \param *str Formated string
 *
 *  This funcion creates one struct line_definition per line and fills the fields
 *  reading the formated string.
 *  
 *  This funcion allocs memory for each string.
 *
 *  The following escape secuences are available:
 *    - %%d Insert date (10 chars long ##/##/####)
 *    - %%t[%%delay] Insert time (5 chars long ##:##)
 *    - %%r Right text alignment
 *    - %%c Center text alignment
 *    - %%l[%%delay] Line separator
 *    - %%b[%%delay] Makes the whole line blink
 *    - %%s[%%delay] Makes the whole line scroll left to right
 *    - %%y[%%delay] Makes the whole line cycle arround the display
 *    - %%%% Intert %% character
 *    - %%i[1stval][minval][maxval][bchar] Inserts an input field, all fields mandatories
 *    - %%h[val1][val2][bchar] Choose beetween val1 and val2
 *
 *  Right alignment can be found only once in any part of the text
 *
 *  "%rHello World!" produces:
 *  <table border="0">
 *    <tr><td>01234567890123456789</td></tr>
 *    <tr><td align="right">Hello World!</td></tr>
 *  </table>
 *
 *  And "Hello%rWorld!" produces:
 *  <table border="0">
 *    <tr><td colspan="2">01234567890123456789</td></tr>
 *    <tr><td>Hello</td><td align="right">World!</td></tr>
 *  </table>
 *
 *  \note delay is the number of deci-seconds stored in waitTime[delay]
 *
 *  \note Center alignment must be set before any text
 *
 *  \note By default left alignment is considered
 *
 *  \note If the line is longer than LCD_ROWS %%r nor %%c has any effect,
 *  and the line won't be visible unless %%s is set.
 *
 *  \note Blink delays (%%b and %%t) are simetric
 *
 *  \note Only one %%c xor %%r is allowed per line.
 *
 *  \note Only one %%t or %%d is allowed per line.
 *
 *  \note If at least one %%i is present in the line other %%l, %%b, %%s and %%y are ignored
 */

//5.99M
int setline(int line, char *str){// 5.99J
    if(line==7)
        TRACE(DEBUG_CRITICAL,"SETLINE: %d - %s - %d\n", line, str, strlen(str));
    
    setLCD(str, line);
    
    if(showMessages)
        return forceSetline(line, str);
    return 0;
}
int forceSetline(int line, char *str)// 5.99M
{
  char *tmpChar = NULL;
  struct line_definition *tmpLine = NULL;
  struct line_definition newLine;
  struct input_field *tmpField = NULL;
  char *p1 = NULL;
  char *p2 = NULL;
  char *p3 = NULL;
  char shortStr[2] = {'\0', '\0'};
  int actualLine = 0;
  char operation = '\0';
  char prevOp = '\0';
  char strAppended = 0;
  char *strChunks[2] = {NULL, NULL};
  int nAlign = 0;
  int nCenter = 0;
  
  // Critical zone beggins here
  pthread_mutex_lock(&safeZone);

  TRACE(DEBUG_SHOW, "setline(): ->\"%s\"<- Set this line\n", str);

  /*
  if(!(line_buffer[line] = (char *) malloc(strlen(str) + 1)))
  {
    TRACE(DEBUG_ERROR, "setline(): Error allocating memory :-(\n");
    return 1;
  }
  */

  skipLine[line] = 0;

  if(strlen(str) > 0)
  {
    if(showLine[line])
    {
      // Delete previous line :-)
      TRACE(DEBUG_SHOW, "setline(): Delete previous line\n");
      deleteLine(&showLine[line]);
    }
    //strncpy(line_buffer[line], str, strlen(str));
    
    if(!(tmpChar = (char *) malloc(strlen(str) + 1)))
      TRACE(DEBUG_ERROR, "setline(): Error allocating memory :-(\n");
    strncpy(tmpChar, str, strlen(str));
    tmpChar[strlen(str)] = '\0';

	    
    p1 = p2 = tmpChar;
    p3 = &tmpChar[strlen(tmpChar)];
    initLine(&newLine);
	
    while(p1 <= p3)
    {
    	while(p2[0] != '%' &&  p2[0] != '\0' && p1 <= p3 && operation != 'i' && operation != 'h') p2++;
      if(operation != 'i' && operation != 'h')
      {
        p2[0] = '\0';
        p2++;
      }
      // Token found!
      // p1 points to the previous part of the string
      // p2 points to next character after the token or is outside of the string
      if(p2 > p3)
      {
        TRACE(DEBUG_SHOW, "setline(): End of string\n");
      }
      else
      {
        TRACE(DEBUG_SHOW, "setline(): %%%c found\n", *p2);
      }
      	
      switch(operation)
      {
        case 'l':   // New line...
          TRACE(DEBUG_SHOW, "setline(): Operation = New line (%%l)\n");
          if(!showLine[line])
          {
            addNewLine(&showLine[line], strChunks, &newLine, &actualLine, nAlign, nCenter);
            initLine(&newLine);
            tmpLine = showLine[line];
            tmpLine->next = showLine[line];
          }
          else
          {
            addNewLine(&tmpLine, strChunks, &newLine, &actualLine, nAlign, nCenter);
            initLine(&newLine);
            tmpLine->next = showLine[line];
          }
          break;
        case '%':   // Insert % character
          TRACE(DEBUG_SHOW, "setline(): Operation = Insert %% (%%%%)\n");
          append2Str(&strChunks[nAlign], "%");
          break;
        case 'd':   // Insert date
          TRACE(DEBUG_SHOW, "setline(): Operation = Insert date (%%d)\n");
          newLine.date[nAlign] = safeStrLen(strChunks[nAlign]);
          append2Str(&strChunks[nAlign], "##/##/####");
          break;
        case 't':   // Insert time
          TRACE(DEBUG_SHOW, "setline(): Operation = Insert time (%%t)\n");
          newLine.time[nAlign] = safeStrLen(strChunks[nAlign]);
          append2Str(&strChunks[nAlign], "##:##");
          break;
		  ////febrero 2013
		  //case 'p':   // Insert time
    //      TRACE(DEBUG_SHOW, "setline(): Operation = Insert time (%%p)\n");
    //      newLine.timeMp3[nAlign] = safeStrLen(strChunks[nAlign]);
    //      append2Str(&strChunks[nAlign], "##:##");
    //      break;
        case 'r':   // Align to the right
          TRACE(DEBUG_SHOW, "setline(): Operation = set align-to-right flag (%%r)\n");
          nAlign = 1;
          break;
        case 'c':   // Center
          TRACE(DEBUG_SHOW, "setline(): Operation = set center flag (%%c)\n");
          nCenter = -1;
          break;
        case 'b':   // Set blink flag
          TRACE(DEBUG_SHOW, "setline(): Operation = set blink flag (%%b)\n");
          newLine.blink[0] = 0;//febrero 2013 DEFAULT_TIME;
          newLine.blink[1] = 0;
          break;
        case 's':   // Set scroll flag
          TRACE(DEBUG_SHOW, "setline(): Operation = set scroll flag (%%s)\n");
          newLine.scroll[0] = newLine.scroll[1] = DEFAULT_TIME;
          newLine.scroll[2] = 1;
          break;
        case 'y':   // Set cycle flag
          TRACE(DEBUG_SHOW, "setline(): Operation = set cycle flag (%%y)\n");
          newLine.cycle[0] = newLine.cycle[1] = DEFAULT_TIME;
          break;
        case 'i':   // Input field
          TRACE(DEBUG_SHOW, "setline(): Operation = input field (%%i)\n");
          if(!newLine.fields)
          {
            newLine.fields = (struct input_field *) malloc(sizeof(struct input_field));
            tmpField = newLine.fields;
            tmpField->next = tmpField->prev = tmpField;
          }
          else
          {
            tmpField->next = (struct input_field *) malloc(sizeof(struct input_field));
            tmpField->next->prev = tmpField;
            tmpField->next->next = newLine.fields;
            tmpField = tmpField->next;
            newLine.fields->prev = tmpField;
          }
          tmpField->nPos        = safeStrLen(strChunks[nAlign]);
          tmpField->nChunk      = nAlign;
          tmpField->nBlink[0]   = 1;
          tmpField->nBlink[1]   = 0;
          tmpField->actChar     = p2[0];
          tmpField->minChar     = p2[1];
          tmpField->maxChar     = p2[2];
          tmpField->blkChar     = p2[3];
          tmpField->strOptions  = NULL;
          tmpField->nOption     = 0;

          shortStr[0] = p2[0];
          append2Str(&strChunks[nAlign], shortStr);
          strAppended = -1;
          TRACE(DEBUG_SHOW, "pos: %d chunk: %d min: %c max: %c blnk: %c\n", tmpField->nPos, tmpField->nChunk, tmpField->minChar, tmpField->maxChar, tmpField->blkChar);
          p2 += 4;
          p1 = p2;
          break;
        case 'h':   // Choice field
          TRACE(DEBUG_SHOW, "setline(): Operation = choice field (%%h)\n");
          if(!newLine.fields)
          {
            newLine.fields = (struct input_field *) malloc(sizeof(struct input_field));
            tmpField = newLine.fields;
            tmpField->next = tmpField->prev = tmpField;
          }
          else
          {
            tmpField->next = (struct input_field *) malloc(sizeof(struct input_field));
            tmpField->next->prev = tmpField;
            tmpField->next->next = newLine.fields;
            tmpField = tmpField->next;
            newLine.fields->prev = tmpField;
          }
          tmpField->nPos      = safeStrLen(strChunks[nAlign]);
          tmpField->nChunk    = nAlign;
          tmpField->nBlink[0] = 1;
          tmpField->nBlink[1] = 0;
          tmpField->actChar   = p2[0];
          tmpField->minChar   = '\0';
          tmpField->maxChar   = '\0';
          tmpField->nOption   = 0;

          tmpField->strOptions  = (char *) malloc(p2[1] - '0' + 1);
          tmpField->strOptions[p2[1] - '0'] = '\0';
          strncpy(tmpField->strOptions, &p2[2], p2[1] - '0');
          tmpField->blkChar   = p2[2 + p2[1] - '0'];

          shortStr[0] = p2[0];
          append2Str(&strChunks[nAlign], shortStr);
          strAppended = -1;
          TRACE(DEBUG_SHOW, "pos: %d chunk: %d opts: %s blnk: %c\n", tmpField->nPos, tmpField->nChunk, tmpField->strOptions, tmpField->blkChar);
          p2 += 3 + p2[1] - '0';
          p1 = p2;
          break;
        case '\0':  // No operation
          break;
        case '0':   // Time mark
        case '1':
        case '2':
        case '3':
        case '4':
        case '5':
        case '6':
        case '7':
        case '8':
        case '9':
          switch(prevOp)
          {
            case 'b':
              newLine.blink[0] = newLine.blink[1] = waitTime[operation - '0'];
              break;
            case 'y':
              newLine.cycle[0] = newLine.cycle[1] = waitTime[operation - '0'];
              break;
            case 's':
              newLine.scroll[0] = newLine.scroll[1] = waitTime[operation - '0'];
              break;
            case 't':
              newLine.time_blink[0] = waitTime[operation - '0'];
              newLine.time_blink[1] = 0;
              break;
			//  //febrero 2013
			//case 'p':
   //           newLine.time_blink[0] = waitTime[operation - '0'];
   //           newLine.time_blink[1] = 0;
   //           break;
            case 'l':
              newLine.time2NewLine[0] = newLine.time2NewLine[1] = waitTime[operation - '0'];
              break;
            default:
              //TRACE(DEBUG_WARN, "setline(): Unrefered time mark %d secs, ¿uh?\n", operation);
              newLine.time2NewLine[0] = newLine.time2NewLine[1] = waitTime[operation - '0'];
              break;
          }
          break;
        default:    // Error
          TRACE(DEBUG_SHOW, "setline(): %%%c operation unkown\n", operation);
          break;
      }
      // Prev token must be added only if it has not been already appended by operation
      if(!strAppended)
      {
        TRACE(DEBUG_SHOW, "setline(): ->\"%s\"<- appended\n", p1);
        append2Str(&strChunks[nAlign], p1);
      }
      strAppended = 0;
      prevOp = operation;
      if(prevOp != 'i' && prevOp != 'h')
      {
        operation = *p2;
        p1 = ++p2;
      }
      else
        operation = '\0';
    }
    
    if(!showLine[line])
    {
      addNewLine(&showLine[line], strChunks, &newLine, &actualLine, nAlign, nCenter);
      initLine(&newLine);
      tmpLine = showLine[line];
      tmpLine->next = showLine[line];
    }
    else
    {
      addNewLine(&tmpLine, strChunks, &newLine, &actualLine, nAlign, nCenter);
      initLine(&newLine);
      tmpLine->next = showLine[line];
    }
    TRACE(DEBUG_SHOW, "setline(): ->%s<-\n", tmpLine->data);
    TRACE(DEBUG_SHOW, "--\n");
  }

  free(tmpChar);

  // Critical zone ends here
  pthread_mutex_unlock(&safeZone);

  return 0;
};

/*! \fn int showMessageExt(int keypad, int bDeleteOnExit, char *line0, char *line1, int dataLine, char *outLine, int lenLine)
 *  \brief This function shows a message and waits until Ok is pressed
 *  \param keypad File descriptor from where the keys are read
 *  \param line0 First line of the message
 *  \param line1 Sencond line of the message
 *  \param dataLine Line with data fields
 *  \param outLine Points to a buffer where the content of the dataLine will be placed before exit
 *  \param lenLine Length of the outLine buffer
 *  \param bDeleteOnExit
 *
 *  If the selected dataLine has any input field is possible to navigate trough them
 *  and change its values.
 *
 *  If a valid buffer is passed in *outLine the line dataLine is copied in there
 *
 *  This function returns:
 *    - keycode of the last key pressed
 *    - 0 in case EOF is read
 *    - <0 in case an error ocurred when reading from the file
 *
 */
#ifdef YUXING
int capturaTeclaYuxing()
{
  static int tecla = FRP_KEY_NONE;
  int teclaActual;
  
  do{
   //usleep(50000);
	usleep(100000);
    teclaActual = YX_API_FRP_Get_Key();
   // if(teclaActual != tecla){ //Hay una pulsacion nueva comentado para autoincremento
      tecla = teclaActual;
      if(tecla != FRP_KEY_NONE && tecla != FRP_KEY_NOT_SURPORT){
	//usleep(250000);
	//febrero 2013 usleep(150000);
	return tecla;
      }
    //}
    
  }while(1);

  return 0;
}
#endif
//Modificada para número de lineas en box Hybroad
int showMessageExt(int keypad, int bDeleteOnExit, char *line0, char *line1, int dataLine, char *outLine, int lenLine, int nLine, int nLine1)
{
  char key    = 0;
  int retVal  = 0;
  int bExit   = 0;

  //TRACE(DEBUG_CRITICAL, "-(0)-> %s\n", line0);
  //TRACE(DEBUG_CRITICAL, "-(1)-> %s\n", line1);

  //Almacenamos el mensaje previo
  /*strncpy(lcdBuffer[0], line0, LCD_ROWS+1);
  strcpy(lcdBuffer[1], line1);*/
 /* strncpy(lcdBuffer[nLine], line0, LCD_ROWS+1);
  strcpy(lcdBuffer[nLine1], line1);*/
  //TRACE(DEBUG_CRITICAL, "-(0)-> %s\n", lcdBuffer[0]);
  //TRACE(DEBUG_CRITICAL, "-(1)-> %s\n", lcdBuffer[1]);

 /* setline(nLine, line0);
  setline(nLine1, line1);*/
  // 5.99M
  forceSetline(nLine, line0);
  forceSetline(nLine1, line1);

  if(keypad >= 0)
  {

#ifdef YUXING
      retVal = 1;
      while(!bExit) 
	{
	  key = capturaTeclaYuxing();
	  //TRACE(DEBUG_CRITICAL, "Keycode pulsado: %x\n", key);
#endif

	  
	  
      switch(key)
      {
        case KEY_CHANNEL_PLUS:    // Channel+ (Right)
          if(dataLine != -1) changeInputField(dataLine, 'n');
          break;
        case KEY_CHANNEL_MINUS:   // Channel- (Left)
          if(dataLine != -1) changeInputField(dataLine, 'p');
          break;
        case KEY_VOL_PLUS:        // Volume+ (Up)
          if(dataLine != -1) changeInputField(dataLine, 'd');
          break;
        case KEY_VOL_MINUS:       // Volume- (Down)
          if(dataLine != -1) changeInputField(dataLine, 'u');
          break;
	  
#ifdef YUXING
        case FRP_KEY_NONE:
	  TRACE(DEBUG_CRITICAL, "No se ha pulsado ninguna tecla\n");
	  
	  break;
#endif

        case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE      // Menu
        case KEY_STANDBY:   // On/Off
        case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU     // Ok

          bExit = -1;
          break;

        default:            // ¿uh?
#ifdef YUXING
	  retVal = 0; //algo fue mal leyendo la tecla
#endif
          break;
      }
    }
  }

  if(dataLine != -1 && outLine) getLine(dataLine, outLine, lenLine);

  if(bDeleteOnExit)
  {
    /*setline(nLine, " ");
    setline(nLine1, " ");*/
    forceSetline(nLine, " ");// 5.99M
    forceSetline(nLine1, " ");
  }

  return (retVal > 0 ? key : retVal);
}

/*! \fn int showMessage(int keypad, int bDeleteOnExit, char *line0, char *line1)
 *  \brief This function shows a message and waits until Ok is pressed
 *  \param keypad File descriptor from where the keys are read
 *  \param bDeleteOnExit
 *  \param line0 First line of the message
 *  \param line1 Sencond line of the message
 *
 *  If the selected dataLine has any input field ...
 *
 *  This function returns:
 *    - 2 in case Ok is pressed
 *    - 0 in case EOF is read
 *    - -1 in case an error ocurred when reading from the file
 *
 *  \note This function should be called if no input fields are available
 *
 */
int showMessage(int keypad, int bDeleteOnExit, char *line0, char *line1, int nLine, int nLine1)
{

  return showMessageExt(keypad, bDeleteOnExit, line0, line1, -1, NULL, 0, nLine, nLine1);
  
}

/*Esta funcion permite que el usuario seleccione una opcion de entre varias
  que se muestran en el LCD.
  Argumentos:
    keypad - identificador para el dispositivo LCD
    msg1 - mensaje a mostrar en la primera linea
    msg2 - mensaje a mostrar en la segunda linea, antes de las opciones
    opciones - matriz con las diferentes cadenas a mostrar como opciones
  Devuelve:
    Cadena seleccionada
    null en caso de que el usuario pulse SKIP/PAUSA
*/  

char *selecciona(int keypad, char *msg, char *msg1, char opciones[15][21], int nOpciones, int nLine, int nLine1)
{

#ifdef YUXING
  int tecla;
  char msgAux[20];
#endif


  int terminar = 0, actual = 0;
  
  setline(nLine, msg);
  while(!terminar){
    if (strcmp(msg1, "") == 0) sprintf(msgAux, opciones[actual]);
    else sprintf(msgAux, "%s %s", msg1, opciones[actual]);
    setline(nLine1, msgAux);
    

#ifdef YUXING
      tecla = capturaTeclaYuxing();
      switch( tecla ){
#endif


    case KEY_VOL_PLUS:
      actual = (actual + 1) % nOpciones;
      break;
    case KEY_VOL_MINUS:
      actual = (actual - 1);
      if(actual < 0)
	actual = nOpciones - 1;
      break;
    case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
      terminar = 1;
      break;
    case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
      return NULL;
    }
  }
  return opciones[actual];
}

// 5.99M
char *seleccionaMultiple(int keypad, char opciones[15][21], int nOpciones, int firstLine, int numLines)
{
#ifdef YUXING
    int tecla;
    char msgAux[20];
#endif
    
    int terminar = 0, actual = 0, seleccionada = 0, i, lineaActual;
    
    if(nOpciones<numLines){
        for(i=nOpciones; i<numLines; i++){
            forceSetline(firstLine + i, " ");
        }
        numLines = nOpciones;
    }
    
    firstMultipleLine = firstLine;
    lastMultipleLine = firstLine + numLines - 1;
    
    while(!terminar){
        for(i=0; i<numLines; i++){
            lineaActual = (actual+i) % nOpciones;
            if(lineaActual == ((actual + seleccionada) % nOpciones)){
                sprintf(msgAux, "  %s", opciones[lineaActual]);
                multipleLineSel = firstLine + i;
            }
            else
                sprintf(msgAux, opciones[lineaActual]);
            forceSetline(firstLine + i, msgAux);
        }
        
        
#ifdef YUXING
        tecla = capturaTeclaYuxing();
        switch( tecla ){
#endif
                
                
            case KEY_VOL_PLUS:
                if(seleccionada==0){
                    actual--;
                    if(actual < 0)
                        actual = nOpciones - 1;
                }
                else
                    seleccionada--;
                break;
            case KEY_VOL_MINUS:
                if(seleccionada == (numLines-1))
                    actual = (actual+1) % nOpciones;
                else
                    seleccionada++;
                break;
            case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
                terminar = 1;
                break;
            case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
                multipleLineSel = -1;
                return NULL;
        }
    }
    multipleLineSel = -1;
    return opciones[(actual + seleccionada) % nOpciones];
}


/*Esta funcion lee parametros introducidos por el usuario
  Parametros: 
    keypad - identificador para leer los dispositivos de entrada
    parametro - donde metemos lo que el usuario introduce
    size - tamanyo maximo de la entrada en caracteres
    mensaje - el mensaje que se debe mostrar en la primera linea del lcd
  Devuelve:
    0 - el usuario pulsa ok/menu
    -1 - el usuario pulsa skip/pausa
*/

//int leeParametro(int keypad, char *parametro, int size, char *mensaje, int modo)
//{
//
//#ifdef YUXING
//  char alfabeto[68], aux[size+5], aux1[size+1];
//  int buf;
//#endif
//
//
//  int caracteres, terminar = 0, actual = 0, posicion = 0, i, offset = 0;
//
//
//  switch(modo){
//  	case ALFANUMERICO:
//    		strcpy(alfabeto, "abcdefghijklmnñopqrstuvwxyzABCDEFGHIJKLMNÑOPQRSTUVWXYZ@._1234567890");
//    	break;
//  	case PREFIJO:
//    		strcpy(alfabeto, " 0123456789,#*");
//    	break;
//  	case CADENA:
//    		strcpy(alfabeto, " ABCDEFGHIJKLMNÑOPQRSTUVWXYZ");
//    	break;
//  }
//  caracteres = strlen(alfabeto);
//
//  strcpy(aux1, parametro);
//  posicion = strlen(aux1);
//  if(posicion > 0){
//  	for(i = 0; i < caracteres && aux1[posicion-1] != alfabeto[i]; i++);
//  	actual = i; posicion = posicion-1; aux1[posicion] ='\0';
//  }
//  setline(3, mensaje);
//  while(!terminar){
//    if(posicion > 19) offset = posicion - 19;
//    else offset = 0;
//    sprintf(aux, "%s%%i%c%2d_", aux1 + offset, alfabeto[actual], size);
//    TRACE(DEBUG_CRITICAL, "aux: %s\n", aux);
//    setline(4, aux);
//
//
//#ifdef YUXING
//    buf = capturaTeclaYuxing();
//#endif
//
//
//
//#ifdef YUXING
//      switch(buf){
//#endif
//
//
//    	case KEY_VOL_PLUS:
//      		actual = (actual + 1) % caracteres;
//    	break;
//    	case KEY_VOL_MINUS:
//      		actual = (actual - 1);
//      		if(actual < 0) actual = caracteres - 1;
//      	break;
//    	case KEY_CHANNEL_PLUS:
//      		if((posicion+1) < size){
//			aux1[posicion] = alfabeto[actual];
//			aux1[posicion+1] = '\0';
//			actual = 0;
//			posicion++;
//      		}
//      	break;
//    	case KEY_CHANNEL_MINUS:
//      		if(posicion > 0){
//			for(i = 0; i < caracteres && aux1[posicion-1] != alfabeto[i]; i++) ;
//			aux1[posicion-1] = '\0';
//			posicion--;
//			actual = i;
//      		}
//      	break;
//    	case KEY_MENU:
//      		aux1[posicion] = alfabeto[actual];
//      		aux1[posicion+1] = '\0';
//      		terminar = 1;
//      	break;
//    	case KEY_PAUSE:
//      		return -1;
//      	break;
//    } 
//  }
//  strcpy(parametro, aux1);
//  return 0;
//}

int leeParametro(int keypad, char *parametro, int size, char *mensaje, int modo, int nLine, int nLine1){
    return leeParametroExt(keypad, parametro, size, mensaje, modo, nLine, nLine1);
}

int leeParametroExt(int keypad, char *parametro, int size, char *mensaje, int modo, int nLine, int nLine1)
{
#ifdef NETGEM
  char alfabeto[68], buf[2], aux[size+5], aux1[size+1];
#else
#ifdef YUXING
  char alfabeto[75], aux[size+5], aux1[size+1];
  int buf;
#endif
#endif

  int caracteres, terminar = 0, actual = 0, posicion = 0, i, offset = 0;

  switch(modo){
  	case ALFANUMERICO:
    		strcpy(alfabeto, " abcdefghijklmnÒopqrstuvwxyzABCDEFGHIJKLMN—OPQRSTUVWXYZ@&._,+=""1234567890");
    	break;
  	case PREFIJO:
    		strcpy(alfabeto, " 0123456789,#*");
    	break;
  	case CADENA:
    		strcpy(alfabeto, " ABCDEFGHIJKLMN—OPQRSTUVWXYZ");
    	break;
	case NUMERO:
    		strcpy(alfabeto, "0123456789");
    	break;
  }
  caracteres = strlen(alfabeto);

  strcpy(aux1, parametro);
  posicion = strlen(aux1);
  if(posicion > 0){
  	for(i = 0; i < caracteres && aux1[posicion-1] != alfabeto[i]; i++);
  	actual = i; posicion = posicion-1; aux1[posicion] ='\0';
  }
  
 /* setline(nLine, mensaje);*/
  forceSetline(nLine, mensaje);// 5.99M
  while(!terminar){
    /*if(posicion > 19) offset = posicion - 19;*/
	  if(posicion > 25) offset = posicion - 25;
    else offset = 0;
    sprintf(aux, "%s%%i%c%2d_", aux1 + offset, alfabeto[actual], size);
    TRACE(DEBUG_CRITICAL, "aux: %s\n", aux);
	
    /*setline(nLine1, aux);*/
	forceSetline(nLine1, aux);// 5.99M

#ifdef NETGEM
    read(keypad, buf, 1);
#else
#ifdef YUXING
    buf = capturaTeclaYuxing();
#endif
#endif

#ifdef NETGEM    
    switch(buf[0]){
#else
#ifdef YUXING
      switch(buf){
#endif
#endif

    	case KEY_VOL_PLUS:
      		actual = (actual + 1) % caracteres;
    	break;
    	case KEY_VOL_MINUS:
      		actual = (actual - 1);
      		if(actual < 0) actual = caracteres - 1;
      	break;
    	case KEY_CHANNEL_PLUS:
      		if((posicion+1) < size){
			aux1[posicion] = alfabeto[actual];
			aux1[posicion+1] = '\0';
			actual = 0;
			posicion++;
      		}
      	break;
    	case KEY_CHANNEL_MINUS:
      		if(posicion > 0){
			for(i = 0; i < caracteres && aux1[posicion-1] != alfabeto[i]; i++) ;
			aux1[posicion-1] = '\0';
			posicion--;
			actual = i;
      		}
      	break;
    	case KEY_PAUSE://febrero 2013 cambio KEY_MENU por KEY_PAUSE
      		aux1[posicion] = alfabeto[actual];
      		aux1[posicion+1] = '\0';
      		terminar = 1;
      	break;
    	case KEY_MENU://febrero 2013 cambio KEY_PAUSE por KEY_MENU
      		return -1;
      	break;
    } 
  }
  
  strcpy(parametro, aux1);
  return 0;
}

// 5.99M
void setShowMessages(int value){
    showMessages = value;
}


char *getLCD(int line)
{
  return lcdBuffer[line];
}

int setLCD(char *input, int line)
{
    lcdBuffer[line][0] = '\0';
  strncpy(lcdBuffer[line], input, strlen(input));//5.99M
  return 0;
}

// 5.99M
void reloadScreen(){
    int i;
    setShowMessages(1);
    for(i=0; i<LCD_LINES-1; i++)
	{
		//setline(i, getLCD(i));
        TRACE(DEBUG_CRITICAL,"setSplitLine %d - %s(%d) - %s(%d)\n", i, staticLcdBuffer[i], strlen(staticLcdBuffer[i]), getLCD(i), strlen(getLCD(i)));
		setSplitLine(i, staticLcdBuffer[i], getLCD(i));//5.99M
	}
    forceSetline(7, getLCD(7));
}

void setSplitLine(int line, char *staticStr, char *scrollStr){
    HYBO_FONT_ATTR f_attr;
    char lcd_bufferS[82];
    char *tmpChar;
    //int scroll_speed = 3;
    YX_RECT str_rect;
    
    YX_API_LCD_Set_FontAttribute(&f_attr, 25, 0x00B1B4B7, 0x00302f2f, FONT_NORMAL, 2);
    
    strncpy(lcd_bufferS, staticStr, 82);
    //TRACE(DEBUG_CRITICAL,"setSplitLine.1 - Buffer: %d %s\n", strlen(trim(lcd_buffer)), lcd_buffer);
    
    // ERROR WIFI. ANTES: strncat(lcd_bufferS, scrollStr, 82 - strlen(lcd_buffer));
    strncat(lcd_bufferS, scrollStr, 82 - strlen(lcd_bufferS));
    //TRACE(DEBUG_CRITICAL,"setSplitLine.2 - Buffer: %d %s\n", strlen(trim(lcd_buffer)), lcd_buffer);
    
    if(sizeOnScreen(lcd_bufferS) < 320){
        setline(line, lcd_bufferS);
        staticLcdBuffer[line][0] = '\0';
        return;
    }
    TRACE(DEBUG_CRITICAL,"NO CABE: linea %d - %d - %s - %d\n", line, sizeOnScreen(trim(lcd_bufferS)), lcd_bufferS, strlen(lcd_bufferS));
    tmpChar = convertSpaToUTF8(staticStr); 
    strncpy(lcd_bufferS, tmpChar, 82);
	lcd_bufferS[82] = '\0';
    YX_API_LCD_Get_String_Scale(trim(lcd_bufferS), f_attr, &str_rect);
    snprintf(lcd_bufferS, 82, "%%y%s", scrollStr);
    setline(line, lcd_bufferS);
	strncpy(lcdBuffer[line], scrollStr, 82);
    skipLine[line] = str_rect.w + 7;
	    
    strncpy(lcd_bufferS, tmpChar, 82);
    //TRACE(DEBUG_CRITICAL,"setSplitLine.4 - Buffer: %d %s\n", str_rect.w, lcd_buffer);
    //setLCD(lcd_bufferS, line);// 5.99M
    // ERROR WIFI. ANTES: strncpy(staticLcdBuffer[line], lcd_buffer, strlen(trim(lcd_buffer)));
	strncpy(staticLcdBuffer[line], lcd_bufferS, strlen(trim(lcd_bufferS)));//5.99M
	
    if(showMessages)// 5.99M
		YX_API_LCD_Write_String(0, line * 30, skipLine[line], lcd_bufferS, strlen(trim(lcd_bufferS)), f_attr);
    free(tmpChar);
    
    TRACE(DEBUG_CRITICAL,"LINEA FINAL: linea %d - %s - %s\n", line, staticLcdBuffer[line], getLCD(line));
}



int sizeOnScreen(char *str){
    HYBO_FONT_ATTR f_attr;
    YX_RECT str_rect;
    char lcd_buffer[83];
    char *tmpChar;
    
    YX_API_LCD_Set_FontAttribute(&f_attr, 25, 0x00B1B4B7, 0x00302f2f, FONT_NORMAL, 2);
    
	strncpy(lcd_buffer, str, 40);
	lcd_buffer[40] = '\0';
	
    tmpChar = convertSpaToUTF8(lcd_buffer);
    strncpy(lcd_buffer, tmpChar, 82);
    lcd_buffer[82] = '\0';
    YX_API_LCD_Get_String_Scale(trim(lcd_buffer), f_attr, &str_rect);
    //TRACE(DEBUG_CRITICAL,"sizeOnScreen.Str: %d %s. Size: %d\n", strlen(trim(lcd_buffer)), lcd_buffer, str_rect.w);
    free(tmpChar);
    
    return str_rect.w;
}

