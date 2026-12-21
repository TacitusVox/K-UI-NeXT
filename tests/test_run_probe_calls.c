/* SPDX-License-Identifier: GPL-3.0-only
 * The run probe's call rules on the host (src/experimental/runprobe/run_probe.c,
 * built with RUN_PROBE_HOST). The SCI, channel 1 and port A are plain
 * structures; the reader under the probe is a set of recording stubs, and
 * SCI3's end of a reception is a small model of what the probe relies on:
 * a channel stopped one byte short of a block in the filling area is an
 * overrun, the game's channel registers come back and the card is
 * deselected. Each case checks what reaches the reader and the counts the
 * return page shows. Host model only: no console result. */
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "kui/gd_service.h"
#include "retail_async.h"

struct sci_registers { volatile uint8_t scr, p0[3], tdr, p1[3], ssr, p2[3], rdr, p3[3], scmr, p4[3], sptr; };
struct dmac_registers { volatile uint32_t sar, dar, tcr, chcr, pad[8], dmaor; };
struct sci_registers run_probe_host_sci;
struct dmac_registers run_probe_host_dmac;
volatile uint16_t run_probe_host_pdtra;
static kui_retail_async_region_type region;
kui_retail_async_region_type *kui_retail_async_region_storage = &region;

void kui_run_probe_inner_call(uint32_t function);
void kui_run_probe_inner_after(uint32_t function, int32_t result);
uint32_t kui_run_probe_inner_dispatch(uint32_t event);
const struct kui_sci_stream_stats *kui_run_probe_inner_stats(void);
void kui_retail_async_call(uint32_t function);
void kui_retail_async_after(uint32_t function, int32_t result);
uint32_t kui_retail_sdk_sci_dispatch(uint32_t event);
const struct kui_sci_stream_stats *kui_sci_stream_stats(void);

enum { ORER = 0x20, TE = 2, RECEIVE = 0x50, CS = 0x80, SINK_CHANNEL = 0x0911,
       FAKE_END = 0x4910, CLOSED = 0, PAUSED = 1, DMA = 2, LOST = 3,
       RUN_BYTES = 0x10000, SAMPLE = 16, ERI = 0x4e0, RXI = 0x500, TMU = 0x400,
       GAME_DAR = 0x0c345600 };
#define PHYSICAL(p) ((uint32_t)(uintptr_t)(p) & UINT32_C(0x1fffffff))
#define SINK_ADDRESS_UNKNOWN 0u

static struct {
    unsigned calls, afters, dispatches, waits, polls, fake_ends, unfaked;
    uint32_t last_call, after_state;
    bool wait_fails, unhealthy;
    char legends[3][64];
    uint32_t rows[3][5];
    unsigned row_count;
    uint32_t sink_dar; /* the physical sink address, learnt from the first arm */
} model = { .after_state = DMA };

static unsigned failures, cases;
#define CHECK(cond) do { if(!(cond)) { ++failures; \
    fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); } } while(0)

void kui_run_probe_inner_call(uint32_t function) { ++model.calls; model.last_call = function; }
void kui_run_probe_inner_after(uint32_t function, int32_t result) {
    (void)function; (void)result; ++model.afters;
    region.shared.stream.state = model.after_state;
}
uint32_t kui_run_probe_inner_dispatch(uint32_t event) { (void)event; ++model.dispatches; return 1u; }
const struct kui_sci_stream_stats *kui_run_probe_inner_stats(void) { return &region.shared.stream.stats; }
enum kui_sci_stream_result kui_sci_stream_wait(void) {
    ++model.waits;
    if(model.wait_fails) return KUI_SCI_STREAM_TOKEN;
    region.shared.stream.state = PAUSED;
    return KUI_SCI_STREAM_OK;
}
bool kui_sci_sd_healthy(void) { return !model.unhealthy; }
/* SCI3's end of a reception as the probe uses it. */
enum kui_sci_stream_result kui_sci_stream_poll(bool interrupt) {
    struct kui_sci_stream_state *s = &region.shared.stream;
    CHECK(!interrupt);
    CHECK(s->state == DMA);
    ++model.polls;
    if(run_probe_host_dmac.dar == PHYSICAL(s->area[s->fill]) + 512u && run_probe_host_dmac.tcr == 1u &&
       run_probe_host_dmac.chcr == FAKE_END) ++model.fake_ends;
    else ++model.unfaked;
    run_probe_host_dmac.chcr = 0; /* the game's saved registers */
    run_probe_host_dmac.dar = GAME_DAR;
    run_probe_host_dmac.tcr = 0;
    run_probe_host_sci.scr = 0;
    run_probe_host_sci.ssr = 0;
    run_probe_host_pdtra |= CS;
    s->state = LOST;
    ++s->stats.overruns;
    return KUI_SCI_STREAM_OVERRUN;
}
void retail_display_values(const char *legend, const uint32_t *values, unsigned count) {
    CHECK(model.row_count < 3u && count == 5u);
    if(model.row_count >= 3u || count != 5u) return;
    snprintf(model.legends[model.row_count], sizeof model.legends[0], "%s", legend);
    memcpy(model.rows[model.row_count], values, sizeof model.rows[0]);
    ++model.row_count;
}

