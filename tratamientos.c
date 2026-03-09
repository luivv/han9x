#include "tratamientos.h"
#include "HiloIP.h"

/*******************************************************************/
/*				  Ejecuci¢n de comandos del S.O.				 */
/*******************************************************************/
//
//void runCmd(char **argv)
//{
//	pid_t pid;
//
//	pid = fork();
//	
//	if (pid < 0) return;
//
//	if (pid == 0) execv(argv[0], argv);
//	else 
//	{
//		waitpid(pid, NULL, 0);
//		return;
//	}
//}

//MB Diciembre 2010
void runCmdPid(char **argv)
{
	pid_t pid;

	pid = fork();
	
	if (pid < 0) return;

	if (pid == 0) execv(argv[0], argv);
	else 
	{
		waitpid(pid, NULL, WNOHANG);
		return;
	}
}

void ejecutar(void *arg)
{
	//runCmd(arg);
	yos_systemcall_runSystemCMD(arg,NULL);
	pthread_exit(0);
}


/***************************************************************/
/*			   Funciones Para Mapeo de Ficheros			  */
/***************************************************************/

int mapFile(char *fileName, MappedFile *mf)
{
	int ret = 0;
	
	mf->fd = open(fileName, O_RDONLY);
 	 
	if (mf->fd >= 0) 
	{
	 if (fstat(mf->fd, &(mf->st)) != -1 && mf->st.st_size > 0)
	 {
	  mf->fdm = mmap(0, mf->st.st_size , PROT_READ, MAP_SHARED, mf->fd, 0);
	  if (mf->fdm != MAP_FAILED)
	   ret = 1;
	 }
	}
	
	return ret;
}

void unmapFile(MappedFile *mf)
{
	munmap(mf->fdm, mf->st.st_size);
	close(mf->fd);
}

int readMapLine(MappedFile *mf, char *buff, int *lineCounter, char *fakeRead, int *br)
{
	char chr;
	int count = 0;
	//TRACE(DEBUG_CRITICAL, " readMapLine 1!!!!!****\n");
	if (fakeRead==NULL)
	{
		//TRACE(DEBUG_CRITICAL, " readMapLine 2!!!!!****\n");
	 memset(buff, '\0', FILEBUFFSIZE);
	 //TRACE(DEBUG_CRITICAL, " readMapLine 2.1!!!!!****\n");
	 if (*br >= mf->st.st_size)
	 {
		 TRACE(DEBUG_CRITICAL, " Fen fichero 2.1!!!!!****\n");
		 return 0;
	 }
	 do
	 {
		 //TRACE(DEBUG_CRITICAL, " readMapLine 2.2!!!!!****\n");
	  chr = *((char*) (mf->fdm+(*br)));
	  //TRACE(DEBUG_CRITICAL, " Chr %c\n", chr);
	  (*br)++;
	  //TRACE(DEBUG_CRITICAL, " readMapLine 2.3!!!!!****\n");
	  if (count<FILEBUFFSIZE)
	   buff[count++] = chr;	   
	  //TRACE(DEBUG_CRITICAL, " readMapLine 2.4!!!!!****\n");
	 }
	 while ((*br<=mf->st.st_size)&&(chr!='\n'));
	 //TRACE(DEBUG_CRITICAL, " Chr %x\n", chr);
	 //TRACE(DEBUG_CRITICAL, " readMapLine 3!!!!!****\n");
	 //TRACE(DEBUG_CRITICAL, " BR %d\n", br);
	 //TRACE(DEBUG_CRITICAL, " size %d\n", mf->st.st_size);
	 //TRACE(DEBUG_CRITICAL, " count %d\n", count);
	 if (*br>=mf->st.st_size)
	  count--;
	 else
	  (*lineCounter)++;
	 //TRACE(DEBUG_CRITICAL, " count2 %d\n", count);
	}
	else
	{
		//TRACE(DEBUG_CRITICAL, " readMapLine 4!!!!!****\n");
	 strncpy(buff, fakeRead, FILEBUFFSIZE);
	 count = strlen(buff);
   	}
	//TRACE(DEBUG_CRITICAL, " readMapLine 5!!!!!****\n");
	return count;
}

/***************************************************************************/
/*		 Funci¢n para comprobar la existencia de fichero				 */
/***************************************************************************/

int quickCheckFile(char *fileName)
{
	FILE *fp;
	int res = 0;
	char buf[5];

	if ((fp=fopen(fileName,"r"))!=NULL)
	{
		if (fread(buf, 1, 1, fp)) res=1;
		fclose(fp);
	}

	return res;
}

int checkFile(char *fileName)
{
	int res = 0;
	
	struct stat st;	
	
	if (stat(fileName, &st)==0)
	{
	 if (st.st_size>0)
	  res = 1;
	}
	
	return res;
}

/***************************************************************/
/*					 Funci¢n strtok_rr						*/
/***************************************************************/

char* strtok_rr (char *s, char sep, char **nextp)
{
		char *result;

		if (s == NULL)
		 s = *nextp;
		while (*s == sep)
		 ++s;
		result = NULL;
		if (*s != '\0')
		{
		 result = s++;
		 while (*s != '\0')
		 if (*s++ == sep)
		 {
		  s[-1] = '\0';
		  break;
		 }
		 *nextp = s;
		}

		return result;
}

char* trim(char *line)
{
	char *ptr;

	if (line==NULL)
	 return NULL;
	
	for (ptr = &line[strlen(line)-1]; ptr > line; ptr--) 
	{
	 if (!isspace(*ptr))
	  break;
	}
	
	ptr[1] = '\0';

	for (ptr = line; *ptr && isspace(*ptr); ptr++);

	return(ptr);
}

int check_mounted (const unsigned char *directory)
{
	struct stat st;
	stat(directory, &st);
	return (st.st_ino == 1);
}

/***************************************************************/
/*			  Cclulo del c¢digo de Control				  */
/***************************************************************/

char getControlCode(long int number)
{
	char codes[] = {'T','R','W','A','G','M','Y','F','P','D','X','B',
			'N','J','Z','S','Q','V','H','L','C','K','E'};
			
	return codes[number%23];
}


/***************************************************************/
/*			  Pasa una cadena a mayúsculas				  */
/***************************************************************/
void toUpperString(char *s){
    int i=0;
    while(s[i]){
        s[i] = toupper(s[i]);
        i++;
    }
}
