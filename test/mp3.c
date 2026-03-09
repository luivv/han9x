#include <mad.h>
#include <audio.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>
//#include <error.h>
#include <stdarg.h>
#include <errno.h>
#include <player.h>
#include <resample.h>

#define FREQ_TOLERANCE 2

typedef struct buffer 
{
	unsigned char const *start;
	unsigned long length;
} Buffer;

audio_ctlfunc_t *command;
struct audio_stats stats;

void error(char const *id, char const *format, ...)
{
  int err;
  va_list args;

  err = errno;

  /*if (on_same_line)
    message("\n");*/

  if (id)
    fprintf(stderr, "%s: ", id);

  va_start(args, format);

  if (*format == ':') {
    if (format[1] == 0) {
      format = va_arg(args, char const *);
      errno = err;
      perror(format);
    }
    else {
      errno = err;
      perror(format + 1);
    }
  }
  else {
    vfprintf(stderr, format, args);
    fputc('\n', stderr);
  }

  va_end(args);
}



static
enum mad_flow decode_output(void *data, struct mad_header const *header,
			    struct mad_pcm *pcm)
{
  struct player *player = data;
  struct output *output = &player->output;
  mad_fixed_t const *ch1, *ch2;
  unsigned int nchannels;
  union audio_control control;

  ch1 = pcm->samples[0];
  ch2 = pcm->samples[1];

  switch (nchannels = pcm->channels) {
  case 1:
    ch2 = 0;
    if (output->select == PLAYER_CHANNEL_STEREO) {
      ch2 = ch1;
      nchannels = 2;
    }
    break;

  case 2:
    switch (output->select) {
    case PLAYER_CHANNEL_RIGHT:
      ch1 = ch2;
      /* fall through */

    case PLAYER_CHANNEL_LEFT:
      ch2 = 0;
      nchannels = 1;
      /* fall through */

    case PLAYER_CHANNEL_STEREO:
      break;

    default:
      if (header->mode == MAD_MODE_DUAL_CHANNEL) {
	if (output->select == PLAYER_CHANNEL_DEFAULT) {
	  if (player->verbosity >= -1) {
	    error("output",
		  ("no channel selected for dual channel; using first"));
	  }

	  output->select = -PLAYER_CHANNEL_LEFT;
	}

	ch2 = 0;
	nchannels = 1;
      }
    }
  }

  if (output->channels_in != nchannels ||
      output->speed_in != pcm->samplerate) {
    unsigned int speed_request;

    if (player->verbosity >= 1 &&
	pcm->samplerate != header->samplerate) {
      error("output", ("decoded sample frequency %u Hz"),
	    pcm->samplerate);
    }

    speed_request = output->speed_request ?
      output->speed_request : pcm->samplerate;

    audio_control_init(&control, AUDIO_COMMAND_CONFIG);

    control.config.channels  = nchannels;
    control.config.speed     = speed_request;
    control.config.precision = output->precision_in;
    
    printf("Precision %d, canales %d, speed %d\n", control.config.precision, control.config.channels, control.config.speed);


    if (output->command(&control) == -1) {
      error("output", audio_error);
      return MAD_FLOW_BREAK;
    }

    output->channels_in  = nchannels;
    output->speed_in     = pcm->samplerate;

    output->channels_out  = control.config.channels;
    output->speed_out     = control.config.speed;
    output->precision_out = control.config.precision;

    if (player->verbosity >= -1 &&
	output->channels_in != output->channels_out) {
      if (output->channels_in == 1)
	error("output", ("mono output not available; forcing stereo"));
      else {
	error("output", ("stereo output not available; using first channel "
			  "(use -m to mix)"));
      }
    }

    if (player->verbosity >= -1 &&
	output->precision_in &&
	output->precision_in != output->precision_out) {
      error("output", ("bit depth %u not available; using %u"),
	    output->precision_in, output->precision_out);
    }

    if (player->verbosity >= -1 &&
	speed_request != output->speed_out) {
      error("output", ("sample frequency %u Hz not available; using %u Hz"),
	    speed_request, output->speed_out);
    }
    
    /* check whether resampling is necessary */
    /*
    if (abs(output->speed_out - output->speed_in) <
	(long) FREQ_TOLERANCE * output->speed_in / 100) {
      if (output->resampled) {
	resample_finish(&output->resample[0]);
	resample_finish(&output->resample[1]);

	free(output->resampled);
	output->resampled = 0;
      }
    }
    else {
      if (output->resampled) {
	resample_finish(&output->resample[0]);
	resample_finish(&output->resample[1]);
      }
      else {
	output->resampled = malloc(sizeof(*output->resampled));
	if (output->resampled == 0) {
	  error("output",
		("not enough memory to allocate resampling buffer"));

	  output->speed_in = 0;
	  return MAD_FLOW_BREAK;
	}
      }

      if (resample_init(&output->resample[0],
			output->speed_in, output->speed_out) == -1 ||
	  resample_init(&output->resample[1],
			output->speed_in, output->speed_out) == -1) {
	error("output", ("cannot resample %u Hz to %u Hz"),
	      output->speed_in, output->speed_out);

	free(output->resampled);
	output->resampled = 0;

	output->speed_in = 0;
	return MAD_FLOW_BREAK;
      }
      else if (1) {
	printf("resampling %u Hz to %u Hz",
	      output->speed_in, output->speed_out);
      }
    }
    */
  }
    
