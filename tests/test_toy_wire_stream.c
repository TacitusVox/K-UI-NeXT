/* SPDX-License-Identifier: GPL-3.0-only
 * Host model for the Toy Commander Test 68 card stream. It runs the real
 * src/loader/toy_wire_stream.c against a small register model of the SCI
 * receiver, DMAC channel 1, the spare TMU channels and a card in an open
 * CMD18, and checks every block the ring reader hands on against the card.
 *
 * What the model encodes (established on the console by earlier tests and
 * documented in sci_stream.c and toy_wire_probe.c): bytes arrive
 * bit-reversed; the receiver holds one byte; if it is still full when the
 * next byte completes, that byte is lost, ORER is set and the clock stops;
 * the channel may still take the held byte late; behind an exhausted count
 * one byte is held and the next overruns; after an overrun the SCI must be
 * reset through module standby before it receives again. The wire advances
 * in pieces of random length, so the reader also sees runs still in flight.
 *
 * Checked on every block, over stall patterns from none to far denser than
 * Test 67 measured, card gaps of 0 to 37 bytes, and data full of idle- and
 * token-looking bytes: blocks come in card order, none skipped or repeated.
 * A block is judged by where the stream took it from: from its own place
 * every byte not listed as lost equals the card's, and a block handed on
 * with no lost byte after a whole CRC16 is never from another. A wrong
 * block, one read from beside its place, is handed on only in the one
 * corner the design leaves to the caller's sector check: behind a byte
 * lost between blocks, and only when its CRC16 was not taken whole. That
 * is one with lost bytes listed (a single one where the CRC16 could not
 * place it and no other reading was open), one whose CRC16 itself lost a
 * byte, or one whose single lost byte the CRC16 seemed to explain, which
 * the remainder of wrong bytes does once in 256 times at large
 * (toy_wire_stream.h; it is why the caller confirms a rebuilt byte from
 * its sector's P parity, or else passes the sector through its EDC).
 * The test counts each kind and makes the last two by construction. Under
 * the model's token-only answer to the bit order question, blocks with
 * lost bytes go on with every byte the other way round until a whole
 * block exposes the answer: those are counted apart.
 *
 * Up to Test 75 the model clocked a byte with every look at the receiver's
 * status, and its twelve courses met the first kind only; the test then
 * said that no other was possible, which it never was entitled to. Test
 * 76's review made the clock a byte for every fourth look, and the courses
 * changed. The second kind came up in the twelve courses of every build
 * that paces its visits and does not end a stream at once (Tests 72 to
 * 75). The third came up in the same test built without the sanitizers,
 * where the stall draw then took its two numbers in another order, and
 * comes up in longer runs. The stream is as it was: toy_wire_stream.h has
 * said since Test 74 what a rebuilt block is worth, and the window has
 * checked accordingly.
 *
 * This is a model, not a Dreamcast: it checks logic and accounting, never
 * bus timing. */
#include "toy_wire_stream.h"
#if KUI_TOY_ROUTE_REBIND
#include "kui/native_sdk_sci_runtime.h"
#if KUI_NATIVE_LATE_ROUTE
#include "kui/native_sdk_sci_late.h"
#endif
#endif
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PHYS 0x0c500000u
static struct {
    uint8_t smr, brr, scr, ssr, rdr, scmr, sptr, stbcr, tstr;
    uint16_t pdtr, ipra, tcr[3];
    uint32_t tcor[3], tcnt[3], sar, dar, count, chcr, dmaor, slots[64], tcnt0;
    uint16_t frqcr;
} hw;
static _Alignas(32) uint8_t ring[KUI_WIRE_RING_BYTES];
/* The tables, and with Test 76's APART a block buffer's room before them
 * and another behind them. */
static _Alignas(32) uint8_t table_room[KUI_WIRE_BLOCK_BYTES + KUI_WIRE_TABLE_BYTES + KUI_WIRE_BLOCK_BYTES];
#define tables (table_room + KUI_WIRE_BLOCK_BYTES)
static uint32_t seed = 1;
static uint32_t rnd(void) { seed = seed * 1664525u + 1013904223u; return seed >> 8; }
static uint8_t rev8(uint8_t x) { uint8_t r = 0; for(int i = 0; i < 8; ++i) if(x & 1 << i) r |= 0x80 >> i; return r; }
static uint16_t crc16(const uint8_t *p, unsigned n) {
    uint16_t c = 0;
    for(unsigned i = 0; i < n; ++i) { c ^= (uint16_t)(p[i] << 8); for(int b = 0; b < 8; ++b) c = (uint16_t)(c & 0x8000 ? c << 1 ^ 0x1021 : c << 1); }
    return c;
}
/* ---- card: blocks with per-block gap, adversarial data ---- */
#define BLOCKS 60000u
static uint8_t gap_of(uint32_t b) { uint32_t x = b * 2654435761u; x ^= x >> 15; unsigned g = x % 37u; return (uint8_t)(x % 97u == 0 ? 0 : g + 1u); }
static uint8_t data_byte(uint32_t b, unsigned i) {
    uint32_t x = (b * 40503u + 7u) ^ (i * 2654435761u); x ^= x >> 13; x *= 0x5bd1e995u; x ^= x >> 15;
    if(b % 7u == 3u && i < 3u) return i < 2u ? 0xff : 0xfe;     /* FF FF FE ... */
    if(b % 11u == 5u && i == 0u) return 0xfe;
    if(b % 13u == 6u) return 0xff;                                /* a block of idle-looking bytes */
    if((x & 0x1f) == 7) return 0xff;
    if((x & 0x1f) == 9) return 0xfe;
    return (uint8_t)(x >> 8);
}
static uint32_t card_block, card_at; /* position inside [gap][FE][512][2] of card_block */
static bool card_token;              /* the byte just clocked out was a block's token */
static uint64_t clocked;
/* Test 69's note: one block's last idle byte replaced by something else. */
static uint32_t stray_block;
static uint8_t stray_value;
static uint8_t card_byte(void) {
    const unsigned gap = gap_of(card_block);
    uint8_t v;
    if(stray_block && card_block == stray_block && card_at + 1u == gap) v = stray_value;
    else if(card_at < gap) v = 0xff;
    else if(card_at == gap) v = 0xfe;
    else if(card_at <= gap + 512u) v = data_byte(card_block, card_at - gap - 1u);
    else { uint8_t d[512]; for(unsigned i = 0; i < 512u; ++i) d[i] = data_byte(card_block, i); uint16_t c = crc16(d, 512u); v = card_at == gap + 513u ? (uint8_t)(c >> 8) : (uint8_t)c; }
    card_token = card_at == gap;
    if(++card_at == gap + 515u) { card_at = 0; ++card_block; }
    ++clocked;
    return v;
}
/* ---- wire ---- */
static unsigned stall_percent_dense = 0, dense_left = 0, stall_every = 0;
static uint32_t until_stall;
static bool receiving(void) { return hw.scr == 0x50 && !(hw.ssr & 0x20) && !(hw.pdtr & 0x80) && !(hw.stbcr & 1); }
static unsigned long overruns;
/* Test 71's diagnostics: one stall, this many bytes on, at whose overrun
 * the channel takes the held byte while the receiver still shows it full,
 * so that the reader stores it a second time. Not something the earlier
 * tests established the hardware does; the console's notes look like it. */
static uint32_t twice_in;
static bool twice_now;
/* Test 74's question to the console, in three answers: the receiver ignores
 * SCSCMR1.SDIR (0), delivers every byte MSB first while it is set (1), or
 * delivers only the token that way and the rest as before (2), which no
 * hardware is known to do and the stream must still not be fooled by. */
static unsigned sdir_answer;
static unsigned looks;      /* at the receiver's status */
/* Card bytes to lose, each a block and a place in its frame of gap, token,
 * data and CRC16: the byte before it stalls, so that it is the one that
 * overruns. */
static struct { uint32_t block, at; } lose[32];
static unsigned lose_count;
#if KUI_TOY_WIRE_TIMER
/* Test 81: the title whose SDK table the stream is given, as the low
 * resident holds it: its vector base and the callback its unused entries
 * hold. The table lies 0x200 behind the vector base that is live, here
 * as in every title the cold stage admits. Toy Commander's by default. */
static uint32_t title_vbr = 0x8c00f400u, title_default = 0x8c0be408u, live_vbr = 0x8c00f400u;
/* Test 104: a title that moves its vector base leaves the table the stream
 * was given where it was. Zero: the table is at the live base. */
static uint32_t held_vbr;
#define LIVE_VBR live_vbr
#define TABLE ((held_vbr ? held_vbr : live_vbr) + 0x200u)
/* Test 104: every write to a timer, to the priorities and to the table can
 * be written out, each with the part of a stream's life it came in: its
 * beginning (B), its end (E) or between them (R). The same courses built
 * with and without the rule are compared by these
 * (tests/test_toy_wire_whose_writes.py). */
static FILE *write_log;
static char log_phase = 'R';
static bool log_began;
#if KUI_TOY_WIRE_WHOSE
#if !KUI_TOY_CDDA_WAIT
#error "The rule's scenarios use the fixed wait of Test 101"
#endif
/* What the streams of one session know of the title's timers. */
#if KUI_TOY_ROUTE_REBIND
/* The serial route's re-bind keeps its record in the same memory, which
 * it is given as the report's (docs/cdda-sci-route-rebind-spec.md, 2.9). */
static struct kui_toy_wire_report route_report;
#define timers route_report.timers
#else
static struct kui_wire_timers timers;
#endif
#define wire_begin(w, n, ring, tables, sptr, callback) \
    (log_phase = 'B', log_began = kui_wire_start(w, n, ring, tables, sptr, callback, title_vbr, title_default, &timers), \
     log_phase = 'R', log_began)
/* The writes and the reads of a scenario, in their order. */
static struct { uint32_t a, v; } journal[96];
static uint32_t looked[96];
static unsigned journal_n, looked_n;
/* TMU2 underflows just before the k-th read from now of a timer, the table
 * or the vector base: its flag set, its count begun again from its reload. */
static unsigned underflow_before;
/* How a register may read back other than written: a control written with
 * the underflow interrupt on shows another bit too; a count reads back one
 * less; a reload of the title's reads back with its lowest bit set. Not
 * something the console is known to do. */
static bool quirk_control, quirk_count, quirk_reload;
/* The port does not take the latch a stream's start writes: the start fails. */
static bool port_stuck;
static void timer_reads(uint32_t a) {
    if(underflow_before && !--underflow_before) { hw.tcr[2] |= 0x0100u; hw.tcnt[2] = hw.tcor[2] - 5u; }
    if(looked_n < 96u) looked[looked_n++] = a;
}
#else
#define wire_begin(w, n, ring, tables, sptr, callback) \
    (log_phase = 'B', log_began = kui_wire_start(w, n, ring, tables, sptr, callback, title_vbr, title_default), \
     log_phase = 'R', log_began)
#endif
#else
#define LIVE_VBR 0x8c00f400u
#define TABLE 0x8c00f600u
#define wire_begin kui_wire_start
#endif
/* The console as it is when a title is launched. */
static void hw_new(void) {
    memset(&hw, 0, sizeof hw);
#if KUI_TOY_WIRE_WHOSE
    memset(&timers, 0, sizeof timers);
    held_vbr = 0; underflow_before = 0; quirk_control = quirk_count = quirk_reload = port_stuck = false;
#endif
}
#if KUI_TOY_ROUTE_REBIND
/* The serial route's re-bind (docs/cdda-sci-route-rebind-spec.md): the low
 * reader's entry word, its descriptor and its region word, as the reader
 * at 2169b7ca8619 has them; the reader's region, its place as the region
 * word names it; and an uncached read-back that may not show a write
 * (VERIFY). Any other read of the low reader's memory stops the fixture. */
#define ROUTE_BASE 0x8c004000u
#define ROUTE_LIMIT 0x8c007e80u
#define ROUTE_DESCRIPTOR 0x8c007de8u
#define ROUTE_CALLBACK 0x8c0072e4u
#define ROUTE_STORAGE 0x8c007e14u
#define ROUTE_REGION 0x8c4bf000u
static struct { uint32_t entry, words[5], storage, region; } low;
static _Alignas(32) uint8_t route_region[0x540];
/* Nonzero: what the uncached view of both entries shows, whatever was
 * written. */
static uint32_t route_stuck;
uint32_t kui_wire_test_low_base(void) { return ROUTE_BASE; }
uint32_t kui_wire_test_low_limit(void) { return ROUTE_LIMIT; }
uint32_t kui_wire_test_saved_offset(void) { return KUI_NATIVE_SDK_SCI_COOKIE_OFFSET; }
#if KUI_NATIVE_LATE_ROUTE
/* The late route bind (docs/cdda-f1-later-round-3-spec.md 3.5): the
 * waiting route's record is the region's first eight words; the late rule
 * reads the title's live copy of its vector (VBR + 0x600, 24 words) and the
 * vector in its image (a full family's, the word before it besides). Every
 * such read is counted. */
uint32_t kui_wire_test_late_offset(void) { return KUI_NATIVE_SDK_SCI_LATE_OFFSET; }
#define LATE_VECTOR 0x8c1da1d4u
static uint32_t late_copy[24], late_image[25];
static unsigned late_reads;
static bool late_read(uint32_t a, uint32_t *value) {
    if(a - (title_vbr + 0x600u) < sizeof late_copy && !(a & 3u)) {
        *value = late_copy[(a - (title_vbr + 0x600u)) / 4u]; ++late_reads; return true;
    }
    if(a - (LATE_VECTOR - 4u) < sizeof late_image && !(a & 3u)) {
        *value = late_image[(a - (LATE_VECTOR - 4u)) / 4u]; ++late_reads; return true;
    }
    return false;
}
#endif
static bool route_read(uint32_t a, uint32_t *value) {
#if KUI_NATIVE_LATE_ROUTE
    if(late_read(a, value)) return true;
#endif
    if(a >= ROUTE_BASE && a < ROUTE_LIMIT) {
        if(a == ROUTE_BASE + 36u) *value = low.entry;
        else if(a - low.entry < 20u && !(a & 3u)) *value = low.words[(a - low.entry) / 4u];
        else if(a == low.storage) *value = low.region;
        else { fprintf(stderr, "low reader read %08x\n", a); abort(); }
        return true;
    }
    if((a & 0x20000000u) && (a ^ 0x20000000u) >= TABLE && (a ^ 0x20000000u) < TABLE + 0x100u) {
        *value = route_stuck ? route_stuck : hw.slots[((a ^ 0x20000000u) - TABLE) / 4u];
        return true;
    }
    return false;
}
#endif
#if KUI_TOY_CDDA_RUN
/* docs/cdda-run-spec.md 6.1: a run's reception lands in an area of its own
 * (the game's buffer on the console), not in the ring. */
#define RUN_PHYS 0x0c600000u
static _Alignas(32) uint8_t run_area[8192];
/* The port does not take the latch a run's arm writes; the module reset
 * the hand-back asks for does not happen. */
static bool run_port_stuck, run_standby_stuck;
#endif
/* Where the channel's next byte goes. */
static uint8_t *dma_at(uint32_t dar) {
#if KUI_TOY_CDDA_RUN
    if(dar >= RUN_PHYS && dar < RUN_PHYS + sizeof run_area) return &run_area[dar - RUN_PHYS];
#endif
    assert(dar >= PHYS && dar < PHYS + KUI_WIRE_RING_BYTES);
    return &ring[dar - PHYS];
}
static void shift_one(void) {
    const uint32_t now_block = card_block, now_at = card_at;
    const uint8_t sent = card_byte();
    uint8_t wire = (hw.scmr & 8u) && (sdir_answer == 1u || (sdir_answer == 2u && card_token)) ? sent : rev8(sent);
    bool stall = false;
    if(twice_in && !--twice_in) { stall = true; twice_now = true; }
    for(unsigned i = 0; i < lose_count; ++i) if(lose[i].block == now_block && lose[i].at == now_at + 1u) stall = true;
    if(stall_every) { if(!until_stall--) { stall = true; if(dense_left) { --dense_left; const uint32_t within = rnd() % 100u < 41u ? 15u : 63u; until_stall = 1u + rnd() % within; } else { until_stall = rnd() % 100u < stall_percent_dense ? (dense_left = 3u + rnd() % 30u, 1u + rnd() % 40u) : 64u + rnd() % (2u * stall_every); } } }
    bool dma = (hw.chcr & 3u) == 1u && hw.count && hw.sar == 0x1fe00014u && (hw.dmaor & 7u) == 1u;
    if(dma && !stall && !(hw.ssr & 0x40)) {
        *dma_at(hw.dar) = wire; ++hw.dar; if(!--hw.count) hw.chcr |= 2u;
    } else if(!(hw.ssr & 0x40)) { hw.rdr = wire; hw.ssr |= 0x40; }
    else { hw.ssr |= 0x20; ++overruns;
        if(twice_now) {
            twice_now = false;
            assert(dma);
            *dma_at(hw.dar) = hw.rdr; ++hw.dar; if(!--hw.count) hw.chcr |= 2u;
        } else
        /* the channel, back on the bus, may still take the held byte */
        if(dma && (rnd() & 1u)) { *dma_at(hw.dar) = hw.rdr; ++hw.dar; if(!--hw.count) hw.chcr |= 2u; hw.ssr &= (uint8_t)~0x40; } }
}
static void pump(unsigned n) { while(n-- && receiving()) shift_one(); }
uint32_t kui_wire_test_read(uint32_t a, unsigned width) {
    (void)width;
#if KUI_TOY_WIRE_WHOSE
    if(a == 0xffd80004u || (a >= 0xffd80014u && a < 0xffd8002cu) || (a >= TABLE && a < TABLE + 0x100u)) timer_reads(a);
#endif
#if KUI_TOY_ROUTE_REBIND
    uint32_t route_word;
    if(route_read(a, &route_word)) return route_word;
#endif
    switch(a) {
    case 0xffc00000u: return hw.frqcr;
    case 0xffe00000u: return hw.smr; case 0xffe00004u: return hw.brr; case 0xffe00008u: return hw.scr;
    /* Time passes with every poll: a byte for every fourth, since a look
     * at the status is far shorter than a byte on the wire. */
    case 0xffe00010u: if(receiving() && !(++looks & 3u)) shift_one(); return hw.ssr;
    case 0xffe00014u: return hw.rdr; case 0xffe00018u: return hw.scmr; case 0xffe0001cu: return hw.sptr;
    case 0xffc00004u: return hw.stbcr; case 0xff800030u: return hw.pdtr;
    case 0xffa00010u: return hw.sar; case 0xffa00014u: return hw.dar; case 0xffa00018u: return hw.count; case 0xffa0001cu: return hw.chcr;
    case 0xffa00040u: return hw.dmaor; case 0xffd00004u: return hw.ipra; case 0xffd80004u: return hw.tstr;
    case 0xffd8000cu: return hw.tcnt0 -= 3u;
    default: break;
    }
    if(a >= 0xffd80008u && a < 0xffd8002cu) { unsigned k = (a - 0xffd80008u) / 12u, f = (a - 0xffd80008u) % 12u; return f == 0 ? hw.tcor[k] : f == 4 ? hw.tcnt[k] : hw.tcr[k]; }
    if(a >= TABLE && a < TABLE + 0x100u) return hw.slots[(a - TABLE) / 4u];
    fprintf(stderr, "read %08x\n", a); abort();
}
static bool stale;
#if KUI_TOY_CDDA_RUN
/* Every write of a run's card step, in its order, while asked for. */
static bool run_log_on;
static struct { uint32_t a, v; } run_log[64];
static unsigned run_log_n;
#endif
void kui_wire_test_write(uint32_t a, uint32_t v, unsigned width) {
    (void)width;
#if KUI_TOY_CDDA_RUN
    if(run_log_on) { assert(run_log_n < 64u); run_log[run_log_n].a = a; run_log[run_log_n++].v = v; }
#endif
#if KUI_TOY_WIRE_TIMER
    if(a == 0xffd00004u || a == 0xffd80004u || (a >= 0xffd80014u && a < 0xffd8002cu) || (a >= TABLE && a < TABLE + 0x100u)) {
        if(write_log) fprintf(write_log, "%c %08x %08x\n", log_phase, a, v);
#if KUI_TOY_WIRE_WHOSE
        if(journal_n < 96u) { journal[journal_n].a = a; journal[journal_n++].v = v; }
#endif
    }
#endif
    switch(a) {
    case 0xffe00000u: hw.smr = (uint8_t)v; return; case 0xffe00004u: hw.brr = (uint8_t)v; return;
    case 0xffe00008u:
        if(v == 0x50) { assert(!stale && hw.sptr == 0x83 && !(hw.pdtr & 0x80) && hw.chcr == 0x4911u && hw.count); }
        /* The receiver is only ever switched off once it has stopped by
         * itself, at an overrun: the card is then on a whole byte. */
        if(v != 0x50) assert(!receiving());
        /* Command framing never runs with the bit order changed. */
        if(v == 0x30) assert(!hw.scmr);
        hw.scr = (uint8_t)v; return;
    case 0xffe00010u: if((hw.ssr & 0x20) && !(v & 0x20)) stale = true; hw.ssr = (uint8_t)((hw.ssr & (v | ~0xf8u)) | (hw.ssr & 0x04u)); return;
    case 0xffe00018u:
        /* Written only with the SCI stopped, and only zero or SDIR. */
        assert(!hw.scr && (v == 0 || v == 8) && (KUI_TOY_WIRE_MSB || !v));
        hw.scmr = (uint8_t)v; return;
#if KUI_TOY_CDDA_RUN
    case 0xffe0001cu:
        if(run_port_stuck) v &= ~0x80u;
#if KUI_TOY_WIRE_WHOSE
        hw.sptr = (uint8_t)(port_stuck ? v & ~0x80u : v); return;
#else
        hw.sptr = (uint8_t)v; return;
#endif
#elif KUI_TOY_WIRE_WHOSE
    case 0xffe0001cu: hw.sptr = (uint8_t)(port_stuck ? v & ~0x80u : v); return;
#else
    case 0xffe0001cu: hw.sptr = (uint8_t)v; return;
#endif
    /* The module reset is not relied on to clear SDIR: it is zero already. */
    case 0xffc00004u:
#if KUI_TOY_CDDA_RUN
        if(run_standby_stuck) return;
#endif
        if(!(hw.stbcr & 1u) && (v & 1u)) { assert(!hw.scmr); hw.scr = 0; hw.smr = 0; hw.brr = 0xff; hw.ssr = 0x84; hw.rdr = 0; stale = false; } hw.stbcr = (uint8_t)v; return;
    case 0xff800030u: hw.pdtr = (uint16_t)v; return;
    case 0xffa00010u: hw.sar = v; return; case 0xffa00014u: hw.dar = v; return; case 0xffa00018u: hw.count = v; return;
    /* The channel's end flag is cleared by writing it as zero, never set by writing it. */
    case 0xffa0001cu: hw.chcr = (v & ~2u) | (hw.chcr & v & 2u); return;
    case 0xffd00004u: hw.ipra = (uint16_t)v; return; case 0xffd80004u: hw.tstr = (uint8_t)v; return;
    default: break;
    }
#if KUI_TOY_WIRE_WHOSE
    /* Test 104: the underflow flag as the processor's manual has it:
     * cleared by writing it as zero, never set by writing it. */
    if(a >= 0xffd80014u && a < 0xffd8002cu) {
        unsigned k = (a - 0xffd80008u) / 12u, f = (a - 0xffd80008u) % 12u;
        if(f == 0) hw.tcor[k] = quirk_reload && v != 0xffffffffu ? v | 1u : v;
        else if(f == 4) hw.tcnt[k] = quirk_count ? v - 1u : v;
        else hw.tcr[k] = (uint16_t)((v & ~0x0100u) | (hw.tcr[k] & v & 0x0100u) | (quirk_control && (v & 0x20u) ? 0x0200u : 0u));
        return;
    }
#else
    if(a >= 0xffd80014u && a < 0xffd8002cu) { unsigned k = (a - 0xffd80008u) / 12u, f = (a - 0xffd80008u) % 12u; if(f == 0) hw.tcor[k] = v; else if(f == 4) hw.tcnt[k] = v; else hw.tcr[k] = (uint16_t)v; return; }
#endif
    if(a >= TABLE && a < TABLE + 0x100u) { hw.slots[(a - TABLE) / 4u] = v; return; }
    fprintf(stderr, "write %08x\n", a); abort();
}
void kui_wire_test_settle(unsigned n) { (void)n; }
void kui_wire_test_fence(void) {}
uint32_t kui_wire_test_physical(const void *p) {
#if KUI_TOY_ROUTE_REBIND
    if(p == route_region) return ROUTE_REGION & 0x1fffffffu;
#endif
    assert(p == ring); return PHYS;
}
uint32_t kui_wire_test_vbr(void) {
#if KUI_TOY_WIRE_WHOSE
    timer_reads(0u);
#endif
    return LIVE_VBR;
}
void kui_wire_test_purge(const void *p, unsigned n) { assert(p == ring && n == KUI_WIRE_RING_BYTES); }
#if KUI_TOY_WIRE_RING
/* Test 75 reads the ring through the cache. This is the ring as a cache
 * that never lets go of a line would show it: each line holds what memory
 * held when the reader last dropped it, and until its first drop nothing
 * the card ever sent. A line read without being dropped first gives the
 * reader old bytes, which the checks on every word run then meet. */
