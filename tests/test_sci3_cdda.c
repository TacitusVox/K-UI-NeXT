/* SPDX-License-Identifier: GPL-3.0-only */
/* Host check of SCI3's CD music form (KUI_SCI3_SLICE with the mode 66
 * layout) against the delivered mode 66 engine. A host test on a model, not
 * a console result. docs/cdda-sci3-port-spec.md section 6.
 *
 * Built twice on one model (sci3_model.h, with MODEL_STORAGE): with SCI3
 * (sci3.c, SCI3_HOST) and with the delivered sci_stream.c and sci_sd_bus.c
 * (OLD_DRIVER), both with the New resident's own mode 66 flags. "same"
 * prints every call of every scenario: its result, every stream field the
 * spec lists (6.2), the port, the select line, the counters, the card's
 * command counts, the bytes the card saw and the bytes each take returns.
 * tests/sci3_cdda_compare.py compares the two transcripts (6.3):
 *   - a line marked "[by design]" is left out on both sides;
 *   - after a port fault, and from a call the scenario names (27), only
 *     the result lines are compared: the fields are marked;
 *   - a line "## resume" (the old engine only, when it enters its resume,
 *     state 4) ends the comparison of its scenario or seed (D1-a).
 * The SCI3 build also fails at once if a call leaves wire[] non-zero.
 * "own" (SCI3 only) checks what SCI3 does where the old engine resumes. */
#define MODEL_QUEUE_BYTES 262144
#define MODEL_STORAGE 1
#include "sci3_model.h"
#include "sci_sd_bus.h"
#include "kui/vmu_backing.h"
#include "sci_sd_storage.h"
#include <stdarg.h>

#define LIMIT 65536u /* the scheduler's and the music seek's TOKEN_LIMIT */
#define SLICE KUI_SCI_STREAM_TOKEN_SLICE

static uint8_t area0[KUI_SCI_STREAM_AREA_BYTES] __attribute__((aligned(32)));
static uint8_t area1[KUI_SCI_STREAM_AREA_BYTES] __attribute__((aligned(32)));
static struct kui_loader_sd sd;
static unsigned failures;

#ifdef OLD_DRIVER
#include "retail_async.h"
static kui_retail_async_region_type region_storage __attribute__((aligned(32)));
kui_retail_async_region_type *kui_retail_async_region_storage = &region_storage;
static struct kui_sci_stream_state *S(void) { return &kui_retail_async_region.shared.stream; }
static struct kui_sci_sd_port *P(void) { return &kui_retail_async_region.shared.port; }
static void drv_clear(void) { memset(&kui_retail_async_region, 0, sizeof(kui_retail_async_region)); }
/* The request token the old engine's resume needs (engine.token). */
static void request_token(uint32_t token) { kui_retail_async_region.engine.token = token; }
#else
void sci3_host_clear(void);
extern struct kui_sci_stream_state sci3_host_stream;
extern struct kui_sci_sd_port sci3_host_port;
static struct kui_sci_stream_state *S(void) { return &sci3_host_stream; }
static struct kui_sci_sd_port *P(void) { return &sci3_host_port; }
static void drv_clear(void) { sci3_host_clear(); }
static void request_token(uint32_t token) { (void)token; } /* SCI3 has no resume */
#endif

/* ---------------------------------------------------------- transcript ---- */
/* tag: 0 every line compared; 1 results only (fields marked); 2 nothing. */
static int tag;
static bool quiet;
static char scenario[160]; /* the header of the scenario running, for a stop's message */
static size_t wire_seen;
static const char *const results[] = {"OK", "PENDING", "BUSY", "COMMAND", "TOKEN", "CRC", "OVERRUN", "RESET"};
static const char *rn(enum kui_sci_stream_result r) { return (unsigned)r < 8u ? results[r] : "?"; }
static const char *sn(enum kui_loader_sd_result r) {
    static const char *const names[] = {"OK", "ARGUMENT", "NOT_READY", "TIMEOUT", "COMMAND", "TOKEN",
        "CRC", "CAPACITY", "RANGE", "UNSUPPORTED"};
    return (unsigned)r < 10u ? names[r] : "?";
}
/* One call's lines, held until the call is known not to start the old
 * engine's resume. */
