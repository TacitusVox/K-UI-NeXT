/* SPDX-License-Identifier: GPL-3.0-only */
/* Stunt GP's two rows through the reader's own catalogs and headers, on the owner's program read in place, as the stage uses
 * them: identity, every expected halfword, then the writes, memory fit first and the port split second.
 * Built by launch_proof.sh with prototype.patch on a private copy. usage: rows PROGRAM IP.BIN [OTHER_PROGRAM OTHER_IP]... */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_memory_fit.h"
#include "kui/game_port_split.h"
static uint32_t crc32(const uint8_t *p,size_t n){uint32_t c=~0u;while(n--){c^=*p++;for(int i=0;i<8;++i)c=(c>>1)^(0xedb88320u&-(c&1u));}return ~c;}
static uint8_t *load(const char *p,size_t *n){FILE *f=fopen(p,"rb");if(!f){perror(p);exit(3);}fseek(f,0,SEEK_END);*n=(size_t)ftell(f);rewind(f);
    uint8_t *b=malloc(*n?*n:1u);if(!b||fread(b,1,*n,f)!=*n)exit(3);fclose(f);return b;}
static int bad;
static void check(const char *what,int ok){printf("  %-88s %s\n",what,ok?"yes":"NO");bad+=!ok;}
int main(int c,char **v){
    if(c<3)return 2;
    size_t n,m;uint8_t *b=load(v[1],&n),*ip=load(v[2],&m),*o=malloc(n);memcpy(o,b,n);const uint32_t crc=crc32(b,n);
    const struct kui_game_vga_profile *fit=kui_game_memory_fit_candidate(ip,(uint32_t)n,crc),*split=kui_game_port_split_candidate(ip,(uint32_t)n,crc);
    check("the memory-fit table has this program's row, by product, version, area, size and CRC-32",fit&&fit->count==6u);
    check("the port-split table has its row",split&&split->count==1u);
    if(bad)return 1;
    check("every expected halfword is in the program",kui_game_memory_fit_expected(fit,b,(uint32_t)n)&&kui_game_port_split_expected(split,b,(uint32_t)n));
    check("another CRC-32 finds no row",!kui_game_memory_fit_candidate(ip,(uint32_t)n,crc^1u)&&!kui_game_port_split_candidate(ip,(uint32_t)n,crc^1u));
    int all=1;for(size_t i=0;i<fit->count;++i){b[fit->edits[i].offset]^=1u;all&=!kui_game_memory_fit_expected(fit,b,(uint32_t)n)&&!kui_game_memory_fit_apply(fit,b,(uint32_t)n,crc);
        b[fit->edits[i].offset]^=1u;}
    check("with any one halfword different the memory-fit row is refused",all&&!memcmp(b,o,n));
    b[split->edits[0].offset]^=1u;check("and the port-split row",!kui_game_port_split_apply(split,b,(uint32_t)n,crc));b[split->edits[0].offset]^=1u;
    check("a refused row writes nothing",!memcmp(b,o,n));
    check("both apply, in the stage's order",kui_game_memory_fit_apply(fit,b,(uint32_t)n,crc)&&kui_game_port_split_apply(split,b,(uint32_t)n,crc));
    size_t d=0;for(size_t i=0;i+1u<n;i+=2)d+=b[i]!=o[i]||b[i+1u]!=o[i+1u];
    printf("  halfwords changed: %zu; the program that runs has CRC-32 %08X\n",d,(unsigned)crc32(b,n));check("seven, and no other byte",d==7u);
    int others=0,wrong=0;for(int i=3;i+1<c;i+=2){size_t x,y;uint8_t *p=load(v[i],&x),*q=load(v[i+1],&y);if(y<0x50u){free(p);free(q);continue;}const uint32_t k=crc32(p,x);
        const struct kui_game_vga_profile *f=kui_game_memory_fit_candidate(q,(uint32_t)x,k),*s=kui_game_port_split_candidate(q,(uint32_t)x,k);
        ++others;wrong+=f==fit||s==split;free(p);free(q);}
    if(others){printf("  other programs asked: %d\n",others);check("none of them gets either row",!wrong);}
    puts(bad?"SOME CHECKS FAILED":"every check passed");return bad?1:0;}