static _Alignas(32) uint8_t seen[KUI_WIRE_RING_BYTES];
static unsigned long drops;
const uint8_t *kui_wire_test_view(const uint8_t *area) { assert(area == ring); return seen; }
void kui_wire_test_drop(const uint8_t *line) {
    /* Any address inside the line names it, as for the instruction. */
    assert(line >= seen && line < seen + sizeof(seen));
    const size_t at = (size_t)(line - seen) & ~(size_t)31u;
    memcpy(seen + at, ring + at, 32u);
    ++drops;
}
#endif

static struct kui_wire_stream w;
static struct kui_wire_counters n;
/* A stream is given up. How long the card is clocked on if it was
 * receiving: up to Test 75 until the run's own next overrun, which is up
 * to a segment away; with Test 76's QUIT the byte the receiver then holds
 * and the one that overruns it. */
static unsigned long stops_receiving, stop_bytes, stop_most;
#if KUI_TOY_WIRE_APART
static unsigned long apart[2];      /* blocks taken into the first buffer and into the second */
#endif
static bool stream_stop(void) {
    const uint64_t before = clocked;
    const bool ran = w.state == KUI_WIRE_RUN;
#if KUI_TOY_WIRE_TIMER
    log_phase = 'E';
#endif
    const bool usable = kui_wire_stop(&w);
#if KUI_TOY_WIRE_TIMER
    log_phase = 'R';
#endif
    const unsigned long waited = (unsigned long)(clocked - before);
    if(ran) {
        ++stops_receiving;
        stop_bytes += waited;
        if(waited > stop_most) stop_most = waited;
#if KUI_TOY_WIRE_QUIT
        assert(waited <= 2u);
#endif
    } else assert(!waited);
    return usable;
}
static void command_framing(void) { hw.scr = 0x30; hw.smr = 0x80; hw.brr = 0; hw.scmr = 0; hw.ssr = 0x84; hw.sptr = 0x05; hw.pdtr |= 0x80; hw.chcr = 0; stale = false; }
static bool timer_armed(void) { return w.mode && (hw.tstr & (1u << w.mode)) && (hw.tcr[w.mode] & 0x20); }

/* By construction: the card from block `first` on with the listed bytes
 * lost and no other stall, no timer free (a wait ends at the next call),
 * the receiver's answer to the bit order question as given. */
static void construct_start(uint32_t first, unsigned answer, bool counters) {
    seed = 31u;
    hw_new(); hw.dmaor = 0x8201u; hw.tstr = 6u;
    for(unsigned i = 0; i < 64; ++i) hw.slots[i] = 0x8c0be408u;
    stall_every = 0; until_stall = 100u; dense_left = 0;
    sdir_answer = answer;
    card_block = first; card_at = 0;
    memset(&w, 0, sizeof w);
    if(counters) memset(&n, 0, sizeof n);
    command_framing();
    memset(ring, 0xa5, sizeof ring);
    assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u));
}
/* Blocks, until `want` have come or the stream says something else. */
static enum kui_wire_parse construct_take(unsigned want, struct kui_wire_block *b, unsigned *came) {
    enum kui_wire_parse p = KUI_WIRE_NEED;
    for(unsigned turn = 0; turn < 100000u && p >= KUI_WIRE_NEED && *came < want; ++turn) {
        pump(1u + rnd() % 3000u);
        kui_wire_service(&w);
        while(*came < want && (p = kui_wire_next(&w, b)) == KUI_WIRE_BLOCK) ++*came;
    }
    return p;
}
static void lose_byte(uint32_t block, uint32_t at) {
    /* The byte before it stalls: it has to be one the card sends in the same block. */
    assert(at && lose_count < sizeof lose / sizeof lose[0]);
    lose[lose_count].block = block; lose[lose_count++].at = at;
}

#if KUI_TOY_WIRE_TIMER
/* Test 81. What keeps the stream from a timer, each by itself, in a title
 * that is not Toy Commander: with everything in place it takes TMU2. */
static unsigned timer_of(unsigned title_does, uint32_t callback) {
    const bool claimed = title_does == 1u;
    memset(&w, 0, sizeof w); memset(&n, 0, sizeof n);
    command_framing();
    memset(ring, 0xa5, sizeof ring);
    /* (5 to 7: the stream's first run is cut after a few bytes.) */
    lose_count = 0;
    if(title_does >= 5u) lose_byte(1u, 20u);
    assert(wire_begin(&w, &n, ring, tables, 0x05, callback));
    const unsigned mode = w.mode;
    /* Whatever it took its entry holds the stream's callback, and the
     * title's own word again once the stream is stopped. */
    const uint32_t before = mode ? hw.slots[16u + mode] : 0u;
    assert(!mode || before == 0x8c421234u);
    for(unsigned k = 0; k < 400u && !(hw.ssr & 0x20); ++k) shift_one();
    lose_count = 0;
    /* The stream stopped under a wait of its own that stands armed: the
     * timer is the stream's to stop there, and goes back as found. */
    if(title_does >= 5u) {
        assert(mode && (hw.ssr & 0x20));
        kui_wire_service(&w);
        assert(w.state == KUI_WIRE_WAIT && timer_armed() && n.waits == 1u);
    }
    /* The title's table set up anew under that wait: every entry holds
     * the title's default again, the stream's callback is gone, and no
     * handler of the title's has come in its place. The timer still
     * runs as the stream armed it, and nothing would answer it: it is
     * the stream's to stop, at its end (6) or at its next look (7), and
     * goes back as found. */
    if(title_does >= 6u) hw.slots[16u + mode] = title_default;
    if(title_does == 7u) {
        kui_wire_service(&w);
        assert(w.mode == 0u && w.state == KUI_WIRE_WAIT && !(hw.tstr & (1u << mode)) &&
            !(hw.tcr[mode] & 0x0020u) && !((hw.ipra >> (12u - 4u * mode)) & 15u));
    }
    /* A title that starts the timer under the stream's entry, set up as
     * it wants it, has a running timer: the stream's end does not stop it
     * or write it, and gives the entry and its own priority back. */
    if(title_does == 4u) {
        assert(mode);
        hw.tcor[mode] = 0x00054321u; hw.tcnt[mode] = 0x00012345u; hw.tcr[mode] = 0x0004u;
        hw.tstr |= (uint8_t)(1u << mode);
    }
    /* A title that puts a handler of its own there meanwhile keeps it,
     * and the priority it runs at is no longer the stream's to take
     * away. */
    if(claimed) { assert(mode); hw.slots[16u + mode] = 0x8c123456u; }
    /* A priority the title has given the timer meanwhile, the entry still
     * the stream's, is the title's too: the stream takes away only its
     * own. And one the title's SDK has cleared for it stays cleared. */
    if(title_does == 2u) { assert(mode); hw.ipra = (uint16_t)((hw.ipra & ~(15u << (12u - 4u * mode))) | 5u << (12u - 4u * mode)); }
    if(title_does == 3u) { assert(mode); hw.ipra = 0u; }
    assert(kui_wire_stop(&w) && w.mode == 0u);
    if(mode) assert(hw.slots[16u + mode] == (claimed ? 0x8c123456u : title_default) &&
        ((hw.ipra >> (12u - 4u * mode)) & 15u) == (claimed ? 1u : title_does == 2u ? 5u : 0u));
    if(title_does == 4u) assert((hw.tstr & (1u << mode)) && hw.tcor[mode] == 0x00054321u &&
        hw.tcnt[mode] == 0x00012345u && hw.tcr[mode] == 0x0004u);
    return mode;
}
/* A title that starts the timer under the stream's entry with its
 * underflow interrupt on, and has no handler of its own in the table
 * yet: the underflow reaches the stream's callback outside any wait of
 * the stream's. It is not the stream's to answer: the timer runs on as
 * the title set it, its flag standing, and the entry and the stream's
 * priority go back, so that the underflow waits for whoever the title
 * gives the timer to. The stream goes on without a timer. */
static void timer_underflow(void) {
    seed = 171u;
    hw_new(); hw.dmaor = 0x8201u; hw.tstr = 3u;
    title_vbr = live_vbr = 0x8c1ad400u; title_default = 0x8c1add0cu;
    for(unsigned i = 0; i < 64; ++i) hw.slots[i] = title_default;
    stall_every = 0; until_stall = 100u; dense_left = 0; sdir_answer = 0;
    card_block = 1; card_at = 0;
    memset(&w, 0, sizeof w); memset(&n, 0, sizeof n);
    command_framing();
    memset(ring, 0xa5, sizeof ring);
    assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u) && w.mode == 2u);
    for(unsigned k = 0; k < 400u && !(hw.ssr & 0x20); ++k) shift_one();
    assert(w.state == KUI_WIRE_RUN && !(hw.ssr & 0x20));
    hw.tcor[2] = 0x00054321u; hw.tcnt[2] = 0x00012345u; hw.tcr[2] = 0x0124u; hw.tstr |= 4u;
    kui_wire_timer(&w);
    assert(w.mode == 0u && w.state == KUI_WIRE_RUN);
    assert(hw.tstr == 7u && hw.tcor[2] == 0x00054321u && hw.tcnt[2] == 0x00012345u && hw.tcr[2] == 0x0124u);
    assert(hw.slots[18] == title_default && hw.slots[17] == title_default && !hw.ipra);
    /* And the stream reads on. */
    unsigned came = 0;
    for(unsigned turn = 0; turn < 2000u && came < 20u; ++turn) {
        struct kui_wire_block b;
        pump(1u + rnd() % 2000u);
        kui_wire_service(&w);
        while(kui_wire_next(&w, &b) == KUI_WIRE_BLOCK) ++came;
    }
    assert(came >= 20u && w.state != KUI_WIRE_FAULT);
    assert(kui_wire_stop(&w));
    assert(hw.tstr == 7u && hw.tcor[2] == 0x00054321u && hw.tcnt[2] == 0x00012345u && hw.tcr[2] == 0x0124u);
    assert(hw.slots[18] == title_default && !hw.ipra);
    title_vbr = live_vbr = 0x8c00f400u; title_default = 0x8c0be408u;
}
/* A stream that ends in a fault, its channel taken from it: the timer
 * goes back there and then, by the rule of every other end. Still the
 * stream's (0): whole, as it was found. The title's by now, with a
 * handler of its own, a priority and running (1): not a bit of it is
 * written. Started by the title under the stream's entry (2): the entry
 * and the stream's priority go back, the timer runs on as the title set
 * it. */
static void timer_fault(unsigned how) {
    seed = 151u + how;
    hw_new(); hw.dmaor = 0x8201u; hw.tstr = 3u;
    title_vbr = live_vbr = 0x8c1ad400u; title_default = 0x8c1add0cu;
    for(unsigned i = 0; i < 64; ++i) hw.slots[i] = title_default;
    stall_every = 0; until_stall = 100u; dense_left = 0; sdir_answer = 0;
    card_block = 1; card_at = 0;
    hw.tcor[2] = 0x22220000u; hw.tcnt[2] = 0x00002222u; hw.tcr[2] = 0x0003u;
    memset(&w, 0, sizeof w); memset(&n, 0, sizeof n);
    command_framing();
    memset(ring, 0xa5, sizeof ring);
    assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u) && w.mode == 2u);
    assert(hw.slots[18] == 0x8c421234u && ((hw.ipra >> 4) & 15u) == 1u);
    for(unsigned k = 0; k < 400u && !(hw.ssr & 0x20); ++k) shift_one();
    assert(w.state == KUI_WIRE_RUN && !(hw.ssr & 0x20));
    if(how == 1u) { hw.slots[18] = 0x8c123456u; hw.ipra = 0x0050u; }
    if(how) { hw.tcor[2] = 0x00054321u; hw.tcnt[2] = 0x00012345u; hw.tcr[2] = how == 1u ? 0x0024u : 0x0004u; hw.tstr |= 4u; }
    /* The channel's source is no longer the receiver; the run ends in an
     * overrun and the visit that answers it finds the channel so. */
    hw.sar = 0x11111111u;
    for(unsigned k = 0; k < 8u && !(hw.ssr & 0x20); ++k) shift_one();
    assert(hw.ssr & 0x20);
    kui_wire_service(&w);
    if(w.state != KUI_WIRE_FAULT || w.error != KUI_WIRE_E_FOREIGN) { fprintf(stderr, "fault scenario %u: state %u error %u\n", how, (unsigned)w.state, (unsigned)w.error); abort(); }
    for(unsigned pass = 0; pass < 2u; ++pass) {
        assert(w.mode == 0u && (hw.tstr & 3u) == 3u && hw.slots[17] == title_default);
        if(how == 0u) {
            assert(hw.slots[18] == title_default && !hw.ipra && !(hw.tstr & 4u));
            assert(hw.tcor[2] == 0x22220000u && hw.tcnt[2] == 0x00002222u && hw.tcr[2] == 0x0003u);
        } else {
            assert(hw.slots[18] == (how == 1u ? 0x8c123456u : title_default) && hw.ipra == (how == 1u ? 0x0050u : 0u));
            assert((hw.tstr & 4u) && hw.tcor[2] == 0x00054321u && hw.tcnt[2] == 0x00012345u &&
                hw.tcr[2] == (how == 1u ? 0x0024u : 0x0004u));
        }
        /* And the stop that follows the fault changes none of it. */
        (void)kui_wire_stop(&w);
    }
    title_vbr = live_vbr = 0x8c00f400u; title_default = 0x8c0be408u;
}
/* A title that takes the stream's timer for itself while the stream runs
 * on a bus that cuts runs short: by a handler of its own in the timer's
 * entry, by starting the timer, or by its handler while a wait of the
 * stream's stands armed. From then on the stream neither arms nor stops
 * nor answers that timer, leaves the entry alone, and its waits end as
 * without a timer; the blocks keep coming whole. */
