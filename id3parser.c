#include "id3parser.h"
/************************************************************************/
/*					 ID3 Tag Parser					*/
/* El parametro parsear permite decir si se desea parsear la cabecera	*/
/* o si con detectarla es suficiente (valor 0 o 1) (cec 23/05/2005)	*/
/************************************************************************/

ID3v1Tag id3v1Tag;

int parseID3Tag(int fd, int parsear)
{
	char tag[] = "TAG";
	char buffer[31];
	int id3TagType = 0;
	
	lseek(fd, -128, SEEK_END);
	
	memset(buffer, '\0', 30);
	read(fd, buffer, 3);
	if (strncmp(buffer, tag, 3)==0)
	{
	 if (!parsear)
	 {
	 	lseek(fd, 0, SEEK_SET);
	 	return 1;
	 }
	 
	 memset(&id3v1Tag, '\0', sizeof(ID3v1Tag));
	 id3TagType = 1;
	 memset(buffer, '\0', 30);
	 if (read(fd, buffer, 30)==30)
	 { 
	  buffer[30]='\0';
	  strncpy(id3v1Tag.track, buffer, strlen(buffer));
	  id3v1Tag.track[strlen(buffer)+1]='\0';
 	  
	  if (read(fd, buffer, 30)==30)
	  { 
	   buffer[30]='\0';
	   strncpy(id3v1Tag.artist, buffer, strlen(buffer));
	   id3v1Tag.artist[strlen(buffer)+1]='\0';
	   
   	   if (read(fd, buffer, 30)==30)
	   { 
		buffer[30]='\0';
		strncpy(id3v1Tag.album, buffer, strlen(buffer));
		id3v1Tag.album[strlen(buffer)+1]='\0';
		
			if (read(fd, buffer, 4)==4)
		{ 
		 buffer[4]='\0';
		 strncpy(id3v1Tag.year, buffer, strlen(buffer));
		 id3v1Tag.year[strlen(buffer)+1]='\0';
		
			 if (read(fd, buffer, 30)==30)
		 { 
		  buffer[30]='\0';
		  strncpy(id3v1Tag.comment, buffer, strlen(buffer));
		  id3v1Tag.comment[strlen(buffer)+1]='\0';
		  
		  if (read(fd, id3v1Tag.genre, 1)==1)
		   id3v1Tag.genre[1] = '\0';
		 }
		}
	   }
	  }
	 }
	}
	
	if ((parsear) && (!id3TagType)) memset(&id3v1Tag, '\0', sizeof(ID3v1Tag));

	lseek(fd, 0, SEEK_SET);
	
	return id3TagType;
}

int id3v1(int fd)
{
	char tag[] = "TAG";
	char buffer[31];
	
	lseek(fd, -128, SEEK_END);
	
	memset(buffer, '\0', 30);
	read(fd, buffer, 3);
	lseek(fd, 0, SEEK_SET);
	if (strncmp(buffer, tag, 3)==0)
	  return 1;

	return 0;
}

/********************************************************************************/
/* Funcion creada para parsear el ID3v2. De momento solo detecta esa cabecera	*/
/* y devuelve la longitud de la misma para que el mapeo posterior del fichero	*/
/* en memoria se la salte. Posteriormente se podrán parsear los campos de la	*/
/* misma.		Realizado por cec (23/03/2005)				*/
/********************************************************************************/

int parseID3V2Tag(int fd)
{
	int fin_cab = 0;
	int i;
	char buffer[100];
	char tag[] = "ID3";
	unsigned char aux;

	read(fd, buffer, 3);

	if (strncmp(buffer, tag, 3)==0)
	{
		read(fd, buffer, 3);
		for (i=4; i>0; i--) {
			read(fd, &aux, 1);
			sprintf(buffer, "%x", aux);
			fin_cab += (int) strtol(buffer, (char **)NULL, 16) * pow(128,i-1);
		}
		
		fin_cab += 10;
	}
	return fin_cab;
}





