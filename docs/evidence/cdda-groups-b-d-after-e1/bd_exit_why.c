/* SPDX-License-Identifier: GPL-3.0-only */
/* Groups B and D after rule E1 (docs/cdda-groups-b-d-after-e1-study.md): why the exit check refuses one program.
 * The production exit check (K-UI 2ef39f4e2f3c's src/core/vmu_native_exit.c and its firmware include) is compiled
 * into this file unchanged, so its own static shape tests answer each question: the exit pairs it knows and where
 * they stand, the loaders and loader prologues, every PC-relative load of the two firmware addresses the census
 * counts (the system-call vector 0x8c0000e0 and the boot entry 0x8c008300) with its owner, the restart routines
 * (CRT prologues) with the first condition of the present witness that fails, the firmware check body, and, for the
 * windows the check would hook, the halfwords and words that refer into them. Near misses: for each head of a known
 * pair or loader, how many of its witness halfwords differ, and the first few offsets that differ.
 * Prints offsets, counts and platform constants only, never program bytes.  usage: bd_exit_why STARTUP [EXTRA...]
 * EXTRA: up to three hook windows as absolute addresses "submit,initializer,release" (12, 12 and 20 bytes). */
#include "vmu_native_exit.c"
#include "kui/vmu_native_patch.h"
#include <stdio.h>
#include <stdlib.h>
static const char *tf(bool b) {return b?"true":"false";}
/* The witness tables, copied from the static functions above so a near miss can be counted. Only the halfword
 * witnesses: a full match still has to pass the production function. */
static const struct witness pair_w[]={
    {2,0x6030},{4,0x600c},{6,0x8801},{8,0x8b0e},{12,0x6020},{14,0x600c},
    {16,0x8801},{18,0x8b02},{22,0x412b},{24,0x0009},{30,0x2012},
    {34,0x6312},{36,0x432b},{38,0xe403},{42,0x6212},{44,0x422b},{46,0xe401},
    {48,0x4f22},{52,0x430b},{54,0x0009},{58,0xe402},{60,0x6032},
    {62,0x402b},{64,0x4f26}};
static const struct witness pvr_w[]={
    {6,0x2232},{8,0x6010},{10,0x600c},{12,0x8801},{14,0x8b0e},
    {18,0x6030},{20,0x600c},{22,0x8801},{24,0x8b02},{28,0x422b},{30,0x0009},
    {36,0x2022},{40,0x6122},{42,0x412b},{44,0xe403},{48,0x6032},
    {50,0x402b},{52,0xe401},{54,0x4f22},{58,0x430b},{60,0x0009},
    {64,0xe402},{66,0x6032},{68,0x402b},{70,0x4f26},{74,0x0000}};
static const struct witness early_w[]={
    {0,0xd206},{2,0x6322},{4,0x432b},{6,0xe401},
    {8,0x4f22},{10,0xd305},{12,0x430b},{14,0x0009},{16,0xd302},{18,0xe402},
    {20,0x6032},{22,0x402b},{24,0x4f26}};
static const struct witness loader_w[]={
    {0,0x2fe6},{2,0x2fd6},{4,0x4f22},{6,0x7ff4},{8,0x1f42},{14,0x1f51},
    {16,0x430b},{18,0xed00},{22,0x65d3},{24,0x430b},{26,0x54f2},
    {28,0x6e03},{30,0x2ee8},{32,0x8911},{36,0x65f3},{38,0x430b},{40,0x64e3},
    {44,0x65f2},{46,0x56f1},{48,0x430b},{50,0x64e3},{52,0x2008},
    {54,0x8d01},{56,0x64e3},{58,0xedff},{62,0x430b},{64,0x0009},
    {66,0xa001},{68,0x0009},{70,0xedff},{74,0x430b},{76,0x0009},
    {78,0x2dd8},{80,0x8902},{84,0x430b},{86,0x0009},
    {88,0x52f1},{90,0x420b},{92,0x0009},{94,0xe001},{96,0x7f0c},{98,0x4f26},
    {100,0x6df6},{102,0x000b},{104,0x6ef6},{110,0xafc7},{112,0xe601},{114,0x0000}};
