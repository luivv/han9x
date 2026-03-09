#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <net/if.h>

#include "ethernet.h"

char *getMAC(char *interfaz)
{
  int fd;
  struct ifreq ifr;
  char *MAC;

  fd = socket(AF_INET, SOCK_DGRAM, 0);

  ifr.ifr_addr.sa_family = AF_INET;
  strncpy(ifr.ifr_name, "eth0", IFNAMSIZ-1);

  if(ioctl(fd, SIOCGIFHWADDR, &ifr) != 0){
    return NULL;
  }

  close(fd);

  MAC = (char *) malloc(sizeof(char) * 18); 

  sprintf(MAC, "%.2X-%.2X-%.2X-%.2X-%.2X-%.2X",
         (unsigned char)ifr.ifr_hwaddr.sa_data[0],
         (unsigned char)ifr.ifr_hwaddr.sa_data[1],
         (unsigned char)ifr.ifr_hwaddr.sa_data[2],
         (unsigned char)ifr.ifr_hwaddr.sa_data[3],
         (unsigned char)ifr.ifr_hwaddr.sa_data[4],
         (unsigned char)ifr.ifr_hwaddr.sa_data[5]);

  return MAC;
}

/*

int main(){

  printf("La MAC es: %s\n", getMAC("eth0"));

}
*/
