/* SPDX-License-Identifier: GPL-3.0-only */
/* The exit list and the layout of the trial record (addresses only). usage: exits_show RULES(hex) PROGRAM SUBMIT(hex) */
#include "kui/vmu_native_exit.h"
#include "kui/vmu_native_patch.h"
#include "kui/vmu_native_program.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int c,char **v){static uint8_t b[16u<<20];FILE *f=fopen(v[2],"rb");size_t n=fread(b,1,sizeof b,f),x=0;fclose(f);
 const uint32_t load=0x8c010000u;kui_vmu_native_program_extent(b,n,load,&x);
 struct kui_vmu_native_patch_window w={(uint32_t)strtoul(v[3],0,16),12u};struct kui_vmu_native_exit e;memset(&e,0,sizeof e);
 bool ok=kui_vmu_native_exit_discover_rules(b,x,load,&w,1u,(uint32_t)strtoul(v[1],0,16),&e);
 printf("extent %zu of %zu, exits %d family %u count %u:",x,n,ok,(unsigned)e.family,(unsigned)e.count);
 for(unsigned i=0;i<e.count;i++) printf(" %08X",(unsigned)e.entries[i]);printf("\n");return !ok;}