/* What the page should show, kept by the cases. */
static struct { uint32_t arms, skips, irq, call, req, odd, passed, bytes, late, cls[8]; } want;
static uint32_t pair(uint32_t first, uint32_t second) { return first << 16 | second; }
static unsigned size_class(uint32_t bytes) {
    if(bytes == RUN_BYTES) return 7u;
    if(bytes < 1024u) return 0u;
    unsigned c = 1u;
    while(c < 6u && bytes >= (2048u << (c - 1u))) ++c;
    return c;
}
static void took(uint32_t bytes) { want.bytes += bytes; if(bytes > 1024u) want.late += bytes - 1024u; }

static bool armed(void) {
    return run_probe_host_sci.scr == RECEIVE && run_probe_host_dmac.chcr == SINK_CHANNEL;
}
/* EXECs that leave a block in flight until the probe arms: exactly one in
 * sixteen, counted from the last. */
static unsigned candidate_since;
static void arm_probe(void) {
    unsigned before = model.afters, n = 0;
    while(!armed() && n < SAMPLE) { kui_retail_async_after(KUI_GD_EXEC, 0); ++n; ++candidate_since; }
    CHECK(armed());
    CHECK(candidate_since % SAMPLE == 0u);
    CHECK(model.afters == before + n);
    CHECK(run_probe_host_dmac.sar == UINT32_C(0x1fe00014) && run_probe_host_dmac.tcr == RUN_BYTES);
    CHECK(!(run_probe_host_pdtra & CS));
    if(model.sink_dar == SINK_ADDRESS_UNKNOWN) model.sink_dar = run_probe_host_dmac.dar;
    CHECK(run_probe_host_dmac.dar == model.sink_dar);
    ++want.arms;
}
static void run_for(uint32_t bytes) { run_probe_host_dmac.tcr = RUN_BYTES - bytes; }
/* After a probe has ended: the next call that reaches the reader finds the
 * port given back as an overrun the reader does not count. */
static void given_back(bool ours, unsigned polls, unsigned fakes, uint32_t overruns) {
    CHECK(model.polls == polls + 1u);
    CHECK(model.fake_ends == fakes + (ours ? 1u : 0u));
    CHECK(region.shared.stream.stats.overruns == overruns + (ours ? 0u : 1u));
    CHECK(region.shared.stream.state == LOST && (run_probe_host_pdtra & CS));
}