static void timer_claimed(unsigned how) {
    seed = 131u + how;
    /* (The title's other spare timer runs: the stream has TMU2 or none.) */
    hw_new(); hw.dmaor = 0x8201u; hw.tstr = 3u;
    title_vbr = live_vbr = 0x8c1ad400u; title_default = 0x8c1add0cu;
    for(unsigned i = 0; i < 64; ++i) hw.slots[i] = title_default;
    stall_every = 600u; stall_percent_dense = 10u; until_stall = 100u; dense_left = 0; sdir_answer = 0;
    card_block = 1; card_at = 0;
    memset(&w, 0, sizeof w); memset(&n, 0, sizeof n);
    command_framing();
    memset(ring, 0xa5, sizeof ring);
    assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u) && w.mode == 2u);
    uint32_t expect = 1u, waits_at_claim = 0u, blocks_at_claim = 0u, tcnt = 0u;
    uint16_t tcr = 0u;
    bool taken = false;
    for(unsigned step = 0; step < 4000000u &&
        (!taken || n.waits < waits_at_claim + 40u || expect < blocks_at_claim + 200u); ++step) {
        pump(1u + rnd() % 2000u);
        if(!taken && n.waits >= 20u && (how == 2u ? w.state == KUI_WIRE_WAIT && timer_armed() : w.state != KUI_WIRE_WAIT)) {
            /* The title takes it. */
            if(how != 1u) hw.slots[18] = 0x8c123456u;
            if(how == 1u) { hw.tcor[2] = hw.tcnt[2] = 0x12345u; hw.tcr[2] = 0x0004u; hw.tstr |= 4u; }
            taken = true; waits_at_claim = n.waits; blocks_at_claim = expect; tcnt = hw.tcnt[2]; tcr = hw.tcr[2];
        }
        if(taken) {
            /* Nothing of the timer is the stream's to write any more. A
             * timer the title has started is left as the title set it,
             * and the entry the stream still held there is the title's
             * default again from the stream's next wait on, its priority
             * gone with it. */
            assert(hw.tcnt[2] == tcnt && hw.tcr[2] == tcr);
            assert(!!(hw.tstr & 4u) == (how != 0u));
            if(how != 1u) assert(hw.slots[18] == 0x8c123456u);
            else if(n.waits > waits_at_claim) assert(hw.slots[18] == title_default && !((hw.ipra >> 4) & 15u));
            else assert(hw.slots[18] == 0x8c421234u || hw.slots[18] == title_default);
        } else if(w.state == KUI_WIRE_WAIT && timer_armed() && (rnd() & 1u)) {
            hw.tcr[2] |= 0x0100u;
            kui_wire_timer(&w);
        }
        kui_wire_service(&w);
        for(;;) {
            struct kui_wire_block b;
            const enum kui_wire_parse p = kui_wire_next(&w, &b);
            if(p == KUI_WIRE_NEED) break;
            if(p != KUI_WIRE_BLOCK) {
                /* The caller's rewind, as in the courses: the stream is
                 * stopped and begun again at the block still wanted. A
                 * stream begun after the title took the timer has none. */
                assert(kui_wire_stop(&w));
                card_block = expect; card_at = 0; dense_left = 0;
                command_framing();
                memset(ring, 0xa5, sizeof ring);
                assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u) && w.mode == (taken ? 0u : 2u));
                break;
            }
            ++expect;
        }
    }
    /* Waits behind the title's taking, and blocks all the same. */
    assert(taken && n.waits >= waits_at_claim + 40u && expect >= blocks_at_claim + 200u);
    assert(w.mode == 0u);
    assert(kui_wire_stop(&w));
    assert(hw.tcnt[2] == tcnt && hw.tcr[2] == tcr && hw.slots[18] == (how == 1u ? title_default : 0x8c123456u));
    assert(!!(hw.tstr & 4u) == (how != 0u) && (hw.tstr & 3u) == 3u && hw.slots[17] == title_default);
    if(how == 1u) assert(hw.tcor[2] == 0x12345u && !((hw.ipra >> 4) & 15u));
    title_vbr = live_vbr = 0x8c00f400u; title_default = 0x8c0be408u;
}
static void timer_titles(void) {
    static const struct { const char *what; unsigned mode; } cases[] = {
        {"another title's table, both timers free", 2u},
        {"no table admitted for the title", 0u},
        {"the title's vector base no longer the admitted one", 0u},
        {"TMU2's entry the title's own handler", 1u},
        {"both entries the title's own handlers", 0u},
        {"the entries hold Toy Commander's default, not this title's", 0u},
        {"TMU2 running", 1u},
        {"TMU2 with its underflow interrupt on", 1u},
        {"TMU2 with a priority", 1u},
        {"TMU1 and TMU2 running", 0u},
        {"no table admitted, and the vector base zero as a reset leaves it", 0u},
        {"both timers free, and the title takes the entry for itself while the stream runs", 2u},
        {"no callback for a timer", 0u},
        {"both timers free, and the title gives the timer a priority of its own while the stream runs", 2u},
        {"both timers free, and the title's SDK clears the priorities while the stream runs", 2u},
        {"both timers free, and the title starts the timer under the stream's entry", 2u},
        {"both timers free, and the stream stopped under a wait that stands armed", 2u},
        {"both timers free, the title's table set up anew under an armed wait, the stream stopped", 2u},
        {"both timers free, the title's table set up anew under an armed wait, the stream's next look", 2u},
    };
    for(unsigned c = 0; c < sizeof(cases) / sizeof(cases[0]); ++c) {
        seed = 91u + c;
        hw_new(); hw.dmaor = 0x8201u; hw.tstr = 1u;
        stall_every = 0; until_stall = 100u; dense_left = 0; sdir_answer = 0;
        card_block = 1; card_at = 0;
        title_vbr = live_vbr = 0x8c1ad400u; title_default = 0x8c1add0cu;
        for(unsigned i = 0; i < 64; ++i) hw.slots[i] = title_default;
        switch(c) {
        case 1: title_vbr = 0u; break;
        case 2: live_vbr = 0x8c1ae400u; break;
        case 3: hw.slots[18] = 0x8c123456u; break;
        case 4: hw.slots[17] = hw.slots[18] = 0x8c123456u; break;
        case 5: for(unsigned i = 0; i < 64; ++i) hw.slots[i] = 0x8c0be408u; break;
        case 6: hw.tstr = 5u; break;
        case 7: hw.tcr[2] = 0x0020u; break;
        case 8: hw.ipra = 0x0030u; break;
        case 9: hw.tstr = 7u; break;
        case 10: title_vbr = live_vbr = 0u; break;
        default: break;
        }
        /* What the title left in its timers, stopped or not. */
        hw.tcor[1] = 0x11110000u; hw.tcnt[1] = 0x00001111u; hw.tcr[1] = (uint16_t)(hw.tcr[1] | 0x0004u);
        hw.tcor[2] = 0x22220000u; hw.tcnt[2] = 0x00002222u; hw.tcr[2] = (uint16_t)(hw.tcr[2] | 0x0003u);
        const uint32_t held[2] = {hw.slots[17], hw.slots[18]};
        const uint8_t running = hw.tstr;
        const uint16_t levels = hw.ipra, control = hw.tcr[2];
        const uint16_t controls[2] = {hw.tcr[1], hw.tcr[2]};
        const unsigned mode = timer_of(c == 11u ? 1u : c >= 13u ? c - 11u : 0u, c == 12u ? 0u : 0x8c421234u);
        if(mode != cases[c].mode) { fprintf(stderr, "%s: timer %u\n", cases[c].what, mode); abort(); }
        /* What the title had is what it has: its entries, its timers. */
        assert(hw.slots[17] == held[0] && hw.slots[18] == (c == 11u ? 0x8c123456u : held[1]));
        assert(hw.tstr == (c == 15u ? running | 4u : running));
        assert(hw.ipra == (c == 11u ? 0x0010u : c == 13u ? 0x0050u : levels));
        if(c != 15u) assert((hw.tcr[2] & 0x0020u) == (control & 0x0020u));
        /* And its timers' reload, count and control, to the bit: a title
         * that set a timer up once and starts it later finds it as set.
         * (But where the title took the entry while the stream ran, that
         * timer is the title's to set, and the stream leaves it as its
         * own last stop of it left it; and one the title started is as
         * the title set it.) */
        assert(hw.tcor[1] == 0x11110000u && hw.tcnt[1] == 0x00001111u && hw.tcr[1] == controls[0]);
        if(c != 11u && c != 15u) assert(hw.tcor[2] == 0x22220000u && hw.tcnt[2] == 0x00002222u && hw.tcr[2] == controls[1]);
    }
    title_vbr = live_vbr = 0x8c00f400u; title_default = 0x8c0be408u;
    printf("  the stream's timer by the title's own table: taken in another title with both free, the second "
           "where the first is the title's, none without an admitted table, at another vector base, behind the "
           "title's own handlers, behind another default, or with both in use; the title's entries, priorities "
           "and its timers' reload, count and control as they were after each, and an entry or a priority the "
           "title took meanwhile left to it\n");
}
#endif
#if KUI_TOY_WIRE_TIMER && KUI_TOY_CDDA_WAIT
/* Test 101 (WAIT). The audio's stream has its `backoff` set to the fixed
 * wait when it begins with a timer (toy_cdda_aux_card.inc); every other
 * stream keeps the ladder. Three bytes are lost: one far into the first
 * run, one far into the run behind it, and one 39 bytes on. With the
 * ladder the first two are received on from at once and the third waits
 * the ladder's first step. With the fixed wait each of the three waits
 * 2,048 ticks by the timer, no more the third time; a call that passes by
 * does not end such a wait; and a run that reached its count is received
 * on at once either way, with no run moving the fixed wait. The blocks
 * come out the same both ways: one rebuilt, one handed on with its two
 * lost places. */
static void fixed_wait(bool fixed) {
    seed = 211u;
    hw_new(); hw.dmaor = 0x8201u; hw.tstr = 3u;
    for(unsigned i = 0; i < 64; ++i) hw.slots[i] = title_default;
    stall_every = 0; until_stall = 100u; dense_left = 0; sdir_answer = 0;
    card_block = 1; card_at = 0;
    memset(&w, 0, sizeof w); memset(&n, 0, sizeof n);
    command_framing();
    memset(ring, 0xa5, sizeof ring);
    lose_count = 0;
    lose_byte(2u, 300u); lose_byte(4u, 100u); lose_byte(4u, 140u);
    assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u) && w.mode == 2u);
    /* 2.62 ms at 781250 Hz, above the ladder's top. */
    assert(KUI_WIRE_FIXED_WAIT == 2048u && KUI_WIRE_FIXED_WAIT > KUI_WIRE_BACKOFF_MAX);
    assert(w.backoff == KUI_WIRE_BACKOFF_MIN);
    if(fixed) w.backoff = KUI_WIRE_FIXED_WAIT;
    for(unsigned cut = 1u; cut <= 3u; ++cut) {
        const uint32_t began = w.run_begin;
        for(unsigned k = 0; k < 4000u && !(hw.ssr & 0x20); ++k) shift_one();
        assert(hw.ssr & 0x20);
        kui_wire_service(&w);
        assert(n.cuts == cut && !n.segments);
        /* The third comes behind a short run, the others behind long ones. */
        const uint32_t run = w.head - 1u - began;
        assert(cut == 3u ? run < KUI_WIRE_GOOD_RUN : run >= KUI_WIRE_GOOD_RUN);
        if(!fixed && cut < 3u) {
            assert(w.state == KUI_WIRE_RUN && receiving() && !n.waits && w.backoff == KUI_WIRE_BACKOFF_MIN);
            continue;
        }
        assert(w.state == KUI_WIRE_WAIT && !receiving() && timer_armed());
        assert(n.waits == (fixed ? cut : 1u));
        assert(w.wait_ticks == (fixed ? KUI_WIRE_FIXED_WAIT : KUI_WIRE_BACKOFF_MIN) && hw.tcnt[2] == w.wait_ticks);
        assert(w.backoff == (fixed ? KUI_WIRE_FIXED_WAIT : 2u * KUI_WIRE_BACKOFF_MIN));
        /* A call that passes by before the timer's end leaves the wait
         * standing, and the card is not clocked. */
        const uint64_t before = clocked;
        kui_wire_service(&w);
        pump(100u);
        assert(w.state == KUI_WIRE_WAIT && timer_armed() && clocked == before);
        hw.tcr[2] |= 0x0100u;
        kui_wire_timer(&w);
        assert(w.state == KUI_WIRE_RUN && receiving() && !timer_armed());
    }
    lose_count = 0;
    /* The blocks, and runs that reach their count: received on at once. */
    const uint32_t waits = n.waits;
    unsigned came = 0u;
    for(unsigned turn = 0; turn < 4000u && (came < 60u || n.segments < 3u); ++turn) {
        struct kui_wire_block b;
        pump(1u + rnd() % 3000u);
        kui_wire_service(&w);
        assert(w.state == KUI_WIRE_RUN || w.state == KUI_WIRE_FULL);
        while(kui_wire_next(&w, &b) == KUI_WIRE_BLOCK) {
            ++came;
            for(unsigned i = 0, l = 0; i < 512u; ++i) {
                if(l < b.lost_count && b.lost[l] == i) { ++l; continue; }
                assert(b.data[i] == data_byte(came, i));
            }
            assert(b.lost_count == (came == 4u ? 2u : 0u));
#if KUI_TOY_WIRE_CLEAN
            /* (Behind them a run's end costs a block a byte now and then.) */
            if(came <= 4u)
                assert(b.kind == (came == 2u ? KUI_WIRE_REBUILT : came == 4u ? KUI_WIRE_LOOSE : KUI_WIRE_CLEAN));
#endif
        }
    }
    assert(came >= 60u && n.segments >= 3u && n.cuts == 3u && n.waits == waits && n.rebuilt >= 1u && n.holed == 1u);
    assert(w.backoff == (fixed ? KUI_WIRE_FIXED_WAIT : KUI_WIRE_BACKOFF_MIN));
    assert(kui_wire_stop(&w) && hw.slots[18] == title_default && !((hw.ipra >> 4) & 15u));
}
#endif
#if KUI_TOY_WIRE_WHOSE
/* Test 104: whose the stream's timer is (docs/cdda-background-test-104.md).
 * Another title's console: its clock runs, both spare timers are stopped and
 * hold what the title left in them. The stream's waits are the audio's fixed
 * ones, so that every byte lost inside a run begins one. Each scenario says
 * what was written, in its order, and with that what was not. */
#define A_TSTR 0xffd80004u
#define A_IPRA 0xffd00004u
#define A_COR(k) (0xffd80008u + 12u * (k))
#define A_CNT(k) (A_COR(k) + 4u)
#define A_CR(k) (A_COR(k) + 8u)
#define A_SLOT(k) (TABLE + 4u * (16u + (k)))
#define CALLBACK 0x8c421234u
#define HANDLER 0x8c123456u
#define F_COR 0x22220000u
#define F_CNT 0x00002222u
#define F_CR 0x0003u
#define TICKS KUI_WIRE_FIXED_WAIT
static struct kui_wire_counters n2; /* the session's other user of the stream */
static void wrote_(int line, unsigned count, ...) {
    va_list ap;
    va_start(ap, count);
    bool ok = journal_n == count;
    for(unsigned i = 0; ok && i < count; ++i) {
        const uint32_t a = va_arg(ap, uint32_t), v = va_arg(ap, uint32_t);
        ok = journal[i].a == a && journal[i].v == v;
    }
    va_end(ap);
    if(!ok) {
        fprintf(stderr, "line %d: %u writes expected; written:\n", line, count);
        for(unsigned i = 0; i < journal_n; ++i) fprintf(stderr, "  %08x = %08x\n", journal[i].a, journal[i].v);
        abort();
    }
    journal_n = 0;
}
#define wrote(...) wrote_(__LINE__, __VA_ARGS__)
/* A look reads the vector base, the entry, the start bits, the reload, the
 * count and then the control, each once and in this order. With the base
 * moved the entry is not read: the table there is no longer the title's. */
static void looked_so(unsigned k) {
    const uint32_t order[6] = {0u, A_SLOT(k), A_TSTR, A_COR(k), A_CNT(k), A_CR(k)};
    const unsigned skip = live_vbr != title_vbr ? 1u : 0u;
    assert(looked_n >= 6u - skip);
    for(unsigned i = 0; i < 6u - skip; ++i) {
        const uint32_t expected = order[i && skip ? i + 1u : i];
        if(looked[i] == expected) continue;
        fprintf(stderr, "a look's read %u was of %08x, not %08x\n", i, looked[i], expected);
        abort();
    }
}
#define T_WITH (timers.begun & 0xffffu)
#define T_WITHOUT (timers.begun >> 16)
static void whose_session(uint32_t with_seed) {
    seed = with_seed;
    hw_new(); hw.dmaor = 0x8201u; hw.tstr = 1u;
    title_vbr = live_vbr = 0x8c1ad400u; title_default = 0x8c1add0cu;
    for(unsigned i = 0; i < 64; ++i) hw.slots[i] = title_default;
    stall_every = 0; until_stall = 100u; dense_left = 0; sdir_answer = 0;
    hw.tcor[1] = 0x11110000u; hw.tcnt[1] = 0x00001111u; hw.tcr[1] = 0x0004u;
    hw.tcor[2] = F_COR; hw.tcnt[2] = F_CNT; hw.tcr[2] = F_CR;
}
static void whose_stream(struct kui_wire_counters *counters) {
    card_block = 1; card_at = 0;
    /* Between two streams the state's memory is not the stream's: the
     * reader stages other data over it. A start finds anything there. */
    memset(&w, 0xa5, sizeof w); memset(counters, 0, sizeof *counters);
    command_framing();
    memset(ring, 0xa5, sizeof ring);
    lose_count = 0;
    journal_n = 0;
    assert(wire_begin(&w, counters, ring, tables, 0x05, CALLBACK));
    w.backoff = TICKS;   /* as the audio's stream is begun with a timer (toy_cdda_aux_card.inc) */
}
/* A byte is lost inside a run, and the visit that answers it begins a wait.
 * What that visit read and wrote of the timer is in the journals. */
