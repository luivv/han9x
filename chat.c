/**********************************************************************
;
;     Chat Program:

      This program deals with the MODEM:
           1)Initializes modem device: /dev/ttyS2
           2)Sends AT initialization commands specified in Telefonica config file
           3)Dial the phone number (ATDT) specified in Telefonica config file
;
;
;**********************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <termios.h>
#include <signal.h>
#include <sys/ioctl.h>
#include <sys/poll.h>
#include <sys/types.h>

#ifdef YUXING

#include <stdarg.h>
#include <string.h>
#include <ctype.h>
#define MODEM_DEVICE "/dev/ttyS2"

#endif

#ifdef NETGEM

#define MODEM_DEVICE "/dev/venus"

#endif

void display(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "  ");
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fflush(stderr);
}

#if 0
void debug(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    fprintf(stderr, "  ");
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fflush(stderr);
}
#else
#define debug(...)
#endif

int serial_init(int fd, int baudrate, int par, int bits, int hwf, int swf)
{
    struct termios tty;
    int err, speed;

    err = tcgetattr(fd, &tty);
    if (err < 0)
        return -1;

    switch(baudrate) {
    case 115200:
        speed = B115200;
        break;
    case 57600:
        speed = B57600;
        break;
    case 38400:
        speed = B38400;
        break;
    case 19200:
        speed = B19200;
        break;
    case 9600:
        speed = B9600;
        break;
    case 4800:
        speed = B4800;
        break;
    case 2400:
        speed = B2400;
        break;
    case 1200:
        speed = B1200;
        break;
    case 300:
        speed = B300;
        break;
    default:
        speed = -1;
        break;
    }

    if (speed >= 0) {
        cfsetispeed(&tty,speed);
        cfsetospeed(&tty,speed);
    }

    tty.c_iflag = 0;
    tty.c_oflag = 0;
    tty.c_lflag = NOFLSH;
    /* HUPCL: disconnect if all processes close the tty.
       CLOCAL: ignore the CD status (since we do send at commands even if we are
       not connected */
    tty.c_cflag &= ~(CSIZE|PARENB|PARODD|CRTSCTS);
    tty.c_cflag |= CLOCAL | CREAD | HUPCL;

    switch(bits) {
    case 5:
        tty.c_cflag |= CS5;
        break;
    case 6:
        tty.c_cflag |= CS6;
        break;
    case 7:
        tty.c_cflag |= CS7;
        break;
    default:
        tty.c_cflag |= CS8;
        break;
    }

    if (swf)
        tty.c_iflag |= IXON | IXOFF;

    if (hwf)
        tty.c_cflag |= CRTSCTS;

    if (par == 'E')
        tty.c_cflag |= PARENB;
    else if (par == 'O')
        tty.c_cflag |= PARODD;

#if 0
    printf("iflag=%o oflag=%o cflag=%o lflag=%o\n",
           tty.c_iflag,
           tty.c_oflag,
           tty.c_cflag,
           tty.c_lflag);
#endif

    err = tcsetattr(fd, TCSANOW, &tty);
    if (err < 0)
        return -1;

    return 0;
}

static void modem_flush(int fd)
{
    char buf[512];
    while(read(fd, buf, sizeof(buf)) > 0)
	;
}

static int modem_check(int fd, const char *match)
{
    char buf[256];
    int n;
    int i;
    struct pollfd pfds[1];
    pfds[0].fd = fd;
    pfds[0].events = POLLIN;
    if (poll(pfds, 1, 5000) < 0) {
	return 0;
    }
    n = read(fd, buf, sizeof(buf));
    if (n <= 0) {
	return 0;
    }
    /* Sanitize buffer content */
    for (i = 0 ; i < n ; i++) {
	switch (buf[i]) {
	    case '\r':
	    case '\n':
		buf[i] = '.';
	}
    }
    buf[n] = '\0';
/*
    if(strlen(match) == 0){
      display("modem_read:'%s'\n", buf);
      return 1;
    }*/
    display("modem_read:'%s' ('%s')\n", buf, match);
    if (strstr(buf, match)) {
	return 1;
    }
    return 0;
}

static int modem_get_connected_speed(int fd)
{
    const char *connected = "CONNECT ";
    const char *conn;
    char buf[512];
    int n, i, retry;
    struct pollfd pfds[1];
    int ret;
    
    usleep(300000);
    pfds[0].fd = fd;
    pfds[0].events = POLLIN;
    for (retry = 20; retry; retry --) {
	display("retry:%d\n", retry);
	ret = poll(pfds, 1, 3 * 1000);
	if (ret < 0) {
	    display("poll\n");
	    return -1;
	} else if (ret == 0) {
	    /* timeout */
	    display("timeout\n");
	    continue;
	}
	buf[0] = '\0';
	n = read(fd, buf, sizeof(buf));
	usleep(300000);
	n += read(fd, buf+n, sizeof(buf)-n);
	display("tamanyo buffer '%d'\n", sizeof(buf));
	if (n <= 0) {
	    if (errno == EAGAIN) {
		display("again!\n");
		continue;
	    }
	    display("read error:%d %m\n", n);
	    return -1;
	}
	/* Sanitize buffer content */
	for (i = 0 ; i < n ; i++) {
	    switch (buf[i]) {
		case '\r':
		case '\n':
		    buf[i] = '.';
	    }
	}
	buf[n] = '\0';
	display("modem_read:'%s'\n", buf);
	conn = strstr(buf, connected);
	if (conn) {
	    int speed = atoi(conn + strlen(connected));
	    display("connected speed: %d", speed);
	    return speed;
	}
#define if_found_return(string) {\
    if(strstr(buf, string)) { \
	display("\n" string);\
	return -1;\
    }\
}
#ifdef NETGEM
	if_found_return("BUSY");
	if_found_return("NO CARRIER");
	if_found_return("NO DIALTONE");
	if_found_return("NO ANSWER");
	if_found_return("DELAYED");
	if_found_return("BLACKLISTED");
	if_found_return("BLACKLIST FULL");
#endif
#undef if_found_return
    }
    return 0;
}

