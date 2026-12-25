/* SPDX-License-Identifier: GPL-3.0-only */
/* Deep Fighter's reader with runs (docs/cdda-deep-fighter-run-reader.md): the
 * STEP word the stand-alone reader keeps when a read of the image ends with
 * KUI_GD_ERROR_IO, on SCI3 with runs. tests/bgrun_demand.c's whole test runs
 * first, unchanged, with the switch on; then each of the four steps ends a
 * read on the same card/SCI/DMA model and STEP is compared exactly. Not every
 * result is driven: a refused command (R 3), a busy channel (2), a last
 * overrun (6), no extent for a later block (49), a port that will not open
 * after a fault (1010), a refused pin (0037), and a fault latched where a DMA
 * or a run ends (the test's own fault is a programmed byte's). The old
 * driver's twin is tests/test_native_stop_step.c. Built by
 * tests/run_bgrun_demand.py --stop-step. Host model only: not a console
 * result. KUI_RETAIL_ASYNC_TEST leaves the SCI status byte out of STEP. */
#define KUI_STANDALONE_SUITE_MAIN standalone_suite_main
#include "bgrun_demand.c"
#include "kui/native_stop_step.h"

#if !KUI_NATIVE_STOP_STEP || !KUI_NATIVE_STANDALONE_READER || !KUI_NATIVE_STANDALONE_STRUCTURAL || !KUI_BG_RUN
#error "The stop step harness needs the switch and the stand-alone reader with runs"
#endif

#define STEP (R.shared.service.diag.rejected)
#define ARMS (kui_retail_run_counts()[0])
#define RUN_BLOCKS (kui_retail_run_counts()[2])
static unsigned step_cases;

/* Drive a read by GD calls alone (no SCI interrupt): every step runs with
 * in_irq 0. Returns the CHECK status that ended it. */
static int32_t by_calls(int32_t token) {
    for(unsigned round=0u;round<4000u;++round) {
        elapse();
        if(round%3u==2u) CHECK(gd(KUI_GD_EXEC,0u,0u)==0);
        int32_t status=gd(KUI_GD_CHECK,(uint32_t)token,STATUS);
        if(status!=KUI_GD_PROCESSING) return status;
    }
    CHECK(!"read never finished");
    return -1;
}
/* Drive a read only by the stand-alone reader's SCI interrupt entry until it
 * fails or nothing is left that could call it: a single block in flight, or
 * a run. */
static void by_interrupts(void) {
    for(unsigned round=0u;round<4000u && !R.engine.failed;++round) {
        if(!kui_sci_stream_busy() && !kui_sci_run_held()) break;
        elapse();
        CHECK(sci_irq(round&1u?0x500u:0x4e0u)==0u);
    }
}
/* The read has failed with exactly this STEP; the game's next CHECK reports
 * the image error and leaves STEP. */
static void failed_with(int32_t token,uint32_t step) {
    CHECK(R.engine.failed==KUI_GD_ERROR_IO);
    CHECK(STEP==step);
    CHECK(gd(KUI_GD_CHECK,(uint32_t)token,STATUS)==KUI_GD_FAILED);
    CHECK(get(STATUS+4u)==KUI_GD_ERROR_IO);
    CHECK(STEP==step);
    ++step_cases;
}
/* Drive the read to its failure, by the interrupt entry alone (I = 1) or by
 * GD calls alone (I = 0), and compare STEP. */
static void ends_with(int32_t token,bool irqs,uint32_t step) {
    if(irqs) {by_interrupts();failed_with(token,step|0x100u);return;}
    CHECK(by_calls(token)==KUI_GD_FAILED);
    CHECK(get(STATUS+4u)==KUI_GD_ERROR_IO && STEP==step);
    ++step_cases;
}
static struct kui_retail_extent *first_extent(void) {
    return &manifest.slots[kui_retail_track_first_extent(&manifest.slots[2].track)].extent;
}
/* The card block of byte `at` of sector `sector` of track 2 (Mode 1, 2352
 * bytes a sector; the disc's sector 45000 is its sector 0). */
static uint32_t track2_block(uint32_t sector,uint32_t at) {
    const struct kui_retail_track *t=&manifest.slots[2].track;
    uint32_t block=(sector*2352u+at)/512u;
    for(uint32_t i=0u;i<t->extent_count;++i) {
        const struct kui_retail_extent *x=&manifest.slots[kui_retail_track_first_extent(t)+i].extent;
        if(block>=x->file_block && block-x->file_block<x->blocks) return x->card_lba+block-x->file_block;
    }
    CHECK(!"no extent");
    return 0u;
}
static uint8_t *track2_byte(uint32_t sector,uint32_t at) {
    return image_card+track2_block(sector,at)*512u+(sector*2352u+at)%512u;
}