static const struct witness compact_w[]={
    {0,0x2fe6},{2,0x4f22},{4,0x7ff4},{6,0x1f42},{12,0x430b},{14,0x1f51},
    {18,0xe500},{20,0x430b},{22,0x54f2},{24,0x6e03},{26,0x2ee8},{28,0x890b},
    {32,0x65f3},{34,0x430b},{36,0x64e3},{40,0x65f2},{42,0x56f1},{44,0x430b},{46,0x64e3},
    {50,0x420b},{52,0x64e3},{56,0x430b},{58,0x0009},{60,0x52f1},{62,0x420b},{64,0x0009},
    {66,0xe001},{68,0x7f0c},{70,0x4f26},{72,0x000b},{74,0x6ef6},{80,0xafd6},{82,0xe601}};
static void misses(const uint8_t *p,size_t n,size_t at,const struct witness *w,size_t count) {
    unsigned miss=0u;printf("{\"at\":%zu,\"differ\":[",at);
    for(size_t i=0;i<count;i++) {
        if(at+w[i].at+2u>n) {printf("%s%u",miss++?",":"",w[i].at);continue;}
        if(u16(p+at+w[i].at)!=w[i].word) printf("%s%u",miss++?",":"",w[i].at);
    }
    printf("],\"of\":%zu}",count);
}
#define MISSES(p,n,at,w) misses((p),(n),(at),(w),sizeof(w)/sizeof((w)[0]))
/* crt_bootstrap's conditions one at a time: the number of the first that fails, 0 when all hold. */
static int crt_step(const uint8_t *p,size_t bytes,uint32_t load,size_t at,uint32_t *stack_o,uint32_t *begin_o,
    uint32_t *end_o) {
    static const struct witness w[]={
        {0,0x006a},{2,0xc906},{4,0x406a},{8,0x6f02},
        {14,0xe000},{16,0x6303},{18,0xa002},{20,0x3548},
        {22,0x0434},{24,0x7001},{26,0x3507},{28,0x89fb},
        {32,0x400b},{34,0x0009},{38,0x400b},{40,0x0009},
        {44,0x400b},{46,0x0009},{48,0xaffe},{50,0x0009}};
    if(bytes-at<0x4cu) return 1;
    if(!WORDS(p,at,w)) {
        for(size_t i=0;i<sizeof(w)/sizeof(w[0]);i++) if(u16(p+at+w[i].at)!=w[i].word) return 100+(int)w[i].at;
    }
    if((u16(p+at+6u)&0xff00u)!=0xc700u) return 2;
    uint32_t stack_slot=((load+(uint32_t)at+10u)&~3u)+4u*(u16(p+at+6u)&255u);
    if(stack_slot!=load+(uint32_t)at+0x40u) return 3;
    uint32_t stack=u32(p+at+0x40u),slot,begin,end,initialize,cleanup;*stack_o=stack;
    if(!literal(p,bytes,load,at+10u,5u,&slot,&end) || slot!=load+(uint32_t)at+0x48u) return 4;
    *end_o=end;
    if(!literal(p,bytes,load,at+12u,4u,&slot,&begin) || slot!=load+(uint32_t)at+0x44u) return 5;
    *begin_o=begin;
    if(!direct(begin) || !direct(end) || !direct(stack)) return 6;
    if(stack&31u) return 7;
    if((begin&UINT32_C(0xe0000000))!=(end&UINT32_C(0xe0000000))) return 8;
    if(physical(begin)!=physical(load)+(uint32_t)bytes) return 9;
    if(physical(end)<=physical(begin)+32u) return 10;
    if(physical(stack)!=physical(end)-32u) return 11;
    if(!code_at(p,bytes,load,at+30u,0u,at+0x3cu,&initialize)) return 12;
    if(!value_at(p,bytes,load,at+36u,0u,at+0x34u,UINT32_C(0x8c008300))) return 13;
    if(!code_at(p,bytes,load,at+42u,0u,at+0x38u,&cleanup)) return 14;
    uint32_t first=physical(load)+(uint32_t)at,last=first+0x4cu;
    if(physical(initialize)>=first && physical(initialize)<last) return 15;
    if(physical(cleanup)>=first && physical(cleanup)<last) return 16;
    return 0;
}
/* What refers into a window, as kui_vmu_native_patch_no_interior's scan sees it (copied kinds: an encoded
 * branch into the window's inside, an aligned image pointer to its inside, a PC-relative read reaching it). */
