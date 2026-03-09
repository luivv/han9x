/*! \file liblcdmsg.h
 *  \brief Display messages are defined here
 *
 *  This is the list of possible messages showed in the LCD.
 *
 *  Messages here have the control codes with the effects a input fields.
 *
 */

/*! \def MSG_INICIO_0
 *  \brief Welcome message line 0
 *
 *  Shows "Hilo musical IP v.#.#" centered on the first line of the display for 5 seconds.
 *  Then "Pulsar ON/OFF para comenzar" is showed scrolling left to right
 *
 */
/*! \def MSG_INICIO_1
 *  \brief Welcome message line 1
 *
 *  Shows date and time:
 *  <table border="0">
 *    <tr><td colspan="2">01234567890123456789</td></tr>
 *    <tr><td>##/##/####</td><td align="right">##:##</td></tr>
 *  </table>
 *
 *  Colon blinks in time string
 *
 */
#include "../Internacionalizacion.h"
extern struct mensajes lMsgs;

#define MSG_INICIO_0  getMensaje(&lMsgs, "MSG_INICIO_0")
//#define MSG_INICIO_0 "%9%cHMIP v#.# %l%0ON/OFF para comenzar"
//#define MSG_INICIO_0 "HMIP v#.# %l%0ON/OFF para comenzar"
//#define MSG_INICIO_1  "%d     %t%"
//5.99UParcheV
#define MSG_INICIO_2  "  Processing System update"
#define MSG_INICIO_3  "%cPlease wait!!!"

/*! \def MSG_CONF_0
 *  \brief Configure date and time lime 0
 *
 *  Shows "Establecer fecha y hora" scrolling left to right
 *
 */
/*! \def MSG_CONF_1
 *  \brief Configure date and time lime 1
 *
 *  Shows date and time:
 *  <table border="0">
 *    <tr><td colspan="2">01234567890123456789</td></tr>
 *    <tr><td>00/00/2000</td><td align="right">00:00</td></tr>
 *  </table>
 *
 *  Data fields are in brackets:
 *    - [0-3][0-9]/[0-1][0-9]/20[0-9][0-9]
 *    - [0-2][0-9]:[0-5][0-9]
 *
 */
#define MSG_CONF_0    getMensaje(&lMsgs, "MSG_CONF_0")
#define MSG_CONF_1    "%i003_%i009_/%i001_%i009_/20%i009_%i009_%r%i002_%i009_:%i005_%i009_"

/*! \def MSG_PASSWD_0
 *  \brief Ask for administrator password line 0
 *
 *  Shows "Introduzca contraseña para continuar" scrolling left to right
 *
 */
/*! \def MSG_PASSWD_1
 *  \brief Ask for administrator password line 1
 *
 *  Shows "aaaaaa" centered in the line
 *
 *  Data fields are in brackets:
 *    - [a-z][a-z][a-z][a-z][a-z][a-z]
 *
 *  \note Password is 6 chars-long and only 'a' to 'z' chars are allowed
 *
 */
#define MSG_PASSWD_0  getMensaje(&lMsgs, "MSG_PASSWD_0")
#define MSG_PASSWD_1  "%i009_%i009_%i009_%i009_%i009_"

/*! \def MSG_REG1_0
 *  \brief Register step 1 line 0
 *
 *  Shows "Introduzca número de serie y letra de control" scrolling left to right
 *
 */
/*! \def MSG_REG1_1
 *  \brief Register step 1 line 1
 *
 *  Shows "000000-A" centered in the line
 *
 *  Data fields are in brackets:
 *    - [0-9][0-9][0-9][0-9][0-9][0-9]-[A-Z]
 *
 */
#define MSG_REG1_0    getMensaje(&lMsgs, "MSG_REG1_0")
#define MSG_REG1_1    "                %i009_%i009_%i009_%i009_%i009_%i009_-%iAAZ_"

/*! \def MSG_REG2_0
 *  \brief Register step 2 line 0
 *
 *  Shows "Introduzca número de cliente y número de local con el código de control" scrolling left to right
 *
 */
/*! \def MSG_REG2_1
 *  \brief Register step 2 line 1
 *
 *  Shows "0000000000-0000-A" centered in the line
 *
 *  Data fields are in brackets:
 *    - [0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9]-[0-9][0-9][0-9][0-9]-[A-Z]
 *
 */
#define MSG_REG2_0    getMensaje(&lMsgs, "MSG_REG2_0")
#define MSG_REG2_1    "      %i009_%i009_%i009_%i009_%i009_%i009_%i009_%i009_%i009_%i009_-%i009_%i009_%i009_%i009_-%iAAZ_"

//MB Febrero 2011
/*! \def MSG_REG2_1
 *  \brief Register step 2 line 1
 *
 *  Shows "000000000000000000A0" centered in the line
 *
 *  Data fields are in brackets:
 *  [0-9][0-9][0-9][0-9][0-9][0-9]-[0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9][0-9][A-Z][0-3]
 *
 */
#define MSG_REG3_0    getMensaje(&lMsgs, "MSG_REG3_0")
//#define MSG_REG3_1    "%i009_%i009_%i009_%i009_%i009_%i009_%i00F_%i00F_%i00F_%i00F_%i00F_%i00F_%i00F_%i00F_%i00F_%i00F_%i00F_%i00F_%iAAZ_%i003_"
#define MSG_REG3_1    "%i009_%i009_%i009_%i009_%i009_%i009_%i00F_%i00F_%i00F_%i00F_%i00F_%i00F_%i00F_%i00F_%i00F_%iAAZ_%i003_"

//MB Marzo 2011
/*! \def MSG_REG2_1
 *  \brief Register step 2 line 1
 *
 *  Shows "0000" centered in the line
 *
 *  Data fields are in brackets:
 *  [0-9][0-9][0-9][0-9]
 *
 */
#define MSG_REG4_0    getMensaje(&lMsgs, "MSG_REG4_0")
#define MSG_REG4_1    "%i009_%i009_%i009_%i009_"

/*! \def MSG_RED1_0
 *  \brief 1st Network configuration message (DHCP) line 0
 *
 *  Shows "Configuración de Red" scrolling left to right
 *
 */
/*! \def MSG_RED1_1
 *  \brief 1st Network configuration message (DHCP) line 1
 *
 *  Shows "¿Usar DHCP?: S" with left alignment
 *
 *  Data fields are in brackets:
 *    - ¿Usar DHCP?: [S|N]
 *
 */
#define MSG_RED1_0    getMensaje(&lMsgs, "MSG_RED1_0")
#define MSG_RED1_1    getMensaje(&lMsgs, "MSG_RED1_1")

/*! \def MSG_RED2_0
 *  \brief 2nd Network configuration message (Local IP) line 0
 *
 *  Shows "Configuración de Red" scrolling left to right in the first line of the display for 5 seconds.
 *  Then "Introduzca una dirección IP para el equipo" is showed scrolling left to right
 *
 */
/*! \def MSG_RED2_1
 *  \brief 2nd Network configuration message (Local IP) line 1
 *
 *  Shows "IP:000.000.000.000" with left alignment
 *
 *  Data fields are in brackets:
 *    - IP:[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9]
 *
 */
#define MSG_RED2_0    getMensaje(&lMsgs, "MSG_RED2_0")
#define MSG_RED2_1    "IP:%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_"

/*! \def MSG_RED3_0
 *  \brief 3rd Network configuration message (NetMask) line 0
 *
 *  Shows "Configuración de Red" scrolling left to right in the first line of the display for 5 seconds.
 *  Then "Introduzca la máscara de red" is showed scrolling left to right
 *
 */