static unsigned int bitr_id3[] = {
    // MPEG 2 & 2.5
    0, 32, 48, 56, 64, 80, 96, 112, 128, 144, 160, 176, 192, 224, 256, 0,    // Layer I
    0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0,         // Layer II
    0, 8, 16, 24, 32, 40, 48, 56, 64, 80, 96, 112, 128, 144, 160, 0,         // Layer III
    // MPEG 1
    0, 32, 64, 96, 128, 160, 192, 224, 256, 288, 320, 352, 384, 416, 448, 0, // Layer I
    0, 32, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 384, 0,    // Layer II
    0, 32, 40, 48, 56, 64, 80, 96, 112, 128, 160, 192, 224, 256, 320, 0,     // Layer III
}, freq_id3[] = {
    22050, 24000, 16000, // MPEG 2
    44100, 48000, 32000, // MPEG 1
    32000, 16000, 8000,   // MPEG 2.5   have noot seen MPEG 2.5, so UNTESTED
    0,     0,     0,   // reserved
};

static unsigned long id3_parse_sync(unsigned char **ptr, unsigned int bytes)
{
    unsigned long value = 0;
    
    //assert(bytes == 4 || bytes == 5);
    if(bytes!=4 && bytes !=6) return value;
    
    switch (bytes) {
        case 5: value = (value << 4) | (*(*ptr)++ & 0x0f);
        case 4: value = (value << 7) | (*(*ptr)++ & 0x7f);
            value = (value << 7) | (*(*ptr)++ & 0x7f);
            value = (value << 7) | (*(*ptr)++ & 0x7f);
            value = (value << 7) | (*(*ptr)++ & 0x7f);
    }
    
    return value;
}

ID3FileInfo id3_file_info(char *filename){
    FILE *fptr;
    unsigned char *head, buffer[10];
    char id3v2[] = {0x49, 0x44, 0x33, 0x02, 0x00};   // ID3 V2
    unsigned int start = 0, temp = 0, found = 0;
    ID3FileInfo info;
    
    fptr = fopen(filename, "rb");
    
    if (!fptr) {
       // printf("Failed to open %s\n", filename);
        
        info.size = 0;
        return info;
    }
    head = buffer;
    fseek(fptr, 0, SEEK_END);
    info.size = ftell(fptr);
    fseek(fptr, 0, SEEK_SET);
    fread(buffer, sizeof(buffer), 1, fptr);
    // skip ID3V2 first
    if (memcmp(buffer, id3v2, sizeof(id3v2)) == 0) {
        head += 6;
        start = id3_parse_sync(&head, 4) + 10;
        fseek(fptr, start, SEEK_SET);
        head = buffer;
        fread(head, sizeof(unsigned char), 4, fptr);
        fclose(fptr);
    }
    else{
        // La cabecera se sincroniza con 11 bits a 1, o sea que puede empezar por 0xFFFX o 0xFFEX
        fseek(fptr, 0, SEEK_SET);
        while(!found){
            fread(buffer, sizeof(unsigned char), 1, fptr);
            if(temp){
                if((buffer[0] & 0xE0) == 0xE0)
                    found = 1;
                else
                    temp = 0;
            }
            else if(buffer[0]==0xFF)
                temp = 1;
            start++;
        }
        start -= 2;
        fseek(fptr, start, SEEK_SET);
        head = buffer;
        fread(head, sizeof(unsigned char), 4, fptr);
        fclose(fptr);
    }
    //TRACE(DEBUG_CRITICAL,"id3_file_info. Header: %02X%02X%02X%02X\n", head[0], head[1], head[2], head[3]);
    if (0xff == head[0] && 0xf0 == (head[1] & 0xf0)) {
        temp = head[1] % 16;
        
        //   version check MPEG 1/2... ( 0 = mpeg 2 / 1 = mpeg 1 )
        info.version = temp / 8;
        //   layer check.... normally ( tested: 1 = layer 3 / 2 = layer 2; untested: 3 = layer 1 )
        //   but we make layer 3 be realy 3:
        //   --->>> 4 - 1 = 3
        info.layer = 4 - (((temp / 4) % 2) * 2 + ((temp % 4) / 2));
        temp = head[2] % 16;
        //   bitrate info
        info.bitrate = bitr_id3[info.version * (3 * 16) + (info.layer - 1) * 16 + (head[2] / 16)];
        
        //   frequency info
        info.frequency = freq_id3[info.version * 3 + temp / 4];
        //   padding bit
        //   padb = (temp % 4) / 2;
        //   all header info over..... calculating frame size.
        //   frsz = (144000 * bitr / freq) + padb;
        //   no. of frames...
        //   frms = size / frsz;
        //   MPEG 2 Layer 3 seems to have twice more frames
        //   if (0 == vers && 3 == laye) frms = frms * 2;
        //   song length...
        info.time = (unsigned int)(((info.size - start) / info.bitrate) * 8.0F) + 500; // Añadimos 500ms para el redondeo
        
        //TRACE(DEBUG_CRITICAL,"id3_file_info. Informacion leida correctamente: %s\n", filename);
        
        return info;
    }
    
    
    //TRACE(DEBUG_CRITICAL,"id3_file_info. Error desconocido: %s\nSize: %u\n", filename, info.size);
    info.time = 0;
    return info;
}