static int modem_dialog(int fd, const char *send_buf, const char *match)
{
    char buf[256];
    strncpy(buf, send_buf, sizeof(buf));
    if (strlen(buf)) {
	buf[strlen(buf) - 1] = '\0';
    }
    display("modem_write:'%s'\n", buf);
    write(fd, send_buf, strlen(send_buf));
    usleep(500000);
    return modem_check(fd, match);
}


//This function returns phone, prefix and initialization chain from config file
void dameDatos(char *phone, char *prefix, char *initialization_chain);

static int modem_start(void)
{
  int fd;
  char *tel;
  char *telefono, *prefijo, *cadena;
  
  telefono = (char *) malloc(sizeof(char) * 512);
  prefijo = (char *) malloc(sizeof(char) * 512);
  cadena = (char *) malloc(sizeof(char) * 512);
  tel = (char *) malloc(sizeof(char) * 15);
  dameDatos(telefono, prefijo, cadena);
  display("Phone number is: #%s#\n", telefono);
  display("Prefix is: #%s#\n", prefijo);
  display("Initialization string: #%s#\n", cadena);
  fd = open(MODEM_DEVICE, O_RDWR | O_NONBLOCK);
  serial_init(fd, 115200, 'N', 8, 1, 0);
  if (fd < 0) {
    display("\nerr:modem_open");
    return -1;
  }
  modem_flush(fd);

#ifdef YUXING
  
  if(!isprint(*cadena)){ //default initialization
    /* Reset */
    int timeouts = 20;
    while (!modem_dialog(fd, "ATZ\r", "OK") && timeouts > 0) {
      timeouts--;
      sleep(2);
      display("\nerr:modem_atz");
    }
    sleep(1);
    if (!modem_dialog(fd, "ATM0\r", "OK")) {
      display("\nerr:modem_atm0");
      return -1;
    }
    sleep(1);
  }
  else{
    display("No pillamos la cadena de inicializacion por defecto\n");
    strcat(cadena, "\r");
    if (!modem_dialog(fd, cadena, "OK")) {
      display("\nerr:modem_init");
      return -1;
    }
   }
  while(1){
    if (!modem_dialog(fd, "ATH0\r", "OK")) {
      display("\nerr:modem_ath0");
      sleep(3);
      continue;
    }

    sleep(3);

    if (!modem_dialog(fd, "ATH1\r", "OK")) {
      display("\nerr:modem_ath1");
      sleep(3);
      continue;
    }

    break;
  }
  
  sleep(1);

#else
#ifdef NETGEM

  if(!isprint(*cadena)){ //default initialization
    /* Reset */
    if (!modem_dialog(fd, "ATZ\r", "OK")) {
      display("\nerr:modem_atz");
      return -1;
    }
    if (!modem_dialog(fd, "ATM0\r", "OK")) {
      display("\nerr:modem_atm0");
      return -1;
    }
  }
  else{
    display("No pillamos la cadena de inicializacion por defecto\n");
    strcat(cadena, "\r");
    if (!modem_dialog(fd, cadena, "OK")) {
      display("\nerr:modem_init");
      return -1;
    }
  }

  /* Hang up */
  if (!modem_dialog(fd, "ATH\r", "OK")) {
    display("\nerr:modem_ath");
    return -1;
  }

#endif
#endif


  strcpy(tel, "ATDT");
  strcat(tel, prefijo);
  strcat(tel, telefono);
  strcat(tel, "\r");
  display("modem_write:'%s'\n", tel);
  write(fd, tel, strlen(tel));
  write(fd, "AT:R\r", 5);


  usleep(500000);
  //waits for link stablishment with the remote server and gets speed
  display("speed:%d\n", modem_get_connected_speed(fd));

  free(telefono);
  free(prefijo);
  free(cadena);
  free(tel);

  return fd;
}

void dameDatos(char *telefono, char *prefijo, char *cadena)
{
  int i;
  FILE *fp;
  char *aux;
#ifdef YUXING
  fp = fopen("/root/CNF/RTBConfig", "r");
#else
  fp = fopen("/tmp/mnt/hda2/CNF/RTBConfig", "r");
#endif
  
  if(fp != NULL){
    fscanf(fp, "USUARIO_RTB=%s\n", telefono);
    fscanf(fp, "CLAVE_RTB=%s\n", telefono);
    fscanf(fp, "TELEFONO=%s\n", telefono);
    fgets(prefijo, 512, fp);
    aux = prefijo;
    for(i = 0; prefijo[i] != '='; i++) ;
    prefijo = prefijo + i + 1;
    if(*prefijo == '\n' || *prefijo == ' ')
      *prefijo = '\0';
    else
      prefijo[strlen(prefijo) - 1] = '\0';
    strcpy(aux, prefijo);
    fgets(cadena, 512, fp);
    fgets(cadena, 512, fp);
    fgets(cadena, 512, fp);
    fgets(cadena, 512, fp);
    fgets(cadena, 512, fp);
    aux = cadena;
    for(i = 0; cadena[i] != '='; i++) ;
    cadena = cadena + i + 1;
    if(*cadena == '\n' || *cadena == ' ')
      *cadena = '\0';
    else
      cadena[strlen(cadena) - 1] = '\0';
    strcpy(aux, cadena);
    fclose(fp);
  }
}
  

int main(void)
{
    int modem_fd;
    modem_fd = modem_start();
    return 0;
}


