/* SPDX-License-Identifier: GPL-3.0-only */
/* Host count, not a console timing. Runs the stage's own C for the zero-tail
 * check (kui_vmu_native_program_zero_tail), the structural SDK route
 * discovery (kui_native_sdk_sci_route_discover) and the image-only family
 * finder (kui_native_sdk_sci_family_find) on one program image, built with
 * --coverage so gcov counts every loop iteration and fingerprint. The image
 * comes on stdin (python3 -I reads the game file; this program opens none):
 * "<file bytes> <executable bytes>\n" then the file's bytes. The read
 * callback answers 0 for every live word, as an unfilled table would: the
 * discovery then refuses after its image scans, as it does at the heap call
 * of a late program. Prints the three results only. */
#include "kui/vmu_native_program.h"
#include "kui/native_sdk_sci_route.h"
#include "kui/native_sdk_sci_family.h"
#include <stdio.h>
#include <stdlib.h>
static bool zero_read(void *context,uint32_t address,uint32_t *word) {
    (void)context;(void)address;*word=0u;return true;
}
int main(void) {
    unsigned long n=0,exec=0;
    if(scanf("%lu %lu",&n,&exec)!=2 || getchar()!='\n' || !n || exec>n || n>0xc00000ul) return 2;
    uint8_t *image=malloc(n);
    if(!image || fread(image,1,n,stdin)!=n) return 2;
    const uint32_t load=UINT32_C(0x8c010000);
    int tail=-1;
    if(exec<n) tail=kui_vmu_native_program_zero_tail(image,n,load,exec)?1:0;
    struct kui_native_sdk_sci_route_plan plan;
    int discover=kui_native_sdk_sci_route_discover(image,exec,load,UINT32_C(0x8c00f400),
        UINT32_C(0x400000f0),UINT32_C(0x8c004000),zero_read,NULL,&plan);
    struct kui_native_sdk_sci_family f;
    int find=kui_native_sdk_sci_family_find(image,exec,load,&f);
    printf("zero_tail=%d discover=%d find=%d vector=%08lx\n",tail,discover,find,
        (unsigned long)(find==1?f.vector:0u));
    free(image);return 0;
}
