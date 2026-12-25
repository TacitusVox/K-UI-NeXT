/* SPDX-License-Identifier: GPL-3.0-only */
/* The scan index (docs/kui-launch-prep-speed-spec.md 3, 9.3, 9.4): authored
 * fixtures and the mutations the checks must catch. Every converted loop
 * here is compared with the same loop stepping every position through an
 * independent class predicate. Built with KUI_NATIVE_SCAN_INDEX_TEST, and
 * once more with the shadow (KUI_NATIVE_SCAN_INDEX_SHADOW). */
#include "kui/native_scan_index.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t get16(const uint8_t *p) {return (uint16_t)(p[0]|p[1]<<8);}
static uint32_t get32(const uint8_t *p) {return (uint32_t)get16(p)|(uint32_t)get16(p+2)<<16;}
static void put16(uint8_t *p,uint16_t v) {p[0]=(uint8_t)v;p[1]=(uint8_t)(v>>8);}
static void put32(uint8_t *p,uint32_t v) {put16(p,(uint16_t)v);put16(p+2,(uint16_t)(v>>16));}
/* The classes as the spec writes them, at image offset y. */
static bool in_class(const uint8_t *image,size_t bytes,size_t y,unsigned set) {
    bool m=false;
    if(!(y&1u) && y+2u<=bytes) {
        const unsigned op=get16(image+y);
        static const struct {unsigned bit,mask,value;} rows[]={
            {KUI_SCAN_2FE6,0xffffu,0x2fe6u},{KUI_SCAN_4F22,0xffffu,0x4f22u},{KUI_SCAN_420B,0xffffu,0x420bu},
            {KUI_SCAN_430B,0xffffu,0x430bu},{KUI_SCAN_432B,0xffffu,0x432bu},{KUI_SCAN_9028,0xffffu,0x9028u},
            {KUI_SCAN_741F,0xffffu,0x741fu},{KUI_SCAN_D206,0xffffu,0xd206u},{KUI_SCAN_P2,0xffffu,0x2fe6u},
            {KUI_SCAN_P2,0xffffu,0x6242u},{KUI_SCAN_P2,0xffffu,0x20e9u},{KUI_SCAN_P2,0xffffu,0x2f86u},
            {KUI_SCAN_P2,0xffffu,0x6122u},{KUI_SCAN_P2,0xffffu,0x251bu},{KUI_SCAN_JSR,0xf0ffu,0x400bu},
            {KUI_SCAN_D3XX,0xff00u,0xd300u},{KUI_SCAN_D1XX,0xff00u,0xd100u},{KUI_SCAN_TRANS,0xe000u,0xa000u},
            {KUI_SCAN_TRANS,0xff00u,0x8900u},{KUI_SCAN_TRANS,0xff00u,0x8b00u},{KUI_SCAN_TRANS,0xff00u,0x8d00u},
            {KUI_SCAN_TRANS,0xff00u,0x8f00u},{KUI_SCAN_TRANS,0xff00u,0xc700u},{KUI_SCAN_MOVL,0xf000u,0xd000u},
            {KUI_SCAN_MOVW,0xf000u,0x9000u}};
        for(size_t i=0;i<sizeof(rows)/sizeof(rows[0]);i++)
            if((set&rows[i].bit) && (op&rows[i].mask)==rows[i].value) m=true;
    }
    if((set&KUI_SCAN_WORD) && !(y&3u) && y+4u<=bytes) {
        const uint32_t v=get32(image+y)&0x1fffffffu;
        if(v>=0x0c000000u && v<0x0d000000u) m=true;
    }
    return m;
}
/* One converted loop: the positions it visits. */
static size_t scan(const uint8_t *p,size_t n,size_t init,unsigned step,unsigned set,size_t *out,size_t cap,
    const uint8_t *image,size_t bytes) {
    size_t k=0;(void)image;(void)bytes;
    KUI_SCAN_FOR(size_t,at,init,at+2u<=n,step,set,p,n,
        in_class(image,bytes,(size_t)(p-image)+at,set) && !(((size_t)(p-image)+at)&1u)) {
        assert(k<cap);out[k++]=at;
    }
    return k;
}
/* What the loop must visit: with the index, the class positions; refused,
 * every position by its step. */
