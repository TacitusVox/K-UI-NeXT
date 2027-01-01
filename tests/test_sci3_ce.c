/* SPDX-License-Identifier: GPL-3.0-only */
/* Host check of SCI3's Windows CE form against the delivered CE engine. A
 * host test on a model, not a console result. docs/wince-sci3.md.
 *
 * Built twice on one model (sci3_model.h, with MODEL_SLOW_RECEIVE): with SCI3
 * (sci3.c, SCI3_HOST) and with the delivered sci_stream.c and sci_sd_bus.c
 * (OLD_DRIVER), both with the CD music modules' reader flags. "same" prints
 * every call of every scenario: its result, the stream's fields, all 21
 * counters, the port, the card's command counts and the bytes the card saw,
 * a reception at 6.25 MHz marked. tests/sci3_cdda_compare.py compares the two
 * transcripts. A line "## resume" (the old engine only, when it takes a
 * mid-block loss up again) ends the comparison of its scenario: SCI3 ends
 * that reception as an overrun, which "own" checks. One more difference is
 * made up for in take(): SCI3 forgets a block whose check failed. */
#define MODEL_SLOW_RECEIVE 1
#include "sci3_model.h"
#include "sci_sd_bus.h"
#include <stdarg.h>

#define LIMIT 65536u /* the scheduler's TOKEN_LIMIT */

static uint8_t area0[KUI_SCI_STREAM_AREA_BYTES] __attribute__((aligned(32)));
static uint8_t area1[KUI_SCI_STREAM_AREA_BYTES] __attribute__((aligned(32)));
static struct kui_loader_sd sd;
static unsigned failures;

#ifdef OLD_DRIVER
#include "retail_async.h"
struct kui_retail_async_region kui_retail_async_region __attribute__((aligned(32)));
static struct kui_sci_stream_state *S(void) { return &kui_retail_async_region.shared.stream; }
static struct kui_sci_sd_port *P(void) { return &kui_retail_async_region.shared.port; }
static void drv_clear(void) { memset(&kui_retail_async_region, 0, sizeof(kui_retail_async_region)); }
#else
void sci3_host_clear(void);
extern struct kui_sci_stream_state sci3_host_stream;
extern struct kui_sci_sd_port sci3_host_port;
static struct kui_sci_stream_state *S(void) { return &sci3_host_stream; }
static struct kui_sci_sd_port *P(void) { return &sci3_host_port; }
static void drv_clear(void) { sci3_host_clear(); }
#endif

