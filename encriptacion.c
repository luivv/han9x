#include "encriptacion.h"
static char alphabet[ALPHABETLEN] = {'0','1','2','3','4','5',
                                     '6','7','8','9','A','B',
                                     'C','D','E','F','G','H',
                                     'I','J','K','L','M','N',
                                     'O','P','Q','R','S','T',
                                     'U','V','W','X','Y','Z',
                                     'a','b','c','d','e','f',
                                     'g','h','i','j','k','l',
                                     'm','n','ñ','o','p','q',
                                     'r','s','t','u','v','w',
									 'x','y','z'};

static char alphabetMac[ALPHABETLENMAC] = { '-','0','1','2','3','4','5',
                                     '6','7','8','9','A','B',
                                     'C','D','E','F','G','H',
                                     'I','J','K','L','M','N',
                                     'O','P','Q','R','S','T',
                                     'U','V','W','X','Y','Z',
                                     'a','b','c','d','e','f',
                                     'g','h','i','j','k','l',
                                     'm','n','ñ','o','p','q',
                                     'r','s','t','u','v','w',
									 'x','y','z'};//MB Diciembre 2011 para mac -


/***************************************************************/
/*			   Funciones de Cifrado / Descifrado			 */
/***************************************************************/
//MB Enero 2012 para el tipo de alfabeto
void CaesarCrypt(char *string, int mode)
{
	int i,j, pos;
	char logLine[128];
	for (i=0;i<strlen(string);i++)
	{
	 pos = -1;
	 if(mode)
	 {
		 for (j=0; j<ALPHABETLEN; j++)
		 {
		  if (string[i] == alphabet[j])
		  {
		   pos = j;
		   break;
		  }
		 }
		 
		 if (pos!=-1)
		  string[i] = alphabet[((pos+CAESARKEY)%ALPHABETLEN)];
		 else
		 {
		  sprintf(logLine, "CaesarDecrypt() ERROR: Caracter Invalido en Password (%c)", string[i]);
		  writeLog(logLine, 4, 1);
		}
	 }
	 else
	 {
		 for (j=0; j<ALPHABETLENMAC; j++)
		 {
		  if (string[i] == alphabetMac[j])
		  {
		   pos = j;
		   break;
		  }
		 }
		 
		 if (pos!=-1)
		  string[i] = alphabetMac[((pos+CAESARKEY)%ALPHABETLENMAC)];
		 else
		 {
		  sprintf(logLine, "CaesarDecrypt() ERROR: Caracter Invalido en Password (%c)", string[i]);
		  writeLog(logLine, 4, 1);
		}

	 }
	}
}
//MB Enero 2012 para el tipo de alfabeto
void CaesarDecrypt(char *string, int mode)
{
	int i,j, pos, alphaPos;
	char logLine[128];
	
	for (i=0;i<strlen(string);i++)
	{
	 pos = -1;
	 if(mode)
	 {
		 for (j=0; j<ALPHABETLEN; j++)
		 {
		  if (string[i] == alphabet[j])
		  {
			   pos = j;
			   break;
		  }
		 }
		 
		 if (pos!=-1)
		 {
		  alphaPos = pos - CAESARKEY;
		  if (alphaPos<0)
		   alphaPos+=ALPHABETLEN;
		  string[i] = alphabet[alphaPos%ALPHABETLEN];
		 }
		 else
		 {
		  sprintf(logLine, "CaesarCrypt() ERROR: Caracter Invalido en Password (%c)", string[i]);
		  writeLog(logLine, 4, 1);
		 }
	 }
	 else
	 {
		 for (j=0; j<ALPHABETLENMAC; j++)
		 {
		  if (string[i] == alphabetMac[j])
		  {
			   pos = j;
			   break;
		  }
		 }
			 
		 if (pos!=-1)
		 {
			  alphaPos = pos - CAESARKEY;
			  if (alphaPos<0)
			   alphaPos+=ALPHABETLENMAC;
			  string[i] = alphabetMac[alphaPos%ALPHABETLENMAC];
		 }
		 else
		 {
		  sprintf(logLine, "CaesarCrypt() ERROR: Caracter Invalido en Password (%c)", string[i]);
		  writeLog(logLine, 4, 1);
		 }
	 }
	}
}