static size_t expected(const uint8_t *p,size_t n,size_t init,unsigned step,unsigned set,bool indexed,
    const uint8_t *image,size_t bytes,size_t *out,size_t cap) {
    size_t k=0;
    for(size_t at=init;at+2u<=n;at+=step)
        if(!indexed || in_class(image,bytes,(size_t)(p-image)+at,set)) {assert(k<cap);out[k++]=at;}
    return k;
}
static unsigned mismatches;
static size_t got[1u<<20],want[1u<<20];
static void check(const uint8_t *image,size_t bytes,size_t from,size_t n,size_t init,unsigned step,
    unsigned set,bool indexed) {
    const uint8_t *p=image+from;
    size_t a=scan(p,n,init,step,set,got,sizeof(got)/sizeof(got[0]),image,bytes);
    size_t b=expected(p,n,init,step,set,indexed,image,bytes,want,sizeof(want)/sizeof(want[0]));
    if(a!=b || memcmp(got,want,a*sizeof(got[0]))) ++mismatches;
}
static uint32_t rng=12345u;
static uint32_t next_random(void) {rng=rng*1103515245u+12345u;return rng>>8;}
/* An image with every class present, a little of each, under the entry cap. */
static void fill(uint8_t *image,size_t bytes) {
    static const uint16_t ops[]={0x2fe6,0x4f22,0x420b,0x430b,0x432b,0x9028,0x741f,0xd206,0x6242,0x20e9,0x2f86,
        0x6122,0x251b,0x410b,0x4b0b,0xd31c,0xd1f0,0xa123,0xb456,0x8901,0x8b02,0x8d03,0x8f04,0xc705,0xd7aa,0x9fbb};
    static const uint16_t other[]={0x0009,0x6012,0x000b,0xe100,0x3c08,0x7f04,0x2f42,0x8c01,0xc906,0x400a};
    for(size_t y=0;y+2u<=bytes;y+=2u) {
        uint32_t r=next_random();
        if(!(y&3u) && y+4u<=bytes && r%24u==0u) {
            static const uint32_t areas[]={0x00000000u,0x20000000u,0x40000000u,0x80000000u,0xa0000000u,0xc0000000u};
            put32(image+y,areas[r/24u%6u]|(0x0c000000u+(next_random()&0x00ffffffu)));y+=2u;continue;
        }
        put16(image+y,r%6u==1u?ops[r/6u%(sizeof(ops)/sizeof(ops[0]))]:other[r/6u%(sizeof(other)/sizeof(other[0]))]);
    }
    if(bytes&1u) image[bytes-1u]=0x2fu;
}
static const unsigned sets[]={
    KUI_SCAN_2FE6,KUI_SCAN_4F22,KUI_SCAN_420B,KUI_SCAN_430B,KUI_SCAN_432B,KUI_SCAN_9028,KUI_SCAN_741F,KUI_SCAN_D206,
    KUI_SCAN_P2,KUI_SCAN_JSR,KUI_SCAN_D3XX,KUI_SCAN_D1XX,KUI_SCAN_TRANS,KUI_SCAN_MOVL,KUI_SCAN_MOVW,KUI_SCAN_WORD,
    KUI_SCAN_TRANS|KUI_SCAN_WORD,KUI_SCAN_TRANS|KUI_SCAN_WORD|KUI_SCAN_MOVL|KUI_SCAN_MOVW,
    KUI_SCAN_2FE6|KUI_SCAN_741F,KUI_SCAN_MOVL|KUI_SCAN_WORD,KUI_SCAN_D3XX|KUI_SCAN_D1XX|KUI_SCAN_D206|KUI_SCAN_4F22,
    KUI_SCAN_2FE6|KUI_SCAN_P2,KUI_SCAN_MOVL|KUI_SCAN_D3XX};
