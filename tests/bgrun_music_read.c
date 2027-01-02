/* SPDX-License-Identifier: GPL-3.0-only */
/* A game reads its music track as raw sectors (NBA Hoopz,
 * docs/stragglers-for-3.0-build.md). tests/bgrun_demand.c's whole test runs
 * first, unchanged; then the game's own words go to the real disc service and
 * the real run reader, on the same card/SCI/DMA model, with a long music track
 * at the disc's own place: DATATYPE as the game sets it, and DMAREAD of 150
 * sectors. With the sector type 0x200 (CD-DA) the service turns the mode down,
 * and then the read: the console's stop. With type 0 both are taken, and the
 * bytes are the track's.
 * Built by tests/run_bgrun_demand.py --music. With an argument the program
 * answers such calls from its input instead, for hoopz_start.py. Host model
 * only: not a console result. */
#define KUI_STANDALONE_SUITE_MAIN standalone_suite_main
#include "bgrun_demand.c"

#define MUSIC_LBA 119292u
#define MUSIC_COUNT 150u
#define MUSIC_BYTES (MUSIC_COUNT*2352u)
static unsigned music_cases;

static void music_setup(bool cooked,bool scattered,uint32_t lba,uint32_t silence) {
    music_lba=lba;music_sectors=160u;music_silence=silence;
    setup_standalone(cooked,true,scattered);
    memset(ram+(OUTPUT-BEGIN),0xa5,MUSIC_BYTES+32u);
}
static int32_t sector_mode(uint32_t rw,uint32_t part,uint32_t type,uint32_t bytes) {
    put(PARAM,rw);put(PARAM+4u,part);put(PARAM+8u,type);put(PARAM+12u,bytes);
    return gd(KUI_GD_DATATYPE,PARAM,0u);
}
static int32_t dma_read(uint32_t fad,uint32_t count) {
    put(PARAM,fad);put(PARAM+4u,count);put(PARAM+8u,OUTPUT&UINT32_C(0x1fffffff));put(PARAM+12u,0u);
    return gd(KUI_GD_REQUEST,KUI_GD_DMAREAD,PARAM);
}
/* Drive a read with the reader's interrupts, or by the game's calls alone. */
static int32_t drive(int32_t token,bool irqs) {
    for(unsigned round=0u;round<20000u;++round) {
        elapse();
        if(irqs && (kui_sci_stream_busy() || kui_sci_run_held()))(void)sci_irq(round&1u?0x500u:0x4e0u);
        if(round%3u==2u)CHECK(gd(KUI_GD_EXEC,0u,0u)==0);
        int32_t status=gd(KUI_GD_CHECK,(uint32_t)token,STATUS);
        if(status!=KUI_GD_PROCESSING)return status;
    }
    return -2;
}
static void music_compare(uint32_t first,uint32_t count) {
    for(uint32_t i=0u;i<count*2352u;++i)
        CHECK(ram[OUTPUT-BEGIN+i]==source(3u,first*2352u+i));
    for(uint32_t i=0u;i<16u;++i)CHECK(ram[OUTPUT-BEGIN+count*2352u+i]==0xa5u);
}
static void music_read(void) {
    for(unsigned way=0u;way<8u;++way) {
        const bool cooked=way&1u,scattered=way&2u,irqs=way&4u;
        music_setup(cooked,scattered,MUSIC_LBA,1000u);
        /* The game keeps the mode it had, and asks for CD-DA sectors. */
        CHECK(sector_mode(1u,0u,0u,0u)==0);
        const uint32_t part=get(PARAM+4u),type=get(PARAM+8u),bytes=get(PARAM+12u);
        CHECK(part==0x2000u && bytes==2048u);
        CHECK(sector_mode(0u,0x1000u,0x200u,2352u)==-1);
        /* The mode is still 2048: a music track has no such sectors. */
        CHECK(dma_read(MUSIC_LBA+150u,MUSIC_COUNT)==0);
        /* In the gap before the track nothing is read in either mode. */
        CHECK(dma_read(MUSIC_LBA+75u,MUSIC_COUNT)==0);
        CHECK(sector_mode(0u,0x1000u,0u,2352u)==0);
        CHECK(dma_read(MUSIC_LBA+75u,MUSIC_COUNT)==0);
        int32_t token=dma_read(MUSIC_LBA+150u,MUSIC_COUNT);
        CHECK(token>0 && drive(token,irqs)==KUI_GD_COMPLETED);
        CHECK(get(STATUS+8u)==MUSIC_BYTES && !get(STATUS+4u));
        music_compare(0u,MUSIC_COUNT);
        /* Later in the track, then the game's mode back and its own data. */
        memset(ram+(OUTPUT-BEGIN),0xa5,MUSIC_BYTES+32u);
        token=dma_read(MUSIC_LBA+160u,150u);
        CHECK(token>0 && drive(token,irqs)==KUI_GD_COMPLETED);
        music_compare(10u,150u);
        CHECK(sector_mode(0u,part,type,bytes)==0);
        memset(ram+(OUTPUT-BEGIN),0xa5,64u*2352u+16u);
        token=request(45001u,16u,OUTPUT);
        CHECK(drive(token,irqs)==KUI_GD_COMPLETED);compare(45001u,16u,OUTPUT);
        ++music_cases;
    }
}
/* S LBA SILENCE: a new disc. M rw part type bytes: DATATYPE, its answer and
 * words. R FAD COUNT: DMAREAD, its token and last status; the bytes follow. */
static int serve(void) {
    char what;
    while(scanf(" %c",&what)==1) {
        unsigned a=0u,b=0u,c=0u,d=0u;
        if(what=='S') {CHECK(scanf("%u %u",&a,&b)==2);music_setup(false,true,a,b);printf("0\n");}
        else if(what=='M') {
            CHECK(scanf("%u %u %u %u",&a,&b,&c,&d)==4);
            const int32_t result=sector_mode(a,b,c,d);
            printf("%d %u %u %u %u\n",(int)result,get(PARAM),get(PARAM+4u),get(PARAM+8u),get(PARAM+12u));
        } else if(what=='R') {
            CHECK(scanf("%u %u",&a,&b)==2 && b<=MUSIC_COUNT);
            const int32_t token=dma_read(a,b);
            const int32_t status=token>0?drive(token,true):0;
            printf("%d %d\n",(int)token,(int)status);
            if(token>0 && status==KUI_GD_COMPLETED)CHECK(fwrite(ram+(OUTPUT-BEGIN),2352u,b,stdout)==b);
        } else return 1;
        fflush(stdout);
    }
    return 0;
}

int standalone_suite_main(void);
int main(int argc,char **argv) {
    (void)argv;
    int result=0;
    if(argc<2)CHECK(standalone_suite_main()==0);
#ifndef KUI_STANDALONE_DEMAND_ASAN
    void *mapped=mmap((void *)(uintptr_t)UINT32_C(0x8c000000),UINT32_C(0x200000),
        PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    CHECK(mapped==(void *)(uintptr_t)UINT32_C(0x8c000000));
#endif
    if(argc<2)music_read();
    else result=serve();
    if(argc>1){fflush(stdout);_Exit(result);}
#ifndef KUI_STANDALONE_DEMAND_ASAN
    CHECK(!munmap(mapped,UINT32_C(0x200000)));
#endif
    printf("BGRUN_MUSIC_READ cases %u, run blocks %u\n",music_cases,(unsigned)kui_retail_run_counts()[2]);
    music_sectors=0u;
    return 0;
}
