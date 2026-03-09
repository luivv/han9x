#include "Internacionalizacion.h"

struct mensajes lMsgs;

void inicializa(struct mensajes *m)
{
  m->size = 0;
}

void addMensaje(struct mensajes *m, char *id, char *mensaje)
{
  int i, encontrado = 0;

  for(i = 0; ((i < m->size) && (!encontrado)); i++) 
    if(strcmp(m->lMensajes[i].identificador, id) == 0){ //ya hay un mensaje con ese id
      strcpy(m->lMensajes[i].msg, mensaje);
      encontrado = 1;
    }
  
  if(!encontrado){ //anyadimos un nuevo mensaje al final de la lista
    strcpy(m->lMensajes[m->size].identificador, id);
    strcpy(m->lMensajes[m->size].msg, mensaje);
    m->size++;
  }
}

char *getMensaje(struct mensajes *m, char *id)
{
  int i;

  for(i = 0; i < m->size; i++)
    if(strcmp(m->lMensajes[i].identificador, id) == 0)
      return m->lMensajes[i].msg;
  return "";
}

void mensajesDefecto(struct mensajes *m)
{
  m->size = 0;
  setIdioma(m, "ESPAÑOL");
  addMensaje(m, "MSG_INICIO_0", "Hilo Musical IP");//%y%1ON/OFF para comenzar");
  addMensaje(m, "MSG_CONF_0", "Indicar fecha y hora");
  addMensaje(m, "MSG_PASSWD_0", "Indicar contraseña");
  addMensaje(m, "MSG_REG1_0", "   Número de serie y letra   ");
  addMensaje(m, "MSG_REG2_0", "     Licencia y letra     ");
  addMensaje(m, "MSG_REG3_0", "%yIntroduzca código de instalación. ");//MB Marzo 2011
  addMensaje(m, "MSG_REG4_0", "%yIntroduzca número de local ");//MB Marzo 2011
  addMensaje(m, "MSG_RED1_0", "     Configuración de Red");
  addMensaje(m, "MSG_RED1_1", "          ¿Usar DHCP?: %%hS2SN_");
  addMensaje(m, "MSG_RED2_0", " Dirección IP del equipo ");
  addMensaje(m, "MSG_RED3_0", "      Máscara de red      ");
  addMensaje(m, "MSG_RED4_0", "     Puerta de enlace     ");
  addMensaje(m, "MSG_RED5_0", "%cPrimer servidor DNS    ");
  addMensaje(m, "MSG_RED6_0", "%cSegundo servidor DNS    ");
  addMensaje(m, "MSG_RED7_1", "        ¿Con conexión?: %hS2SN_");
  addMensaje(m, "MSG_RED8_0", "%cServidor FTP   ");
  addMensaje(m, "MSG_RED9_0", "%cServidor UDP   ");
  addMensaje(m, "MSG_REDA_0", "%cObteniendo IP...     ");
  addMensaje(m, "MSG_WAIT", "%cEspere por favor    ");
  addMensaje(m, "MSG_REDB_0", "Registrándose..."); 
  //5.99M
  //addMensaje(m, "MSG_REGOK_0", "Registro correcto");
  addMensaje(m, "MSG_REGOK_0", "%cCONEXIÓN");
  addMensaje(m, "MSG_REGOK_1", "%cY REGISTRO");
  addMensaje(m, "MSG_REGOK_2", "%cFINALIZADOS!");

  addMensaje(m, "MSG_BADREG_0", "%yERR-111:Registro incorrecto. ");
  addMensaje(m, "MSG_TECLA_CONF", "%yPulse una tecla para continuar. ");
  addMensaje(m, "MSG_BADREG_1", "%yOK reintentar / MENU cambiar datos. ");
  //MB Marzo 2011
  addMensaje(m, "MSG_BADNUMREG_0", "%yERR-112:Número incorrecto. ");
  addMensaje(m, "MSG_BAD_PASSWD_0", "%yERR-113:Contraseña errónea. ");
  addMensaje(m, "MSG_RED_ERR_1", "%cERR-213:IP     ");
  addMensaje(m, "MSG_RED_ERR_2", "%cERR-220:Máscara  ");
  addMensaje(m, "MSG_RED_ERR_3", "%cERR-232:GW-IP   ");
  addMensaje(m, "MSG_RED_ERR_4", "%cERR-237:GW inaccesible  ");
  addMensaje(m, "MSG_RED_ERR_5", "%cERR-250:DNS1   ");
  addMensaje(m, "MSG_RED_ERR_6", "%cERR-251:DNS2   ");
  addMensaje(m, "MSG_RED_ERR_7", "%cERR-211:IP FTP   ");
  addMensaje(m, "MSG_RED_ERR_8", "%cERR-212:IP UDP   ");
  addMensaje(m, "MSG_RED_ERR_9", "%cERR-233:RED-IP   ");
  addMensaje(m, "MSG_RED_ERR_10", "%cERR-234:GW-RED  ");
  addMensaje(m, "MSG_RED_ERR_11", "%cERR-235:DF-IP   ");
  addMensaje(m, "MSG_RED_ERR_12", "%cERR-236:GW-DF   ");
  addMensaje(m, "MSG_RED_ERR_13", "%cERR-231:RED DISTINTA    ");
  addMensaje(m, "MSG_NETERROR_0", "%cERR-240:Obteniendo IP   ");
  addMensaje(m, "MSG_MENU_INFO", "%ySeleccione con teclas arriba abajo y presione OK para entrar. ");
  addMensaje(m, "MSG_MENU_INFOAUT", "%ySelect using the up/down keys. Press Ok to enter. ");
  addMensaje(m, "MSG_MENU_INFODEL", "%ySeleccione con teclas arriba abajo y presione OK para entrar. ");//MB Agosto 2010
  addMensaje(m, "MSG_MENU_FILEDEL", "%ySeleccione con teclas arriba abajo y presione OK para entrar. ");//MB Agosto 2010
  addMensaje(m, "MSG_MENU_REIN", "Pulse OK para reintentar");
  addMensaje(m, "MSG_PAUSA_CAM", "%yo MENU para cambiar datos. ");
  addMensaje(m, "MSG_MENU_1", "(1) Forzar conexión");//MB febrero 2013

  //5.99M
  addMensaje(m, "MSG_MENU_2", "(2) Ajustes");
  //addMensaje(m, "MSG_MENU_2", "(2) Fecha y hora");//MB febrero 2013
  addMensaje(m, "MSG_MENU_3", "(3) Configuración");//MB febrero 2013
  addMensaje(m, "MSG_MENU_4", "(4) Mantenimiento");//MB febrero 2013
  addMensaje(m, "MSG_MENU_5", "(5) Info");//5.99M
  addMensaje(m, "MSG_SETTING_1", "(2.1) Fecha y hora");
  addMensaje(m, "MSG_SETTING_2", "(2.2) Idioma");
 
  addMensaje(m, "MSG_ADMIN_MENU_1", "(3.1) Modo conexión");//MB febrero 2013
  //addMensaje(m, "MSG_ADMIN_MENU_2", "(3.2) Revisar configuración");//MB febrero 2013
  //addMensaje(m, "MSG_ADMIN_MENU_3", "(3.3) Actualización local");//MB febrero 2013
  //addMensaje(m, "MSG_ADMIN_MENU_4", "(3.4) Limpiar");//MB febrero 2013
  //addMensaje(m, "MSG_ADMIN_MENU_5", "(3.5) Bloquear Canales");//MB febrero 2013
  //addMensaje(m, "MSG_ADMIN_MENU_6", "(3.6) Revisar FTP-UDP");//MB febrero 2013
  //addMensaje(m, "MSG_ADMIN_MENU_7", "(3.7) Modo FTP");//MB Marzo 2013
	//5.99M
  addMensaje(m, "MSG_ADMIN_MENU_2", "(3.2) WiFi");//MB febrero 2013
  addMensaje(m, "MSG_ADMIN_MENU_3", "(3.3) Bloquear Canales");//5.99J
  addMensaje(m, "MSG_ADMIN_MENU_4", "(3.4) Revisar FTP-UDP");//5.99J
  addMensaje(m, "MSG_ADMIN_MENU_5", "(3.5) Modo FTP");//5.99J
  addMensaje(m, "MSG_ADMIN_MENU_6", "(3.6) Revisar configuración");//5.99J

  addMensaje(m, "MSG_ADMIN_MENU_1_2", "        Conexión Finalizada           ");
  addMensaje(m, "MSG_ADMIN_MENU_2_2", "%yConfiguración red actualizada. ");
  addMensaje(m, "MSG_ADMIN_MENU_2_6", "%yConfiguración FTP-UDP actualizada. ");//MB Febrero 2011
  addMensaje(m, "MSG_ADMIN_MENU_3_1", "¡Actualizando!");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_1", "%y¡Contenidos actualizados! ");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_2", "%yNo hay dispositivo USB conectado. ");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_3", "%yMy.cor no disponible/incorrecto. ");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_4", "%yError inesperado en actualización. ");
  //By MB Julio 2009 
  addMensaje(m, "MSG_ADMIN_MENU_3_2_5", "%yMy.ini no disponible/incorrecto. "); 
  addMensaje(m, "MSG_ADMIN_MENU_3_2_6","%yMy.cun no disponible/incorrecto. ");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_7", "%yMy.cor y My.ini no disponibles/incorrectos. ");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_8", "%yMy.cor y My.cun no disponibles/incorrectos. ");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_9", "%yMy.ini y My.cun no disponibles/incorrectos.");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_10", "%yMy.cor, My.ini y My.cun no disponibles/incorrectos. ");
  //By MB Septiembre 2009
  addMensaje(m, "MSG_ADMIN_MENU_3_2_11", "%yMy.cor y My.can no disponibles/incorrectos. "); 
  addMensaje(m, "MSG_ADMIN_MENU_3_2_12", "%yMy.cor, My.ini y My.can no disponibles/incorrectos.");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_13", "%yMy.cor, My.cun y My.can no disponibles/incorrectos. ");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_14", "%yMy.ini y My.can no disponibles/incorrectos. ");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_15", "%yMy.ini, My.cun y My.can no disponibles/incorrectos.");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_16", "%yMy.cun y My.can no disponibles/incorrectos. ");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_17", "%yMy.can no disponibles/incorrectos.");
  addMensaje(m, "MSG_ADMIN_MENU_3_2_18", "%yMy.cor, My.ini, My.cun y My.can no disponibles/incorrectos. ");
  addMensaje(m, "MSG_ADMIN_MENU_4_1", "%y¡Limpiando configuración! ");
  addMensaje(m, "MSG_ADMIN_MENU_4_2", "%y¡Ficheros configuración borrados! ");
  addMensaje(m, "MSG_ADMIN_MENU_5_1", "Canal bloqueado");
  addMensaje(m, "MSG_ADMIN_MENU_5_2", "Canal activado");
  addMensaje(m, "MSG_ADMIN_MENU_5_3", "%yPulse Canal+ / Canal- o Menu para salir. ");
  addMensaje(m, "MSG_ADMIN_MENU_5_1_1", "¿Bloquear canal?: ");
  //5.99M
  //addMensaje(m, "MSG_DELETE_MENU_1", "(4.1) Purgado");//MB Noviembre 2010
  //addMensaje(m, "MSG_DELETE_MENU_2", "(4.2) Purgado cuñas");//MB Noviembre 2010
  //addMensaje(m, "MSG_DELETE_MENU_3", "(4.3) Borrar archivo");//MB Noviembre 2010
  //addMensaje(m, "MSG_DELETE_MENU_4", "(4.4) Seleccionar Idioma");//MB Noviembre 2010
  //addMensaje(m, "MSG_DELETE_MENU_5", "(4.5) IP Actual");//MB Septiembre 2011
  //addMensaje(m, "MSG_DELETE_MENU_6", "(4.6) Versión");//MB Septiembre 2011
  //addMensaje(m, "MSG_DELETE_MENU_3_1", "(4.3.1) My.ord ");//MB Noviembre 2010
  //addMensaje(m, "MSG_DELETE_MENU_3_2", "(4.3.2) My.cun ");//MB Noviembre 2010
  //addMensaje(m, "MSG_DELETE_MENU_3_3", "(4.3.3) My.can ");//MB Noviembre 2010
  addMensaje(m, "MSG_DELETE_MENU_1", "(4.1) Actualización local");//5.99J
  addMensaje(m, "MSG_DELETE_MENU_2", "(4.2) Limpiar");//5.99J
  addMensaje(m, "MSG_DELETE_MENU_3", "(4.3) Purgado");//5.99J
  addMensaje(m, "MSG_DELETE_MENU_4", "(4.4) Purgado spots");//5.99J
  addMensaje(m, "MSG_DELETE_MENU_5", "(4.5) Borrar archivo");//5.99J
  //addMensaje(m, "MSG_DELETE_MENU_6", "(4.6) Ejecutar orden USB");//5.99 siguiente version
  addMensaje(m, "MSG_DELETE_MENU_5_1", "(4.5.1) Ordenes");//5.99J
  addMensaje(m, "MSG_DELETE_MENU_5_2", "(4.5.2) AdSpots");//5.99J
  addMensaje(m, "MSG_DELETE_MENU_5_3", "(4.5.3)Programación Can");//5.99J
  addMensaje(m, "MSG_PRESS_KEY", "      Pulse OK para continuar         ");
  addMensaje(m, "MSG_CON_ERR_1", "Equipo temporalmente");
  addMensaje(m, "MSG_CON_ERR_2", "sin conexión a red");
  //MB Marzo 2011
  addMensaje(m, "MSG_CON_ERR_3", "ERR-2324:Imposible conectar");
  addMensaje(m, "MSG_CON_ERR_4", "%cERR-114:durante un FTP  ");
  addMensaje(m, "MSG_CON_ERR_5", "Error no controlado");
  addMensaje(m, "MSG_CON_ERR_6", "ERR-2320:Cable de red");//MB Marzo 2011
  addMensaje(m, "MSG_CON_ERR_7", "ERR-2321:Puerto");//MB Marzo 2011
  addMensaje(m, "MSG_CON_ERR_8", "%cERR-2322: Firewall    ");//MB Marzo 2011
  addMensaje(m, "MSG_CON_ERR_9", "%yERR-2323: Verificando conectividad ");//MB Marzo 2011
  addMensaje(m, "MSG_BAJA_0", "Equipo dado de baja");
  addMensaje(m, "MSG_BAJA_1", "Temporalmente");
  addMensaje(m, "MSG_PAUSA_0", "PAUSA");
  addMensaje(m, "MSG_CON_RED", "Configurando Red...");
  addMensaje(m, "MSG_OK", "OK");
  addMensaje(m, "MSG_ERROR", "%cERROR");
  addMensaje(m, "MSG_CONEXION", "Conexión en proceso");
  addMensaje(m, "MSG_CAMBIO_0", "%cCambiando de Canal           ");
  addMensaje(m, "MSG_MULTI_0", "Seleccionar idioma");
  addMensaje(m, "MSG_MULTI_1", "Idioma?:");
  addMensaje(m, "MSG_MULTI_2_0", "%yMensajes por defecto, pulse cualquier tecla");
  addMensaje(m, "MSG_MULTI_2_1", "ERR-310:Leyendo idioma");//MB Marzo 2011
  addMensaje(m, "MSG_MULTI_3", "Select language");
  addMensaje(m, "MSG_MULTI_4", "Language:");
  addMensaje(m, "MSG_CONEX_0", "    ¿Modo conexión?");
  addMensaje(m, "MSG_RTB_0", "%cNombre de usuario         ");
  addMensaje(m, "MSG_RTB_1", "%cClave de acceso       ");
  addMensaje(m, "MSG_RTB_2", "%cNúmero de teléfono          ");
  addMensaje(m, "MSG_RTB_3", "%cPrefijo si es necesario      ");
  addMensaje(m, "MSG_RTB_4", "%cModo obtencion DNS           ");
  addMensaje(m, "MSG_RTB_5", "%cModo autenticacion           ");
  addMensaje(m, "MSG_RTB_6", "%cCadena inicialización        ");
  addMensaje(m, "MSG_RTB_7", "%cConectando al equipo         ");
  addMensaje(m, "MSG_RTB_8", "Conexión correcta");
  addMensaje(m, "MSG_RTB_ERR0", "ERR130:Sin tono de marcado");//MB Marzo 2011
  addMensaje(m, "MSG_RTB_ERR1", "%yERR-320:Usuario / Password no valido. ");//MB Marzo 2011
  addMensaje(m, "MSG_RTB_ERR2", "%yERR-140:Conectando con equipo remoto. ");//MB Marzo 2011
  addMensaje(m, "MSG_DNS_0", "AUTOMATICO");
  addMensaje(m, "MSG_DNS_1", "MANUAL");
  addMensaje(m, "MSG_CANAL", "Canal %s%%r%%t%%1");
  addMensaje(m, "MSG_CANAL_CONECTADO", "Canal# %s%%r%%t%%1");
  addMensaje(m, "MSG_DESC_INI", "Descargando INI...");
  addMensaje(m, "MSG_DESC_SW", "Descargando SW...");
  addMensaje(m, "MSG_DESC_CUN", "Descargando CUN...");
  addMensaje(m, "MSG_DESC_COR", "Descargando COR...");
  addMensaje(m, "MSG_DESC_AUDIO", "Descargando Audio...");
  addMensaje(m, "MSG_CONECTA", "Conectando...");
  addMensaje(m, "MSG_DESC_ORD", "Descargando ORD...");
  addMensaje(m, "MSG_DESC_IDIOMA", "Descargando Idioma...");//MB Julio 2009.
  addMensaje(m, "MSG_DESC_CAN", "Descargando CAN...");//MB Agosto 2009
  addMensaje(m, "MSG_NO_EXISTE", "ERR-150:NO EXISTE FICHERO");//MB Marzo 2011
  addMensaje(m, "MSG_NO_EXISTE_1", "ERR-151:NO EXISTE DIRECTORIO");//MB Marzo 2011
  addMensaje(m, "MSG_PROCESANDO", "%cPROCESANDO         ");
  addMensaje(m, "MSG_PUB", "PUBLICIDAD");
  addMensaje(m, "MSG_MUSICA", "MUSICA");
  addMensaje(m, "MSG_PURGADO", "PURGADO");//MB Octubre 2010
  addMensaje(m, "MSG_REINICIO", "Reiniciando...");
  addMensaje(m, "MSG_NO_CON", "Caja sin conexión");
  addMensaje(m, "MSG_ACT_HORA", "%cActualizando fecha   ");
  addMensaje(m, "MSG_LIMPIA", " ¿Desea limpiar?: %%hS2SN_");
  addMensaje(m, "MSG_BORRA", " ¿Desea borrar?: %hS2SN_");//MB Noviembre 2010
  addMensaje(m, "MSG_PURGA", " ¿Desea purgar?: %hS2SN_");//MB Noviembre 2010
  addMensaje(m, "MSG_DATA_ERR", "ERR-118:Datos incorrectos");//MB Marzo 2011
  addMensaje(m, "MSG_BAD_DNS", "%cERR-252:DNS incorrecto");//MB Marzo 2011
  addMensaje(m, "MSG_NO_FILE0", "EJECUTABLE NO ENCONTRADO");
  addMensaje(m, "MSG_INI_ERR", "ERR-122:Fichero INI erróneo");//MB Marzo 2011
  addMensaje(m, "MSG_COR_ERR", "ERR-330:Sin canales válidos");//MB Marzo 2011
  addMensaje(m, "MSG_IDIOMA_ERR", "ERR-123:Idioma erróneo");//MB Marzo 2011
  addMensaje(m, "MSG_VAL_DEF", "Usados valores por defecto");
  addMensaje(m, "MSG_PASS_FTP", "%cDatos de conexión      ");
  addMensaje(m, "MSG_PASS_FTP_1", "           ¿Configurar?: %hS2SN_");
  addMensaje(m, "MSG_TEST_MENU_1", "(1) TEST UDP");//MB Noviembre 2011
  addMensaje(m, "MSG_TEST_MENU_2", "(2) TEST FTP");//MB Noviembre 2011
  addMensaje(m, "MSG_TEST_MENU_3", "(3) TEST HTTP");//MB Noviembre 2011
  addMensaje(m, "MSG_TEST_MENU_4", "(4) SALIR");//MB Noviembre 2011
  addMensaje(m, "MSG_FTPOPT_MENU_1", "(1) FTP ACTIVO");//MB Noviembre 2011
  addMensaje(m, "MSG_FTPOPT_MENU_2", "(2) FTP PASIVO");//MB Noviembre 2011
  addMensaje(m, "MSG_FTP_0", "               ACT");//MB Noviembre 2011
  addMensaje(m, "MSG_FTP_1", "               PASV");//MB Noviembre 2011
  addMensaje(m, "MSG_FTP_2", "%cModo FTP ");//MB Noviembre 2011