static void case_sample(void) {
    ++cases;
    unsigned afters = model.afters;
    /* Not candidates: REQUEST, DRIVE, and a call that leaves nothing in flight. */
    kui_retail_async_after(KUI_GD_REQUEST, 0);
    kui_retail_async_after(KUI_GD_DRIVE, 0);
    model.after_state = PAUSED;
    for(unsigned i = 0; i < 2u * SAMPLE; ++i) kui_retail_async_after(KUI_GD_CHECK, 0);
    model.after_state = DMA;
    CHECK(!armed() && model.afters == afters + 2u + 2u * SAMPLE && model.waits == 0u);
    for(unsigned i = 0; i < SAMPLE - 1u; ++i) { kui_retail_async_after(i & 1u ? KUI_GD_CHECK : KUI_GD_EXEC, 0); ++candidate_since; }
    CHECK(!armed() && model.waits == 0u);
    arm_probe();
    CHECK(model.waits == 1u && run_probe_host_sci.sptr == 0x83);
}
static void case_pass_by(void) {
    ++cases;
    unsigned calls = model.calls, afters = model.afters;
    run_for(700u);
    static const uint32_t passing[] = { KUI_GD_EXEC, KUI_GD_CHECK, KUI_GD_DRIVE, KUI_GD_EXEC };
    for(unsigned i = 0; i < 4u; ++i) {
        kui_retail_async_call(passing[i]);
        kui_retail_async_after(passing[i], 0);
        ++want.passed;
    }
    CHECK(model.calls == calls && model.afters == afters && armed());
    /* Another SCI or timer event while it runs: a timer's goes on. */
    unsigned dispatches = model.dispatches;
    CHECK(kui_retail_sdk_sci_dispatch(TMU) == 1u && model.dispatches == dispatches + 1u && armed());
}
/* A passing call finds the run cut: the receiver halted on a lost byte. */
static void cut_by_call(uint32_t function, uint32_t bytes) {
    ++cases;
    unsigned calls = model.calls, polls = model.polls, fakes = model.fake_ends;
    uint32_t overruns = region.shared.stream.stats.overruns;
    run_for(bytes);
    run_probe_host_sci.ssr |= ORER;
    kui_retail_async_call(function);
    ++want.call; ++want.cls[size_class(bytes)]; took(bytes);
    given_back(true, polls, fakes, overruns);
    CHECK(model.calls == calls + 1u && model.last_call == function);
}
static void case_cut_by_interrupt(uint32_t event, uint32_t bytes, bool full) {
    ++cases;
    unsigned dispatches = model.dispatches, calls = model.calls, polls = model.polls, fakes = model.fake_ends;
    uint32_t overruns = region.shared.stream.stats.overruns;
    run_for(bytes);
    if(full) run_probe_host_dmac.chcr |= TE; else run_probe_host_sci.ssr |= ORER;
    CHECK(kui_retail_sdk_sci_dispatch(event) == 0u);
    /* Stopped, not yet given back: the channel off, the receiver off. */
    CHECK(!(run_probe_host_dmac.chcr & 1u) && run_probe_host_sci.scr == 0 && model.polls == polls);
    /* A second SCI event before the next call is the probe's too. */
    CHECK(kui_retail_sdk_sci_dispatch(ERI) == 0u && model.dispatches == dispatches);
    ++want.irq; ++want.cls[size_class(bytes)]; took(bytes);
    /* An after with no call before it cannot happen (a call is masked
     * throughout); the next call gives the port back even when it could pass. */
    kui_retail_async_call(KUI_GD_CHECK);
    given_back(true, polls, fakes, overruns);
    CHECK(model.calls == calls + 1u && model.last_call == KUI_GD_CHECK);
    kui_retail_async_after(KUI_GD_CHECK, 0); ++candidate_since;
}
/* A call that does not pass ends a run still alive. */
static void case_request(uint32_t function, uint32_t bytes) {
    ++cases;
    unsigned calls = model.calls, polls = model.polls, fakes = model.fake_ends;
    uint32_t overruns = region.shared.stream.stats.overruns;
    run_for(bytes);
    kui_retail_async_call(function);
    ++want.req; took(bytes);
    given_back(true, polls, fakes, overruns);
    CHECK(model.calls == calls + 1u && model.last_call == function);
}
/* The game reconfigured the port: a passing call finds it, and the run is
 * neither a cut nor a request's end. */
static void case_port_changed(uint32_t bytes) {
    ++cases;
    unsigned calls = model.calls, polls = model.polls, fakes = model.fake_ends;
    uint32_t overruns = region.shared.stream.stats.overruns;
    run_for(bytes);
    run_probe_host_sci.scr = 0x30;
    kui_retail_async_call(KUI_GD_EXEC);
    ++want.odd; took(bytes);
    given_back(true, polls, fakes, overruns);
    CHECK(model.calls == calls + 1u);
}
/* The game took channel 1 for its own transfer: not the probe's to count or
 * to fake, and the reader counts the overrun it finds. */
