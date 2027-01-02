/* SPDX-License-Identifier: GPL-3.0-only */
/* The sector codecs of the timing program: round trips, damaged blocks with a
 * guard round the output, and a digest of every answer. The PC and the SH-4
 * build (qemu-sh4, with the console's own assembly) must print the same. */
#include "sector_codecs.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef int (*unpack_fn)(const uint8_t *,uint32_t,uint8_t *,uint32_t);
static const struct {const char *name;unpack_fn unpack;bool checked;} codecs[]={
    {"lz4",kui_lz4_unpack,true},{"lzo",kui_lzo_unpack,true},
    {"lzo-fast",kui_lzo_unpack_fast,false},{"zx",kui_zx_unpack,true}};
enum { CODECS=sizeof(codecs)/sizeof(codecs[0]), GUARD=64 };
static uint8_t sector[KUI_SECTOR_BYTES];
static _Alignas(32) uint8_t packed[KUI_SECTOR_PACK_BYTES+64u],damaged[KUI_SECTOR_PACK_BYTES+64u];
static _Alignas(32) uint8_t out[GUARD+KUI_SECTOR_BYTES+GUARD];
static uint32_t digest=2166136261u,state=0x2545f491u;
static uint64_t sizes[CODECS];
static unsigned shrunk[CODECS],refused,tried;

static uint32_t next(void) {state^=state<<13;state^=state>>17;state^=state<<5;return state;}
static void add(const void *data,size_t n) {
    const uint8_t *p=data;
    while(n--) digest=(digest^*p++)*16777619u;
}
static int pack(unsigned codec,void *work) {
    memset(packed,0,sizeof(packed));
    return codec==0?kui_lz4_pack(sector,packed):codec==3?kui_zx_pack(sector,packed):
        kui_lzo_pack(sector,packed,work);
}
static int unpack(unsigned codec,const uint8_t *in,uint32_t bytes) {
    memset(out,0xa5,sizeof(out));
    int got=codecs[codec].unpack(in,bytes,out+GUARD,KUI_SECTOR_BYTES);
    for(unsigned i=0;i<GUARD;i++) assert(out[i]==0xa5 && out[GUARD+KUI_SECTOR_BYTES+i]==0xa5);
    assert(got<=(int)KUI_SECTOR_BYTES);
    return got;
}
static void damage(unsigned codec,uint32_t bytes) {
    for(unsigned kind=0;kind<8u;kind++) {
        /* The input sits at the end of its own allocation. One byte more is
         * allowed to be read, and no more. */
        uint32_t n=bytes;
        memcpy(damaged,packed,bytes);
        if(kind==0) n=bytes/2u;
        else if(kind==1) n=bytes-1u;
        else if(kind==2) n=next()%bytes;
        else if(kind==3) memset(damaged,0,bytes);
        else if(kind==4) memset(damaged,0xff,bytes);
        else if(kind==5) for(uint32_t i=0;i<bytes;i++) damaged[i]=(uint8_t)next();
        else for(unsigned i=0;i<kind-5u;i++) damaged[next()%bytes]^=(uint8_t)(1u<<next()%8u);
        uint8_t *tight=malloc(n+1u);
        assert(tight);
        memcpy(tight,damaged,n);
        tight[n]=0x5a;
        int got=unpack(codec,tight,n);
        add(&got,sizeof(got));
        if(got>0) add(out+GUARD,(size_t)got);
        if(kind<3u) assert(got!=(int)KUI_SECTOR_BYTES);
        ++tried;refused+=got!=(int)KUI_SECTOR_BYTES;
        free(tight);
    }
}
static void one(void *work) {
    for(unsigned codec=0;codec<CODECS;codec++) {
        int bytes=pack(codec,work);
        assert(bytes>=0 && bytes<(int)KUI_SECTOR_BYTES);
        sizes[codec]+=bytes?(unsigned)bytes:KUI_SECTOR_BYTES;
        add(&bytes,sizeof(bytes));
        if(!bytes) continue;
        ++shrunk[codec];
        add(packed,(size_t)bytes);
        assert(unpack(codec,packed,(uint32_t)bytes)==(int)KUI_SECTOR_BYTES);
        assert(!memcmp(out+GUARD,sector,KUI_SECTOR_BYTES));
        if(codecs[codec].checked) damage(codec,(uint32_t)bytes);
    }
}
int main(int argc,char **argv) {
    void *work=malloc(KUI_LZO_WORK_BYTES);
    assert(work && kui_lzo_start());
    for(unsigned round=0;round<400u;round++) {
        /* From blank over repetitive and sparse to random. */
        const unsigned kind=round%8u,span=1u+next()%300u;
        for(unsigned i=0;i<KUI_SECTOR_BYTES;i++)
            sector[i]=kind==0?(uint8_t)round:kind==1?(uint8_t)(i/span):kind==2?(uint8_t)next():
                kind==3?(i>=span && next()%16u?sector[i-span]:(uint8_t)next()):
                kind==4?(uint8_t)(next()%4u):kind==5?(next()%9u?0:(uint8_t)next()):
                kind==6?(uint8_t)(i%7u==span%7u?next():i>>3):
                (i>64u && next()%40u?sector[i-1u-next()%3u]:(uint8_t)(next()%64u));
        one(work);
    }
    for(int i=1;i<argc;i++) {
        FILE *f=fopen(argv[i],"rb");
        assert(f);
        while(fread(sector,1,sizeof(sector),f)==sizeof(sector)) one(work);
        fclose(f);
    }
    for(unsigned codec=0;codec<CODECS;codec++)
        printf("%s: %u shrunk, %llu bytes\n",codecs[codec].name,shrunk[codec],(unsigned long long)sizes[codec]);
    printf("damaged: %u of %u refused\ndigest %08x\n",refused,tried,(unsigned)digest);
    free(work);
    return 0;
}