#ifdef YUXING
  addMensaje(m, "MSG_MACERROR_0", "160:EQUIPO YA REGISTRADO");//MB Noviembre 2011
  addMensaje(m, "MSG_MACERROR_1", "ERR-161:NO EXISTE MAC");//MB Noviembre 2011
  addMensaje(m, "MSG_MACERROR_2", "%yERR-162:NUMERO DE SERIE ERRONEO ");//MB Noviembre 2011
  addMensaje(m, "MSG_MACERROR_3", "ERR-162:EN HTTP");//MB Noviembre 2011
  //5.99M
  addMensaje(m, "MSG_MACERROR_6", "  163:SIN NUMERO DE SERIE  ");
  addMensaje(m, "MSG_MACERROR_7", "   164:ERROR WEB SERVICE   ");
  addMensaje(m, "MSG_AUTOMAC", " Auto Install?: %hY2YN_");//MB Febrero 2012
  addMensaje(m, "MSG_MACERROR_4", "  Llame atención al cliente  ");//MB Febrero 2012
  addMensaje(m, "MSG_MACERROR_5", " ");//MB Febrero 2012
  addMensaje(m, "MSG_MACERROR_8", "   165:NO EXISTE LICENCIA  ");//MB Febrero 2012
  addMensaje(m, "MSG_WIFI_0", "Redes no detectadas");
  addMensaje(m, "MSG_WIFI_1", "Elige nombre wifi");
  addMensaje(m, "MSG_WIFI_2", "¿Caracteres clave?");
  addMensaje(m, "MSG_WIFI_3", "%cDETECTANDO     ");
  addMensaje(m, "MSG_WIFI_4", "%cREDES WIFI... ");
  addMensaje(m, "MSG_WIFI_5", "%cTERMINAL SIN WIFI      ");

  //5.99M
	addMensaje(m, "MSG_WIFI_LIST", "%cRedes Detectadas    ");
	addMensaje(m, "MSG_WIFI_NEW", "NUEVA RED OCULTA");
	addMensaje(m, "MSG_WIFI_NEW_1", "%cNUEVA RED OCULTA");
	addMensaje(m, "MSG_WIFI_NEW_SSID", "%cIntroduzca SSID:");
	addMensaje(m, "MSG_WIFI_NEW_AUTH_MODE", "%cSeleccione modo:");
	addMensaje(m, "MSG_WIFI_NEW_ENC_TYPE", "Seleccione encriptación:");
	addMensaje(m, "MSG_LIST_INFO_1", "  Vol+ Arriba  -  Vol- Abajo ");
	addMensaje(m, "MSG_LIST_INFO_2", "  OK  Entrar     Menu Volver ");
	addMensaje(m, "MSG_LIST_INFO_3", "  OK  Acabar     Menu Volver ");
	addMensaje(m, "MSG_LIST_INFO_4", "    OK      Volver a intentar  ");
	addMensaje(m, "MSG_LIST_INFO_5", "%cMenu  Lista de redes ");
	addMensaje(m, "MSG_LIST_INFO_6", " OK   Seguir    Menu Volver ");
	addMensaje(m, "MSG_LIST_INFO_7", "%cOK   Seguir ");
	addMensaje(m, "MSG_LIST_INFO_8", "Can+ Avanzar   Can- Borrar");
	addMensaje(m, "MSG_WRONG_KEY", "%cClave incorrecta");

  addMensaje(m, "MSG_TITULO_0", "Titulo: ");
  addMensaje(m, "MSG_ARTISTA_0", "Artista: ");
  addMensaje(m, "MSG_ALBUM_0", "Album: ");
  addMensaje(m, "MSG_DURACION_0", "Duracion");
  addMensaje(m, "MSG_UPSDK", "        Actualizando SDK");
  addMensaje(m, "MSG_DESC_SDK", "Descargando SDK...");
  addMensaje(m, "MSG_ERRORSDK", "                   ERROR");
  addMensaje(m, "MSG_HREPRO_0", "%cFuera de Horario");//5.98
  addMensaje(m, "MSG_RED10_0", "Servidor FTP de emergencia");//5.98
  addMensaje(m, "MSG_RED11_0", "Servidor UDP de emergencia");//5.98
  addMensaje(m, "MSG_MENU_AUTOD_1", "%y(5.1) Estadisticas conexión ");
  addMensaje(m, "MSG_MENU_AUTOD_2", "(5.2) Estado HDD");
  addMensaje(m, "MSG_MENU_AUTOD_3", "(5.3) IP");

  //5.99M
  addMensaje(m, "MSG_MENU_AUTOD_4", "(5.4) Versión");
  addMensaje(m, "MSG_MENU_AUTOD_5", "(5.5) Test FTP-UDP");

  addMensaje(m, "MSG_MENU_AUTOD_1_1", "%y(5.1.1) Ultima conexión ");
  addMensaje(m, "MSG_MENU_AUTOD_1_2", "%y(5.1.2) Próxima conexión ");
  addMensaje(m, "MSG_MENU_AUTOD_1_3", "(5.1.3) Descargas");
  addMensaje(m, "MSG_MENU_AUTOD_1_4", "%y(5.1.4) Pendiente descarga ");

  //5.99M
  addMensaje(m, "MSG_AUTOMAC_1", "%c¡Bienvenido!  ");
  addMensaje(m, "MSG_AUTOMAC_2", "%c BUSCANDO  ");
  addMensaje(m, "MSG_AUTOMAC_3", "%cCONEXIÓN...");
  addMensaje(m, "MSG_AUTOMAC_4", "%cCONFIGURANDO       ");
  addMensaje(m, "MSG_AUTOMAC_5", "Pulsar Menú para");  
  addMensaje(m, "MSG_AUTOMAC_6", "cancelar e instalar");
  addMensaje(m, "MSG_AUTOMAC_7", "de manera manual");
  addMensaje(m, "MSG_AUTOMAC_8", "%cPaso 1 de 4...");
  addMensaje(m, "MSG_AUTOMAC_9", "%cPaso 2 de 4...");
  addMensaje(m, "MSG_AUTOMAC_10", "%cPaso 3 de 4...");
  addMensaje(m, "MSG_AUTOMAC_11", "%cPaso 4 de 4...");
  addMensaje(m, "MSG_AUTOMAC_12", "%cCABLE NO");
  addMensaje(m, "MSG_AUTOMAC_13", "%cDETECTADO  ");
  addMensaje(m, "MSG_AUTOMAC_14", "%c¿Configurar red WiFi        ");
  addMensaje(m, "MSG_AUTOMAC_15", "%c   ahora?");
  addMensaje(m, "MSG_AUTOMAC_16", "%cOK-SI     Menú-NO     ");
  addMensaje(m, "MSG_AUTOMAC_17", "%cREGISTRO...");
  addMensaje(m, "MSG_AUTOMAC_18", "%cRegistrado!                 ");
  addMensaje(m, "MSG_AUTOMAC_19", "%cError de conexión           ");
  addMensaje(m, "MSG_AUTOMAC_20", "%c¿Volver a intentar?     ");
  addMensaje(m, "MSG_AUTOMAC_21", "%cServidor no encontrado         ");
  addMensaje(m, "MSG_AUTOMAC_22", "%cMusic Box sin conexión        ");
  addMensaje(m, "MSG_AUTOMAC_23", "%cNo hay posibilidad de         ");
  addMensaje(m, "MSG_AUTOMAC_24", "%cdescarga de contenidos           ");
  addMensaje(m, "MSG_INST_0", "%cMenú de instalación       ");
  addMensaje(m, "MSG_INST_1", "%cPor favor introduce       ");
  addMensaje(m, "MSG_INST_2", "%cNúmero Serie    ");
  addMensaje(m, "MSG_INST_3", "%cLicencia");
  addMensaje(m, "MSG_INST_4", "%cServidor");
  addMensaje(m, "MSG_INST_5", "%cNIVEL DE SEÑAL    ");