static void step_bus_open(void) {
    /* S1: the bus cannot be claimed at the read's start (a REQUEST call). */
    setup_standalone(false,true,false);
    hw.busy_bus=true;
    int32_t token=request(45000u,5u,OUTPUT);
    CHECK(!R.engine.opened && !ARMS);
    failed_with(token,0x10u);
    hw.busy_bus=false;
}
static void step_locate(void) {
    /* S2: the bus opens, but no extent covers the read's first block. */
    setup_standalone(false,true,false);
    struct kui_retail_extent *first=first_extent();
    first->file_block+=1u;first->blocks-=1u;first->card_lba+=1u;
    int32_t token=request(45000u,5u,OUTPUT);
    CHECK(R.engine.opened && !ARMS);
    failed_with(token,0x29u);
}
static void step_ninth(uint32_t step) {
    /* S3: a block the card never sends right. The runs that meet it end there
     * and are not counted; the ninth single-block failure ends the read. From
     * the third try the block comes by programmed bytes, one a visit, with no
     * interrupt behind it: here the ninth failure falls in a GD call. (A
     * missing token brings no block at all, so on the console its nine tries
     * can also fall in one interrupt: STEP then ends in 134.) */
    setup_standalone(false,true,false);
    uint32_t block=first_extent()->card_lba+3u;
    if(step==0x35u) {card.corrupt_lba=block;card.corrupt_count=1000u;}
    else {card.bad_token_lba=block;card.bad_token_count=1000u;}
    int32_t token=request(45000u,20u,OUTPUT);
    ends_with(token,false,step);
    CHECK(ARMS==2u && RUN_BLOCKS==3u && R.engine.retries==9u);
    card.corrupt_count=0u;card.bad_token_count=0u;
}
static void step_reset(bool irqs) {
    /* S3: RESET. The bus answers with an error while a run holds the card;
     * SCI3 latches the fault itself at the next programmed byte: F = 1. */
    setup_standalone(false,true,false);
    int32_t token=request(45000u,20u,OUTPUT);
    CHECK(ARMS==1u && kui_sci_run_held() && !R.shared.port.fault);
    m.healthy=false;
    ends_with(token,irqs,0x1037u);
    CHECK(R.shared.port.fault);
    m.healthy=true;R.shared.port.fault=false;m.ssr=0x84u;
}
static void step_feed(bool irqs) {
    /* S4: feed() refuses a block a run brought: a wrong sector header. */
    setup_standalone(false,true,false);
    *track2_byte(10u,5u)=0u; /* a sync byte of sector 45010 */
    int32_t token=request(45000u,20u,OUTPUT);
    ends_with(token,irqs,0x4Cu);
    CHECK(ARMS && RUN_BLOCKS);
    *track2_byte(10u,5u)=255u;
}
static void step_kept_then_cleared(void) {
    /* The failed read writes STEP once: later interrupts and calls leave it. */
    setup_standalone(false,true,false);
    *track2_byte(10u,5u)=0u;
    int32_t token=request(45000u,20u,OUTPUT);
    by_interrupts();
    CHECK(R.engine.failed==KUI_GD_ERROR_IO && STEP==0x14Cu);
    STEP=UINT32_C(0xA5A5A5A5);
    elapse();(void)sci_irq(0x4e0u);
    CHECK(gd(KUI_GD_EXEC,0u,0u)==0);
    /* A REQUEST while the failed read still owns the slot is refused and
     * leaves STEP (a switch-off build would count it in diag.rejected). */
    put(PARAM,45030u+150u);put(PARAM+4u,2u);put(PARAM+8u,OUTPUT);put(PARAM+12u,0u);
    CHECK(gd(KUI_GD_REQUEST,KUI_GD_DMAREAD,PARAM)==0);
    CHECK(STEP==UINT32_C(0xA5A5A5A5));
    CHECK(gd(KUI_GD_CHECK,(uint32_t)token,STATUS)==KUI_GD_FAILED);
    CHECK(STEP==UINT32_C(0xA5A5A5A5));
    /* A new read start clears STEP; a good read leaves it 0. */
    *track2_byte(10u,5u)=255u;
    memset(ram+(OUTPUT-BEGIN),0xa5,64u*2352u+16u);
    token=request(45030u,4u,OUTPUT);
    CHECK(STEP==0u);
    complete_standalone(token,45030u,4u,true);
    CHECK(STEP==0u);
    /* A read that meets errors and still finishes leaves STEP 0. */
    card.corrupt_lba=track2_block(40u,0u);
    card.corrupt_count=4u;
    memset(ram+(OUTPUT-BEGIN),0xa5,64u*2352u+16u);
    token=request(45030u,20u,OUTPUT);
    complete_standalone(token,45030u,20u,true);
    CHECK(!card.corrupt_count && kui_sci_stream_stats()->crc_errors && STEP==0u);
    /* The three dropped counters are not written in this build. */
    CHECK(!R.shared.service.diag.calls && !R.shared.service.diag.read_steps &&
          !R.shared.service.diag.sectors_read);
    step_cases+=4u;
}

int standalone_suite_main(void);
int main(void) {
    CHECK(standalone_suite_main()==0);
    /* Every read the suite completed left STEP at 0. */
    CHECK(STEP==0u);
#ifndef KUI_STANDALONE_DEMAND_ASAN
    /* The suite unmapped its P1 window; the source context needs it again. */
    void *mapped=mmap((void *)(uintptr_t)UINT32_C(0x8c000000),UINT32_C(0x200000),
        PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    CHECK(mapped==(void *)(uintptr_t)UINT32_C(0x8c000000));
#endif
    step_bus_open();
    step_locate();
    step_ninth(0x35u);
    step_ninth(0x34u);
    for(unsigned irqs=0u;irqs<2u;++irqs) {
        step_reset(irqs!=0u);
        step_feed(irqs!=0u);
    }
    step_kept_then_cleared();
#ifndef KUI_STANDALONE_DEMAND_ASAN
    CHECK(!munmap(mapped,UINT32_C(0x200000)));
#endif
    printf("BGRUN_STOP_STEP cases %u, checks %u\n",step_cases,checks);
    return 0;
}