/*! \def MSG_RED3_1
 *  \brief 3rd Network configuration message (NetMask) line 1
 *
 *  Shows "Mask:000.000.000.000" with left alignment
 *
 *  Data fields are in brackets:
 *    - IP:[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9]
 *
 *  \note: Wouldn't be better mask scrolling with up and down button?
 *
 */
#define MSG_RED3_0    getMensaje(&lMsgs, "MSG_RED3_0")
#define MSG_RED3_1    "Mask:%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_"
#define MSG_NETMASK_32  "Mask:255.255.255.255"
#define MSG_NETMASK_31  "Mask:255.255.255.254"
#define MSG_NETMASK_30  "Mask:255.255.255.252"
#define MSG_NETMASK_29  "Mask:255.255.255.248"
#define MSG_NETMASK_28  "Mask:255.255.255.240"
#define MSG_NETMASK_27  "Mask:255.255.255.224"
#define MSG_NETMASK_26  "Mask:255.255.255.192"
#define MSG_NETMASK_25  "Mask:255.255.255.128"
#define MSG_NETMASK_24  "Mask:255.255.255.0"
#define MSG_NETMASK_23  "Mask:255.255.254.0"
#define MSG_NETMASK_22  "Mask:255.255.252.0"
#define MSG_NETMASK_21  "Mask:255.255.248.0"
#define MSG_NETMASK_20  "Mask:255.255.240.0"
#define MSG_NETMASK_19  "Mask:255.255.224.0"
#define MSG_NETMASK_18  "Mask:255.255.192.0"
#define MSG_NETMASK_17  "Mask:255.255.128.0"
#define MSG_NETMASK_16  "Mask:255.255.0.0"
#define MSG_NETMASK_15  "Mask:255.254.0.0"
#define MSG_NETMASK_14  "Mask:255.252.0.0"
#define MSG_NETMASK_13  "Mask:255.248.0.0"
#define MSG_NETMASK_12  "Mask:255.240.0.0"
#define MSG_NETMASK_11  "Mask:255.224.0.0"
#define MSG_NETMASK_10  "Mask:255.192.0.0"
#define MSG_NETMASK_09  "Mask:255.128.0.0"
#define MSG_NETMASK_08  "Mask:255.0.0.0"
#define MSG_NETMASK_07  "Mask:254.0.0.0"
#define MSG_NETMASK_06  "Mask:252.0.0.0"
#define MSG_NETMASK_05  "Mask:248.0.0.0"
#define MSG_NETMASK_04  "Mask:240.0.0.0"
#define MSG_NETMASK_03  "Mask:224.0.0.0"
#define MSG_NETMASK_02  "Mask:192.0.0.0"
#define MSG_NETMASK_01  "Mask:128.0.0.0"
#define MSG_NETMASK_00  "Mask:0.0.0.0"

/*! \def MSG_RED4_0
 *  \brief 4th Network configuration message (Default gateway) line 0
 *
 *  Shows "Configuración de Red" scrolling left to right in the first line of the display for 5 seconds.
 *  Then "Introduzca la dirección de la puerta de enlace" is showed scrolling left to right
 *
 */
/*! \def MSG_RED4_1
 *  \brief 4th Network configuration message (Default gateway) line 1
 *
 *  Shows "IP:000.000.000.000" with left alignment
 *
 *  Data fields are in brackets:
 *    - IP:[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9]
 *
 */
#define MSG_RED4_0     getMensaje(&lMsgs, "MSG_RED4_0")
#define MSG_RED4_1    "IP:%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_"

/*! \def MSG_RED5_0
 *  \brief 5th Network configuration message (DNS1) line 0
 *
 *  Shows "Configuración de Red" scrolling left to right in the first line of the display for 5 seconds.
 *  Then "Introduzca la dirección del primer servidor DNS" is showed scrolling left to right
 *
 */
/*! \def MSG_RED5_1
 *  \brief 5th Network configuration message (DNS1) line 1
 *
 *  Shows "IP:000.000.000.000" with left alignment
 *
 *  Data fields are in brackets:
 *    - IP:[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9]
 *
 */
#define MSG_RED5_0     getMensaje(&lMsgs, "MSG_RED5_0")
#define MSG_RED5_1    "IP:%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_"

/*! \def MSG_RED6_0
 *  \brief 6th Network configuration message (DNS2) line 0
 *
 *  Shows "Configuración de Red" scrolling left to right in the first line of the display for 5 seconds.
 *  Then "Introduzca la dirección del segundo servidor DNS" is showed scrolling left to right
 *
 */
/*! \def MSG_RED6_1
 *  \brief 6th Network configuration message (DNS2) line 1
 *
 *  Shows "IP:000.000.000.000" with left alignment
 *
 *  Data fields are in brackets:
 *    - IP:[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9]
 *
 */
#define MSG_RED6_0     getMensaje(&lMsgs, "MSG_RED6_0")
#define MSG_RED6_1    "IP:%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_"

/*! \def MSG_RED7_1
 *  \brief 7th Network configuration message (Connect now?) line 1
 *
 *  Shows "¿Con conexión?: S" with left alignment
 *
 *  Data fields are in brackets:
 *    - ¿Con conexión?: [S|N]
 *
 */
#define MSG_RED7_1     getMensaje(&lMsgs, "MSG_RED7_1")

/*! \def MSG_RED8_0
 *  \brief 8th Network configuration message (FTP server) line 0
 *
 *  Shows "Configuración de Red" scrolling left to right in the first line of the display for 5 seconds.
 *  Then "Introduzca la dirección del servidor FTP" is showed scrolling left to right
 *
 */
/*! \def MSG_RED8_1
 *  \brief 8th Network configuration message (FTP server) line 1
 *
 *  Shows "IP:000.000.000.000" with left alignment
 *
 *  Data fields are in brackets:
 *    - IP:[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9]
 *
 */
#define MSG_RED8_0     getMensaje(&lMsgs, "MSG_RED8_0")
#define MSG_RED8_1    "IP:%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_"

/*! \def MSG_RED9_0
 *  \brief 8th Network configuration message (UDP server) line 0
 *
 *  Shows "Configuración de Red" scrolling left to right in the first line of the display for 5 seconds.
 *  Then "Introduzca la dirección del servidor UDP" is showed scrolling left to right
 *
 */
/*! \def MSG_RED9_1
 *  \brief 8th Network configuration message (UDP server) line 1
 *
 *  Shows "IP:000.000.000.000" with left alignment
 *
 *  Data fields are in brackets:
 *    - IP:[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9]
 *
 */
#define MSG_RED9_0     getMensaje(&lMsgs, "MSG_RED9_0")
#define MSG_RED9_1    "IP:%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_"

/*! \def MSG_RED10_0
 *  \brief 8th Network configuration message (FTP server) line 0
 *
 *  Shows "Configuración de Red" scrolling left to right in the first line of the display for 5 seconds.
 *  Then "Introduzca la dirección del servidor FTP" is showed scrolling left to right
 *
 */
/*! \def MSG_RED10_1
 *  \brief 8th Network configuration message (FTP server) line 1
 *
 *  Shows "IP:000.000.000.000" with left alignment
 *
 *  Data fields are in brackets:
 *    - IP:[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9]
 *
 */
#define MSG_RED10_0     getMensaje(&lMsgs, "MSG_RED10_0")
#define MSG_RED10_1    "IP:%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_"

