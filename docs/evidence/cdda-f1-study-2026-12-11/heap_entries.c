/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 study (host only): K-UI's own heap scan on a startup program; prints the allocator's three entries.
 * usage: heap_entries PROGRAM */
#include <stdio.h>
#include <stdlib.h>
#include "kui/vmu_native_heap.h"
int main(int argc,char **argv){
    if(argc<2)return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    static unsigned char image[0xc00000];size_t n=fread(image,1,sizeof(image),f);fclose(f);
    struct kui_vmu_native_heap h;
    int found=kui_vmu_native_heap_discover(image,n,0x8c010000u,&h);
    printf("{\"found\":%d,\"family\":%u,\"initializer\":\"%08x\",\"allocate\":\"%08x\",\"release\":\"%08x\"}\n",
        found,h.family,h.initializer,h.allocate,h.release);
    return 0;
}