static bool resumed;
static void say(const char *format, ...) {
#ifdef OLD_DRIVER
    /* Before the result of the call that did it: a repair can end inside. */
    if(!resumed && (S()->lost[0] || S()->lost[1])) { resumed = true; puts("## resume"); }
#endif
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
static void after(void) {
    const struct kui_sci_stream_state *s = S();
    const uint32_t *c = (const uint32_t *)(const void *)&s->stats;
    _Static_assert(sizeof(s->stats) == 21u * 4u, "the CE counters");
    say("    st=%u pos=%u limit=%u used=%u budget=%u bounded=%u polled=%u slow=%02x adapt=%02x pending=%d,%d",
        (unsigned)s->state, (unsigned)s->position, (unsigned)s->token_limit, (unsigned)s->token_used,
        (unsigned)s->token_budget, s->token_bounded, s->token_polled, s->slow, s->slow_adapt,
        kui_sci_stream_token_pending(), kui_sci_stream_slow_pending());
    say("    ready=%u,%u kept=%u arrived=%u fill=%u rlba=%u,%u klba=%u sptr=%02x saved=%08x,%08x,%08x,%08x",
        s->ready[0], s->ready[1], s->kept, (unsigned)s->arrived, (unsigned)s->fill, (unsigned)s->ready_lba[0],
        (unsigned)s->ready_lba[1], (unsigned)s->kept_lba, s->sptr, (unsigned)s->saved[0], (unsigned)s->saved[1],
        (unsigned)s->saved[2], (unsigned)s->saved[3]);
    char line[400]; size_t n = 0;
    for(unsigned i = 0; i < 21u; ++i) n += (size_t)snprintf(line + n, sizeof(line) - n, " %u", (unsigned)c[i]);
    say("    counters%s", line);
    say("    port fault=%d SCR=%02x BRR=%02x SMR=%02x SPTR=%02x cs=%s channel=%08x,%08x,%x,%x card CMD18=%u CMD12=%u",
        (int)P()->fault, m.scr, m.brr, m.smr, m.sptr, cs_high() ? "high" : "low", (unsigned)m.sar, (unsigned)m.dar,
        (unsigned)m.tcr, (unsigned)m.chcr, card.cmd18, card.cmd12);
    say("    wire %s", wire_text());
    wire_reset();
}
#if KUI_CE_FAST_CHECK && KUI_WCE_PROBE
static unsigned lives;
#endif
static void fresh(void) {
    model_reset();
    m.areas[0] = area0; m.areas[1] = area1;
#if KUI_CE_FAST_CHECK && KUI_WCE_PROBE
    /* The measuring module: every other life begins as Windows CE's own start
     * does, a byte at a time, and gets its tables on the way (life). */
    static uint16_t room[512];
    if(!(++lives & 1u)) kui_sci_stream_fast_room(room);
#endif
    memset(area0, 0xee, sizeof(area0)); memset(area1, 0xee, sizeof(area1));
    drv_clear();
    resumed = false;
#ifdef OLD_DRIVER
    m.lax_standby = true;
#endif
    assert(kui_sci_sd_acquire() == KUI_LOADER_SD_OK);
    memset(&sd, 0, sizeof(sd));
    sd.blocks = card.blocks; sd.high_capacity = card.high_capacity; sd.ready = true;
    sd.bus = *kui_sci_sd_bus();
}
static void open_(void) {
    sd.high_capacity = card.high_capacity;
    say("  open -> %s", rn(kui_sci_stream_open(&sd, area0, area1, false)));
    wire_reset(); /* the claim and the first idle byte are test_sci3_stream.c's */
    after();
}
static enum kui_sci_stream_result fetch(uint32_t lba, uint32_t limit, bool polled) {
    enum kui_sci_stream_result r = kui_sci_stream_fetch(lba, limit, polled);
    say("  fetch %u limit %u%s -> %s", (unsigned)lba, (unsigned)limit, polled ? " polled" : "", rn(r));
    after();
    return r;
}
static enum kui_sci_stream_result poll_(bool interrupt) {
    enum kui_sci_stream_result r = kui_sci_stream_poll(interrupt);
    say("  poll %d -> %s", interrupt, rn(r));
    after();
    return r;
}
static enum kui_sci_stream_result wait_(void) {
    enum kui_sci_stream_result r = kui_sci_stream_wait();
    say("  wait -> %s", rn(r));
    after();
    return r;
}
static enum kui_sci_stream_result take(uint32_t lba) {
    enum kui_sci_stream_result r = KUI_SCI_STREAM_OK;
    const uint8_t *p = kui_sci_stream_take(lba, &r);
#ifdef OLD_DRIVER
    /* SCI3's Windows CE form forgets a block that failed its check. The
     * delivered engine keeps it as arrived; from there on it gets the same. */
    if(!p && r == KUI_SCI_STREAM_CRC && S()->arrived == lba + 1u) S()->arrived = 0;
#endif
    if(p) for(unsigned i = 0; i < 512u; ++i) CHECK(p[i] == data_at(lba, i), "block %u byte %u", (unsigned)lba, i);
    say("  take %u -> %s%s", (unsigned)lba, rn(r), p ? " data" : "");
    after();
    return r;
}

static uint32_t rng;
static uint32_t rnd(uint32_t n) {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng % n;
}
/* One reader's life: sequential and random fetches, bounded and whole token
 * waits, takes, stops, the channel in the game's hands, card faults, lost
 * bytes. A lost byte sits at the CRC (512) in seven seeds of eight, so that
 * both engines end the reception as an overrun and the slow window's rules
 * are compared; in the eighth it may sit anywhere. */
static void life(uint32_t seed) {
    static const uint32_t gaps[] = {0, 1, 1, 2, 8, 255, 256, 257, 700};
    static const uint32_t firsts[] = {0, 1, 40, 255, 256, 600, 2000};
    printf("~~ life seed %u\n", (unsigned)seed);
    rng = seed * 2654435761u + 1u;
    fresh();
    card.nac = gaps[rnd(9)]; card.nac_first = firsts[rnd(7)]; card.busy = rnd(300);
    card.high_capacity = rnd(4) != 0;
    m.delay = rnd(4);
    const bool anywhere = !(seed & 7u), noisy = rnd(2);
    open_();
    uint32_t next = 100u + rnd(5000);
    for(unsigned op = 0; op < 90u; ++op) {
        switch(rnd(16)) {
        case 0: {
            bool bounded = rnd(3) != 0;
            kui_sci_stream_token_budget(bounded);
            say("  budget %d", bounded);
            after();
            break;
        }
        case 1: next = 100u + rnd(5000); break;
        case 2: (void)poll_(rnd(2)); break;
        case 3: if(!rnd(3)) { kui_sci_stream_discard(); say("  discard"); after(); } break;
        case 4:
            if(!rnd(3)) { say("  stop -> %s", rn(kui_sci_stream_stop())); after(); }
            break;
        case 5: m.loss_armed = noisy; m.loss_at = anywhere ? rnd(514) : 512u; break;
        case 6: if(!rnd(4)) { card.corrupt_lba = next; card.corrupt_count = 1; } break;
        case 7: if(!rnd(4)) { card.bad_token_lba = next; card.bad_token_count = 1; } break;
        case 8: /* the game's own channel 1 transfer, or its end */
            if(!m.rx && !rnd(3)) m.chcr = m.chcr ? 0 : 0x1001u;
            break;
        case 9: if(!rnd(8)) m.foreign_during_rx = true; break;
        default: {
            enum kui_sci_stream_result r = fetch(next, rnd(6) ? LIMIT : 300u, !rnd(8));
            for(unsigned n = 0; r == KUI_SCI_STREAM_PENDING && n < 40u; ++n) {
                kui_sci_stream_token_budget(rnd(4) != 0);
                r = fetch(next, LIMIT, rnd(2));
            }
            if(r == KUI_SCI_STREAM_BUSY || kui_sci_stream_busy()) {
                r = rnd(2) ? wait_() : poll_(true);
                for(unsigned n = 0; r == KUI_SCI_STREAM_PENDING && n < 20u; ++n) r = poll_(rnd(2));
            }
            if(r == KUI_SCI_STREAM_OK && take(next) == KUI_SCI_STREAM_OK) {
                if(!rnd(4)) (void)take(next); /* the kept block */
                ++next;
            }
        }
        }
        if(m.sar == 0x0c300000u) { m.sar = 0x11111111u; m.chcr = 0; } /* the other program is done */
        if(resumed) return;
    }
}

#ifndef OLD_DRIVER
/* A byte lost at every position, with the three ways the held byte can end:
 * the reception ends as an overrun, nothing of it can be taken, the port and
 * the channel are back, the next reception runs at 6.25 MHz and is right. */
static void loss_everywhere(void) {
    unsigned swept = 0;
    for(unsigned late = 0; late < 3u; ++late) for(unsigned at = 0; at < 514u; ++at) {
        fresh();
        m.late_take = late != 0; m.in_flight = late == 2u;
        assert(kui_sci_stream_open(&sd, area0, area1, false) == KUI_SCI_STREAM_OK);
        kui_sci_stream_token_budget(false);
        CHECK(kui_sci_stream_fetch(700, LIMIT, false) == KUI_SCI_STREAM_OK, "at %u", at);
        m.loss_armed = true; m.loss_at = at;
        enum kui_sci_stream_result r = kui_sci_stream_wait();
        const bool complete = at == 513u; /* the 514th waits in RDR as it should */
        CHECK(r == (complete ? KUI_SCI_STREAM_OK : KUI_SCI_STREAM_OVERRUN), "at %u late %u: %s", at, late, rn(r));
        CHECK(!kui_sci_stream_busy() && cs_high() && m.brr == 0 && m.scr == 0x30u && m.sptr == S()->sptr, "at %u", at);
        CHECK(m.sar == 0x11111111u && m.dar == 0x22222222u && m.tcr == 0x33u && !m.chcr, "at %u", at);
        if(!complete) {
            CHECK(!kui_sci_stream_take(700, &r) && r == KUI_SCI_STREAM_PENDING, "at %u", at);
            CHECK(kui_sci_stream_slow_pending() && !S()->stats.repaired, "at %u", at);
            CHECK(kui_sci_stream_fetch(700, LIMIT, false) == KUI_SCI_STREAM_OK && m.rx_brr == 1u, "at %u", at);
            CHECK(kui_sci_stream_wait() == KUI_SCI_STREAM_OK && m.brr == 0, "at %u", at);
        }
        const uint8_t *p = kui_sci_stream_take(700, &r);
        CHECK(p != NULL, "at %u: %s", at, rn(r));
        if(p) for(unsigned i = 0; i < 512u; ++i) CHECK(p[i] == data_at(700, i), "at %u byte %u", at, i);
        ++swept;
    }
    printf("%s a byte lost at each of 514 positions, 3 ways to end the held byte: %u receptions\n",
        failures ? "BAD" : "ok ", swept);
}
static void slow_twice(void) {
    fresh();
    assert(kui_sci_stream_open(&sd, area0, area1, false) == KUI_SCI_STREAM_OK);
    kui_sci_stream_token_budget(false);
    for(unsigned n = 0; n < 2u; ++n) {
        CHECK(kui_sci_stream_fetch(900, LIMIT, false) == KUI_SCI_STREAM_OK && m.rx_brr == n, "try %u", n);
        m.loss_armed = true; m.loss_at = 200u;
        CHECK(kui_sci_stream_wait() == KUI_SCI_STREAM_OVERRUN, "try %u", n);
    }
    CHECK(!kui_sci_stream_slow_pending() && S()->stats.slow_overruns == 1u && S()->stats.overruns == 2u, "window");
    CHECK(kui_sci_stream_fetch(900, LIMIT, true) == KUI_SCI_STREAM_OK && !kui_sci_stream_busy(), "polled refetch");
    enum kui_sci_stream_result r;
    const uint8_t *p = kui_sci_stream_take(900, &r);
    CHECK(p != NULL, "polled take");
    if(p) for(unsigned i = 0; i < 512u; ++i) CHECK(p[i] == data_at(900, i), "byte %u", i);
    printf("%s an overrun at 6.25 MHz ends the window; the programmed refetch is right\n", failures ? "BAD" : "ok ");
}
#endif

#if !defined(OLD_DRIVER) && KUI_CE_FAST_CHECK
/* The faster check: a bit changed anywhere in a block or its CRC is found, in
 * a reception and in a block read by program; and a receiver that ignores the
 * asked bit order gets no block through, while programmed bytes still do. */
static void fast_check_own(void) {
    unsigned found = 0;
    for(unsigned polled = 0; polled < 2u; ++polled) for(unsigned bit = 0; bit < 514u * 8u; bit += 1u + bit % 3u) {
        fresh();
        assert(kui_sci_stream_open(&sd, area0, area1, false) == KUI_SCI_STREAM_OK);
        kui_sci_stream_token_budget(false);
        enum kui_sci_stream_result r;
        CHECK(kui_sci_stream_fetch(700, LIMIT, polled) == KUI_SCI_STREAM_OK, "bit %u", bit);
        CHECK(kui_sci_stream_wait() == KUI_SCI_STREAM_OK, "bit %u", bit);
        struct kui_sci_stream_state *s = S();
        if(bit / 8u < 513u) s->area[s->fill][bit / 8u] ^= (uint8_t)(1u << bit % 8u);
        else s->rdr[s->fill] ^= (uint8_t)(1u << bit % 8u);
        CHECK(!kui_sci_stream_take(700, &r) && r == KUI_SCI_STREAM_CRC, "polled %u bit %u: %s", polled, bit, rn(r));
        ++found;
    }
    fresh();
    m.sdir_ignored = true;
    assert(kui_sci_stream_open(&sd, area0, area1, false) == KUI_SCI_STREAM_OK);
    kui_sci_stream_token_budget(false);
    for(uint32_t lba = 700; lba < 900u; ++lba) {
        enum kui_sci_stream_result r;
        CHECK(kui_sci_stream_fetch(lba, LIMIT, false) == KUI_SCI_STREAM_OK, "ignored %u", (unsigned)lba);
        CHECK(kui_sci_stream_wait() == KUI_SCI_STREAM_OK, "ignored %u", (unsigned)lba);
        CHECK(!kui_sci_stream_take(lba, &r) && r == KUI_SCI_STREAM_CRC, "ignored %u: %s", (unsigned)lba, rn(r));
        CHECK(kui_sci_stream_fetch(lba, LIMIT, true) == KUI_SCI_STREAM_OK, "programmed %u", (unsigned)lba);
        const uint8_t *p = kui_sci_stream_take(lba, &r);
        CHECK(p != NULL, "programmed %u", (unsigned)lba);
        if(p) for(unsigned i = 0; i < 512u; ++i) CHECK(p[i] == data_at(lba, i), "programmed %u byte %u", (unsigned)lba, i);
    }
    printf("%s the faster check finds %u single changed bits; an ignored bit order lets nothing through\n",
        failures ? "BAD" : "ok ", found);
}
#endif
int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "same";
    if(!strcmp(mode, "same")) {
        const unsigned seeds = argc > 2 ? (unsigned)strtoul(argv[2], NULL, 0) : 512u;
        for(unsigned seed = 1; seed <= seeds; ++seed) life(seed);
    }
#ifndef OLD_DRIVER
    else if(!strcmp(mode, "own")) {
        loss_everywhere();
        slow_twice();
#if KUI_CE_FAST_CHECK
        fast_check_own();
#endif
    }
#endif
    else return 2;
    return failures != 0;
}
