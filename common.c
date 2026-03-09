/* common.c - Common functions

   Copyright (C) 1993 Werner Almesberger <werner.almesberger@lrc.di.epfl.ch>
   Copyright (C) 1998 Roman Hodek <Roman.Hodek@informatik.uni-erlangen.de>

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program. If not, see <http://www.gnu.org/licenses/>.

   On Debian systems, the complete text of the GNU General Public License
   can be found in /usr/share/common-licenses/GPL-3 file.
*/

/* FAT32, VFAT, Atari format support, and various fixes additions May 1998
 * by Roman Hodek <Roman.Hodek@informatik.uni-erlangen.de> */


#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/mman.h>

#include "common.h"

#define VMSIZE 400*1024*1024ul
#define BUFSIZE 400*1024ul
static int vm_size = 0;
static void* vmem = NULL;
static	int fd = 0;

typedef struct _link {
    void *data;
    struct _link *next;
} LINK;


void die(char *msg,...)
{
    va_list args;

    va_start(args,msg);
    vfprintf(stderr,msg,args);
    va_end(args);
    fprintf(stderr,"\n");
    //exit(1);
}


void pdie(char *msg,...)
{
    va_list args;

    va_start(args,msg);
    vfprintf(stderr,msg,args);
    va_end(args);
    fprintf(stderr,":%s\n",strerror(errno));
    //exit(1);
}

void *alloc(int size)
{
    if (size > 1024*1024)
        return vmmalloc(size);
    void *this;

    if ((this = malloc(size))) return this;
    pdie("malloc");
    return NULL; /* for GCC */
}
/*
void *vmmalloc(int size)
{
    return alloc(size);
}
*/

void *vmmalloc(int size)
{
    void *this;
	if (!vmem) {
#ifdef __i386__
        fd = open("/mnt/fat/dosfsck.swap", O_RDWR | O_CREAT, 0666);
#else
//      fd = open("/mnt/usb1/dosfsck.swap", O_RDWR | O_CREAT, 0666);
        fd = open("/root/bin/dosfsck.swap", O_RDWR | O_CREAT, 0666);
#endif
        if (fd > 0) {
            char buffer[BUFSIZE] = {0};
            off_t i = VMSIZE / sizeof(buffer);
            off_t len = lseek(fd, 0, SEEK_END);
            if (len < VMSIZE) {
                printf("Create swap file ...");
                while (i--) {
                    printf(".");
                    write(fd, buffer, sizeof(buffer));
                }
                printf("\n");
            }
            lseek(fd, 0, SEEK_SET);
            vmem = mmap(NULL, VMSIZE, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
            //close(fd);
        } else
            pdie("fopen");
    }
    //if ((this = malloc(size))) return this;
    if (vmem && ((unsigned long)vmem != 0xfffffffful)) {
        this = vmem + vm_size;
        vm_size += size;
printf("---> vmmalloc %d at %p, total %d\n", size, this, vm_size);
        return this;
    }
    pdie("mmap");
    return NULL; /* for GCC */
}


void *qalloc(void **root,int size)
{
    LINK *link;
    void *this;
    static long qalloced = 0;
//printf("---> qalloc %d / %d\n", size, qalloced);
    link = malloc(sizeof(LINK));
	if (!link)
		pdie("qmalloc link");
    link->next = *root;
    *root = link;
	this = malloc(size);
    qalloced += size;
	if (!this)
		pdie("qmalloc");
    return link->data = this;
}


void qfree(void **root)
{
    LINK *this;

    while (*root) {
	this = (LINK *) *root;
	*root = this->next;
	free(this->data);
	free(this);
    }
}


int min(int a,int b)
{
    return a < b ? a : b;
}


char get_key(char *valid,char *prompt)
{
    int ch,okay;

    while (1) {
	if (prompt) printf("%s ",prompt);
	fflush(stdout);
	while (ch = getchar(), ch == ' ' || ch == '\t');
	if (ch == EOF) exit(1);
	if (!strchr(valid,okay = ch)) okay = 0;
	while (ch = getchar(), ch != '\n' && ch != EOF);
	if (ch == EOF) exit(1);
	if (okay) return okay;
	printf("Invalid input.\n");
	usleep(100);
    }
}
