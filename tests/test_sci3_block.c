/* SPDX-License-Identifier: GPL-3.0-only */
/* Host check of SCI3, block profile (the Standard readers). A host test on
 * a model, not a console result.
 *
 * Built on one model (sci3_model.h) with SCI3, and with the delivered block
 * reader (sd_reader.c, retail_sd.c) over the delivered bus (OLD_DRIVER).
 * "same" prints a transcript of each scenario: results, the run's
 * bookkeeping, the card's command counts, the port as it is handed back and
 * the whole wire record. Lines marked "[by design]" are the listed
 * differences; every other line must be identical in the two builds.
 * "own" (SCI3 only) checks what SCI3 adds. */
#include "sci3_model.h"
#include "sci_sd_bus.h"
#include <stdarg.h>

enum kui_loader_sd_result kui_retail_sd_read_run(struct kui_loader_sd *card,
    struct kui_loader_sd_stream *stream, uint32_t lba, uint32_t available, uint8_t out[512]);

#define P1_BUFFER 0x8c200000u
static uint8_t blocks[80][512] __attribute__((aligned(32)));
static struct kui_loader_sd sd;
static struct kui_loader_sd_stream run;
static unsigned failures;
static bool quiet;

#ifdef OLD_DRIVER
/* The delivered bus keeps its port to itself: its fault latch is read through
 * the calls a reader has. */
static void drv_clear(void) {}
#define ANSWERED() ((void)0)
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
static bool drv_fault(void) { return kui_sci_sd_faulted(); }
#endif
#else
void sci3_host_clear(void);
bool sci3_host_fault(void);
#if KUI_SCI4
/* SCI4 keeps the console's answer to its bit-order question in the port
 * state's unused flag. A scenario that begins with the port lent says here
 * what the reader's own reads would have learnt before any save. */
extern struct kui_sci_sd_port sci3_host_port;
#define ANSWERED() (sci3_host_port.slow = true)
#else
#define ANSWERED() ((void)0)
#endif
static void drv_clear(void) { sci3_host_clear(); }
static bool drv_fault(void) { return sci3_host_fault(); }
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

static const char *sn(enum kui_loader_sd_result r) {
    static const char *const names[] = {"OK", "ARGUMENT", "NOT_READY", "TIMEOUT", "COMMAND", "TOKEN",
        "CRC", "CAPACITY", "RANGE", "UNSUPPORTED"};
    return (unsigned)r < 10u ? names[r] : "?";
}
static uint32_t fnv(const char *text) {
    uint32_t h = 2166136261u;
    for(; *text; ++text) h = (h ^ (uint8_t)*text) * 16777619u;
    return h;
}
static void where(void) {
    /* The byte budget is the run's own work state: it means something only
     * while the run is open. */
    char budget[16] = "-";
    if(run.active) snprintf(budget, sizeof(budget), "%u", (unsigned)run.budget);
    say("    run: active=%d next=%u remaining=%u budget=%s; card ready=%d; port healthy=%d", (int)run.active,
        (unsigned)run.next_lba, (unsigned)run.remaining, budget, (int)sd.ready, (int)kui_sci_sd_healthy());
    /* The Standard reader's failure page shows these two (native_vmu_io_diagnostic.h). */
    say("    card's last command=%u response=%02x", sd.last_command, sd.last_response);
}
static void port_now(const char *when) {
    bool stopped = m.stbcr & 1u;
    say("  port %s: STBCR=%02x SCR=%02x SMR=%02x BRR=%02x SCMR=%02x SSR=%02x PA7=%s cs=%s "
        "channel=%08x/%08x/%x/%x DMAOR=%x", when, m.stbcr, m.scr, m.smr, m.brr, m.scmr,
        stopped ? 0u : (unsigned)m.ssr, (m.pctra & 0xc000u) == 0x4000u ? "output" : "input",
        cs_high() ? "high" : "low", (unsigned)m.sar, (unsigned)m.dar, (unsigned)m.tcr, (unsigned)m.chcr,
        (unsigned)m.dmaor);
}

/* A fresh console: the port as a game leaves it, a card the stage prepared. */
static void fresh(void) {
#ifdef OLD_DRIVER
    /* The delivered bus keeps one static port: hand it back before the
     * console is made new. A latched fault stays for the next claim to
     * clear, as on the console. */
    kui_sci_sd_release();
#endif
    model_reset();
    drv_clear();
#ifdef OLD_DRIVER
    m.lax_standby = true;
#endif
    /* The careful flag rule (the model's strict_witness) for every driver:
     * each one reads TDRE again whenever it has turned the transmitter on. */
    m.strict_witness = true;
#ifndef PACED_CHECK
    m.allow_queue = true; /* the unpaced capture, old and new */
#endif
    memset(blocks, 0xee, sizeof(blocks));
    memset(&sd, 0, sizeof(sd)); memset(&run, 0, sizeof(run));
    sd.blocks = card.blocks; sd.high_capacity = card.high_capacity; sd.ready = true;
    sd.bus = *kui_sci_sd_bus();
}
static void title(const char *name) { say("== %s", name); }
static enum kui_loader_sd_result claim(void) {
    enum kui_loader_sd_result r = kui_sci_sd_acquire();
    say("  acquire -> %s", sn(r));
    return r;
}
static bool good(const uint8_t *p, uint32_t lba) {
    for(unsigned i = 0; i < 512u; ++i) if(p[i] != data_at(lba, i)) return false;
    return true;
}
/* One block for the image layer, into a buffer at console address `at`. */
static enum kui_loader_sd_result read_at(uint32_t lba, uint32_t available, uint8_t *out, uint32_t at) {
    m.extra = out; m.extra_addr = at; m.extra_bytes = 512;
    enum kui_loader_sd_result r = kui_retail_sd_read_run(&sd, &run, lba, available, out);
    bool right = r == KUI_LOADER_SD_OK && good(out, lba);
    if(r == KUI_LOADER_SD_OK && !right) ++failures;
    say("  read %u (%u left) -> %s%s", (unsigned)lba, (unsigned)available, sn(r),
        r != KUI_LOADER_SD_OK ? "" : right ? ", data right" : ", DATA WRONG");
    where();
    return r;
}
static enum kui_loader_sd_result read(uint32_t lba, uint32_t available, uint8_t *out) {
    return read_at(lba, available, out, P1_BUFFER);
}
/* As kui_retail_storage_stop: the run is stopped and the port's health read. */
static enum kui_loader_sd_result stop_(void) {
    enum kui_loader_sd_result r = kui_loader_sd_stream_stop(&sd, &run);
    if(!kui_sci_sd_healthy()) { sd.ready = false; r = KUI_LOADER_SD_TIMEOUT; }
    say("  stop -> %s", sn(r));
    where();
    return r;
}
static void summary(void) {
    port_now("at the end");
    say("  card: CMD18=%u CMD12=%u CMD12-while-idle=%u clocks=%u streaming=%d", card.cmd18, card.cmd12,
        card.idle_cmd12, card.clocks, (int)(card.streaming || card.start_after_queue));
    say("  captures=%u purges=%u; interrupts masked %u times, left masked=%u", m.paced_starts, m.purges,
        m.masks, m.masked);
    say("  wire: %s", wire_text());
}
static void end(void) {
    port_now("before release");
    kui_sci_sd_release();
    say("  release: healthy=%d", (int)kui_sci_sd_healthy());
    summary();
}
/* One GD call as the resident makes it: claim, the image's blocks, stop,
 * release. */
