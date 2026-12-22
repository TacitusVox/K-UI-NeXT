/* SPDX-License-Identifier: GPL-3.0-only */
/* Host check of the run reader's driver half (docs/background-run-spec.md 6):
 * src/experimental/sci3/sci3.c built with SCI3_HOST, SCI3_HOST_STREAM and
 * KUI_BG_RUN=1, on a model written for runs. A host test on a model, not a
 * console result.
 *
 * Where tests/sci3_model.h runs a whole reception at once, this model lets
 * a run's reception go on in steps while the driver works, so the cache
 * rules can be checked:
 *   - the channel writes main memory past the operand cache;
 *   - a line the driver reads is cached from then on (its copy is what later
 *     reads see), and the channel writing such a line is a stop (rule 2);
 *   - a line cached when the channel is armed over it is a stop (rule 1);
 *   - output written by the test's cursor into a byte the channel stored and
 *     the driver has not read is a stop (the one-block margin, spec 3.1).
 * The card sends CMD18 streams with a gap before each token the test can
 * vary block by block; a byte can be lost at any position; a block can fail
 * its CRC or bring a wrong token; another owner can take the channel.
 *
 *   test_bgrun            every scenario; exit 0 when all pass
 *   test_bgrun quick      a shorter lost-byte sweep */
#include <assert.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "sci_stream.h"
#include "sci_sd_bus.h"

/* The driver's entries under test. */
bool kui_sci_run_start(uint32_t lba, uint32_t from, uint32_t end);
const uint8_t *kui_sci_run_next(uint32_t *lba, enum kui_sci_stream_result *result);
bool kui_sci_run_held(void);
bool kui_sci_run_live(void);
enum kui_sci_stream_result kui_sci_run_stop(void);
struct kui_sci_run { /* as sci3.c has it */
    uint32_t base, count, have, parsed, lba;
    uint8_t state, data, bad, cut;
    uint8_t still;
};
extern struct kui_sci_run sci3_host_run;
extern struct kui_sci_stream_state sci3_host_stream;
extern struct kui_sci_sd_port sci3_host_port;
void sci3_host_clear(void);

static unsigned failures, live_takes, ended_takes;
static const char *scenario;
static void fail(const char *format, ...) {
    va_list list;
    va_start(list, format);
    fprintf(stderr, "FAIL %s: ", scenario);
    vfprintf(stderr, format, list);
    fputc('\n', stderr);
    va_end(list);
    ++failures;
}
/* A broken rule ends the scenario at once. */
#include <setjmp.h>
static jmp_buf stop_scenario;
static void stop(const char *format, ...) {
    va_list list;
    va_start(list, format);
    fprintf(stderr, "STOP %s: ", scenario);
    vfprintf(stderr, format, list);
    fputc('\n', stderr);
    va_end(list);
    ++failures;
    longjmp(stop_scenario, 1);
}

/* ---- memory and the operand cache ---- */
#define RAM_BASE 0x0c000000u
#define RAM_BYTES 0x40000u
#define LINE 32u
enum { ABSENT, CLEAN, DIRTY };
static uint8_t ram[RAM_BYTES];
static uint8_t cache[RAM_BYTES];          /* the line copies, where cached */
static uint8_t line_state[RAM_BYTES / LINE];
static uint8_t stored_unread[RAM_BYTES];  /* 1: the channel wrote it, the driver has not read it */
static uint8_t stored[RAM_BYTES];         /* 1: the current run's channel wrote it */
static uint32_t region_from, region_to;   /* the current run's region, physical */
static unsigned ram_index(uint32_t address) {
    uint32_t p = (address & 0x1fffffffu) - RAM_BASE;
    if(p >= RAM_BYTES) stop("address %08x outside the model's memory", address);
    return p;
}
static void cache_line(unsigned line) {
    if(line_state[line] == ABSENT) {
        memcpy(cache + line * LINE, ram + line * LINE, LINE);
        line_state[line] = CLEAN;
    }
}
uint8_t sci3_host_run_byte(uint32_t address);
uint8_t sci3_host_run_byte(uint32_t address) {
    unsigned p = ram_index(address);
    uint32_t physical = address & 0x1fffffffu;
    if(physical >= region_from && physical < region_to && !stored[p])
        stop("the driver reads %08x, which its channel has not stored", address);
    cache_line(p / LINE);
    stored_unread[p] = 0;
    return cache[p];
}
const uint8_t *sci3_host_run_block(uint32_t address);
const uint8_t *sci3_host_run_block(uint32_t address) {
    unsigned p = ram_index(address);
    for(unsigned i = 0; i < 514u; ++i)
        if(line_state[(p + i) / LINE] == ABSENT) stop("block at %08x handed over with byte %u never read", address, i);
    return cache + p;
}
void sci3_host_run_purge(uint32_t address, uint32_t bytes);
void sci3_host_run_purge(uint32_t address, uint32_t bytes) {
    unsigned p = ram_index(address);
    if((p | bytes) % LINE) stop("purge not in whole lines");
    for(unsigned line = p / LINE; line < (p + bytes) / LINE; ++line) {
        if(line_state[line] == DIRTY) memcpy(ram + line * LINE, cache + line * LINE, LINE);
        line_state[line] = ABSENT;
    }
}
/* A stopped run's unread bytes are dead: the next output may cover them. */
static void run_dropped(void) { memset(stored_unread, 0, sizeof stored_unread); }
/* The cursor's output: written by the CPU through the cache. */
static void cpu_write(uint32_t address, const uint8_t *bytes, unsigned count) {
    for(unsigned i = 0; i < count; ++i) {
        unsigned p = ram_index(address + i);
        if(stored_unread[p]) stop("output byte at %08x lands on a run byte not yet read", address + i);
        cache_line(p / LINE);
        cache[p] = bytes[i];
        line_state[p / LINE] = DIRTY;
    }
}
static uint8_t cpu_read(uint32_t address) {
    unsigned p = ram_index(address);
    return line_state[p / LINE] == ABSENT ? ram[p] : cache[p];
}
/* Write back and drop everything: the end of a scenario. */
static void cache_flush(void) {
    for(unsigned line = 0; line < RAM_BYTES / LINE; ++line) {
        if(line_state[line] == DIRTY) memcpy(ram + line * LINE, cache + line * LINE, LINE);
        line_state[line] = ABSENT;
    }
}

