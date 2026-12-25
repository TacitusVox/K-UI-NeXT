/* SPDX-License-Identifier: GPL-3.0-only */
/* pd 1.07 study (docs/cdda-early-sdk-pd107-study.md), question 2: two of today's layout steps on the pd 1.07
 * programs, production code unchanged (src/core/vmu_native_layout.c included whole, built with
 * KUI_NATIVE_LAYOUT_RULES as K-UI is, so its static parts can be called):
 *   timers - today's timers(): the two TMU dispatchers with their registrations (image-wide);
 *   roots  - each reviewed root form of uniform_from_bound() counted over every JSR/JMP in the image, with the
 *            pd 1.07 API (from drv107.py) as the upper target: the first form, the R1 target, the R5-delay form,
 *            the tail thunk and rule D2 (a JSR whose delay slot stores a register to memory). For each form
 *            that is found exactly once, the RX and TX words and TX - RX.
 * Prints flags, counts and addresses only, never program bytes.
 * usage: layout107 PROGRAM API(hex) */
#include <stdio.h>
#include <stdlib.h>
#include "../../../src/core/vmu_native_layout.c"
static const char *tf(bool b) {return b?"true":"false";}
int main(int argc,char **argv) {
    if(argc!=3) return 2;
    FILE *file=fopen(argv[1],"rb");if(!file) return 2;
    fseek(file,0,SEEK_END);long length=ftell(file);fseek(file,0,SEEK_SET);
    uint8_t *p=malloc((size_t)length);if(!p || fread(p,1,(size_t)length,file)!=(size_t)length) return 2;
    fclose(file);
    const uint32_t base=UINT32_C(0x8c010000);size_t n=(size_t)length;
    const uint32_t api=(uint32_t)strtoul(argv[2],NULL,16);
    uint32_t one=0,two=0;
    printf("{\"timers\":%s",tf(timers(p,n,base,&one,&two)));
    static const char *const names[5]={"first","r1","r5","tail","store_d2"};
    unsigned count[5]={0};uint32_t call[5]={0},rx[5]={0},tx[5]={0};
    for(size_t s=8u;s+4u<=n;s+=2u) {
        uint32_t a,b,c,e;bool hit[5];
        hit[0]=(u16(p+s)&0xf0ffu)==0x400bu && uniform_root(p,n,base,s,api,&a,&b,&c,&e);
        if(hit[0]) {rx[0]=b;tx[0]=e;}
        hit[1]=uniform_r1_root(p,n,base,s,api,&a,&b,&c,&e);
        if(hit[1]) {rx[1]=b;tx[1]=e;}
        hit[2]=(u16(p+s)&0xf0ffu)==0x400bu && uniform_r5_root(p,n,base,s,api,&a,&b,&c,&e);
        if(hit[2]) {rx[2]=b;tx[2]=e;}
        hit[3]=uniform_tail_root(p,n,base,s,api,&a,&b,&c,&e);
        if(hit[3]) {rx[3]=b;tx[3]=e;}
        hit[4]=(u16(p+s)&0xf0ffu)==0x400bu && uniform_store_root(p,n,base,s,api,&a,&b,&c,&e);
        if(hit[4]) {rx[4]=b;tx[4]=e;}
        for(unsigned i=0;i<5u;i++) if(hit[i]) {++count[i];call[i]=base+(uint32_t)s;}
    }
    for(unsigned i=0;i<5u;i++) {
        printf(",\"%s\":%u",names[i],count[i]);
        if(count[i]==1u) printf(",\"%s_call\":\"%08x\",\"%s_rx\":\"%08x\",\"%s_tx\":\"%08x\",\"%s_tx_minus_rx\":\"%x\"",
            names[i],call[i],names[i],rx[i],names[i],tx[i],names[i],tx[i]-rx[i]);
    }
    printf("}\n");
    free(p);return 0;
}
