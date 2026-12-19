/* SPDX-License-Identifier: GPL-3.0-only */
/* The map capacity K-UI reads from a Background module (native_map_capacity.h,
 * built with K-UI's KUI_GUI_LONG_MAP=1). usage: capacity MODULE.kui */
#include <stdio.h>
#include <stdlib.h>
#include "kui/native_map_capacity.h"
int main(int argc,char **argv) {
    if(argc!=2)return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 1;
    static unsigned char b[1<<20];size_t n=fread(b,1,sizeof(b),f);fclose(f);
    if(n<64)return 1;
    printf("%u\n",kui_native_map_capacity(b+64,n-64)); /* 64-byte KUIRUN1 header */
    return 0;
}