/*! \def MSG_RED11_0
 *  \brief 8th Network configuration message (UDP server) line 0
 *
 *  Shows "Configuración de Red" scrolling left to right in the first line of the display for 5 seconds.
 *  Then "Introduzca la dirección del servidor UDP" is showed scrolling left to right
 *
 */
/*! \def MSG_RED11_1
 *  \brief 8th Network configuration message (UDP server) line 1
 *
 *  Shows "IP:000.000.000.000" with left alignment
 *
 *  Data fields are in brackets:
 *    - IP:[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9].[0-2][0-9][0-9]
 *
 */
#define MSG_RED11_0     getMensaje(&lMsgs, "MSG_RED11_0")
#define MSG_RED11_1    "IP:%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_.%i002_%i009_%i009_"

/*! \def MSG_REDA_0
 *  \brief Register process did not end successfully line 0
 *
 *  Shows "Obteniendo IP" centered in the line and blinking
 *
 */

#define MSG_REDA_0     getMensaje(&lMsgs, "MSG_REDA_0")

/*! \def MSG_REDB_0
 *  \brief Register process did not end successfully line 0
 *
 *  Shows "Registrándose" centered in the line and blinking
 *
 */
#define MSG_REDB_0     getMensaje(&lMsgs, "MSG_REDB_0")

///*! \def MSG_REGOK_0
// *  \brief Register process ended successfully line 0
// *
// *  Shows "¡Registro correcto!" centered in the line
// *
// */
//
//#define MSG_REGOK_0   getMensaje(&lMsgs, "MSG_REGOK_0")

#define MSG_REGOK_0   getMensaje(&lMsgs, "MSG_REGOK_0")

/*! \def MSG_REGOK_1 5.99J
 *  \brief Register process ended successfully line 0
 *
 *  Shows "Y REGISTRO" centered in the line
 *
 */

#define MSG_REGOK_1   getMensaje(&lMsgs, "MSG_REGOK_1")

/*! \def MSG_REGOK_2 5.99J
 *  \brief Register process ended successfully line 0
 *
 *  Shows "FINALIZADOS!" centered in the line
 *
 */

#define MSG_REGOK_2   getMensaje(&lMsgs, "MSG_REGOK_2")


/*! \def MSG_BADREG_0
 *  \brief Register process did not end successfully line 0
 *
 *  Shows "¡Error!" centered in the line and blinking
 *
 */
/*! \def MSG_BADREG_1
 *  \brief Register process did not end successfully line 1
 *
 *  Shows "Registro incorrecto" centered in the line
 *
 */
#define MSG_BADREG_0  getMensaje(&lMsgs, "MSG_BADREG_0")
#define MSG_BADREG_1  getMensaje(&lMsgs, "MSG_BADREG_1")

/*! \def MSG_BADNUMREG_0
 *  \brief Register process did not end successfully line 0
 *
 *  Shows "Número incorrecto" centered in the line and blinking
 *
 */
#define MSG_BADNUMREG_0  getMensaje(&lMsgs, "MSG_BADNUMREG_0")

/*! \def MSG_BAD_PASSWD_0
 *  \brief Bad password entered line 0
 *
 *  Shows "Contraseña incorrecta" scrolling from left to right
 *
 */
#define MSG_BAD_PASSWD_0  getMensaje(&lMsgs, "MSG_BAD_PASSWD_0")

/*! \def MSG_RED_ERR_1
 *  \brief
 *
 *  Shows "Error en IP" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_2
 *  \brief
 *
 *  Shows "Error en máscara" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_3
 *  \brief
 *
 *  Shows "Error en GW" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_4
 *  \brief
 *
 *  Shows "Error GW inaccesible" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_5
 *  \brief
 *
 *  Shows "Error GW Error en DNS1" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_6
 *  \brief
 *
 *  Shows "Error GW Error en DNS2" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_7
 *  \brief
 *
 *  Shows "Error GW Error en DNS2" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_8
 *  \brief
 *
 *  Shows "Error GW Error en DNS2" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_9
 *  \brief
 *
 *  Shows "Error GW Error en DNS2" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_10
 *  \brief
 *
 *  Shows "Error GW Error en DNS2" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_11
 *  \brief
 *
 *  Shows "Error GW Error en DNS2" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_12
 *  \brief
 *
 *  Shows "Error GW Error en DNS2" centered and blinking in the line
 *
 */
/*! \def MSG_RED_ERR_13
 *  \brief
 *
 *  Shows "Error GW Error en DNS2" centered and blinking in the line
 *
 */
#define MSG_RED_ERR_1     getMensaje(&lMsgs, "MSG_RED_ERR_1")
#define MSG_RED_ERR_2     getMensaje(&lMsgs, "MSG_RED_ERR_2")
#define MSG_RED_ERR_3     getMensaje(&lMsgs, "MSG_RED_ERR_3")
#define MSG_RED_ERR_4     getMensaje(&lMsgs, "MSG_RED_ERR_4")
#define MSG_RED_ERR_5     getMensaje(&lMsgs, "MSG_RED_ERR_5")
#define MSG_RED_ERR_6     getMensaje(&lMsgs, "MSG_RED_ERR_6")
#define MSG_RED_ERR_7     getMensaje(&lMsgs, "MSG_RED_ERR_7")
#define MSG_RED_ERR_8     getMensaje(&lMsgs, "MSG_RED_ERR_8")
#define MSG_RED_ERR_9     getMensaje(&lMsgs, "MSG_RED_ERR_9")
#define MSG_RED_ERR_10     getMensaje(&lMsgs, "MSG_RED_ERR_10")
#define MSG_RED_ERR_11     getMensaje(&lMsgs, "MSG_RED_ERR_11")
#define MSG_RED_ERR_12     getMensaje(&lMsgs, "MSG_RED_ERR_12")
#define MSG_RED_ERR_13     getMensaje(&lMsgs, "MSG_RED_ERR_13")


/*! \def MSG_NETERROR_0
 *  \brief
 *
 *  Shows "Error al obtener direccion IP por DHCP"
 *
 */
#define MSG_NETERROR_0	  getMensaje(&lMsgs, "MSG_NETERROR_0")

/*! \def MSG_MENU_INFO
 *  \brief Menu header
 *
 *  Shows "Seleccione el menú de configuración con las teclas arriba/abajo. Presione Ok para entrar." scrolling from left to right
 *
 */
#define MSG_MENU_INFO getMensaje(&lMsgs, "MSG_MENU_INFO")
#define MSG_MENU_INFOAUT getMensaje(&lMsgs, "MSG_MENU_INFOAUT")//Marzo 2013

/*! \def MSG_MENU_INFODEL MB Noviembre 2010
 *  \brief Menu header
 *
 *  Shows "Seleccione el menú de borrado con las teclas arriba/abajo. Presione Ok para entrar." scrolling from left to right
 *
 */
#define MSG_MENU_INFODEL getMensaje(&lMsgs, "MSG_MENU_INFODEL")

/*! \def MSG_MENU_FILEDEL MB Noviembre 2010
 *  \brief Menu header
 *
 *  Shows "Seleccione el archivo a borrar con las teclas arriba / abajo. Presione Ok para entrar." scrolling from left to right
 *
 */
#define MSG_MENU_FILEDEL getMensaje(&lMsgs, "MSG_MENU_FILEDEL")

/*! \def MAX_OPTIONS
 *  \brief Options in the main menu
 *
 *  Detailed description goes here
 *
 */
#define MAX_OPTIONS 5 //MB febrero 2013

/*! \def MSG_MENU_1
 *  \brief Main menu option string 1/3
 *
 *  Shows "(1) Fecha y hora"
 *
 */