  audio_control_init(&control, AUDIO_COMMAND_PLAY);

  if (output->channels_in != output->channels_out)
    ch2 = (output->channels_out == 2) ? ch1 : 0;

  /*
  if (output->resampled) {
    printf("Resampleando\n");
    control.play.nsamples = resample_block(&output->resample[0],
					   pcm->length, ch1,
					   (*output->resampled)[0]);
    control.play.samples[0] = (*output->resampled)[0];

    if (ch2 == ch1)
      control.play.samples[1] = control.play.samples[0];
    else if (ch2) {
      resample_block(&output->resample[1], pcm->length, ch2,
		     (*output->resampled)[1]);
      control.play.samples[1] = (*output->resampled)[1];
    }
    else
      control.play.samples[1] = 0;
  }
  else {
  */
    printf("No ha sido resampleada\n");
    control.play.nsamples   = pcm->length;
    control.play.samples[0] = ch1;
    control.play.samples[1] = ch2;
    //}

  control.play.mode  = output->mode;
  control.play.stats = &player->stats.audio;
  #if 0
  error("output", ("nsamples= %d"),
	      control.play.nsamples);
  #endif
  
    if (output->command(&control) == -1) {
    error("output", audio_error);
    return MAD_FLOW_BREAK;
  }
  ++player->stats.play_framecount;
  mad_timer_add(&player->stats.play_timer, header->duration);

  /*if (player->verbosity > 0)
    show_status(&player->stats, header, 0, 0);*/

  return MAD_FLOW_CONTINUE;
}


int stopPlaying = 0;

enum mad_flow output(void *data, struct mad_header const *header,
			    struct mad_pcm *pcm)
{
  mad_fixed_t const *ch1, *ch2;
  unsigned int nchannels;
  union audio_control control;
  static int i = 0;



    
  ch1 = pcm->samples[0];
  ch2 = pcm->samples[1];

  //  printf("Output, numero de muestras %d rate %d\n", pcm->length, pcm->samplerate);
  
  switch (nchannels = pcm->channels) {
  case 1:
    ch2 = 0;
    //printf("Tengo un canal\n");
    break;
  case 2: //STEREO POR DEFECTO
    /*ch1 = ch2;
    //printf("Tengo dos canales\n");
    nchannels = 2;*/
    break;
  default:
    ch2 = 0;
    printf("Entro en default\n");
    nchannels = 1;
    break;
  }
  
  if(i == 0){
  
    audio_control_init(&control, AUDIO_COMMAND_CONFIG);

    control.config.channels  = nchannels;
    control.config.speed     = pcm->samplerate;
    control.config.precision = 0;
    
    
    if( command(&control) == -1){
      printf("Error %s\n", audio_error);
      return -1;
    }

    i++;
  }

  //printf("Antes del play\n");

  audio_control_init(&control, AUDIO_COMMAND_PLAY);
  
  control.play.nsamples = pcm->length;
  control.play.samples[0] = ch1;
  control.play.samples[1] = ch2;
  control.play.mode = AUDIO_MODE_DITHER;

  //printf("pozi\n");

  control.play.stats = &stats;



  //printf("Amparo\n");
 
  if(command == NULL)
    printf("estamos jodidos\n");
  
