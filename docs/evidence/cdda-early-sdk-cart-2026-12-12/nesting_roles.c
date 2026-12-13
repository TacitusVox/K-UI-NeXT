/* SPDX-License-Identifier: GPL-3.0-only */
/* CART diagnosis (host only): for one program, on the file or on a dump of the start-up model's memory, the
 * nesting mode's parts as src/core/native_sdk_sci_family.inc reviews them. Production code is included whole and
 * unchanged. Prints JSON: the early family's roles (file image), which initializer shape it has and where, the
 * reviewed install routine's fingerprint at the place early_nesting_common() looks (0x15A before the initializer)
 * and at every even offset of the image (where it matches), the nesting handler's fingerprint at common+0x14C and
 * its event word, the SHA-256 of the 0x84-byte window at the install routine's place, and how many of its nine
 * literal loads name their role in the reviewed shape and in the shape CART's routine has (9 of 9 is a match).
 * usage: nesting_roles IMAGE [RAM_DUMP]   (IMAGE: the program file; with RAM_DUMP the live image is used) */
#include <stdio.h>
#include <stdlib.h>
/* ROUTE_C names another copy of the route source (the prototype, proto.py); unset, the production file. */
#ifndef ROUTE_C
#define ROUTE_C "../../../src/core/native_sdk_sci_route.c"
#endif
#include ROUTE_C
int main(int argc,char **argv){
    if(argc<2)return 2;
    const uint32_t load=0x8c010000u;
    unsigned char *file=malloc(0x1000000u);FILE *f=fopen(argv[1],"rb");if(!f)return 2;size_t n=fread(file,1,0x1000000u-0x10000u,f);fclose(f);
    const uint8_t *p=file;
    if(argc>2){unsigned char *ram=malloc(0x1000000u);f=fopen(argv[2],"rb");if(!f||fread(ram,1,0x1000000u,f)!=0x1000000u)return 2;fclose(f);p=ram+0x10000u;}
    struct early_family e;memset(&e,0,sizeof e);int r=early_family(file,n,load,&e);
    printf("{\"early_family_file\":%d",r);
    if(r!=1){printf("}\n");return 0;}
    size_t common_at=e.stub_at+EARLY_STUB_BYTES,nesting_at=common_at+EARLY_COMMON_BYTES,expevt_at=e.stub_at-EARLY_STUB_BYTES;
    uint32_t area=e.event&0xe0000000u;
    /* the initializer: the reviewed one, or the loop */
    static const uint16_t init_holes[]={0x2au},loop_holes[]={0x2eu},nesting_hole[]={EARLY_NESTING_EVENT};
    size_t init_at=0;const char *shape="none";
    for(size_t at=0;at+0x2eu<=n;at+=2)if(u16(p+at)==0x9511u&&u16(p+at+2)==0x9411u&&normalized(p+at,0x2eu,init_holes,1u,family_init)){init_at=at;shape="reviewed";}
    for(size_t at=0;at+0x32u<=n;at+=2)if((u16(p+at)&0xff00u)==0x9600u&&u16(p+at+2)==0xe540u&&normalized(p+at,0x32u,loop_holes,1u,family_init_loop)){init_at=at;shape="loop";}
    printf(",\"initializer\":\"%s\",\"initializer_at\":\"%08x\",\"common\":\"%08x\",\"nesting_place\":\"%08x\"",shape,load+(uint32_t)init_at,e.common,
        ((load+(uint32_t)nesting_at)&0x1fffffffu)|area);
    printf(",\"template_common_word_intevt\":\"%08x\",\"template_common_word_expevt\":\"%08x\"",u32(p+e.stub_at+0x30u),u32(p+expevt_at+0x30u));
    bool nest_fp=normalized(p+nesting_at,EARLY_NESTING_BYTES,nesting_hole,1u,early_nesting);
    printf(",\"nesting_handler_fingerprint\":%s,\"nesting_event_word\":\"%08x\",\"event\":\"%08x\"",nest_fp?"true":"false",u32(p+nesting_at+EARLY_NESTING_EVENT),e.event);
    bool at15a=init_at>=EARLY_INSTALL_BEFORE_INIT&&normalized(p+init_at-EARLY_INSTALL_BEFORE_INIT,EARLY_INSTALL_BYTES,NULL,0u,early_install);
    printf(",\"install_fingerprint_at_init_minus_15a\":%s",at15a?"true":"false");
    printf(",\"install_fingerprint_matches_at\":[");unsigned k=0;
    for(size_t at=0;at+EARLY_INSTALL_BYTES<=n;at+=2)if(normalized(p+at,EARLY_INSTALL_BYTES,NULL,0u,early_install))printf("%s\"%08x\"",k++?",":"",load+(uint32_t)at);
    printf("]");
    if(init_at>=EARLY_INSTALL_BEFORE_INIT){
        size_t install=init_at-EARLY_INSTALL_BEFORE_INIT;
        /* the window's SHA-256 with no hole, as normalized() takes it */
        struct kui_sha256 h;uint8_t d[32];kui_sha256_init(&h);kui_sha256_update(&h,p+install,EARLY_INSTALL_BYTES);kui_sha256_digest(&h,d);
        printf(",\"install_at\":\"%08x\",\"install_window_sha256\":\"",load+(uint32_t)install);for(int i=0;i<32;i++)printf("%02x",d[i]);printf("\"");
        uint32_t intevt_word=((load+(uint32_t)e.stub_at+0x30u)&0x1fffffffu)|area,expevt_word=((load+(uint32_t)expevt_at+0x30u)&0x1fffffffu)|area;
        uint32_t nesting=((load+(uint32_t)nesting_at)&0x1fffffffu)|area,sp_word=e.event-4u,after=e.event+4u;
        /* every MOV.L @(disp,PC) of the two arms: the reviewed shape, and the shape CART's routine has */
        const struct {size_t instruction;unsigned reg;uint32_t value;} shapes[2][9]={
            {{0x1eu,7u,intevt_word},{0x2cu,2u,after},{0x2eu,0u,expevt_word},{0x30u,4u,nesting},{0x32u,3u,sp_word},
             {0x3eu,2u,after},{0x40u,3u,sp_word},{0x42u,4u,e.common},{0x44u,0u,expevt_word}},
            {{0x1eu,7u,sp_word},{0x2cu,2u,intevt_word},{0x2eu,3u,after},{0x30u,4u,nesting},{0x32u,0u,expevt_word},
             {0x3eu,2u,intevt_word},{0x40u,3u,after},{0x42u,4u,e.common},{0x44u,0u,expevt_word}}};
        for(unsigned s=0;s<2;s++){unsigned pass=0;
            for(unsigned i=0;i<9;i++){uint32_t v=0;pass+=install_literal(p,n,load,install,shapes[s][i].instruction,shapes[s][i].reg,&v)&&v==shapes[s][i].value;}
            printf(",\"%s_shape_literals\":%u",s?"cart":"reviewed",pass);}
    }
    printf("}\n");return 0;
}
