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
extern struct kui_sci_run_host { uint32_t words[5]; uint8_t flags[4]; } sci3_host_run;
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
/* After the test's own main has passed. */
__attribute__((destructor)) static void bgrun_report(void) {
    bgrun_sum();
    const struct kui_sci_stream_stats *st = kui_sci_stream_stats();
    printf("BGRUN_DEMAND_JSON {\"run_arms\":%u,\"run_shorts\":%u,\"run_blocks\":%u,"
        "\"requests_no_run\":%u,\"purges\":%u,\"last_crc_errors\":%u}\n",
        totals[0], totals[1], totals[2], totals[3], run_purges, st->crc_errors);
    /* Runs must have served most of the blocks the test read. */
    CHECK(totals[0] && totals[2] > 10u * totals[0] / 4u);
    fflush(stdout);
}