static void whose_cut(void) {
    lose_count = 0;
    lose_byte(card_block + 2u, 100u);
    for(unsigned turn = 0; turn < 64u && w.state != KUI_WIRE_WAIT; ++turn) {
        struct kui_wire_block b;
        enum kui_wire_parse p;
        for(unsigned k = 0; k < 20000u && !(hw.ssr & 0x20); ++k) shift_one();
        assert(hw.ssr & 0x20);
        journal_n = looked_n = 0;
        kui_wire_service(&w);
        while((p = kui_wire_next(&w, &b)) == KUI_WIRE_BLOCK) {}
        assert(p == KUI_WIRE_NEED);
    }
    lose_count = 0;
    assert(w.state == KUI_WIRE_WAIT && w.wait_ticks == TICKS);
}
/* A wait whose timer was let go ends as one without a timer: by the clock. */
static void whose_clock_ends(void) {
    assert(w.state == KUI_WIRE_WAIT && !w.mode);
    journal_n = 0;
    kui_wire_service(&w);
    assert(w.state == KUI_WIRE_WAIT);
    hw.tcnt0 -= w.wait_ticks;
    kui_wire_service(&w);
    assert(w.state == KUI_WIRE_RUN && !journal_n);
}
/* The armed timer runs out, and its callback or a passing visit answers. */
static void whose_underflow(unsigned k, bool callback) {
    assert(w.state == KUI_WIRE_WAIT && w.mode == k && timer_armed());
    hw.tcr[k] |= 0x0100u; hw.tcnt[k] = 0xfffffff0u;
    assert(kui_wire_overdue(&w));
    journal_n = looked_n = 0;
    if(callback) kui_wire_timer(&w); else kui_wire_service(&w);
    looked_so(k);
    /* Behind the look's six: the control read back once after its write,
     * and the picture of the three. */
    assert(looked_n == 10u && looked[6] == A_CR(k) && looked[7] == A_COR(k) && looked[8] == A_CNT(k) &&
        looked[9] == A_CR(k));
    assert(w.state == KUI_WIRE_RUN && w.mode == k && !timer_armed());
}
static bool as_found(void) {
    return hw.tcor[2] == F_COR && hw.tcnt[2] == F_CNT && hw.tcr[2] == F_CR && !(hw.tstr & 4u);
}
/* The title's hand off the timers again, so that they look free. */
static void whose_freed(void) {
    held_vbr = 0; live_vbr = title_vbr;
    hw.slots[17] = hw.slots[18] = title_default;
    hw.tstr = 1u; hw.ipra = 0u;
    hw.tcr[1] &= (uint16_t)~0x0020u; hw.tcr[2] &= (uint16_t)~0x0020u;
}
static void whose_rule(void) {
    /* ---- A stream's ordinary life: the timer as found between waits. ---- */
    whose_session(301u);
    whose_stream(&n);
    /* Nothing of the three registers at a stream's start: the entry and
     * the priority only. The session's first start is recorded. */
    assert(w.mode == 2u);
    wrote(2, A_SLOT(2), CALLBACK, A_IPRA, 0x0010u);
    assert(as_found());
    assert(T_WITH == 1u && !T_WITHOUT && timers.state == 0x00000040u);
    assert(timers.first[0] == 0x80000001u && timers.first[1] == (0x0004u | (uint32_t)F_CR << 16));
    assert(!timers.lost[0] && !timers.lost[1] && !timers.lost[2]);
    /* A wait begins: the look, then armed as up to here. */
    whose_cut();
    looked_so(2u);
    wrote(5, A_TSTR, 1u, A_COR(2), 0xffffffffu, A_CNT(2), TICKS, A_CR(2), 0x0022u, A_TSTR, 5u);
    assert(timer_armed());
    /* A look that passes by reads the same six and writes nothing. */
    assert(!kui_wire_overdue(&w));
    journal_n = looked_n = 0;
    kui_wire_service(&w);
    looked_so(2u);
    wrote(0);
    assert(w.state == KUI_WIRE_WAIT && timer_armed());
    /* The wait's end, by the callback and by a visit: stopped, and the
     * control, the reload and the count written back as found. */
    for(unsigned turn = 0; turn < 4u; ++turn) {
        whose_underflow(2u, !(turn & 1u));
        wrote(4, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT);
        assert(as_found());
        whose_cut();
        looked_so(2u);
        wrote(5, A_TSTR, 1u, A_COR(2), 0xffffffffu, A_CNT(2), TICKS, A_CR(2), 0x0022u, A_TSTR, 5u);
    }
    whose_underflow(2u, true);
    /* The callback entered outside a wait, the timer as the stream left
     * it: nothing written, the timer kept, the entry counted. */
    journal_n = looked_n = 0;
    kui_wire_timer(&w);
    looked_so(2u);
    wrote(0);
    assert(w.mode == 2u && w.state == KUI_WIRE_RUN && timers.state == 0x10000040u && as_found());
    assert(hw.slots[18] == CALLBACK && hw.ipra == 0x0010u);
    whose_cut();
    assert(timer_armed());
    /* The stream stopped under that wait: the put-back, then the priority
     * and the entry. No timer was let go. */
    journal_n = looked_n = 0;
    assert(kui_wire_stop(&w) && !w.mode);
    looked_so(2u);
    wrote(6, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT, A_IPRA, 0u, A_SLOT(2), title_default);
    assert(as_found() && timers.state == 0x10000040u && T_WITH == 1u);
    /* The session's other user begins a stream: the same timer, and the
     * first start's record stays the first's. */
    hw.tcr[1] = 0x0005u;
    whose_stream(&n2);
    assert(w.mode == 2u && T_WITH == 2u && timers.first[1] == (0x0004u | (uint32_t)F_CR << 16));
    wrote(2, A_SLOT(2), CALLBACK, A_IPRA, 0x0010u);
    /* Stopped outside a wait, all as left: nothing of the registers. */
    journal_n = looked_n = 0;
    assert(kui_wire_stop(&w));
    looked_so(2u);
    wrote(2, A_IPRA, 0u, A_SLOT(2), title_default);
    assert(as_found() && timers.state == 0x10000040u && timers.first[0] == 0x80000001u);

    /* ---- Outside a wait: each row, at the look that begins the next wait
     * (0) and at the stream's end (1). ---- */
    for(unsigned at = 0; at < 2u; ++at) for(unsigned c = 0; c < 10u; ++c) {
        whose_session(310u + c);
        whose_stream(&n);
        whose_cut();
        whose_underflow(2u, true);
        assert(as_found());
        uint32_t reason = 0;
        bool bar = true;
        switch(c) {
        case 0: /* the vector base moved, the registers as left */
            held_vbr = title_vbr; live_vbr = 0x8c1ae400u; reason = 6u; bar = false; break;
        case 1: /* moved, and the title has started the timer */
            held_vbr = title_vbr; live_vbr = 0x8c1ae400u; reason = 6u;
            hw.tcor[2] = hw.tcnt[2] = 0x00012345u; hw.tcr[2] = 0x0004u; hw.tstr |= 4u; break;
        case 2: /* a handler of the title's in the entry */
            hw.slots[18] = HANDLER; reason = 1u; break;
        case 3: /* set up before the stream, started during it: it runs with its own set-up */
            hw.tstr |= 4u; reason = 2u; break;
        case 4: hw.tcor[2] = 0x00054321u; reason = 3u; break;  /* set up during the stream and left stopped */
        case 5: hw.tcnt[2] = F_CNT - 100u; reason = 3u; break; /* started and stopped between two waits */
        case 6: hw.tcr[2] = 0x0004u; reason = 3u; break;
        case 7: /* the title's table set up anew */
            hw.slots[18] = title_default; reason = 7u; bar = false; break;
        case 8: /* moved, and a handler where the admitted table was: the entry is not judged */
            held_vbr = title_vbr; live_vbr = 0x8c1ae400u; hw.slots[18] = HANDLER; reason = 6u; bar = false; break;
        default: /* started and stopped, and all three left exactly as found: not seen */
            break;
        }
        const uint32_t tstr = hw.tstr, cor = hw.tcor[2], cnt = hw.tcnt[2], cr = hw.tcr[2];
        if(at) { journal_n = looked_n = 0; assert(kui_wire_stop(&w)); }
        else whose_cut();
        looked_so(2u);
        if(!reason) {
            assert(timers.state == 0x00000040u && !timers.lost[0]);
            if(at) wrote(2, A_IPRA, 0u, A_SLOT(2), title_default);
            else {
                assert(w.mode == 2u && timer_armed());
                whose_underflow(2u, false);
                assert(kui_wire_stop(&w));
            }
            assert(as_found());
            continue;
        }
        /* Nothing of the three registers is written in any row. */
        assert(hw.tstr == tstr && hw.tcor[2] == cor && hw.tcnt[2] == cnt && hw.tcr[2] == cr);
        if(reason == 1u) wrote(0);
        else if(reason == 7u || c == 8u) wrote(1, A_IPRA, 0u);
        else wrote(2, A_IPRA, 0u, A_SLOT(2), title_default);
        assert(!w.mode);
        /* The first let-go's record, as the look read the timer. */
        assert(timers.state == (0x00010040u | reason << 8 | 2u << 12 | (bar ? 4u : 0u)));
        assert(timers.lost[0] == (tstr | cr << 8) && timers.lost[1] == cor && timers.lost[2] == cnt);
        if(!at) {
            whose_clock_ends();
            assert(kui_wire_stop(&w));
            wrote(0);
        }
        assert(hw.tcor[2] == cor && hw.tcnt[2] == cnt && hw.tcr[2] == cr && hw.tstr == tstr);
        /* A later stream: a timer the title had its hand on is not taken
         * again, however free it looks; one let go for a moved base or a
         * table set up anew is. */
        whose_freed();
        whose_stream(&n2);
        assert(w.mode == (bar ? 1u : 2u) && T_WITH == 2u);
        assert(kui_wire_stop(&w));
    }

    /* ---- Under an armed wait: each row, at a look that passes by (0), at
     * the stream's end (1) and at the callback's entry (2). ---- */
    for(unsigned at = 0; at < 3u; ++at) for(unsigned c = 0; c < 10u; ++c) {
        whose_session(330u + c);
        whose_stream(&n);
        whose_cut();
        assert(timer_armed() && hw.tcnt[2] == TICKS);
        uint32_t reason = 0;
        bool bar = true;
        switch(c) {
        case 0: /* the vector base moved, the timer as armed */
            held_vbr = title_vbr; live_vbr = 0x8c1ae400u; reason = 6u; bar = false; break;
        case 1: /* moved, and the title has started the timer anew */
            held_vbr = title_vbr; live_vbr = 0x8c1ae400u; reason = 6u;
            hw.tcor[2] = hw.tcnt[2] = 0x00012345u; hw.tcr[2] = 0x0004u; break;
        case 2: hw.slots[18] = HANDLER; reason = 1u; break;
        case 3: /* started anew with a control of the title's */
            hw.tcor[2] = hw.tcnt[2] = 0x00012345u; hw.tcr[2] = 0x0004u; reason = 4u; break;
        case 4: hw.tstr &= (uint8_t)~4u; reason = 5u; break;     /* stopped alone */
        case 5: hw.tcnt[2] = 0x00050000u; reason = 5u; break;    /* a count alone */
        case 6: hw.tcor[2] = 0x00001000u; reason = 5u; break;    /* a reload alone */
        case 7: hw.slots[18] = title_default; reason = 7u; bar = false; break;
        case 8: /* a reload and a count of the title's, the control the stream's */
            hw.tcor[2] = 0x00001000u; hw.tcnt[2] = 0x00050000u; reason = 5u; break;
        default: /* stopped with a count of the title's */
            hw.tstr &= (uint8_t)~4u; hw.tcnt[2] = 0x00050000u; reason = 5u; break;
        }
        const uint32_t tstr = hw.tstr, cor = hw.tcor[2], cnt = hw.tcnt[2], cr = hw.tcr[2];
        journal_n = looked_n = 0;
        if(at == 1u) assert(kui_wire_stop(&w));
        else if(at) kui_wire_timer(&w);
        else kui_wire_service(&w);
        looked_so(2u);
        if(at == 2u && c == 5u) {
            /* Entered through its callback with the timer running, the
             * stream's control and the reload all ones, the event stands
             * for the flag whatever the count says: the wait's end, and
             * no hand of the title's. Every other row is judged at the
             * entry as at any look. */
            wrote(4, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT);
            assert(w.mode == 2u && w.state == KUI_WIRE_RUN && as_found() && timers.state == 0x00000040u);
            assert(kui_wire_stop(&w));
            continue;
        }
        assert(!w.mode && w.state == (at == 1u ? KUI_WIRE_OFF : KUI_WIRE_WAIT));
        switch(c) {
        case 0: case 7:
            /* The put-back: all three were the stream's. */
            if(c == 0u) wrote(6, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT, A_IPRA, 0u, A_SLOT(2), title_default);
            else wrote(5, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT, A_IPRA, 0u);
            assert(as_found());
            break;
        case 1: case 3:
            /* A control of the title's: no register is written. */
            wrote(2, A_IPRA, 0u, A_SLOT(2), title_default);
            assert(hw.tstr == tstr && hw.tcor[2] == cor && hw.tcnt[2] == cnt && hw.tcr[2] == cr);
            break;
        case 2:
            wrote(0);
            assert(hw.tstr == tstr && hw.tcor[2] == cor && hw.tcnt[2] == cnt && hw.tcr[2] == cr &&
                hw.slots[18] == HANDLER && hw.ipra == 0x0010u);
            break;
        case 4:
            wrote(5, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT, A_IPRA, 0u, A_SLOT(2), title_default);
            assert(as_found());
            break;
        case 5:
            /* The title's count stays, and the timer runs on with it. */
            wrote(6, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_TSTR, 5u, A_IPRA, 0u, A_SLOT(2), title_default);
            assert(hw.tstr == 5u && hw.tcor[2] == F_COR && hw.tcnt[2] == 0x00050000u && hw.tcr[2] == F_CR);
            break;
        case 6:
            wrote(5, A_TSTR, 1u, A_CR(2), F_CR, A_CNT(2), F_CNT, A_IPRA, 0u, A_SLOT(2), title_default);
            assert(hw.tstr == 1u && hw.tcor[2] == 0x00001000u && hw.tcnt[2] == F_CNT && hw.tcr[2] == F_CR);
            break;
        case 8:
            wrote(5, A_TSTR, 1u, A_CR(2), F_CR, A_TSTR, 5u, A_IPRA, 0u, A_SLOT(2), title_default);
            assert(hw.tstr == 5u && hw.tcor[2] == 0x00001000u && hw.tcnt[2] == 0x00050000u && hw.tcr[2] == F_CR);
            break;
        default:
            /* The title's count stays, and the timer stays stopped. */
            wrote(4, A_CR(2), F_CR, A_COR(2), F_COR, A_IPRA, 0u, A_SLOT(2), title_default);
            assert(hw.tstr == 1u && hw.tcor[2] == F_COR && hw.tcnt[2] == 0x00050000u && hw.tcr[2] == F_CR);
            break;
        }
        assert(timers.state == (0x00010040u | reason << 8 | 10u << 12 | (bar ? 4u : 0u)));
        assert(timers.lost[0] == (tstr | cr << 8) && timers.lost[1] == cor && timers.lost[2] == cnt);
        if(at != 1u) {
            /* The wait ends by the clock, and nothing more is written. */
            whose_clock_ends();
            assert(kui_wire_stop(&w));
            wrote(0);
        }
        whose_freed();
        whose_stream(&n2);
        assert(w.mode == (bar ? 1u : 2u));
        assert(kui_wire_stop(&w));
    }

    /* ---- Under an armed wait, the timer as armed. ---- */
    whose_session(350u);
    whose_stream(&n);
    whose_cut();
    /* The SDK has rewritten the priorities: the stream's own comes back,
     * and the wait goes on. */
    hw.ipra = 0u;
    journal_n = 0;
    kui_wire_service(&w);
    wrote(1, A_IPRA, 0x0010u);
    assert(w.state == KUI_WIRE_WAIT && timer_armed());
    /* A level of the title's own choosing is not the stream's to change. */
    hw.ipra = 0x0030u;
    journal_n = 0;
    kui_wire_service(&w);
    wrote(0);
    assert(w.state == KUI_WIRE_WAIT && timer_armed() && hw.ipra == 0x0030u);
    hw.ipra = 0x0010u;
    /* The callback entered, the flag already cleared by other code: the
     * event stands for the flag, with the count small and with it begun
     * again from the reload. */
    for(unsigned turn = 0; turn < 2u; ++turn) {
        if(turn) hw.tcnt[2] = 0xfffffff0u;
        journal_n = 0;
        kui_wire_timer(&w);
        wrote(4, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT);
        assert(w.state == KUI_WIRE_RUN && w.mode == 2u && as_found());
        whose_cut();
    }
    /* With a reload of the title's the callback's entry waves nothing
     * through: the count is judged as at any look, and what is not the
     * stream's stays. */
    hw.tcnt[2] = 0xfffffff0u; hw.tcor[2] = 0x00001000u;
    journal_n = 0;
    kui_wire_timer(&w);
    wrote(5, A_TSTR, 1u, A_CR(2), F_CR, A_TSTR, 5u, A_IPRA, 0u, A_SLOT(2), title_default);
    assert(!w.mode && w.state == KUI_WIRE_WAIT && timers.state == 0x0001a544u);
    whose_clock_ends();
    assert(kui_wire_stop(&w));
    /* The priority found cleared at the callback's entry and at the
     * stream's end: the level comes back under a wait that goes on, and
     * nowhere else. */
    whose_session(351u);
    whose_stream(&n);
    whose_cut();
    hw.ipra = 0u; hw.tcr[2] |= 0x0100u;
    journal_n = 0;
    kui_wire_timer(&w);
    wrote(4, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT);
    assert(w.state == KUI_WIRE_RUN && w.mode == 2u && hw.ipra == 0u);
    whose_cut();
    assert(timer_armed() && hw.ipra == 0u);
    journal_n = 0;
    assert(kui_wire_stop(&w));
    wrote(5, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT, A_SLOT(2), title_default);
    assert(as_found() && hw.ipra == 0u && timers.state == 0x00000040u);
    /* An underflow between any two reads of a look is the wait's end, and
     * never the title's hand. */
    for(unsigned k = 1u; k <= 6u; ++k) {
        whose_session(360u + k);
        whose_stream(&n);
        whose_cut();
        underflow_before = k;
        journal_n = looked_n = 0;
        kui_wire_service(&w);
        looked_so(2u);
        assert(!underflow_before && w.state == KUI_WIRE_RUN && w.mode == 2u && as_found());
        wrote(4, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT);
        assert(timers.state == 0x00000040u && timers.first[0] == 0x80000001u);
        assert(kui_wire_stop(&w));
    }

    /* ---- The clock behind an armed wait. ---- */
    for(unsigned profile = 0; profile < 2u; ++profile) {
        whose_session(370u + profile);
        hw.frqcr = profile ? 0x0e0au : 0x0e13u; hw.tcor[0] = 0xffffffffu; hw.tcr[0] = 0x0002u;
        whose_stream(&n);
        whose_cut();
        /* Once the wait's length: nothing yet. */
        hw.tcnt0 -= TICKS + 100u;
        assert(!kui_wire_overdue(&w));
        journal_n = 0;
        kui_wire_service(&w);
        wrote(0);
        assert(w.state == KUI_WIRE_WAIT && timer_armed());
        /* Twice: on the profile the wait is over, the timer put back and
         * kept; off it there is no clock behind the wait. */
        hw.tcnt0 -= TICKS;
        assert(kui_wire_overdue(&w) == (profile != 0u));
        journal_n = 0;
        kui_wire_service(&w);
        if(!profile) {
            wrote(0);
            assert(w.state == KUI_WIRE_WAIT && timer_armed() && timers.state == 0x00000040u);
            whose_underflow(2u, false);
            assert(kui_wire_stop(&w));
            continue;
        }
        wrote(4, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT);
        assert(w.state == KUI_WIRE_RUN && w.mode == 2u && as_found() && timers.state == 0x01000040u);
        /* A wait the flag ends is not the clock's, however late the look. */
        whose_cut();
        hw.tcnt0 -= 2u * TICKS + 100u;
        whose_underflow(2u, false);
        assert(timers.state == 0x01000040u);
        /* And with the priority cleared at that look: both. */
        whose_cut();
        assert(timer_armed());
        hw.ipra = 0u; hw.tcnt0 -= 2u * TICKS + 100u;
        journal_n = 0;
        kui_wire_service(&w);
        wrote(5, A_IPRA, 0x0010u, A_TSTR, 1u, A_CR(2), F_CR, A_COR(2), F_COR, A_CNT(2), F_CNT);
        assert(w.state == KUI_WIRE_RUN && w.mode == 2u && timers.state == 0x02000040u);
        journal_n = 0;
        assert(kui_wire_stop(&w));
        wrote(2, A_IPRA, 0u, A_SLOT(2), title_default);
    }

    /* ---- A flag found standing. ---- */
    whose_session(380u);
    hw.frqcr = 0x0e0au; hw.tcor[0] = 0xffffffffu; hw.tcr[0] = 0x0002u;
    hw.tcr[2] = 0x0103u;
    whose_stream(&n);
    whose_cut();
    assert(timer_armed() && hw.tcr[2] == 0x0022u);
    /* Kept through a wait that underflows. */
    whose_underflow(2u, true);
    wrote(4, A_TSTR, 1u, A_CR(2), 0x0103u, A_COR(2), F_COR, A_CNT(2), F_CNT);
    assert(hw.tcr[2] == 0x0103u);
    whose_cut();
    assert(timer_armed());
    /* Gone after one the clock ended, with no mark for it; the next look
     * knows the timer by what it read back. */
    hw.tcnt0 -= 2u * TICKS + 100u;
    journal_n = 0;
    kui_wire_service(&w);
    wrote(4, A_TSTR, 1u, A_CR(2), 0x0103u, A_COR(2), F_COR, A_CNT(2), F_CNT);
    assert(w.state == KUI_WIRE_RUN && w.mode == 2u && hw.tcr[2] == 0x0003u);
    whose_cut();
    assert(timer_armed());
    whose_underflow(2u, false);
    assert(hw.tcr[2] == 0x0103u && timers.state == 0x01000040u && timers.first[0] == 0x80000001u);
    assert(kui_wire_stop(&w));

    /* ---- Registers that read back other than written. ---- */
    whose_session(390u);
    quirk_control = true;
    whose_stream(&n);
    whose_cut();
    assert(hw.tcr[2] == 0x0222u && timers.first[0] == (0x80000001u | KUI_WIRE_TIMERS_ARMED));
    kui_wire_service(&w);
    assert(w.state == KUI_WIRE_WAIT && w.mode == 2u);
    whose_underflow(2u, true);
    assert(as_found());
    whose_cut();
    assert(timer_armed() && timers.state == 0x00000040u);
    assert(kui_wire_stop(&w) && as_found());
    whose_session(391u);
    quirk_count = true;
    whose_stream(&n);
    whose_cut();
    assert(timer_armed() && hw.tcnt[2] == TICKS - 1u && timers.first[0] == 0x80000001u);
    whose_underflow(2u, true);
    assert(hw.tcnt[2] == F_CNT - 1u && timers.first[0] == (0x80000001u | KUI_WIRE_TIMERS_PICTURE));
    whose_cut();
    assert(timer_armed() && timers.state == 0x00000040u);
    whose_underflow(2u, false);
    assert(kui_wire_stop(&w) && timers.state == 0x00000040u);
    whose_session(392u);
    quirk_reload = true;
    whose_stream(&n);
    whose_cut();
    assert(timer_armed() && timers.first[0] == 0x80000001u);
    whose_underflow(2u, true);
    assert(hw.tcor[2] == (F_COR | 1u) && timers.first[0] == (0x80000001u | KUI_WIRE_TIMERS_PICTURE));
    whose_cut();
    assert(timer_armed() && timers.state == 0x00000040u);
    whose_underflow(2u, false);
    assert(kui_wire_stop(&w) && timers.state == 0x00000040u);

    /* ---- The two counts of streams begun stop at 65,535 each. ---- */
    whose_session(390u);
    timers.begun = 0x0000ffffu;
    whose_stream(&n);
    assert(w.mode == 2u && timers.begun == 0x0000ffffu);
    assert(kui_wire_stop(&w));
    timers.begun = 0xffff0001u;
    held_vbr = title_vbr; live_vbr = 0x8c1ae400u;
    whose_stream(&n2);
    assert(!w.mode && timers.begun == 0xffff0001u);
    assert(kui_wire_stop(&w));
    whose_freed();
    whose_stream(&n);
    assert(w.mode == 2u && timers.begun == 0xffff0002u);
    assert(kui_wire_stop(&w));

    /* ---- A timer in the title's use at a stream's start. ---- */
    for(unsigned c = 0; c < 5u; ++c) {
        whose_session(400u + c);
        switch(c) {
        case 0: hw.tstr = 5u; break;
        case 1: hw.tcr[2] = 0x0023u; break;
        case 2: hw.ipra = 0x0030u; break;
        case 3: hw.slots[18] = HANDLER; break;
        default: /* at a base that is not the admitted one nothing is judged */
            held_vbr = title_vbr; live_vbr = 0x8c1ae400u; hw.tstr = 5u; break;
        }
        const uint32_t first = 0x80000000u | hw.tstr | (uint32_t)hw.ipra << 8 | (c == 3u ? 1u << 25 : 0u) | (c == 4u ? 1u << 26 : 0u);
        const uint32_t controls = 0x0004u | (uint32_t)hw.tcr[2] << 16;
        whose_stream(&n);
        assert(w.mode == (c == 4u ? 0u : 1u) && (timers.state & 15u) == (c == 4u ? 0u : 4u));
        assert(timers.first[0] == first && timers.first[1] == controls);
        assert(T_WITH == (c == 4u ? 0u : 1u) && T_WITHOUT == (c == 4u ? 1u : 0u));
        assert(kui_wire_stop(&w));
        /* Free again by its looks: skipped all the same, in both users'
         * streams and after the counters were zeroed. */
        whose_freed();
        whose_stream(&n2);
        assert(w.mode == (c == 4u ? 2u : 1u) && timers.first[0] == first);
        assert(kui_wire_stop(&w));
        if(c == 4u) continue;
        memset(&n, 0, sizeof n); memset(&n2, 0, sizeof n2);
        /* The other one seen with a priority: no timer from here on. */
        hw.ipra = 0x0300u;
        whose_stream(&n);
        assert(!w.mode && (timers.state & 15u) == 6u && T_WITH == 2u && T_WITHOUT == 1u);
        assert(kui_wire_stop(&w));
        whose_freed();
        whose_stream(&n2);
        assert(!w.mode && T_WITHOUT == 2u);
        wrote(0);
        whose_cut();
        whose_clock_ends();
        assert(kui_wire_stop(&w));
        wrote(0);
    }
    /* The chosen timer's reload and count found all ones, and the other
     * timer's entry the title's: in the first start's record. */
    whose_session(410u);
    hw.tcor[2] = hw.tcnt[2] = 0xffffffffu; hw.slots[17] = HANDLER;
    whose_stream(&n);
    assert(w.mode == 2u && timers.first[0] == (0x80000001u | 1u << 24 | 1u << 27 | 1u << 28) && (timers.state & 15u) == 2u);
    assert(kui_wire_stop(&w));

    /* ---- An entry of zero: the library's "no handler". Off, it is the
     * title's and the stream goes without a timer, with nothing written.
     * On, the timer is taken and the zero comes back. As Guilty Gear X
     * leaves it: both entries zero, timer 2's interrupt bit left set. ---- */
    for(unsigned end = 0; end < 3u; ++end) {
        whose_session(412u + end);
        hw.slots[17] = hw.slots[18] = 0u; hw.tcr[1] = 0u; hw.tcr[2] = 0x0120u;
        whose_stream(&n);
#if KUI_TOY_WIRE_TIMER_ZERO
        assert(w.mode == 1u && w.timer_default == 0u && T_WITH == 1u && !(timers.first[0] & (3u << 24)));
        wrote(2, A_SLOT(1), CALLBACK, A_IPRA, 0x0100u);
        whose_cut();
        wrote(5, A_TSTR, 1u, A_COR(1), 0xffffffffu, A_CNT(1), TICKS, A_CR(1), 0x0022u, A_TSTR, 3u);
        whose_underflow(1u, true);
        if(end == 1u) {
            /* The library sets its table up anew: let go, not barred. */
            hw.slots[17] = 0u;
            whose_cut();
            assert(!w.mode && (timers.state >> 8 & 15u) == KUI_WIRE_LOST_TABLE && !(timers.state & 2u));
            whose_clock_ends();
        } else if(end == 2u) {
            /* A real handler comes in: the title's, and nothing is written. */
            hw.slots[17] = HANDLER;
            whose_cut();
            assert(!w.mode && hw.slots[17] == HANDLER && (timers.state & 2u));
            whose_clock_ends();
        } else whose_cut();
        assert(kui_wire_stop(&w));
        assert(hw.slots[17] == (end == 2u ? HANDLER : 0u) && !hw.slots[18]);
        assert(hw.tcor[1] == 0x11110000u && hw.tcnt[1] == 0x00001111u && !hw.tcr[1] && hw.tstr == 1u);
        if(end != 2u) assert(!hw.ipra);
        whose_stream(&n2);
        assert(w.mode == (end == 2u ? 0u : 1u));
#else
        assert(!w.mode && T_WITHOUT == 1u && (timers.first[0] >> 24 & 3u) == 3u && (timers.state & 15u) == 6u);
        wrote(0);
#endif
        assert(kui_wire_stop(&w));
    }

    /* ---- Two timers let go in one session: the record is the first's. ---- */
    whose_session(420u);
    whose_stream(&n);
    whose_cut();
    hw.tcor[2] = hw.tcnt[2] = 0x00012345u; hw.tcr[2] = 0x0004u;
    kui_wire_service(&w);
    assert(!w.mode && timers.state == 0x0001a444u);
    const uint32_t lost[3] = {timers.lost[0], timers.lost[1], timers.lost[2]};
    assert(lost[0] == (5u | 0x0004u << 8) && lost[1] == 0x00012345u && lost[2] == 0x00012345u);
    whose_clock_ends();
    assert(kui_wire_stop(&w));
    whose_stream(&n2);
    assert(w.mode == 1u && timers.state == 0x0001a464u);
    wrote(2, A_SLOT(1), CALLBACK, A_IPRA, 0x0100u);
    whose_cut();
    looked_so(1u);
    wrote(5, A_TSTR, 5u, A_COR(1), 0xffffffffu, A_CNT(1), TICKS, A_CR(1), 0x0022u, A_TSTR, 7u);
    hw.slots[17] = HANDLER;
    journal_n = 0;
    kui_wire_service(&w);
    wrote(0);
    assert(!w.mode && timers.state == 0x0002a466u);
    assert(timers.lost[0] == lost[0] && timers.lost[1] == lost[1] && timers.lost[2] == lost[2]);
    whose_clock_ends();
    assert(kui_wire_stop(&w));
    whose_freed();
    whose_stream(&n);
    assert(!w.mode && T_WITH == 2u && T_WITHOUT == 1u);
    assert(kui_wire_stop(&w));

    /* ---- A start that fails begins no stream: it is not counted. What it
     * found is the session's first start all the same. ---- */
    whose_session(440u);
    port_stuck = true;
    card_block = 1; card_at = 0;
    memset(&w, 0xa5, sizeof w); memset(&n, 0, sizeof n);
    command_framing();
    journal_n = 0;
    assert(!wire_begin(&w, &n, ring, tables, 0x05, CALLBACK) && w.error == KUI_WIRE_E_START && !w.mode);
    wrote(0);
    assert(!timers.begun && !timers.state && timers.first[0] == 0x80000001u && as_found());
    port_stuck = false;
    whose_stream(&n);
    assert(w.mode == 2u && timers.begun == 1u && timers.state == 0x00000040u);
    assert(kui_wire_stop(&w));

    /* ---- The three counts in the state stop at their ends. ---- */
    whose_session(450u);
    hw.frqcr = 0x0e0au; hw.tcor[0] = 0xffffffffu; hw.tcr[0] = 0x0002u;
    whose_stream(&n);
    /* Entries of the callback outside a wait: to 15. */
    for(unsigned i = 0; i < 17u; ++i) kui_wire_timer(&w);
    assert(w.mode == 2u && timers.state == 0xf0000040u);
    /* Waits the clock ended: to 15. */
    for(unsigned i = 0; i < 17u; ++i) {
        whose_cut();
        assert(timer_armed());
        hw.tcnt0 -= 2u * TICKS + 100u;
        kui_wire_service(&w);
        assert(w.state == KUI_WIRE_RUN && w.mode == 2u);
    }
    assert(timers.state == 0xff000040u);
    assert(kui_wire_stop(&w));
    /* Let-goes: to 255. A table set up anew lets go and does not bar, so a
     * session can see more than that. */
    for(unsigned i = 0; i < 257u; ++i) {
        whose_stream(&n);
        assert(w.mode == 2u);
        hw.slots[18] = title_default;
        assert(kui_wire_stop(&w));
        assert((timers.state >> 16 & 0xffu) == (i < 255u ? i + 1u : 255u));
    }
    assert(timers.state == (0xffff0040u | 7u << 8 | 2u << 12));
    title_vbr = live_vbr = 0x8c00f400u; title_default = 0x8c0be408u; held_vbr = 0;
    printf("  Test 104, whose the timer is: nothing of a timer's registers written at a stream's start, and control, "
           "reload and count as found after every wait and at the stream's end; every row of both tables with what was "
           "written, in its order, and what was not; the look's six reads in their order; a timer the title had its hand "
           "on not taken again by either user, one let go for a moved base or a table set up anew taken again; the first "
           "start's and the first let-go's records word for word; the callback outside a wait counted and kept; an "
           "underflow between any two reads of a look the wait's end; the clock's end on its profile only; a standing "
           "flag kept through a wait that underflows; registers that read back other than written marked, not let go; the "
           "callback's entry under a wait judged as any look but for the count; a level of the title's left; a failed "
           "start not counted; the state's three counts stopped at their ends\n");
}
#if KUI_TOY_ROUTE_REBIND
/* The serial route bound again (docs/cdda-sci-route-rebind-spec.md, 2.3
 * and 2.4): kui_wire_route_hook alone, one scenario for each row. The
 * title is the one of the scenarios above, at its own vector base; the
 * stage's bind saved that base and its default in the reader's region. */