static void call(uint32_t lba, uint32_t count) {
    if(claim() != KUI_LOADER_SD_OK) return;
    for(uint32_t i = 0; i < count; ++i)
        if(read(lba + i, count - i, blocks[i % 80u]) != KUI_LOADER_SD_OK) break;
    (void)stop_();
    kui_sci_sd_release();
    say("  release: healthy=%d", (int)kui_sci_sd_healthy());
}

/* ------------------------------------------------------- same in both ---- */

static void runs(void) {
    fresh();
    title("one call of ten blocks: one run, stopped at its last block");
    call(100, 10);
    summary();
    fresh();
    card.nac = 3; card.nac_first = 700; card.busy = 40;
    title("three calls, a slower card");
    call(100, 1); call(101, 2); call(5000, 8);
    summary();
    fresh();
    title("a call that ends before its run does");
    (void)claim();
    (void)read(100, 10, blocks[0]); (void)read(101, 9, blocks[1]); (void)read(102, 8, blocks[2]);
    (void)stop_();
    (void)stop_();
    end();
    fresh();
    title("a change of address, and fewer blocks wanted than the run holds");
    (void)claim();
    (void)read(100, 10, blocks[0]); (void)read(101, 9, blocks[1]);
    (void)read(500, 5, blocks[2]); (void)read(501, 4, blocks[3]);
    (void)read(502, 1, blocks[4]);  /* fewer than the run still holds */
    (void)read(503, 2, blocks[5]); (void)read(504, 1, blocks[6]);
    (void)stop_();
    end();
    fresh();
    title("more blocks than one run holds: 64, then the rest");
    (void)claim();
    for(uint32_t i = 0; i < 70u; ++i) {
        quiet = i > 1 && i < 62;
        if(read(1000 + i, 70 - i, blocks[i]) != KUI_LOADER_SD_OK) ++failures;
    }
    quiet = false;
    (void)stop_();
    end();
    fresh();
    card.high_capacity = false; sd.high_capacity = false;
    title("a standard-capacity card (byte addresses)");
    call(100, 3);
    summary();
}
static void buffers(void) {
    static const struct { const char *name; uint32_t at; } places[] = {
        {"cached RAM (P1)", 0x8c200000u},
        {"uncached RAM (P2)", 0xac200000u},
        {"the last whole block of RAM", 0x8cfffe00u},
        {"one line past the last whole block", 0x8cfffe20u},
        {"not on a cache line", 0x8c200010u},
        {"a user-space address (P0)", 0x0c200000u},
        {"the store-queue area", 0xe0000000u},
        {"video RAM", 0xa5000000u},
        {"a buffer the test did not place", 0u},
    };
    for(unsigned i = 0; i < sizeof(places) / sizeof(places[0]); ++i) {
        fresh();
        say("== the caller's buffer in %s", places[i].name);
        (void)claim();
        (void)read_at(100, 2, blocks[0], places[i].at);
        (void)read_at(101, 1, blocks[1], places[i].at);
        end();
    }
    fresh();
    title("channel 1 in use by the game, switched off, or left unacknowledged: programmed bytes");
    (void)claim();
    m.chcr = 0x00005441u; m.tcr = 0x100u;
    (void)read(100, 5, blocks[0]);
    say("  channel untouched: %08x/%08x/%x/%x", (unsigned)m.sar, (unsigned)m.dar, (unsigned)m.tcr,
        (unsigned)m.chcr);
    m.chcr = 0; m.tcr = 0x33u; m.dmaor = 0x8000u;
    (void)read(101, 4, blocks[1]);
    m.dmaor = 0x8205u;
    (void)read(102, 3, blocks[2]);
    m.dmaor = 0x8201u; m.chcr = 2u;
    (void)read(103, 2, blocks[3]);
    m.chcr = 0;
    (void)read(104, 1, blocks[4]);
    end();
}
static void card_errors(void) {
    fresh();
    card.corrupt_lba = 101; card.corrupt_count = 1;
    title("a block that fails its check");
    (void)claim();
    (void)read(100, 4, blocks[0]); (void)read(101, 3, blocks[1]);
    (void)read(101, 3, blocks[1]); (void)read(102, 2, blocks[2]);
    (void)stop_();
    end();
    fresh();
    card.bad_token_lba = 101; card.bad_token_count = 1;
    title("a wrong data token");
    (void)claim();
    (void)read(100, 4, blocks[0]); (void)read(101, 3, blocks[1]);
    (void)read(101, 3, blocks[1]);
    (void)stop_();
    end();
    fresh();
    card.blocks = 150;
    title("CMD18 rejected by the card");
    (void)claim();
    (void)read(200, 4, blocks[0]);
    (void)read(100, 1, blocks[0]);
    (void)stop_();
    end();
    fresh();
    card.mute = true;
    title("a card that answers nothing");
    (void)claim();
    (void)read(100, 4, blocks[0]);
    (void)read(100, 4, blocks[0]);
    (void)stop_();
    end();
    fresh();
    title("the image layer's own refusals");
    (void)claim();
    say("  no card: %s", sn(kui_retail_sd_read_run(NULL, &run, 1, 1, blocks[0])));
    say("  no run: %s", sn(kui_retail_sd_read_run(&sd, NULL, 1, 1, blocks[0])));
    say("  no buffer: %s", sn(kui_retail_sd_read_run(&sd, &run, 1, 1, NULL)));
    say("  no blocks: %s", sn(kui_retail_sd_read_run(&sd, &run, 1, 0, blocks[0])));
    (void)read(99999, 2, blocks[0]);      /* past the card's end */
    (void)read(99999, 1, blocks[0]);
    sd.ready = false;
    (void)read(100, 1, blocks[0]);
    sd.ready = true;
    say("  stop with no card: %s", sn(kui_loader_sd_stream_stop(NULL, &run)));
    (void)stop_();
    end();
}
static void card_waits(void) {
    fresh();
    card.busy = 400; card.idle_wait = 900;
    title("a card slow to become idle, and slow to finish its stop");
    call(100, 2); call(300, 1);
    summary();
    fresh();
    card.idle_wait = 800000;
    title("a card not idle within the half second of bytes");
    (void)claim();
    (void)read(100, 2, blocks[0]);
    (void)read(100, 2, blocks[0]);
    (void)stop_();
    end();
    fresh();
    card.nac_first = 800000;
    title("no data token within the half second of bytes");
    (void)claim();
    (void)read(100, 2, blocks[0]);
    (void)stop_();
    end();
    fresh();
    card.nac_first = 400000; card.nac = 400000;
    title("a run that spends its whole budget of bytes");
    (void)claim();
    (void)read(100, 5, blocks[0]); (void)read(101, 4, blocks[1]); (void)read(102, 3, blocks[2]);
    (void)stop_();
    end();
    fresh();
    card.busy = 0;
    title("a card that never leaves busy after CMD12");
    (void)claim();
    (void)read(100, 2, blocks[0]);
    card.idle_wait = 2000000;
    (void)stop_();
    (void)read(101, 1, blocks[1]);
    end();
}
#ifdef PACED_CHECK
static void arbitration(void) {
    fresh();
    m.arb_delay = 7;
    title("the channel slow to store every byte");
    call(100, 3);
    summary();
    fresh();
    title("the bus held for a while in the middle of a block");
    (void)claim();
    m.hold_armed = true; m.hold_at = 300; m.hold_for = 9000;
    (void)read(100, 2, blocks[0]);
    m.hold_armed = true; m.hold_at = 0; m.hold_for = 9990;
    (void)read(101, 1, blocks[1]);
    end();
    fresh();
    title("the bus held past the capture's poll ceiling: no byte is clocked behind the one waiting");
    (void)claim();
    (void)read(100, 3, blocks[0]);
    m.hold_armed = true; m.hold_at = 200; m.hold_for = ~0u;
    (void)read(101, 2, blocks[1]);
    say("  channel given back: %08x/%08x/%x/%x; SCR=%02x", (unsigned)m.sar, (unsigned)m.dar,
        (unsigned)m.tcr, (unsigned)m.chcr, m.scr);
    (void)read(101, 2, blocks[1]);
    (void)stop_();
    end();
}
#else
/* The unpaced capture: the channel has one byte time to store each byte. */
static void arbitration(void) {
    fresh();
    m.arb_delay = 3;
    title("the channel slow to store every byte, within a byte time");
    call(100, 3);
    summary();
    static const unsigned places[] = {0, 300, 510, 511};
    for(unsigned i = 0; i < 4u; ++i) {
        fresh();
        say("== the bus held for longer than a byte at byte %u of a block: the capture loses it", places[i]);
        (void)claim();
        (void)read(100, 3, blocks[0]);
        m.hold_armed = true; m.hold_at = places[i]; m.hold_for = 50;
        (void)read(101, 2, blocks[1]);
        say("  channel given back: %08x/%08x/%x/%x; SCR=%02x", (unsigned)m.sar, (unsigned)m.dar,
            (unsigned)m.tcr, (unsigned)m.chcr, m.scr);
        (void)read(101, 2, blocks[1]);
        (void)stop_();
        end();
    }
    fresh();
    title("the bus held for ever in the middle of a block");
    (void)claim();
    m.hold_armed = true; m.hold_at = 200; m.hold_for = ~0u;
    (void)read(100, 2, blocks[0]);
    say("  channel given back: %08x/%08x/%x/%x; SCR=%02x", (unsigned)m.sar, (unsigned)m.dar,
        (unsigned)m.tcr, (unsigned)m.chcr, m.scr);
    (void)stop_();
    end();
}
#endif
/* A framing error at every programmed and captured byte of two short calls. */
static void fault_sweep(void) {
    title("an error flag at each byte in turn (one line per byte)");
    unsigned bytes = 0;
    for(unsigned at = 0; at == 0 || at <= bytes; ++at) {
        fresh();
        quiet = true;
        m.programmed = 0; m.error_at = at;
        enum kui_loader_sd_result r[6];
        unsigned n = 0;
        r[n++] = kui_sci_sd_acquire();
        r[n++] = read(100, 2, blocks[0]);
        r[n++] = read(101, 1, blocks[1]);
        r[n++] = read_at(300, 1, blocks[2], 0);
        r[n++] = stop_();
        bool healthy = kui_sci_sd_healthy();
        unsigned total = m.programmed;
        kui_sci_sd_release();
        quiet = false;
        if(!at) bytes = total;
        say("  byte %4u: %s %s %s %s %s; ready=%d healthy=%d cs=%s", at, sn(r[0]), sn(r[1]), sn(r[2]), sn(r[3]),
            sn(r[4]), (int)sd.ready, (int)healthy, cs_high() ? "high" : "low");
        say("             card: CMD18=%u CMD12=%u clocks=%u wire=%08x", card.cmd18, card.cmd12, card.clocks,
            (unsigned)fnv(wire_text()));
    }
    say("  %u bytes", bytes);
}
static void refused(void) {
    static const struct { const char *name; uint8_t stbcr, scr, ssr; } cases[] = {
        {"stopped, its clock off", 0x03, 0x00, 0x84},
        {"running and idle", 0x02, 0x00, 0x84},
        {"running with its transmitter on", 0x02, 0x20, 0x84},
        {"running with its receiver on", 0x02, 0x10, 0x84},
        {"running with an unread byte", 0x02, 0x00, 0xc4},
        {"running with an error flag", 0x02, 0x00, 0xa4},
        /* Not a state the console shows: it pins that a refusal comes before
         * every write, the wake included. */
        {"stopped but reading as busy", 0x03, 0x20, 0x84},
    };
    for(unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
        fresh();
        m.stbcr = cases[i].stbcr; m.scr = cases[i].scr; m.ssr = cases[i].ssr;
        say("== the port found %s", cases[i].name);
        enum kui_loader_sd_result r = claim();
        say("  healthy=%d", (int)kui_sci_sd_healthy());
        if(r == KUI_LOADER_SD_OK) {
            say("  [by design] claimed port: SCR=%02x SMR=%02x BRR=%02x", m.scr, m.smr, m.brr);
            say("  claim while held: %s", sn(kui_sci_sd_acquire()));
            (void)read(100, 1, blocks[0]);
            kui_sci_sd_release();
        }
        port_now("afterwards");
        say("  wire: %s", wire_text());
    }
}
#ifdef LOAN_CHECK
/* The save worker's use of a lent port: it reads the card itself through the
 * table, a block at a time, with its own copy of the block reader. */
