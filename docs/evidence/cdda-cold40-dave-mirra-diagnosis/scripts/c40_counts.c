/* SPDX-License-Identifier: GPL-3.0-only */
/* Host count, not a console timing (docs/evidence/cdda-cold40-dave-mirra-diagnosis).
 * Runs the stage's own image searches, as the delivered CD music reader
 * 75805fbde542 compiles them, on one program image read from stdin
 * ("<file bytes> <executable bytes>\n" then the file; python3 -I feeds it,
 * this program opens no game file): the structural discovery
 * (native_sdk_sci_route.c, with the two early shapes, as the stage) and, as
 * the waiting route does after it, the image-only finder
 * (native_sdk_sci_family.c, without them, as the stage). Built with
 * --coverage; gcov counts every loop pass. The live read answers 0, as the
 * unfilled table of a late program at its heap call does. */
#include "kui/native_sdk_sci_route.h"
#include "kui/native_sdk_sci_family.h"
#include <stdio.h>
#include <stdlib.h>
static bool zero_read(void *context,uint32_t address,uint32_t *word) {
    (void)context;(void)address;*word=0u;return true;
}
int main(int argc,char **argv) {
    unsigned long n=0,exec=0;
    if(scanf("%lu %lu",&n,&exec)!=2 || getchar()!='\n' || !n || exec>n || n>0xc00000ul) return 2;
    uint8_t *image=malloc(n);
    if(!image || fread(image,1,n,stdin)!=n) return 2;
    const uint32_t load=UINT32_C(0x8c010000);
    struct kui_native_sdk_sci_route_plan plan;
    int discover=kui_native_sdk_sci_route_discover(image,exec,load,UINT32_C(0x8c00f400),
        UINT32_C(0x400000f0),UINT32_C(0x8c004000),zero_read,NULL,&plan);
    int find=-9;struct kui_native_sdk_sci_family f={0};
    if(argc>1) find=kui_native_sdk_sci_family_find(image,exec,load,&f);
    printf("discover=%d find=%d vector=%08lx normal=%08lx\n",discover,find,
        (unsigned long)f.vector,(unsigned long)f.normal);
    free(image);return 0;
}
