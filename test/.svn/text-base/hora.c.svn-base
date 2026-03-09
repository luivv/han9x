#include <ystimer.h>
#include <stdio.h>

int main()
{
  TimeStruct hora;

  hora.year = (unsigned short) 07;
  hora.month = (unsigned short) 9;
  hora.day = (unsigned short) 21;

  hora.hour = hora.minute = hora.second = (unsigned short) 0;

  hora.dayofweek = (unsigned short) 5;

  YX_API_Timer_Init();

  if(YX_API_Timer_Set_Time(&hora) != 0){
    return -1;
  }
  else{
    if(YX_API_Timer_Get_Time(&hora) != 0)
      return -1;
    
    printf("Year %d Month %d Day %d Hour %d Minute %d Second %d\n", hora.year, hora.month, hora.day, hora.hour, hora.minute, hora.second);
  }

  return 0;

}