static void loan(void) {
    fresh();
    title("the port lent to the save worker");
    ANSWERED();
    (void)claim();
    const struct kui_loader_sd_bus *bus = &sd.bus;
    say("  [by design] table: begin=%d end=%d", bus->begin != NULL, bus->end != NULL);
    say("  table: select=%d transfer=%d ticks=%d block=%d", bus->select != NULL, bus->transfer != NULL,
        bus->ticks != NULL, bus->transfer_block != NULL);
    uint32_t before = bus->ticks(bus->ctx);
    static const uint8_t start[6] = {0x52, 0, 0, 0x01, 0x2c, 0x01};
    bus->select(bus->ctx, true);
    unsigned idle = 0;
    while(bus->transfer(bus->ctx, 0xff, false) != 0xff && idle < 100u) ++idle;
    for(unsigned i = 0; i < 6; ++i) (void)bus->transfer(bus->ctx, start[i], false);
    uint8_t r1 = 0xff;
    for(unsigned i = 0; i < 20u && (r1 & 0x80u); ++i) r1 = bus->transfer(bus->ctx, 0xff, false);
    say("  CMD18 answered %02x", r1);
    for(unsigned block = 0; block < 4u; ++block) {
        uint8_t token = 0xff;
        for(unsigned i = 0; i < 1000u && token == 0xff; ++i) token = bus->transfer(bus->ctx, 0xff, false);
        uint16_t crc = 0xdead;
        bool ok;
        uint8_t *out = blocks[block];
        m.extra = out; m.extra_bytes = 512;
        if(block == 0) {            /* a whole block into cached RAM */
            m.extra_addr = P1_BUFFER;
            ok = bus->transfer_block(bus->ctx, NULL, out, 512, false, &crc);
        } else if(block == 1) {     /* a buffer the channel may not fill */
            m.extra_addr = 0x0c200000u;
            ok = bus->transfer_block(bus->ctx, NULL, out, 512, false, &crc);
        } else if(block == 2) {     /* in two parts: neither is a whole block */
            uint16_t first = 0, second = 0;
            m.extra_addr = P1_BUFFER;
            ok = bus->transfer_block(bus->ctx, NULL, out, 16, false, &first) &&
                bus->transfer_block(bus->ctx, NULL, out + 16, 496, false, &second);
            crc = model_crc16(out, 512);
            say("  part checks: %04x %04x (expected %04x %04x)", first, second, model_crc16(out, 16),
                model_crc16(out + 16, 496));
        } else {                    /* no check value asked for */
            m.extra_addr = P1_BUFFER;
            ok = bus->transfer_block(bus->ctx, NULL, out, 512, false, NULL);
            crc = model_crc16(out, 512);
        }
        uint16_t sent = (uint16_t)(bus->transfer(bus->ctx, 0xff, false) << 8);
        sent |= bus->transfer(bus->ctx, 0xff, false);
        say("  block %u: token %02x, %s, check %s, data %s", block, token, ok ? "read" : "FAILED",
            crc == sent ? "right" : "WRONG", good(out, 300u + block) ? "right" : "WRONG");
        if(!ok || crc != sent || !good(out, 300u + block)) ++failures;
    }
    static const uint8_t stop[6] = {0x4c, 0, 0, 0, 0, 0x61};
    for(unsigned i = 0; i < 6; ++i) (void)bus->transfer(bus->ctx, stop[i], false);
    unsigned busy = 0;
    (void)bus->transfer(bus->ctx, 0xff, false);
    while(bus->transfer(bus->ctx, 0xff, false) != 0xff && busy < 100u) ++busy;
    bus->select(bus->ctx, false);
    (void)bus->transfer(bus->ctx, 0xff, false);
    say("  byte clock advanced %u; busy bytes %u", (unsigned)(bus->ticks(bus->ctx) - before), busy);
    /* What the table refuses, without touching the wire. */
    unsigned clocks = card.clocks;
    uint16_t crc = 0x1234;
    uint8_t *out = blocks[9];
    m.extra = out; m.extra_addr = P1_BUFFER;
    say("  refusals: write=%d none=%d zero=%d long=%d", (int)bus->transfer_block(bus->ctx, out, NULL, 512, false, &crc),
        (int)bus->transfer_block(bus->ctx, NULL, NULL, 512, false, &crc),
        (int)bus->transfer_block(bus->ctx, NULL, out, 0, false, &crc),
        (int)bus->transfer_block(bus->ctx, NULL, out, 513, false, &crc));
    say("  after refusals: check value %04x, clocks %u, healthy=%d", crc, card.clocks - clocks,
        (int)kui_sci_sd_healthy());
    (void)read(100, 1, blocks[0]);      /* the reader's own next call */
    end();
    say("  faulted after release=%d", (int)drv_fault());
    fresh();
    title("a release that cannot restore the port");
    (void)claim();
    (void)read(100, 1, blocks[0]);
    m.stuck_brr = true;
    end();
    say("  faulted after release=%d", (int)drv_fault());
    m.stuck_brr = false;
    say("  the next claim: %s; faulted=%d", sn(kui_sci_sd_acquire()), (int)drv_fault());
    kui_sci_sd_release();
}
#endif

