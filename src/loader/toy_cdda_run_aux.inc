/* SPDX-License-Identifier: GPL-3.0-only */
/* Runs for the CD music reader (docs/cdda-run-spec.md 6): the auxiliary's
 * part. A run's reception and the sorting of what it stores, as
 * src/experimental/sci3/sci3.c's kui_sci_run_start, kui_sci_run_next and
 * kui_sci_run_stop are for the stand-alone reader (console-run there,
 * docs/background-run-spec.md 3), on the three card steps of
 * src/loader/toy_wire_stream.c. The rules of who gets a run and when are
 * the player's (src/loader/toy_cdda_run.inc), which calls these three
 * through the port a delivery visit hands it.
 *
 * The low reader is not changed: it sees a run as it sees the window's
 * stream, as a reception that is not its own (stream state DMA) and that
 * leaves the card's place unknown behind it (LOST). All of this lies in the
 * front page. */
#if !(KUI_TOY_SUITE_VERIFIED_RESUME && KUI_TOY_WIRE_STREAM && KUI_TOY_WIRE_SEQ && KUI_TOY_WIRE_TITLES && KUI_TOY_CDDA_HOOK)
#error "Runs are the CD music reader's (mode 66 with the window of Test 79 and the player of Test 84)"
#endif
#ifndef TOY_RUN_FRONT
#define TOY_RUN_FRONT __attribute__((__noinline__, __section__(".native_ra_front_code")))
#endif
/* Write back and drop one cache line of the region (its host test watches
 * which). */
#ifndef TOY_RUN_PURGE
#ifdef KUI_NATIVE_READAHEAD_AUX_HOST_TEST
/* The helper built for the host (the wire integration test): no cache. */
#define TOY_RUN_PURGE(address) ((void)(address))
#else
#define TOY_RUN_PURGE(address) __asm__ __volatile__("ocbp @%0" : : "r"(address) : "memory")
#endif
#endif
enum { TOY_RUN_IDLE, TOY_RUN_LIVE, TOY_RUN_ENDED };
enum { TOY_RUN_LINE=32u };
#define TOY_RUN_BYTES(n) ((uint32_t)(n)->lines*TOY_RUN_LINE)
#define TOY_RUN_PHYSICAL(n) ((n)->base&UINT32_C(0x1fffffff))
/* The reception ends where it stands: stopped on a whole byte, the channel
 * given back, and the low reader told that the card moved (its next fetch
 * stops the card and starts it again). lost: it ended by itself, so bytes
 * of its count that were not stored are an overrun. */
static void TOY_RUN_FRONT toy_run_finish(struct kui_toy_cdda_run *n,kui_retail_async_region_type *r,bool lost) {
    struct kui_sci_stream_state *stream=&r->shared.stream;
    uint32_t left=0u;
    n->state=TOY_RUN_ENDED;
    const int ours=kui_wire_run_end(toy_wire_stream(),TOY_RUN_PHYSICAL(n),TOY_RUN_BYTES(n),
        stream->sptr,stream->saved,&left);
    if(ours>0) {
        n->have=TOY_RUN_BYTES(n)-left;
        if(lost && left)++stream->stats.overruns;
    } else {
        /* Nothing past what was sorted is trusted. */
        n->bad=1u;
        if(ours)r->shared.port.fault=true;
        else ++stream->stats.foreign;
    }
    stream->state=RA_LOST;
    stream->ready[0]=stream->ready[1]=0u;
    stream->kept=0u;
    stream->arrived=0u;
}
/* sci3.c's kui_sci_run_start, from the low reader's stream paused in front
 * of card block lba: the region purged from the cache and the channel
 * armed. The resident passes the SCI's interrupt on, and keeps its level,
 * exactly while its stream is in the DMA state. 1: armed. 0: the stream is
 * not paused there (or a run is held); nothing was touched. -1: the port
 * or the channel refused; nothing is armed. */
