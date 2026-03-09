
#ifndef _LIBLCD_H_
#define _LIBLCD_H_

/*! \def LCD_LINES
 *  \brief Number of lines of the LCD display
 *
 *  This value determines the number of lines of the LCD display at compile time
 *
 */
/*! \def LCD_ROWS
 *  \brief Number of lines of each row of the LCD display
 *
 *  This value determines the number of rows of each line of the LCD display at compile time
 *
 */
#define LCD_LINES	8
#define LCD_ROWS	40

/*! \def safeStrLen
 *  \brief
 *
 *  Detailed description should go here
 *
 */
#define safeStrLen(str)  strlen(str ? str : "")

/*! \def KEY_CHANNEL_PLUS
 *  \brief
 *
 *  Detailed description should go here
 *
 */
/*! \def KEY_CHANNEL_MINUS
 *  \brief
 *
 *  Detailed description should go here
 *
 */
/*! \def KEY_VOL_PLUS
 *  \brief
 *
 *  Detailed description should go here
 *
 */
/*! \def KEY_VOL_MINUS
 *  \brief
 *
 *  Detailed description should go here
 *
 */
/*! \def KEY_STANDBY
 *  \brief
 *
 *  Detailed description should go here
 *
 */
/*! \def KEY_PAUSE
 *  \brief
 *
 *  Detailed description should go here
 *
 */
/*! \def KEY_MENU
 *  \brief
 *
 *  Detailed description should go here
 *
 */

#ifdef HYBROAD
#include <yxapi.h>
#elif defined(YUXING)
#include <lcd.h>
#endif

/*
typedef enum    _FrpKeyValue{
  FRP_KEY_NONE=0,
  FRP_KEY_ON_OFF=1,
  FRP_KEY_MENU=2,
  FRP_KEY_PAUSE=3,
  FRP_KEY_VOLUP=4,
  FRP_KEY_VOLDOWN=5,
  FRP_KEY_CHANALUP=6,
  FRP_KEY_CHANALDOWN=7
}FrpKeyValue;
#endif
*/


#ifdef YUXING
#define KEY_CHANNEL_PLUS FRP_KEY_CHANALUP
#define KEY_CHANNEL_MINUS FRP_KEY_CHANALDOWN
#define KEY_VOL_PLUS FRP_KEY_VOLUP
#define KEY_VOL_MINUS FRP_KEY_VOLDOWN
#define KEY_STANDBY FRP_KEY_ON_OFF
#define KEY_PAUSE FRP_KEY_PAUSE
#define KEY_MENU FRP_KEY_MENU

int capturaTeclaYuxing();

/*
#define KEY_CHANNEL_PLUS    'd'
#define KEY_CHANNEL_MINUS   'a'
#define KEY_VOL_PLUS        'w'
#define KEY_VOL_MINUS       'x'
#define KEY_STANDBY         'q'
#define KEY_PAUSE           's'
#define KEY_MENU            'z'
*/
#endif

#define DEBUGMEPLEASE
#define DEBUG_SHOW      4
#define DEBUG_TRACE     3
#define DEBUG_WARN      2
#define DEBUG_ERROR     1
#define DEBUG_CRITICAL  0

#define DEBUGLEVEL      DEBUG_ERROR
#define DEBUGLOGLEVEL   DEBUG_ERROR

#ifdef YUXING
#define LOGFILELCD      "/root/LOG/LCDThread.log"
#endif



#ifdef DEBUGMEPLEASE
#define TRACE(level, text, args...) if(level <= DEBUGLEVEL) { printf(text, ## args); }
#else
#define TRACE(a, b, c...)
#endif

#ifdef NETGEM
#define DHCP_PID_FILE "/var/run/dhcpcd-eth0.pid"
#else
#ifdef YUXING
#define DHCP_PID_FILE "/var/run/dhcpcd-eth0.pid"
#else
#define DHCP_PID_FILE "kkPID"
#endif
#endif

#define ALFANUMERICO 1
#define PREFIJO      2
#define CADENA       3
#define NUMERO       4

#define SPECIAL_CHAR_PLAY   0x0A
#define SPECIAL_CHAR_PAUSE  0x0B
#define SPECIAL_CHAR_STOP   0x0C

char traza[100];

void writeLogLCD(int level, char traza1[100]);
void convertSpanishChar(char *string);
int setline(int line, char *str);
int showMessageExt(int keypad, int bDeleteOnExit, char *line0, char *line1, int dataLine, char *outLine, int lenLine, int nLine, int nLine1);
int showMessage(int keypad, int bDeleteOnExit, char *line0, char *line1, int nLine, int nLine1);
char *selecciona(int keypad, char *msg, char *msg1, char opciones[15][21], int nOpciones, int nLine, int nLine1);
char *seleccionaMultiple(int keypad, char opciones[15][21], int nOpciones, int firstLine, int numLines); // 5.99M
int init_lcd(char *strDevice);
int uninit_lcd();
int killProcessByPIDFile(char *strPIDFile);
//char *selecciona(int keypad, char *msg, char *msg1, char opciones[15][21], int nOpciones);
int leeParametro(int keypad, char *parametro, int size, char *mensaje, int modo, int nLine, int nLine1);
int leeParametroExt(int keypad, char *parametro, int size, char *mensaje, int modo, int nLine, int nLine1);
void setShowMessages(int value);//5.99M
char *getLCD(int line);
int setLCD(char *input, int line);
void reloadScreen();//5.99M
void setSplitLine(int line, char *staticStr, char *scrollStr);
int sizeOnScreen(char *str);

#endif