/*! \def MSG_MENU_2
 *  \brief Main menu option string 2/2
 *
 *  Shows "(2) Configuración"
 *
 */
/*! \def MSG_MENU_3
 *  \brief Main menu option string 3/3
 *
 *  Shows "(3) Mantenimiento"
 *
 */

#define MSG_MENU_1    getMensaje(&lMsgs, "MSG_MENU_1")
#define MSG_MENU_2    getMensaje(&lMsgs, "MSG_MENU_2")
#define MSG_MENU_3    getMensaje(&lMsgs, "MSG_MENU_3")//MB Noviembre 2010
#define MSG_MENU_4    getMensaje(&lMsgs, "MSG_MENU_4")//MB febrero 2013
#define MSG_MENU_5    getMensaje(&lMsgs, "MSG_MENU_5")//5.98

#define MAX_SETTINGS_OPTIONS 2// tarea 40 5.99M
/*! \def MSG_MENU_1
 *  \brief Main menu option string 1/5
 *
 *  Shows "(2.1) Fecha y hora"
 *
 */
/*! \def MSG_MENU_2
 *  \brief Main menu option string 2/5
 *
 *  Shows "(2.2) Idioma"
 *
 */
#define MSG_SETTING_1    getMensaje(&lMsgs, "MSG_SETTING_1")
#define MSG_SETTING_2    getMensaje(&lMsgs, "MSG_SETTING_2")

//5.98
#define MAX_AUTOD_OPTIONS 4 //5.99M

/*! \def MSG_MENU_1
 *  \brief Main menu option string 3/3
 *
 *  Shows "(1) Forzar Conexion"
 *
 */
/*! \def MSG_MENU_2
 *  \brief Main menu option string 1/3
 *
 *  Shows "(2) Fecha y hora"
 *
 */
/*! \def MSG_MENU_3
 *  \brief Main menu option string 2/2
 *
 *  Shows "(3) Configuración"
 *
 */



#define MSG_MENU_AUTOD_1    getMensaje(&lMsgs, "MSG_MENU_AUTOD_1")
#define MSG_MENU_AUTOD_2    getMensaje(&lMsgs, "MSG_MENU_AUTOD_2")
#define MSG_MENU_AUTOD_3    getMensaje(&lMsgs, "MSG_MENU_AUTOD_3")
//5.99M
#define MSG_MENU_AUTOD_4    getMensaje(&lMsgs, "MSG_MENU_AUTOD_4")
#define MSG_MENU_AUTOD_5    getMensaje(&lMsgs, "MSG_MENU_AUTOD_5")

//5.98
#define MAX_AUTOD_OPTIONS_1 4 //MB Noviembre 2010

/*! \def MSG_MENU_1
 *  \brief Main menu option string 3/3
 *
 *  Shows "(1) Forzar Conexion"
 *
 */
/*! \def MSG_MENU_2
 *  \brief Main menu option string 1/3
 *
 *  Shows "(2) Fecha y hora"
 *
 */
/*! \def MSG_MENU_3
 *  \brief Main menu option string 2/2
 *
 *  Shows "(3) Configuración"
 *
 */



#define MSG_MENU_AUTOD_1_1    getMensaje(&lMsgs, "MSG_MENU_AUTOD_1_1")
#define MSG_MENU_AUTOD_1_2    getMensaje(&lMsgs, "MSG_MENU_AUTOD_1_2")
#define MSG_MENU_AUTOD_1_3    getMensaje(&lMsgs, "MSG_MENU_AUTOD_1_3")
#define MSG_MENU_AUTOD_1_4    getMensaje(&lMsgs, "MSG_MENU_AUTOD_1_4")

#define MSG_NO_FILE0 getMensaje(&lMsgs, "MSG_NO_FILE0")

/*! \def MAX_ADMIN_OPTIONS
 *  \brief Options in the admin menu
 *
 *  Detailed description goes here
 *
 */
#define MAX_ADMIN_OPTIONS 6 //5.99M

//MB Noviembre 2010
/*! \def MAX_DELETE_OPTIONS
 *  \brief Options in the admin delete menu
 *
 *  Detailed description goes here
 *
 */
#define MAX_DELETE_OPTIONS 5 //5.99M

//MB Noviembre 2010
/*! \def MAX_DELETE_FILE_OPTIONS
 *  \brief Options in the admin delete file menu
 *
 *  Detailed description goes here
 *
 */
#define MAX_DELETE_FILE_OPTIONS 3

//MB Noviembre 2011
/*! \def MAX_TEST_OPTIONS
 *  \brief Options in the admin delete menu
 *
 *  Detailed description goes here
 *
 */
#define MAX_TEST_OPTIONS 4

//MB Noviembre 2011
/*! \def MAX_TEST_OPTIONS
 *  \brief Options in the admin delete menu
 *
 *  Detailed description goes here
 *
 */
#define MAX_FTP_OPTIONS 2

/*! \def MSG_ADMIN_MENU_1
 *  \brief Admin menu option string 1/6
 *
 *  Shows "(2.1) Forzar conexion " cycling arround the line
 *
 */
/*! \def MSG_ADMIN_MENU_2
 *  \brief Admin menu option string 2/6
 *
 *  Shows "(2.2) Revisar configuración " cycling arround the line
 *
 */
/*! \def MSG_ADMIN_MENU_3
 *  \brief Admin menu option string 3/6
 *
 *  Shows "(2.3) Actualización local " cycling arround the line
 *
 */
/*! \def MSG_ADMIN_MENU_4
 *  \brief Admin menu option string 4/6
 *
 *  Shows "(2.4) Limpiar" cycling arround the line
 *
 */
/*! \def MSG_ADMIN_MENU_5
 *  \brief Admin menu option string 5/6
 *
 *  Shows "(2.5) Bloquear canales" cycling arround the line
 *
 */
/*! \def MSG_ADMIN_MENU_6
 *  \brief Admin menu option string 6/6
 *
 *  Shows "(2.6) Revisar FTP-UDP" cycling arround the line
 *
 */
/*! \def MSG_ADMIN_MENU_7
 *  \brief Admin menu option string 7/7
 *
 *  Shows "(2.7) Modo FTP" cycling arround the line
 *
 */

//5.99M
#define MSG_ADMIN_MENU_1  getMensaje(&lMsgs, "MSG_ADMIN_MENU_1")
#define MSG_ADMIN_MENU_2  getMensaje(&lMsgs, "MSG_ADMIN_MENU_2")
#define MSG_ADMIN_MENU_3  getMensaje(&lMsgs, "MSG_ADMIN_MENU_3")
#define MSG_ADMIN_MENU_4  getMensaje(&lMsgs, "MSG_ADMIN_MENU_4")
#define MSG_ADMIN_MENU_5  getMensaje(&lMsgs, "MSG_ADMIN_MENU_5")
#define MSG_ADMIN_MENU_6  getMensaje(&lMsgs, "MSG_ADMIN_MENU_6")

/*! \def MSG_ADMIN_MENU_1_2
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_ADMIN_MENU_2_2
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_ADMIN_MENU_2_6
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_ADMIN_MENU_3_1
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_ADMIN_MENU_3_2_1
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_ADMIN_MENU_3_2_2
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_ADMIN_MENU_3_2_3
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_ADMIN_MENU_3_2_4
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_ADMIN_MENU_4_1
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_ADMIN_MENU_4_2
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_ADMIN_MENU_5_1
 *  \brief
 *
 *  Detailed decription should go here
 */
