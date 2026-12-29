/* SPDX-License-Identifier: GPL-3.0-only */
/* The proposed row through the reader's own headers, on the owner's program read in place, in the order of
 * kui_native_vga_handoff (src/loader/native_game_vga_stage.inc): this is the first program with both a memory-fit
 * row and a port-split row. Built by fit_row.sh. usage: fit_row 1ST_READ.BIN IP.BIN */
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
int main(int c,char **v){
    assert(c==3);size_t n,m;uint8_t *b=load(v[1],&n),*ip=load(v[2],&m),*o=malloc(n);assert(o);memcpy(o,b,n);
    uint32_t crc=(uint32_t)crc32(0,b,(uInt)n);
    printf("VGA row %s, TV 60 Hz row %s, low-keep row %s\n",kui_game_vga_candidate(ip,(uint32_t)n)?"yes":"none",
        kui_game_tv60_candidate(ip,(uint32_t)n,crc)?"yes":"none",kui_game_low_keep_candidate(ip,(uint32_t)n,crc)?"yes":"none");
    const struct kui_game_vga_profile *fit=kui_game_memory_fit_candidate(ip,(uint32_t)n,crc);
    const struct kui_game_vga_profile *split=kui_game_port_split_candidate(ip,(uint32_t)n,crc);
    assert(fit&&split&&!strcmp(fit->product,"T41201M")&&!strcmp(split->product,"T41201M")&&fit->count==1);
    assert(!kui_game_memory_fit_candidate(ip,(uint32_t)n,crc^1u));
    /* identified on the unmodified program, before any write */
    assert(kui_game_memory_fit_expected(fit,b,(uint32_t)n)&&kui_game_port_split_expected(split,b,(uint32_t)n));
    b[0x22e]^=1u;assert(!kui_game_memory_fit_expected(fit,b,(uint32_t)n));b[0x22e]^=1u;
    assert(kui_game_memory_fit_apply(fit,b,(uint32_t)n,crc));
    size_t d=0;for(size_t i=0;i<n;++i)if(b[i]!=o[i]){printf("memory-fit: byte %06zX %02X -> %02X\n",i,o[i],b[i]);++d;}
    assert(d==1);
    assert(kui_game_port_split_apply(split,b,(uint32_t)n,crc));
    for(size_t i=0;i<split->count;++i){uint32_t at=split->edits[i].offset;
        assert((uint16_t)(b[at]|b[at+1]<<8)==split->edits[i].replacement);printf("port-split: halfword %06X\n",at);}
    size_t e=0;for(size_t i=0;i<n;++i)if(b[i]!=o[i]&&!(i>=0x16862&&i<0x1686a))++e;
    assert(e==1&&b[0x22e]==0x35&&b[0x22f]==0);
    puts("both rows found by identity, both applied in the reader's order, nothing else changed: ok");return 0;}
