#include <modemdef.h>
#include <stdio.h>
#include <unistd.h>

void YX_API_Modem_Init(void);
int YX_API_Modem_Get_Status(void);




int main(){
  int status, cont = 1;

  YX_API_Modem_Init();

  YX_API_Modem_Dial("908200220", "mizarrtb@telefonicanet", "rtbmizar");

  do{
    status = YX_API_Modem_Get_Status();

    switch(status){
    case MODEM_STATUS_NODEV:
    case MODEM_STATUS_NO_DIALTONE:
    case MODEM_STATUS_NO_CARRIER:
    case MODEM_STATUS_PASS_ERROR:
    case MODEM_STATUS_TIMEOUT:
    case MODEM_STATUS_ERROR:
      printf("Error\n");
      cont = 0;
      break;     
    case MODEM_STATUS_DIALING:
      printf("Marcando\n");
      break;
    case MODEM_STATUS_VERIFY:
      printf("Autenticando\n");
      break;
    case MODEM_STATUS_DIALOK:
      printf("Conexion correcta");
      
      break;
    }
    sleep(1);
  }while(cont == 1);

  return 0;
}      
    
