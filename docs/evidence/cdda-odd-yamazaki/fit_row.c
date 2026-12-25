/* SPDX-License-Identifier: GPL-3.0-only */
/* The proposed row through the reader's own header, on the owner's program read in place.
 * Build in a tree with fit-row.patch applied, with -DKUI_NATIVE_YAMAZAKI_FIT=1. usage: fit_row 1ST_READ.BIN IP.BIN */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_memory_fit.h"
#include <zlib.h>
static uint8_t *load(const char *p,size_t *n){FILE *f=fopen(p,"rb");assert(f);fseek(f,0,SEEK_END);*n=(size_t)ftell(f);rewind(f);
    uint8_t *b=malloc(*n);assert(b&&fread(b,1,*n,f)==*n);fclose(f);return b;}
int main(int c,char **v){
    assert(c==3);size_t n,m;uint8_t *b=load(v[1],&n),*ip=load(v[2],&m),*o=malloc(n);memcpy(o,b,n);
    uint32_t crc=(uint32_t)crc32(0,b,(uInt)n);
    const struct kui_game_vga_profile *p=kui_game_memory_fit_candidate(ip,(uint32_t)n,crc);
    assert(p&&!strcmp(p->product,"HDR-0050")&&p->count==1);
    assert(kui_game_memory_fit_expected(p,b,(uint32_t)n));
    assert(!kui_game_memory_fit_candidate(ip,(uint32_t)n,crc^1u));
    b[0x2182]^=1u;assert(!kui_game_memory_fit_expected(p,b,(uint32_t)n));b[0x2182]^=1u;
    assert(kui_game_memory_fit_apply(p,b,(uint32_t)n,crc));
    size_t d=0;for(size_t i=0;i<n;++i)if(b[i]!=o[i]){printf("byte %06zX %02X -> %02X\n",i,o[i],b[i]);++d;}
    assert(d==1);puts("row found by identity, expected halfword checked, one byte changed: ok");return 0;}