/*! \def MSG_ADMIN_MENU_5_1_1
 *  \brief
 *
 *  Detailed decription should go here
 */
/*! \def MSG_PRESS_KEY
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
#define MSG_ADMIN_MENU_1_2    getMensaje(&lMsgs, "MSG_ADMIN_MENU_1_2")
#define MSG_ADMIN_MENU_2_2    getMensaje(&lMsgs, "MSG_ADMIN_MENU_2_2")
#define MSG_ADMIN_MENU_2_6    getMensaje(&lMsgs, "MSG_ADMIN_MENU_2_6")//MB Febrero 2011
#define MSG_ADMIN_MENU_3_1    getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_1")
#define MSG_ADMIN_MENU_3_2_1  getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_1")
#define MSG_ADMIN_MENU_3_2_2  getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_2")
#define MSG_ADMIN_MENU_3_2_3  getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_3")
#define MSG_ADMIN_MENU_3_2_4  getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_4")
#define MSG_ADMIN_MENU_4_1    getMensaje(&lMsgs, "MSG_ADMIN_MENU_4_1")
#define MSG_ADMIN_MENU_4_2    getMensaje(&lMsgs, "MSG_ADMIN_MENU_4_2")
#define MSG_ADMIN_MENU_5_1    getMensaje(&lMsgs, "MSG_ADMIN_MENU_5_1")
#define MSG_ADMIN_MENU_5_2    getMensaje(&lMsgs, "MSG_ADMIN_MENU_5_2")
#define MSG_ADMIN_MENU_5_3    getMensaje(&lMsgs, "MSG_ADMIN_MENU_5_3")
//MB Julio 2009
#define MSG_ADMIN_MENU_3_2_5    getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_5")
#define MSG_ADMIN_MENU_3_2_6    getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_6")
#define MSG_ADMIN_MENU_3_2_7    getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_7")
#define MSG_ADMIN_MENU_3_2_8    getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_8")
#define MSG_ADMIN_MENU_3_2_9    getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_9")
#define MSG_ADMIN_MENU_3_2_10   getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_10")
//MB Septiembre 2009
#define MSG_ADMIN_MENU_3_2_11   getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_11")
#define MSG_ADMIN_MENU_3_2_12   getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_12")
#define MSG_ADMIN_MENU_3_2_13   getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_13")
#define MSG_ADMIN_MENU_3_2_14   getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_14")
#define MSG_ADMIN_MENU_3_2_15   getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_15")
#define MSG_ADMIN_MENU_3_2_16   getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_16")
#define MSG_ADMIN_MENU_3_2_17   getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_17")
#define MSG_ADMIN_MENU_3_2_18   getMensaje(&lMsgs, "MSG_ADMIN_MENU_3_2_18")


#define MSG_ADMIN_MENU_5_1_1    getMensaje(&lMsgs, "MSG_ADMIN_MENU_5_1_1")
#define MSG_PRESS_KEY         getMensaje(&lMsgs, "MSG_PRESS_KEY")

//MB febrero 2013
/*! \def MSG_DELETE_MENU_6
 *  \brief Admin menu option string 6/6
 *
 *  Shows "(3.3) Borrar archivo" cycling arround the line
 *
 */
#define MSG_DELETE_MENU_1  getMensaje(&lMsgs, "MSG_DELETE_MENU_1")
#define MSG_DELETE_MENU_2  getMensaje(&lMsgs, "MSG_DELETE_MENU_2")
#define MSG_DELETE_MENU_3  getMensaje(&lMsgs, "MSG_DELETE_MENU_3")
#define MSG_DELETE_MENU_4  getMensaje(&lMsgs, "MSG_DELETE_MENU_4")
#define MSG_DELETE_MENU_5  getMensaje(&lMsgs, "MSG_DELETE_MENU_5")
#define MSG_DELETE_MENU_6  getMensaje(&lMsgs, "MSG_DELETE_MENU_6")
//5.99M
#define MSG_DELETE_MENU_5_1  getMensaje(&lMsgs, "MSG_DELETE_MENU_5_1")
#define MSG_DELETE_MENU_5_2  getMensaje(&lMsgs, "MSG_DELETE_MENU_5_2")
#define MSG_DELETE_MENU_5_3  getMensaje(&lMsgs, "MSG_DELETE_MENU_5_3")

//MB Noviembre 2010
/*! \def MSG_DELETE_MENU_3_1
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_DELETE_MENU_3_2
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_DELETE_MENU_3_3
 *  \brief
 *
 *  Detailed decription should go here
 *
 */

#define MSG_DELETE_MENU_3_1    getMensaje(&lMsgs, "MSG_DELETE_MENU_3_1")
#define MSG_DELETE_MENU_3_2    getMensaje(&lMsgs, "MSG_DELETE_MENU_3_2")
#define MSG_DELETE_MENU_3_3    getMensaje(&lMsgs, "MSG_DELETE_MENU_3_3")

//MB Noviembre 2011
/*! \def MSG_TEST_MENU_1
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_TEST_MENU_2
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_TEST_MENU_3
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_TEST_MENU_4
 *  \brief
 *
 *  Detailed decription should go here
 *
 */

#define MSG_TEST_MENU_1    getMensaje(&lMsgs, "MSG_TEST_MENU_1")
#define MSG_TEST_MENU_2    getMensaje(&lMsgs, "MSG_TEST_MENU_2")
#define MSG_TEST_MENU_3    getMensaje(&lMsgs, "MSG_TEST_MENU_3")
#define MSG_TEST_MENU_4    getMensaje(&lMsgs, "MSG_TEST_MENU_4")


//MB Noviembre 2011
/*! \def MSG_FTPOPT_MENU_1
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def MSG_FTPOPT_MENU_2
 *  \brief
 *
 *  Detailed decription should go here
 *
 */


#define MSG_FTPOPT_MENU_1    getMensaje(&lMsgs, "MSG_FTPOPT_MENU_1")
#define MSG_FTPOPT_MENU_2    getMensaje(&lMsgs, "MSG_FTPOPT_MENU_2")

/*! \def MSG_CON_ERR_1
 *  \brief Mensaje de error.
 *
 *  Mensaje de error por forzar conexion en una caja sin conexion temporal.
 *
 */
 /*! \def MSG_CON_ERR_2
 *  \brief Mensaje de error.
 *
 *  Mensaje de error por forzar conexion en una caja sin conexion temporal.
 *
 */
 
#define MSG_CON_ERR_1		getMensaje(&lMsgs, "MSG_CON_ERR_1")
#define MSG_CON_ERR_2		getMensaje(&lMsgs, "MSG_CON_ERR_2")
#define MSG_CON_ERR_3		getMensaje(&lMsgs, "MSG_CON_ERR_3")
#define MSG_CON_ERR_4		getMensaje(&lMsgs, "MSG_CON_ERR_4")
#define MSG_CON_ERR_5		getMensaje(&lMsgs, "MSG_CON_ERR_5")
#define MSG_CON_ERR_6		getMensaje(&lMsgs, "MSG_CON_ERR_6")//MB 2011
#define MSG_CON_ERR_7		getMensaje(&lMsgs, "MSG_CON_ERR_7")
#define MSG_CON_ERR_8		getMensaje(&lMsgs, "MSG_CON_ERR_8")
#define MSG_CON_ERR_9		getMensaje(&lMsgs, "MSG_CON_ERR_9")

#define MSG_BAJA_0 getMensaje(&lMsgs, "MSG_BAJA_0")
#define MSG_BAJA_1 getMensaje(&lMsgs, "MSG_BAJA_1")

