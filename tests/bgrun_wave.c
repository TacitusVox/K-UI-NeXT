/* SPDX-License-Identifier: GPL-3.0-only */
/* The New reader with runs and DMA reads into AICA wave memory
 * (docs/pack-sound-new-spec.md). tests/bgrun_demand.c's whole test runs
 * first, unchanged, with the switch on; then the cases of the pack reader's
 * own test (tests/test_retail_async_foreground.c, wave_*) on this reader,
 * with its SCI route published: a read into wave memory never arms a run and
 * never asks for the SCI interrupt, and reads into main RAM before and after
 * it do both as before. Built by tests/run_bgrun_demand.py --wave. Host model
 * only: not a console result. */
#define KUI_STANDALONE_SUITE_MAIN standalone_suite_main
#define kui_retail_async_test_read32 standalone_test_read32
#include "bgrun_demand.c"
#undef kui_retail_async_test_read32

#if !KUI_NATIVE_GD_WAVE_DMA || KUI_NATIVE_STANDALONE_FOREGROUND || !KUI_BG_RUN
#error "The wave harness needs the switch on the stand-alone reader with runs"
#endif

/* Authored AICA wave memory, G2 FIFO status and G2 DMA channel registers.
 * Wave memory may only be written, 32 bits at a time, at most eight stores
 * after each FIFO-empty read, and only inside a GD call. */
#define WAVE_SIZE 0x200000u
#define WAVE_TOTAL (20u*2352u)
static uint8_t wave_memory[WAVE_SIZE],wave_expected[WAVE_TOTAL],wave_ram_before[END-OUTPUT];
static uint32_t wave_dma_regs[4][2];
static uint32_t wave_stores,wave_burst,wave_fifo_reads,wave_stick_after;
static bool wave_stuck,wave_frozen;
static unsigned wave_reads_done,wave_refusals,wave_errors,wave_mixed;
uint32_t kui_retail_async_test_read32(uint32_t address);
uint32_t kui_retail_async_test_read32(uint32_t address) {
    if(address==UINT32_C(0xa05f688c)) {
        ++wave_fifo_reads;
        if(wave_stuck)return 0x20u;
        /* Every third read reports one FIFO busy; the reader must wait. */
        if(wave_fifo_reads%3u==1u)return 0x01u;
        wave_burst=0u;return 0u;
    }
    for(unsigned c=0u;c<4u;c++)for(unsigned k=0u;k<2u;k++)
        if(address==UINT32_C(0xa05f7814)+0x20u*c+4u*k)return wave_dma_regs[c][k];
    return standalone_test_read32(address);
}
void kui_retail_async_test_write32(uint32_t address,uint32_t value);
void kui_retail_async_test_write32(uint32_t address,uint32_t value) {
    CHECK((address&UINT32_C(0xffe00003))==UINT32_C(0xa0800000));
    /* A stuck FIFO still admits the rest of the current burst of eight. */
    CHECK(!wave_frozen && ++wave_burst<=8u && !R.engine.in_irq && kui_retail_hook_active==1u);
    for(unsigned i=0u;i<4u;i++)wave_memory[(address&0x1fffffu)+i]=(uint8_t)(value>>(8u*i));
    if(++wave_stores==wave_stick_after)wave_stuck=true;
}

static void wave_clear(void) {
    memset(wave_memory,0xa5,sizeof(wave_memory));memset(wave_dma_regs,0,sizeof(wave_dma_regs));
    wave_stores=wave_burst=wave_fifo_reads=wave_stick_after=0u;wave_stuck=wave_frozen=false;
    memcpy(wave_ram_before,ram+(OUTPUT-BEGIN),sizeof(wave_ram_before));
}
/* One track 45000..45300 whose container starts `phase` bytes into its card
 * extent, so card blocks split the output at odd byte positions. */