/* ------------------------------------------- what SCI3 does differently ---- */
#ifndef OLD_DRIVER
static unsigned checked;
static void pass(const char *name) { printf("ok   %s\n", name); ++checked; }

#ifdef PACED_CHECK
/* The paced capture: however long the bus is held at whichever byte, within
 * the poll ceiling, the block arrives whole. */
static void held_bus(void) {
    quiet = true;
    unsigned cases = 0;
    static const unsigned holds[] = {1, 50, 9000};
    for(unsigned h = 0; h < 3u; ++h)
        for(unsigned at = 0; at < 512u; ++at) {
            fresh();
            m.arb_delay = h;
            CHECK(claim() == KUI_LOADER_SD_OK, "claim");
            m.hold_armed = true; m.hold_at = at; m.hold_for = holds[h];
            CHECK(read(100, 2, blocks[0]) == KUI_LOADER_SD_OK, "held %u at %u", holds[h], at);
            CHECK(read(101, 1, blocks[1]) == KUI_LOADER_SD_OK, "after a hold of %u at %u", holds[h], at);
            CHECK(m.paced_starts == 2u && !m.hold_armed, "held %u at %u: not captured", holds[h], at);
            CHECK(m.sar == 0x11111111u && m.dar == 0x22222222u && m.tcr == 0x33u && m.chcr == 0,
                "held %u at %u: channel", holds[h], at);
            CHECK(!m.sptr_touched, "the block profile touched the serial pin register");
            kui_sci_sd_release();
            ++cases;
        }
    quiet = false;
    printf("     %u held-bus cases (512 positions x 3 lengths)\n", cases);
    pass("a bus held at any byte of a capture, for less than the poll ceiling, costs no byte");
}
#else
/* The unpaced capture, as delivered: a channel kept off the bus for longer
 * than a byte loses one. Whichever byte it is, the block is never handed on
 * as data: the read fails with the fault latched and the channel given back. */