/* ---- the card ---- */
static uint8_t data_at(uint32_t lba, unsigned i) {
    return (uint8_t)(lba * 7u + i * 13u + (i >> 8) * 3u + (lba >> 3) + 0x5a);
}
static uint16_t crc_of(uint32_t lba) {
    uint16_t crc = 0;
    for(unsigned i = 0; i < 512u; ++i) {
        crc ^= (uint16_t)(data_at(lba, i) << 8);
        for(unsigned b = 0; b < 8; ++b) crc = (uint16_t)(crc & 0x8000u ? (unsigned)(crc << 1) ^ 0x1021u : (unsigned)(crc << 1));
    }
    return crc;
}
static struct {
    bool streaming, starting;
    uint32_t lba, frame, gap, blocks;
    uint32_t gap_first, gap_seed, gap_max;   /* the wait before the first token; later gaps */
    uint8_t cmd[6], queue[64];
    unsigned cmd_len, qhead, qlen, cmd18, cmd12;
    uint32_t corrupt_lba, bad_token_lba;     /* ~0: none */
    unsigned busy;
} card;
static uint32_t next_gap(void) {
    if(!card.gap_max) return 1;
    card.gap_seed = card.gap_seed * 1103515245u + 12345u;
    return 1u + (card.gap_seed >> 16) % card.gap_max;
}
static void enqueue(uint8_t v) { assert(card.qlen < sizeof card.queue); card.queue[(card.qhead + card.qlen++) % sizeof card.queue] = v; }
static uint8_t stream_byte(void) {
    uint32_t f = card.frame++;
    if(f < card.gap) return 0xff;
    if(f == card.gap) return card.lba == card.bad_token_lba ? 0xfc : 0xfe;
    if(f <= card.gap + 512u) {
        uint8_t v = data_at(card.lba, f - card.gap - 1u);
        return card.lba == card.corrupt_lba && f - card.gap - 1u == 77u ? (uint8_t)(v ^ 0x10u) : v;
    }
    uint16_t crc = crc_of(card.lba);
    if(f == card.gap + 513u) return (uint8_t)(crc >> 8);
    ++card.lba; card.frame = 0; card.gap = next_gap();
    return (uint8_t)crc;
}
static void card_command(void) {
    unsigned index = card.cmd[0] & 0x3fu;
    uint32_t argument = (uint32_t)card.cmd[1] << 24 | (uint32_t)card.cmd[2] << 16 | (uint32_t)card.cmd[3] << 8 | card.cmd[4];
    if(index == 12) {
        ++card.cmd12;
        if(!card.streaming && !card.starting) {enqueue(0xff); enqueue(0x04); return;}
        card.streaming = card.starting = false;
        card.qlen = 0;
        enqueue(0x3c); enqueue(0x00);
        for(unsigned i = 0; i < card.busy; ++i) enqueue(0x00);
        return;
    }
    if(index == 18) {
        ++card.cmd18;
        if(card.streaming) stop("CMD18 while the card still streams");
        uint32_t lba = argument; /* high capacity */
        enqueue(0xff);
        if(lba >= card.blocks) {enqueue(0x40); return;}
        enqueue(0x00);
        card.lba = lba; card.frame = 0; card.gap = card.gap_first;
        card.starting = true;
        return;
    }
    stop("unexpected command %u", index);
}
static uint8_t card_clock(uint8_t mosi) {
    uint8_t out;
    if(card.qlen) {out = card.queue[card.qhead]; card.qhead = (card.qhead + 1u) % sizeof card.queue; --card.qlen;}
    else if(card.starting) {card.starting = false; card.streaming = true; out = stream_byte();}
    else if(card.streaming) out = stream_byte();
    else out = 0xff;
    if(card.cmd_len || (mosi & 0xc0u) == 0x40u) {
        card.cmd[card.cmd_len++] = mosi;
        if(card.cmd_len == 6) {card.cmd_len = 0; card_command();}
    }
    return out;
}