#define A_ERI (TABLE + 0x5cu)
#define A_RXI (TABLE + 0x60u)
#define S_ERI 23u
#define S_RXI 24u
static unsigned hook_calls, hook_writes;
static void route_low_hook(void) { ++hook_calls; hook_writes = journal_n; }
static uint32_t *route_saved(void) { return (uint32_t *)(void *)(route_region + KUI_NATIVE_SDK_SCI_COOKIE_OFFSET); }
/* A session: the title's table as its SDK set it up, the stage's bind on
 * it, the low reader as installed. */
static void route_session(void) {
    whose_session(401u);
    route_saved()[0] = KUI_NATIVE_SDK_SCI_COOKIE;
    route_saved()[1] = title_default;
    route_saved()[2] = title_vbr;
    hw.slots[S_ERI] = hw.slots[S_RXI] = ROUTE_CALLBACK;
    low.entry = ROUTE_DESCRIPTOR;
    low.words[0] = KUI_NATIVE_SDK_SCI_DESCRIPTOR_MAGIC; low.words[1] = KUI_NATIVE_SDK_SCI_DESCRIPTOR_VERSION;
    low.words[2] = KUI_NATIVE_SDK_SCI_DESCRIPTOR_BYTES; low.words[3] = ROUTE_CALLBACK; low.words[4] = ROUTE_STORAGE;
    low.storage = ROUTE_STORAGE; low.region = ROUTE_REGION;
    route_stuck = 0;
}
/* The SDK fills its table anew. */
static void route_fill(void) { hw.slots[S_ERI] = hw.slots[S_RXI] = title_default; }
#define CAUSE() (timers.lost[0] >> 18 & 7u)
#define COUNT() (timers.lost[0] >> 21)
/* One take-over: hook() called once, last, behind every write. */
static void route_take(void) {
    journal_n = looked_n = 0;
    hook_calls = 0;
    kui_wire_route_hook(&route_report, route_region, route_low_hook);
    assert(hook_calls == 1u && hook_writes == journal_n);
}
/* A refusal: nothing written, the cause recorded, nothing counted. */
static void route_refused(int line, uint32_t cause) {
    const uint32_t eri = hw.slots[S_ERI], rxi = hw.slots[S_RXI];
    route_take();
    if(journal_n || CAUSE() != cause || COUNT() || hw.slots[S_ERI] != eri || hw.slots[S_RXI] != rxi) {
        fprintf(stderr, "line %d: refusal %u expected; cause %u, count %u, %u writes\n", line, cause, CAUSE(), COUNT(),
            journal_n);
        abort();
    }
}
static void route_rule(void) {
    /* ---- The route whole: nothing written. ---- */
    route_session();
    route_take();
    wrote(0);
    assert(!timers.lost[0] && hw.slots[S_ERI] == ROUTE_CALLBACK && hw.slots[S_RXI] == ROUTE_CALLBACK);
    /* ---- Both entries the default: ERI, then RXI, then hook(). ---- */
    route_fill();
    route_take();
    wrote(2, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK);
    assert(COUNT() == 1u && !CAUSE() && hw.slots[S_ERI] == ROUTE_CALLBACK && hw.slots[S_RXI] == ROUTE_CALLBACK);
    /* Every other entry of the table as it was. */
    for(unsigned i = 0; i < 64u; ++i) assert(i == S_ERI || i == S_RXI || hw.slots[i] == title_default);
    /* The route whole again: nothing more. */
    route_take();
    wrote(0);
    assert(COUNT() == 1u);
    /* ---- A second fill: counted again. ---- */
    route_fill();
    route_take();
    wrote(2, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK);
    assert(timers.lost[0] == 2u << 21);
    /* A timer let go afterwards keeps bits 18 to 31 and stores its own
     * below them (the title starts the timer between two waits: reason 2,
     * toy_wire_stream.c timer_look). */
    whose_stream(&n);
    whose_cut();
    whose_underflow(2u, true);
    hw.tstr |= 4u;
    const uint32_t tstr = hw.tstr, cr = hw.tcr[2];
    whose_cut();
    assert(!w.mode && (timers.state >> 8 & 15u) == 2u);
    assert(timers.lost[0] == (2u << 21 | tstr | cr << 8));
    whose_clock_ends();
    assert(kui_wire_stop(&w));
    /* And the re-bind keeps the timer's bits. */
    route_fill();
    route_take();
    assert(timers.lost[0] == (3u << 21 | tstr | cr << 8));

    /* ---- First refusals: nothing written, the cause, hook() once. ---- */
    /* BASE: the live vector base moved. */
    route_session(); route_fill();
    live_vbr = 0x8c1ae400u; held_vbr = title_vbr;
    route_refused(__LINE__, 1u);
    /* OTHER: a handler in both, or in one with the callback in the other. */
    route_session(); hw.slots[S_ERI] = hw.slots[S_RXI] = HANDLER; route_refused(__LINE__, 2u);
    route_session(); hw.slots[S_ERI] = HANDLER; route_refused(__LINE__, 2u);
    route_session(); hw.slots[S_RXI] = HANDLER; route_refused(__LINE__, 2u);
    /* HALF, both ways, beside the callback or beside a handler. */
    route_session(); hw.slots[S_ERI] = title_default; route_refused(__LINE__, 3u);
    route_session(); hw.slots[S_RXI] = title_default; route_refused(__LINE__, 3u);
    route_session(); hw.slots[S_ERI] = title_default; hw.slots[S_RXI] = HANDLER; route_refused(__LINE__, 3u);
    route_session(); hw.slots[S_ERI] = HANDLER; hw.slots[S_RXI] = title_default; route_refused(__LINE__, 3u);
    /* WORDS: no cookie; the default 0; a vector base the check refuses. */
    for(unsigned c = 0; c < 5u; ++c) {
        route_session(); route_fill();
        switch(c) {
        case 0: route_saved()[0] = 0u; break;
        case 1: route_saved()[0] = KUI_NATIVE_SDK_SCI_COOKIE ^ 1u; break;
        case 2: route_saved()[1] = 0u; break;
        case 3: route_saved()[2] = title_vbr + 4u; break;
        default: route_saved()[2] = 0x8d000000u; break;
        }
        route_refused(__LINE__, 5u);
    }
    /* RESIDENT: each bound, the magic, the version, the size, an odd
     * callback, another region. */
    for(unsigned c = 0; c < 17u; ++c) {
        route_session(); route_fill();
        switch(c) {
        case 0: low.entry = ROUTE_DESCRIPTOR + 2u; break;
        case 1: low.entry = ROUTE_BASE + 36u; break;
        case 2: low.entry = ROUTE_LIMIT - 16u; break;
        case 3: low.words[0] ^= 1u; break;
        case 4: low.words[1] = 2u; break;
        case 5: low.words[2] = 24u; break;
        case 6: low.words[3] = ROUTE_CALLBACK + 1u; break;
        case 7: low.words[3] = ROUTE_BASE + 36u; break;
        case 8: low.words[3] = ROUTE_LIMIT; break;
        case 9: low.words[4] = low.storage = ROUTE_STORAGE + 2u; break;
        case 10: low.words[4] = low.storage = ROUTE_DESCRIPTOR + 16u; break;
        case 11: low.words[4] = low.storage = ROUTE_LIMIT; break;
        case 12: low.region = ROUTE_REGION + 0x1000u; break;
        case 13: low.region = ROUTE_REGION + 4u; break;
        case 14: /* the same place by its uncached address: the same region */
            low.region = ROUTE_REGION | 0x20000000u; break;
        case 15: /* the highest places that prove: the region word at limit - 4 behind the descriptor */
            low.entry = ROUTE_LIMIT - 24u; low.words[3] = ROUTE_LIMIT - 2u; low.words[4] = low.storage = ROUTE_LIMIT - 4u;
            break;
        default: /* the lowest places that prove */
            low.entry = ROUTE_BASE + 40u; low.words[3] = ROUTE_BASE + 40u; low.words[4] = low.storage = ROUTE_BASE + 60u;
            break;
        }
        if(c >= 14u) {
            route_take();
            wrote(2, A_ERI, low.words[3], A_RXI, low.words[3]);
            assert(COUNT() == 1u && !CAUSE());
        } else route_refused(__LINE__, 4u);
    }
    /* ---- A first refusal stays when another follows, and a later pair of
     * defaults is still bound again. ---- */
    route_session(); hw.slots[S_ERI] = title_default; route_refused(__LINE__, 3u);
    hw.slots[S_ERI] = hw.slots[S_RXI] = HANDLER;
    route_take();
    wrote(0);
    assert(CAUSE() == 3u && !COUNT());
    route_fill();
    route_take();
    wrote(2, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK);
    assert(CAUSE() == 3u && COUNT() == 1u);
    live_vbr = 0x8c1ae400u; held_vbr = title_vbr;
    route_take();
    wrote(0);
    assert(CAUSE() == 3u && COUNT() == 1u);
    /* ---- VERIFY: the entries do not read back. The default goes back into
     * both, and the next pair of defaults is not written. ---- */
    for(unsigned c = 0; c < 2u; ++c) {
        route_session(); route_fill();
        if(c) { hw.slots[S_ERI] = hw.slots[S_RXI] = HANDLER; route_refused(__LINE__, 2u); route_fill(); }
        route_stuck = title_default;
        route_take();
        wrote(4, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK, A_ERI, title_default, A_RXI, title_default);
        assert(CAUSE() == 6u && !COUNT() && hw.slots[S_ERI] == title_default && hw.slots[S_RXI] == title_default);
        route_stuck = 0;
        route_take();
        wrote(0);
        assert(CAUSE() == 6u && !COUNT());
    }
    /* Only one of the two read back: the same. */
    route_session(); route_fill();
    route_stuck = ROUTE_CALLBACK ^ 0x10u;
    route_take();
    wrote(4, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK, A_ERI, title_default, A_RXI, title_default);
    assert(CAUSE() == 6u);
    /* ---- FULL: at 2,047 nothing is written, the cause 7, and no more. ---- */
    route_session(); route_fill();
    timers.lost[0] = 2046u << 21 | 1u << 18 | 0x2abcdu;
    route_take();
    wrote(2, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK);
    assert(timers.lost[0] == (2047u << 21 | 1u << 18 | 0x2abcdu));
    route_fill();
    route_take();
    wrote(0);
    assert(timers.lost[0] == (2047u << 21 | 7u << 18 | 0x2abcdu));
    route_fill();
    route_take();
    wrote(0);
    assert(timers.lost[0] == (2047u << 21 | 7u << 18 | 0x2abcdu));
    title_vbr = live_vbr = 0x8c00f400u; title_default = 0x8c0be408u; held_vbr = 0;
    printf("  the serial route bound again: the route whole, nothing written; both entries the default, the callback "
           "into ERI then RXI, counted, then hook(); a second fill counted again; a timer let go keeps bits 18 to 31; "
           "BASE, OTHER, HALF both ways, WORDS and RESIDENT (each bound, magic, version, size, an odd callback, another "
           "region) write nothing and record their cause; a first refusal stays and a later pair is bound again; "
           "VERIFY writes the default back and stops; FULL at 2,047; hook() called once, last, every time\n");
}
#if KUI_NATIVE_LATE_ROUTE
/* The late route bind (docs/cdda-f1-later-round-3-spec.md 3.5, section 4):
 * the stage left its record and bound nothing; every re-bind first proves
 * the live table by the late rule. A full family's vector: 24 words, the
 * scratch word 20, the common word 22. */
#define LATE_NORMAL (LATE_VECTOR + 0x8cu)
#define LATE_FPU (LATE_VECTOR + 0x1f4u)
static uint32_t *late_record(void) { return (uint32_t *)(void *)route_region; }
#define LATE_STATE() (late_record()[KUI_NATIVE_SDK_SCI_LATE_STATE])
/* A session waiting: the stage's record of the title's vector, its copy
 * equal to the image but for the scratch word. */
static void late_session(void) {
    route_session();
    for(unsigned i = 0; i < 25u; ++i) late_image[i] = 0x6000a000u + 0x01010101u * i;
    late_image[1u + 20u] = 0x11111111u;
    late_image[1u + 22u] = LATE_FPU;
    for(unsigned i = 0; i < 24u; ++i) late_copy[i] = late_image[1u + i];
    late_copy[20] = 0x22222222u;
    uint32_t mark = KUI_NATIVE_SDK_SCI_LATE_MAGIC;
    for(unsigned i = 0; i < 24u; ++i) if(i != 20u && i != 22u) mark = kui_native_sdk_sci_late_mix(mark, late_image[1u + i]);
    memset(route_region, 0, 32u);
    uint32_t *const r = late_record();
    r[KUI_NATIVE_SDK_SCI_LATE_VECTOR] = LATE_VECTOR; r[KUI_NATIVE_SDK_SCI_LATE_NORMAL] = LATE_NORMAL;
    r[KUI_NATIVE_SDK_SCI_LATE_FPU] = LATE_FPU; r[KUI_NATIVE_SDK_SCI_LATE_ORIGINAL] = title_default;
    r[KUI_NATIVE_SDK_SCI_LATE_MAGIC_WORD] = KUI_NATIVE_SDK_SCI_LATE_MAGIC; r[KUI_NATIVE_SDK_SCI_LATE_MARK] = mark;
    /* The stage bound nothing: the table as the SDK left it. */
    hw.slots[S_ERI] = hw.slots[S_RXI] = title_default;
    late_reads = 0u;
}
/* A late refusal: nothing written, the route's cause and count unchanged,
 * hook() once (route_take), the record's words but the state unchanged, and
 * the state's refusal `first`. */
