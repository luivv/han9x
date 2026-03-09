#include <stdlib.h>
#include <net/if.h>
#include <sys/ioctl.h>
#include <stdio.h>
#include <netinet/in.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>

int dhcpCompletado(void)
{
  //FILE *aux;
  struct ifconf iconf;
  struct ifreq *interfaces;
  struct sockaddr ip;
  //struct in_addr ipaddr;
  char buf[sizeof(struct ifreq)*20];
  int fd, i = 0;

  //aux = fopen(PPP_SIGNAL_CONNECTED, "r");
  //if(aux){
  //  fclose(aux);
  iconf.ifc_len = sizeof(struct ifreq)*20;
  iconf.ifc_buf = buf;
  if((fd = socket(AF_INET, SOCK_DGRAM, 0)) == -1){
    printf("dhcpCompletado():Error al abrir el socket\n");
    return 1; //ante la duda...
  }
  if(ioctl(fd, SIOCGIFCONF, &iconf) < 0){
    printf("dhcpCompletado():Error al hacer el ioctl\n");
    close(fd);
    return 1;
  }
  if(iconf.ifc_len == sizeof(struct ifreq)*20){
    printf("dhcpCompletado():Buffer insuficiente\n");
    return 1;
  }
  interfaces = iconf.ifc_req;
  for(i = 0; i < iconf.ifc_len/sizeof(struct ifreq); i++){
    if(strcmp(interfaces->ifr_name, "eth0") == 0){
      ip = interfaces->ifr_addr;
      /*memset(&ipaddr, 0, sizeof(struct in_addr));
      ipaddr.s_addr = ((unsigned char)(ip.sa_data[5] << 24) ) |
	((unsigned char)(ip.sa_data[4] << 16)) |
	((unsigned char)(ip.sa_data[3] << 8)) |
	((unsigned char)(ip.sa_data[2]));*/
      
      
      //printf("Direccion IP: %s\n", inet_ntoa(ipaddr));
      //printf("Direccion IP: %s\n", inet_ntoa(ip));
      
      close(fd);
      return 1;
    }
    interfaces++;
  }
  close(fd);
  return 0;
}


int main(){
  int timeouts = 0;
  system("dhcpcd -Hd eth0 &");
  do{
    sleep(1);
    timeouts++;
  }while(!dhcpCompletado() && timeouts < 15);
  
}