static void held_bus(void) {
    quiet = true;
    unsigned cases = 0;
    /* Every byte but the last: no byte follows the last one to overrun it. */
    for(unsigned at = 0; at < 511u; ++at) {
        fresh();
        CHECK(claim() == KUI_LOADER_SD_OK, "claim");
        CHECK(read(100, 3, blocks[0]) == KUI_LOADER_SD_OK, "the block before");
        m.hold_armed = true; m.hold_at = at; m.hold_for = 40;
        enum kui_loader_sd_result r = read(101, 2, blocks[1]);
        CHECK(r == KUI_LOADER_SD_TIMEOUT && !sd.ready && !kui_sci_sd_healthy() && drv_fault(), "held at %u: %s", at,
            sn(r));
        CHECK(m.sar == 0x11111111u && m.dar == 0x22222222u && m.tcr == 0x33u && m.chcr == 0 && m.scr == 0,
            "held at %u: channel or port", at);
        CHECK(!m.masked, "held at %u: interrupts left masked", at);
        unsigned clocks = card.clocks;
        CHECK(stop_() == KUI_LOADER_SD_TIMEOUT && card.clocks == clocks, "held at %u: bytes after the fault", at);
        kui_sci_sd_release();
        CHECK((m.stbcr & 1u) && m.pctra == 0x000a03f0u, "held at %u: release", at);
        ++cases;
    }
    fresh();
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    m.hold_armed = true; m.hold_at = 511; m.hold_for = 40;
    CHECK(read(100, 1, blocks[0]) == KUI_LOADER_SD_OK && !m.hold_armed, "held at the last byte");
    kui_sci_sd_release();
    /* A delay shorter than a byte costs nothing. */
    for(unsigned delay = 1; delay <= 3u; ++delay) {
        fresh();
        m.arb_delay = delay;
        CHECK(claim() == KUI_LOADER_SD_OK, "claim");
        CHECK(read(100, 2, blocks[0]) == KUI_LOADER_SD_OK && read(101, 1, blocks[1]) == KUI_LOADER_SD_OK &&
            m.paced_starts == 2u, "a store delayed by %u", delay);
        kui_sci_sd_release();
    }
    quiet = false;
    printf("     %u held-bus cases (every byte of a block that has one behind it)\n", cases);
    pass("unpaced, as delivered: a bus held past a byte at any position ends the read in a latched fault, never in data");
}
#endif
/* A channel that stops storing: the capture ends within its ceiling with the
 * fault latched, the channel given back and no byte clocked behind the one
 * that waits. */
