/* SPDX-License-Identifier: GPL-3.0-only */
/* The run reader's scheduler half on the host (docs/background-run-spec.md
 * 6.4): the stand-alone demand proof of SCI3 (tests/run_sci3_demand.py),
 * the same test file and the same card/SCI/DMA model, with KUI_BG_RUN=1 in
 * retail_async.c and sci3.c, so the real scheduler arms, takes and ends
 * runs. Built by tests/run_bgrun_demand.py. Host model only: not a console
 * result.
 *
 * What this file adds to the model:
 *   - a run's channel writes into the test's guest memory (the destination),
 *     at its physical address, bytes as sent (SCMR.SDIR honoured, as the
 *     console showed in Toy Commander Test 74);
 *   - sci3.c's three host hooks for a run: a byte and a block of the region
 *     read where the run lies, and the purge before arming, which checks the
 *     region lies wholly inside the request's destination and above every
 *     byte the cursor has written. */
#include "sci3_demand_model.h"
/* setup() clears the region as _start clears the resident's BSS; the run
 * state is BSS too, outside the region: cleared with it here. */
#include "retail_async.h"
struct kui_sci_run;
void kui_retail_run_test_reset(void);
const uint32_t *kui_retail_run_counts(void);
static void bgrun_init(const struct kui_retail_manifest *manifest);
#define kui_retail_async_init bgrun_init
#include "test_retail_async_standalone.c"
#undef kui_retail_async_init
extern struct kui_sci_run_host { uint32_t words[5]; uint8_t flags[5]; } sci3_host_run;
/* The return page's run counts (arms, shorts, blocks, skipped), summed over
 * every request the test makes. */
static uint32_t totals[4];
static void bgrun_sum(void) {
    const uint32_t *counts = kui_retail_run_counts();
    for(unsigned i = 0; i < 4u; ++i) totals[i] += counts[i];
}
static void bgrun_init(const struct kui_retail_manifest *manifest) {
    bgrun_sum();
    memset(&sci3_host_run, 0, sizeof(sci3_host_run));
    kui_retail_run_test_reset();
    kui_retail_async_init(manifest);
}

static unsigned run_purges;
static uint8_t *guest(uint32_t address, uint32_t bytes) {
    CHECK(address >= BEGIN && address < END && bytes <= END - address);
    return ram + (address - BEGIN);
}
uint8_t sci3_host_run_byte(uint32_t address);
const uint8_t *sci3_host_run_block(uint32_t address);
void sci3_host_run_purge(uint32_t address, uint32_t bytes);
uint8_t sci3_host_run_byte(uint32_t address) { return *guest(address, 1u); }
const uint8_t *sci3_host_run_block(uint32_t address) { return guest(address, 514u); }
void sci3_host_run_purge(uint32_t address, uint32_t bytes) {
    struct kui_retail_gd *s = &R.shared.service;
    uint32_t destination = R.engine.destination;
    uint32_t end = destination + s->count * s->sector_bytes;
    CHECK(!(address & 31u) && !(bytes & 31u) && bytes >= 4096u && bytes <= 65536u);
    CHECK(address >= destination + 512u && address + bytes <= end);
    (void)guest(address, bytes);
    /* The run's channel writes guest memory from here on. */
    m.extra = ram; m.extra_base = BEGIN & UINT32_C(0x1fffffff); m.extra_bytes = sizeof(ram);
    m.sdir_answer = 1u;
    ++run_purges;
}
/* The call rule (docs/background-call-spec.md 5.1, checks 7.1 to 7.5).
 * sci3.c's kui_sci_run_next is renamed for this unit set
 * (tests/run_bgrun_demand.py): the scheduler reaches it through here, which
 * counts the looks that find the run's next block missing. */
bool kui_sci_run_held(void);
bool kui_sci_run_live(void);
const uint8_t *bgrun_inner_run_next(uint32_t *lba, enum kui_sci_stream_result *result);
static unsigned pending_looks, rule_calls, tail_calls;
const uint8_t *kui_sci_run_next(uint32_t *lba, enum kui_sci_stream_result *result);
const uint8_t *kui_sci_run_next(uint32_t *lba, enum kui_sci_stream_result *result) {
    const uint8_t *block = bgrun_inner_run_next(lba, result);
    if(!block && *result == KUI_SCI_STREAM_PENDING) ++pending_looks;
    return block;
}
/* One topping call: the blocks it delivered. No call makes more than one
 * look that finds the run's next block missing (7.5). */
static unsigned rule_call(int32_t token, int32_t *status) {
    unsigned before = R.engine.stats.call_blocks;
    pending_looks = 0;
    *status = gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
    CHECK(pending_looks <= 1u);
    ++rule_calls;
    return R.engine.stats.call_blocks - before;
}
/* A request whose run's reception stands still at once: the run is armed
 * and live, with nothing stored. Returns the model's byte count there. */
