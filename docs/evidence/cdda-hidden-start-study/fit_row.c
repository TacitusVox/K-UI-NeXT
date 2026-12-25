/* SPDX-License-Identifier: GPL-3.0-only */
/* Which of the reader's per-program tables name a program, and the proposed memory-fit row of Seventh Cross
 * Evolution (US) through the reader's own headers. The program is read in place. Built by fit_row.sh.
 * usage: fit_row PROGRAM IP.BIN */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <zlib.h>
#include "kui/game_low_keep.h"
#include "kui/game_memory_fit.h"
#include "kui/game_port_split.h"
#include "kui/game_tv60.h"
static uint8_t *load(const char *p,size_t *n){FILE *f=fopen(p,"rb");assert(f);fseek(f,0,SEEK_END);*n=(size_t)ftell(f);rewind(f);
    uint8_t *b=malloc(*n);assert(b&&fread(b,1,*n,f)==*n);fclose(f);return b;}
static uint32_t word(const uint8_t *p){return p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;}
int main(int c,char **v){
    assert(c==3);size_t n,m;uint8_t *b=load(v[1],&n),*ip=load(v[2],&m),*o=malloc(n);assert(o);memcpy(o,b,n);
    const uint32_t crc=(uint32_t)crc32(0,b,(uInt)n);
    const struct kui_game_vga_profile *fit=kui_game_memory_fit_candidate(ip,(uint32_t)n,crc);
    printf("%.10s %.6s, %zu bytes, CRC-32 %08X: VGA row %s, TV 60 Hz row %s, low-area row %s, sound-channel row %s, memory-fit row %s\n",
        ip+0x40,ip+0x4a,n,crc,kui_game_vga_candidate(ip,(uint32_t)n)?"yes":"none",
        kui_game_tv60_candidate(ip,(uint32_t)n,crc)?"yes":"none",kui_game_low_keep_candidate(ip,(uint32_t)n,crc)?"yes":"none",
        kui_game_port_split_candidate(ip,(uint32_t)n,crc)?"yes":"none",fit?"yes":"none");
    if(!fit) return 0;
    assert(!kui_game_memory_fit_candidate(ip,(uint32_t)n,crc^1u) && fit->count==1u && !strcmp(fit->product,"T41301N"));
    const uint32_t at=fit->edits[0].offset;
    assert(kui_game_memory_fit_expected(fit,b,(uint32_t)n));
    b[at]^=1u;assert(!kui_game_memory_fit_expected(fit,b,(uint32_t)n));b[at]^=1u;
    assert(kui_game_memory_fit_apply(fit,b,(uint32_t)n,crc));
    size_t d=0;for(size_t i=0;i<n;++i) if(b[i]!=o[i]) {printf("byte %06zX: %02X -> %02X\n",i,o[i],b[i]);++d;}
    printf("the word at 8C%06X: %08X -> %08X; bytes changed: %zu\n",(unsigned)(0x10000u+(at&~3u)),word(o+(at&~3u)),word(b+(at&~3u)),d);
    assert(d==1u);puts("found by identity, checked, applied, nothing else changed: ok");return 0;}