static void never_stored(void) {
    quiet = true;
    for(unsigned at = 0; at < 512u; at += 73u) {
        fresh();
        CHECK(claim() == KUI_LOADER_SD_OK, "claim");
        m.hold_armed = true; m.hold_at = at; m.hold_for = ~0u;
        unsigned before = card.clocks;
        enum kui_loader_sd_result r = read(100, 2, blocks[0]);
        CHECK(r == KUI_LOADER_SD_TIMEOUT && !sd.ready && !kui_sci_sd_healthy(), "at %u: %s", at, sn(r));
#ifdef PACED_CHECK
        /* idle byte, six command bytes, R1 after one byte, forty gap bytes,
         * the token, then at + 1 block bytes: nothing after the one that waits. */
        CHECK(card.clocks - before == 1u + 6u + 2u + 41u + at + 1u, "at %u: %u bytes clocked", at,
            card.clocks - before);
#else
        /* Unpaced: the byte behind the one that waits is clocked too, and is
         * the one that overruns. */
        CHECK(card.clocks - before == 1u + 6u + 2u + 41u + at + (at < 511u ? 2u : 1u), "at %u: %u bytes clocked",
            at, card.clocks - before);
#endif
        CHECK(m.sar == 0x11111111u && m.dar == 0x22222222u && m.tcr == 0x33u && m.chcr == 0 && m.scr == 0,
            "at %u: channel or port", at);
        CHECK(stop_() == KUI_LOADER_SD_TIMEOUT, "at %u: stop", at);
        kui_sci_sd_release();
        CHECK((m.stbcr & 1u) && m.pctra == 0x000a03f0u, "at %u: release", at);
        CHECK(read(100, 1, blocks[0]) == KUI_LOADER_SD_NOT_READY, "at %u: card used again", at);
    }
    quiet = false;
    pass("a channel that stops storing ends the capture in a latched fault, the channel given back");
}
/* The channel in a state that is not ours to use is never written. */
static void foreign_channel(void) {
    quiet = true;
    static const uint32_t controls[] = {1u, 2u, 4u, 0x4911u, 0x00005441u};
    for(unsigned i = 0; i < 5u; ++i) {
        fresh();
        CHECK(claim() == KUI_LOADER_SD_OK, "claim");
        m.sar = 0x0c555500u; m.dar = 0x0c666600u; m.tcr = 0x77u; m.chcr = controls[i];
        CHECK(read(100, 1, blocks[0]) == KUI_LOADER_SD_OK, "control %x", (unsigned)controls[i]);
        CHECK(m.sar == 0x0c555500u && m.dar == 0x0c666600u && m.tcr == 0x77u && m.chcr == controls[i] &&
            !m.paced_starts, "control %x: channel written", (unsigned)controls[i]);
        kui_sci_sd_release();
    }
    quiet = false;
    pass("a channel that is enabled, unacknowledged or interrupt-armed is left exactly as found");
}
/* The channel is looked at, borrowed and given back with interrupts masked,
 * and the mask is put back as it was, whatever the outcome. */
static void masked(void) {
    quiet = true;
    fresh();
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    CHECK(read(100, 3, blocks[0]) == KUI_LOADER_SD_OK && m.masks == 1u && !m.masked && m.paced_starts == 1u,
        "a capture: masked %u times, %u left", m.masks, m.masked);
    CHECK(read_at(101, 2, blocks[1], 0x0c200000u) == KUI_LOADER_SD_OK && m.masks == 1u,
        "a buffer the channel may not fill needs no mask");
    m.chcr = 1u;
    CHECK(read(102, 1, blocks[2]) == KUI_LOADER_SD_OK && m.masks == 2u && !m.masked && m.paced_starts == 1u,
        "a channel in use: looked at under the mask, then left");
    m.chcr = 0;
    (void)stop_();
    kui_sci_sd_release();
    fresh();
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    m.hold_armed = true; m.hold_at = 9; m.hold_for = ~0u;
    CHECK(read(100, 1, blocks[0]) == KUI_LOADER_SD_TIMEOUT && m.masks == 1u && !m.masked, "a failed capture");
    kui_sci_sd_release();
    quiet = false;
    pass("the capture masks interrupts while it borrows the channel and always puts the mask back");
}
static void claims(void) {
    quiet = true;
    fresh();
    m.wake_dead = true; m.lax_standby = true; /* it reads its reset values and ignores writes */
    CHECK(kui_sci_sd_acquire() == KUI_LOADER_SD_TIMEOUT && drv_fault() && !kui_sci_sd_healthy() &&
        (m.stbcr & 1u) && m.pctra == 0x000a03f0u && cs_high(), "a module that does not wake");
    fresh();
    m.stuck_brr = true;     /* the fast setting does not take */
    m.stbcr = 0x02u; m.brr = 0x40u;
    CHECK(kui_sci_sd_acquire() == KUI_LOADER_SD_TIMEOUT && !kui_sci_sd_healthy() && drv_fault(),
        "a port that does not take the fast setting");
    CHECK(m.scr == 0 && m.pctra == 0x000a03f0u && cs_high(), "a failed claim left the port changed");
    fresh();
    m.stbcr = 0x02u; m.scr = 0x01u; m.smr = 0x03u; m.brr = 0x40u; m.scmr = 0x08u; m.sptr = 0x40u;
    m.pctra = 0x000a43f0u; m.latch = false;
    CHECK(kui_sci_sd_acquire() == KUI_LOADER_SD_OK && cs_high(), "claim of a configured port");
    CHECK(read(100, 1, blocks[0]) == KUI_LOADER_SD_OK, "read");
    kui_sci_sd_release();
    CHECK(m.stbcr == 0x02u && m.scr == 0x01u && m.smr == 0x03u && m.brr == 0x40u && m.scmr == 0x08u &&
        m.sptr == 0x40u && m.pctra == 0x000a43f0u && !m.latch && !m.sptr_touched, "a configured port not restored");
    quiet = false;
    pass("a claim that cannot take the fast setting hands the port back, and release restores every setting; SPTR is never touched");
}
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
/* SCI3 has no slow rate: a borrower that asks for it is refused. */
static void no_slow(void) {
    quiet = true;
    fresh();
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    const struct kui_loader_sd_bus *bus = &sd.bus;
    unsigned clocks = card.clocks;
    uint16_t crc = 0;
    m.extra = blocks[0]; m.extra_addr = P1_BUFFER; m.extra_bytes = 512;
    CHECK(!bus->transfer_block(bus->ctx, NULL, blocks[0], 512, true, &crc) && kui_sci_sd_healthy() &&
        card.clocks == clocks, "a slow block");
    CHECK(bus->transfer(bus->ctx, 0xff, true) == 0xff && !kui_sci_sd_healthy() && card.clocks == clocks,
        "a slow byte");
    kui_sci_sd_release();
    CHECK(drv_fault(), "the refusal is reported after release");
    quiet = false;
    pass("the lent table refuses the slow rate: no byte is clocked and the fault is reported");
}
/* A capture that fails while the port is lent: the borrower's call returns
 * false with the fault already latched, so the lease reports it, and no byte
 * is tried after it. */