static void late_refused(int line, uint32_t first) {
    const uint32_t lost = timers.lost[0];
    uint32_t words[8];
    memcpy(words, route_region, sizeof words);
    route_take();
    bool ok = !journal_n && timers.lost[0] == lost && hw.slots[S_ERI] == title_default && hw.slots[S_RXI] == title_default;
    for(unsigned i = 0; i < 8u; ++i) ok = ok && (i == KUI_NATIVE_SDK_SCI_LATE_STATE || late_record()[i] == words[i]);
    ok = ok && (LATE_STATE() & KUI_NATIVE_SDK_SCI_LATE_REFUSAL_MASK) == first << KUI_NATIVE_SDK_SCI_LATE_REFUSAL_SHIFT &&
        (LATE_STATE() & ~KUI_NATIVE_SDK_SCI_LATE_REFUSAL_MASK) == (words[KUI_NATIVE_SDK_SCI_LATE_STATE] & 1u);
    if(!ok) {
        fprintf(stderr, "line %d: late refusal %08x expected; state %08x, %u writes, record %08x\n", line, first,
            LATE_STATE(), journal_n, timers.lost[0]);
        abort();
    }
}
static void late_rule(void) {
    /* ---- Waiting, the copy equal to the image: the bind, count 1, state 1. ---- */
    late_session();
    route_take();
    wrote(2, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK);
    assert(COUNT() == 1u && !CAUSE() && LATE_STATE() == KUI_NATIVE_SDK_SCI_LATE_BOUND && late_reads);
    /* The route whole again: the rule not run, nothing written. */
    late_reads = 0u;
    route_take();
    wrote(0);
    assert(COUNT() == 1u && !late_reads && LATE_STATE() == KUI_NATIVE_SDK_SCI_LATE_BOUND);
    /* ---- A second fill after the bind: bound again under the rule, count 2. ---- */
    route_fill();
    route_take();
    wrote(2, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK);
    assert(COUNT() == 2u && !CAUSE() && LATE_STATE() == KUI_NATIVE_SDK_SCI_LATE_BOUND && late_reads);
    /* ...and a second fill that the rule refuses: nothing written, count 2,
     * the bound bit kept beside the refusal. */
    route_fill();
    late_copy[3] ^= 0x100u;
    late_refused(__LINE__, KUI_NATIVE_SDK_SCI_LATE_STUB | 3u << 8);
    assert(COUNT() == 2u && (LATE_STATE() & KUI_NATIVE_SDK_SCI_LATE_BOUND));
    /* The scratch word of the copy is the copy's own: it binds. */
    late_session();
    late_copy[20] = 0u;
    route_take();
    wrote(2, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK);
    assert(COUNT() == 1u && LATE_STATE() == KUI_NATIVE_SDK_SCI_LATE_BOUND);
    /* The common word the plain handler in both: it binds. */
    late_session();
    late_image[1u + 22u] = late_copy[22] = LATE_NORMAL;
    /* (The common word is not in the mark.) */
    route_take();
    wrote(2, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK);
    assert(COUNT() == 1u && LATE_STATE() == KUI_NATIVE_SDK_SCI_LATE_BOUND);

    /* ---- Waiting, each refusal: nothing written, the cause and the count
     * unchanged, hook() once, the state's refusal the first one. ---- */
    /* ROLES: the magic kept, the spare word set; a default other than the saved one. */
    late_session(); late_record()[KUI_NATIVE_SDK_SCI_LATE_SPARE] = 1u;
    late_refused(__LINE__, KUI_NATIVE_SDK_SCI_LATE_ROLES);
    late_session(); late_record()[KUI_NATIVE_SDK_SCI_LATE_ORIGINAL] = title_default + 4u;
    late_refused(__LINE__, KUI_NATIVE_SDK_SCI_LATE_ROLES);
    /* STUB: each fixed word alone, its index in bits 16 to 20. */
    for(unsigned i = 0; i < 24u; ++i) {
        if(i == 20u || i == 22u) continue;
        late_session(); late_copy[i] ^= 0x80000000u;
        late_refused(__LINE__, KUI_NATIVE_SDK_SCI_LATE_STUB | i << 8);
        assert((LATE_STATE() >> 16 & 31u) == i);
    }
    /* COMMON: the live word neither handler; the image's neither. */
    late_session(); late_copy[22] = title_default;
    late_refused(__LINE__, KUI_NATIVE_SDK_SCI_LATE_COMMON);
    late_session(); late_image[1u + 22u] = title_default;
    late_refused(__LINE__, KUI_NATIVE_SDK_SCI_LATE_COMMON);
    /* MARK_LOST: the image and the copy changed alike after the mark. */
    late_session(); late_image[1u + 5u] ^= 0x40u; late_copy[5] ^= 0x40u;
    late_refused(__LINE__, KUI_NATIVE_SDK_SCI_LATE_MARK_LOST);
    /* A second, other refusal keeps the first; then a good table binds and
     * sets bit 0 beside it. */
    late_session(); late_copy[7] ^= 1u;
    late_refused(__LINE__, KUI_NATIVE_SDK_SCI_LATE_STUB | 7u << 8);
    late_copy[7] ^= 1u; late_copy[22] = title_default;
    late_refused(__LINE__, KUI_NATIVE_SDK_SCI_LATE_STUB | 7u << 8);
    late_copy[22] = LATE_FPU;
    route_take();
    wrote(2, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK);
    assert(COUNT() == 1u && !CAUSE() &&
        LATE_STATE() == (KUI_NATIVE_SDK_SCI_LATE_BOUND | (KUI_NATIVE_SDK_SCI_LATE_STUB | 7u << 8) << 8));

    /* ---- Waiting, the entries HALF or OTHER: today's causes, the rule not
     * run, the state unchanged. ---- */
    late_session(); hw.slots[S_ERI] = ROUTE_CALLBACK;
    route_refused(__LINE__, 3u);
    assert(!late_reads && !LATE_STATE());
    late_session(); hw.slots[S_ERI] = hw.slots[S_RXI] = HANDLER;
    route_refused(__LINE__, 2u);
    assert(!late_reads && !LATE_STATE());

    /* ---- Not waiting: the record's words without the magic are not read
     * as a record and are left as they were; the bind is today's. ---- */
    route_session(); route_fill();
    for(unsigned i = 0; i < 8u; ++i) late_record()[i] = 0x5a5a0000u + i;
    late_reads = 0u;
    route_take();
    wrote(2, A_ERI, ROUTE_CALLBACK, A_RXI, ROUTE_CALLBACK);
    assert(COUNT() == 1u && !late_reads);
    for(unsigned i = 0; i < 8u; ++i) assert(late_record()[i] == 0x5a5a0000u + i);
    memset(route_region, 0, 32u);
    title_vbr = live_vbr = 0x8c00f400u; title_default = 0x8c0be408u; held_vbr = 0;
    printf("  the late route bind: waiting, a copy equal to the image bound under the late rule (count 1, state 1), a "
           "second fill bound again (count 2); any scratch word, either handler in the common word; ROLES, STUB for "
           "each fixed word, COMMON both ways and MARK_LOST write nothing, keep the route's cause and count and record "
           "the first refusal; a later good table binds beside it; HALF and OTHER as today with the rule not run; "
           "without the record's magic the bind is today's and the region's first words are untouched\n");
}
#endif
#endif
#endif

#if KUI_TOY_CDDA_RUN
/* docs/cdda-run-spec.md 11.1: a run's three card steps on the model. The
 * low reader's stream stands paused in front of a block (command framing,
 * the card deselected inside its CMD18); the channel holds its owner's
 * registers. */
static const uint32_t run_saved_hw[4] = {0x11u, 0x22u, 0x33u, 0u};
static void run_paused(uint32_t block) {
    hw_new(); hw.dmaor = 0x8201u;
    for(unsigned i = 0; i < 64; ++i) hw.slots[i] = 0x8c0be408u;
    command_framing();
    hw.sar = run_saved_hw[0]; hw.dar = run_saved_hw[1]; hw.count = run_saved_hw[2]; hw.chcr = run_saved_hw[3];
    stall_every = 0; until_stall = 100u; dense_left = 0; lose_count = 0;
    sdir_answer = 1u;
    card_block = block; card_at = 0;
    memset(&w, 0, sizeof w);
    memset(run_area, 0xa5, sizeof run_area);
    run_port_stuck = run_standby_stuck = false;
}
/* The card's bytes from (block, at) on, as sent, without clocking it. */
static void run_expect(uint32_t block, uint32_t at, uint8_t *out, unsigned count) {
    const uint32_t keep_block = card_block, keep_at = card_at;
    const bool keep_token = card_token;
    const uint64_t keep_clocked = clocked;
    card_block = block; card_at = at;
    for(unsigned i = 0; i < count; ++i) out[i] = card_byte();
    card_block = keep_block; card_at = keep_at; card_token = keep_token; clocked = keep_clocked;
}
/* Command framing as the low reader left it, the card deselected, the
 * channel its owner's (or as `channel` names). */
static void run_framed(const uint32_t *channel) {
    assert(hw.scr == 0x30u && hw.smr == 0x80u && hw.brr == 0u && hw.scmr == 0u && hw.sptr == 0x05u);
    assert((hw.pdtr & 0x80u) && !(hw.stbcr & 1u) && !(hw.ssr & 0x78u));
    assert(hw.sar == channel[0] && hw.dar == channel[1] && hw.count == channel[2] && hw.chcr == channel[3]);
}
static void run_steps(void) {
    const unsigned long overruns_kept = overruns;
    uint32_t saved[4];
    const uint32_t to = RUN_PHYS, bytes = 4096u;
    bool running;
    unsigned refusals = 0;
    /* 1. Every refusal of arm by a precondition: nothing written, nothing
     * clocked, the saved array untouched. */
    for(unsigned k = 0; k < 13u; ++k) {
        run_paused(5u);
        uint32_t sptr = 0x05u;
        switch(k) {
        case 0: sptr = 0x0du; break;                 /* the port's output enables */
        case 1: sptr = 0x07u; break;
        case 2: hw.scr = 0x00u; break;               /* not command framing */
        case 3: hw.smr = 0x00u; break;
        case 4: hw.brr = 1u; break;
        case 5: hw.ssr |= 0x40u; break;              /* a byte held */
        case 6: hw.ssr |= 0x20u; break;              /* an error flag */
        case 7: hw.ssr |= 0x08u; break;
        case 8: hw.pdtr &= (uint16_t)~0x80u; break;  /* the card selected */
        case 9: hw.stbcr = 1u; break;                /* the module stopped */
        case 10: hw.chcr = 1u; break;                /* the channel busy */
        case 11: hw.chcr = 4u; break;
        default: hw.dmaor = 0x8205u; break;          /* the DMAC not sound */
        }
        const __typeof__(hw) before = hw;
        const uint64_t clocked_before = clocked;
        for(unsigned i = 0; i < 4u; ++i) saved[i] = 0xdead0000u + i;
        run_log_on = true; run_log_n = 0;
        assert(!kui_wire_run_arm(to, bytes, sptr, saved));
        run_log_on = false;
        assert(!run_log_n && !memcmp(&before, &hw, sizeof hw) && clocked == clocked_before);
        for(unsigned i = 0; i < 4u; ++i) assert(saved[i] == 0xdead0000u + i);
        ++refusals;
    }
    /* 2. The refusal at the port's read-back: the card selected and let go
     * again with nothing clocked, the port as it was, SCR, SCMR and the
     * channel never written. */
    run_paused(5u);
    run_port_stuck = true;
    {
        const uint64_t clocked_before = clocked;
        run_log_on = true; run_log_n = 0;
        assert(!kui_wire_run_arm(to, bytes, 0x05u, saved));
        run_log_on = false;
        assert(clocked == clocked_before);
        run_framed(run_saved_hw);
        assert(run_log_n == 4u && run_log[0].a == 0xff800030u && !(run_log[0].v & 0x80u) &&
            run_log[1].a == 0xffe0001cu && run_log[1].v == 0x83u &&
            run_log[2].a == 0xff800030u && (run_log[2].v & 0x80u) &&
            run_log[3].a == 0xffe0001cu && run_log[3].v == 0x05u);
    }
    /* 3. The write order of arm, and the channel's registers saved for
     * their owner. */
    run_paused(5u);
    run_log_on = true; run_log_n = 0;
    assert(kui_wire_run_arm(to, bytes, 0x05u, saved));
    run_log_on = false;
    {
        static const uint32_t order[][2] = {
            {0xffe0001cu, 0x83u}, {0xffe00008u, 0u}, {0xffe00018u, 8u}, {0xffa0001cu, 0u},
            {0xffa00010u, 0x1fe00014u}, {0xffa00014u, RUN_PHYS}, {0xffa00018u, 4096u},
            {0xffa0001cu, 0x4911u}, {0xffe00008u, 0x50u},
        };
        assert(run_log_n == 10u && run_log[0].a == 0xff800030u && !(run_log[0].v & 0x80u));
        for(unsigned i = 0; i < 9u; ++i) assert(run_log[i + 1u].a == order[i][0] && run_log[i + 1u].v == order[i][1]);
        for(unsigned i = 0; i < 4u; ++i) assert(saved[i] == run_saved_hw[i]);
    }
    /* 4. Stored and running in each state of the channel. */
    assert(kui_wire_run_stored(to, bytes, &running) == 0u && running);
    pump(700u);
    assert(kui_wire_run_stored(to, bytes, &running) == 700u && running);
    /* (A look at the status clocks a byte every fourth time: not this one,
     * while the channel does not take it.) */
    hw.dmaor = 0x8205u; looks = 0;
    assert(kui_wire_run_stored(to, bytes, &running) == 700u && !running);
    hw.dmaor = 0x8201u;
    hw.dar = to + bytes + 1u;
    assert(kui_wire_run_stored(to, bytes, &running) == UINT32_C(0xffffffff));
    hw.dar = to + 700u; hw.sar = 0x0c001234u;
    assert(kui_wire_run_stored(to, bytes, &running) == UINT32_C(0xffffffff));
    hw.sar = 0x1fe00014u;
    pump(100000u);  /* to the count's end: the next byte held, the one after it lost */
    assert((hw.chcr & 2u) && (hw.ssr & 0x20u));
    assert(kui_wire_run_stored(to, bytes, &running) == bytes && !running);
    /* An overrun in the middle: the channel stops short, ORER stands. */
    run_paused(9u);
    lose_byte(10u, 37u);
    assert(kui_wire_run_arm(to, bytes, 0x05u, saved));
    pump(100000u);
    {
        const uint32_t at = kui_wire_run_stored(to, bytes, &running);
        assert(!running && (hw.ssr & 0x20u) && !(hw.chcr & 2u) && at && at < bytes);
    }
    lose_count = 0;
    /* 5. End on a live reception: stopped on a whole byte (the model
     * asserts that SCR is never cleared while it receives), two bytes
     * clocked at most, the bytes stored the card's as sent, the SCI in
     * command framing and the channel its owner's again. */
    for(unsigned n = 1u; n < 4000u; n += 397u) {
        static uint8_t expect[8192];
        run_paused(5u);
        assert(kui_wire_run_arm(to, bytes, 0x05u, saved));
        pump(n);
        uint32_t left = 0xffffu;
        const uint64_t clocked_before = clocked;
        assert(kui_wire_run_end(&w, to, bytes, 0x05u, saved, &left) == 1);
        assert(clocked - clocked_before <= 2u && left < bytes && bytes - left >= n - 1u);
        run_framed(run_saved_hw);
        run_expect(5u, 0u, expect, bytes - left);
        assert(!memcmp(run_area, expect, bytes - left));
        for(uint32_t i = bytes - left; i < bytes; ++i) assert(run_area[i] == 0xa5u);
    }
    /* 6. End on one that ended by itself: all of it stored. */
    {
        static uint8_t expect[8192];
        run_paused(7u);
        assert(kui_wire_run_arm(to, 2064u, 0x05u, saved));
        pump(100000u);
        uint32_t left = 0xffffu;
        const uint64_t clocked_before = clocked;
        assert(kui_wire_run_end(&w, to, 2064u, 0x05u, saved, &left) == 1 && !left && clocked == clocked_before);
        run_framed(run_saved_hw);
        run_expect(7u, 0u, expect, 2064u);
        assert(!memcmp(run_area, expect, 2064u) && run_area[2064] == 0xa5u);
    }
    /* 7. End on a channel that became someone else's: left as they set it,
     * the SCI handed back all the same. */
    {
        run_paused(5u);
        assert(kui_wire_run_arm(to, bytes, 0x05u, saved));
        pump(300u);
        static const uint32_t theirs[4] = {0x0c100000u, 0x0c200000u, 0x40u, 0x1234u & ~1u};
        hw.sar = theirs[0]; hw.dar = theirs[1]; hw.count = theirs[2]; hw.chcr = theirs[3];
        uint32_t left = 0xffffu;
        assert(kui_wire_run_end(&w, to, bytes, 0x05u, saved, &left) == 0 && left == 0xffffu);
        run_framed(theirs);
    }
    /* 8. End with a hand-back that fails: -1, the channel's registers not
     * written back. */
    {
        run_paused(5u);
        assert(kui_wire_run_arm(to, bytes, 0x05u, saved));
        pump(300u);
        run_standby_stuck = true;
        uint32_t left = 0xffffu;
        assert(kui_wire_run_end(&w, to, bytes, 0x05u, saved, &left) == -1 && left == 0xffffu);
        assert(hw.sar == 0x1fe00014u && hw.dar != run_saved_hw[1]);
        run_standby_stuck = false;
    }
    printf("  runs' card steps (docs/cdda-run-spec.md 11.1): %u refusals of arm touch nothing; the read-back's refusal "
           "clocks nothing; arm's writes in order; stored and running in every channel state; ends live, by itself, "
           "on a foreign channel and on a failed hand-back as the spec has them\n", refusals);
    overruns = overruns_kept;
}
#endif
int main(int argc, char **argv) {
    /* What the statements below rest on besides the CRC16 is the card's:
     * no block of idle-looking bytes has a CRC16 byte that looks idle too.
     * Such a block, its token lost, could be passed over whole as a gap. */
    for(uint32_t block = 1; block <= BLOCKS / 4u + 2u; ++block) {
        if(block % 13u != 6u) continue;
        uint8_t data[512];
        for(unsigned i = 0; i < 512u; ++i) data[i] = data_byte(block, i);
        const uint16_t crc = crc16(data, 512u);
        assert(crc >> 8 != 0xffu && (crc & 0xffu) != 0xffu);
    }
#if KUI_TOY_CDDA_RUN
    run_steps();
#endif
    unsigned long total = 0, restarts = 0, wrong[3] = {0}, wrong_same = 0, rewinds[4] = {0};
#if KUI_TOY_WIRE_TITLES
    unsigned long waits_held = 0, waits_ended = 0;
#endif
#if KUI_TOY_WIRE_CLEAN
    unsigned long kinds[3] = {0};
#endif
#if KUI_TOY_WIRE_MSB
    unsigned long orders[3] = {0}, unsettled = 0, backs = 0;
#endif
#if KUI_TOY_WIRE_TIMER
    unsigned long timed[2] = {0};   /* courses with a timer: Toy Commander's, another title's */
#endif
    printf("Test %u card stream on the wire model:\n", KUI_TOY_WIRE_TICK ? 69u : KUI_TOY_WIRE_TIMER ? 81u : KUI_TOY_WIRE_QUERY ? 80u : KUI_TOY_WIRE_TITLES ? 79u : KUI_TOY_WIRE_ANY ? 78u : KUI_TOY_WIRE_SEQ ? 77u : KUI_TOY_WIRE_FLUID ? 76u : KUI_TOY_WIRE_STEADY ? 75u : KUI_TOY_WIRE_LEAN ? 74u : KUI_TOY_WIRE_IDLE ? 73u : KUI_TOY_WIRE_PACE ? 72u : KUI_TOY_WIRE_WORDS ? 71u : KUI_TOY_WIRE_CACHED ? 70u : 68u);
    const unsigned runs = argc > 1 ? (unsigned)atoi(argv[1]) : 12u;
#if KUI_TOY_WIRE_TIMER
    /* Test 104: the courses' writes to the timers, the priorities and the
     * table, for a comparison of two builds. */
    if(getenv("KUI_WIRE_WRITE_LOG")) {
        write_log = fopen(getenv("KUI_WIRE_WRITE_LOG"), "w");
        if(!write_log) { perror("KUI_WIRE_WRITE_LOG"); return 2; }
    }
#endif
    for(unsigned run = 0; run < runs; ++run) {
        seed = 77u + run * 1000u;
        hw_new(); hw.dmaor = 0x8201u; hw.sar = 0x11; hw.dar = 0x22; hw.count = 0x33;
        for(unsigned i = 0; i < 64; ++i) hw.slots[i] = 0x8c0be408u;
#if KUI_TOY_WIRE_TIMER
        /* Test 81: every third course is another title's, its table at
         * another vector base and another callback in its unused entries.
         * The stream takes its timer there as in Toy Commander. */
        title_vbr = live_vbr = run % 3u == 1u ? 0x8c1ad400u : 0x8c00f400u;
        title_default = run % 3u == 1u ? 0x8c1add0cu : 0x8c0be408u;
        for(unsigned i = 0; i < 64; ++i) hw.slots[i] = title_default;
        /* What the title has in its spare timers' registers. */
        for(unsigned k = 1; k < 3u; ++k) { hw.tcor[k] = 0x33330000u + k; hw.tcnt[k] = 0x00004444u + k; hw.tcr[k] = (uint16_t)(0x0001u + k); }
#endif
        hw.tstr = 1u;                            /* the game's clock, TMU0, runs */
        if(run % 5u == 4u) hw.tstr = 7u;        /* no free timer */
        else if(run % 2u) hw.tstr = 5u;          /* TMU2 busy: TMU1 */
        stall_every = run % 4u == 0 ? 0u : 600u << (run % 3u);
        stall_percent_dense = run % 4u == 0 ? 0u : 10u * (run % 7u);
        until_stall = 100u; dense_left = 0;
        uint32_t expect = 1; card_block = 1; card_at = 0;
        /* Where in the stream the wanted block's data begins. A stream
         * begins with the wanted block's gap, and every byte the card
         * sends has a position, lost or not. */
        uint32_t place = gap_of(expect) + 1u;
#if KUI_TOY_WIRE_MSB
        unsigned undecided = 0;
        bool backed = false;    /* an honoured order given up */
        sdir_answer = run % 3u;
#endif
        const unsigned long overruns_before = overruns;
        const uint8_t timers_before = hw.tstr;
#if KUI_TOY_WIRE_TICK
        uint32_t asked = 0;
#endif
        memset(&w, 0, sizeof w); memset(&n, 0, sizeof n);
        command_framing();
        memset(ring, 0xa5, sizeof ring);
        assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u));