/* ---- SCI, pins, standby and channel 1 ---- */
static uint8_t rev8(uint8_t x) {
    uint8_t r = 0;
    for(unsigned i = 0; i < 8; ++i) if(x & (1u << i)) r |= (uint8_t)(0x80u >> i);
    return r;
}
enum { TDRE = 0x80, RDRF = 0x40, ORER = 0x20, TEND = 0x04, RECEIVE = 0x50, DUPLEX = 0x30 };
static struct {
    uint8_t smr, brr, scr, tdr, ssr, rdr, scmr, sptr, stbcr;
    uint32_t pctra; uint16_t pdtra;
    uint32_t sar, dar, tcr, chcr, dmaor;
    uint32_t game[4];               /* the game's channel registers before a run */
    bool rx;                        /* a receive-only reception is going */
    uint32_t rx_bytes;              /* bytes the reception has clocked */
    uint32_t loss_at;               /* ~0: none; else the reception byte the channel misses */
    uint32_t foreign_at;            /* ~0: none; else another owner takes the channel there */
    uint32_t step;                  /* reception bytes per register read while receiving */
    bool sptr_stuck, late_take;
    bool halted;                    /* an overrun's halt: only a module reset ends it */
} m;
static void receive_byte(void) {
    uint8_t sent = card_clock(0xff);
    uint8_t byte = (m.scmr & 8u) ? sent : rev8(sent);
    uint32_t n = m.rx_bytes++;
    if(n == m.foreign_at) m.sar = 0x0c3f0000u; /* its DAR may lie anywhere, ours included */
    bool on = (m.chcr & 1u) && !(m.chcr & 2u) && m.tcr && m.sar == 0x1fe00014u && (m.dmaor & 7u) == 1u;
    if(m.sar == 0x0c3f0000u) on = false; /* the other owner's transfer is not the receiver's */
    if(on && n != m.loss_at) {
        unsigned p = ram_index(m.dar);
        if(line_state[p / LINE] != ABSENT) stop("the channel writes %08x, a line the cache holds", m.dar);
        ram[p] = byte;
        stored_unread[p] = 1; stored[p] = 1;
        ++m.dar;
        if(!--m.tcr) m.chcr |= 2u;
        return;
    }
    if(on && n == m.loss_at) m.loss_at = n + 1u; /* held off the bus for one more byte too */
    if(!(m.ssr & RDRF)) {m.rdr = byte; m.ssr |= RDRF; return;}
    m.ssr |= ORER;
    m.rx = false;
    m.halted = true;
    /* Back on the bus, the channel may still store the byte RDR held, as the
     * console does: the stored bytes stay one unbroken prefix of the wire. */
    if(m.late_take && on) {
        unsigned p = ram_index(m.dar);
        if(line_state[p / LINE] != ABSENT) stop("the channel writes %08x, a line the cache holds", m.dar);
        ram[p] = m.rdr; stored_unread[p] = 1; stored[p] = 1; ++m.dar;
        m.ssr &= (uint8_t)~RDRF;
        if(!--m.tcr) m.chcr |= 2u;
    }
}
static void advance(uint32_t bytes) { while(m.rx && bytes--) receive_byte(); }
static void exchange(void) { /* a programmed byte, both ways */
    if(m.halted) return; /* nothing completes: the byte's flags never come */
    uint8_t sent = card_clock(rev8(m.tdr));
    m.rdr = (m.scmr & 8u) ? sent : rev8(sent);
    m.ssr |= TDRE | RDRF | TEND;
}
#define A_SCR 0xffe00008u
uint32_t sci3_host_read(uint32_t address, unsigned width);
uint32_t sci3_host_read(uint32_t address, unsigned width) {
    (void)width;
    if(m.rx && (address == 0xffe00010u || (address >= 0xffa00010u && address <= 0xffa0001cu))) advance(m.step);
    switch(address) {
    case 0xffe00000u: return m.smr;
    case 0xffe00004u: return m.brr;
    case 0xffe00008u: return m.scr;
    case 0xffe00010u: return m.ssr;
    case 0xffe00014u: return m.rdr;
    case 0xffe00018u: return m.scmr;
    case 0xffe0001cu: return m.sptr;
    case 0xffc00004u: return m.stbcr;
    case 0xff80002cu: return m.pctra;
    case 0xff800030u: return m.pdtra;
    case 0xffa00010u: return m.sar;
    case 0xffa00014u: return m.dar;
    case 0xffa00018u: return m.tcr;
    case 0xffa0001cu: return m.chcr;
    case 0xffa00040u: return m.dmaor;
    }
    stop("read of %08x", address);
    return 0;
}
void sci3_host_write(uint32_t address, uint32_t value, unsigned width);
void sci3_host_write(uint32_t address, uint32_t value, unsigned width) {
    (void)width;
    switch(address) {
    case 0xffe00000u: m.smr = (uint8_t)value; return;
    case 0xffe00004u: m.brr = (uint8_t)value; return;
    case 0xffe00008u:
        if(m.rx && value != RECEIVE) m.rx = false; /* the receiver stops on a whole byte */
        m.scr = (uint8_t)value;
        if(value == RECEIVE) {
            memset(stored_unread, 0, sizeof stored_unread);
            memset(stored, 0, sizeof stored);
            region_from = m.dar; region_to = m.dar + m.tcr;
            for(uint32_t a = m.dar, n = 0; n < m.tcr && (m.chcr & 1u); ++n, ++a)
                if(line_state[ram_index(a) / LINE] != ABSENT) stop("armed over %08x, a cached line", a);
            m.rx = true;
        }
        return;
    case 0xffe0000cu: m.tdr = (uint8_t)value; return;
    case 0xffe00010u:
        if(m.scr == DUPLEX && (m.ssr & TDRE) && !(value & TDRE)) {m.ssr &= (uint8_t)value; exchange(); return;}
        m.ssr &= (uint8_t)(value | ~(RDRF | ORER | 0x18u));
        if(!(value & RDRF)) m.ssr &= (uint8_t)~RDRF;
        return;
    case 0xffe00018u: m.scmr = (uint8_t)value; return;
    case 0xffe0001cu: if(!m.sptr_stuck) m.sptr = (uint8_t)value; return;
    case 0xffc00004u:
        if((m.stbcr & 1u) && !(value & 1u)) { /* the module restarts at its reset values */
            m.scr = 0; m.smr = 0; m.brr = 0xff; m.scmr = 0; m.ssr = TDRE | TEND; m.rx = false; m.halted = false;
        }
        m.stbcr = (uint8_t)value; return;
    case 0xff80002cu: m.pctra = value; return;
    case 0xff800030u: m.pdtra = (uint16_t)value; return;
    case 0xffa00010u: m.sar = value; return;
    case 0xffa00014u: m.dar = value; return;
    case 0xffa00018u: m.tcr = value; return;
    case 0xffa0001cu: m.chcr = value; return;
    case 0xffa00040u: m.dmaor = value; return;
    }
    stop("write of %08x", address);
}
void sci3_host_settle(unsigned count);
void sci3_host_settle(unsigned count) { (void)count; }
void sci3_host_fence(void);
void sci3_host_fence(void) {}
uint32_t sci3_host_physical(const void *buffer);
uint32_t sci3_host_physical(const void *buffer) { (void)buffer; return 0x0c100000u; }
uint32_t sci3_host_address(const void *buffer);
uint32_t sci3_host_address(const void *buffer) { (void)buffer; return 0; }
void sci3_host_purge(const void *buffer, unsigned bytes);
void sci3_host_purge(const void *buffer, unsigned bytes) { (void)buffer; (void)bytes; }
uint32_t sci3_host_mask(void);
uint32_t sci3_host_mask(void) { return 0xf0u; }
void sci3_host_unmask(uint32_t before);
void sci3_host_unmask(uint32_t before) { (void)before; }