static void setup_wave(unsigned phase,bool cooked,bool ready) {
    setup_standalone(cooked,ready,false);
    memset(manifest.slots,0,sizeof(manifest.slots));
    manifest.track_count=1u;manifest.extent_count=1u;manifest.storage_transport=KUI_STORAGE_SCI;
    manifest.slots[0].track=(struct kui_retail_track){.start_lba=45000u,.end_lba=45300u,
        .first_extent=(uint16_t)(1u|((phase&255u)<<8)),.extent_count=1u,
        .control=(uint8_t)(4u|(cooked?KUI_RETAIL_TRACK_COOKED:0u)|
            (phase&256u?KUI_RETAIL_TRACK_OFFSET_HIGH:0u))};
    const uint32_t stride=cooked?2048u:2352u,bytes=300u*stride;
    manifest.slots[1].extent=(struct kui_retail_extent){0u,100u,(phase+bytes+511u)/512u};
    memset(image_card,0xf3,sizeof(image_card));
    for(uint32_t i=0u;i<bytes;i++)image_card[100u*512u+phase+i]=source(2u,i);
    CHECK(kui_retail_manifest_validate(&manifest)==KUI_GAME_OK);
    CHECK(kui_retail_image_init(&reference,&manifest,read_block,NULL)==KUI_GAME_OK);
    const struct kui_gd_ops ops={NULL,map,check,NULL};
    kui_retail_gd_init_validated(&R.shared.service,manifest.slots,1u,&ops,BEGIN,END);
    mode(2048u);hw.iprb=0x5a9fu;
    wave_clear();
}
static void wave_reference(uint32_t lba,unsigned count) {
    CHECK(kui_retail_image_read(&reference,lba,count,R.shared.service.sector_bytes==2352u?
        KUI_GAME_SECTOR_RAW:KUI_GAME_SECTOR_MODE1,wave_expected,sizeof(wave_expected))==KUI_GAME_OK);
}
/* Nothing outside [offset, offset+bytes) of wave memory, and nothing in the
 * game's RAM where a main-RAM rebase would have put the bytes. */
static void wave_canaries(uint32_t offset,uint32_t bytes) {
    for(uint32_t i=0u;i<WAVE_SIZE;i++)
        if(i<offset || i>=offset+bytes)CHECK(wave_memory[i]==0xa5u);
    CHECK(!memcmp(wave_ram_before,ram+(OUTPUT-BEGIN),sizeof(wave_ram_before)));
}
static void wave_quiet(void) {
    CHECK(!R.engine.active && !R.engine.hooked && !R.engine.release.armed);
    CHECK(!kui_sci_run_held() && !kui_sci_stream_busy());
    CHECK(hw.iprb==0x5a9fu && !hw.vbr_sets && hw.vbr==TEST_VBR);
}
static int32_t wave_request(uint32_t command,uint32_t lba,uint32_t count,uint32_t destination) {
    put(PARAM,lba+150u);put(PARAM+4u,count);put(PARAM+8u,destination);put(PARAM+12u,0u);
    return gd(KUI_GD_REQUEST,command,PARAM);
}
/* GD calls alone. While the read is under way the SCI's level is 0, so the
 * model delivers no interrupt: none of its blocks came by one. */
