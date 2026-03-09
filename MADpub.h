#ifndef _MADPUB_H_
#define _MADPUB_H_


#ifdef YUXING
#include <mad.h>
#endif


//static enum mad_flow inputPub(void *data, struct mad_stream *stream);

//static int safeWritePub(int fd, const unsigned char *buf, int s);

void clear_dsp_buf_pub();

void sendDspPub(unsigned char c);

//static enum mad_flow outputPub(void *data, struct mad_header const *header, struct mad_pcm *pcm);

int decodePub(unsigned char const *start, unsigned long length);

#endif
