/* SPDX-License-Identifier: GPL-3.0-only */
/* Host check of the SCI3 reference sketch, stream profile. Prototype
 * evidence, not repository code, and not a console result.
 *
 * Built twice on one model (model.h): with the sketch, and with the delivered
 * stream engine and bus (OLD_DRIVER). "same" prints a transcript of every
 * scenario in which no byte is lost: results, the state the scheduler reads,
 * the counters, the card's command counts, the port as it is handed back and
 * the whole wire record. The two transcripts must be identical.
 * "own" (sketch only) checks what SCI3 does differently by design. */
#include "model.h"
#include "sci_sd_bus.h"
#include <stdarg.h>

#define LIMIT 65536u /* the scheduler's TOKEN_LIMIT */

static uint8_t area0[KUI_SCI_STREAM_AREA_BYTES] __attribute__((aligned(32)));
static uint8_t area1[KUI_SCI_STREAM_AREA_BYTES] __attribute__((aligned(32)));
static struct kui_loader_sd sd;
static unsigned failures;
static bool quiet;

#ifdef OLD_DRIVER
#include "retail_async.h"
#if KUI_VMU_NATIVE_BACKGROUND || KUI_NATIVE_STANDALONE_READER
/* These readers reach their region through a pointer the stage sets. */
static kui_retail_async_region_type region_storage __attribute__((aligned(32)));
kui_retail_async_region_type *kui_retail_async_region_storage = &region_storage;
#else
struct kui_retail_async_region kui_retail_async_region __attribute__((aligned(32)));
#endif
static uint32_t drv_state(void) { return kui_retail_async_region.shared.stream.state; }
static uint32_t drv_position(void) { return kui_retail_async_region.shared.stream.position; }
static void drv_clear(void) { memset(&kui_retail_async_region, 0, sizeof(kui_retail_async_region)); }
static bool drv_fault(void) { return kui_retail_async_region.shared.port.fault; }
static struct kui_sci_stream_state *drv_stream(void) { return &kui_retail_async_region.shared.stream; }
static void drv_set_fault(void) { kui_retail_async_region.shared.port.fault = true; }
#else
uint32_t sci3_host_state(void);
uint32_t sci3_host_position(void);
void sci3_host_clear(void);
bool sci3_host_fault(void);
static uint32_t drv_state(void) { return sci3_host_state(); }
static uint32_t drv_position(void) { return sci3_host_position(); }
static void drv_clear(void) { sci3_host_clear(); }
static bool drv_fault(void) { return sci3_host_fault(); }
extern struct kui_sci_stream_state sci3_host_stream;
extern struct kui_sci_sd_port sci3_host_port;
static struct kui_sci_stream_state *drv_stream(void) { return &sci3_host_stream; }
static void drv_set_fault(void) { sci3_host_port.fault = true; }
#if KUI_SCI3_SLICE
void kui_sci3_budget(uint32_t bytes);
#endif
#endif