static int32_t wave_finish(int32_t token) {
    for(unsigned round=0u;round<3000u;round++) {
        if(R.engine.active) {
            /* Level 0 while a block is arriving; between blocks the game's. */
            CHECK((hw.iprb&0xf0u)==(kui_sci_stream_busy()?0u:R.engine.hooked?0u:0x90u));
            CHECK(!R.engine.release.armed && !kui_sci_run_held());
            CHECK(!kui_retail_run_counts()[0]);
        }
        elapse();
        if(round&1u)CHECK(gd(KUI_GD_EXEC,0u,0u)==0);
        int32_t status=gd(KUI_GD_CHECK,(uint32_t)token,STATUS);
        if(status!=KUI_GD_PROCESSING) {CHECK(!R.engine.stats.irq_blocks);return status;}
    }
    CHECK(!"wave read never finished");return -1;
}
static void wave_fresh(void) {
    /* Counts of this read alone: no run and no interrupt served it. */
    bgrun_sum();kui_retail_run_test_reset();R.engine.stats.irq_blocks=0u;
}
static void wave_read(uint32_t lba,uint32_t count,uint32_t destination) {
    const uint32_t bytes=count*R.shared.service.sector_bytes,offset=destination&0x1fffffu;
    wave_reference(lba,count);wave_fresh();
    int32_t token=wave_request(KUI_GD_DMAREAD,lba,count,destination);
    CHECK(token>0 && R.shared.service.destination==destination);
    CHECK(wave_finish(token)==KUI_GD_COMPLETED);
    CHECK(get(STATUS+8u)==bytes && !get(STATUS+4u));
    CHECK(!memcmp(wave_memory+offset,wave_expected,bytes) && wave_stores==bytes/4u);
    CHECK(kui_retail_run_counts()[3]==1u); /* one request with no run */
    wave_canaries(offset,bytes);wave_quiet();++wave_reads_done;
}
static void wave_aliases(void) {
    static const uint32_t at[]={0x00900000u,0x80900000u,0xa0900000u,0x00800000u,
        0x00a00000u-10u*2048u};
    for(unsigned ready=0u;ready<2u;ready++)for(unsigned i=0u;i<sizeof(at)/sizeof(*at);i++) {
        setup_wave(0u,true,ready!=0u);wave_read(45020u,10u,at[i]);
    }
}
static void wave_unaligned(void) {
    static const unsigned phases[]={1u,2u,3u,255u,257u,511u};
    for(unsigned cooked=0u;cooked<2u;cooked++)for(unsigned i=0u;i<sizeof(phases)/sizeof(*phases);i++) {
        setup_wave(phases[i],cooked!=0u,true);
        wave_read(45020u,10u,(0x00900000u+32u*i)|(i%3u==1u?0x80000000u:i%3u==2u?0xa0000000u:0u));
    }
    setup_wave(3u,false,true);mode(2352u);wave_read(45020u,2u,0x00910000u);
    setup_wave(1u,false,true);mode(2352u);wave_read(45040u,16u,0x00920000u);
}
static void wave_refused(void) {
    static const uint32_t bad[]={0x00a00000u-9u*2048u,0x007fffe0u,0x00a00000u,0x00900010u,
        0x20900000u,0x60900000u,0xc0900000u,0x01900000u,0x00700000u,0x00b00000u};
    setup_wave(0u,true,true);
    unsigned writes=hw.writes;
    for(unsigned i=0u;i<sizeof(bad)/sizeof(*bad);i++) {
        CHECK(wave_request(KUI_GD_DMAREAD,45020u,10u,bad[i])==0);
        CHECK(!R.shared.service.command);++wave_refusals;
    }
    CHECK(wave_request(KUI_GD_PIOREAD,45020u,10u,0x00900000u)==0);++wave_refusals;
    CHECK(wave_request(KUI_GD_PIOREAD,45020u,10u,0xa0900000u)==0);++wave_refusals;
    mode(2352u);
    CHECK(wave_request(KUI_GD_DMAREAD,45020u,1u,0x00900000u)==0);++wave_refusals;
    mode(2048u);
    CHECK(hw.writes==writes && !wave_stores && !wave_fifo_reads);
    wave_canaries(0u,0u);wave_quiet();
    wave_read(45020u,10u,0x00900000u);
}
static void wave_bad_blocks(void) {
    for(unsigned fatal=0u;fatal<2u;fatal++) {
        setup_wave(1u,true,true);wave_reference(45000u,10u);wave_fresh();
        card.corrupt_lba=105u;card.corrupt_count=fatal?1000u:2u;
        int32_t token=wave_request(KUI_GD_DMAREAD,45000u,10u,0x00900000u);CHECK(token>0);
        CHECK(wave_finish(token)==(fatal?KUI_GD_FAILED:KUI_GD_COMPLETED));
        const uint32_t done=wave_stores*4u;
        CHECK(!memcmp(wave_memory+0x100000u,wave_expected,done));
        if(fatal)CHECK(get(STATUS+4u)==KUI_GD_ERROR_IO && done<20480u);
        else CHECK(!get(STATUS+4u) && done==20480u && get(STATUS+8u)==20480u);
        wave_canaries(0x100000u,done);card.corrupt_count=0u;++wave_errors;
        memset(wave_memory,0xa5,sizeof(wave_memory));wave_stores=0u;
        wave_read(45020u,10u,0x00900000u); /* the next read is exact */
    }
}
static void wave_bus(void) {
    for(unsigned c=0u;c<4u;c++)for(unsigned k=0u;k<2u;k++) {
        setup_wave(0u,true,true);wave_dma_regs[c][k]=1u;wave_fresh();
        int32_t token=wave_request(KUI_GD_DMAREAD,45020u,10u,0x00900000u);CHECK(token>0);
        CHECK(wave_finish(token)==KUI_GD_FAILED && get(STATUS+4u)==KUI_GD_ERROR_IO);
        CHECK(!wave_stores && R.shared.service.diag.last_destination==0xa0900001u);
        wave_canaries(0u,0u);++wave_errors;
        /* Other bits of the same registers do not refuse. */
        wave_dma_regs[c][k]=0xfffffffeu;wave_read(45020u,10u,0x00900000u);
    }
    /* The FIFO never empties: no store, one bounded wait. */
    setup_wave(0u,true,true);wave_stuck=true;wave_fresh();
    int32_t token=wave_request(KUI_GD_DMAREAD,45020u,10u,0x00900040u);CHECK(token>0);
    CHECK(wave_finish(token)==KUI_GD_FAILED && get(STATUS+4u)==KUI_GD_ERROR_IO);
    CHECK(!wave_stores && wave_fifo_reads==10000u &&
        R.shared.service.diag.last_destination==0xa0900042u);
    wave_canaries(0u,0u);++wave_errors;
    /* It sticks after 96 stores: stores stop within that burst. */
    setup_wave(1u,true,true);wave_reference(45020u,10u);wave_stick_after=96u;wave_fresh();
    token=wave_request(KUI_GD_DMAREAD,45020u,10u,0x00900000u);CHECK(token>0);
    CHECK(wave_finish(token)==KUI_GD_FAILED && get(STATUS+4u)==KUI_GD_ERROR_IO);
    CHECK(wave_stores>=96u && wave_stores<104u &&
        R.shared.service.diag.last_destination==(0xa0900000u+wave_stores*4u)+2u);
    CHECK(!memcmp(wave_memory+0x100000u,wave_expected,wave_stores*4u));
    wave_canaries(0x100000u,wave_stores*4u);++wave_errors;
    wave_stuck=false;wave_stick_after=0u;wave_stores=0u;memset(wave_memory,0xa5,sizeof(wave_memory));
    wave_read(45020u,10u,0x00900000u);
}
static void wave_cancelled(void) {
    setup_wave(0u,true,true);wave_fresh();
    int32_t token=wave_request(KUI_GD_DMAREAD,45001u,64u,0x00900000u);CHECK(token>0);
    CHECK(R.shared.service.pending && R.engine.cursor.done<64u);
    CHECK(!gd(KUI_GD_ABORT,(uint32_t)token,0u));
    /* A block on its way may end later, with no interrupt (level 0) and no
     * store: the game's next GD call takes it off the card. */
    wave_frozen=true;hw.frozen=true;
    CHECK(!R.engine.active && !R.engine.release.armed && (hw.iprb&0xf0u)!=0x10u);
    for(unsigned i=0u;i<8u;i++) {elapse();(void)gd(KUI_GD_EXEC,0u,0u);}
    wave_quiet();
    CHECK(gd(KUI_GD_CHECK,(uint32_t)token,STATUS)==KUI_GD_FAILED);
    CHECK(get(STATUS+4u)==KUI_GD_ERROR_CANCELLED);
    wave_frozen=false;hw.frozen=false;
    memset(wave_memory,0xa5,sizeof(wave_memory));wave_stores=0u;
    wave_read(45020u,10u,0x00900000u);
}
/* A main-RAM read arms runs and asks for the interrupt, before and after a
 * wave read, and also after one that was cut short while its run was held. */