  if( command(&control) == -1){
    printf("Error %s\n", audio_error);
    return -1;
  }

  stopPlaying = 0;

  return MAD_FLOW_CONTINUE;
}




enum mad_flow input(void *data, struct mad_stream *stream)
{
  //struct player *player = data;
  Buffer *b = data;
  
  if(stopPlaying)
    return MAD_FLOW_STOP;

  mad_stream_buffer(stream, b->start, b->length);	

  stopPlaying = 1;

  return MAD_FLOW_CONTINUE;
}


enum mad_flow decode_error(void *data, struct mad_stream *stream, struct mad_frame *frame)
{
  //struct player *player = data;
  Buffer *b = data;

	fprintf(stderr, "\n\n\n\n\nDECODING ERROR 0x%04x (%s) AT BYTE OFFSET %u\n\n\n\n\n",
		stream->error, mad_stream_errorstr(stream),
		stream->this_frame - b->start);
	
	
	//return MAD_FLOW_STOP;
	return MAD_FLOW_CONTINUE;
}


void player_init(struct player *player)
{
  player->verbosity = 0;

  player->options = 0;
  player->repeat  = 1;

  player->control = PLAYER_CONTROL_DEFAULT;

  player->playlist.entries = 0;
  player->playlist.length  = 0;
  player->playlist.current = 0;

  player->global_start = mad_timer_zero;
  player->global_stop  = mad_timer_zero;

  player->fade_in      = mad_timer_zero;
  player->fade_out     = mad_timer_zero;
  player->gap          = mad_timer_zero;

  player->input.path   = 0;
  player->input.fd     = -1;

  player->input.fdm    = 0;

  player->input.data   = 0;
  player->input.length = 0;
  player->input.eof    = 0;

  tag_init(&player->input.tag);

  player->output.mode          = AUDIO_MODE_DITHER;
  player->output.voladj_db     = 0;
  player->output.attamp_db     = 0;
  player->output.gain          = MAD_F_ONE;
  player->output.replay_gain   = 0;
  player->output.filters       = 0;
  player->output.channels_in   = 0;
  player->output.channels_out  = 0;
  player->output.select        = PLAYER_CHANNEL_DEFAULT;
  player->output.speed_in      = 0;
  player->output.speed_out     = 0;
  player->output.speed_request = 0;
  player->output.precision_in  = 0;
  player->output.precision_out = 0;
  player->output.path          = 0;
  player->output.command       = 0;
  /* player->output.resample */
  player->output.resampled     = 0;

  player->ancillary.path       = 0;
  player->ancillary.file       = 0;
  player->ancillary.buffer     = 0;
  player->ancillary.length     = 0;

  player->stats.show                  = STATS_SHOW_OVERALL;
  player->stats.label                 = 0;
  player->stats.total_bytes           = 0;
  player->stats.total_time            = mad_timer_zero;
  player->stats.global_timer          = mad_timer_zero;
  player->stats.absolute_timer        = mad_timer_zero;
  player->stats.play_timer            = mad_timer_zero;
  player->stats.global_framecount     = 0;
  player->stats.absolute_framecount   = 0;
  player->stats.play_framecount       = 0;
  player->stats.error_frame           = -1;
  player->stats.mute_frame            = 0;
  player->stats.vbr                   = 0;
  player->stats.bitrate               = 0;
  player->stats.vbr_frames            = 0;
  player->stats.vbr_rate              = 0;
  player->stats.nsecs                 = 0;
  player->stats.audio.clipped_samples = 0;
  player->stats.audio.peak_clipping   = 0;
  player->stats.audio.peak_sample     = 0;
}



/** @brief se inicializa el fichero MP3, se reproduce y finaliza
    @param referencia el punto de inicio de la info de audio a decodificar
    @param longitud de la info de audio cargada en memoria
    @returns  estado devuelto por  mad_decoder_run
    @details Movida desde HiloIP.c
    		Deja de ser "static" para ser visible desde otros ficheros
    		El fichero mp3 está cargado en memoria
	
*/

