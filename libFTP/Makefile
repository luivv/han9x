SONAME = 3
SOVERSION = $(SONAME).1

TARGETS = libftp.a
OBJECTS = ftplib.o
SOURCES = ftplib.c

PATH=/opt/PowerPC/usr/local/tools/powerpc-linux/bin/:/opt/PowerPC/usr/local/tools/lib/gcc-lib/powerpc-linux/2.95.3/:/bin
GCC_DIR=/opt/PowerPC/usr/local/tools
GCC=$(GCC_DIR)/powerpc-linux/bin/gcc
STRIP=$(GCC_DIR)/powerpc-linux/bin/strip
AR=$(GCC_DIR)/powerpc-linux/bin/ar
GCC_LIBS_DIR=$(GCC_DIR)/lib/gcc-lib/powerpc-linux/2.95.3

DIST=/opt/PowerPC

RM=rm -f
GCC_OPTIONS=-Wall -msoft-float -nostdlib -nostdinc -pipe -O2 -mcpu=405 -mbig  -g
GCC_FLAGS=$(GCC_OPTIONS)
LIBS_DIR=$(DIST)/lib
CRT1=$(LIBS_DIR)/crt1.o
CRTI=$(LIBS_DIR)/crti.o
CRTN=$(LIBS_DIR)/crtn.o
CRTBEGIN=$(GCC_LIBS_DIR)/crtbegin.o
CRTEND=$(GCC_LIBS_DIR)/crtend.o

GCC_INCLUDE_DIR=$(GCC_LIBS_DIR)/include
INCLUDE_DIR=$(DIST)/include


all : $(TARGETS)

clean :
	rm -f $(OBJECTS) *.a 

ftplib.o: ftplib.c ftplib.h
	$(GCC) -c $(GCC_FLAGS) -fPIC -D_REENTRANT -I$(INCLUDE_DIR) -I$(GCC_INCLUDE_DIR) $< 

libftp.a: ftplib.o
	$(AR) -rcs $@ $<
