/* SPDX-License-Identifier: GPL-3.0-only */
/* The copy test of the measuring program on a model of the SH-4's operand
 * cache: 512 lines of 32 bytes, direct mapped, copy back (CCR as KallistiOS
 * sets it). The purge is either the linked routine (0 written to F4000008+32i:
 * associative, so only an entry with that very tag would react) or a real one. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
enum { RAM=1<<24, MIB=1<<20 };
static uint8_t ram[RAM];
static struct { uint32_t tag; int v,d; uint8_t b[32]; } line[512];
static uint8_t *cached(uint32_t a,int write) {
    uint32_t p=a&0x1fffffe0u,i=(p>>5)&511u;
    if(!line[i].v || line[i].tag!=p>>10) {
        if(line[i].v && line[i].d) memcpy(ram+(((line[i].tag<<10)|(i<<5&0x3e0u))&(RAM-1)),line[i].b,32);
        memcpy(line[i].b,ram+(p&(RAM-1)),32);line[i].tag=p>>10;line[i].v=1;line[i].d=0;
    }
    if(write) line[i].d=1;
    return line[i].b+(a&31u);
}
static uint32_t cr(uint32_t a) {uint32_t v;memcpy(&v,cached(a,0),4);return v;}
static void cw(uint32_t a,uint32_t v) {memcpy(cached(a,1),&v,4);}
static uint32_t ur(uint32_t a) {uint32_t v;memcpy(&v,ram+(a&(RAM-1)),4);return v;}
static void uw(uint32_t a,uint32_t v) {memcpy(ram+(a&(RAM-1)),&v,4);}
/* one write to the operand cache's address array, SH7750 manual 4.5.3 */
static void array_write(uint32_t address,uint32_t data) {
    uint32_t i=(address>>5)&511u;
    if(address&8u) {if(!line[i].v || line[i].tag!=(data&0x1ffffc00u)>>10) return;}
    if(line[i].v && line[i].d) memcpy(ram+(((line[i].tag<<10)|(i<<5&0x3e0u))&(RAM-1)),line[i].b,32);
    if(!(address&8u)) line[i].tag=(data&0x1ffffc00u)>>10;
    line[i].v=data&1u;line[i].d=(data>>1)&1u;
}
static uint32_t purge_at;
static void purge(void) {for(uint32_t i=0;i<512u;i++) array_write(purge_at+32u*i,0);}
int main(void) {
    static const char *names[]={"today","cached","burst"};
    unsigned expected=0,bad=0;
    for(unsigned real=0;real<2;real++) for(unsigned shift=0;shift<3;shift++) {
        purge_at=real?0xf4000000u:0xf4000008u;
        /* three places for the two buffers: touching, 32 bytes on, 8 KiB on */
        const uint32_t from=0x8c140000u,to=from+MIB+(shift==1?32u:shift==2?8192u:0u);
        memset(ram,0xa5,sizeof(ram));memset(line,0,sizeof(line));
        uint32_t x=0x2545f491u;
        for(uint32_t i=0;i<MIB;i+=4) {x^=x<<13;x^=x>>17;x^=x<<5;cw(from+i,x);}
        /* the 0.8 s of rest: other threads push the source out of the cache */
        for(uint32_t i=0;i<16384;i+=4) cr(0x8c040000u+i);
        for(unsigned pass=0;pass<2;pass++) for(unsigned way=0;way<3;way++) {
            for(uint32_t i=0;i<MIB;i+=4) cw(to+i,0);
            purge();purge();
            for(uint32_t i=0;i<MIB;i+=4) uw(to+i,way?cr(from+i):ur(from+i));
            uint32_t at=MIB,ram_bad=0;
            for(uint32_t i=0;i<MIB;i+=4) if(ur(to+i)!=ur(from+i)) ram_bad+=4;
            for(uint32_t i=0;i<MIB;i+=4) if(cr(from+i)!=cr(to+i)) {at=i;break;}
            printf("%s purge, place %u, pass %u, %-6s: the copy in RAM %s, the program's check %s",real?"real  ":"linked",shift,pass+1,
                names[way],ram_bad?"differs":"is right",at==MIB?"OK\n":"WRONG");
            if(at!=MIB) printf(" from byte %u, the last %u KiB\n",at,(MIB-at)/1024);
            if(real?at!=MIB:(at!=MIB)!=(way==0)) bad++;
            expected++;
        }
    }
    printf("%u cases, %u against the explanation\n",expected,bad);
    return bad!=0;
}