/* ---- a scenario ---- */
static struct kui_loader_sd sd = {.high_capacity = true};
static uint8_t area0[KUI_SCI_STREAM_AREA_BYTES], area1[KUI_SCI_STREAM_AREA_BYTES];
#define GAME_DMA0 0x0c0a0000u
static void reset_all(void) {
    sci3_host_clear();
    memset(&card, 0, sizeof card);
    card.blocks = 1u << 20; card.corrupt_lba = card.bad_token_lba = ~0u;
    card.gap_first = 3000; card.busy = 3;
    memset(&m, 0, sizeof m);
    m.brr = 0xff; m.ssr = TDRE | TEND; m.sptr = 0x00; m.pctra = 0; m.pdtra = 0x80;
    m.dmaor = 1; m.loss_at = m.foreign_at = ~0u; m.step = 97;
    m.sar = m.game[0] = GAME_DMA0; m.dar = m.game[1] = 0x0c0b0000u; m.tcr = m.game[2] = 0; m.chcr = m.game[3] = 0;
    memset(ram, 0x55, sizeof ram);
    memset(line_state, ABSENT, sizeof line_state);
    memset(stored_unread, 0, sizeof stored_unread);
    memset(stored, 0, sizeof stored);
    region_from = region_to = 0;
    if(kui_sci_sd_acquire() != KUI_LOADER_SD_OK) stop("acquire");
    if(kui_sci_stream_open(&sd, area0, area1, false) != KUI_SCI_STREAM_OK) stop("open");
}