#define MSG_PAUSA_0 getMensaje(&lMsgs, "MSG_PAUSA_0")

#define MSG_CON_RED getMensaje(&lMsgs, "MSG_CON_RED")
#define MSG_OK getMensaje(&lMsgs, "MSG_OK")

#define MSG_ERROR getMensaje(&lMsgs, "MSG_ERROR")
#define MSG_ERRORSDK getMensaje(&lMsgs, "MSG_ERRORSDK")
#define MSG_BAD_DNS getMensaje(&lMsgs, "MSG_BAD_DNS")

#define MSG_CONEXION getMensaje(&lMsgs, "MSG_CONEXION")

#define MSG_CONEX_0 getMensaje(&lMsgs, "MSG_CONEX_0")
#define MSG_RTB_0 getMensaje(&lMsgs, "MSG_RTB_0")
#define MSG_RTB_1 getMensaje(&lMsgs, "MSG_RTB_1")
#define MSG_RTB_2 getMensaje(&lMsgs, "MSG_RTB_2")
#define MSG_RTB_3 getMensaje(&lMsgs, "MSG_RTB_3")
#define MSG_RTB_4 getMensaje(&lMsgs, "MSG_RTB_4")
#define MSG_RTB_5 getMensaje(&lMsgs, "MSG_RTB_5")
#define MSG_RTB_6 getMensaje(&lMsgs, "MSG_RTB_6")
#define MSG_RTB_7 getMensaje(&lMsgs, "MSG_RTB_7")
#define MSG_RTB_8 getMensaje(&lMsgs, "MSG_RTB_8")
#define MSG_RTB_ERR0 getMensaje(&lMsgs, "MSG_RTB_ERR0")
#define MSG_RTB_ERR1 getMensaje(&lMsgs, "MSG_RTB_ERR1")
#define MSG_RTB_ERR2 getMensaje(&lMsgs, "MSG_RTB_ERR2")

#define MSG_DNS_0 getMensaje(&lMsgs, "MSG_DNS_0")
#define MSG_DNS_1 getMensaje(&lMsgs, "MSG_DNS_1")

#define MSG_CAMBIO_0 getMensaje(&lMsgs, "MSG_CAMBIO_0")

#define MSG_MULTI_0 getMensaje(&lMsgs, "MSG_MULTI_0")
#define MSG_MULTI_1 getMensaje(&lMsgs, "MSG_MULTI_1")
#define MSG_MULTI_2_0 getMensaje(&lMsgs, "MSG_MULTI_2_0")
#define MSG_MULTI_2_1 getMensaje(&lMsgs, "MSG_MULTI_2_1")
//Marzo 2013
#define MSG_MULTI_3 getMensaje(&lMsgs, "MSG_MULTI_3")
#define MSG_MULTI_4 getMensaje(&lMsgs, "MSG_MULTI_4")

#define MSG_CANAL getMensaje(&lMsgs, "MSG_CANAL")
#define MSG_CANAL_CONECTADO getMensaje(&lMsgs, "MSG_CANAL_CONECTADO")
#define MSG_DESC_INI getMensaje(&lMsgs, "MSG_DESC_INI")
#define MSG_DESC_SW getMensaje(&lMsgs, "MSG_DESC_SW")
#define MSG_DESC_CUN getMensaje(&lMsgs, "MSG_DESC_CUN")
#define MSG_DESC_COR getMensaje(&lMsgs, "MSG_DESC_COR")
#define MSG_DESC_AUDIO getMensaje(&lMsgs, "MSG_DESC_AUDIO")
#define MSG_DESC_IDIOMA getMensaje(&lMsgs, "MSG_DESC_IDIOMA")//MB para descarga de idioma
#define MSG_DESC_CAN getMensaje(&lMsgs, "MSG_DESC_CAN")//MB Agosto 2009
#define MSG_CONECTA getMensaje(&lMsgs, "MSG_CONECTA")
#define MSG_DESC_ORD getMensaje(&lMsgs, "MSG_DESC_ORD")
#define MSG_DESC_SDK getMensaje(&lMsgs, "MSG_DESC_SDK")//mARZO 2013
#define MSG_UPSDK getMensaje(&lMsgs, "MSG_UPSDK")//mARZO 2013M
#define MSG_NO_EXISTE getMensaje(&lMsgs, "MSG_NO_EXISTE")
#define MSG_NO_EXISTE_1 getMensaje(&lMsgs, "MSG_NO_EXISTE_1")//MB Abril 2011
#define MSG_PROCESANDO getMensaje(&lMsgs, "MSG_PROCESANDO")
#define MSG_PUB getMensaje(&lMsgs, "MSG_PUB")
#define MSG_MUSICA getMensaje(&lMsgs, "MSG_MUSICA")
#define MSG_PURGADO getMensaje(&lMsgs, "MSG_PURGADO")//MB octubre 2010
#define MSG_REINICIO getMensaje(&lMsgs, "MSG_REINICIO")
#define MSG_MENU_REIN getMensaje(&lMsgs, "MSG_MENU_REIN")
#define MSG_PAUSA_CAM getMensaje(&lMsgs, "MSG_PAUSA_CAM")
//MB Noviembre 2011
#define MSG_FTP_0 getMensaje(&lMsgs, "MSG_FTP_0")
#define MSG_FTP_1 getMensaje(&lMsgs, "MSG_FTP_1")
#define MSG_FTP_2 getMensaje(&lMsgs, "MSG_FTP_2")
//MB Noviembre 2011
#define MSG_MACERROR_0 getMensaje(&lMsgs, "MSG_MACERROR_0")
#define MSG_MACERROR_1 getMensaje(&lMsgs, "MSG_MACERROR_1")
#define MSG_MACERROR_2 getMensaje(&lMsgs, "MSG_MACERROR_2")
#define MSG_MACERROR_3 getMensaje(&lMsgs, "MSG_MACERROR_3")
#define MSG_MACERROR_4 getMensaje(&lMsgs, "MSG_MACERROR_4")
#define MSG_MACERROR_5 getMensaje(&lMsgs, "MSG_MACERROR_5")
//5.99M
#define MSG_MACERROR_6 getMensaje(&lMsgs, "MSG_MACERROR_6")
#define MSG_MACERROR_7 getMensaje(&lMsgs, "MSG_MACERROR_7")
#define MSG_MACERROR_8 getMensaje(&lMsgs, "MSG_MACERROR_8")
#define MSG_AUTOMAC getMensaje(&lMsgs, "MSG_AUTOMAC")