static void refs(const uint8_t *p,size_t n,uint32_t load,uint32_t begin,uint32_t bytes,const char *name) {
    uint32_t first=physical(begin),last=first+bytes;unsigned shown=0u;
    printf("{\"window\":\"%s\",\"begin\":%u,\"bytes\":%u,\"production\":%s,\"islands\":%s,\"sources\":[",name,
        (unsigned)(physical(begin)-physical(load)),bytes,
        tf(kui_vmu_native_patch_no_interior(p,n,load,begin,bytes)),
        tf(kui_vmu_native_patch_no_interior_islands(p,n,load,begin,bytes)));
    for(size_t at=0;at+2u<=n && shown<8u;at+=2u) {
        uint16_t op=u16(p+at);int32_t d=0;bool br=false;
        if((op&0xf000u)==0xa000u || (op&0xf000u)==0xb000u) {d=(int32_t)((op&4095u)^2048u)-2048;br=true;}
        else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u || (op&0xff00u)==0x8d00u || (op&0xff00u)==0x8f00u)
            {d=(int32_t)((op&255u)^128u)-128;br=true;}
        if(br) {
            uint32_t t=physical(load+(uint32_t)at+4u+(uint32_t)(2*d));
            if(t>first && t<last) {printf("%s{\"at\":%zu,\"kind\":\"branch\",\"to\":%u}",shown++?",":"",at,t-first);}
        }
        if(!((load+(uint32_t)at)&3u) && at+4u<=n) {
            uint32_t v=u32(p+at),t=physical(v);
            if(direct(v) && t>first && t<last) printf("%s{\"at\":%zu,\"kind\":\"pointer\",\"to\":%u}",shown++?",":"",at,t-first);
        }
    }
    printf("]}");
}
int main(int argc,char **argv) {
    if(argc<2) return 2;
    FILE *f=fopen(argv[1],"rb");if(!f) return 2;
    fseek(f,0,SEEK_END);long len=ftell(f);fseek(f,0,SEEK_SET);
    uint8_t *p=malloc((size_t)len);if(!p || fread(p,1,(size_t)len,f)!=(size_t)len) return 2;fclose(f);
    const uint32_t load=UINT32_C(0x8c010000);size_t sel=0u;
    size_t n=kui_vmu_native_program_extent(p,(size_t)len,load,&sel)?sel:(size_t)len;
    printf("{\"bytes\":%zu",n);
    /* Pairs the check knows, and heads of each with how many witness halfwords differ. */
    printf(",\"pairs\":[");unsigned k=0u;
    for(size_t at=0;at+0x60u<=n;at+=4u) {
        uint32_t c;
        if(exit_pair(p,n,load,at,&c)) printf("%s{\"kind\":\"ordinary\",\"at\":%zu}",k++?",":"",at);
        if(exit_pvr_pair(p,n,load,at,&c)) printf("%s{\"kind\":\"pvr\",\"at\":%zu}",k++?",":"",at);
        if(exit_early_pair(p,n,load,at,&c)) printf("%s{\"kind\":\"early\",\"at\":%zu}",k++?",":"",at);
    }
    printf("],\"pair_heads\":[");k=0u;
    for(size_t at=0;at+0x60u<=n;at+=2u) {
        uint16_t op=u16(p+at),next=u16(p+at+2u);
        if((op&0xff00u)==0xd300u && next==0x6030u) {printf("%s{\"kind\":\"ordinary\",\"m\":",k++?",":"");MISSES(p,n,at,pair_w);printf("}");}
        else if((op&0xff00u)==0xd100u && (next&0xff00u)==0x9300u) {printf("%s{\"kind\":\"pvr\",\"m\":",k++?",":"");MISSES(p,n,at,pvr_w);printf("}");}
        else if(op==0xd206u && next==0x6322u) {printf("%s{\"kind\":\"early\",\"m\":",k++?",":"");MISSES(p,n,at,early_w);printf("}");}
    }
    /* Loaders: each 2fe6 head with what the production tests say, and near misses of the two loader shapes. */
    printf("],\"loaders\":[");k=0u;
    for(size_t at=0;at+24u<=n;at+=2u) {
        if(u16(p+at)!=0x2fe6u) continue;
        bool ordinary_head=at+8u<=n && u16(p+at+2u)==0x2fd6u && u16(p+at+4u)==0x4f22u && u16(p+at+6u)==0x7ff4u;
        bool compact_head=at+6u<=n && u16(p+at+2u)==0x4f22u && u16(p+at+4u)==0x7ff4u;
        bool prologue=exec_prologue(p,n,at);
        if(!ordinary_head && !compact_head && !prologue) continue;
        struct exec_shape s;
        bool o=at+0x9cu<=n && exec_loader(p,n,load,at,0u,false,&s,false);
        bool of=at+0x9cu<=n && exec_loader(p,n,load,at,0u,false,&s,true);
        bool pv=at+0xa8u<=n && exec_loader(p,n,load,at,0u,true,&s,false);
        bool c=at+0x78u<=n && exec_compact(p,n,load,at,&s);
        printf("%s{\"at\":%zu,\"aligned\":%s,\"prologue\":%s,\"ordinary_head\":%s,\"compact_head\":%s,"
            "\"ordinary_any_exit\":%s,\"ordinary_fill\":%s,\"pvr\":%s,\"compact\":%s,\"near\":",
            k++?",":"",at,tf(!(at&3u)),tf(prologue),tf(ordinary_head),tf(compact_head),tf(o),tf(of),tf(pv),tf(c));
        if(ordinary_head) MISSES(p,n,at,loader_w); else MISSES(p,n,at,compact_w);
        printf("}");
    }
    /* The census: every PC-relative load of the two firmware addresses. */
    printf("],\"census\":[");k=0u;
    for(size_t at=0;at+2u<=n;at+=2u) {
        uint16_t op=u16(p+at);uint32_t a,v;
        if((op&0xf000u)!=0xd000u || !literal(p,n,load,at,(op>>8)&15u,&a,&v) || !direct(v)) continue;
        if(physical(v)!=UINT32_C(0x0c0000e0) && physical(v)!=UINT32_C(0x0c008300)) continue;
        printf("%s{\"at\":%zu,\"value\":%u,\"reg\":%u,\"slot\":%u}",k++?",":"",at,v,(op>>8)&15u,
            (unsigned)(physical(a)-physical(load)));
    }
    /* Restart routines: CRT prologues and the first condition of the witness that fails. */
    printf("],\"crt\":[");k=0u;
    for(size_t at=0;at+0x4cu<=n;at+=2u) {
        if(!crt_prologue(p,n,at)) continue;
        uint32_t st=0,b=0,e=0;int step=crt_step(p,n,load,at,&st,&b,&e);
        printf("%s{\"at\":%zu,\"aligned\":%s,\"bootstrap\":%s,\"step\":%d,\"stack\":%u,\"begin\":%u,\"end\":%u,"
            "\"image_end\":%u,\"closed\":%s}",k++?",":"",at,tf(!(at&3u)),tf(crt_bootstrap(p,n,load,at)),step,st,b,e,
            (unsigned)(physical(load)+(uint32_t)n),tf(crt_no_external_interiors(p,n,load,at)));
    }
    /* Firmware check: prefixes and full bodies. */
    printf("],\"firmware\":[");k=0u;
    for(size_t at=0;at+8u<=n;at+=2u) if(firmware_exit_prefix(p,n,at))
        printf("%s{\"at\":%zu,\"body\":%s}",k++?",":"",at,tf(firmware_exit_body(p,n,at)));
    printf("]");
    /* Hook windows asked for on the command line: absolute address and size. */
    if(argc>2) {
        printf(",\"windows\":[");
        for(int i=2;i<argc;i++) {
            unsigned long b=strtoul(argv[i],NULL,0),s=12u;char *comma=strchr(argv[i],':');
            if(comma) s=strtoul(comma+1,NULL,0);
            if(i>2) printf(",");
            refs(p,n,load,(uint32_t)b,(uint32_t)s,argv[i]);
        }
        printf("]");
    }
    printf("}\n");free(p);return 0;
}