static void lent_fault(void) {
    quiet = true;
    for(unsigned at = 0; at < 512u; at += 73u) {
        fresh();
        ANSWERED();
        CHECK(claim() == KUI_LOADER_SD_OK, "claim");
        const struct kui_loader_sd_bus *bus = &sd.bus;
        bus->select(bus->ctx, true);
        m.extra = blocks[0]; m.extra_addr = P1_BUFFER; m.extra_bytes = 512;
        m.hold_armed = true; m.hold_at = at; m.hold_for = ~0u;
        uint16_t crc = 0x1234;
        CHECK(!bus->transfer_block(bus->ctx, NULL, blocks[0], 512, false, &crc), "at %u: block read", at);
        CHECK(drv_fault() && !kui_sci_sd_healthy(), "at %u: no fault latched when the call returns", at);
        CHECK(crc == 0x1234, "at %u: a check value was written", at);
        CHECK(m.sar == 0x11111111u && m.dar == 0x22222222u && m.tcr == 0x33u && m.chcr == 0 && m.scr == 0,
            "at %u: channel or port", at);
        unsigned clocks = card.clocks;
        CHECK(bus->transfer(bus->ctx, 0xff, false) == 0xff && card.clocks == clocks, "at %u: a byte after it", at);
        kui_sci_sd_release();
        CHECK(drv_fault() && (m.stbcr & 1u) && m.pctra == 0x000a03f0u, "at %u: release", at);
    }
    quiet = false;
    pass("a capture that fails while the port is lent returns with the fault latched and clocks nothing more");
}
#endif
#if KUI_SCI4
/* SCI4 asks the console whether its receiver delivers bytes as sent, with a
 * data token, and uses the channel only after a yes. */
static void bit_order(void) {
    quiet = true;
    /* A console that says yes (the owner's): asked with the first token,
     * then for each capture and nowhere else. */
    fresh();
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    for(unsigned i = 0; i < 3u; ++i)
        CHECK(read(100 + i, 3 - i, blocks[i]) == KUI_LOADER_SD_OK, "yes: block %u", i);
    CHECK(m.paced_starts == 3u && m.sdir_asks == 4u && m.sdir_bytes == 41u + 3u * 512u && !m.scmr,
        "yes: %u captures, %u requests, %u bytes under them", m.paced_starts, m.sdir_asks, m.sdir_bytes);
    kui_sci_sd_release();
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    CHECK(read(200, 1, blocks[0]) == KUI_LOADER_SD_OK && m.paced_starts == 4u && m.sdir_asks == 5u,
        "yes: the answer is kept across claims (%u requests)", m.sdir_asks);
    kui_sci_sd_release();
    CHECK(!m.scmr, "yes: the register at release");
    /* A console that ignores the request: every token is asked, every block
     * comes by programmed bytes, and the data is right. */
    fresh();
    m.sdir_ignored = true;
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    for(unsigned i = 0; i < 3u; ++i)
        CHECK(read(100 + i, 3 - i, blocks[i]) == KUI_LOADER_SD_OK, "ignored: block %u", i);
    CHECK(m.paced_starts == 0 && m.sdir_asks == 3u && !m.scmr, "ignored: %u captures, %u requests",
        m.paced_starts, m.sdir_asks);
    kui_sci_sd_release();
#if !KUI_SCI3_RETRY /* with retry the same blocks are read again at once (retries()) */
    /* A wrong token under the question is a wrong token; the next is asked. */
    fresh();
    card.bad_token_lba = 100; card.bad_token_count = 1;
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    enum kui_loader_sd_result r = read(100, 1, blocks[0]);
    CHECK(r == KUI_LOADER_SD_TOKEN && !m.scmr && m.paced_starts == 0, "wrong token: %s", sn(r));
    CHECK(read(100, 1, blocks[0]) == KUI_LOADER_SD_OK && m.paced_starts == 1u && m.sdir_asks == 3u,
        "wrong token: the next block (%u requests)", m.sdir_asks);
    kui_sci_sd_release();
    /* A failed check withdraws the answer: the next token is asked again. */
    fresh();
    card.corrupt_lba = 100; card.corrupt_count = 1;
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    r = read(100, 1, blocks[0]);
    CHECK(r == KUI_LOADER_SD_CRC && m.paced_starts == 1u && m.sdir_asks == 2u, "failed check: %s", sn(r));
    CHECK(read(100, 1, blocks[0]) == KUI_LOADER_SD_OK && m.paced_starts == 2u && m.sdir_asks == 4u,
        "failed check: asked again (%u requests)", m.sdir_asks);
    kui_sci_sd_release();
#else
    enum kui_loader_sd_result r;
#endif
    /* A port that fails while the token is waited for under the question
     * stays off, and release puts the register back. */
    fresh();
    m.error_at = 20;
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    r = read(100, 1, blocks[0]);
    CHECK(r == KUI_LOADER_SD_TIMEOUT && drv_fault() && m.scr == 0 && m.scmr == 8u && m.paced_starts == 0,
        "fault under the question: %s SCR=%02x SCMR=%02x", sn(r), m.scr, m.scmr);
    kui_sci_sd_release();
    CHECK(!m.scmr && (m.stbcr & 1u), "fault under the question: release");
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
    /* The port lent before any answer: the block comes by programmed bytes. */
    fresh();
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    const struct kui_loader_sd_bus *bus = &sd.bus;
    static const uint8_t start18[6] = {0x52, 0, 0, 0, 100, 0x01};
    bus->select(bus->ctx, true);
    for(unsigned i = 0; i < 6; ++i) (void)bus->transfer(bus->ctx, start18[i], false);
    uint8_t value = 0xff;
    for(unsigned i = 0; i < 20u && (value & 0x80u); ++i) value = bus->transfer(bus->ctx, 0xff, false);
    CHECK(!value, "lent: CMD18 answered %02x", value);
    value = 0xff;
    for(unsigned i = 0; i < 1000u && value == 0xff; ++i) value = bus->transfer(bus->ctx, 0xff, false);
    uint16_t crc = 0;
    m.extra = blocks[0]; m.extra_addr = P1_BUFFER; m.extra_bytes = 512;
    CHECK(value == 0xfe && bus->transfer_block(bus->ctx, NULL, blocks[0], 512, false, &crc) &&
        good(blocks[0], 100) && m.paced_starts == 0 && m.sdir_asks == 0,
        "lent before an answer: token %02x, %u captures", value, m.paced_starts);
    kui_sci_sd_release();
#endif
    quiet = false;
    pass("the bit-order question: asked with a token, kept, withdrawn by a failed check; no yes, no capture");
}
/* SCI4's capture hands the block's CRC16 on in its result, marked so that it
 * is never 0. A block whose CRC16 is 0 is a block like any other. */