/* The test's read: a request for `blocks` card blocks from lba into a 2048-
 * byte-sector destination at dest, served from runs only, the way the
 * scheduler half does (spec 3.6): arm at the next block above what is
 * delivered, take blocks, write each one's output through the cache, arm
 * again after the run ends. Between visits the game runs (`gap` wire bytes).
 * Returns blocks delivered; counts runs armed. */
struct read_result { unsigned blocks, arms, cuts, bad, refused; };
static struct read_result read_request(uint32_t lba, unsigned blocks, uint32_t dest, unsigned gap,
                                       unsigned dirty_lines, unsigned limit_visits) {
    struct read_result out = {0};
    uint32_t next = lba, delivered = 0, resume = 0, taken = 0;
    unsigned short_row = 0;
    /* The game's own dirty lines in the buffer, before the read. */
    for(unsigned i = 0; i < dirty_lines; ++i) {
        uint8_t junk = 0xa5;
        cpu_write(dest + 1024u + i * 4096u, &junk, 1);
    }
    for(unsigned visit = 0; delivered < blocks && visit < limit_visits; ++visit) {
        if(!kui_sci_run_held()) {
            uint32_t from = dest + delivered * 512u, end = dest + blocks * 512u;
            /* The scheduler's rate rule: two short runs in a row, and the
             * next 64 blocks are single blocks. */
            if(next < resume || !kui_sci_run_start(next, from, end)) {
                ++out.refused;
                /* Single blocks would serve the rest; the test reads them
                 * from the card's own data, as the stream would. */
                uint8_t block[512];
                for(unsigned i = 0; i < 512u; ++i) block[i] = data_at(next, i);
                cpu_write(dest + delivered * 512u, block, 512u);
                ++delivered; ++next;
                continue;
            }
            ++out.arms;
            if(sci3_host_run.base < from + 512u) stop("run base %08x below the margin", sci3_host_run.base);
            if(sci3_host_run.base + sci3_host_run.count > end) stop("run past the destination's end");
            if(sci3_host_run.count > 65536u) stop("run over 64 KiB");
        }
        advance(gap);
        for(;;) {
            enum kui_sci_stream_result r;
            uint32_t at;
            const uint8_t *block = kui_sci_run_next(&at, &r);
            if(!block) {
                if(r == KUI_SCI_STREAM_PENDING) break;
                if(r == KUI_SCI_STREAM_RESET) {(void)kui_sci_run_stop(); return out;}
                if(r == KUI_SCI_STREAM_CRC || r == KUI_SCI_STREAM_TOKEN) ++out.bad;
                if(sci3_host_run.cut) ++out.cuts;
                if(kui_sci_run_stop() != KUI_SCI_STREAM_OK) stop("stop after a run's end");
                run_dropped();
                if(taken < 4u) {
                    if(++short_row >= 2u) {short_row = 0; resume = next + 64u;}
                } else short_row = 0;
                taken = 0;
                if(card.corrupt_lba == next) card.corrupt_lba = ~0u;   /* read again, it is good */
                if(card.bad_token_lba == next) card.bad_token_lba = ~0u;
                break;
            }
            if(at != next) stop("run gave block %u, the read needs %u", at, next);
            if(kui_sci_run_live()) ++live_takes; else ++ended_takes;
            for(unsigned i = 0; i < 512u; ++i)
                if(block[i] != data_at(at, i)) stop("block %u byte %u wrong", at, i);
            cpu_write(dest + delivered * 512u, block, 512u);
            ++delivered; ++next; ++taken;
            if(delivered == blocks) {
                if(kui_sci_run_stop() != KUI_SCI_STREAM_OK) stop("stop at the read's end");
                run_dropped();
                break;
            }
        }
    }
    if(kui_sci_run_held() && kui_sci_run_stop() != KUI_SCI_STREAM_OK) stop("final stop");
    out.blocks = delivered;
    return out;
}
static void check_output(uint32_t lba, unsigned blocks, uint32_t dest) {
    cache_flush();
    for(unsigned b = 0; b < blocks; ++b)
        for(unsigned i = 0; i < 512u; ++i)
            if(cpu_read(dest + b * 512u + i) != data_at(lba + b, i)) stop("output block %u byte %u", b, i);
}
/* The port is back as a reception leaves it: idle in the fast setting, the
 * card deselected, the game's channel registers in place. */
static void check_port(bool game_channel) {
    if(m.rx) stop("a reception still runs");
    if(m.scr != DUPLEX || m.brr || m.scmr) stop("not in the fast setting (scr %02x brr %02x scmr %02x)", m.scr, m.brr, m.scmr);
    if(!(m.pdtra & 0x80u)) stop("card still selected");
    if(sci3_host_port.fault) stop("port faulted");
    if(game_channel && (m.sar != m.game[0] || m.dar != m.game[1] || m.tcr != m.game[2] || m.chcr != m.game[3]))
        stop("the game's channel registers are not back");
}