static char held[1u << 20];
static size_t held_used;
static void out(bool field, const char *format, ...) {
    if(quiet) return;
    va_list list;
    va_start(list, format);
    int n = vsnprintf(held + held_used, sizeof(held) - held_used, format, list);
    va_end(list);
    assert(n >= 0 && held_used + (size_t)n + 16u < sizeof(held));
    held_used += (size_t)n;
    if(tag == 2 || (field && tag == 1)) held_used += (size_t)snprintf(held + held_used, 16, " [by design]");
    held[held_used++] = '\n';
    held[held_used] = 0;
}
static void flush(void) { fputs(held, stdout); held_used = 0; held[0] = 0; }
static void header(const char *format, ...) {
    flush();
    tag = 0;
    va_list list;
    va_start(list, format);
    vsnprintf(scenario, sizeof(scenario), format, list);
    va_end(list);
    if(!quiet) puts(scenario);
}
#define CHECK(condition, ...) do { if(!(condition)) { ++failures; \
    printf("FAIL %s:%d: %s: ", __FILE__, __LINE__, #condition); printf(__VA_ARGS__); putchar('\n'); } } while(0)

/* Every field 6.2 lists, after every call. */
static void fields(void) {
    const struct kui_sci_stream_state *s = S();
    const struct kui_sci_stream_stats *c = &s->stats;
    out(true, "    st=%u pos=%u used=%u budget=%u bounded=%u polled=%u stopf=%u active=%02x ready=%u,%u "
        "kept=%u arrived=%u fill=%u rlba=%u,%u klba=%u sptr=%02x saved=%08x,%08x,%08x,%08x", (unsigned)s->state,
        (unsigned)s->position, (unsigned)s->token_used, s->token_budget, s->token_bounded, s->token_polled,
        s->stop_failed, s->toy_suite_active, s->ready[0], s->ready[1], s->kept, (unsigned)s->arrived,
        (unsigned)s->fill, (unsigned)s->ready_lba[0], (unsigned)s->ready_lba[1], (unsigned)s->kept_lba, s->sptr,
        (unsigned)s->saved[0], (unsigned)s->saved[1], (unsigned)s->saved[2], (unsigned)s->saved[3]);
    out(true, "    port acquired=%d fault=%d cs=%s; counters blocks=%u polled=%u starts=%u kept=%u overruns=%u "
        "crc=%u token=%u foreign=%u resumed=%u ahead=%u deferred=%u", (int)P()->acquired, (int)P()->fault,
        cs_high() ? "high" : "low", (unsigned)c->blocks, (unsigned)c->polled, (unsigned)c->starts,
        (unsigned)c->kept, (unsigned)c->overruns, (unsigned)c->crc_errors, (unsigned)c->token_errors,
        (unsigned)c->foreign, (unsigned)c->repaired, (unsigned)c->ahead, (unsigned)c->deferred);
    out(true, "    card CMD18=%u CMD12=%u idle-CMD12=%u CMD10=%u CMD17=%u CMD24=%u CMD13=%u clocks=%u streaming=%d",
        card.cmd18, card.cmd12, card.idle_cmd12, card.cmd10, card.cmd17, card.cmd24, card.cmd13, card.clocks,
        (int)(card.streaming || card.start_after_queue));
    const char *text = wire_text();
    size_t length = strlen(text);
    out(true, "    wire %s", text + (wire_seen <= length ? wire_seen : length));
    wire_seen = length;
#ifndef OLD_DRIVER
    /* The CD music form writes nothing to wire[] (5.2 item 2). */
    if(s->wire[0] || s->wire[1]) {
        fprintf(stderr, "wire[] written: %u,%u in %s\n", s->wire[0], s->wire[1], scenario);
        exit(3);
    }
#endif
}
static bool takeover_check; /* scenarios 1-4: 19's conditions after every call in state 1 */
/* After a call: its fields, then the rules that change what is compared. */
static void after(void) {
    fields();
    if(takeover_check && S()->state == 1u) {
        /* toy_wire_stream.c L1054-1063: what the auxiliary's stream start
         * requires of the port it takes over. */
        bool ok = !(S()->sptr & 0x0au) && m.scr == 0x30u && m.smr == 0x80u && m.brr == 0 &&
            !(m.ssr & (F_RDRF | F_ORER | F_FER | 0x08u)) && cs_high() && !(m.stbcr & 1u) &&
            !(m.chcr & 7u) && (m.dmaor & 7u) == 1u;
        out(true, "    take-over: sptr=%02x SCR=%02x SMR=%02x BRR=%02x SSR=%02x cs=%s MSTP0=%u CHCR1=%x DMAOR=%x: %s",
            S()->sptr, m.scr, m.smr, m.brr, m.ssr, cs_high() ? "high" : "low", m.stbcr & 1u, (unsigned)m.chcr,
            (unsigned)m.dmaor, ok ? "met" : "REFUSED");
        if(!ok) {
            if(!failures++) fprintf(stderr, "take-over refused in %s\n", scenario);
        }
    }
#ifdef OLD_DRIVER
    if(S()->state == 4u && tag != 2) {
        /* The old engine starts its resume: SCI3 overruns here (D1-a), and
         * the comparison of this scenario or seed ends. */
        fputs("## resume\n", stdout);
        tag = 2;
    }
#endif
    flush();
    if(P()->fault && tag == 0) tag = 1; /* after a latched port fault, results only */
}

/* ---------------------------------------------------------- the calls ---- */
static void fresh(void) {
    flush();
    model_reset();
    wire_seen = 0;
    m.areas[0] = area0; m.areas[1] = area1;
    memset(area0, 0xee, sizeof(area0)); memset(area1, 0xee, sizeof(area1));
    drv_clear();
#ifdef OLD_DRIVER
    m.lax_standby = true;
#endif
}
static enum kui_loader_sd_result claim(void) {
    enum kui_loader_sd_result r = kui_sci_sd_acquire();
    out(false, "  acquire -> %s", sn(r));
    after();
    return r;
}
static void release(void) {
    kui_sci_sd_release();
    out(false, "  release: healthy=%d faulted=%d", (int)kui_sci_sd_healthy(), (int)kui_sci_sd_faulted());
    after();
}
static enum kui_sci_stream_result open_(bool unknown) {
    memset(&sd, 0, sizeof(sd));
    sd.blocks = card.blocks; sd.high_capacity = card.high_capacity; sd.ready = true;
    sd.bus = *kui_sci_sd_bus();
    enum kui_sci_stream_result r = kui_sci_stream_open(&sd, area0, area1, unknown);
    out(false, "  open%s -> %s", unknown ? " (card state unknown)" : "", rn(r));
    after();
    return r;
}
static void begin(void) { (void)claim(); (void)open_(false); }
static void budget(bool bounded) {
    kui_sci_stream_token_budget(bounded);
    out(false, "  token_budget(%d)", (int)bounded);
    after();
}
static enum kui_sci_stream_result fetch(uint32_t lba, uint32_t limit, bool polled) {
    enum kui_sci_stream_result r = kui_sci_stream_fetch(lba, limit, polled);
    out(false, "  fetch %u limit %u%s -> %s", (unsigned)lba, (unsigned)limit, polled ? " polled" : "", rn(r));
    after();
    return r;
}
static enum kui_sci_stream_result poll_(bool interrupt) {
    enum kui_sci_stream_result r = kui_sci_stream_poll(interrupt);
    out(false, "  poll%s -> %s", interrupt ? " (interrupt)" : "", rn(r));
    after();
    return r;
}
static enum kui_sci_stream_result wait_(void) {
    enum kui_sci_stream_result r = kui_sci_stream_wait();
    out(false, "  wait -> %s", rn(r));
    after();
    return r;
}
static enum kui_sci_stream_result stop_(void) {
    enum kui_sci_stream_result r = kui_sci_stream_stop();
    out(false, "  stop -> %s", rn(r));
    after();
    return r;
}
static void discard(void) {
    kui_sci_stream_discard();
    out(false, "  discard");
    after();
}
static void busy_(void) {
    out(false, "  busy() -> %d, ready(%u) -> %d", (int)kui_sci_stream_busy(), (unsigned)S()->position,
        (int)kui_sci_stream_ready(S()->position));
    after();
}
static uint32_t fnv(const uint8_t *p, size_t n) {
    uint32_t h = 2166136261u;
    for(size_t i = 0; i < n; ++i) h = (h ^ p[i]) * 16777619u;
    return h;
}
static bool good(const uint8_t *p, uint32_t lba) {
    for(unsigned i = 0; i < 512u; ++i) if(p[i] != data_at(lba, i)) return false;
    return true;
}
static const uint8_t *take(uint32_t lba, enum kui_sci_stream_result *result) {
    enum kui_sci_stream_result r = KUI_SCI_STREAM_RESET;
    const uint8_t *p = kui_sci_stream_take(lba, &r);
    if(p) out(false, "  take %u -> %s, bytes %08x %s, ready(%u)=%d", (unsigned)lba, rn(r), (unsigned)fnv(p, 512),
              good(p, lba) ? "right" : "WRONG", (unsigned)lba, (int)kui_sci_stream_ready(lba));
    else out(false, "  take %u -> %s, no block, ready(%u)=%d", (unsigned)lba, rn(r), (unsigned)lba,
             (int)kui_sci_stream_ready(lba));
    if((p != NULL) != (r == KUI_SCI_STREAM_OK)) ++failures;
    after();
    if(result) *result = r;
    return p;
}
static enum kui_sci_stream_result take_(uint32_t lba) {
    enum kui_sci_stream_result r;
    (void)take(lba, &r);
    return r;
}
/* A write by another program to the stream's state. */
static void aux(const char *what) {
    out(false, "  [other program] %s", what);
    after();
}
static void end_(void) {
    out(true, "  port at the end: STBCR=%02x SCR=%02x SMR=%02x BRR=%02x SCMR=%02x SPTR=%02x SSR=%02x PA7=%s cs=%s "
        "channel=%08x/%08x/%x/%x DMAOR=%x", m.stbcr, m.scr, m.smr, m.brr, m.scmr, m.sptr, m.stbcr & 1u ? 0u : m.ssr,
        (m.pctra & 0xc000u) == 0x4000u ? "output" : "input", cs_high() ? "high" : "low", (unsigned)m.sar,
        (unsigned)m.dar, (unsigned)m.tcr, (unsigned)m.chcr, (unsigned)m.dmaor);
    flush();
    if(P()->acquired) kui_sci_sd_release();
}

/* ------------------------------------------------- the callers, as read ---- */
/* The music seek (toy_cdda_aux_card.inc L213-235), once a heartbeat: the
 * low reader's take first; a fetch with its own slice only for a block that
 * is not there; both slice fields put back. True: the block was taken. */
static bool music_seek(uint32_t block) {
    struct kui_sci_stream_state *s = S();
    const uint8_t bounded = s->token_bounded, slice = s->token_budget;
    out(false, "  music seek %u: saves bounded=%u budget=%u", (unsigned)block, bounded, slice);
    after();
    enum kui_sci_stream_result result = KUI_SCI_STREAM_OK;
    const uint8_t *data = take(block, &result);
    if(!data && result == KUI_SCI_STREAM_PENDING) {
        s->token_bounded = 1u;
        s->token_budget = SLICE;
        aux("music seek: bounded=1 budget=64");
        result = fetch(block, LIMIT, true);
        if(result == KUI_SCI_STREAM_OK) data = take(block, &result);
    }
    s->token_bounded = bounded;
    s->token_budget = slice;
    aux("music seek: both put back");
    return data != NULL;
}
/* The window's seek (toy_wire_ahead.inc L615-673), one visit: a fetch left
 * PENDING is tried again in the same visit with a fresh slice. */
static uint32_t window_seek(uint32_t block, unsigned steps) {
    struct kui_sci_stream_state *s = S();
    const uint8_t active = s->toy_suite_active, bounded = s->token_bounded, slice = s->token_budget;
    s->toy_suite_active &= (uint8_t)~(KUI_TOY_SUITE_RESUME_ACTIVE | KUI_TOY_SUITE_RESUME_FOREGROUND);
    aux("window seek: saves active, bounded, budget; clears bits 8 and 16");
    for(unsigned step = 0; step < steps; ++step) {
        enum kui_sci_stream_result result = KUI_SCI_STREAM_OK;
        const uint8_t *data = take(block, &result);
        if(!data && result == KUI_SCI_STREAM_PENDING) {
            s->token_bounded = 1u;
            s->token_budget = SLICE;
            aux("window seek: bounded=1 budget=64");
            result = fetch(block, LIMIT, true);
            if(result == KUI_SCI_STREAM_PENDING) continue;
            if(result == KUI_SCI_STREAM_OK) data = take(block, &result);
        }
        if(!data) break;
        ++block;
    }
    s->toy_suite_active = active;
    s->token_bounded = bounded;
    s->token_budget = slice;
    aux("window seek: all three put back");
    return block;
}
/* The music halt's test (toy_cdda_aux_card.inc L86) during a seek's wait. */
static void music_halt_seek(uint32_t block) {
    struct kui_sci_stream_state *s = S();
    if(s->state == 5u && s->position == block) {
        s->state = 3u;
        aux("music halt during a seek: state 5 at the seek's block, set to 3");
    } else aux("music halt during a seek: the test does not match, nothing written");
}
/* The auxiliary's halt with music playing (toy_wire_ahead.inc L253-280):
 * its stream stopped, the port in the fast setting with TDRE and TEND read
 * set, the card left inside its CMD18. fault: its own stop failed. */
static void aux_halt(bool fault) {
    struct kui_sci_stream_state *s = S();
    m.scr = 0x30u; m.smr = 0x80u; m.brr = 0; m.scmr = 0; m.sptr = s->sptr;
    m.ssr = (uint8_t)((m.ssr & ~(F_RDRF | F_ORER | F_FER | 0x08u)) | F_TDRE | F_TEND);
    m.seen |= F_TDRE | F_TEND;
    m.rx = m.shifting = m.taking = false;
    if(!m.latch) {m.latch = true; wire_edge(true); card.cmd_len = 0;}
    if(fault) P()->fault = true;
    s->state = 3u;
    s->ready[0] = s->ready[1] = 0; s->kept = 0; s->arrived = 0;
    aux(fault ? "auxiliary's halt, its stop failed: port.fault set, state 3, ready/kept/arrived cleared"
              : "auxiliary's halt: state 3, ready/kept/arrived cleared, SCR 0x30 with TDRE and TEND read set");
}
/* The save worker's own card work through the lent table
 * (toy_suite_report_write.inc): identity, two reads, two writes, a sync,
 * two reads back. */
static uint8_t sector[2][512], readback[512];
static bool save_work(struct kui_loader_sd *loan) {
    static const uint32_t lbas[2] = {90000u, 90001u};
    struct kui_vmu_sd_identity identity;
    int id = kui_vmu_sd_identity_read(loan, &identity);
    out(false, "  save: identity -> %d, cid %08x", id, (unsigned)fnv(identity.cid, 16));
    after();
    bool ok = id == KUI_VMU_BACKING_OK;
    for(unsigned i = 0; ok && i < 2u; ++i) {
        enum kui_loader_sd_result r = kui_loader_sd_read(loan, lbas[i], 1u, readback);
        out(false, "  save: read %u -> %s, bytes %08x", (unsigned)lbas[i], sn(r), (unsigned)fnv(readback, 512));
        after();
        ok = r == KUI_LOADER_SD_OK;
    }
    for(unsigned i = 0; i < 2u; ++i) for(unsigned j = 0; j < 512u; ++j) sector[i][j] = (uint8_t)(i * 31u + j * 7u + 3u);
    bool (*block)(void *, const uint8_t *, uint8_t *, size_t, bool, uint16_t *) = loan->bus.transfer_block;
    loan->bus.transfer_block = NULL;
    for(unsigned i = 0; ok && i < 2u; ++i) {
        enum kui_loader_sd_result r = kui_sci_sd_write(loan, lbas[i], 1u, sector[i]);
        out(false, "  save: write %u -> %s", (unsigned)lbas[i], sn(r));
        after();
        ok = r == KUI_LOADER_SD_OK;
    }
    loan->bus.transfer_block = block;
    if(ok) {
        enum kui_loader_sd_result r = kui_sci_sd_sync(loan);
        out(false, "  save: sync -> %s", sn(r));
        after();
        ok = r == KUI_LOADER_SD_OK;
    }
    for(unsigned i = 0; ok && i < 2u; ++i) {
        enum kui_loader_sd_result r = kui_loader_sd_read(loan, lbas[i], 1u, readback);
        bool same = !memcmp(readback, sector[i], 512);
        out(false, "  save: read back %u -> %s, %s", (unsigned)lbas[i], sn(r), same ? "as written" : "NOT as written");
        after();
        ok = r == KUI_LOADER_SD_OK && same;
    }
    return ok;
}
/* The loan as C1 makes it (retail_async.c L1280-1352,
 * vmu_native_background_resident.c L209-227): the stream stopped and found
 * closed, the port released and claimed again by the gateway, the save's
 * work, the release, the loan's end with its read-back. Then the
 * scheduler's next open (open_bus). save: the save's work, else a few bytes
 * through the table. */
static void loan(bool save) {
    if(kui_sci_stream_busy()) {
        aux("loan begin: the stream is busy, the loan waits");
        return;
    }
    if(!P()->acquired || P()->fault) {
        aux("loan begin: the port is not held healthy: loan refused (quarantined)");
        return;
    }
    enum kui_sci_stream_result r = stop_();
    if(r != KUI_SCI_STREAM_OK || kui_sci_stream_busy() || S()->state || P()->fault) {
        aux("loan begin: the stop did not leave state 0 on a healthy port: loan refused (quarantined)");
        return;
    }
    discard();
    release();
    struct kui_loader_sd lent = sd;
    enum kui_loader_sd_result c = claim();
    bool healthy = false;
    if(c == KUI_LOADER_SD_OK) {
        if(save) healthy = save_work(&lent);
        else {
            enum kui_loader_sd_result rr = kui_loader_sd_read(&lent, 77u, 1u, readback);
            out(false, "  lent: read 77 -> %s, bytes %08x", sn(rr), (unsigned)fnv(readback, 512));
            after();
            healthy = rr == KUI_LOADER_SD_OK;
        }
        healthy = healthy && lent.ready && kui_sci_sd_healthy();
        release();
    }
    healthy = healthy && !kui_sci_sd_faulted();
    bool ended = healthy && !P()->acquired && !P()->fault && !kui_sci_stream_busy() && !S()->state;
    aux(ended ? "loan end: read back clean" : "loan end: FAULT");
    if(ended) begin(); /* open_bus */
}

/* ---------------------------------------------------------- scenarios ---- */
static void s1_blocks(void) {
    header("== 1. 64 blocks by DMA (pipelined as the scheduler fetches), then 64 by programmed bytes");
    fresh(); begin();
    takeover_check = true;
    (void)fetch(100, LIMIT, false); (void)wait_();
    for(uint32_t lba = 100; lba < 164; ++lba) {
        if(lba + 1u < 164u) (void)fetch(lba + 1u, LIMIT, false);
        (void)take_(lba);
        if(lba + 1u < 164u) (void)wait_();
    }
    for(uint32_t lba = 164; lba < 228; ++lba) {
        (void)fetch(lba, LIMIT, true);
        (void)take_(lba);
    }
    takeover_check = false;
    (void)stop_();
    end_();
}
static void s2_long_token(void) {
    header("== 2. a token wait longer than 64 bytes, in slices");
    fresh(); card.nac_first = 300; card.nac = 150; begin();
    takeover_check = true;
    for(unsigned visit = 0; visit < 12u; ++visit) {
        budget(true);
        if(fetch(10, LIMIT, false) != KUI_SCI_STREAM_PENDING) break;
    }
    (void)wait_(); (void)take_(10);
    for(unsigned visit = 0; visit < 6u; ++visit) {
        budget(true);
        if(fetch(11, LIMIT, true) != KUI_SCI_STREAM_PENDING) break;
    }
    (void)take_(11);
    takeover_check = false;
    budget(false);
    (void)stop_();
    end_();
}
static void s3_music_seek(void) {
    header("== 3. the music seek as written, once a heartbeat until the block is taken");
    fresh(); card.nac_first = 400; card.nac = 100; begin();
    budget(false);
    takeover_check = true;
    for(uint32_t block = 30; block < 34; ++block)
        for(unsigned beat = 0; beat < 12u && !music_seek(block); ++beat) {}
    takeover_check = false;
    (void)stop_();
    end_();
}
static void s4_window(void) {
    header("== 4. the window's loop: a PENDING fetch tried again in the same visit");
    fresh(); card.nac_first = 200; card.nac = 90; begin();
    budget(true);
    takeover_check = true;
    uint32_t block = window_seek(40, 12);
    out(false, "  window reached %u", (unsigned)block); after();
    block = window_seek(block, 3);
    out(false, "  window reached %u", (unsigned)block); after();
    takeover_check = false;
    (void)stop_();
    end_();
}
static void s5_abandoned(void) {
    header("== 5. a token wait abandoned for another block");
    fresh(); card.nac_first = 300; card.busy = 20; begin();
    budget(true); (void)fetch(10, LIMIT, false);
    budget(true); (void)fetch(20, LIMIT, false);
    for(unsigned visit = 0; visit < 8u; ++visit) {
        budget(true);
        if(fetch(20, LIMIT, false) != KUI_SCI_STREAM_PENDING) break;
    }
    (void)wait_(); (void)take_(20);
    (void)stop_();
    end_();
}
static void s6_stop_wait(void) {
    header("== 6a. a stop wait longer than 64 bytes, carried by later fetches of any block");
    fresh(); card.busy = 300; begin();
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
    budget(true); (void)fetch(500, LIMIT, false);
    budget(true); (void)fetch(600, LIMIT, false);
    for(unsigned visit = 0; visit < 12u; ++visit) {
        budget(true);
        if(fetch(700, LIMIT, false) != KUI_SCI_STREAM_PENDING) break;
    }
    (void)wait_(); (void)take_(700);
    end_();
    header("== 6b. a failed CMD12 remembered across visits");
    fresh(); card.busy = 300; begin();
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
    card.cmd12_r1 = 0x08u;
    for(unsigned visit = 0; visit < 12u; ++visit) {
        budget(true);
        if(fetch(500, LIMIT, false) != KUI_SCI_STREAM_PENDING) break;
    }
    card.cmd12_r1 = 0;
    for(unsigned visit = 0; visit < 12u; ++visit) {
        budget(true);
        if(fetch(500, LIMIT, false) != KUI_SCI_STREAM_PENDING) break;
    }
    (void)wait_(); (void)take_(500);
    end_();
    header("== 6c. the port made unhealthy during the stop's wait");
    fresh(); card.busy = 300; begin();
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
    budget(true); (void)fetch(500, LIMIT, false);
    m.programmed = 0; m.error_at = 40;
    budget(true); (void)fetch(500, LIMIT, false);
    budget(true); (void)fetch(500, LIMIT, false);
    (void)stop_();
    end_();
}
static void s7_stop_clears(void) {
    header("== 7. stop with token_bounded and bits 8 and 16 set: one visit, all three cleared");
    fresh(); card.nac_first = 300; card.busy = 300; begin();
    budget(true); (void)fetch(10, LIMIT, false);
    S()->toy_suite_active |= KUI_TOY_SUITE_RESUME_ACTIVE | KUI_TOY_SUITE_RESUME_FOREGROUND | 1u;
    aux("active |= 8|16|1");
    budget(true);
    (void)stop_();
    end_();
}
static void s8_start_wait(void) {
    header("== 8a. a start wait longer than 64 bytes, resumed for the same block with another polled flag");
    fresh(); card.idle_wait = 200; begin();
    budget(true); (void)fetch(10, LIMIT, false);
    for(unsigned visit = 0; visit < 8u; ++visit) {
        budget(true);
        if(fetch(10, LIMIT, true) != KUI_SCI_STREAM_PENDING) break;
    }
    (void)take_(10);
    (void)stop_();
    end_();
    header("== 8b. a start wait that fails at 50,000 bytes");
    fresh(); card.idle_wait = 60000; begin();
    budget(false); (void)fetch(10, LIMIT, false);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
    (void)stop_();
    end_();
    header("== 8c. a start wait with the port made unhealthy");
    fresh(); card.idle_wait = 60000; begin();
    budget(true); (void)fetch(10, LIMIT, false);
    m.programmed = 0; m.error_at = 30;
    budget(true); (void)fetch(10, LIMIT, false);
    (void)stop_();
    end_();
}
static void s9_halt_token(void) {
    header("== 9. a music halt during a seek's token wait after a fresh CMD18");
    fresh(); card.nac_first = 300; begin();
    budget(false);
    (void)music_seek(50);
    music_halt_seek(50);
    for(unsigned beat = 0; beat < 12u && !music_seek(50); ++beat) {}
    (void)stop_();
    end_();
}
static void s10_halt_start(void) {
    header("== 10. a music halt during a start wait: the state stays 7");
    fresh(); card.idle_wait = 200; begin();
    budget(false);
    (void)music_seek(50);
    music_halt_seek(50);
    for(unsigned beat = 0; beat < 12u && !music_seek(50); ++beat) {}
    (void)stop_();
    end_();
}
/* Channel 1 programmed by the auxiliary for its own stream: its ring is not
 * one of the stream's areas. */
static void aux_channel(bool running) {
    m.sar = M_RDR & 0x1fffffffu; m.dar = 0x0c380000u; m.tcr = running ? 0x400u : 0;
    m.chcr = running ? 0x4911u | 1u : 0x4911u | 3u;
}
static void s11_aux_dma(void) {
    header("== 11. the auxiliary's own DMA: state 2 from outside");
    fresh(); begin();
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
    aux_channel(true);
    S()->state = 2u;
    aux("auxiliary's stream: state 2, channel 1 running for its ring");
    busy_();
    (void)fetch(11, LIMIT, false);
    (void)poll_(false); (void)poll_(true);
    aux_channel(false);
    aux("auxiliary's channel stopped (TE set, count 0)");
    (void)poll_(false);
    m.sar = 0x11111111u; m.dar = 0x22222222u; m.tcr = 0x33u; m.chcr = 0;
    aux("channel 1 given back");
    (void)fetch(11, LIMIT, false); (void)wait_(); (void)take_(11);
    (void)stop_();
    end_();
}
static void lost_byte(bool resume_conditions) {
    fresh(); begin();
    if(resume_conditions) {
        request_token(0x1234u);
        S()->toy_suite_active |= KUI_TOY_SUITE_RESUME_ACTIVE;
        aux("a request token (old engine: engine.token), active |= 8");
    }
    (void)fetch(30, LIMIT, false); (void)wait_(); (void)take_(30);
    (void)fetch(31, LIMIT, false);
    m.loss_armed = true; m.loss_at = 200;
    (void)wait_();
    if(tag == 2) { /* the old engine resumed: its scenario ends here */
        end_();
        return;
    }
    (void)take_(31);
    (void)fetch(31, LIMIT, false); (void)wait_(); (void)take_(31);
    (void)fetch(32, LIMIT, false); (void)wait_(); (void)take_(32);
    (void)stop_();
    end_();
}
static void s12_lost(void) { header("== 12. a lost byte: one overrun, the block read again"); lost_byte(false); }
static void s13_lost_resume(void) {
    header("== 13. a lost byte with the resume's conditions set (bit 8, a wire block, a request token)");
    lost_byte(true);
}
static void s14_fault(void) {
    header("== 14. port.fault set from outside: every later call");
    fresh(); begin();
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
    (void)fetch(11, LIMIT, false); (void)wait_();
    P()->fault = true;
    aux("port.fault set");
    (void)take_(11);
    budget(true);
    (void)fetch(12, LIMIT, false); (void)fetch(12, LIMIT, true);
    (void)poll_(false); (void)wait_();
    (void)take_(12);
    discard();
    (void)stop_();
    (void)open_(true);
    (void)fetch(12, LIMIT, false);
    end_();
}
static void s15_loan(void) {
    header("== 15. a lent claim and release between two blocks");
    fresh(); begin();
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
    loan(false);
    (void)fetch(11, LIMIT, false); (void)wait_(); (void)take_(11);
    (void)stop_();
    end_();
}
static void s16_open(void) {
    header("== 16. open after a wait with token_bounded and token_budget set");
    fresh(); card.nac_first = 300; begin();
    budget(true); (void)fetch(10, LIMIT, false);
    (void)open_(true);
    for(unsigned visit = 0; visit < 12u; ++visit) {
        budget(true);
        if(fetch(10, LIMIT, false) != KUI_SCI_STREAM_PENDING) break;
    }
    (void)wait_(); (void)take_(10);
    (void)stop_();
    end_();
}
static void s17_unbounded(void) {
    header("== 17. token_budget(false) with token_budget still 64: no slicing");
    fresh(); card.nac_first = 300; card.idle_wait = 150; card.busy = 300; begin();
    budget(false);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
    (void)fetch(400, LIMIT, false); (void)wait_(); (void)take_(400);
    (void)stop_();
    end_();
}
static void s18_other_limit(void) {
    header("== 18. a resumed token wait called with another limit");
    fresh(); card.nac_first = 300; begin();
    budget(true); (void)fetch(10, LIMIT, false);
    budget(true); (void)fetch(10, 100, false);
    budget(true); (void)fetch(10, LIMIT, false);
    fresh(); card.nac_first = 300; begin();
    budget(true); (void)fetch(10, LIMIT, false);
    budget(true); (void)fetch(10, 400, false);
    for(unsigned visit = 0; visit < 8u; ++visit) {
        budget(true);
        if(fetch(10, 400, false) != KUI_SCI_STREAM_PENDING) break;
    }
    (void)wait_(); (void)take_(10);
    (void)stop_();
    end_();
}
static void s20_handback(void) {
    header("== 20a. the auxiliary's hand-back, then the scheduler's next fetch");
    fresh(); begin();
    (void)fetch(60, LIMIT, false); (void)wait_(); (void)take_(60);
    (void)fetch(61, LIMIT, false); (void)wait_(); (void)take_(61);
    for(unsigned i = 0; i < 300u; ++i) (void)card_clock(0xff); /* the auxiliary's stream read on */
    aux_halt(false);
    budget(true);
    (void)fetch(62, LIMIT, false); (void)wait_(); (void)take_(62);
    (void)stop_();
    end_();
    header("== 20b. the auxiliary's hand-back with its stop failed, then the scheduler's next fetch");
    fresh(); begin();
    (void)fetch(60, LIMIT, false); (void)wait_(); (void)take_(60);
    aux_halt(true);
    budget(true);
    (void)fetch(62, LIMIT, false);
    loan(true);
    end_();
    header("== 20c. the auxiliary's hand-back, then the report save as C1 makes it");
    fresh(); card.busy = 300; begin();
    (void)fetch(60, LIMIT, false); (void)wait_(); (void)take_(60);
    for(unsigned i = 0; i < 300u; ++i) (void)card_clock(0xff);
    aux_halt(false);
    budget(true);
    loan(true);
    (void)fetch(62, LIMIT, false); (void)wait_(); (void)take_(62);
    (void)stop_();
    end_();
}
/* stop() entered in each state, the card's wait longer than 64 bytes. */
static void s21_stops(void) {
    static const char *const names[] = {"0", "1", "2 (its own block in flight)", "2 (the auxiliary's)", "3", "5",
        "6", "7"};
    for(unsigned which = 0; which < 8u; ++which) {
        header("== 21.%u stop() entered in state %s", which, names[which]);
        fresh(); card.busy = 300; card.nac_first = 300; begin();
        switch(which) {
        case 0: break;
        case 1: (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10); break;
        case 2: card.nac_first = 4; (void)fetch(10, LIMIT, false); break;
        case 3:
            card.nac_first = 4; (void)fetch(10, LIMIT, false); (void)wait_();
            aux_channel(true); S()->state = 2u;
            aux("auxiliary's stream: state 2, channel 1 running for its ring");
            break;
        case 4: card.nac_first = 4; (void)fetch(10, LIMIT, false); (void)wait_(); S()->state = 3u; aux("state 3"); break;
        case 5: budget(true); (void)fetch(10, LIMIT, false); break;
        case 6:
            card.nac_first = 4; (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
            budget(true); (void)fetch(90, LIMIT, false);
            break;
        case 7: card.idle_wait = 200; budget(true); (void)fetch(10, LIMIT, false); break;
        }
        budget(true);
        (void)stop_();
        if(which == 3u) {
            m.sar = 0x11111111u; m.dar = 0x22222222u; m.tcr = 0x33u; m.chcr = 0;
            aux("channel 1 given back");
        }
        card.nac_first = 4;
        (void)fetch(20, LIMIT, false); (void)wait_(); (void)take_(20);
        (void)stop_();
        end_();
    }
}
static void s22_spent(void) {
    header("== 22. a fetch entered with the budget already spent");
    fresh(); card.nac_first = 62; card.nac = 1; begin();
    budget(true);
    (void)fetch(10, LIMIT, false); (void)wait_();
    (void)fetch(11, LIMIT, false);
    (void)take_(10);
    budget(true);
    (void)fetch(11, LIMIT, false); (void)wait_(); (void)take_(11);
    (void)stop_();
    end_();
}
static void s23_ahead_pending(void) {
    header("== 23. the fetch ahead left pending, then the next visit's take and its resumed wait");
    fresh(); card.nac_first = 10; card.nac = 200; begin();
    budget(true);
    (void)fetch(10, LIMIT, false); (void)wait_();
    (void)fetch(11, LIMIT, false);
    (void)take_(10);
    budget(true);
    (void)take_(11);
    for(unsigned visit = 0; visit < 6u; ++visit) {
        budget(true);
        if(fetch(11, LIMIT, false) != KUI_SCI_STREAM_PENDING) break;
    }
    (void)wait_(); (void)take_(11);
    fresh(); card.idle_wait = 300; card.nac_first = 4; begin();
    budget(true);
    (void)fetch(10, LIMIT, false);
    (void)take_(10);
    for(unsigned visit = 0; visit < 8u; ++visit) {
        budget(true);
        if(fetch(10, LIMIT, false) != KUI_SCI_STREAM_PENDING) break;
    }
    (void)wait_(); (void)take_(10);
    (void)stop_();
    end_();
}
static void s24_crc(void) {
    header("== 24. a wrong CRC16, by DMA and by programmed bytes");
    fresh(); card.corrupt_lba = 11; card.corrupt_count = 1; begin();
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
    (void)fetch(11, LIMIT, false); (void)wait_(); (void)take_(11);
    (void)fetch(11, LIMIT, false); (void)wait_(); (void)take_(11);
    card.corrupt_lba = 13; card.corrupt_count = 1;
    (void)fetch(12, LIMIT, true); (void)take_(12);
    (void)fetch(13, LIMIT, true); (void)take_(13);
    (void)fetch(13, LIMIT, true); (void)take_(13);
    (void)stop_();
    end_();
}
static void s25_token_refused(void) {
    header("== 25. an error token, and a CMD18 the card refuses");
    fresh(); card.bad_token_lba = 11; card.bad_token_count = 1; card.blocks = 1000; begin();
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
    budget(true);
    (void)fetch(11, LIMIT, false);
    (void)fetch(11, LIMIT, false); (void)wait_(); (void)take_(11);
    (void)fetch(5000, LIMIT, false);
    (void)fetch(5000, LIMIT, true);
    (void)fetch(12, LIMIT, false); (void)wait_(); (void)take_(12);
    (void)stop_();
    end_();
}
static void s26_loss_sweep(void) {
    /* Index 0 lost: the channel never stores the byte the receiver held.
     * Index k (1..513): the channel stored k-1 bytes, then was held off;
     * byte k-1 waits in RDR and is stored late, byte k overruns. */
    for(unsigned lost = 0; lost < 514u; ++lost) {
        header("== 26.%u the byte at index %u lost", lost, lost);
        fresh(); begin();
        (void)fetch(30, LIMIT, false); (void)wait_(); (void)take_(30);
        (void)fetch(31, LIMIT, false);
        m.loss_armed = true;
        m.loss_at = lost ? lost - 1u : 0;
        m.late_take = lost != 0;
        (void)wait_();
        (void)take_(31);
        m.late_take = true;
        (void)fetch(31, LIMIT, false); (void)wait_(); (void)take_(31);
        (void)stop_();
        end_();
    }
}
static void s27_failed_handback(void) {
    header("== 27. a failed hand-back at the end of a block");
    fresh(); begin();
    (void)fetch(80, LIMIT, false); (void)wait_(); (void)take_(80);
    (void)fetch(81, LIMIT, false);
    m.reset_dead = true;
    tag = 1; /* 6.3: SCI3 latches port.fault here, the old engine does not */
    (void)wait_();
    m.reset_dead = false;
    /* SCI3 spec 10 item 5: on that claim the old engine still clocks CMD12
     * and reads on; SCI3 clocks nothing more (its own checks, "own"). The
     * later calls are shown, not compared. */
    tag = 2;
    (void)fetch(81, LIMIT, false);
    (void)fetch(81, LIMIT, false);
    (void)stop_();
    end_();
}
static void s28_polled_kept(void) {
    header("== 28. a token wait resumed with another polled flag: the first call's flag is kept");
    fresh(); card.nac_first = 300; begin();
    budget(true); (void)fetch(10, LIMIT, false);
    for(unsigned visit = 0; visit < 8u; ++visit) {
        budget(true);
        if(fetch(10, LIMIT, true) != KUI_SCI_STREAM_PENDING) break;
    }
    busy_();
    (void)wait_(); (void)take_(10);
    budget(true); (void)fetch(11, LIMIT, true);
    (void)take_(11);
    (void)stop_();
    end_();
}
/* Visits of one fetch until it is not PENDING (bounded) or once. */
static enum kui_sci_stream_result visits(uint32_t lba, uint32_t limit, bool bounded, unsigned *count) {
    enum kui_sci_stream_result r;
    unsigned n = 0;
    bool was = quiet;
    quiet = true; /* the many visits' lines are summed up below */
    do {
        budget(bounded);
        r = fetch(lba, limit, false);
        ++n;
    } while(bounded && r == KUI_SCI_STREAM_PENDING && n < 100000u);
    quiet = was;
    if(count) *count = n;
    return r;
}
static void s29_limits(void) {
    static const struct { const char *what; unsigned kind; uint32_t delay; } cases[] = {
        {"start: 49,998 busy bytes", 0, 49998}, {"start: 49,999 busy bytes (the limit's last byte)", 0, 49999},
        {"start: 50,000 busy bytes (one past)", 0, 50000},
        {"stop: 199,999 busy bytes", 1, 199999}, {"stop: 200,000 busy bytes (the limit's last byte)", 1, 200000},
        {"stop: 200,001 busy bytes (one past)", 1, 200001},
        /* After a block received by DMA the token comes at byte `gap` of
         * the next wait: the overrun that ends a reception takes the gap's
         * first byte. */
        {"token: at byte 65,535", 2, 65535}, {"token: at byte 65,536 (the limit's last byte)", 2, 65536},
        {"token: at byte 65,537 (one past)", 2, 65537},
    };
    for(unsigned bounded = 0; bounded < 2u; ++bounded)
        for(unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            header("== 29.%u%s %s%s", i, bounded ? "b" : "", bounded ? "bounded, " : "", cases[i].what);
            fresh(); begin();
            unsigned n = 0;
            enum kui_sci_stream_result r;
            if(cases[i].kind == 0) {
                card.idle_wait = cases[i].delay;
                r = visits(10, LIMIT, bounded, &n);
            } else if(cases[i].kind == 1) {
                (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
                card.busy = cases[i].delay;
                r = visits(500, LIMIT, bounded, &n);
            } else {
                /* From state 1 the token wait enters on a fresh slice: 65,536
                 * bytes are 1,024 slices, so the limit and a slice end on the
                 * same byte. */
                card.nac = cases[i].delay;
                (void)fetch(10, LIMIT, false); (void)wait_(); (void)take_(10);
                r = visits(11, LIMIT, bounded, &n);
            }
            out(false, "  %u visits -> %s", n, rn(r));
            after();
            card.nac = 1;
            (void)stop_();
            end_();
        }
}

/* ------------------------------------------------------- the random run ---- */
static uint32_t rng;
static uint32_t rnd(uint32_t n) {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng % n;
}
static void s30_random(uint32_t seed, unsigned calls) {
    header("~~ 30. seed %u", (unsigned)seed);
    rng = seed * 2654435761u + 1u;
    fresh(); begin();
    request_token(0x51u + seed); /* the old engine may resume; that seed ends there */
    uint32_t cursor = 1000u + rnd(5000u);
    bool aux_dma = false;
    for(unsigned call = 0; call < calls && P()->acquired && tag != 2; ++call) {
        struct kui_sci_stream_state *s = S();
        switch(rnd(16)) {
        case 0: card.nac_first = rnd(4) ? 1u + rnd(80) : 60u + rnd(400); aux("card: first wait changed"); break;
        case 1: card.nac = rnd(3) ? rnd(4) : 40u + rnd(300); aux("card: gap changed"); break;
        case 2: card.busy = rnd(3) ? rnd(16) : 50u + rnd(400); card.idle_wait = rnd(4) ? 0 : rnd(300);
            aux("card: busy and idle waits changed"); break;
        case 3:
            if(s->state == 2u && !aux_dma && m.rx) { /* the reception has not run yet */
                m.loss_armed = true; m.loss_at = rnd(513); m.late_take = rnd(4) != 0;
                aux("a byte will be lost in this reception");
            }
            break;
        case 4: {
            static const uint8_t bits[] = {KUI_TOY_SUITE_RESUME_ACTIVE, KUI_TOY_SUITE_RESUME_FOREGROUND, 1u, 2u, 4u};
            uint8_t bit = bits[rnd(5)];
            if(rnd(2)) s->toy_suite_active |= bit; else s->toy_suite_active &= (uint8_t)~bit;
            aux("toy_suite_active changed");
            break;
        }
        case 5: case 6: case 7: {
            /* A scheduler visit: its slice, then its block. */
            budget(rnd(3) != 0);
            if(kui_sci_stream_busy()) {
                if(rnd(2)) (void)poll_(rnd(2)); else if(!aux_dma) (void)wait_();
                break;
            }
            if(take_(cursor) == KUI_SCI_STREAM_OK) {
                ++cursor;
                if(kui_sci_stream_ready(cursor - 1u) || rnd(2)) (void)fetch(cursor, LIMIT, false);
            } else (void)fetch(cursor, LIMIT, rnd(4) == 0);
            break;
        }
        case 8: if(music_seek(cursor)) ++cursor; break;
        case 9: cursor = window_seek(cursor, 1u + rnd(4)); break;
        case 10:
            if(!aux_dma && s->state == 1u && s->position == cursor && cs_high()) {
                aux_channel(true); s->state = 2u; aux_dma = true;
                aux("auxiliary's stream takes over: state 2, channel 1 running for its ring");
            }
            break;
        case 11:
            if(aux_dma) {
                m.sar = 0x11111111u; m.dar = 0x22222222u; m.tcr = 0x33u; m.chcr = 0;
                for(unsigned i = 0, n = rnd(2000); i < n && (card.streaming || card.start_after_queue); ++i)
                    (void)card_clock(0xff);
                aux_halt(false); aux_dma = false;
                cursor += rnd(3);
            } else if(s->state == 5u) music_halt_seek(cursor);
            break;
        case 12: if(!aux_dma) (void)stop_(); break;
        case 13: if(!aux_dma && rnd(3) == 0) loan(rnd(2)); break;
        case 14: if(rnd(8) == 0) cursor = 1000u + rnd(5000u); break;
        default: if(!kui_sci_stream_busy()) (void)take_(cursor); break;
        }
    }
    if(aux_dma) {m.sar = 0x11111111u; m.dar = 0x22222222u; m.tcr = 0x33u; m.chcr = 0;}
    end_();
}

/* ------------------------------------------- what SCI3 does instead (D1-a) ---- */
#ifndef OLD_DRIVER
static unsigned checked;
static void own(void) {
    quiet = true;
    fresh(); begin();
    request_token(0x1234u);
    S()->toy_suite_active |= KUI_TOY_SUITE_RESUME_ACTIVE;
    CHECK(fetch(30, LIMIT, false) == KUI_SCI_STREAM_OK && wait_() == KUI_SCI_STREAM_OK, "block 30");
    CHECK(take_(30) == KUI_SCI_STREAM_OK, "take 30");
    CHECK(fetch(31, LIMIT, false) == KUI_SCI_STREAM_OK, "fetch 31");
    m.loss_armed = true; m.loss_at = 200;
    CHECK(wait_() == KUI_SCI_STREAM_OVERRUN, "a lost byte with bit 8 set is an overrun");
    CHECK(S()->state == 3u && S()->stats.overruns == 1u && !S()->stats.repaired, "state 3, one overrun, no resume");
    CHECK(take_(31) == KUI_SCI_STREAM_PENDING, "no block");
    CHECK(fetch(31, LIMIT, false) == KUI_SCI_STREAM_OK && wait_() == KUI_SCI_STREAM_OK, "reread");
    CHECK(take_(31) == KUI_SCI_STREAM_OK, "the reread block");
    end_();
    printf("ok   13: a lost byte with the resume's conditions set is an overrun, and one reread delivers the block\n");
    ++checked;
    fresh(); begin();
    (void)fetch(80, LIMIT, false); (void)wait_(); (void)take_(80);
    (void)fetch(81, LIMIT, false);
    m.reset_dead = true;
    CHECK(wait_() == KUI_SCI_STREAM_RESET && P()->fault, "a failed hand-back latches the fault");
    m.reset_dead = false;
    unsigned clocks = card.clocks;
    CHECK(fetch(81, LIMIT, false) == KUI_SCI_STREAM_RESET && card.clocks == clocks, "nothing more on this claim");
    end_();
    printf("ok   27: a failed hand-back latches port.fault, and nothing more is clocked on that claim\n");
    ++checked;
    quiet = false;
}
#endif

int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "same";
    setvbuf(stdout, NULL, _IOFBF, 1u << 16);
    if(!strcmp(mode, "same")) {
        s1_blocks(); s2_long_token(); s3_music_seek(); s4_window(); s5_abandoned(); s6_stop_wait();
        s7_stop_clears(); s8_start_wait(); s9_halt_token(); s10_halt_start(); s11_aux_dma(); s12_lost();
        s13_lost_resume(); s14_fault(); s15_loan(); s16_open(); s17_unbounded(); s18_other_limit();
        /* 19 is checked inside 1-4 (take-over lines). */
        s20_handback(); s21_stops(); s22_spent(); s23_ahead_pending(); s24_crc(); s25_token_refused();
        s26_loss_sweep(); s27_failed_handback(); s28_polled_kept(); s29_limits();
        unsigned seeds = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 0) : 256u;
        for(uint32_t seed = 1; seed <= seeds; ++seed) s30_random(seed, 400);
        header("== end");
    }
#ifndef OLD_DRIVER
    else if(!strcmp(mode, "own")) {
        own();
        printf("%u checks passed, %u failures\n", checked, failures);
    }
#endif
    else {
        fprintf(stderr, "usage: %s same [seeds] | own\n", argv[0]);
        return 2;
    }
    fflush(stdout);
    if(failures) fprintf(stderr, "%u FAILURES\n", failures);
    return failures ? 1 : 0;
}