ID3HeaderInfo id3_header_info(struct id3_tag const *tag){
    ID3HeaderInfo header;
    unsigned int i;
    struct id3_frame const *frame;
    id3_ucs4_t const *ucs4;
    id3_utf8_t *uutf8;
    
    static struct {
        char const *id;
        char const *label;
    } const info[] = {
        { ID3_FRAME_TITLE,  ("Title")     },
        { "TIT3",           ("Subtitle")  },  
        { "TCOP",           ("Copyright (C)") },  
        { "TPRO",           ("Produced (P)") }, 
        { "TCOM",           ("Composer")  },
        { ID3_FRAME_ARTIST, ("Artist")    },
        { "TPE2",           ("Orchestra") },
        { "TPE3",           ("Conductor") },
        { "TEXT",           ("Lyricist")  },
        { ID3_FRAME_ALBUM,  ("Album")     },
        { ID3_FRAME_TRACK,  ("Track")     },
        { ID3_FRAME_YEAR,   ("Year")      },
        { "TPUB",           ("Publisher") },
        { ID3_FRAME_GENRE,  ("Genre")     },
        { "TRSN",           ("Station")   },
        { "TENC",           ("Encoder")   },
    };
    
    for (i = 0; i < sizeof(info) / sizeof(info[0]); ++i) {
        union id3_field const *field;
        unsigned int nstrings, j;
        
        frame = id3_tag_findframe(tag, info[i].id, 0);
        if (frame == 0)
            continue;
        
        field    = id3_frame_field(frame, 1);
        nstrings = id3_field_getnstrings(field);
        
        for (j = 0; j < nstrings; ++j) {
            ucs4 = id3_field_getstrings(field, j);
            //assert(ucs4);
            if(!ucs4) break;
            
            if (strcmp(info[i].id, ID3_FRAME_GENRE) == 0)
                ucs4 = id3_genre_name(ucs4);
            
            /*uutf8 = id3_ucs4_utf8duplicate(ucs4);*/
			uutf8 = id3_ucs4_latin1duplicate(ucs4);
            if (uutf8 == 0)
                break;
            
            if (strcmp(info[i].id, ID3_FRAME_TITLE) == 0)
                sprintf(header.track, "%s", uutf8);
            else if (strcmp(info[i].id, ID3_FRAME_ARTIST) == 0)
                sprintf(header.artist, "%s", uutf8);
            else if (strcmp(info[i].id, ID3_FRAME_ALBUM) == 0)
                sprintf(header.album, "%s", uutf8);
            else if (strcmp(info[i].id, ID3_FRAME_YEAR) == 0)
                sprintf(header.year, "%s", uutf8);
            
            free(uutf8);
        }
    }
    
    return header;
}
