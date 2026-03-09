#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <pthread.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#include <math.h>
#include <time.h>

#include <fcntl.h>
#include <errno.h>
#include <sys/mman.h>
#include <sys/soundcard.h>
#include <sys/ioctl.h>
#include <linux/ngtv.h>
#include <linux/fb.h>

#include <ctype.h>
#include <termios.h>
#include <signal.h>

#include <sys/wait.h>

#include <dirent.h>

int main(void)
{
/*  struct hostent *hen = NULL;
  int id, i = 0;
  
  while(hen == NULL && i < 3){
    hen = gethostbyname("m10.hilomusical.com");
    i++;
    sleep(3);
  }
  if(hen){
    id = open("/tmp/resolvedor", O_CREAT | O_TRUNC | O_WRONLY);
    if(id != -1){
      write(id, &(hen->h_length), sizeof(int));
      write(id, hen->h_addr_list[0], hen->h_length * sizeof(char));
      printf("RESOLVEDOR: host resuelto\n");
      close(id);
    }
    else
      return -1;
  }
  else
    return -1;*/
  
  struct stat st;
  
  	DIR *dirp;
	struct dirent *d;
	int f;
	char filename[30];
	
	dirp = opendir("/tmp/mnt/hda2/MP3");
	printf("Abierto\n");
	if(dirp == NULL) return 0;
	while((d = readdir(dirp)) != NULL) {
		if ((strcmp(d->d_name, ".")!=0) && ((strcmp(d->d_name, "..")!=0))) {
			strcpy(filename,"/tmp/mnt/hda2/CUNIAS/");
			strcat(filename,d->d_name);
			f = stat(filename, &st);
			printf("Leo 1: %s, stat = %i\n", filename,f);
			strcpy(filename,"/tmp/mnt/hda2/MP3/");
			strcat(filename,d->d_name);
			f = stat(filename, &st);
			printf("Leo 1: %s, stat = %i\n", filename,f);
		}
	}
	closedir(dirp);
  	return 0;
}