//5.99M
#define MSG_AUTOMAC_1 getMensaje(&lMsgs, "MSG_AUTOMAC_1")
#define MSG_AUTOMAC_2 getMensaje(&lMsgs, "MSG_AUTOMAC_2")
#define MSG_AUTOMAC_3 getMensaje(&lMsgs, "MSG_AUTOMAC_3")
#define MSG_AUTOMAC_4 getMensaje(&lMsgs, "MSG_AUTOMAC_4")
#define MSG_AUTOMAC_5 getMensaje(&lMsgs, "MSG_AUTOMAC_5")
#define MSG_AUTOMAC_6 getMensaje(&lMsgs, "MSG_AUTOMAC_6")
#define MSG_AUTOMAC_7 getMensaje(&lMsgs, "MSG_AUTOMAC_7")
#define MSG_AUTOMAC_8 getMensaje(&lMsgs, "MSG_AUTOMAC_8")
#define MSG_AUTOMAC_9 getMensaje(&lMsgs, "MSG_AUTOMAC_9")
#define MSG_AUTOMAC_10 getMensaje(&lMsgs, "MSG_AUTOMAC_10")
#define MSG_AUTOMAC_11 getMensaje(&lMsgs, "MSG_AUTOMAC_11")
#define MSG_AUTOMAC_12 getMensaje(&lMsgs, "MSG_AUTOMAC_12")
#define MSG_AUTOMAC_13 getMensaje(&lMsgs, "MSG_AUTOMAC_13")
#define MSG_AUTOMAC_14 getMensaje(&lMsgs, "MSG_AUTOMAC_14")
#define MSG_AUTOMAC_15 getMensaje(&lMsgs, "MSG_AUTOMAC_15")
#define MSG_AUTOMAC_16 getMensaje(&lMsgs, "MSG_AUTOMAC_16")
#define MSG_AUTOMAC_17 getMensaje(&lMsgs, "MSG_AUTOMAC_17")
#define MSG_AUTOMAC_18 getMensaje(&lMsgs, "MSG_AUTOMAC_18")
#define MSG_AUTOMAC_19 getMensaje(&lMsgs, "MSG_AUTOMAC_19")
#define MSG_AUTOMAC_20 getMensaje(&lMsgs, "MSG_AUTOMAC_20")
#define MSG_AUTOMAC_21 getMensaje(&lMsgs, "MSG_AUTOMAC_21")
#define MSG_AUTOMAC_22 getMensaje(&lMsgs, "MSG_AUTOMAC_22")
#define MSG_AUTOMAC_23 getMensaje(&lMsgs, "MSG_AUTOMAC_23")
#define MSG_AUTOMAC_24 getMensaje(&lMsgs, "MSG_AUTOMAC_24")
#define MSG_INST_0 getMensaje(&lMsgs, "MSG_INST_0")
#define MSG_INST_1 getMensaje(&lMsgs, "MSG_INST_1")
#define MSG_INST_2 getMensaje(&lMsgs, "MSG_INST_2")
#define MSG_INST_3 getMensaje(&lMsgs, "MSG_INST_3")
#define MSG_INST_4 getMensaje(&lMsgs, "MSG_INST_4")
#define MSG_INST_5 getMensaje(&lMsgs, "MSG_INST_5")


#define MSG_WIFI_0 getMensaje(&lMsgs, "MSG_WIFI_0")
#define MSG_WIFI_1 getMensaje(&lMsgs, "MSG_WIFI_1")
#define MSG_WIFI_2 getMensaje(&lMsgs, "MSG_WIFI_2")//5.99A
//5.99M
#define MSG_WIFI_3 getMensaje(&lMsgs, "MSG_WIFI_3")
#define MSG_WIFI_4 getMensaje(&lMsgs, "MSG_WIFI_4")
#define MSG_WIFI_5 getMensaje(&lMsgs, "MSG_WIFI_5")
//Marzo 2013
#define MSG_TITULO_0 getMensaje(&lMsgs, "MSG_TITULO_0")
#define MSG_ARTISTA_0 getMensaje(&lMsgs, "MSG_ARTISTA_0")
#define MSG_ALBUM_0 getMensaje(&lMsgs, "MSG_ALBUM_0")
#define MSG_DURACION_0 getMensaje(&lMsgs, "MSG_DURACION_0")
//Noviembre 2014 5.99M
#define MSG_WIFI_LIST getMensaje(&lMsgs, "MSG_WIFI_LIST")
#define MSG_WIFI_NEW getMensaje(&lMsgs, "MSG_WIFI_NEW")
#define MSG_WIFI_NEW_1 getMensaje(&lMsgs, "MSG_WIFI_NEW_1")
#define MSG_WIFI_NEW_SSID getMensaje(&lMsgs, "MSG_WIFI_NEW_SSID")
#define MSG_WIFI_NEW_AUTH_MODE getMensaje(&lMsgs, "MSG_WIFI_NEW_AUTH_MODE")
#define MSG_WIFI_NEW_ENC_TYPE getMensaje(&lMsgs, "MSG_WIFI_NEW_ENC_TYPE")
#define MSG_LIST_INFO_1 getMensaje(&lMsgs, "MSG_LIST_INFO_1")
#define MSG_LIST_INFO_2 getMensaje(&lMsgs, "MSG_LIST_INFO_2")
#define MSG_LIST_INFO_3 getMensaje(&lMsgs, "MSG_LIST_INFO_3")
#define MSG_LIST_INFO_4 getMensaje(&lMsgs, "MSG_LIST_INFO_4")
#define MSG_LIST_INFO_5 getMensaje(&lMsgs, "MSG_LIST_INFO_5")
#define MSG_LIST_INFO_6 getMensaje(&lMsgs, "MSG_LIST_INFO_6")
#define MSG_LIST_INFO_7 getMensaje(&lMsgs, "MSG_LIST_INFO_7")
#define MSG_LIST_INFO_8 getMensaje(&lMsgs, "MSG_LIST_INFO_8")
#define MSG_WRONG_KEY getMensaje(&lMsgs, "MSG_WRONG_KEY")


/*! \def MSG_WAIT
 *  \brief Register process did not end successfully line 1
 *
 *  Shows "Espere por favor" centered in the line
 *
 */
#define MSG_WAIT     getMensaje(&lMsgs, "MSG_WAIT")

/*! \def MSG_REGOK_1
 *  \brief Register process ended successfully line 1
 *
 *  Shows "Pulse una tecla para continuar" scrolling left to right
 *
 */
#define MSG_TECLA_CONF   getMensaje(&lMsgs, "MSG_TECLA_CONF")

/*! \def MSG_REGOK_1
 *  \brief Register process ended successfully line 1
 *
 *  Shows "Pulse una tecla para continuar" scrolling left to right
 *
 */
#define MSG_NO_CON   getMensaje(&lMsgs, "MSG_NO_CON")

#define MSG_ACT_HORA getMensaje(&lMsgs, "MSG_ACT_HORA")

#define MSG_LIMPIA getMensaje(&lMsgs, "MSG_LIMPIA")

#define MSG_DATA_ERR getMensaje(&lMsgs, "MSG_DATA_ERR")

#define MSG_INI_ERR getMensaje(&lMsgs, "MSG_INI_ERR")

#define MSG_COR_ERR getMensaje(&lMsgs, "MSG_COR_ERR")

#define MSG_IDIOMA_ERR getMensaje(&lMsgs, "MSG_IDIOMA_ERR")//MB Julio 2009.

#define MSG_VAL_DEF getMensaje(&lMsgs, "MSG_VAL_DEF")

#define MSG_PASS_FTP getMensaje(&lMsgs, "MSG_PASS_FTP")

#define MSG_PASS_FTP_1 getMensaje(&lMsgs, "MSG_PASS_FTP_1")

#define MSG_BORRA getMensaje(&lMsgs, "MSG_BORRA")//MB Noviembre 2010

#define MSG_PURGA getMensaje(&lMsgs, "MSG_PURGA")//MB Noviembre 2010


#define MSG_HREPRO_0 getMensaje(&lMsgs, "MSG_HREPRO_0")//5.98

/*! \def ADMIN_PASSWORD
 *  \brief Admin password
 *
 *  This password is needed to enter de admin menu
 *
 */
#define ADMIN_PASSWORD  "11911"

/*! \def CONFIG_FILE
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
/*! \def REG_FILE
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
 /*! \def SERVERS_FILE
 *  \brief
 *
 *  Detailed decription should go here
 *
 */
