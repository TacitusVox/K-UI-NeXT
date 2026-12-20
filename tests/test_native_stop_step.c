/* SPDX-License-Identifier: GPL-3.0-only */
/* Deep Fighter diag A (docs/cdda-deep-fighter-diag-a-spec.md 7): the STEP
 * word the standalone reader keeps when a read of the image ends with
 * KUI_GD_ERROR_IO. The standalone fixture (test_retail_async_standalone.c,
 * itself built on test_retail_async.c) runs first, unchanged, with the
 * switch on; then each step that can end a read is driven against the
 * card/SCI/DMA model and STEP is compared exactly.
 *
 * The harness cannot take the standalone's KUI_NATIVE_STANDALONE_MAP128 and
 * KUI_RETAIL_MANIFEST_SLOTS=128: 128 slots leave out the manifest encoder and
 * validator the fixture uses, and MAP128 requires 128 slots. Every other
 * resident flag of the standalone recipe is used (Makefile, test-native-stop-step).
 * KUI_RETAIL_ASYNC_TEST leaves the SCI status byte out of STEP. */
#define KUI_STANDALONE_SUITE_MAIN standalone_suite_main
#include "test_retail_async_standalone.c"
#include "kui/native_stop_step.h"

#if !KUI_NATIVE_STOP_STEP || !KUI_NATIVE_STANDALONE_READER || !KUI_NATIVE_STANDALONE_STRUCTURAL
#error "The stop step harness needs the switch and the structural standalone reader"
#endif

#define STEP (R.shared.service.diag.rejected)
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
/* Drive a read only by the standalone's SCI interrupt entry until it fails
 * or nothing is left to deliver. */
static void by_interrupts(void) {
    for(unsigned round=0u;round<4000u && !R.engine.failed;++round) {
        if(!kui_sci_stream_busy()) break;
        elapse();
        CHECK(sci_irq(round&1u?0x500u:0x4e0u)==0u);
    }
}
static void fails_with(int32_t token,uint32_t step) {
    CHECK(R.engine.failed==KUI_GD_ERROR_IO);
    CHECK(STEP==step);
    CHECK(gd(KUI_GD_CHECK,(uint32_t)token,STATUS)==KUI_GD_FAILED);
    CHECK(get(STATUS+4u)==KUI_GD_ERROR_IO);
    CHECK(STEP==step);
    ++step_cases;
}
/* The card position of byte `at` of sector `sector` in track 2 (Mode 1, 2352). */
static uint8_t *track2_byte(uint32_t sector,uint32_t at) {
    const struct kui_retail_track *t=&manifest.slots[2].track;
    uint32_t file=sector*2352u+at,block=file/512u;
    for(uint32_t i=0u;i<t->extent_count;++i) {
        const struct kui_retail_extent *x=&manifest.slots[kui_retail_track_first_extent(t)+i].extent;
        if(block>=x->file_block && block-x->file_block<x->blocks)
            return image_card+(x->card_lba+block-x->file_block)*512u+file%512u;
    }
    CHECK(!"no extent");
    return NULL;
}

static void step_bus_open(void) {
    /* S1: the bus cannot be claimed at the read's start (a REQUEST call). */
    setup_standalone(false,true,false);
    hw.busy_bus=true;
    int32_t token=request(45000u,5u,OUTPUT);
    CHECK(!R.engine.opened);
    fails_with(token,KUI_STOP_STEP_OPEN);
    CHECK(STEP==0x10u);
    hw.busy_bus=false;
}
static void step_locate(void) {
    /* S2: the bus opens, but no extent covers the read's first block. */
    setup_standalone(false,true,false);
    struct kui_retail_extent *first=&manifest.slots[kui_retail_track_first_extent(&manifest.slots[2].track)].extent;
    first->file_block+=1u;first->blocks-=1u;first->card_lba+=1u;
    int32_t token=request(45000u,5u,OUTPUT);
    CHECK(R.engine.opened);
    fails_with(token,0x29u);
}
static void step_ninth(uint32_t step) {
    /* S3: nine CRC failures (or token time-outs) at one block, by GD calls. */
    setup_standalone(false,true,false);
    uint32_t block=manifest.slots[kui_retail_track_first_extent(&manifest.slots[2].track)].extent.card_lba+3u;
    if(step==0x35u) {card.corrupt_lba=block;card.corrupt_count=1000u;}
    else {card.bad_token_lba=block;card.bad_token_count=1000u;}
    int32_t token=request(45000u,20u,OUTPUT);
    CHECK(by_calls(token)==KUI_GD_FAILED);
    CHECK(R.engine.retries==9u);
    CHECK(STEP==step);
    CHECK(get(STATUS+4u)==KUI_GD_ERROR_IO);
    card.corrupt_count=0u;card.bad_token_count=0u;
    ++step_cases;
}
static void step_reset(bool latched) {
    /* S3: RESET. The model's latched fault is `healthy`; F is the region's
     * port.fault, which the console latches together with it. */
    setup_standalone(false,true,false);
    int32_t token=request(45000u,20u,OUTPUT);
    m.healthy=false;
    if(latched) R.shared.port.fault=true;
    CHECK(by_calls(token)==KUI_GD_FAILED);
    CHECK(STEP==(latched?0x1037u:0x0037u));
    m.healthy=true;R.shared.port.fault=false;
    ++step_cases;
}
static int32_t bad_mode_read(void) {
    setup_standalone(false,true,false);
    *track2_byte(10u,5u)=0u; /* a sync byte of sector 45010 */
    return request(45000u,20u,OUTPUT);
}
static void step_feed_in_call(void) {
    /* S4: feed() refuses a block whose sector header is wrong. */
    int32_t token=bad_mode_read();
    CHECK(by_calls(token)==KUI_GD_FAILED);
    CHECK(STEP==0x4Cu);
    ++step_cases;
}
static void step_feed_in_interrupt(void) {
    /* The same refusal found in the SCI interrupt: I = 1. The failed read
     * then writes STEP once: later interrupts, EXEC and CHECK leave it. */
    int32_t token=bad_mode_read();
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
    /* The three dropped counters are not written in this build. */
    CHECK(!R.shared.service.diag.calls && !R.shared.service.diag.read_steps &&
          !R.shared.service.diag.sectors_read);
    step_cases+=3u;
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
    step_reset(true);
    step_reset(false);
    step_feed_in_call();
    step_feed_in_interrupt();
#ifndef KUI_STANDALONE_DEMAND_ASAN
    CHECK(!munmap(mapped,UINT32_C(0x200000)));
#endif
    printf("STOP_STEP cases %u, checks %u\n",step_cases,checks);
    return 0;
}