#endif
}

void setIdioma(struct mensajes *m, char *idioma)
{
  if(strlen(idioma) < 21)
    strcpy(m->idioma, idioma);
}

int leeMensajes(struct mensajes *m, char *fichero)
{
  char linea[512];
  char *aux1;
  char *aux2;
  FILE *f;
  
  f = fopen(fichero, "r");
  if(fgets(linea, 512, f) != NULL){ //La primera linea es el idioma
    linea[strlen(linea)-1] = '\0';
    setIdioma(m, linea);
  }
  else
    return -1;
  while(fgets(linea, 512, f) != NULL){ //leemos linea a linea todos los mensajes
    if((aux1 = strchr(linea, ':')) == NULL)
      return -1;
    *(aux1++) = '\0'; //machacando que es gerundio, ya tenemos el identificador en linea
    if((aux1 = strchr(aux1, '"')) == NULL) //el mensaje ira en aux1
      return -1;
    aux1++; 
    if((aux2 = strchr(aux1, '"')) == NULL) //delimitado por ", en aux2 esta el final
      return -1;
    *aux2 = '\0';
    addMensaje(m, linea, aux1); //anyadimos el mensaje!
  }
  return 0;
}

int leeConfIdioma(void)
{
	char idioma[21], caux[21];
	FILE *Cfp, *aux;
	DIR *fDir;
	struct dirent *dirp;
	int encontrado = 0;

	mensajesDefecto(&lMsgs);
	if((Cfp = fopen(LANG_CONF, "r")) != NULL){
		fscanf(Cfp, "IDIOMA=%s", idioma); 
		if((fDir = opendir(PATH_LANGS)) != NULL){
			chdir(PATH_LANGS); 
			while(((dirp = readdir(fDir)) != NULL) && !encontrado){
				if(strcmp(dirp->d_name, ".") != 0 && strcmp(dirp->d_name, "..") != 0){
					if(strcmp(dirp->d_name, "MENSAJESHY.ENG") == 0 || strcmp(dirp->d_name, "MENSAJESHY.SPA") == 0 || strcmp(dirp->d_name, "MENSAJESHY.PT") == 0)
					{
						if((aux = fopen(dirp->d_name, "r")) != NULL){
							fscanf(aux, "%s", caux);
							if(strcmp(caux, idioma) == 0){ //hemos encontrado el fichero adecuado
								if(leeMensajes(&lMsgs, dirp->d_name) == 0) //todo bien
									encontrado = 1;
						}
						fclose(aux);
						}
					}
				}
			}
			closedir(fDir);
		}
		fclose(Cfp);
	}
	if(!encontrado) return -1;
	return 0;
}


int dameIdiomas(char idiomas[10][21])
{
  int n = 0;
  DIR *fDir;
  struct dirent *dirp;
  FILE *aux;
  char caux[100];
  
  if((fDir = opendir(PATH_LANGS)) != NULL){
    chdir(PATH_LANGS);
    while(((dirp = readdir(fDir)) != NULL)){
		if(strcmp(dirp->d_name, ".") != 0 && strcmp(dirp->d_name, "..") != 0){
			if(strcmp(dirp->d_name, "MENSAJESHY.ENG") == 0 || strcmp(dirp->d_name, "MENSAJESHY.SPA") == 0 || strcmp(dirp->d_name, "MENSAJESHY.PT") == 0)
			{
				if((aux = fopen(dirp->d_name, "r")) != NULL){
					 fscanf(aux, "%s", caux);
				if(isupper(caux[n])){
					strcpy(idiomas[n], caux);
					 n++;
				}
				fclose(aux);
				}
			}
		}
    }
    closedir(fDir);
  }
  return n;
}

	
    
    
      
    
    
    
    
