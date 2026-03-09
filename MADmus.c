/********************************************************************
 ********************************************************************
 * @file MADmus.c
 * @brief Funciones MAD para ficheros de música
 * @author dvmc
 * @date 30-VIII-07
 * @details Funciones extraídas de HiloIP.c para la versión 4.0 del
 *	    proyecto HILO
 *          
 ********************************************************************
 ********************************************************************/
#include "MADmus.h"

#include "HiloIP.h"
#include "MADcom.h"
#include "id3parser.h"
#include "encriptacion.h"
#include "tratamientos.h"
#include "parserConfig.h"
#include "publicidad.h"
#include "mixer.h"
#include "ppp.h"
#include "Lista-Estatica.h"
#include "udp.h"
#include "AudioCom.h"

/** Declaracion de variables globales de otros modulos **/
/** VARIABLES GLOBALES DE MADcom.c **/

extern int checkHz;
extern int fileLength;
extern volatile int stopPlaying;

/** Fin declaracion de variables globales de otros modulos **/


/** @brief Se encarga de enviar los datos al descodificador (mad_stream_buffer) siempre y cuando no esté parado el flujo de reproducción
    @returns MAD_FLOW_CONTINUE
    @details Movida desde HiloIP.c para la versión 4.0
    		Deja de ser "static" para ser visible desde otros ficheros

*/
enum mad_flow input(void *data, struct mad_stream *stream)
{
	Buffer *buffer = data;
				
	if (stopPlaying)///Si se recibe señal de detener la reproducción se para y se devuelve una señal de STOP
		{
	 stopPlaying = 0;
	 return MAD_FLOW_STOP;
	}
	///En otro caso se continúa reproduciendo, sólo hace falta llamar a mad_stream_buffer
	checkHz = 1;
	fileLength = buffer->length;
	
	mad_stream_buffer(stream, buffer->start, buffer->length);
	stopPlaying = 1;
		 
	return MAD_FLOW_CONTINUE;
}


/** @brief se inicializa el fichero MP3, se reproduce y finaliza
    @param referencia el punto de inicio de la info de audio a decodificar
    @param longitud de la info de audio cargada en memoria
    @returns  estado devuelto por  mad_decoder_run
    @details Movida desde HiloIP.c
    		Deja de ser "static" para ser visible desde otros ficheros
    		El fichero mp3 está cargado en memoria
	
*/
int decode(unsigned char const *start, unsigned long length)
{
  //TRACE(DEBUG_CRITICAL, "Iniciando función decode\n");
	struct buffer buffer;
	//TRACE(DEBUG_CRITICAL, "Buffer creado\n");
	struct mad_decoder decoder;
	//TRACE(DEBUG_CRITICAL, "Decoder creado\n");
	int result;///< resultado de la decodificación (valor que indica código de error)

	/// initialize our private message structure */

	buffer.start  = start;
	buffer.length = length;

	/// configure input, output, and error functions */

	TRACE(DEBUG_CRITICAL, "Antes de mad_decoder_init en decode\n");
	
	mad_decoder_init(&decoder, &buffer,
			input,
//#ifdef NETGEM
			0 /* header */,
/*#endif
#ifdef YUXING
			decode_header,
#endif*/
			0 /* filter */, output,
			error, 0 /* message */);
	
	/// start decoding */
	
	TRACE(DEBUG_CRITICAL, "Antes de mad_decoder_run en decode\n");

	result = mad_decoder_run(&decoder, MAD_DECODER_MODE_SYNC);

	/// release the decoder */
	
	TRACE(DEBUG_CRITICAL, "Antes de mad_decoder_finish en decode\n");

	mad_decoder_finish(&decoder);
	
	return result;
}