static void zero_check(void) {
    quiet = true;
    fresh();
    model_zero_lba = 101;
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    for(unsigned i = 0; i < 3u; ++i)
        CHECK(read(100 + i, 3 - i, blocks[i]) == KUI_LOADER_SD_OK, "zeros: block %u", i);
    CHECK(m.paced_starts == 3u && !blocks[1][0] && !blocks[1][511] && blocks[2][0],
        "zeros: %u captures", m.paced_starts);
    kui_sci_sd_release();
    quiet = false;
    pass("a block whose CRC16 is 0 is captured and checked like any other");
}
#ifndef PACED_CHECK
/* SCI4's unpaced check reads a word only once the channel has counted it. A
 * store that comes late by less than a byte's time, at whichever byte, costs
 * no byte, as delivered, and the check still fits the bytes that landed. */
static void late_store(void) {
    quiet = true;
    unsigned cases = 0;
    for(unsigned late = 1; late <= 3u; ++late)
        for(unsigned at = 0; at < 512u; ++at) {
            fresh();
            CHECK(claim() == KUI_LOADER_SD_OK, "claim");
            CHECK(read(100, 3, blocks[0]) == KUI_LOADER_SD_OK, "the block before");
            m.hold_armed = true; m.hold_at = at; m.hold_for = late;
            CHECK(read(101, 2, blocks[1]) == KUI_LOADER_SD_OK && !m.hold_armed, "late by %u at %u", late, at);
            CHECK(read(102, 1, blocks[2]) == KUI_LOADER_SD_OK && m.paced_starts == 3u, "after late by %u at %u",
                late, at);
            kui_sci_sd_release();
            ++cases;
        }
    quiet = false;
    printf("     %u late-store cases (512 positions x 3 lengths)\n", cases);
    pass("unpaced SCI4: a store late by less than a byte, at any position, costs no byte and no check");
}
#endif
#endif
#if KUI_SCI3_RETRY
static void retries(void) {
    quiet = true;
    /* One failed check: read again, and the caller sees a good block. */
    fresh();
    card.corrupt_lba = 101; card.corrupt_count = 1;
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    CHECK(read(100, 3, blocks[0]) == KUI_LOADER_SD_OK && read(101, 2, blocks[1]) == KUI_LOADER_SD_OK &&
        read(102, 1, blocks[2]) == KUI_LOADER_SD_OK, "one failed check");
    CHECK(card.cmd18 == 2u && card.cmd12 == 2u, "one failed check: %u CMD18", card.cmd18);
    kui_sci_sd_release();
    /* A wrong token likewise. */
    fresh();
    card.bad_token_lba = 100; card.bad_token_count = 3;
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    CHECK(read(100, 2, blocks[0]) == KUI_LOADER_SD_OK && card.cmd18 == 4u, "three wrong tokens");
    kui_sci_sd_release();
    /* A block that never passes: four tries, the last two by programmed bytes. */
    fresh();
    card.corrupt_lba = 100; card.corrupt_count = 100;
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    enum kui_loader_sd_result r = read(100, 2, blocks[0]);
    CHECK(r == KUI_LOADER_SD_CRC && card.cmd18 == 4u && card.cmd12 == 4u && m.paced_starts == 2u,
        "a block that never passes: %s, %u CMD18, %u captures", sn(r), card.cmd18, m.paced_starts);
    CHECK(sd.ready && kui_sci_sd_healthy() && !run.active, "state after four tries");
    kui_sci_sd_release();
    /* A fault is not retried. */
    fresh();
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    m.hold_armed = true; m.hold_at = 5; m.hold_for = ~0u;
    r = read(100, 2, blocks[0]);
    CHECK(r == KUI_LOADER_SD_TIMEOUT && card.cmd18 == 1u && !sd.ready, "a fault retried: %s", sn(r));
    kui_sci_sd_release();
    /* Nor a card that stopped answering. */
    fresh();
    card.mute = true;
    CHECK(claim() == KUI_LOADER_SD_OK, "claim");
    r = read(100, 2, blocks[0]);
    CHECK(r == KUI_LOADER_SD_TIMEOUT && !sd.ready, "a silent card: %s", sn(r));
    kui_sci_sd_release();
    quiet = false;
    pass("retry: a failed check or token is read again up to three times, the last two by programmed bytes");
}
#endif
#endif

int main(int argc, char **argv) {
    const char *mode = argc > 1 ? argv[1] : "same";
    if(!strcmp(mode, "same")) {
        runs();
        buffers();
        card_errors();
        card_waits();
        arbitration();
        fault_sweep();
        refused();
#ifdef LOAN_CHECK
        loan();
#endif
    }
#ifndef OLD_DRIVER
    else if(!strcmp(mode, "own")) {
        held_bus();
        never_stored();
        foreign_channel();
        masked();
        claims();
#if KUI_VMU_NATIVE_PERSISTENT_PROBE
        no_slow();
        lent_fault();
#endif
#if KUI_SCI4
        bit_order();
        zero_check();
#ifndef PACED_CHECK
        late_store();
#endif
#endif
#if KUI_SCI3_RETRY
        retries();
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
