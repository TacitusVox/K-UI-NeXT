/* SPDX-License-Identifier: GPL-3.0-only */
/* F-1 later kinds, round 1 spec 3.3, host only: the prototype's zero-tail check (kui_vmu_native_program_zero_tail)
 * on one program and prefix, first as the file is, then with one change at a time made in memory (nothing is
 * written): each change below must refuse, except the P0 word, which must hold (P0 words that happen to name tail
 * addresses are left alone, as in the real programs). Prints the case and the answer; never program bytes.
 * usage: ztform 1ST_READ.BIN PREFIX(decimal) */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/vmu_native_program.h"
#define LOAD 0x8c010000u
static unsigned char b[0xc00000],w[0xc00000];
static size_t n,prefix;
static uint32_t rd(const unsigned char *p,size_t at) {return p[at]|p[at+1]<<8|p[at+2]<<16|(uint32_t)p[at+3]<<24;}
static void wr(size_t at,uint32_t v) {w[at]=v;w[at+1]=v>>8;w[at+2]=v>>16;w[at+3]=v>>24;}
static int failures;
static void check(const char *name,size_t p,int want) {
    int got=kui_vmu_native_program_zero_tail(w,n,LOAD,p);
    printf("  %-52s %s%s\n",name,got?"holds":"refused",got==want?"":"   <-- NOT AS EXPECTED");
    if(got!=want) ++failures;
    memcpy(w,b,n);
}
int main(int argc,char **argv) {
    if(argc!=3) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;
    n=fread(b,1,sizeof(b),f);fclose(f);prefix=(size_t)strtoul(argv[2],NULL,10);
    if(n<64 || prefix>=n) return 2;
    memcpy(w,b,n);
    const uint32_t mark=(LOAD+(uint32_t)n-4u)&0x1fffffffu,first=(LOAD+(uint32_t)prefix)&0x1fffffffu;
    size_t stack=SIZE_MAX,load=SIZE_MAX,free_word=SIZE_MAX;
    for(size_t at=0;at+4<=prefix;at+=4) if((rd(b,at)&0x1fffffffu)==mark) {stack=at;break;}
    for(size_t at=0;stack!=SIZE_MAX && at+2<=prefix;at+=2) {
        uint16_t op=b[at]|b[at+1]<<8;
        if((op&0xff00u)==0xdf00u && (((LOAD+at+4u)&~3u)+4u*(op&255u))==LOAD+stack) {load=at;break;}
    }
    /* a word of the prefix for the planted values: not the stack word, not near the load */
    for(size_t at=0x100;at+4<=prefix && free_word==SIZE_MAX;at+=4)
        if(at!=stack && (load==SIZE_MAX || at+8<load || at>load+8)) free_word=at;
    printf("%zu bytes, prefix %zu, tail %zu, marker %08x, stack word at %08x, loaded at %08x\n",n,prefix,n-prefix,
           mark|0x80000000u,stack==SIZE_MAX?0u:(unsigned)(LOAD+stack),load==SIZE_MAX?0u:(unsigned)(LOAD+load));
    check("as the file is",prefix,1);
    if(stack==SIZE_MAX || load==SIZE_MAX || free_word==SIZE_MAX) {puts("  no stack word or load: no cases");return 1;}
    w[prefix+64]=1;check("a nonzero byte in the tail",prefix,0);
    wr(n-4,0);check("no marker at the end",prefix,0);
    wr(free_word,(first+0x100u)|0x80000000u);check("a P1 word naming the tail",prefix,0);
    wr(free_word,(first+0x100u)|0xa0000000u);check("a P2 word naming the tail",prefix,0);
    wr(free_word,first+0x100u);check("a P0 word naming the tail (left alone)",prefix,1);
    wr(free_word,mark|0x80000000u);check("a second word naming the marker",prefix,0);
    w[load+1]=0xc7;check("the stack word read by mova instead of mov.l R15",prefix,0);
    w[load+1]=0xde;check("the stack word loaded into R14",prefix,0);
    {uint16_t op=0xa000u|8u;w[prefix-4]=op;w[prefix-3]=op>>8;}check("a bra from the prefix's end into the tail",prefix,0);
    {uint16_t op=0x8b00u|8u;w[prefix-4]=op;w[prefix-3]=op>>8;}check("a bf from the prefix's end into the tail",prefix,0);
    check("the prefix 4 bytes longer (not 32-aligned)",prefix+4,0);
    check("the prefix 32 bytes longer",prefix+32,1);
    printf("  cases not as expected: %d\n",failures);
    return failures?1:0;
}