#define DEST 0x8c010000u
static unsigned scenarios;
#define SCENARIO(name) for(int once_ = (scenario = (name), ++scenarios, 1); once_; once_ = 0) \
    if(setjmp(stop_scenario) == 0 && (reset_all(), 1))

int main(int argc, char **argv) {
    static bool quick;
    quick = argc > 1 && !strcmp(argv[1], "quick");
    static unsigned reads;

    SCENARIO("clean: 200 blocks, short and long game gaps") {
        for(unsigned gap = 0; gap <= 40000; gap += 4000) {
            reset_all();
            struct read_result r = read_request(1000, 200, DEST, gap, 0, 100000);
            /* The tail below 4 KiB of room after the margin is single blocks. */
            if(r.blocks != 200 || r.refused > 9u) fail("gap %u: %u blocks, %u refused", gap, r.blocks, r.refused);
            check_output(1000, 200, DEST);
            check_port(true);
            ++reads;
        }
    }
    SCENARIO("a run takes its own card wait: no token wait before arming") {
        card.gap_first = 6000;
        struct read_result r = read_request(50, 64, DEST, 2000, 0, 100000);
        if(r.blocks != 64) fail("%u blocks", r.blocks);
        check_output(50, 64, DEST);
        check_port(true);
        ++reads;
    }
    SCENARIO("irregular gaps between blocks, 1 to 300 bytes") {
        for(uint32_t seed = 1; seed <= 20; ++seed) {
            reset_all();
            card.gap_max = 300; card.gap_seed = seed;
            struct read_result r = read_request(seed * 100u, 150, DEST, 5000, 0, 100000);
            if(r.blocks != 150) fail("seed %u: %u blocks", seed, r.blocks);
            check_output(seed * 100u, 150, DEST);
            check_port(true);
            ++reads;
        }
    }
    SCENARIO("the game's dirty lines in the buffer are purged before arming") {
        struct read_result r = read_request(7, 120, DEST, 3000, 12, 100000);
        if(r.blocks != 120) fail("%u blocks", r.blocks);
        check_output(7, 120, DEST);
        ++reads;
    }
    SCENARIO("a CRC error ends the run; the block is read again") {
        card.corrupt_lba = 1030;
        struct read_result r = read_request(1000, 100, DEST, 4000, 0, 100000);
        if(r.blocks != 100 || r.bad != 1) fail("%u blocks, %u bad", r.blocks, r.bad);
        if(sci3_host_stream.stats.crc_errors != 1) fail("crc count %u", sci3_host_stream.stats.crc_errors);
        check_output(1000, 100, DEST);
        check_port(true);
        ++reads;
    }
    SCENARIO("after a bad block the run gives nothing more, however often asked") {
        for(unsigned kind = 0; kind < 2u; ++kind) {
            reset_all();
            if(kind) card.bad_token_lba = 503; else card.corrupt_lba = 503;
            if(!kui_sci_run_start(500, DEST, DEST + 60u * 512u)) stop("arm");
            advance(200000);
            enum kui_sci_stream_result r; uint32_t at; unsigned got = 0;
            for(unsigned ask = 0; ask < 2000u; ++ask) {
                const uint8_t *block = kui_sci_run_next(&at, &r);
                if(!block) continue;
                if(at != 500u + got) stop("block %u out of order", at);
                for(unsigned i = 0; i < 512u; ++i) if(block[i] != data_at(at, i)) stop("block %u byte %u", at, i);
                ++got;
            }
            if(got != 3u) fail("%s: %u blocks before the bad one, 3 expected", kind ? "token" : "crc", got);
            (void)kui_sci_run_stop();
        }
    }
    SCENARIO("a wrong token ends the run; the block is read again") {
        card.bad_token_lba = 1003;
        struct read_result r = read_request(1000, 40, DEST, 4000, 0, 100000);
        if(r.blocks != 40 || r.bad != 1) fail("%u blocks, %u bad", r.blocks, r.bad);
        check_output(1000, 40, DEST);
        check_port(true);
        ++reads;
    }
    SCENARIO("another owner takes the channel: nothing after is used, its registers stay") {
        m.foreign_at = 9000;
        uint32_t next = 200;
        if(!kui_sci_run_start(next, DEST, DEST + 100u * 512u)) stop("arm");
        advance(20000);
        enum kui_sci_stream_result r;
        uint32_t at;
        unsigned got = 0;
        const uint8_t *block;
        while((block = kui_sci_run_next(&at, &r))) {
            if(at != next) stop("block %u for %u", at, next);
            for(unsigned i = 0; i < 512u; ++i) if(block[i] != data_at(at, i)) stop("block %u byte %u", at, i);
            ++next; ++got;
        }
        if(r == KUI_SCI_STREAM_PENDING || r == KUI_SCI_STREAM_OK) fail("result %d", r);
        if(!sci3_host_stream.stats.foreign) fail("not counted as foreign");
        if(m.sar != 0x0c3f0000u) fail("the other owner's registers were overwritten");
        (void)kui_sci_run_stop();
        if(m.rx || !(m.pdtra & 0x80u)) fail("port not handed back");
        if(got > 9000u / 515u) fail("%u blocks used past the takeover", got);
    }
    SCENARIO("the request ends while the run still goes: stopped, card stopped next") {
        if(!kui_sci_run_start(300, DEST, DEST + 120u * 512u)) stop("arm");
        advance(3000 + 5u * 516u);
        enum kui_sci_stream_result r; uint32_t at;
        while(kui_sci_run_next(&at, &r)) {}
        if(kui_sci_run_stop() != KUI_SCI_STREAM_OK) fail("stop");
        check_port(true);
        if(kui_sci_run_held()) fail("still held");
        unsigned before = card.cmd12;
        if(!kui_sci_run_start(900, DEST, DEST + 40u * 512u)) fail("re-arm");
        if(card.cmd12 != before + 1u) fail("CMD12 not sent before the next CMD18");
        (void)kui_sci_run_stop();
    }
    SCENARIO("refusals: too little room, the channel busy, a run held") {
        if(kui_sci_run_start(10, DEST, DEST + 4096u)) fail("armed with under 4 KiB after the margin");
        m.chcr = 1;
        if(kui_sci_run_start(10, DEST, DEST + 64u * 512u)) fail("armed on a busy channel");
        m.chcr = 0;
        if(!kui_sci_run_start(10, DEST, DEST + 64u * 512u)) fail("not armed");
        if(kui_sci_run_start(10, DEST, DEST + 64u * 512u)) fail("armed twice");
        advance(200000); /* the run fills and ends */
        enum kui_sci_stream_result r; uint32_t at;
        (void)kui_sci_run_next(&at, &r);
        if(kui_sci_run_live() || !kui_sci_run_held()) fail("the full run is not ended and held");
        if(kui_sci_run_start(70, DEST, DEST + 64u * 512u)) fail("armed over an ended run not yet stopped");
        (void)kui_sci_run_stop();
        if(card.cmd18 != 1u) fail("%u CMD18 for one run", card.cmd18);
    }
    SCENARIO("a run never passes 64 KiB, nor the destination's end") {
        if(!kui_sci_run_start(10, DEST, DEST + 400u * 512u)) stop("arm");
        if(sci3_host_run.count != 65536u) fail("count %u", sci3_host_run.count);
        (void)kui_sci_run_stop();
        if(!kui_sci_run_start(10, DEST + 3u, DEST + 30u * 512u + 17u)) stop("arm 2");
        if(sci3_host_run.base % 32u || (sci3_host_run.base + sci3_host_run.count) > DEST + 30u * 512u + 17u ||
           sci3_host_run.base < DEST + 3u + 512u) fail("region %08x+%u", sci3_host_run.base, sci3_host_run.count);
        (void)kui_sci_run_stop();
    }
    SCENARIO("a port that will not take its pins back is refused") {
        m.sptr_stuck = true; m.sptr = 0x00;
        if(kui_sci_run_start(10, DEST, DEST + 64u * 512u)) fail("armed with the pin not latched");
        if(kui_sci_run_held()) fail("held");
    }
    /* A lost byte at every position of a run: whatever is handed over is
     * right, and the read completes with the remaining runs. */
    SCENARIO("a lost byte at every position of a run") {
        uint32_t span = 3000u + 12u * 516u, stride = quick ? 37u : 1u;
        unsigned sweeps = 0;
        for(uint32_t at = 0; at < span; at += stride) {
            reset_all();
            card.gap_max = 9; card.gap_seed = at + 1u;
            m.loss_at = at;
            m.late_take = at & 1u;
            m.step = 1u + at % 211u;
            struct read_result r = read_request(4000, 20, DEST, 1000u + at % 3000u, 0, 100000);
            if(r.blocks != 20) {fail("lost at %u: %u blocks", at, r.blocks); break;}
            check_output(4000, 20, DEST);
            check_port(true);
            ++sweeps;
        }
        printf("  lost byte swept over %u positions\n", sweeps);
        reads += sweeps;
    }
    SCENARIO("the run reads only what the channel has stored, at every step size") {
        for(uint32_t step = 1; step <= 1100; step += quick ? 97 : 13) {
            reset_all();
            m.step = step;
            card.gap_max = 40; card.gap_seed = step;
            struct read_result r = read_request(77, 90, DEST, step * 3u, 2, 100000);
            if(r.blocks != 90) fail("step %u: %u blocks", step, r.blocks);
            check_output(77, 90, DEST);
            ++reads;
        }
    }
    /* The still guard (docs/background-call-spec.md 5.3): a run whose
     * channel stops storing while it still reads as running is ended at the
     * 256th look in a row that finds the same count, not the 255th, keeps
     * what it stored, and the read completes. One that stands for 255 looks
     * and then stores a line goes on. */
    SCENARIO("a run that stands still while it reads as running: ended at the 256th look") {
        for(unsigned resume = 0; resume < 2u; ++resume) {
            reset_all();
            const uint32_t first = 600u, blocks = 60u;
            if(!kui_sci_run_start(first, DEST, DEST + blocks * 512u)) stop("arm");
            advance(3000u + 10u * 516u);
            enum kui_sci_stream_result r; uint32_t at; const uint8_t *block;
            unsigned got = 0;
            /* Take what is whole until the run is waited for, then the wire
             * stands (the channel still reads as running) and the run is
             * looked at until it is waited for again. */
#define TAKE_ALL() \
            while((block = kui_sci_run_next(&at, &r))) { \
                if(at != first + got) stop("block %u for %u", at, first + got); \
                for(unsigned i = 0; i < 512u; ++i) if(block[i] != data_at(at, i)) stop("block %u byte %u", at, i); \
                cpu_write(DEST + got * 512u, block, 512u); \
                ++got; \
            }
            TAKE_ALL();
            m.step = 0;
            TAKE_ALL();
            if(r != KUI_SCI_STREAM_PENDING || !kui_sci_run_live() || !got) stop("not standing live: %d, %u", r, got);
            unsigned so_far = sci3_host_run.still;
            if(so_far > 1u) fail("%u still looks before the stand was looked at", so_far);
            for(unsigned look = so_far; look < 255u; ++look) {
                if(kui_sci_run_next(&at, &r) || r != KUI_SCI_STREAM_PENDING || !kui_sci_run_live())
                    {fail("ended at still look %u", look + 1u); break;}
            }
            if(sci3_host_run.still != 255u || !kui_sci_run_live()) fail("still %u after 255 looks", sci3_host_run.still);
            if(resume) {
                m.step = 97; /* it stores a line: the run goes on */
                advance(1);
                TAKE_ALL();
                if(!kui_sci_run_live() || sci3_host_run.still) fail("a moving run was ended or still counted");
                advance(200000);
                TAKE_ALL();
            } else {
                /* The 256th look ends the reception: what the channel stored
                 * stays readable, the whole blocks first. */
                unsigned before = got;
                TAKE_ALL();
                if(kui_sci_run_live() || !kui_sci_run_held() || r != KUI_SCI_STREAM_OVERRUN)
                    fail("not ended at the 256th still look: live %d result %d", kui_sci_run_live(), r);
                if(got - before > 1u) fail("%u blocks after the end", got - before);
                m.step = 97;
            }
#undef TAKE_ALL
            if(kui_sci_run_stop() != KUI_SCI_STREAM_OK) stop("stop");
            run_dropped();
            struct read_result rest = read_request(first + got, blocks - got, DEST + got * 512u, 3000, 0, 100000);
            if(rest.blocks != blocks - got) fail("%s: %u of the rest", resume ? "resumed" : "ended", rest.blocks);
            check_output(first, blocks, DEST);
            check_port(true);
            ++reads;
        }
    }
    SCENARIO("a healthy run looked at 10,000 times in a row never trips the still guard") {
        m.step = 1; /* the slowest wire: 4 bytes a look, a line every 8 looks */
        if(!kui_sci_run_start(50, DEST, DEST + 130u * 512u)) stop("arm");
        enum kui_sci_stream_result r; uint32_t at; const uint8_t *block;
        unsigned got = 0, most = 0;
        for(unsigned look = 0; look < 10000u; ++look) {
            if((block = kui_sci_run_next(&at, &r))) {
                if(at != 50u + got) stop("block %u for %u", at, 50u + got);
                for(unsigned i = 0; i < 512u; ++i) if(block[i] != data_at(at, i)) stop("block %u byte %u", at, i);
                ++got;
            } else if(r != KUI_SCI_STREAM_PENDING) {fail("result %d at look %u", r, look); break;}
            if(sci3_host_run.still > most) most = sci3_host_run.still;
        }
        if(!kui_sci_run_live() || most > 16u || !got) fail("live %d, most still looks %u, %u blocks", kui_sci_run_live(), most, got);
        if(sci3_host_stream.stats.overruns) fail("%u overruns", sci3_host_stream.stats.overruns);
        (void)kui_sci_run_stop();
    }
    printf("blocks taken while their run still received: %u; after it ended: %u\n", live_takes, ended_takes);
    if(!live_takes || !ended_takes) fail("both kinds of take must occur");
    printf("%u scenarios, %u reads, %u failures\n", scenarios, reads, failures);
    return failures ? 1 : 0;
}