static void wave_between(void) {
    for(unsigned cut=0u;cut<2u;cut++) {
        setup_wave(1u,true,true);
        for(unsigned round=0u;round<3u;round++) {
            bgrun_sum();kui_retail_run_test_reset();
            memset(ram+(OUTPUT-BEGIN),0xa5,64u*2352u+16u);
            int32_t token=request(45100u,64u,OUTPUT);
            CHECK((hw.iprb&0xf0u)==0x10u && R.engine.release.armed==0x10u);
            CHECK(kui_sci_run_held() && kui_retail_run_counts()[0]==1u);
            if(cut)CHECK(!gd(KUI_GD_ABORT,(uint32_t)token,0u) &&
                gd(KUI_GD_CHECK,(uint32_t)token,STATUS)==KUI_GD_FAILED);
            else complete_standalone(token,45100u,64u,true);
            wave_quiet();wave_clear();
            wave_read(45020u+round,10u,0x00900000u);++wave_mixed;
        }
    }
}

int standalone_suite_main(void);
int main(void) {
    CHECK(standalone_suite_main()==0);
#ifndef KUI_STANDALONE_DEMAND_ASAN
    /* The suite unmapped its P1 window; the source context needs it again. */
    void *mapped=mmap((void *)(uintptr_t)UINT32_C(0x8c000000),UINT32_C(0x200000),
        PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    CHECK(mapped==(void *)(uintptr_t)UINT32_C(0x8c000000));
#endif
    wave_aliases();wave_unaligned();wave_refused();wave_bad_blocks();wave_bus();
    wave_cancelled();wave_between();
#ifndef KUI_STANDALONE_DEMAND_ASAN
    CHECK(!munmap(mapped,UINT32_C(0x200000)));
#endif
    printf("BGRUN_WAVE reads %u, refused %u, failed %u, between RAM reads %u, checks %u\n",
        wave_reads_done,wave_refusals,wave_errors,wave_mixed,checks);
    return 0;
}