static unsigned paused_request(int32_t *token) {
    setup_standalone(true, true, false);
    m.pause = true; m.pause_at = m.received;
    *token = request(45001u, 64u, OUTPUT);
    elapse(); /* the reception's start is due (it stands at pause_at) */
    CHECK(kui_sci_run_held() && kui_sci_run_live());
    return m.received;
}
static void call_rule_checks(void) {
    int32_t token, status;
    /* 7.1: a call that owes the whole floor meets a live run with nothing
     * new stored: no block, the run neither waited for nor ended. */
    unsigned start = paused_request(&token);
    CHECK(rule_call(token, &status) == 0u && status == KUI_GD_PROCESSING);
    CHECK(kui_sci_run_held() && kui_sci_run_live());
    /* The run stores 32 bytes at a time: each call takes what is whole and
     * returns, at most one block a step here. Where the third block becomes
     * whole is noted. */
    unsigned got = 0, third = 0;
    for(unsigned at = start + 32u; got < 3u; at += 32u) {
        CHECK(at - start < 8000u);
        m.pause_at = at;
        unsigned took = rule_call(token, &status);
        CHECK(took <= 1u && status == KUI_GD_PROCESSING && kui_sci_run_live());
        got += took;
        if(got == 3u) third = at - start;
    }
    /* 7.2: the same request again, the reception standing where three
     * blocks are whole: one call delivers exactly three; the next, none. */
    start = paused_request(&token);
    m.pause_at = start + third;
    CHECK(rule_call(token, &status) == 3u && kui_sci_run_live());
    CHECK(rule_call(token, &status) == 0u && kui_sci_run_live());
    /* 7.3: more than 64 blocks stored: one call delivers exactly 64. This
     * model's runs hold about 50 blocks (the manifest's extents), so the
     * reception goes on at once and each next run's too (no start delay):
     * the call sorts the rest of this run and goes on into the next. */
    unsigned delay = m.delay;
    m.pause = false; m.delay = 0;
    CHECK(rule_call(token, &status) == 64u);
    m.delay = delay;
    /* 7.4: the rest of the request. A call that meets no run before or
     * after (the single-block tail, a read no run takes) waits as today:
     * the floor of 20 blocks, unless the read ends in it. */
    for(unsigned round = 0u; round < 2000u; ++round) {
        bool held = kui_sci_run_held();
        unsigned took = rule_call(token, &status);
        if(!held && !kui_sci_run_held()) {
            ++tail_calls;
            CHECK(took <= 20u && (took == 20u || status == KUI_GD_COMPLETED));
        }
        if(status == KUI_GD_COMPLETED) break;
        CHECK(status == KUI_GD_PROCESSING && round < 1999u);
    }
    CHECK(status == KUI_GD_COMPLETED && tail_calls);
    compare(45001u, 64u, OUTPUT); ++requests_verified;
    printf("BGRUN_CALL_RULE PASS: third block whole at byte %u; %u calls, %u without a run\n",
        third, rule_calls, tail_calls);
}

/* Scratch measurement: the interrupt route absent (as after a hand-over),
 * one CHECK a frame, the card's bytes flowing 26,000 a frame. */
static void measure(unsigned sectors,uint32_t lba) {
    setup_standalone(true,false,false);
    bgrun_sum(); for(unsigned i=0;i<4u;i++) totals[i]=0u;
    unsigned calls=0,worst=0,waited_all=0,got_all=0,worst_waited=0; int32_t status;
    uint32_t before_blocks=kui_sci_stream_stats()->blocks; (void)before_blocks;
    int32_t token=request(lba,sectors,OUTPUT);
    CHECK(R.engine.active && !R.engine.release.armed);
    for(;;) {
        if(kui_sci_run_held()) {elapse(); m.pause=true; m.pause_at=m.received;
            /* one frame of bytes: let the reception run on to the new mark */
            m.pause_at=m.received+26000u;}
        else {m.pause=false; elapse();}
        unsigned b=R.engine.stats.call_blocks;
        const uint32_t *c=kui_retail_run_counts(); uint32_t rb=c[2];
        /* a run that ends inside the call is followed by blocks the call waits for */
        status=gd(KUI_GD_CHECK,(uint32_t)token,STATUS); ++calls;
        unsigned took=R.engine.stats.call_blocks-b, run_part=kui_retail_run_counts()[2]-rb;
        unsigned w=took-run_part; got_all+=took; waited_all+=w;
        if(took>worst) worst=took;
        if(w>worst_waited) worst_waited=w;
        if(status==KUI_GD_COMPLETED) break;
        CHECK(status==KUI_GD_PROCESSING && calls<4000u);
    }
    m.pause=false;
    compare(lba,sectors,OUTPUT);
    printf("ROUTE ABSENT %3u sectors: %u calls (frames), %u blocks in calls, %u by runs, %u waited for; most in one call %u, most waited in one call %u\n",
        sectors,calls,got_all,got_all-waited_all,waited_all,worst,worst_waited);
}
__attribute__((destructor)) static void bgrun_report(void) {
#ifndef KUI_STANDALONE_DEMAND_ASAN
    void *mapped=mmap((void *)(uintptr_t)UINT32_C(0x8c000000),UINT32_C(0x200000),
        PROT_READ|PROT_WRITE,MAP_PRIVATE|MAP_ANONYMOUS|MAP_FIXED_NOREPLACE,-1,0);
    CHECK(mapped==(void *)(uintptr_t)UINT32_C(0x8c000000));
#endif
    (void)call_rule_checks;
    static const unsigned sizes[]={1,2,4,8,16,24,32,48,64};
    for(unsigned i=0;i<sizeof(sizes)/sizeof(sizes[0]);i++) measure(sizes[i],45001u);
#ifndef KUI_STANDALONE_DEMAND_ASAN
    CHECK(!munmap(mapped,UINT32_C(0x200000)));
#endif
    bgrun_sum();
    printf("BGRUN_DEMAND_JSON {\"x\":0}\n");
    fflush(stdout);
}
