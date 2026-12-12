/* SPDX-License-Identifier: GPL-3.0-only */
/* Early-SDK study (docs/cdda-early-sdk-study.md), questions 1 and 2: which parts of today's controller
 * layout proof (src/core/vmu_native_layout.c, unchanged, included here so its static parts can be called)
 * recognize the early driver's parts. The roles come from driver_survey.py on the command line. Each part is
 * tried alone, so one failure does not hide the next:
 *   timers   - the two TMU dispatchers the proof binds (image-wide; not driver-specific);
 *   gun      - the IRQ wrapper that calls the Maple server entry by BSR, with the server entry given;
 *   init     - the driver initializer and its slot constructor (uniform form, then pd 1.46 form);
 *   wrapper  - the initializer wrapper that passes capacity 0xC000 (pd 1.50 form, then pd 1.46 form);
 *   upper    - the API above the wrapper, given the wrapper's address;
 *   roots    - the game's call of that API (the reviewed root forms), given the API's address.
 * Prints flags and counts only, never program bytes.
 * usage: layout_parts PROGRAM INITIALIZER CELL STATIC LOCK SERVER_ENTRY WRAPPER API (hex) */
#include <stdio.h>
#include <stdlib.h>
#include "../../../src/core/vmu_native_layout.c"
static const char *tf(bool b) {return b?"true":"false";}
int main(int argc,char **argv) {
    if(argc!=9) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file) return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *p=malloc((size_t)length);if(!p || fread(p,1,(size_t)length,file)!=(size_t)length) return 2;
    fclose(file);
    const uint32_t base=UINT32_C(0x8c010000);size_t n=(size_t)length;
    uint32_t v[7];for(unsigned i=0;i<7u;i++) v[i]=(uint32_t)strtoul(argv[2+i],NULL,16);
    struct kui_vmu_native_discovery d;memset(&d,0,sizeof d);
    d.load_address=base;d.image_bytes=(uint32_t)n;d.initializer=v[0];d.manager_cell=v[1];
    d.manager_initial=v[2];d.lock_cell=v[3];
    uint32_t one=0,two=0,flag=0;
    printf("{\"timers\":%s",tf(timers(p,n,base,&one,&two)));
    /* gun() looks for a BSR to completion_call-span; give it the server entry through the uniform span. */
    d.family=KUI_VMU_NATIVE_FAMILY_UNIFORM_V1;d.completion_call=v[4]+kui_vmu_native_server_span(d.family);
    printf(",\"gun\":%s",tf(gun(p,n,base,&d,&flag)));
    printf(",\"init_uniform\":%s",tf(uniform_initializer(p,n,base,&d)));
    d.family=KUI_VMU_NATIVE_FAMILY_EARLY_V1;
    printf(",\"init_pd146\":%s",tf(uniform_initializer(p,n,base,&d)));
    /* The two wrapper scans of uniform_from_bound, counted over the whole image. */
    static const struct witness wrap[]={
        {0,0x4f22},{2,0x7ff4},{4,0x0002},{8,0x2f42},{10,0x4009},{12,0x1f51},{14,0x4009},
        {16,0xc90f},{18,0x1f02},{20,0x0002},{22,0x2039},{24,0xcbf0},{26,0x400e},
        {32,0x6242},{34,0x223b},{38,0x2422},{44,0x66f2},{46,0x6573},{48,0x430b},{50,0x54f1}};
    static const struct witness early_wrap[]={
        {0,0x4f22},{2,0x7ff4},{4,0x0002},{8,0x2f42},{10,0x4009},{12,0x1f51},{14,0x4009},
        {16,0xc90f},{18,0x1f02},{20,0x0002},{22,0x2039},{24,0xcbf0},{26,0x400e},{30,0x0009},
        {36,0x66f2},{38,0x6573},{40,0x430b},{42,0x54f1}};
    unsigned wraps=0,early_wraps=0,wrap_words=0,early_words=0;
    for(size_t s=0;s+52u<=n;s+=2u) {
        if(u16(p+s)!=0x4f22u || u16(p+s+2u)!=0x7ff4u) continue;
        if(WORDS(p,n,s,wrap)) ++wrap_words;
        if(WORDS(p,n,s,early_wrap)) ++early_words;
        uint32_t alias,capacity;
        if(WORDS(p,n,s,wrap) && word_literal(p,n,base,s+6u,3u,0xff0fu) && target(p,n,base,s+28u,4u,d.lock_cell) &&
           literal(p,n,base,s+30u,3u,&alias) && alias==0xa0000000u && literal(p,n,base,s+40u,7u,&capacity) &&
           capacity==0xc000u && bsr_code(p,n,base,s+36u) && target(p,n,base,s+42u,3u,d.initializer)) ++wraps;
        if(WORDS(p,n,s,early_wrap) && word_literal(p,n,base,s+6u,3u,0xff0fu) && bsr_code(p,n,base,s+28u) &&
           literal(p,n,base,s+32u,7u,&capacity) && capacity==0xc000u && target(p,n,base,s+34u,3u,d.initializer))
            ++early_wraps;
    }
    printf(",\"wrapper_pd150_words\":%u,\"wrapper_pd150\":%u,\"wrapper_pd146_words\":%u,\"wrapper_pd146\":%u",
        wrap_words,wraps,early_words,early_wraps);
    static const struct witness upper[]={
        {0,0x2fe6},{2,0x2fd6},{4,0x2fc6},{6,0x2fb6},{8,0x2fa6},{10,0x2f96},{12,0x2f86},{14,0x4f22},{16,0x7ff8},
        {20,0xee00},{24,0xe101},{30,0x1f51},{32,0x65e3},{34,0x2f62},{36,0x2342},{40,0x22e2},
        {46,0x2012},{48,0x23e2},{50,0x420b},{52,0x64c3},{54,0x63f2},{56,0x2338},{58,0x8909},
        {60,0x53f1},{62,0x2338},{64,0x8906},{68,0xe301},{70,0x2232},{74,0x65f2},{76,0x430b},{78,0x54f1}};
    unsigned uppers=0,upper_words=0;
    for(size_t s=0;s+80u<=n;s+=2u) {
        if(u16(p+s)!=0x2fe6u || u16(p+s+2u)!=0x2fd6u || !WORDS(p,n,s,upper)) continue;
        ++upper_words;
        if(upper_context(p,n,base,s,false) && target(p,n,base,s+72u,3u,v[5])) ++uppers;
    }
    printf(",\"upper_words\":%u,\"upper\":%u",upper_words,uppers);
    /* The reviewed root forms of uniform_from_bound, with the API as the upper target. */
    unsigned roots=0,r1_roots=0,r5_roots=0,tail_roots=0;
    for(size_t s=8u;s+4u<=n;s+=2u) {
        uint32_t a,b,c,e;
        if((u16(p+s)&0xf0ffu)==0x400bu && uniform_root(p,n,base,s,v[6],&a,&b,&c,&e)) ++roots;
        if(uniform_r1_root(p,n,base,s,v[6],&a,&b,&c,&e)) ++r1_roots;
        if((u16(p+s)&0xf0ffu)==0x400bu && uniform_r5_root(p,n,base,s,v[6],&a,&b,&c,&e)) ++r5_roots;
        if(uniform_tail_root(p,n,base,s,v[6],&a,&b,&c,&e)) ++tail_roots;
    }
    printf(",\"roots\":%u,\"r1_roots\":%u,\"r5_roots\":%u,\"tail_roots\":%u}\n",roots,r1_roots,r5_roots,tail_roots);
    free(p);return 0;
}