static int TOY_RUN_FRONT toy_run_arm(struct kui_toy_cdda_run *n,kui_retail_async_region_type *r,
    uint32_t base,uint32_t bytes,uint32_t lba) {
    struct kui_sci_stream_state *stream=&r->shared.stream;
    if(n->state!=TOY_RUN_IDLE || stream->state!=RA_PAUSED || stream->position!=lba)return 0;
    for(uint32_t line=0u;line<bytes;line+=TOY_RUN_LINE)
        TOY_RUN_PURGE(base+line);
    if(!kui_wire_run_arm(base&UINT32_C(0x1fffffff),bytes,stream->sptr,stream->saved))return -1;
    stream->state=RA_DMA;
    stream->arrived=0u;
    n->base=base;n->lines=(uint16_t)(bytes/TOY_RUN_LINE);n->have=0u;n->parsed=0u;n->lba=lba;
    n->bad=0u;n->still=0u;
    n->state=TOY_RUN_LIVE;
    return 1;
}
/* sci3.c's kui_sci_run_next, with its cache rule: while the channel runs
 * only whole lines below its address, less one line, are read. A token
 * whose block is not all there yet is found again at the next look. */
static const uint8_t * TOY_RUN_FRONT toy_run_next(struct kui_toy_cdda_run *n,kui_retail_async_region_type *r,
    uint32_t *lba,enum kui_sci_stream_result *result) {
    struct kui_sci_stream_state *stream=&r->shared.stream;
    const uint8_t *bytes=(const uint8_t *)(uintptr_t)n->base;
    if(n->state==TOY_RUN_LIVE) {
        bool running;
        uint32_t have=kui_wire_run_stored(TOY_RUN_PHYSICAL(n),TOY_RUN_BYTES(n),&running);
        if(!running)have=~UINT32_C(0);
        else if(have!=~UINT32_C(0))
            have=have>=2u*TOY_RUN_LINE?(have&~(uint32_t)(TOY_RUN_LINE-1u))-TOY_RUN_LINE:0u;
        /* A reception that takes bytes stores a line every 20 us. One that
         * shows the same count at 256 looks in a row has stopped without
         * saying so, and is ended like any other. */
        if(have!=n->have)n->still=0u;
        else if(!++n->still)have=~UINT32_C(0);
        if(have!=~UINT32_C(0))n->have=have;
        else toy_run_finish(n,r,true);
    }
    uint32_t at=n->parsed;
    const uint32_t have=n->have;
    if(!n->bad) {
        while(at<have && bytes[at]==0xffu)++at;
        n->parsed=at;
        if(at<have && bytes[at]!=0xfeu) {
            n->bad=1u;
            ++stream->stats.token_errors;
        }
    }
    if(n->bad || have-at<515u) {
        *result=n->bad?KUI_SCI_STREAM_CRC:
            n->state==TOY_RUN_LIVE?KUI_SCI_STREAM_PENDING:KUI_SCI_STREAM_OVERRUN;
        return NULL;
    }
    uint32_t crc=0u;
    ++at;
    for(unsigned i=0u;i<512u;++i) {
        uint32_t x=(crc>>8)^bytes[at+i];
        x^=x>>4;
        crc=((crc<<8)^(x<<12)^(x<<5)^x)&0xffffu;
    }
    if(crc!=((uint32_t)bytes[at+512u]<<8|bytes[at+513u])) {
        n->bad=1u;
        ++stream->stats.crc_errors;
        *result=KUI_SCI_STREAM_CRC;
        return NULL;
    }
    n->parsed=at+514u;
    *lba=n->lba++;
    ++stream->stats.blocks;
    *result=KUI_SCI_STREAM_OK;
    return bytes+at;
}
/* sci3.c's kui_sci_run_stop: the run over wherever it is, its reception
 * ended if it still went. Unsorted bytes are dropped. */
static void TOY_RUN_FRONT toy_run_stop(struct kui_toy_cdda_run *n,kui_retail_async_region_type *r) {
    if(n->state==TOY_RUN_LIVE)toy_run_finish(n,r,false);
    n->state=TOY_RUN_IDLE;
}
/* docs/cdda-run-spec.md 7: one call of the worker's run code, in a frame
 * of its own beside the visit's deepest path. The blocks the visit still
 * waits for, or TOY_RUN_DONE: the visit is done. */
#define TOY_RUN_DONE (~UINT32_C(0))
static uint32_t TOY_RUN_FRONT
toy_run_call(uint32_t event,uint32_t wait,kui_retail_async_region_type *r) {
    struct kui_toy_cdda_run_call run={wait,{toy_run_arm,toy_run_next,toy_run_stop}};
    if(!C.config.cdda_player)return wait;
    return C.config.cdda_player(event,(uint32_t)(uintptr_t)&run,r,C.config.ops)?TOY_RUN_DONE:run.wait;
}