#if KUI_TOY_WIRE_TIMER
        /* The timer the title leaves free, in either title, and its entry
         * in that title's table the stream's own while it runs. */
        assert(w.mode == (run % 5u == 4u ? 0u : run % 2u ? 1u : 2u));
        for(unsigned i = 0; i < 64; ++i) assert(hw.slots[i] == (w.mode && i == 16u + w.mode ? 0x8c421234u : title_default));
#endif
        unsigned idle = 0; uint32_t last_gaps = 0;
        while(expect < BLOCKS / 4u) {
            pump(1u + rnd() % 3000u);
#if KUI_TOY_WIRE_TITLES
            /* Test 79: a wait without a timer lasts its time by the game's
             * clock. A look before that leaves it standing, however often
             * it comes; the first look after it ends it. (Each look reads
             * the clock, which moves it on by three ticks here; between
             * the game's calls it moves on by up to half a millisecond.) */
            if(w.state == KUI_WIRE_WAIT && !w.mode) {
                const bool due = w.wait_tick - (hw.tcnt0 - 3u) >= w.wait_ticks;
                kui_wire_service(&w);
                assert((w.state != KUI_WIRE_WAIT) == due);
                ++*(due ? &waits_ended : &waits_held);
            }
            hw.tcnt0 -= rnd() % 400u;
#endif
            if(rnd() % 3u || (hw.ssr & 0x20)) kui_wire_service(&w);
#if KUI_TOY_WIRE_PACE
            /* Overdue is exactly: an overrun not yet answered, a wait whose
             * timer has run out, or a wait without a timer. */
            if(w.state == KUI_WIRE_RUN) {
                const bool was = (hw.ssr & 0x20u) != 0u, overdue = kui_wire_overdue(&w);
                assert((!was || overdue) && (!overdue || (hw.ssr & 0x20u)));
            } else if(w.state == KUI_WIRE_WAIT) {
#if KUI_TOY_WIRE_TITLES
                /* (Test 79: without a timer, a wait whose time has passed.) */
                const bool due = w.mode ? (hw.tcr[w.mode] & 0x100u) != 0u : w.wait_tick - (hw.tcnt0 - 3u) >= w.wait_ticks;
                assert(kui_wire_overdue(&w) == due);
#else
                assert(kui_wire_overdue(&w) == (!w.mode || (hw.tcr[w.mode] & 0x100u)));
#endif
            } else assert(!kui_wire_overdue(&w));
#endif
            if(w.state == KUI_WIRE_WAIT && timer_armed() && !(rnd() % 3u)) {
                /* Some waits end with a caller waiting for a position a few
                 * bytes on: the run is cut to it, also right at the ring's end. */
                if(run % 3u == 2u) w.want = w.head + 1u + rnd() % 60u;
                hw.tcr[w.mode] |= 0x100u;
#if KUI_TOY_WIRE_PACE
                assert(kui_wire_overdue(&w));
#endif
                if(rnd() & 1u) kui_wire_timer(&w); else kui_wire_service(&w);
            }
            if(w.state == KUI_WIRE_FAULT) { fprintf(stderr, "fault %u %x\n", w.error, w.detail); return 1; }
#if KUI_TOY_WIRE_TICK
            /* A caller that ran out of time asks for one more timer call.
             * It gets one exactly while the stream receives or holds for
             * room and a timer is free; a wait keeps its own timing. */
            if(rnd() % 6u == 0u) {
                const bool waiting = w.state == KUI_WIRE_WAIT, was_armed = timer_armed();
                const uint32_t count = waiting && w.mode ? hw.tcnt[w.mode] : 0u;
                const bool armed = kui_wire_tick(&w, 50u + rnd() % 500u);
                assert(armed == (w.mode && (w.state == KUI_WIRE_RUN || w.state == KUI_WIRE_FULL)));
                if(armed) { ++asked; assert(timer_armed() && ((hw.ipra >> (12u - 4u * w.mode)) & 15u)); }
                else if(waiting && w.mode) assert(timer_armed() == was_armed && hw.tcnt[w.mode] == count);
            }
            /* The call comes: nothing but the timer changes unless a wait ends. */
            if(w.state != KUI_WIRE_WAIT && timer_armed() && rnd() % 2u) {
                const uint32_t state = w.state, head = w.head;
                hw.tcr[w.mode] |= 0x100u;
                kui_wire_timer(&w);
                assert(!timer_armed() && w.state == state && w.head == head);
            }
            assert(n.ticks == asked);
#endif
            /* Now and then a caller waits for a position just ahead: the
             * next run then ends there, wherever in the ring that is. */
            if(run % 3u == 2u && rnd() % 5u == 0u) w.want = w.head + 1u + rnd() % 300u;
            else if(rnd() % 4u == 0u) w.want = 0;
            if(rnd() % 4u == 0u) continue; /* the reader is sometimes away */
            for(unsigned k = 0; k < 1u + rnd() % 40u; ++k) {
                struct kui_wire_block b;
                const uint32_t unchecked_before = n.unchecked, rebuilt_before = n.rebuilt;
#if KUI_TOY_WIRE_MSB
                const uint32_t order_before = n.order;
#endif
                const enum kui_wire_parse p = kui_wire_next(&w, &b);
                if(p == KUI_WIRE_NEED) break;
                if(p != KUI_WIRE_BLOCK) {
                    /* the caller's rewind: stop, the low reader seeks to the block still wanted */
#if KUI_TOY_WIRE_MSB
                    /* A lost byte ahead of the very first token leaves the
                     * bit order undecided: that stream is given up. (No
                     * course here loses one: a run's first stall comes a
                     * hundred bytes in, behind its first token. The case
                     * is made by construction below.) */
                    if(p == KUI_WIRE_LOST_FRAME && n.order == KUI_WIRE_ORDER_TRY) ++undecided;
                    else
#endif
                    ++rewinds[-(int)p];
#if KUI_TOY_WIRE_MSB
                    /* An honoured order is given up in one case: before a
                     * whole block has settled it, a reading with no lost
                     * byte fails its CRC16 with no other open. The stream
                     * cannot tell a wrong order from a wrong place there,
                     * and reads the old way from then on, which is right
                     * either way. */
                    if(sdir_answer == 1u && n.order == KUI_WIRE_ORDER_BACK && !backed) {
                        assert(p == KUI_WIRE_BAD_CRC && order_before == KUI_WIRE_ORDER_SEEN);
                        backed = true;
                    }
#endif
                    assert(stream_stop());
                    assert(hw.scr == 0x30 && hw.smr == 0x80 && !hw.scmr && (hw.pdtr & 0x80) && hw.sar == 0x11 && hw.dar == 0x22 && hw.count == 0x33 && !(hw.chcr & 1u));
                    card_block = expect; card_at = 0; ++restarts; dense_left = 0;
                    command_framing(); hw.sar = 0x11; hw.dar = 0x22; hw.count = 0x33;
                    memset(ring, 0xa5, sizeof ring);
                    assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u));
                    /* What the stream given up read of its gaps is not the next one's. */
                    last_gaps = n.gap_idle + n.gap_token;
                    place = gap_of(expect) + 1u;
                    break;
                }
                unsigned li = 0; bool bad = false;
                for(unsigned i = 0; i < 512u; ++i) {
                    if(li < b.lost_count && b.lost[li] == i) { ++li; continue; }
                    if(b.data[i] != data_byte(expect, i)) bad = true;
                }
                assert(li == b.lost_count);
                /* A block is judged by its place before its bytes: where
                 * the stream took it from against where the card has it.
                 * Its bytes alone do not say: the card has blocks of FF
                 * that read the same from three bytes beside. */
                const bool misplaced = w.tail - 514u != place;
#if KUI_TOY_WIRE_APART
                {
                    /* Test 76 (APART): the block lies in one of the two
                     * buffers behind the tables, and no cache line of that
                     * buffer has the place (address bits 5 to 13) of a
                     * line its bytes were read from in the ring through
                     * the cache. A block that runs over the ring's end is
                     * placed by where it begins. */
                    const uint8_t *const first = table_room;
                    assert(b.data == first || b.data == tables + KUI_WIRE_TABLE_BYTES);
                    ++apart[b.data != first];
#if KUI_TOY_WIRE_RING
                    const uint32_t from = (w.tail - 514u) & (KUI_WIRE_RING_BYTES - 1u);
                    if(from + 514u <= KUI_WIRE_RING_BYTES)
                        for(uintptr_t line = (uintptr_t)(seen + from) >> 5; line <= (uintptr_t)(seen + from + 513u) >> 5; ++line)
                            assert(((line - ((uintptr_t)b.data >> 5)) & 511u) >= 16u);
                    /* The second is used for nothing else. */
                    if(b.data != first)
                        assert(((((uintptr_t)(seen + from) >> 5) - ((uintptr_t)first >> 5) + 17u) & 511u) < 33u);
#endif
                }
#endif
#if KUI_TOY_WIRE_CLEAN
                /* What the caller may build on: a block called clean has
                 * every byte, every byte right, and is the block wanted.
                 * One called rebuilt has
                 * every byte; that the bytes are right is for the caller to
                 * confirm (toy_wire_stream.h, and the corner below). The
                 * kinds are exactly what the counters say: rebuilt, or left
                 * with lost bytes or with a CRC16 that lost one. */
                assert(b.kind == KUI_WIRE_CLEAN || b.kind == KUI_WIRE_REBUILT || b.kind == KUI_WIRE_LOOSE);
                if(b.kind != KUI_WIRE_LOOSE) assert(!b.lost_count);
                if(b.kind == KUI_WIRE_CLEAN) assert(!bad && !misplaced);
                if(b.kind == KUI_WIRE_REBUILT) { assert(b.rebuilt_at < 512u); ++kinds[2]; }
                else ++kinds[b.kind == KUI_WIRE_CLEAN];
                assert((b.kind == KUI_WIRE_REBUILT) == (n.rebuilt != rebuilt_before));
                assert((b.kind == KUI_WIRE_LOOSE) == (b.lost_count || n.unchecked != unchecked_before));
#endif
#if KUI_TOY_WIRE_MSB
                /* Nothing but a block with no lost byte settles the order.
                 * Before one has, a block is handed on only for the
                 * sector's check, with lost bytes listed or a CRC16 that
                 * lost one: never as clean or rebuilt. With the token-only
                 * answer such a block, taken from its own place, has every
                 * byte the other way round, and the sector's check is what
                 * refuses it. One taken from beside its place is the corner
                 * below, whatever the answer. */
                if(n.order == KUI_WIRE_ORDER_SEEN) {
                    assert(sdir_answer && (b.lost_count || n.unchecked != unchecked_before));
#if KUI_TOY_WIRE_CLEAN
                    assert(b.kind == KUI_WIRE_LOOSE);
#endif
                    if(sdir_answer == 2u && !misplaced) {
                        for(unsigned i = 0, l = 0; i < 512u; ++i) {
                            if(l < b.lost_count && b.lost[l] == i) { ++l; continue; }
                            assert(b.data[i] == rev8(data_byte(expect, i)));
                        }
                        ++unsettled; ++expect; place += 515u + gap_of(expect);
                        last_gaps = n.gap_idle + n.gap_token;
                        continue;
                    }
                } else if(sdir_answer == 1u && backed) assert(n.order == KUI_WIRE_ORDER_BACK);
                else assert((n.order == KUI_WIRE_ORDER_MSB) == (sdir_answer == 1u) &&
                    (n.order == KUI_WIRE_ORDER_LSB) == (sdir_answer == 0u));
#endif
                /* From its own place every byte not listed as lost is the card's. */
                if(!misplaced) assert(!bad);
                else {
                    /* Only the corner the caller's sector check covers: a
                     * byte lost in the gap before the block (since the
                     * block before it, or since this stream began), so that
                     * its beginning was read wrong, and a block whose CRC16
                     * was not taken whole: lost bytes listed, a lost byte
                     * in the CRC16 itself, or one lost byte that the
                     * remainder of the wrong bytes seemed to explain. Never
                     * a block that passed its CRC16 whole. */
                    assert(n.gap_idle + n.gap_token != last_gaps);
                    const unsigned how = b.lost_count ? 0u : n.unchecked != unchecked_before ? 1u : 2u;
                    if(how == 2u) assert(n.rebuilt != rebuilt_before);
                    ++wrong[how];
                    /* Its bytes may be the card's all the same. */
                    if(!bad) ++wrong_same;
                    assert(stream_stop());
                    card_block = expect; card_at = 0; ++restarts; dense_left = 0;
                    command_framing(); hw.sar = 0x11; hw.dar = 0x22; hw.count = 0x33;
                    assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u));
                    last_gaps = n.gap_idle + n.gap_token;
                    place = gap_of(expect) + 1u;
                    break;
                }
                ++expect; ++total; idle = 0; last_gaps = n.gap_idle + n.gap_token;
                place += 515u + gap_of(expect);
            }
            if(++idle > 5000u) { fprintf(stderr, "stuck: state %u head %u tail %u floor %u phase %u holes %u run %u\n", w.state, w.head, w.tail, w.floor, w.phase, w.hole_put - w.hole_get, run); return 1; }
        }
        assert(stream_stop());
#if KUI_TOY_WIRE_LEAN && !KUI_TOY_WIRE_STEADY
        /* Runs cut again soon after they began: each was a cut short of a
         * good run, which is what a wait answers; the rest of the waits
         * answer a first run's cut, or one behind a full run or a stop for
         * room. */
        {
            uint32_t again = 0;
            for(unsigned i = 0; i < 2u; ++i) for(unsigned j = 0; j < 3u; ++j) again += n.again[i][j];
            assert(again <= n.waits && n.waits - again <= n.segments + n.starts + n.fulls);
            if(stall_every && stall_percent_dense) assert(n.again[0][0] + n.again[0][1] + n.again[0][2] && n.again[1][0] + n.again[1][1] + n.again[1][2]);
            if(!stall_every) assert(!again);
        }
#endif
#if KUI_TOY_WIRE_MSB
        /* The console's answer was read right: ignored, honoured, or the
         * token alone, which the first block's CRC16 exposed once. */
        assert(n.order == (sdir_answer == 0u ? KUI_WIRE_ORDER_LSB : sdir_answer == 1u && !backed ? KUI_WIRE_ORDER_MSB : KUI_WIRE_ORDER_BACK));
        backs += backed;
        assert(!hw.scmr && n.lost_frame == undecided && n.undecided == undecided && undecided < 4u);
        ++orders[sdir_answer];
#endif
        /* Both spare timers are as the game left them. */
        assert(hw.tstr == timers_before && !(hw.tcr[1] & 0x20u) && !(hw.tcr[2] & 0x20u));
#if KUI_TOY_WIRE_TIMER
        /* And so is the title's table: every entry its own default again,
         * whichever title it is. */
        for(unsigned i = 0; i < 64; ++i) assert(hw.slots[i] == title_default);
        for(unsigned k = 1; k < 3u; ++k) assert(hw.tcor[k] == 0x33330000u + k && hw.tcnt[k] == 0x00004444u + k && hw.tcr[k] == 0x0001u + k);
        if(run % 5u != 4u) ++timed[run % 3u == 1u];
#endif
        /* Every overrun the model produced was accounted as a cut or a run's end
         * (the last run of each stream is stopped without being counted). */
        assert(n.cuts + n.segments <= overruns - overruns_before && overruns - overruns_before <= n.cuts + n.segments + n.starts);
#if KUI_TOY_WIRE_MSB
        /* Set aside what settling the order cost: the streams given up
         * undecided, and for the token-only answer the one block that
         * exposed it. The counts below are then as without the question. */
        if(sdir_answer == 2u || backed) { assert(n.bad_crc >= 1u && n.starts >= 2u); --n.bad_crc; --n.starts; }
        n.lost_frame = 0; n.starts -= undecided;
#endif
        assert(n.blocks >= 15000u - 1u && n.lost_frame == 0u);
        /* Without stalls the only lost bytes are the one behind each run. */
        if(!stall_every) assert(!n.cuts && !n.waits && !n.unsolved && !n.bad_crc && !n.ambiguous && n.starts == 1u &&
            n.rebuilt + n.holed <= n.segments);
        assert(w.mode == 0u && n.unsolved * 50u <= n.blocks);
#if KUI_TOY_WIRE_TIMER
        if(write_log) {
            /* The course's counters, word for word. */
            const uint32_t *words = (const uint32_t *)(const void *)&n;
            fprintf(write_log, "course %u timer %u:", run, run % 5u == 4u ? 0u : run % 2u ? 1u : 2u);
            for(unsigned i = 0; i < sizeof n / 4u; ++i) fprintf(write_log, " %x", words[i]);
            fprintf(write_log, "\n");
        }
#endif
        printf("  run %2u (timer %u, stall every ~%u, %u%% busy): blocks %u, rebuilt %u, unsolved %u, holed %u, cuts %u, runs %u, waits %u, fulls %u, gap idle/token %u/%u, stops crc/ambiguous %u/%u\n",
            run, run % 5u == 4u ? 0u : run % 2u ? 1u : 2u, stall_every, stall_percent_dense, n.blocks, n.rebuilt, n.unsolved, n.holed, n.cuts, n.segments, n.waits, n.fulls, n.gap_idle, n.gap_token, n.bad_crc, n.ambiguous);
    }
    assert(!rewinds[1]);
#if KUI_TOY_WIRE_TIMER
    if(write_log) { fclose(write_log); write_log = NULL; }
    /* The courses had a timer in both titles (the shorter run of the
     * mutation list has two of another title's). */
    assert(timed[0] && timed[1]);
    printf("  courses with the stream's timer: %lu in Toy Commander, %lu in another title at its own table\n",
        timed[0], timed[1]);
    timer_titles();
    for(unsigned how = 0; how < 3u; ++how) timer_claimed(how);
    printf("  a title that takes the stream's timer while the stream runs, by its entry, by starting it, or under "
           "a wait that stands armed: never armed, stopped or answered by the stream again, the entry left to "
           "the title or given back to it, the waits ended as without a timer\n");
    timer_underflow();
    printf("  an underflow of a timer the title started under the stream's entry: not answered and not stopped "
           "by the stream, the entry given back\n");
    for(unsigned how = 0; how < 3u; ++how) timer_fault(how);
    printf("  a stream ended by a fault: its timer back as it was found, and a timer the title has taken or "
           "started meanwhile not written\n");
#if KUI_TOY_CDDA_WAIT
    fixed_wait(false);
    fixed_wait(true);
    printf("  Test 101's fixed wait: a stream set to it waits 2,048 ticks by its timer behind every byte lost inside "
           "a run, long or short, and not past a call; a run that reached its count is received on at once; the "
           "ladder's stream beside it as before\n");
#endif
#if KUI_TOY_WIRE_WHOSE
    whose_rule();
#endif
#if KUI_TOY_ROUTE_REBIND
    route_rule();
    /* Today's scenarios left the waiting route's words as they found them. */
    for(unsigned i = 0; i < 32u; ++i) assert(!route_region[i]);
#if KUI_NATIVE_LATE_ROUTE
    late_rule();
#endif
#endif
#endif
#if KUI_TOY_WIRE_MEASURE && !KUI_TOY_WIRE_PACE
    /* A byte between blocks that is neither idle nor the token: the stream
     * cannot be followed, and the report keeps what lay around the byte. */
    for(unsigned trial = 0; trial < 3u; ++trial) {
        seed = 5u + trial;
        hw_new(); hw.dmaor = 0x8201u;
        for(unsigned i = 0; i < 64; ++i) hw.slots[i] = 0x8c0be408u;
        stall_every = 0; until_stall = 100u; dense_left = 0;
        stray_block = 40u + trial * 23u;
        while(gap_of(stray_block) < 5u) ++stray_block;
        stray_value = trial == 0u ? 0xfd : trial == 1u ? 0x7e : 0x00; /* card order */
        card_block = 1; card_at = 0;
        memset(&w, 0, sizeof w); memset(&n, 0, sizeof n);
        command_framing();
        memset(ring, 0xa5, sizeof ring);
        assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u));
        uint32_t handed = 0;
        enum kui_wire_parse p = KUI_WIRE_NEED;
        for(unsigned turn = 0; turn < 100000u && p >= KUI_WIRE_NEED; ++turn) {
            pump(1u + rnd() % 3000u);
            kui_wire_service(&w);
            struct kui_wire_block b;
            while((p = kui_wire_next(&w, &b)) == KUI_WIRE_BLOCK) ++handed;
        }
        assert(p == KUI_WIRE_LOST_FRAME && n.lost_frame == 1u && handed == stray_block - 1u);
        const struct kui_wire_frame_note *note = &n.frame_note[0];
        const uint8_t wire = rev8(stray_value);
        unsigned bit = 0;
        while(wire >> bit & 1u) ++bit;
        /* Four idle bytes ahead of it, itself, and behind it the token and
         * the block's first bytes as far as they had arrived. */
        assert(note->before == 0xffffffffu && note->after >> 24 == wire);
        const unsigned arrived = note->gap >> 24 & 15u;
        assert(arrived >= 1u && arrived <= 4u);
        if(arrived >= 2u) assert((note->after >> 16 & 0xffu) == 0x7fu);
        if(arrived >= 3u) assert((note->after >> 8 & 0xffu) == rev8(data_byte(stray_block, 0)));
        assert((note->gap & 0xffffu) == gap_of(stray_block) - 1u);
        assert((note->blocks & 0x0fffffffu) == handed && note->blocks >> 28 >= 1u && note->blocks >> 28 <= 3u);
        /* Without stalls the only lost bytes are those behind each run. */
        assert(note->since_lost == 0xffffffffu || note->since_lost <= KUI_WIRE_SEGMENT_MAX + 2u);
        assert(!(note->gap >> 16 & 0xffu) || note->since_lost <= 4u);
        assert((n.frame_bit[bit >> 2] >> 8u * (bit & 3u) & 0xffu) == 1u &&
            n.frame_bit[0] + n.frame_bit[1] == 1u << 8u * (bit & 3u));
        assert(n.frame_kind == 1u << 8u * (note->blocks >> 28));
        assert(stream_stop());
    }
    stray_block = 0;
    printf("  a byte between blocks that is neither idle nor the token: stream stopped, bytes around it kept\n");