static void say(const char *format, ...) {
    if(quiet) return;
    va_list list;
    va_start(list, format);
    vprintf(format, list);
    va_end(list);
    putchar('\n');
}
#define CHECK(condition, ...) do { if(!(condition)) { ++failures; \
    printf("FAIL %s:%d: %s: ", __FILE__, __LINE__, #condition); printf(__VA_ARGS__); putchar('\n'); } } while(0)

static const char *rn(enum kui_sci_stream_result r) {
    static const char *const names[] = {"OK", "PENDING", "BUSY", "COMMAND", "TOKEN", "CRC", "OVERRUN", "RESET"};
    return (unsigned)r < 8u ? names[r] : "?";
}
static const char *sn(enum kui_loader_sd_result r) {
    static const char *const names[] = {"OK", "ARGUMENT", "NOT_READY", "TIMEOUT", "COMMAND", "TOKEN",
        "CRC", "CAPACITY", "RANGE", "UNSUPPORTED"};
    return (unsigned)r < 10u ? names[r] : "?";
}
/* The state after every call: what the scheduler and the lease test, then
 * every other field another program reads. The launch stage checks and
 * rewrites card and area[]; the read-ahead helper copies the rest into its
 * failure record (native_readahead_aux.c, snapshot_pre). */
static const uint8_t *moved_area[2]; /* set while the "moved region" check runs */
static const struct kui_loader_sd *moved_card;
static const char *area_name(const uint8_t *p, unsigned index) {
    const uint8_t *home = moved_area[index] ? moved_area[index] : index ? area1 : area0;
    return !p ? "none" : p == home ? "its area" : "WRONG";
}
static void where(void) {
    const struct kui_sci_stream_state *st = drv_stream();
    const struct kui_loader_sd *home = moved_card ? moved_card : &sd;
    say("    state=%u position=%u busy=%d healthy=%d", (unsigned)drv_state(), (unsigned)drv_position(),
        (int)kui_sci_stream_busy(), (int)kui_sci_sd_healthy());
    say("    others read: card=%s area=%s,%s fill=%u ready=%u,%u kept=%u ready_lba=%u,%u kept_lba=%u "
        "arrived=%u lost=%u,%u unrepaired=%u", !st->card ? "none" : st->card == home ? "the card" : "WRONG",
        area_name(st->area[0], 0), area_name(st->area[1], 1), (unsigned)st->fill, st->ready[0], st->ready[1],
        st->kept, (unsigned)st->ready_lba[0], (unsigned)st->ready_lba[1], (unsigned)st->kept_lba,
        (unsigned)st->arrived, st->lost[0], st->lost[1], st->unrepaired);
    if(st->state == 4u || (st->card && st->card != home)) ++failures; /* 4: the old engine's resume */
}

/* A fresh console: the port as a game leaves it, a card, an empty driver. */
static void fresh(void) {
    model_reset();
    m.areas[0] = area0; m.areas[1] = area1;
    memset(area0, 0xee, sizeof(area0)); memset(area1, 0xee, sizeof(area1));
    drv_clear();
#ifdef OLD_DRIVER
    m.lax_standby = true;
#endif
}
static enum kui_loader_sd_result claim(void) {
    enum kui_loader_sd_result r = kui_sci_sd_acquire();
    say("  acquire -> %s", sn(r));
    return r;
}
static enum kui_sci_stream_result open_(bool unknown) {
    memset(&sd, 0, sizeof(sd));
    sd.blocks = card.blocks; sd.high_capacity = card.high_capacity; sd.ready = true;
    sd.bus = *kui_sci_sd_bus();
    enum kui_sci_stream_result r = kui_sci_stream_open(&sd, area0, area1, unknown);
    say("  open%s -> %s", unknown ? " (card state unknown)" : "", rn(r));
    where();
    return r;
}
static void begin(const char *name, bool unknown) {
    say("== %s", name);
    (void)claim();
    (void)open_(unknown);
}
static enum kui_sci_stream_result fetch(uint32_t lba, uint32_t limit, bool polled) {
    enum kui_sci_stream_result r = kui_sci_stream_fetch(lba, limit, polled);
    say("  fetch %u%s -> %s", (unsigned)lba, polled ? " polled" : "", rn(r));
    where();
    return r;
}
static enum kui_sci_stream_result wait_(void) {
    enum kui_sci_stream_result r = kui_sci_stream_wait();
    say("  wait -> %s", rn(r));
    where();
    return r;
}
static enum kui_sci_stream_result poll_(bool interrupt) {
    enum kui_sci_stream_result r = kui_sci_stream_poll(interrupt);
    say("  poll%s -> %s", interrupt ? " (interrupt)" : "", rn(r));
    where();
    return r;
}
static bool good(const uint8_t *p, uint32_t lba) {
    for(unsigned i = 0; i < 512u; ++i) if(p[i] != data_at(lba, i)) return false;
    return true;
}
static enum kui_sci_stream_result take(uint32_t lba) {
    enum kui_sci_stream_result r = KUI_SCI_STREAM_RESET;
    const uint8_t *p = kui_sci_stream_take(lba, &r);
    const char *data = !p ? "no block" : good(p, lba) ? "data right" : "DATA WRONG";
    if(p && !good(p, lba)) ++failures;
    if((p != NULL) != (r == KUI_SCI_STREAM_OK)) ++failures;
    say("  take %u -> %s, %s, ready(%u)=%d", (unsigned)lba, rn(r), data, (unsigned)lba,
        (int)kui_sci_stream_ready(lba));
    return r;
}
static enum kui_sci_stream_result stop_(void) {
    enum kui_sci_stream_result r = kui_sci_stream_stop();
    say("  stop -> %s", rn(r));
    where();
    return r;
}
static void counters(void) {
    const struct kui_sci_stream_stats *s = kui_sci_stream_stats();
    say("  counters: blocks=%u polled=%u starts=%u kept=%u overruns=%u crc=%u token=%u foreign=%u "
        "repaired=%u ahead=%u deferred=%u", (unsigned)s->blocks, (unsigned)s->polled, (unsigned)s->starts,
        (unsigned)s->kept, (unsigned)s->overruns, (unsigned)s->crc_errors, (unsigned)s->token_errors,
        (unsigned)s->foreign, (unsigned)s->repaired, (unsigned)s->ahead, (unsigned)s->deferred);
}
static void port_now(const char *when) {
    bool stopped = m.stbcr & 1u;
    say("  port %s: STBCR=%02x SCR=%02x SMR=%02x BRR=%02x SCMR=%02x SPTR=%02x SSR=%02x PA7=%s cs=%s "
        "channel=%08x/%08x/%x/%x DMAOR=%x", when, m.stbcr, m.scr, m.smr, m.brr, m.scmr, m.sptr,
        stopped ? 0u : (unsigned)m.ssr, (m.pctra & 0xc000u) == 0x4000u ? "output" : "input",
        cs_high() ? "high" : "low", (unsigned)m.sar, (unsigned)m.dar, (unsigned)m.tcr, (unsigned)m.chcr,
        (unsigned)m.dmaor);
}
static void end(void) {
    counters();
    port_now("before release");
    kui_sci_sd_release();
    say("  release: healthy=%d fault=%d", (int)kui_sci_sd_healthy(), (int)drv_fault());
    port_now("after release");
    say("  card: CMD18=%u CMD12=%u CMD12-while-idle=%u clocks=%u streaming=%d", card.cmd18, card.cmd12,
        card.idle_cmd12, card.clocks, (int)(card.streaming || card.start_after_queue));
    say("  receptions=%u module-resets=%u purges=%u", m.dma_starts, m.module_resets, m.purges);
    say("  wire: %s", wire_text());
}

/* ------------------------------------------------ scenarios without a loss ---- */

static void sequential(const char *name, uint32_t nac, uint32_t nac_first, bool high_capacity) {
    fresh();
    card.nac = nac; card.nac_first = nac_first; card.high_capacity = high_capacity;
    begin(name, false);
    for(uint32_t lba = 10; lba < 16; ++lba) {
        (void)fetch(lba, LIMIT, false);
        (void)wait_();
        (void)take(lba);
    }
    (void)stop_();
    end();
}
static void pipelined(void) {
    fresh();
    begin("pipelined: the next block is fetched before this one is taken", false);
    (void)fetch(20, LIMIT, false); (void)wait_();
    for(uint32_t lba = 20; lba < 26; ++lba) {
        say("  ready(%u)=%d", (unsigned)lba, (int)kui_sci_stream_ready(lba));
        (void)fetch(lba + 1u, LIMIT, false);
        (void)take(lba);
        (void)take(lba);        /* a second request for the block just taken */
        (void)wait_();
    }
    (void)take(26);
    (void)take(25);             /* gone: its area was reused */
    (void)take(99);
    (void)stop_();
    (void)take(26);             /* a stop forgets every block */
    end();
}
static void random_access(void) {
    fresh();
    begin("random access: a change of address stops and restarts the stream", false);
    static const uint32_t order[] = {10, 500, 501, 10, 11, 11, 99999, 0};
    for(unsigned i = 0; i < sizeof(order) / sizeof(order[0]); ++i) {
        (void)fetch(order[i], LIMIT, false);
        (void)wait_();
        (void)take(order[i]);
    }
    (void)stop_();
    end();
}
static void polled(void) {
    fresh();
    begin("programmed bytes on request", false);
    (void)fetch(10, LIMIT, true); (void)take(10);
    (void)fetch(11, LIMIT, true);
    (void)fetch(12, LIMIT, false);
    (void)take(11);
    (void)wait_(); (void)take(12);
    (void)fetch(13, LIMIT, true); (void)fetch(14, LIMIT, true);
    (void)take(13); (void)take(14);
    (void)stop_();
    end();
}
static void busy_channel(void) {
    fresh();
    begin("channel 1 in use by the game: programmed bytes instead", false);
    m.chcr = 0x00005441u; m.tcr = 0x100u;
    (void)fetch(10, LIMIT, false); (void)take(10);
    say("  channel untouched: %08x/%08x/%x/%x", (unsigned)m.sar, (unsigned)m.dar, (unsigned)m.tcr,
        (unsigned)m.chcr);
    m.chcr = 0; m.tcr = 0x33u;
    (void)fetch(11, LIMIT, false); (void)wait_(); (void)take(11);
    m.dmaor = 0x8000u;          /* the controller switched off */
    (void)fetch(12, LIMIT, false); (void)take(12);
    m.dmaor = 0x8205u;          /* an address error flag standing */
    (void)fetch(13, LIMIT, false); (void)take(13);
    m.dmaor = 0x8201u;
    m.chcr = 0x00000002u;       /* a finished transfer nobody acknowledged */
    (void)fetch(14, LIMIT, false); (void)take(14);
    m.chcr = 0;
    (void)fetch(15, LIMIT, false); (void)wait_(); (void)take(15);
    (void)stop_();
    end();
}
static void bad_token(void) {
    fresh();
    card.bad_token_lba = 11; card.bad_token_count = 1;
    begin("a wrong data token", false);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take(10);
    (void)fetch(11, LIMIT, false);
    (void)take(11);
    (void)fetch(11, LIMIT, false); (void)wait_(); (void)take(11);
    (void)stop_();
    end();
}
static void token_limit(void) {
    fresh();
    card.nac_first = 40;
    begin("the token wait reaches its limit", false);
    (void)fetch(10, 8, false);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take(10);
    card.nac = 300;
    (void)fetch(11, 100, false);
    (void)fetch(11, LIMIT, true); (void)take(11);
    (void)stop_();
    end();
}
static void crc_error(void) {
    fresh();
    card.corrupt_lba = 11; card.corrupt_count = 1;
    begin("a block that fails its check", false);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take(10);
    (void)fetch(11, LIMIT, false); (void)wait_();
    (void)fetch(12, LIMIT, false);  /* the next one is already on its way */
    (void)take(11);
    (void)fetch(11, LIMIT, false);  /* busy: block 12 still arrives */
    (void)wait_();
    (void)fetch(11, LIMIT, false); (void)wait_(); (void)take(11);
    (void)fetch(12, LIMIT, false); (void)wait_(); (void)take(12);
    (void)stop_();
    end();
}
static void rejected(void) {
    fresh();
    card.blocks = 100;
    begin("CMD18 rejected by the card", false);
    (void)fetch(200, LIMIT, false);
    (void)fetch(50, LIMIT, false); (void)wait_(); (void)take(50);
    (void)stop_();
    end();
    fresh();
    card.mute = true;
    begin("a card that answers nothing", false);
    (void)fetch(10, LIMIT, false);
    (void)fetch(10, LIMIT, false);
    (void)stop_();
    end();
}
static void card_waits(void) {
    fresh();
    card.busy = 300;
    begin("a long busy time after CMD12", false);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take(10);
    (void)fetch(500, LIMIT, false); (void)wait_(); (void)take(500);
    (void)stop_();
    end();
    fresh();
    card.idle_wait = 77;
    begin("a card not idle when the stream starts", false);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take(10);
    (void)stop_();
    end();
    fresh();
    card.idle_wait = 60000;
    begin("a card not idle within the start limit", false);
    (void)fetch(10, LIMIT, false);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take(10);
    (void)stop_();
    end();
}
static void unknown_card(void) {
    fresh();
    begin("opened with the card's state unknown", true);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take(10);
    (void)stop_();
    end();
}
static void foreign(void) {
    fresh();
    begin("channel 1 reprogrammed by someone else during a reception", false);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take(10);
    (void)fetch(11, LIMIT, false);
    m.foreign_during_rx = true;
    (void)wait_();
    say("  channel left alone: %08x/%08x/%x/%x", (unsigned)m.sar, (unsigned)m.dar, (unsigned)m.tcr,
        (unsigned)m.chcr);
    (void)take(11);
    (void)fetch(11, LIMIT, false); (void)take(11);
    (void)take(10);             /* the block taken before the failure is still held */
    m.sar = 0x11111111u; m.dar = 0x22222222u; m.tcr = 0x33u; m.chcr = 0;
    (void)fetch(12, LIMIT, false); (void)wait_(); (void)take(12);
    (void)stop_();
    end();
}
static void stops(void) {
    fresh();
    begin("stop with a block in flight, stop twice, fetch while busy, poll", false);
    (void)stop_();
    (void)fetch(10, LIMIT, false);
    (void)fetch(11, LIMIT, false);
    (void)stop_();
    (void)take(10);
    (void)stop_();
    m.delay = 3;
    (void)fetch(10, LIMIT, false);
    (void)poll_(false); (void)poll_(true); (void)poll_(false); (void)poll_(false); (void)poll_(false);
    (void)take(10);
    (void)poll_(false);
    kui_sci_stream_discard();
    (void)take(10);
    (void)stop_();
    end();
}
static void reclaim(void) {
    fresh();
    begin("released and claimed again", false);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take(10);
    (void)stop_();
    counters();
    kui_sci_sd_release();
    port_now("after the first release");
    say("  acquire while released twice: %s", sn(kui_sci_sd_acquire()));
    say("  acquire while held: %s", sn(kui_sci_sd_acquire()));
    (void)open_(false);
    (void)fetch(11, LIMIT, false); (void)wait_(); (void)take(11);
    (void)stop_();
    end();
}
/* The port another user holds is refused and left exactly as found. */
static void refused(void) {
    static const struct { const char *name; uint8_t stbcr, scr, ssr; } cases[] = {
        {"running with its transmitter on", 0x02, 0x20, 0x84},
        {"running with its receiver on", 0x02, 0x10, 0x84},
        {"running with an unread byte", 0x02, 0x00, 0xc4},
        {"running with an error flag", 0x02, 0x00, 0xa4},
        {"running, idle, clock select bits set", 0x02, 0x03, 0x84},
        /* Not a state the console shows: it pins that a refusal comes before
         * every write, the wake included. */
        {"stopped but reading as busy", 0x03, 0x20, 0x84},
    };
    for(unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        fresh();
        m.stbcr = cases[i].stbcr; m.scr = cases[i].scr; m.ssr = cases[i].ssr;
        say("== claim refused or accepted: the port found %s", cases[i].name);
        enum kui_loader_sd_result r = claim();
        say("  healthy=%d fault=%d", (int)kui_sci_sd_healthy(), (int)drv_fault());
        /* The delivered bus claims at its slow rate with the port off; SCI3
         * claims straight into the fast setting. */
        if(r == KUI_LOADER_SD_OK)
            say("  [by design] claimed port: SCR=%02x SMR=%02x BRR=%02x", m.scr, m.smr, m.brr);
        else port_now("after the refused claim");
        if(r == KUI_LOADER_SD_OK) {
            kui_sci_sd_release();
            port_now("after release");
        }
        say("  wire: %s", wire_text());
    }
}

/* The pins another user drives, and a port that is not held. */
static void pins(void) {
    fresh();
    m.stbcr = 0x02u; m.sptr = 0x0au;
    begin("the port's clock and data pins are driven as port pins by someone else", false);
    end();
    fresh();
    begin("the serial pin register does not take the receive setting", false);
    (void)fetch(10, LIMIT, true); (void)take(10);
    m.sptr_stuck = true;
    (void)fetch(11, LIMIT, false);
    (void)fetch(11, LIMIT, false);
    m.sptr_stuck = false;
    (void)stop_();
    end();
    fresh();
    m.stbcr = 0x02u; m.scr = 0x20u;
    say("== the stream opened on a port that could not be claimed");
    (void)claim();
    (void)open_(false);
    (void)fetch(10, LIMIT, false);
    (void)stop_();
    end();
}
/* What other programs do to the stream's state between the reader's calls. */
static void others(void) {
    fresh();
    begin("the read-ahead helper and the reader's own code touch the stream's state", false);
    (void)fetch(40, LIMIT, false); (void)wait_(); (void)take(40);
    /* The helper's speculative block: a programmed read of the next block
     * with its own short token limit (256), taken at once. */
    (void)fetch(41, 256u, true); (void)take(41);
    /* Its seed: the block the game was given last, taken again. */
    (void)take(41);
    /* It gives a block up: it sets the state to 3 (lost) and sends nothing. */
    drv_stream()->state = 3u;
    say("  the helper abandons a block: state set to 3");
    where();
    (void)fetch(42, LIMIT, false); (void)wait_(); (void)take(42);
    /* Its seek: a stop while paused, then a read elsewhere. */
    (void)stop_();
    (void)fetch(90, LIMIT, false); (void)wait_(); (void)take(90);
    /* The stand-alone reader's foreground path latches the port fault itself. */
    drv_set_fault();
    say("  the reader's own code latches the port fault");
    (void)fetch(91, LIMIT, false);
    (void)stop_();
    end();
}
/* The launch stage's cold bind: it finds the stream closed or paused, copies
 * the reader's region to its final place and rewrites the three pointers the
 * stream keeps (native_session_cold_bind.inc). Reading must go on from the
 * new place and never touch the old one. */
static uint8_t moved0[KUI_SCI_STREAM_AREA_BYTES] __attribute__((aligned(32)));
static uint8_t moved1[KUI_SCI_STREAM_AREA_BYTES] __attribute__((aligned(32)));
static struct kui_loader_sd sd_moved;
static void moved(void) {
    fresh();
    begin("the launch stage moves the region and rewrites the stream's pointers", false);
    for(uint32_t lba = 60; lba < 63; ++lba) {
        (void)fetch(lba, LIMIT, false); (void)wait_(); (void)take(lba);
    }
    struct kui_sci_stream_state *st = drv_stream();
    bool admitted = st->state <= 1u && !drv_fault() && st->card == &sd && st->area[0] == area0 &&
        st->area[1] == area1 && !sd.bus.ctx;
    say("  the stage's admission of the region: %d", (int)admitted);
    memcpy(moved0, area0, sizeof(moved0)); memcpy(moved1, area1, sizeof(moved1));
    sd_moved = sd;
    st->card = &sd_moved; st->area[0] = moved0; st->area[1] = moved1;
    m.areas[0] = moved0; m.areas[1] = moved1;
    moved_area[0] = moved0; moved_area[1] = moved1; moved_card = &sd_moved;
    memset(area0, 0x55, sizeof(area0)); memset(area1, 0x55, sizeof(area1));
    memset(&sd, 0x55, sizeof(sd));
    say("  moved");
    where();
    (void)take(62); /* the block taken last is still held, at its new place */
    for(uint32_t lba = 63; lba < 67; ++lba) {
        (void)fetch(lba, LIMIT, false); (void)wait_(); (void)take(lba);
    }
    (void)fetch(200, LIMIT, true); (void)take(200);
    bool untouched = true;
    for(unsigned i = 0; i < sizeof(area0); ++i) if(area0[i] != 0x55u || area1[i] != 0x55u) untouched = false;
    say("  the old areas were left alone: %d", (int)untouched);
    if(!admitted || !untouched) ++failures;
    (void)stop_();
    end();
    moved_area[0] = moved_area[1] = NULL; moved_card = NULL;
}
/* A module that does not come back from its reset after a reception. Both
 * drivers report RESET with the channel given back and the card deselected.
 * The delivered engine leaves the fault flag clear and goes on using the
 * port; SCI3 latches the fault and clocks nothing more on this claim. After
 * a release and a fresh claim both refuse to open the stream: the pin
 * register still holds the reception's setting. */
static void failed_handback(void) {
    fresh();
    begin("a module that does not come back from its reset after a reception", false);
    (void)fetch(80, LIMIT, false);
    m.reset_dead = true;
    quiet = true;
    enum kui_sci_stream_result r = wait_();
    quiet = false;
    m.reset_dead = false;
    say("  wait -> %s; channel=%08x/%08x/%x/%x cs=%s SPTR=%02x", rn(r), (unsigned)m.sar, (unsigned)m.dar,
        (unsigned)m.tcr, (unsigned)m.chcr, cs_high() ? "high" : "low", m.sptr);
    say("  [by design] fault=%d healthy=%d", (int)drv_fault(), (int)kui_sci_sd_healthy());
    unsigned clocks = card.clocks;
    quiet = true;
    r = stop_();
    quiet = false;
    say("  [by design] stop -> %s, %u bytes clocked, fault=%d", rn(r), card.clocks - clocks, (int)drv_fault());
    kui_sci_sd_release();
    port_now("after release");
    (void)claim();
    quiet = true;
    r = open_(true);
    quiet = false;
    say("  open (card state unknown) -> %s; healthy=%d", rn(r), (int)kui_sci_sd_healthy());
    kui_sci_sd_release();
    port_now("at the end");
}
#if defined(LOAN_CHECK)
/* The save worker's use of a lent port: it drives the card itself, byte by
 * byte, through the table, and times its waits by the table's byte clock. */
static void loan(void) {
    fresh();
    begin("the port lent to the save worker between two reads", false);
    (void)fetch(10, LIMIT, false); (void)wait_(); (void)take(10);
    (void)stop_();
    const struct kui_loader_sd_bus *bus = &sd.bus;
    say("  table: begin=%d end=%d select=%d transfer=%d ticks=%d block=%d", bus->begin != NULL,
        bus->end != NULL, bus->select != NULL, bus->transfer != NULL, bus->ticks != NULL,
        bus->transfer_block != NULL);
    uint32_t before = bus->ticks(bus->ctx);
    static const uint8_t read[6] = {0x52, 0, 0, 0, 77, 0x01};
    uint32_t sum = 0; unsigned n = 0;
    bus->select(bus->ctx, true);
    (void)bus->transfer(bus->ctx, 0xff, false);
    for(unsigned i = 0; i < 6; ++i) (void)bus->transfer(bus->ctx, read[i], false);
    for(unsigned i = 0; i < 2u * 515u + 60u; ++i, ++n) sum = sum * 31u + bus->transfer(bus->ctx, 0xff, false);
    static const uint8_t stop[6] = {0x4c, 0, 0, 0, 0, 0x61};
    for(unsigned i = 0; i < 6; ++i) (void)bus->transfer(bus->ctx, stop[i], false);
    for(unsigned i = 0; i < 12; ++i, ++n) sum = sum * 31u + bus->transfer(bus->ctx, 0xff, false);
    bus->select(bus->ctx, false);
    (void)bus->transfer(bus->ctx, 0xff, false);
    say("  worker: %u bytes read, checksum %08x, byte clock advanced %u", n, (unsigned)sum,
        (unsigned)(bus->ticks(bus->ctx) - before));
    say("  healthy=%d faulted=%d", (int)kui_sci_sd_healthy(), (int)kui_sci_sd_faulted());
    (void)fetch(11, LIMIT, false); (void)wait_(); (void)take(11);
    (void)stop_();
    end();
    say("  faulted after release=%d", (int)kui_sci_sd_faulted());
    /* A port that does not come back as it was lent is reported. */
    fresh();
    begin("a release that cannot restore the port", false);
    m.wake_dead = false;
    m.stuck_brr = true;
    end();
    say("  faulted after release=%d", (int)kui_sci_sd_faulted());
}
#endif

/* ---------------------------------------------- what SCI3 does differently ---- */
#ifndef OLD_DRIVER
static unsigned checked;
static void pass(const char *name) { printf("ok   %s\n", name); ++checked; }

/* A byte lost at every position of a reception, with the channel taking the
 * held byte late, taking it in flight, or not at all. The block must come
 * back as an overrun, never as data; the blocks already received must stay
 * whole; the channel must be given back; and one reread must deliver it. */
static void loss_sweep(void) {
    unsigned cases = 0;
    quiet = true;
    for(unsigned mode = 0; mode < 3u; ++mode)
        for(unsigned at = 0; at <= 512u; ++at) {
            fresh();
            (void)claim(); (void)open_(false);
            CHECK(fetch(30, LIMIT, false) == KUI_SCI_STREAM_OK && wait_() == KUI_SCI_STREAM_OK, "block 30");
            CHECK(take(30) == KUI_SCI_STREAM_OK, "take 30");
            CHECK(fetch(31, LIMIT, false) == KUI_SCI_STREAM_OK && wait_() == KUI_SCI_STREAM_OK, "block 31");
            CHECK(fetch(32, LIMIT, false) == KUI_SCI_STREAM_OK, "fetch 32");
            m.loss_armed = true; m.loss_at = at;
            m.late_take = mode != 0; m.in_flight = mode == 2u;
            enum kui_sci_stream_result r = wait_();
            CHECK(r == KUI_SCI_STREAM_OVERRUN, "mode %u at %u: wait gave %s", mode, at, rn(r));
            CHECK(drv_state() == 3u, "mode %u at %u: state %u", mode, at, (unsigned)drv_state());
            CHECK(kui_sci_sd_healthy(), "mode %u at %u: port fault", mode, at);
            CHECK(m.sar == 0x11111111u && m.dar == 0x22222222u && m.tcr == 0x33u && m.chcr == 0,
                "mode %u at %u: channel not given back", mode, at);
            CHECK(m.scr == 0x30u && m.smr == 0x80u && m.brr == 0 && (m.ssr & 0xfcu) == 0x84u && cs_high(),
                "mode %u at %u: port not handed back", mode, at);
            CHECK(!kui_sci_stream_ready(32), "mode %u at %u: block 32 offered", mode, at);
            enum kui_sci_stream_result taken = KUI_SCI_STREAM_OK;
            CHECK(!kui_sci_stream_take(32, &taken) && taken == KUI_SCI_STREAM_PENDING,
                "mode %u at %u: block 32 published (%s)", mode, at, rn(taken));
            /* The block received before it is still there and still right. */
            CHECK(take(31) == KUI_SCI_STREAM_OK, "mode %u at %u: block 31 damaged", mode, at);
            const struct kui_sci_stream_stats *s = kui_sci_stream_stats();
            CHECK(s->overruns == 1u && s->blocks == 2u && !s->repaired && !s->ahead && !s->deferred &&
                !s->crc_errors, "mode %u at %u: counters", mode, at);
            unsigned cmd12 = card.cmd12, cmd18 = card.cmd18;
            CHECK(fetch(32, LIMIT, false) == KUI_SCI_STREAM_OK, "mode %u at %u: refetch", mode, at);
            CHECK(card.cmd12 == cmd12 + 1u && card.cmd18 == cmd18 + 1u, "mode %u at %u: restart", mode, at);
            CHECK(wait_() == KUI_SCI_STREAM_OK, "mode %u at %u: reread", mode, at);
            /* The reread went into the damaged block's area, not over block 31. */
            CHECK(take(31) == KUI_SCI_STREAM_OK, "mode %u at %u: block 31 lost to the reread", mode, at);
            CHECK(take(32) == KUI_SCI_STREAM_OK, "mode %u at %u: reread block", mode, at);
            CHECK(fetch(33, LIMIT, false) == KUI_SCI_STREAM_OK && wait_() == KUI_SCI_STREAM_OK &&
                take(33) == KUI_SCI_STREAM_OK, "mode %u at %u: next block", mode, at);
            CHECK(stop_() == KUI_SCI_STREAM_OK, "mode %u at %u: stop", mode, at);
            kui_sci_sd_release();
            CHECK(!drv_fault() && (m.stbcr & 1u), "mode %u at %u: release", mode, at);
            ++cases;
        }
    quiet = false;
    printf("     %u lost-byte cases (513 positions x 3 ways the channel can behave)\n", cases);
    pass("a lost byte at any position is an overrun, never data, and one reread delivers the block");
}
/* A second loss in the reread, and a loss while the stream is being stopped. */
static void loss_again(void) {
    quiet = true;
    fresh();
    (void)claim(); (void)open_(false);
    CHECK(fetch(40, LIMIT, false) == KUI_SCI_STREAM_OK, "fetch");
    m.loss_armed = true; m.loss_at = 100;
    CHECK(wait_() == KUI_SCI_STREAM_OVERRUN, "first loss");
    CHECK(fetch(40, LIMIT, false) == KUI_SCI_STREAM_OK, "refetch");
    m.loss_armed = true; m.loss_at = 400;
    CHECK(wait_() == KUI_SCI_STREAM_OVERRUN, "second loss");
    /* The scheduler's third try is by programmed bytes, which cannot overrun. */
    CHECK(fetch(40, LIMIT, true) == KUI_SCI_STREAM_OK && take(40) == KUI_SCI_STREAM_OK, "programmed reread");
    CHECK(kui_sci_stream_stats()->overruns == 2u && kui_sci_stream_stats()->polled == 1u, "counters");
    CHECK(fetch(41, LIMIT, false) == KUI_SCI_STREAM_OK, "fetch 41");
    m.loss_armed = true; m.loss_at = 7;
    enum kui_sci_stream_result r = stop_();
    CHECK(r == KUI_SCI_STREAM_OK && drv_state() == 0u, "stop over a damaged block: %s state %u", rn(r),
        (unsigned)drv_state());
    CHECK(!card.streaming && !card.start_after_queue, "card still streaming");
    kui_sci_sd_release();
    CHECK(!drv_fault(), "release");
    quiet = false;
    pass("two losses in a row end in a programmed reread; a stop over a damaged block still stops the card");
}
/* A receiver that never finishes is ended as an overrun, not waited for. */
static void stalled(void) {
    quiet = true;
    fresh();
    (void)claim(); (void)open_(false);
    CHECK(fetch(50, LIMIT, false) == KUI_SCI_STREAM_OK, "fetch");
    m.stall = true;
    enum kui_sci_stream_result r = wait_();
    CHECK(r == KUI_SCI_STREAM_OVERRUN, "stalled wait gave %s", rn(r));
    CHECK(kui_sci_sd_healthy() && m.chcr == 0 && m.sar == 0x11111111u, "port or channel after a stall");
    m.stall = false;
    CHECK(fetch(50, LIMIT, false) == KUI_SCI_STREAM_OK && wait_() == KUI_SCI_STREAM_OK &&
        take(50) == KUI_SCI_STREAM_OK, "reread after a stall");
    CHECK(stop_() == KUI_SCI_STREAM_OK, "stop");
    kui_sci_sd_release();
    quiet = false;
    pass("a stalled reception ends as an overrun after its poll ceiling and is read again");
}
/* A fault in a programmed byte latches, does no more I/O, and ends the read. */
static const struct { char op; uint32_t lba; } script[] = {
    {'f', 60}, {'w', 0}, {'t', 60}, {'f', 61}, {'w', 0}, {'t', 61}, {'f', 500}, {'w', 0}, {'t', 500},
    {'p', 501}, {'t', 501}, {'f', 502}, {'s', 0}
};
#define SCRIPT_OPS (sizeof(script) / sizeof(script[0]))
/* Runs the script; the index of the first step that reported RESET, or -1. */
static int run_script(void) {
    for(unsigned i = 0; i < SCRIPT_OPS; ++i) {
        enum kui_sci_stream_result r = KUI_SCI_STREAM_OK;
        switch(script[i].op) {
        case 'f': r = fetch(script[i].lba, LIMIT, false); break;
        case 'p': r = fetch(script[i].lba, LIMIT, true); break;
        case 'w': r = wait_(); break;
        case 't': r = take(script[i].lba); break;
        default: r = stop_(); break;
        }
        if(r == KUI_SCI_STREAM_RESET) return (int)i;
        CHECK(r == KUI_SCI_STREAM_OK, "script step %u gave %s", i, rn(r));
    }
    return -1;
}
#if !KUI_SCI3_REVIVE
static void byte_fault(void) {
    quiet = true;
    fresh();
    (void)claim(); (void)open_(false);
    m.programmed = 0;
    CHECK(run_script() < 0, "the script without a fault");
    const unsigned bytes = m.programmed;
    kui_sci_sd_release();
    for(unsigned at = 1; at <= bytes; ++at) {
        fresh();
        (void)claim(); (void)open_(false);
        m.programmed = 0; m.error_at = at;
        int step = run_script();
        CHECK(step >= 0 && !m.error_at && m.programmed == at, "byte %u: no RESET at the faulted byte "
            "(step %d, %u bytes clocked)", at, step, m.programmed);
        CHECK(!kui_sci_sd_healthy() && drv_fault(), "byte %u: fault not latched", at);
        CHECK(m.scr == 0, "byte %u: SCR left at %02x", at, m.scr);
        unsigned clocks = card.clocks, programmed = m.programmed;
        CHECK(fetch(60, LIMIT, false) == KUI_SCI_STREAM_RESET, "byte %u: fetch after a fault", at);
        CHECK(fetch(60, LIMIT, true) == KUI_SCI_STREAM_RESET, "byte %u: polled fetch after a fault", at);
        CHECK(stop_() == KUI_SCI_STREAM_RESET, "byte %u: stop after a fault", at);
        CHECK(card.clocks == clocks && m.programmed == programmed, "byte %u: bytes clocked after a fault", at);
        kui_sci_sd_release();
        CHECK((m.stbcr & 1u) && m.pctra == 0x000a03f0u && m.sar == 0x11111111u && m.chcr == 0,
            "byte %u: port or channel not given back", at);
        /* The scheduler opens the bus afresh: the card's state is unknown. */
        CHECK(kui_sci_sd_acquire() == KUI_LOADER_SD_OK && open_(true) == KUI_SCI_STREAM_OK, "byte %u: reopen", at);
        CHECK(fetch(60, LIMIT, false) == KUI_SCI_STREAM_OK && wait_() == KUI_SCI_STREAM_OK &&
            take(60) == KUI_SCI_STREAM_OK, "byte %u: read after reopening", at);
        CHECK(stop_() == KUI_SCI_STREAM_OK, "byte %u: stop", at);
        kui_sci_sd_release();
        CHECK(!drv_fault(), "byte %u: release", at);
    }
    quiet = false;
    printf("     %u programmed bytes, a framing error tried at each\n", bytes);
    pass("an error in any programmed byte latches the fault, clocks nothing more, and a fresh claim reads on");
}
/* A module that does not come out of its reset after a reception: the fault
 * is latched and nothing more is clocked. The pin register keeps the
 * reception's setting, as it does with the delivered engine (the compared
 * transcript shows both), so a later open is refused until the console is
 * reset. A module whose clock stays stopped is not touched again while the
 * port is held (the model stops the run if it is); the release is then the
 * delivered release, whose writes a stopped module ignores. */
static void handback(void) {
    quiet = true;
    for(unsigned dead = 0; dead < 2u; ++dead) {
        fresh();
        (void)claim(); (void)open_(false);
        CHECK(fetch(80, LIMIT, false) == KUI_SCI_STREAM_OK, "fetch");
        if(dead) m.wake_dead = true; else m.reset_dead = true;
        enum kui_sci_stream_result r = wait_();
        CHECK(r == KUI_SCI_STREAM_RESET && drv_fault() && !kui_sci_sd_healthy(), "case %u: dead reset gave %s", dead,
            rn(r));
        CHECK(!dead || (m.stbcr & 1u), "the clock restarted");
        CHECK(m.sar == 0x11111111u && m.chcr == 0, "case %u: channel not given back", dead);
        CHECK(cs_high(), "case %u: card left selected", dead);
        unsigned clocks = card.clocks;
        CHECK(fetch(80, LIMIT, false) == KUI_SCI_STREAM_RESET && fetch(80, LIMIT, true) == KUI_SCI_STREAM_RESET &&
            stop_() == KUI_SCI_STREAM_RESET && card.clocks == clocks, "case %u: calls after a failed hand-back", dead);
        m.lax_standby = dead != 0;
        kui_sci_sd_release();
        m.lax_standby = false;
        CHECK(drv_fault() && (m.stbcr & 1u) && m.pctra == 0x000a03f0u, "case %u: release", dead);
        m.reset_dead = false; m.wake_dead = false;
        CHECK(kui_sci_sd_acquire() == KUI_LOADER_SD_OK && !drv_fault(), "case %u: the next claim", dead);
        CHECK(open_(true) == KUI_SCI_STREAM_RESET && card.clocks == clocks, "case %u: the next open", dead);
        kui_sci_sd_release();
    }
    quiet = false;
    pass("a module that does not come back from its reset latches the fault; nothing is clocked or touched until release");
}
#else
/* Revival: a faulted port is put through the module reset and the fast
 * setting again, at most three times between two good blocks. */
static void revival(void) {
    quiet = true;
    fresh();
    (void)claim(); (void)open_(false);
    m.programmed = 0;
    CHECK(run_script() < 0, "the script without a fault");
    const unsigned bytes = m.programmed;
    kui_sci_sd_release();
    for(unsigned at = 1; at <= bytes; ++at) {
        fresh();
        (void)claim(); (void)open_(false);
        m.programmed = 0; m.error_at = at;
        unsigned overruns = 0;
        for(unsigned i = 0; i < SCRIPT_OPS; ++i) {
            enum kui_sci_stream_result r = KUI_SCI_STREAM_OK;
            for(unsigned tries = 0; tries < 3u; ++tries) {
                switch(script[i].op) {
                case 'f': r = fetch(script[i].lba, LIMIT, false); break;
                case 'p': r = fetch(script[i].lba, LIMIT, true); break;
                case 'w': r = wait_(); break;
                case 't': r = take(script[i].lba); break;
                default: r = stop_(); break;
                }
                if(r != KUI_SCI_STREAM_OVERRUN) break;
                ++overruns;
                CHECK(kui_sci_sd_healthy() && cs_high() && drv_state() == 3u, "byte %u: not revived", at);
            }
            CHECK(r == KUI_SCI_STREAM_OK, "byte %u: step %u gave %s", at, i, rn(r));
        }
        CHECK(overruns == 1u && kui_sci_stream_stats()->repaired == 1u, "byte %u: %u revivals", at, overruns);
        kui_sci_sd_release();
        CHECK(!drv_fault() && (m.stbcr & 1u), "byte %u: release", at);
    }
    /* Four faults with no good block between them: the fourth ends the read. */
    fresh();
    (void)claim(); (void)open_(false);
    for(unsigned n = 0; n < 4u; ++n) {
        m.programmed = 0; m.error_at = 1;
        enum kui_sci_stream_result r = fetch(90, LIMIT, false);
        CHECK(r == (n < 3u ? KUI_SCI_STREAM_OVERRUN : KUI_SCI_STREAM_RESET), "fault %u gave %s", n, rn(r));
    }
    CHECK(!kui_sci_sd_healthy() && kui_sci_stream_stats()->repaired == 3u, "revival limit");
    kui_sci_sd_release();
    /* A good block gives the three tries back. */
    fresh();
    (void)claim(); (void)open_(false);
    for(unsigned round = 0; round < 3u; ++round) {
        for(unsigned n = 0; n < 3u; ++n) {
            m.programmed = 0; m.error_at = 1;
            CHECK(fetch(90 + round, LIMIT, false) == KUI_SCI_STREAM_OVERRUN, "round %u fault %u", round, n);
        }
        m.error_at = 0;
        CHECK(fetch(90 + round, LIMIT, false) == KUI_SCI_STREAM_OK && wait_() == KUI_SCI_STREAM_OK &&
            take(90 + round) == KUI_SCI_STREAM_OK, "round %u: good block", round);
    }
    CHECK(kui_sci_stream_stats()->repaired == 9u, "revivals counted");
    /* A module that will not reset cannot be revived. */
    m.reset_dead = true;
    m.programmed = 0; m.error_at = 2;
    CHECK(fetch(200, LIMIT, false) == KUI_SCI_STREAM_RESET && !kui_sci_sd_healthy(), "dead module revived");
    m.reset_dead = false;
    kui_sci_sd_release();
    /* Nor one whose clock stays stopped, which is then left untouched. */
    fresh();
    (void)claim(); (void)open_(false);
    CHECK(fetch(80, LIMIT, false) == KUI_SCI_STREAM_OK, "fetch");
    m.wake_dead = true;
    CHECK(wait_() == KUI_SCI_STREAM_RESET && drv_fault() && (m.stbcr & 1u), "a clock that stays stopped");
    CHECK(fetch(80, LIMIT, false) == KUI_SCI_STREAM_RESET && stop_() == KUI_SCI_STREAM_RESET, "calls after it");
    CHECK(kui_sci_stream_stats()->repaired == 0u, "a stopped module counted as revived");
    m.lax_standby = true;
    kui_sci_sd_release();
    m.lax_standby = false;
    CHECK(drv_fault() && (m.stbcr & 1u) && m.pctra == 0x000a03f0u, "release of a stopped module");
    m.wake_dead = false;
    quiet = false;
    printf("     %u programmed bytes, a framing error tried at each\n", bytes);
    pass("revival: one fault costs one reread, three in a row are allowed, the fourth ends the read");
}
#endif
/* The claim: wake first, refuse without a trace, verify, fail safe. */
static void claims(void) {
    quiet = true;
    /* The module never wakes: it reads its reset values and ignores writes,
     * the fast setting is seen not to have taken, and the claim is undone. */
    fresh();
    m.wake_dead = true; m.lax_standby = true;
    CHECK(kui_sci_sd_acquire() == KUI_LOADER_SD_TIMEOUT, "dead wake");
    CHECK(drv_fault() && !kui_sci_sd_healthy() && (m.stbcr & 1u), "dead wake state");
    CHECK(m.pctra == 0x000a03f0u && cs_high(), "dead wake left the pin changed");
    /* The port does not take the fast setting. */
    fresh();
    m.sptr_stuck = false;
    (void)claim();
    kui_sci_sd_release();
    CHECK(m.stbcr == 0x03u && m.scr == 0 && m.smr == 0 && m.brr == 0xffu && m.pctra == 0x000a03f0u,
        "claim and release changed the port");
    /* A second claim while held is refused and changes nothing. */
    fresh();
    (void)claim();
    CHECK(kui_sci_sd_acquire() == KUI_LOADER_SD_NOT_READY && kui_sci_sd_healthy(), "claim while held");
    kui_sci_sd_release();
    kui_sci_sd_release();
    CHECK(m.stbcr == 0x03u, "double release");
    /* A running, idle port with settings of its own gets them back. */
    fresh();
    m.stbcr = 0x02u; m.scr = 0x01u; m.smr = 0x03u; m.brr = 0x40u; m.scmr = 0x08u; m.sptr = 0x40u;
    m.pctra = 0x000a43f0u; m.latch = false; /* PA7 an output, driven low */
    CHECK(kui_sci_sd_acquire() == KUI_LOADER_SD_OK, "claim of a configured port");
    CHECK(cs_high(), "card selected by the claim");
    (void)open_(false);
    kui_sci_sd_release();
    CHECK(m.stbcr == 0x02u && m.scr == 0x01u && m.smr == 0x03u && m.brr == 0x40u && m.scmr == 0x08u &&
        m.sptr == 0x40u && m.pctra == 0x000a43f0u && !m.latch, "a configured port not restored");
    quiet = false;
    pass("a claim that cannot take the fast setting hands the port back, a held port is not claimed twice, and release restores every setting");
}
/* The receive areas hold wire-order bytes whichever way they were filled,
 * and the two ways give the same block. */
static void both_ways(void) {
    quiet = true;
    fresh();
    (void)claim(); (void)open_(false);
    CHECK(fetch(70, LIMIT, false) == KUI_SCI_STREAM_OK && wait_() == KUI_SCI_STREAM_OK, "by channel");
    uint8_t by_channel[512] = {0};
    enum kui_sci_stream_result r;
    const uint8_t *p = kui_sci_stream_take(70, &r);
    CHECK(p && r == KUI_SCI_STREAM_OK, "take");
    if(p) memcpy(by_channel, p, 512);
    CHECK(stop_() == KUI_SCI_STREAM_OK, "stop");
    CHECK(fetch(70, LIMIT, true) == KUI_SCI_STREAM_OK, "by programmed bytes");
    p = kui_sci_stream_take(70, &r);
    CHECK(p && r == KUI_SCI_STREAM_OK && !memcmp(p, by_channel, 512) && good(p, 70), "the two ways differ");
    CHECK(stop_() == KUI_SCI_STREAM_OK, "stop");
    kui_sci_sd_release();
    quiet = false;
    pass("a block read by the channel and by programmed bytes is the same 512 bytes");
}
#if KUI_SCI3_SLICE
/* Sliced waits: any budget gives the same blocks and the same card bytes as
 * no budget at all, and the card is never left selected between visits. */
static char *reference;
static void sliced_run(uint32_t budget, bool record) {
    fresh();
    card.nac_first = 700; card.nac = 9; card.busy = 500; card.idle_wait = 300;
    (void)claim(); (void)open_(false);
    static const uint32_t order[] = {10, 11, 400, 401, 10};
    unsigned visits = 0;
    for(unsigned i = 0; i < sizeof(order) / sizeof(order[0]); ++i) {
        for(;;) {
            kui_sci3_budget(budget);
            enum kui_sci_stream_result r = fetch(order[i], LIMIT, false);
            ++visits;
            if(r == KUI_SCI_STREAM_PENDING) {
                CHECK(cs_high(), "budget %u: card left selected between visits", (unsigned)budget);
                CHECK(drv_state() > 1u, "budget %u: a waiting stream looks idle", (unsigned)budget);
                continue;
            }
            CHECK(r == KUI_SCI_STREAM_OK, "budget %u: fetch %s", (unsigned)budget, rn(r));
            break;
        }
        kui_sci3_budget(0);
        CHECK(wait_() == KUI_SCI_STREAM_OK && take(order[i]) == KUI_SCI_STREAM_OK, "budget %u: block", (unsigned)budget);
    }
    kui_sci3_budget(budget);
    CHECK(stop_() == KUI_SCI_STREAM_OK, "budget %u: stop", (unsigned)budget);
    kui_sci3_budget(0);
    kui_sci_sd_release();
    /* The record with chip-select edges and idle bytes between visits taken
     * out: what the card saw while selected. */
    const char *text = wire_text();
    size_t n = strlen(text);
    char *seen = malloc(2 * n + 64);
    unsigned ff = 0; size_t used = 0;
    assert(seen);
    for(const char *q = text; *q;) {
        const char *e = strchr(q, ' ');
        size_t len = (size_t)(e - q);
        if(len >= 2 && q[0] == 'f' && q[1] == 'f' && (len == 2 || q[2] == '*')) ff += len == 2 ? 1u : (unsigned)atoi(q + 3);
        else if(!(len == 1 && (q[0] == 'v' || q[0] == '^'))) {
            used += (size_t)sprintf(seen + used, "ff*%u ", ff); ff = 0;
            memcpy(seen + used, q, len + 1); used += len + 1;
        }
        q = e + 1;
    }
    used += (size_t)sprintf(seen + used, "ff*%u", ff);
    (void)visits;
    if(record) reference = seen;
    else {
        CHECK(!strcmp(seen, reference), "budget %u: the card saw other bytes", (unsigned)budget);
        free(seen);
    }
}
static void sliced(void) {
    quiet = true;
    sliced_run(0, true);
    static const uint32_t budgets[] = {1, 2, 3, 7, 64, 256, 299, 300, 301, 499, 500, 501, 699, 700, 701, 5000};
    for(unsigned i = 0; i < sizeof(budgets) / sizeof(budgets[0]); ++i) sliced_run(budgets[i], false);
    quiet = false;
    pass("sliced waits: every budget from one byte up gives the same blocks and the same bytes on the card");
}
#endif
#endif

int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "same";
    if(!strcmp(mode, "same")) {
        sequential("sequential blocks, one gap byte between them", 1, 40, true);
        sequential("sequential blocks, two gap bytes", 2, 40, true);
        sequential("sequential blocks, eight gap bytes", 8, 1, true);
        sequential("sequential blocks, a long first wait", 3, 5000, true);
        sequential("sequential blocks, no gap byte at all", 0, 40, true);
        sequential("sequential blocks, token at once", 1, 0, true);
        sequential("a standard-capacity card (byte addresses)", 1, 40, false);
        pipelined();
        random_access();
        polled();
        busy_channel();
        bad_token();
        token_limit();
        crc_error();
        rejected();
        card_waits();
        unknown_card();
        foreign();
        stops();
        reclaim();
        refused();
        pins();
        others();
        moved();
        failed_handback();
#if defined(LOAN_CHECK)
        loan();
#endif
    }
#ifndef OLD_DRIVER
    else if(!strcmp(mode, "own")) {
        loss_sweep();
        loss_again();
        stalled();
#if KUI_SCI3_REVIVE
        revival();
#else
        byte_fault();
        handback();
#endif
        claims();
        both_ways();
#if KUI_SCI3_SLICE
        sliced();
#endif
        printf("%u checks passed, %u failures\n", checked, failures);
    }
#endif
    else {
        fprintf(stderr, "usage: %s same|own\n", argv[0]);
        return 2;
    }
    if(failures) fprintf(stderr, "%u FAILURES\n", failures);
    return failures ? 1 : 0;
}