#ifdef NETGEM
#define CONFIG_FILE   "/tmp/mnt/hda2/CNF/networkConfig"
#define RTB_CONFIG    "/tmp/mnt/hda2/CNF/RTBConfig"
#define REG_FILE      "/tmp/mnt/hda2/CNF/regFile"
#define SERVERS_FILE  "/tmp/mnt/hda2/CNF/serversConfig"
#define USER_DEF_FILE "/tmp/mnt/hda2/CNF/passConfig"
//#define CONTRACT_FILE  "/tmp/mnt/hda2/CNF/contract"//MB Febrero 2011
#define IFCONFIG_FILE  "/tmp/mnt/hda2/CNF/ip"//MB Septiembre 2011
//Fichero de configuración por defecto del modem.
#define RTB_INI_FILE  "/tmp/mnt/hda2/INI/RTB.INI"
//MB ENERO 2011
//Fichero de configuración
#define CFGFILE2 		"/tmp/mnt/hda2/INI/MY.INI"
#define MODEFTP         "/tmp/mnt/hda2/CNF/modeFtp"//MBNoviembre 2011
#else
//#define CONFIG_FILE   "network.ini"
//#define REG_FILE      "regFile.ini"
//#define SERVERS_FILE  "servers.ini"
#ifdef YUXING
#define CONFIG_FILE   "/root/CNF/networkConfig"
#define RTB_CONFIG    "/root/CNF/RTBConfig"
#define REG_FILE      "/root/CNF/regFile"
#define SERVERS_FILE  "/root/CNF/serversConfig"
#define USER_DEF_FILE "/root/CNF/passConfig"
#define RTB_INI_FILE  "/root/INI/RTB.INI"
//#define CONTRACT_FILE "/root/CNF/contract"//MB Febrero 2011
#define INSFILE 		"/root/CNF/MY.INS"//MB Febrero 2011
#define MODEFTP 		"/root/CNF/modeFtp"//MB NOVIEMBRE 2011
#define IFCONFIG_FILE  "/root/CNF/ip"//MB Septiembre 2011
#endif
#endif
//Para conexion wifi y 3G
#define WIFI_CONFIG   "/root/CNF/WIFIConfig"
#define MOBILE_CONFIG "/root/CNF/MobileConfig"
#define TELEFONICA_3G "/root/CNF/Telefonica.3g"
#define MOBILECONFIG_3G "/root/CNF/mobile3g.cnf"



/*! \def STRLEN
 *  \brief
 *
 *  Detailed decription goes here
 *
 */
#define STRLEN  128
//MB Noviembre 2010
//int menuConfig(int keypad, char *passwd, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, int(fnForce)(), int(fnLocalUpdate)(), void(fnClean)(), void(fnClearExit)(), void(fnCanalBlock)(), void(fnDateChanged)());
//MB Noviembre 2011

int menuConfig(int keypad, char *passwd, char *passwdA, char *passwdB, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, char *versionSw, int(fnForce)(), int(fnLocalUpdate)(), void(fnClean)(), void(fnClearExit)(), void(fnCanalBlock)(), void(fnDateChanged)(), void(fnDeleteOrdMenu)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)(), void(fnPurgarCunMenu)(), void(fncleanHardDisk)(), void(fnClearConfigParser)(),  void(fnParseConfigFile)());
//MB Noviembre 2011 pass b y mode FTP
//int firstConfig(int keypad, char *passwd, char *passwdA, char *passwdB, char *strVersion, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, char *strReg1, int nReg1, char *strReg2, int nReg2, void(fnClearConfigParser)(),  int(fnParseConfigFile)(), char *modeFtp);//MB ENERO 2011
int firstConfig(int keypad, char *passwd, char *passwdA, char *passwdB, char *strVersion, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, char *strReg1, int nReg1, char *strReg2, int nReg2, void(fnClearConfigParser)(),  int(fnParseConfigFile)(), char *modeFtp, int modeAuto);//5.99M
//int firstConfig(int keypad, char *passwd, char *passwdA,  char *passwdB, char *strVersion, char *strFTPServer, int nFTPServer, char *strUDPServer, int nUDPServer, char *strReg1, int nReg1, char *strReg2, int nReg2, void(fnClearConfigParser)(),  void(fnParseConfigFile)(), char(fnDamePuntoMontaje)());//MB ENERO 2011
int dateMenuConfig(int keypad);
int networkMenuConfig(int keypad, int mode);
int networkMenuConfigA(int keypad);//MB Enero 2011
//int networkMenuFTP(int keypad, char *strFtpIP, char *strUdpIP, int usb); //MB prueba noviembre 2010
int networkMenuFTP(int keypad, char *strFtpIP, char *strUdpIP, int mode); //MB prueba noviembre 2010
//int registerMenuConfig(int keypad, char *strReg1, int nReg1, char *strReg2, int nReg2);
int registerMenuConfig(int keypad, char *strReg1, int nReg1, char *strReg2, int nReg2, char *strNserie, char *strIdService);//5.99M
//int registerMenuConfigA(int keypad, char *strReg1, int nReg1, char *strReg2, int nReg2, int usb);//MB Enero 2011
int registerMenuConfigA(int keypad, char *strReg1, int nReg1, char *strReg2, int nReg2);//MB Enero 2011

void showWelcomeMsg(char *strVersion);

int configNetworkFromFile();

/*
  Escribe la configuracion en los archivos PPP
*/

void configuraEnlacePPP(char *usuario, char *password, char *dns1, char *dns2, char *modo, char *modoDNS);

/*
  Conecta usando ppp
*/

int conectaPPP(int nLine, int nLine1);

int checkIPAddr(char *ip, int mask, char *gw, char *dns1, char *dns2);

int esIPCorrecta(char *ip);


//MB Noviembre 2010
//int menuAdminDelete(int keypad, char *versionSw, void(fnDeleteOrdMenu)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)(), void(fnPurgarCunMenu)(), void(fncleanHardDisk)());
int menuAdminDelete(int keypad, char *versionSw, void(fnDeleteOrdMenu)(), int(fnLocalUpdate)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)(), void(fnPurgarCunMenu)(), void(fnCleanHardDisk)(), void(fnClean)());//5.99M
int menuAdminDeleteFile(int keypad, void(fnDeleteOrdMenu)(), void(fnDeleteCunMenu)(), void(fnDeleteCanMenu)());
int networkDefaultFTP(int keypad, char *strFtpIP, char *strUdpIP);//MB Enero 2011
int testUdp(void);//MB Noviembre 2011
int menuTest(int keypad);//MB Noviembre 2011
int testFTP(int mode);//MB Noviembre 2011
int testHttp(void);//MB Diciembre 2011
int menuFtpOpt(int keypad);
//int scanWifi(int keypad, int mode);
int scanWifi(int keypad);//5.99M
int isValidWifi(char *auth_mode, char *encrypt_type);//5.99M
//int connect3G(int keypad);
int changepwd3G(int keypad);
int changeConfig(int keypad);//febrero 2013
#ifdef YUXING
int networkDefaultFTPMAC(int keypad, char *strFtpIP, char *strUdpIP); //MB Febrero 2012
#endif
int compruebaRedWifi(void);
int menuAdminAutodiag(int keypad, char *versionSw);//5.99M
int menuAutoEst(int keypad);//5.98
int configuraConexion(int keypad, char *strUser, char *strPassw);//5.99M
int registerServersMenuConfig(int keypad, char *strFTPServer, char *nFTPServer, char *strUDPServer, char *nUDPServer, char *modeFTP, char *strIpFtp, char *strFTPmode);//5.99M
int menuSettings(int keypad, int(fnDateChanged)());//5.99M