#endif
#if KUI_TOY_WIRE_WORDS && !KUI_TOY_WIRE_PACE
    /* A held byte stored twice: the block it lies in has one position too
     * many, the reader finds that block's own last CRC byte where the space
     * behind it should begin, and the report says what it found there. */
    for(unsigned trial = 0; trial < 4u; ++trial) {
        seed = 900u + trial;
        hw_new(); hw.dmaor = 0x8201u;
        for(unsigned i = 0; i < 64; ++i) hw.slots[i] = 0x8c0be408u;
        stall_every = 0; until_stall = 100u; dense_left = 0;
        card_block = 1; card_at = 0;
        memset(&w, 0, sizeof w); memset(&n, 0, sizeof n);
        command_framing();
        memset(ring, 0xa5, sizeof ring);
        assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u));
        /* Well inside a block some thousand bytes on, away from a run's end. */
        twice_in = 20000u + 3000u * trial;
        uint32_t handed = 0;
        enum kui_wire_parse p = KUI_WIRE_NEED;
        for(unsigned turn = 0; turn < 100000u && p >= KUI_WIRE_NEED; ++turn) {
            pump(1u + rnd() % 3000u);
            kui_wire_service(&w);
            struct kui_wire_block b;
            while((p = kui_wire_next(&w, &b)) == KUI_WIRE_BLOCK) ++handed;
        }
        if(twice_in || twice_now || p != KUI_WIRE_LOST_FRAME || n.lost_frame != 1u)
            fprintf(stderr, "twice trial %u: in %u now %d parse %d lost_frame %u handed %u bad_crc %u unsolved %u\n",
                trial, (unsigned)twice_in, twice_now, (int)p, (unsigned)n.lost_frame, (unsigned)handed,
                (unsigned)n.bad_crc, (unsigned)n.unsolved);
        assert(!twice_in && !twice_now && p == KUI_WIRE_LOST_FRAME && n.lost_frame == 1u);
        assert(n.frame_end == 1u && n.frame_held == 1u && n.frame_twice == 1u);
        const struct kui_wire_frame_note *note = &n.frame_note[0];
        /* Directly behind the block's end, after a block handed on with a
         * lost byte the CRC16 could not explain. */
        assert(!(note->gap & 0xffffu) && note->blocks >> 28 == 3u && n.unsolved == 1u);
        assert(note->since_lost && note->since_lost < 514u);
        assert(stream_stop());
    }
    printf("  a held byte stored twice: found as an unexpected byte directly behind its block, and counted as such\n");
#endif
    /* The corner by construction. A block whose data begins like two idle
     * bytes and a token, and whose own token is lost: the reader first
     * takes the token-looking byte for the token and reads three bytes
     * late. With nothing else lost that reading fails its CRC16 and the
     * other is taken. What the CRC16 cannot refuse:
     * (0) the second of the two bytes the late reading takes for its CRC16
     *     is lost as well, and the byte behind it looks like the space
     *     between blocks: handed on, wrong, unchecked;
     * (1) the same with a data byte behind it: the look behind refuses the
     *     late reading, and the block is handed on right and clean;
     * (2) one data byte is lost, and the late reading's remainder is one a
     *     single byte at that place can leave: handed on rebuilt, wrong. A
     *     block with its CRC16 has remainder zero, so the late reading's
     *     remainder comes from the three bytes it drops and the three it
     *     takes in alone, and with it the places where a lost byte fits:
     *     the same few for every such block, whatever its data. (The
     *     design reckons with one reading in 256 fitting for wrong data at
     *     large; this shape has its own share.) Every place from 8 to 499
     *     is tried on two blocks.
     * In each try the bytes the stream logs as lost are exactly the two
     * listed. The streams given up here, their overruns and the lines
     * they read are not the courses': the counts of those are put back
     * behind this. */
    {
        const unsigned long stops_before = stops_receiving, bytes_before = stop_bytes, most_before = stop_most;
        const unsigned long overruns_kept = overruns;
#if KUI_TOY_WIRE_RING
        const unsigned long drops_before = drops;
#endif
        unsigned long tries = 0, right = 0;
        unsigned made[3] = {0, 0, 0}, fits[2] = {0, 0}, place[2][8];
        for(uint32_t block = 10u; block < 2000u && (!made[0] || !made[1] || made[2] < 2u); block += 7u) {
            /* Every block here is 3 of 7: its data begins FF FF FE. */
            if(!gap_of(block)) continue;
            /* The late reading ends on the next gap's third byte. (0) and
             * (2) want idle bytes there and behind; (1) wants the next
             * block's token there and a byte of its data behind, neither
             * idle nor token. */
            const unsigned which = gap_of(block + 1u) >= 5u ? (made[0] ? 2u : 0u) :
                gap_of(block + 1u) == 2u && data_byte(block + 1u, 0) < 0xfeu ? 1u : 3u;
            if(which == 3u || made[which] >= (which == 2u ? 2u : 1u)) continue;
            /* Where the block's token lies in a stream begun two blocks ahead of it. */
            const uint32_t token = gap_of(block - 2u) + 515u + gap_of(block - 1u) + 515u + gap_of(block);
            for(unsigned k = 8u; k < (which == 2u ? 500u : 9u); ++k) {
                seed = 31u + k;
                hw_new(); hw.dmaor = 0x8201u; hw.tstr = 7u; /* no timer: a wait ends at the next call after its time */
                for(unsigned i = 0; i < 64; ++i) hw.slots[i] = 0x8c0be408u;
                stall_every = 0; until_stall = 100u; dense_left = 0;
#if KUI_TOY_WIRE_MSB
                sdir_answer = 0;
#endif
                lose[0].block = block; lose[0].at = gap_of(block);
                if(which == 2u) { lose[1].block = block; lose[1].at = gap_of(block) + 1u + k; }
                else { lose[1].block = block + 1u; lose[1].at = 2u; }
                lose_count = 2u;
                card_block = block - 2u; card_at = 0;
                memset(&w, 0, sizeof w); memset(&n, 0, sizeof n);
                command_framing();
                memset(ring, 0xa5, sizeof ring);
                assert(wire_begin(&w, &n, ring, tables, 0x05, 0x8c421234u));
                uint32_t next = block - 2u;
                struct kui_wire_block b;
                enum kui_wire_parse p = KUI_WIRE_NEED;
                bool bad = false;
                for(unsigned turn = 0; turn < 100000u && p >= KUI_WIRE_NEED && next <= block; ++turn) {
                    pump(1u + rnd() % 3000u);
                    kui_wire_service(&w);
                    while(next <= block && (p = kui_wire_next(&w, &b)) == KUI_WIRE_BLOCK) {
                        bad = false;
                        for(unsigned i = 0, li = 0; i < 512u; ++i) {
                            if(li < b.lost_count && b.lost[li] == i) { ++li; continue; }
                            if(b.data[i] != data_byte(next, i)) bad = true;
                        }
                        /* The two blocks before it are whole and right. */
                        if(next < block) assert(!bad && !b.lost_count);
                        ++next;
                    }
                }
                /* Handed on either way, never refused: a stream is not given up for it. */
                assert(p == KUI_WIRE_BLOCK && next == block + 1u && !b.lost_count && n.blocks == 3u);
                /* The stream lost what the list says, and nothing else. */
                assert(w.hole_put == 2u && w.hole[0] == token && w.hole[1] == token + (which == 2u ? 1u + k : 517u));
                ++tries;
                if(which == 0u) {
                    /* The late reading, with nothing to check it by. */
                    assert(bad && n.unchecked == 1u && !n.rebuilt && n.gap_idle == 1u && !n.gap_token);
#if KUI_TOY_WIRE_CLEAN
                    assert(b.kind == KUI_WIRE_LOOSE);
#endif
                } else if(which == 1u) {
                    /* The late reading refused for what lies behind it; the other is whole. */
                    assert(!bad && !n.unchecked && !n.rebuilt && n.gap_token == 1u && !n.gap_idle);
#if KUI_TOY_WIRE_CLEAN
                    assert(b.kind == KUI_WIRE_CLEAN);
#endif
                } else if(bad) {
                    /* The late reading, its lost byte three places earlier in it. */
                    assert(n.rebuilt == 1u && !n.unchecked && n.gap_idle == 1u && !n.gap_token);
#if KUI_TOY_WIRE_CLEAN
                    assert(b.kind == KUI_WIRE_REBUILT && b.rebuilt_at == k - 3u);
#endif
                    assert(fits[made[2]] < 8u);
                    place[made[2]][fits[made[2]]++] = k;
                } else {
                    /* The late reading refused and the other taken: the byte rebuilt right. */
                    assert(n.rebuilt == 1u && !n.unchecked && n.gap_token == 1u && !n.gap_idle);
#if KUI_TOY_WIRE_CLEAN
                    assert(b.kind == KUI_WIRE_REBUILT && b.rebuilt_at == k);
#endif
                    ++right;
                }
                assert(stream_stop());
            }
            ++made[which];
        }
        lose_count = 0;
        assert(made[0] == 1u && made[1] == 1u && made[2] == 2u);
        /* Some places fit and most do not, and they are the same for both blocks. */
        assert(fits[0] && fits[0] == fits[1] && right == 2u * (492u - fits[0]));
        for(unsigned i = 0; i < fits[0]; ++i) assert(place[0][i] == place[1][i]);
        printf("  the corner by construction, a block read three bytes late behind its lost token: with a byte of that "
               "reading's CRC16 lost it is handed on unchecked where the byte behind looks like a gap, and refused for the "
               "right reading where it does not; with one data byte lost it is handed on rebuilt, and wrong, for %u of 492 "
               "places of that byte (", fits[0]);
        for(unsigned i = 0; i < fits[0]; ++i) printf("%s%u", i ? ", " : "", place[0][i]);
        printf("; the same on a second block) and rebuilt right for the others; %lu streams, the bytes lost in each "
               "exactly the two listed\n", tries);
        stops_receiving = stops_before; stop_bytes = bytes_before; stop_most = most_before;
        overruns = overruns_kept;
#if KUI_TOY_WIRE_RING
        drops = drops_before;
#endif
    }
    /* A block from beside its place that equals the card all the same. The
     * card has blocks of FF behind FF FF FE. With a gap byte lost three
     * ahead of the token, the reading from the token on is the right one;
     * with more lost bytes in it than a block is handed on with, the stream
     * takes the other reading, three bytes early, without a check: two gap
     * bytes and the token stand where FF FF FE belong, and the block's own
     * third byte, the FE, is among the lost. Every byte not listed is the
     * card's. The stream is three bytes out behind it, meets the block's
     * last byte and its CRC16 where a gap should be, and says so. */
    {
        const unsigned long stops_before = stops_receiving, bytes_before = stop_bytes, most_before = stop_most;
        const unsigned long overruns_kept = overruns;
#if KUI_TOY_WIRE_RING
        const unsigned long drops_before = drops;
#endif
        uint32_t block = 45u;
        while(gap_of(block) < 4u) block += 91u;
        assert(block % 7u == 3u && block % 13u == 6u);
        const uint32_t token = gap_of(block);
        lose_count = 0;
        lose_byte(block, token - 3u);
        lose_byte(block, token + 1u + 2u);
        for(unsigned k = 10u; k <= 230u; k += 10u) lose_byte(block, token + 1u + k);
        lose_byte(block, token + 1u + 510u);
        assert(lose_count == KUI_WIRE_BLOCK_LOST + 2u);
        construct_start(block - 2u, 0u, true);
        struct kui_wire_block b;
        unsigned came = 0;
        enum kui_wire_parse p = construct_take(3u, &b, &came);
        const uint32_t place = gap_of(block - 2u) + 515u + gap_of(block - 1u) + 515u + token + 1u;
        assert(p == KUI_WIRE_BLOCK && came == 3u && n.blocks == 3u && w.tail - 514u == place - 3u);
        assert(b.lost_count == KUI_WIRE_BLOCK_LOST && n.gap_token == 1u && !n.gap_idle && !n.rebuilt && !n.unchecked);
#if KUI_TOY_WIRE_CLEAN
        assert(b.kind == KUI_WIRE_LOOSE);
#endif
        for(unsigned i = 0, l = 0; i < 512u; ++i) {
            if(l < b.lost_count && b.lost[l] == i) { ++l; continue; }
            assert(b.data[i] == data_byte(block, i));
        }
        came = 0;
        p = construct_take(1u, &b, &came);
        assert(p == KUI_WIRE_LOST_FRAME && !came && n.lost_frame == 1u);
        assert(stream_stop());
        lose_count = 0;
        printf("  a block of FF read three bytes early, behind a lost gap byte and with more lost bytes than the right "
               "reading may have: handed on unchecked with %u lost bytes listed, every other byte the card's; the stream "
               "then finds itself beside the blocks and stops\n", (unsigned)KUI_WIRE_BLOCK_LOST);
#if KUI_TOY_WIRE_MSB
        /* The bit order left undecided. A stream that asks and loses a
         * byte ahead of its first token is given up; after four of them
         * the asking ends, and the next stream reads the old way without
         * asking, whatever the receiver would have answered. */
        for(unsigned ask = 1u; ask <= 4u; ++ask) {
            lose_count = 0;
            lose_byte(1u, gap_of(1u));
            construct_start(1u, 1u, ask == 1u);
            assert(hw.scmr == 8u);
            came = 0;
            p = construct_take(1u, &b, &came);
            assert(p == KUI_WIRE_LOST_FRAME && !came && n.undecided == ask && n.lost_frame == ask);
            assert(n.order == (ask < 4u ? KUI_WIRE_ORDER_TRY : KUI_WIRE_ORDER_LSB));
            assert(stream_stop());
        }
        lose_count = 0;
        construct_start(1u, 1u, false);
        assert(!hw.scmr);
        came = 0;
        p = construct_take(2u, &b, &came);
        assert(p == KUI_WIRE_BLOCK && came == 2u && n.order == KUI_WIRE_ORDER_LSB && !b.lost_count);
        for(unsigned i = 0; i < 512u; ++i) assert(b.data[i] == data_byte(2u, i));
        assert(stream_stop());
        /* An honoured order given up. Before a whole block has settled
         * the order, a block that begins FF FF FE loses its token and its
         * second byte: both readings left are from beside its place and
         * whole, both fail their CRC16, and the stream, which cannot tell
         * a wrong order from a wrong place, stops asking. The next stream
         * reads the old way, and right. */
        assert(3u % 7u == 3u && gap_of(3u));
        lose_count = 0;
        lose_byte(1u, gap_of(1u) + 1u + 89u);
        lose_byte(2u, gap_of(2u) + 1u + 411u);
        lose_byte(2u, gap_of(2u) + 1u + 441u);
        lose_byte(2u, gap_of(2u) + 1u + 491u);
        lose_byte(3u, gap_of(3u));
        lose_byte(3u, gap_of(3u) + 1u + 1u);
        construct_start(1u, 1u, true);
        came = 0;
        p = construct_take(3u, &b, &came);
        assert(p == KUI_WIRE_BAD_CRC && came == 2u && n.order == KUI_WIRE_ORDER_BACK && n.bad_crc == 1u && n.holed == 2u);
        assert(stream_stop());
        lose_count = 0;
        construct_start(3u, 1u, false);
        assert(!hw.scmr);
        came = 0;
        p = construct_take(1u, &b, &came);
        assert(p == KUI_WIRE_BLOCK && came == 1u && n.order == KUI_WIRE_ORDER_BACK && !b.lost_count);
        for(unsigned i = 0; i < 512u; ++i) assert(b.data[i] == data_byte(3u, i));
#if KUI_TOY_WIRE_CLEAN
        assert(b.kind == KUI_WIRE_CLEAN);
#endif
        assert(stream_stop());
        printf("  the bit order by construction: four streams that lose a byte ahead of their first token end the asking; "
               "an honoured order is given up when a whole reading from beside its place fails its CRC16 before a block "
               "has settled it; either way the next stream reads the old way, and right\n");
#endif
        stops_receiving = stops_before; stop_bytes = bytes_before; stop_most = most_before;
        overruns = overruns_kept;
#if KUI_TOY_WIRE_RING
        drops = drops_before;
#endif
    }
#if KUI_TOY_WIRE_CLEAN
    printf("  blocks handed on as clean %lu, rebuilt %lu, left to the sector check %lu: none of the first two kinds had a "
           "missing byte, none called clean a wrong one\n", kinds[1], kinds[2], kinds[0]);
    assert(kinds[1] && kinds[2] && kinds[0]);
#endif
#if KUI_TOY_WIRE_MSB
    printf("  bit order asked of the receiver: ignored in %lu runs, honoured in %lu, token only in %lu; each read right, "
           "but for %lu honoured ones given up before a whole block had settled the order "
           "(%lu blocks with lost bytes went to the sector check before a whole block had exposed the token-only answer)\n",
        orders[0], orders[1], orders[2], backs, unsettled);
    assert(orders[0] && orders[1] && orders[2]);
#endif
#if KUI_TOY_WIRE_RING
    /* A whole block's data is sixteen lines and a part of one or two more. */
    printf("  the ring read through the cache: %lu lines dropped and fetched afresh for %lu blocks\n", drops, total);
    assert(drops >= 16u * (total / 2u) && drops <= 18u * total + 18u * overruns);
#endif
    printf("  streams given up while they received: %lu, the card clocked on for %lu bytes in all, %lu at most\n",
        stops_receiving, stop_bytes, stop_most);
#if KUI_TOY_WIRE_APART
    printf("  block buffers: %lu blocks taken into the first, %lu into the second; none shared a place in the cache "
           "with its bytes in the ring\n", apart[0], apart[1]);
    /* The ring's 32 KiB pass the first buffer's places twice a lap: about one block in sixteen. */
    assert(KUI_TOY_WIRE_RING ? apart[1] > total / 32u && apart[1] < total / 8u : !apart[1]);
#endif
    /* Without QUIT the model shows the wait Test 76 removes. */
    assert(stops_receiving > 100u && (KUI_TOY_WIRE_QUIT ? stop_most <= 2u : stop_most > 1000u));
#if KUI_TOY_WIRE_TITLES
    /* Both were met often, in the courses that have no timer free. The
     * first of those with a bus that cuts runs is the tenth course: a
     * shorter run of this test has no wait without a timer at all. */
    assert(runs < 10u ? !waits_held && !waits_ended : waits_held > 100u && waits_ended > 100u);
    printf("  waits without a timer: %lu looks before a wait's time left it standing, %lu after it ended it\n",
        waits_held, waits_ended);
#endif
    printf("PASS Test %u card stream: %lu blocks checked against the card over %lu overruns; %lu streams restarted "
           "(clean block failing CRC16 %lu, too many lost bytes %lu); %lu blocks handed on from beside their place, "
           "each behind a byte lost between blocks and none after a whole CRC16: %lu with lost bytes listed, %lu with "
           "a byte of the CRC16 lost, %lu rebuilt from a CRC16 that fitted (%lu of them equal to the card in every byte "
           "not listed all the same); all left to the sector check\n",
        KUI_TOY_WIRE_TICK ? 69u : KUI_TOY_WIRE_TIMER ? 81u : KUI_TOY_WIRE_QUERY ? 80u : KUI_TOY_WIRE_TITLES ? 79u : KUI_TOY_WIRE_ANY ? 78u : KUI_TOY_WIRE_SEQ ? 77u : KUI_TOY_WIRE_FLUID ? 76u : KUI_TOY_WIRE_STEADY ? 75u : KUI_TOY_WIRE_LEAN ? 74u : KUI_TOY_WIRE_IDLE ? 73u : KUI_TOY_WIRE_PACE ? 72u : KUI_TOY_WIRE_WORDS ? 71u : KUI_TOY_WIRE_CACHED ? 70u : 68u, total, overruns, restarts, rewinds[2], rewinds[3],
        wrong[0] + wrong[1] + wrong[2], wrong[0], wrong[1], wrong[2], wrong_same);
    return 0;
}