static void case_foreign(void) {
    ++cases;
    unsigned calls = model.calls, polls = model.polls, fakes = model.fake_ends;
    uint32_t overruns = region.shared.stream.stats.overruns;
    run_probe_host_dmac.dar = GAME_DAR + 0x100u;
    run_probe_host_dmac.tcr = 0;
    run_probe_host_dmac.chcr = 0x12c1u | TE;
    kui_retail_async_call(KUI_GD_EXEC);
    ++want.odd;
    given_back(false, polls, fakes, overruns);
    CHECK(model.unfaked == 1u && model.calls == calls + 1u);
}
static void skip_once(void) {
    unsigned waits = model.waits;
    for(unsigned i = 0; i < SAMPLE; ++i) { kui_retail_async_after(KUI_GD_EXEC, 0); ++candidate_since; }
    CHECK(!armed() && model.waits <= waits + 1u);
    ++want.skips;
    /* Nothing was taken: the next call reaches the reader with no give-back. */
    unsigned polls = model.polls, calls = model.calls;
    kui_retail_async_call(KUI_GD_EXEC);
    CHECK(model.polls == polls && model.calls == calls + 1u);
}
static void case_skips(void) {
    ++cases;
    model.wait_fails = true; skip_once(); model.wait_fails = false;
    model.unhealthy = true; skip_once(); model.unhealthy = false;
    run_probe_host_dmac.chcr = 0x1001u; skip_once(); run_probe_host_dmac.chcr = 0;
    run_probe_host_dmac.dmaor = 0x8001u | 4u; skip_once(); run_probe_host_dmac.dmaor = 0x8001u;
}
static void case_page(void) {
    ++cases;
    struct kui_retail_async_stats *st = &region.engine.stats;
    st->irq_blocks = 11; st->call_blocks = 12; st->waits = 13; st->execs = 14; st->exec_int = 15;
    st->hooks = 99; st->releases = 98;
    CHECK(kui_sci_stream_stats() == &region.shared.stream.stats);
    CHECK(model.row_count == 3u);
    CHECK(!strcmp(model.legends[0], "RUN ARM IRQ REQ PASS BYTES"));
    CHECK(!strcmp(model.legends[1], "CUT KB 0 1 2 4 8 16 32 F LATE"));
    CHECK(!strcmp(model.legends[2], "RDR IRQ CALL WAIT LVL INT"));
    const uint32_t run[5] = { pair(want.arms, want.skips), pair(want.irq, want.call),
        pair(want.req, want.odd), want.passed, want.bytes };
    const uint32_t cut[5] = { pair(want.cls[0], want.cls[1]), pair(want.cls[2], want.cls[3]),
        pair(want.cls[4], want.cls[5]), pair(want.cls[6], want.cls[7]), want.late };
    const uint32_t reader[5] = { 11, 12, 13, 14, 15 };
    for(unsigned i = 0; i < 5u; ++i) {
        CHECK(model.rows[0][i] == run[i]);
        CHECK(model.rows[1][i] == cut[i]);
        CHECK(model.rows[2][i] == reader[i]);
        if(model.rows[0][i] != run[i] || model.rows[1][i] != cut[i])
            fprintf(stderr, "word %u: run %08x want %08x, cut %08x want %08x\n", i,
                    (unsigned)model.rows[0][i], (unsigned)run[i], (unsigned)model.rows[1][i], (unsigned)cut[i]);
    }
}

int main(void) {
    struct kui_sci_stream_state *s = &region.shared.stream;
    s->area[0] = region.area0;
    s->area[1] = region.area1;
    s->fill = 1;
    run_probe_host_dmac.dmaor = 0x8001u;
    run_probe_host_pdtra = 0xffffu;

    case_sample();
    case_pass_by();
    cut_by_call(KUI_GD_EXEC, 3000u);
    arm_probe(); cut_by_call(KUI_GD_DRIVE, 40000u);
    arm_probe(); cut_by_call(KUI_GD_CHECK, 1023u);
    arm_probe(); case_cut_by_interrupt(ERI, 500u, false);
    arm_probe(); case_cut_by_interrupt(RXI, 1025u, false);
    arm_probe(); case_cut_by_interrupt(ERI, RUN_BYTES, true);
    arm_probe(); case_request(KUI_GD_REQUEST, 8000u);
    arm_probe(); case_request(8u /* ABORT */, 0u);
    arm_probe(); case_port_changed(1500u);
    arm_probe(); case_foreign();
    case_skips();
    case_page();

    bool pass = failures == 0;
    printf("RUN_PROBE_CALLS_JSON {\"result\":\"%s\",\"cases\":%u,\"failures\":%u,\"probes\":%u,"
           "\"passed_calls\":%u,\"hardware_executed\":false}\n",
           pass ? "PASS" : "FAIL", cases, failures, (unsigned)want.arms, (unsigned)want.passed);
    return pass ? 0 : 1;
}