/* Whole image, every set, steps 2 and 4, several starts; then sub-buffers. */
static void sweep(uint8_t *image,size_t bytes,bool indexed) {
    for(size_t s=0;s<sizeof(sets)/sizeof(sets[0]);s++)
        for(unsigned step=2u;step<=4u;step+=2u)
            for(size_t init=0;init<=16u;init+=init<4u?2u:init) {
                if(step==4u && (sets[s]&KUI_SCAN_WORD) && (init&3u)) continue;
                check(image,bytes,0,bytes,init,step,sets[s],indexed);
            }
    /* A sub-buffer inside the image: even offsets use the index (WORD only
     * at multiples of 4); odd ones step. */
    static const size_t offsets[]={2,4,6,0x20000,0x1fffe,0x20002};
    for(size_t o=0;o<sizeof(offsets)/sizeof(offsets[0]);o++) if(offsets[o]+64u<bytes)
        for(size_t s=0;s<sizeof(sets)/sizeof(sets[0]);s++) {
            bool use=indexed && (!(sets[s]&KUI_SCAN_WORD) || !(offsets[o]&3u));
            check(image,bytes,offsets[o],bytes-offsets[o]-6u,0,2u,sets[s],use);
        }
}
static void odd_offsets(uint8_t *image,size_t bytes) {
    for(size_t s=0;s<sizeof(sets)/sizeof(sets[0]);s++) {
        check(image,bytes,1,bytes-1u,0,2u,sets[s],false);
        check(image,bytes,3,bytes-5u,0,2u,sets[s],false);
    }
}
static size_t count(const uint8_t *p,size_t n,size_t init,unsigned step,unsigned set,const uint8_t *image,size_t bytes) {
    return scan(p,n,init,step,set,got,sizeof(got)/sizeof(got[0]),image,bytes);
}
static int run_mutation(int kind,size_t bytes) {
    uint8_t *image=malloc(bytes);assert(image);
    rng=777u;fill(image,bytes);
    kui_native_scan_test_mutation=kind;mismatches=0;
    kui_native_scan_index_attach(image,bytes);
    sweep(image,bytes,true);
    /* The first and the last legal position. */
    put16(image,0x2fe6u);check(image,bytes,0,bytes,0,2u,KUI_SCAN_2FE6,true);
    put16(image+bytes-2u,0x2fe6u);
    kui_native_scan_index_attach(image,bytes);
    check(image,bytes,0,bytes,0,2u,KUI_SCAN_2FE6,true);check(image,bytes,0,bytes,0,4u,KUI_SCAN_2FE6,true);
    check(image,bytes,0,bytes,2,4u,KUI_SCAN_2FE6,true);
    const unsigned found=mismatches;
    (void)kui_native_scan_index_detach();kui_native_scan_test_mutation=KUI_SCAN_MUTATE_NONE;free(image);
    return (int)found;
}
int main(void) {
    /* 1. An image over two 128 KiB pages, an odd length, a small one. */
    static const size_t lengths[]={140000u,140001u,1000u};
    for(size_t l=0;l<sizeof(lengths)/sizeof(lengths[0]);l++) {
        const size_t bytes=lengths[l];uint8_t *image=malloc(bytes);assert(image);
        rng=(uint32_t)(l+1u);fill(image,bytes);
        mismatches=0;sweep(image,bytes,false);assert(!mismatches);   /* not attached: steps */
        kui_native_scan_index_attach(image,bytes);
        sweep(image,bytes,true);odd_offsets(image,bytes);
        assert(!mismatches);
        assert(kui_native_scan_index_detach()>0u);
        mismatches=0;sweep(image,bytes,false);assert(!mismatches);   /* detached: steps */
        free(image);
    }
    /* 2. Authored fixtures (spec 9.4). */
    {
        enum {N=4096};static uint8_t image[N+8];memset(image,0,sizeof(image));
        /* The last legal anchor at N-2; the byte after the image is outside. */
        put16(image+N-2u,0x2fe6u);put16(image+N,0x2fe6u);
        /* WORD at a multiple of 4 and at 2 mod 4; area bits 0x20, 0x40, 0xC0,
         * none; an odd pointer; one below and one at the end of RAM. */
        put32(image+64,0x8c010000u);put32(image+70,0x8c010000u);
        put32(image+80,0x2c010000u);put32(image+84,0x4c010000u);put32(image+88,0xcc010000u);
        put32(image+92,0x0c010000u);put32(image+96,0x8c010001u);put32(image+100,0x0bffffffu);
        put32(image+104,0x0d000000u);put32(image+N-8u,0x8c000000u);
        kui_native_scan_index_attach(image,N);
        size_t k=count(image,N,0,2u,KUI_SCAN_2FE6,image,N);assert(k==1u && got[0]==N-2u);
        k=count(image,N-2u,0,2u,KUI_SCAN_2FE6,image,N);assert(k==0u);   /* one past: outside the loop */
        k=count(image,N,0,2u,KUI_SCAN_WORD,image,N);
        assert(k==7u && got[0]==64u && got[1]==80u && got[2]==84u && got[3]==88u && got[4]==92u && got[5]==96u &&
            got[6]==N-8u);
        k=count(image,N,0,4u,KUI_SCAN_WORD,image,N);assert(k==7u);
        /* A window past the end: no position. */
        k=count(image,N,N,2u,KUI_SCAN_2FE6|KUI_SCAN_WORD,image,N);assert(k==0u);
        /* A buffer past the image's end is refused: it steps. */
        k=count(image,N+4u,0,2u,KUI_SCAN_2FE6,image,N);assert(k==(N+4u)/2u-1u+1u);
        /* A sub-buffer at an odd offset steps; at an even one it maps. */
        k=count(image+1,N-1u,0,2u,KUI_SCAN_2FE6,image,N);assert(k==(N-1u-2u)/2u+1u);
        k=count(image+2,N-2u,0,2u,KUI_SCAN_2FE6,image,N);assert(k==1u && got[0]==N-4u);
        k=count(image+2,N-2u,0,2u,KUI_SCAN_WORD,image,N);assert(k==(N-2u-2u)/2u+1u);   /* WORD at 2 mod 4: steps */
        /* An empty set and more than four classes step. */
        k=count(image,N,0,2u,0u,image,N);assert(k==N/2u);
        k=count(image,N,0,2u,KUI_SCAN_2FE6|KUI_SCAN_4F22|KUI_SCAN_420B|KUI_SCAN_430B|KUI_SCAN_432B,image,N);
        assert(k==N/2u);
        assert(kui_native_scan_index_detach()>0u);
    }
    {
        /* Images of 0, 2 and 6 bytes. 0 attaches nothing; 2 holding a class
         * halfword passes the cap (2 entries > 2/4) and steps; 6 with one
         * entry is built. */
        static uint8_t tiny[8];memset(tiny,0,sizeof(tiny));put16(tiny,0x2fe6u);
        kui_native_scan_index_attach(tiny,0);assert(count(tiny,0,0,2u,KUI_SCAN_2FE6,tiny,0)==0u);
        assert(!kui_native_scan_index_detach());
        kui_native_scan_index_attach(tiny,2);assert(count(tiny,2,0,2u,KUI_SCAN_2FE6,tiny,2)==1u && got[0]==0u);
        assert(!kui_native_scan_index_detach());
        memset(tiny,0,sizeof(tiny));put16(tiny+4,0x4f22u);
        kui_native_scan_index_attach(tiny,6);
        assert(count(tiny,6,0,2u,KUI_SCAN_4F22,tiny,6)==1u && got[0]==4u);
        assert(count(tiny,6,0,2u,KUI_SCAN_4F22|KUI_SCAN_WORD,tiny,6)==1u && got[0]==4u);
        assert(count(tiny,6,0,2u,KUI_SCAN_2FE6,tiny,6)==0u);
        assert(kui_native_scan_index_detach()==1u);
    }
    {
        /* The entry cap: more than n/4 entries builds no index; it steps. */
        enum {N=8192};static uint8_t image[N];
        for(size_t y=0;y<N;y+=2u) put16(image+y,0xd312u);
        kui_native_scan_index_attach(image,N);
        assert(count(image,N,0,2u,KUI_SCAN_D3XX,image,N)==N/2u);
        assert(!kui_native_scan_index_detach());
        /* Exactly n/4 entries is built. */
        memset(image,0,N);for(size_t y=0;y<N;y+=8u) put16(image+y,0xd312u);
        kui_native_scan_index_attach(image,N);
        assert(count(image,N,0,2u,KUI_SCAN_D3XX,image,N)==N/8u);
        assert(kui_native_scan_index_detach()==N/4u);
        /* Allocation failure: no index; it steps, the answers alike. */
        kui_native_scan_test_no_memory=true;
        kui_native_scan_index_attach(image,N);
        assert(count(image,N,0,2u,KUI_SCAN_D3XX,image,N)==N/2u);
        assert(!kui_native_scan_index_detach());
        kui_native_scan_test_no_memory=false;
    }
    {
        /* continue and break keep the loop's own order and exit. */
        enum {N=1024};static uint8_t image[N];memset(image,0,N);
        for(size_t y=8;y<N;y+=64u) put16(image+y,0x4f22u);
        kui_native_scan_index_attach(image,N);
        size_t seen=0,last=0;
        KUI_SCAN_FOR(size_t,at,0,at+2u<=N,2u,KUI_SCAN_4F22,image,N,get16(image+at)==0x4f22u) {
            if(get16(image+at)!=0x4f22u) continue;
            if(++seen==3u) {last=at;break;}
        }
        assert(seen==3u && last==8u+128u);
        (void)kui_native_scan_index_detach();
    }
#if KUI_NATIVE_SCAN_INDEX_SHADOW
    assert(!kui_native_scan_shadow_failures());
#endif
    /* 3. Each mutation must be caught. */
    static const struct {int kind;const char *name;} mutations[]={
        {KUI_SCAN_MUTATE_DROP,"dropped posting"},{KUI_SCAN_MUTATE_EXTRA,"extra posting"},
        {KUI_SCAN_MUTATE_ODD,"odd posting"},{KUI_SCAN_MUTATE_CLASS,"wrong class mask"},
        {KUI_SCAN_MUTATE_FIRST,"off by one at the start"},{KUI_SCAN_MUTATE_LAST,"off by one at the end"},
        {KUI_SCAN_MUTATE_REVERSE,"reversed order"},{KUI_SCAN_MUTATE_PARITY,"wrong step parity"},
        {KUI_SCAN_MUTATE_OFFSET,"wrong offset"},{KUI_SCAN_MUTATE_STALE,"stale index after a write"}};
    for(size_t i=0;i<sizeof(mutations)/sizeof(mutations[0]);i++) {
#if KUI_NATIVE_SCAN_INDEX_SHADOW
        const unsigned long before=kui_native_scan_shadow_failures();
#endif
        int caught=run_mutation(mutations[i].kind,140000u);
#if KUI_NATIVE_SCAN_INDEX_SHADOW
        const unsigned long shadow=kui_native_scan_shadow_failures()-before;
        printf("mutation %-28s comparison %d shadow %lu\n",mutations[i].name,caught,shadow);
        assert(shadow>0u);
#else
        printf("mutation %-28s comparison %d\n",mutations[i].name,caught);
#endif
        assert(caught>0);
    }
    puts(KUI_NATIVE_SCAN_INDEX_SHADOW?"native scan index (shadow): OK":"native scan index: OK");
    return 0;
}
