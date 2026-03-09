#include <lcd.h>
#include <stdio.h>
#include <stdbool.h>
#include <unistd.h>


int capturaTeclaYuxing()
{
  static int tecla = FRP_KEY_NONE;
  int teclaActual;
  
  do{
    teclaActual = YX_API_FRP_Get_Key();
    if(teclaActual != tecla){ //Hay una pulsacion nueva
      tecla = teclaActual;
      if(tecla != FRP_KEY_NONE && tecla != FRP_KEY_NOT_SURPORT)
	return tecla;
    }
    
  }while(1);

  return 0;
}
      
      
      

  

int main(){
  int tecla;

  printf("Hola mundo\n");

  YX_API_FRP_Init();

  YX_API_LCD_Set_Display(true);
  
  YX_API_LCD_Print(0, "Hola mundo");
  YX_API_LCD_Print(1, "Hola mundo");

  tecla = YX_API_FRP_Get_Key();

  

  while(1){ 
    tecla = capturaTeclaYuxing();
    printf("Tecla %d\n", tecla);
  }
  return 0;
}

  
