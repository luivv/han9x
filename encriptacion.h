#include <stdio.h>
#include "HiloIP.h"

//Clave para el cifrado / descifrado
#define CAESARKEY		24
//Longitud del alfabeto empleado en el cifrado / descifrado
#define ALPHABETLEN		63
#define ALPHABETLENMAC	64 //MB Diciembre 2011 Para MAC

void CaesarCrypt(char *string, int mode);
void CaesarDecrypt(char *string, int mode);
