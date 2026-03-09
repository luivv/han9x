#include <stdio.h>
#include <stdlib.h>
#include <bits/types.h>
#include <linux/types.h>


int main(int argc, char **argv){

  int auxIP1, auxIP2, auxIP3, auxIP4;
  int auxMask1, auxMask2, auxMask3, auxMask4;
  int auxGW1,auxGW2, auxGW3, auxGW4; 
  u_int8_t mask[4], IP[4], GW[4];
  int res;

  sscanf(argv[1], "%d.%d.%d.%d", &auxIP1, &auxIP2, &auxIP3, &auxIP4);
  IP[0] = auxIP1;
  IP[1] = auxIP2;
  IP[2] = auxIP3;
  IP[3] = auxIP4;

  sscanf(argv[2], "%d.%d.%d.%d", &auxMask1, &auxMask2, &auxMask3, &auxMask4);
  mask[0] = auxMask1;
  mask[1] = auxMask2;
  mask[2] = auxMask3;
  mask[3] = auxMask4;

  sscanf(argv[3], "%d.%d.%d.%d", &auxGW1, &auxGW2, &auxGW3, &auxGW4);
  GW[0] = auxGW1;
  GW[1] = auxGW2;
  GW[2] = auxGW3;
  GW[3] = auxGW4;

  printf("%x, %x, %x, %x, %x, %d\n", IP[3], mask[3], GW[3], IP[3] & mask[3], GW[3] & mask[3], (IP[3] & mask[3]) != (GW[3] & mask[3]) );
  

  if( ((IP[3] & mask[3]) != (GW[3] & mask[3])) ||
      ((IP[2] & mask[2]) != (GW[2] & mask[2])) ||
      ((IP[1] & mask[1]) != (GW[1] & mask[1])) ||
      ((IP[0] & mask[0]) != (GW[0] & mask[0])) )
    printf("No estan en la misma red\n");
  else
    printf("Estan en la misma red\n");
  return 0;
}
  

  

  

  