int decode(unsigned char *start, unsigned long length)
{
  struct player player;
  struct mad_decoder decoder;
  int result;///< resultado de la decodificación (valor que indica código de error)
  union audio_control control;
  int options;
  Buffer buffer;
  
  /// initialize our private message structure 
  if(0){
    player_init(&player);
    player.input.fdm  = start;
    player.input.length = length;
  }
  else{
    stats.clipped_samples = 0;
    stats.peak_clipping   = 0;
    stats.peak_sample     = 0;

    buffer.start = start;
    buffer.length = length;
  }

  


  /// configure input, output, and error functions 
  
  printf("Antes de mad_decoder_init en decode\n");
  
  mad_decoder_init(&decoder, &buffer,
		   input, 0 , 0 , output,
		   decode_error, 0);
  
  options = 0;
  
  //	options |= MAD_OPTION_HALFSAMPLERATE;
  options |=  MAD_OPTION_IGNORECRC;
  
  
  mad_decoder_options(&decoder, options);
  
  /// start decoding 
  
  printf("Antes de mad_decoder_run en decode\n");
  
  audio_control_init(&control, AUDIO_COMMAND_INIT);
  
  control.init.path = 0;
  
  //player.output.command = audio_output(0);  
  command = audio_output(0);
  
  /*if( player.output.command(&control) == -1){
    printf("Error %s\n", audio_error);
    return -1;
    }*/
  
  if( command(&control) == -1){
    printf("Error %s\n", audio_error);
    return -1;
  }
  
  result = mad_decoder_run(&decoder, MAD_DECODER_MODE_SYNC);
  
  /// release the decoder 
  
  printf("Antes de mad_decoder_finish en decode\n");
  
  mad_decoder_finish(&decoder);
  
  return result;
}

int id3v1(int fd)
{
	char tag[] = "TAG";
	char buffer[31];
	
	lseek(fd, -128, SEEK_END);
	
	memset(buffer, '\0', 30);
	read(fd, buffer, 3);
	if (strncmp(buffer, tag, 3)==0)
	  return 1;

	return 0;
}

int id3v2(int fd)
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

/*
By jcc:

Returns mp3 duration in seconds

*/

int getDuration(unsigned char const *mp3Frames, long size){
  struct mad_header header;
  struct mad_stream stream;
  mad_timer_t timer = mad_timer_zero;

  mad_stream_init(&stream);
  mad_header_init(&header);

  mad_stream_buffer(&stream, mp3Frames, size);

  while(mad_header_decode(&header, &stream) == 0){
    mad_timer_add(&timer, header.duration);
  }
  
  if(timer.seconds == 0){
    mad_stream_sync(&stream);
    while(mad_header_decode(&header, &stream) == 0){
      mad_timer_add(&timer, header.duration);
    }
  }

  mad_stream_finish(&stream);

  return timer.seconds;
}

    
  


int main(int argc, char *argv[]){
  int fd, size, size_id3v2;
  unsigned char *fdm;
  unsigned char *ficheroCargado;
  int i;
  struct stat stat;
  

  
  if( (fd = open(argv[1], O_RDONLY)) == -1 ) {
    fprintf(stderr, "Problema abriendo fichero\n");
    return -1;
  }
    
  if( fstat(fd, &stat) == -1 ){
    fprintf(stderr, "Problema con el stat\n");
    return -1;
  }

  size = stat.st_size;

  printf("El tamaño de la cabecera ID3v2 es: %d\n", (size_id3v2 = id3v2(fd)) );
  size -= size_id3v2;

  if(id3v1(fd)){
    printf("Cabecera ID3v1 presente\n");
    size -= 128;
  }

  if( (fdm = mmap(0, size, PROT_READ, MAP_PRIVATE, fd, 0)) == NULL){
    fprintf(stderr, "Problema con el stat\n");
    return -1;
  } 

  fdm += size_id3v2;

  ficheroCargado = (unsigned char *) malloc(sizeof(unsigned char) * size);
  for(i = 0; i < size; i++){
    *(ficheroCargado + i) = *(fdm + i);
    if(i > 3 && strncmp(ficheroCargado - 3, "ID3", 3) == 0 || (strncmp(ficheroCargado - 3, "TAG", 3) == 0) )
       printf("Encontrada otra cabecera en el byte %d\n", i);
  }
       
  
  fdm -= size_id3v2;
  munmap(fdm, size);
  close(fd);


  printf("Duracion del fichero MP3 %d\n", getDuration(ficheroCargado, size));

  decode(ficheroCargado, size);

  free(ficheroCargado);

  return 0;
}
  
