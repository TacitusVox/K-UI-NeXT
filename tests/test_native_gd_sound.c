/* SPDX-License-Identifier: GPL-3.0-only */
/* docs/cdda-sound-memory-read-spec.md section 6: the CD music reader's sound
 * map (src/loader/native_gd_sound.c) on a model of the bus and SR, and the
 * GD service (src/core/retail_gd.c) built with KUI_NATIVE_GD_SOUND_READ in
 * front of it. Host models only; none of this is a console result.
 *
 * The bus answers only what the map may read: the G2 FIFO status (A05F688C)
 * and the four G2 DMA channels' enable (+0x14) and run (+0x18) registers.
 * It takes only 32-bit stores into sound memory through P2. Every store is
 * checked as it happens: IMASK 15 with BL as found, no G2 DMA channel
 * enabled or running, at most eight stores since the FIFO was last read
 * empty. tests/test_native_gd_sound_mutations.py checks that each of the
 * spec's sixteen defects makes this test fail. */
#include "kui/native_gd_sound.h"
#include "kui/retail_gd.h"
#include <assert.h>
#include <setjmp.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static unsigned assertions;
#define CHECK(x) do { ++assertions; if(!(x)) { \
    fprintf(stderr, "%s:%d: CHECK(%s) failed\n", __FILE__, __LINE__, #x); assert(0); } } while(0)

#define FOREVER UINT32_MAX
#define SOUND_BYTES (KUI_NATIVE_GD_SOUND_END - KUI_NATIVE_GD_SOUND_BEGIN)
#define SR_BL UINT32_C(0x10000000)

/* ---- The bus ---------------------------------------------------------- */
static uint8_t sound[SOUND_BYTES];
static struct {
    uint32_t sr;
    /* The FIFO reads busy this many times after each store and at the start. */
    uint32_t fifo_busy, fifo_left, fifo_reads;
    /* One G2 DMA channel's register(s) read busy this many times. */
    uint32_t dma_channel, dma_bits, dma_left, dma_reads;
    /* Stores since the FIFO was last read empty; -1 before any such read. */
    int since_empty;
    bool last_was_empty_read;
    uint32_t stores, first_store, last_store;
    uint32_t sr_before;
} bus;
static jmp_buf stopped;
static uint32_t stop_marker, stop_address;
static struct {
    uint32_t calls, address, bytes; void *context; int access; uint8_t *answer;
} chain;
static uint8_t ram_page[4096];

uint32_t kui_native_gd_sound_test_read(uint32_t address) {
    if(address == KUI_NATIVE_GD_SOUND_FIFO) {
        ++bus.fifo_reads;
        if(bus.fifo_left) {
            if(bus.fifo_left != FOREVER) --bus.fifo_left;
            bus.last_was_empty_read = false;
            return 0x31u; /* busy */
        }
        bus.since_empty = 0;
        bus.last_was_empty_read = true;
        return 0xffffffceu; /* every bit but the mask's */
    }
    CHECK(address >= KUI_NATIVE_GD_SOUND_G2_DMA && address < KUI_NATIVE_GD_SOUND_G2_DMA + 0x80u);
    const uint32_t channel = (address - KUI_NATIVE_GD_SOUND_G2_DMA) / 0x20u;
    const uint32_t reg = (address - KUI_NATIVE_GD_SOUND_G2_DMA) % 0x20u;
    CHECK(reg == 0x14u || reg == 0x18u);
    ++bus.dma_reads;
    bus.last_was_empty_read = false;
    const uint32_t bit = reg == 0x14u ? 1u : 2u;
    if(bus.dma_left && channel == bus.dma_channel && (bus.dma_bits & bit)) {
        if(bus.dma_left != FOREVER) --bus.dma_left;
        return 0x00000001u;
    }
    return 0xfffffffeu; /* every bit but bit 0 */
}
void kui_native_gd_sound_test_write(uint32_t address, uint32_t value) {
    CHECK((address >> 29) == 5u); /* P2 */
    const uint32_t physical = address & UINT32_C(0x1fffffff);
    CHECK(physical >= KUI_NATIVE_GD_SOUND_BEGIN && physical < KUI_NATIVE_GD_SOUND_END && !(physical & 3u));
    CHECK((bus.sr & 0xf0u) == 0xf0u);
    CHECK((bus.sr & SR_BL) == (bus.sr_before & SR_BL));
    CHECK(!bus.dma_left);                     /* no channel busy */
    CHECK(bus.since_empty >= 0 && bus.since_empty < 8); /* FIFO tested empty before each 8 */
    ++bus.since_empty;
    bus.last_was_empty_read = false;
    if(!bus.stores) bus.first_store = address;
    else CHECK(address == bus.last_store + 4u); /* in order */
    bus.last_store = address;
    ++bus.stores;
    memcpy(sound + physical - KUI_NATIVE_GD_SOUND_BEGIN, &value, 4);
    bus.fifo_left = bus.fifo_busy;
}
uint32_t kui_native_gd_sound_test_sr(void) { return bus.sr; }
void kui_native_gd_sound_test_set_sr(uint32_t value) { bus.sr = value; }
uint8_t *kui_native_gd_sound_test_resident(void *context, uint32_t address, uint32_t bytes, int access);
void kui_native_gd_sound_test_stop(uint32_t marker, uint32_t address) {
    stop_marker = marker; stop_address = address;
    longjmp(stopped, 1);
}

/* The GD service's adapter: a RAM window for the end-to-end requests. */
#define BEGIN 0x8c010000u
#define END 0x8d000000u
static uint8_t ram[END - BEGIN];
static bool service_mode;
uint8_t *kui_native_gd_sound_test_resident(void *context, uint32_t address, uint32_t bytes, int access) {
    ++chain.calls;
    chain.context = context; chain.address = address; chain.bytes = bytes; chain.access = access;
    if(!service_mode) return chain.answer;
    /* The resident's map: main RAM only (P1, as guest() hands it). */
    if(access == KUI_RETAIL_MAP_VALIDATE) return address >= BEGIN && address < END && bytes <= END - address ? ram + sizeof(ram) : NULL;
    CHECK(access >= 0 && access <= 1);
    CHECK(address >= BEGIN && address < END && bytes <= END - address);
    return ram + address - BEGIN;
}

static void bus_reset(uint32_t fifo_busy, uint32_t dma_channel, uint32_t dma_bits, uint32_t dma_left, uint32_t sr) {
    memset(&bus, 0, sizeof(bus));
    bus.fifo_busy = bus.fifo_left = fifo_busy;
    bus.dma_channel = dma_channel; bus.dma_bits = dma_bits; bus.dma_left = dma_bits ? dma_left : 0;
    bus.sr = bus.sr_before = sr;
    bus.since_empty = -1;
    memset(&chain, 0, sizeof(chain));
}

/* ---- Validation -------------------------------------------------------- */
static uint8_t *validate(uint32_t address, uint32_t bytes, int access) {
    memset(&chain, 0, sizeof(chain));
    uint8_t *got = kui_native_gd_sound_map((void *)0x1234, address, bytes, access);
    CHECK(!chain.calls); /* a VALIDATE code never reaches the resident */
    return got;
}
static void forms_and_spans(void) {
    static const struct { uint32_t physical, bytes; bool dma, pio; } cases[] = {
        {0x007fffe0u, 32, false, false},
        {0x007ffffcu, 8, false, false},
        {0x00800000u, 32, true, true},
        {0x00800000u, 4, true, true},
        {0x00800000u, 0, false, false},
        {0x00800000u, 2u << 20, false, false},
        {0x00800000u, (2u << 20) + 4u, false, false},
        {0x0080d000u, 32, true, true},
        {0x0080d000u, 64, true, true},
        {0x0080d000u, 68, false, false},
        {0x0080d020u, 32, true, true},          /* D040 - 32: ends at the span */
        {0x0080d020u, 36, false, false},
        {0x0080d040u, 32, false, false},        /* AUDIO64's first 32 */
        {0x0080ffe0u, 32, false, false},        /* its last 32 */
        {0x0080fffcu, 4, false, false},
        {0x0080d03cu, 4, false, true},          /* PIO: the word before */
        {0x00810000u, 32, true, true},          /* right after */
        {0x00810000u, 2048, true, true},
        {0x0080f800u, 2048, false, false},
        {0x00814fe0u, 32, true, true},          /* before MANATEE's */
        {0x00814fe0u, 36, false, false},
        {0x00814ffcu, 4, false, true},
        {0x00815000u, 32, false, false},        /* its first 32 */
        {0x00817fe0u, 32, false, false},        /* its last 32 */
        {0x00817ffcu, 4, false, false},
        {0x00818000u, 32, true, true},          /* right after */
        {0x00830040u, 32, true, true},
        {0x00830040u, 2048, true, true},
        {0x00830040u, 6u * 2048u, true, true},
        {0x00830040u, 34, false, false},        /* not whole words */
        {0x00830040u, 2, false, false},
        {0x00830044u, 32, false, true},         /* DMA misaligned by 4 */
        {0x00830050u, 32, false, true},         /* DMA misaligned by 16 */
        {0x00830042u, 32, false, false},        /* PIO misaligned by 2 */
        {0x00830041u, 32, false, false},
        {0x00830040u, 0xfffffffcu, false, false},
        {0x00830040u, 0xffffffe0u, false, false},
        {0x009fffe0u, 32, true, true},
        {0x009fffe0u, 64, false, false},        /* crossing 00A00000 */
        {0x009ffffcu, 4, false, true},
        {0x009ffffcu, 8, false, false},
        {0x00a00000u, 32, false, false},
        {0x00a00020u, 32, false, false},
        {0x00000000u, 32, false, false},
        {0x007fffc0u, 64, false, false},
    };
    static const struct { uint32_t area; bool sound; } areas[] = {
        {0x00000000u, true}, {0x80000000u, true}, {0xa0000000u, true},
        {0x0c000000u, false}, {0x8c000000u, false}, {0xac000000u, false},
        {0x04000000u, false}, {0xa5000000u, false}, {0x20000000u, false},
        {0x40000000u, false}, {0x60000000u, false}, {0xc0000000u, false},
        {0xe0000000u, false}, {0x01000000u, false}, {0x81000000u, false},
        {0x1c000000u, false},
    };
    for(unsigned a = 0; a < sizeof(areas) / sizeof(areas[0]); ++a)
        for(unsigned i = 0; i < sizeof(cases) / sizeof(cases[0]); ++i) {
            /* Areas that are not 00/80/A0 replace the top byte. */
            const uint32_t address = (cases[i].physical & 0x00ffffffu) | areas[a].area;
            const bool sound_area = areas[a].sound && (address & 0x1fffffffu) == cases[i].physical;
            uint8_t *dma = validate(address, cases[i].bytes, (int)KUI_NATIVE_GD_SOUND_DMA);
            uint8_t *pio = validate(address, cases[i].bytes, (int)KUI_NATIVE_GD_SOUND_PIO);
            CHECK(!dma == !(sound_area && cases[i].dma));
            CHECK(!pio == !(sound_area && cases[i].pio));
            if(dma) CHECK((uintptr_t)dma == ((cases[i].physical) | 0xa0000000u));
            if(pio) CHECK((uintptr_t)pio == ((cases[i].physical) | 0xa0000000u));
            /* GETSCD and every other code at or above 0x40: refused. */
            for(int access = 0x40; access <= 0x80; ++access)
                if(access != (int)KUI_NATIVE_GD_SOUND_DMA && access != (int)KUI_NATIVE_GD_SOUND_PIO)
                    CHECK(!validate(address, cases[i].bytes, access));
            CHECK(!validate(address, cases[i].bytes, (int)KUI_NATIVE_GD_SOUND_GETSCD));
            CHECK(!validate(address, cases[i].bytes, 0x7fffffff));
        }
    /* Every 32 bytes of sound memory, 32 and 2,048 bytes, against the
     * refused spans written out here. */
    for(uint32_t physical = KUI_NATIVE_GD_SOUND_BEGIN; physical < KUI_NATIVE_GD_SOUND_END; physical += 32u)
        for(uint32_t bytes = 32; bytes <= 2048u; bytes += 2016u) {
            const uint32_t o = physical - 0x00800000u, end = o + bytes;
            const bool fits = end <= 0x200000u && !(o < 0x10000u && 0xd040u < end) && !(o < 0x18000u && 0x15000u < end);
            CHECK(!validate(physical | 0xa0000000u, bytes, (int)KUI_NATIVE_GD_SOUND_DMA) == !fits);
        }
}

/* ---- Writes ------------------------------------------------------------ */
static uint8_t source_store[2052 + 8];
static void fill_source(uint8_t *source, uint32_t bytes, uint32_t seed) {
    for(uint32_t i = 0; i < bytes; ++i) source[i] = (uint8_t)(seed * 7u + i * 13u + (i >> 8));
}
/* One write; returns the stop's reason (0: none). */
static uint32_t write_case(uint32_t address, uint32_t bytes, unsigned misalign, uint32_t fifo_busy,
                           uint32_t dma_channel, uint32_t dma_bits, uint32_t dma_left, uint32_t sr,
                           bool null_source) {
    uint8_t *source = null_source ? NULL : source_store + misalign;
    if(source) fill_source(source, bytes <= 2052u ? bytes : 2052u, address ^ bytes ^ misalign);
    memset(sound, 0x5a, sizeof(sound));
    bus_reset(fifo_busy, dma_channel, dma_bits, dma_left, sr);
    stop_marker = stop_address = 0;
    if(setjmp(stopped)) {
        CHECK((stop_marker & 0xffff0000u) == KUI_NATIVE_GD_SOUND_STOP);
        CHECK(stop_address == address);
        CHECK(!chain.calls);
        return stop_marker & 0xffffu;
    }
    uint8_t *got = kui_native_gd_sound_map(source, address, bytes, 1);
    CHECK(!chain.calls);
    CHECK(got == source);                         /* the source returned */
    CHECK(bus.sr == sr);                          /* SR restored */
    CHECK(bus.last_was_empty_read);               /* the FIFO drained at the end */
    const uint32_t physical = address & 0x1fffffffu;
    CHECK(bus.stores == bytes / 4u);              /* exactly the words of the span */
    CHECK(bus.first_store == (physical | 0xa0000000u));
    CHECK(bus.last_store == (physical | 0xa0000000u) + bytes - 4u);
    const uint32_t o = physical - KUI_NATIVE_GD_SOUND_BEGIN;
    CHECK(!memcmp(sound + o, source, bytes));
    for(uint32_t i = 0; i < o; ++i) CHECK(sound[i] == 0x5a);
    for(uint32_t i = o + bytes; i < SOUND_BYTES; ++i) CHECK(sound[i] == 0x5a);
    return 0;
}
static void writes(void) {
    static const uint32_t counts[] = {4, 32, 36, 512, 2048};
    static const uint32_t addresses[] = {0xa0830040u, 0x00830040u, 0x80830040u, 0xa0800000u,
                                         0xa0810000u, 0xa0818000u, 0xa09ff800u, 0xa080c840u};
    static const uint32_t srs[] = {0x60000000u, 0x600000f0u, 0x700000f0u, 0x70000000u, 0x40000001u};
    for(unsigned a = 0; a < sizeof(addresses) / sizeof(addresses[0]); ++a)
        for(unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c)
            for(unsigned m = 0; m < 4; ++m)
                for(unsigned s = 0; s < sizeof(srs) / sizeof(srs[0]); ++s)
                    CHECK(write_case(addresses[a], counts[c], m, 0, 0, 0, 0, srs[s], false) == 0);
    /* The FIFO busy for 0, 7 and 39,999 polls, and for ever. */
    for(unsigned m = 0; m < 4; ++m) {
        CHECK(write_case(0xa0830040u, 2048, m, 7, 0, 0, 0, 0x60000000u, false) == 0);
        CHECK(write_case(0xa0830040u, 36, m, 39999, 0, 0, 0, 0x700000f0u, false) == 0);
        CHECK(write_case(0xa0830040u, 36, m, FOREVER, 0, 0, 0, 0x60000000u, false) == KUI_NATIVE_GD_SOUND_FIFO_BUSY);
    }
    CHECK(write_case(0xa0830040u, 2048, 0, 39999, 0, 0, 0, 0x60000000u, false) == 0);
    /* Every wait bounded at the output's limit. */
    CHECK(write_case(0xa0830040u, 4, 0, FOREVER, 0, 0, 0, 0x60000000u, false) == KUI_NATIVE_GD_SOUND_FIFO_BUSY);
    CHECK(bus.fifo_reads == KUI_NATIVE_GD_SOUND_POLL_LIMIT && !bus.stores);
    CHECK(write_case(0xa0830040u, 4, 0, 40000, 0, 0, 0, 0x60000000u, false) == KUI_NATIVE_GD_SOUND_FIFO_BUSY);
    /* A G2 DMA channel enabled, running, both, neither; a while and for ever. */
    for(uint32_t channel = 0; channel < 4; ++channel)
        for(uint32_t bits = 0; bits <= 3u; ++bits) {
            CHECK(write_case(0xa0830040u, 64, 1, 0, channel, bits, 5, 0x60000000u, false) == 0);
            CHECK(write_case(0xa0830040u, 64, 0, 3, channel, bits, 1000, 0x700000f0u, false) == 0);
            CHECK(write_case(0xa0830040u, 64, 0, 0, channel, bits, FOREVER, 0x60000000u, false) ==
                  (bits ? KUI_NATIVE_GD_SOUND_DMA_BUSY : 0u));
            if(bits) CHECK(!bus.stores && !bus.fifo_reads);
        }
    /* The check again at the write: reason 1, nothing written. */
    static const struct { uint32_t address, bytes; bool null_source; } bad[] = {
        {0xa0830040u, 2052, false}, {0xa0830040u, 0, false}, {0xa0830040u, 2, false},
        {0xa0830040u, 6, false}, {0xa0830042u, 32, false}, {0xa0830041u, 32, false},
        {0xa0830040u, 32, true}, {0xa080d040u, 32, false}, {0xa080ffe0u, 32, false},
        {0xa080d020u, 64, false}, {0xa0815000u, 32, false}, {0xa0817fe0u, 32, false},
        {0xa0814fe0u, 64, false}, {0xa09ffff0u, 32, false}, {0x0080fffcu, 4, false},
    };
    for(unsigned i = 0; i < sizeof(bad) / sizeof(bad[0]); ++i) {
        CHECK(write_case(bad[i].address, bad[i].bytes, 0, 0, 0, 0, 0, 0x60000000u, bad[i].null_source) ==
              KUI_NATIVE_GD_SOUND_RECHECK);
        CHECK(!bus.stores && bus.sr == 0x60000000u);
    }
    /* A PIO piece 4-aligned (the service hands write_out word pieces). */
    CHECK(write_case(0xa0830044u, 2044, 2, 0, 0, 0, 0, 0x60000000u, false) == 0);
}

/* ---- The chain ----------------------------------------------------------- */
static void chained(void) {
    static uint8_t answer;
    static const uint32_t addresses[] = {0x8c010000u, 0x0c010000u, 0xac010000u, 0x8cfff800u,
                                         0x8c830040u, 0x0c830040u};
    for(unsigned a = 0; a < sizeof(addresses) / sizeof(addresses[0]); ++a)
        for(int access = 0; access <= 4; ++access) {
            memset(&chain, 0, sizeof(chain));
            chain.answer = &answer;
            bus_reset(0, 0, 0, 0, 0x60000000u);
            chain.answer = &answer;
            void *context = (void *)(uintptr_t)(0x1000u + (unsigned)access);
            CHECK(kui_native_gd_sound_map(context, addresses[a], 2048u + (unsigned)access, access) == &answer);
            CHECK(chain.calls == 1 && chain.context == context && chain.address == addresses[a] &&
                  chain.bytes == 2048u + (unsigned)access && chain.access == access);
            CHECK(!bus.stores && !bus.fifo_reads && !bus.dma_reads);
            chain.answer = NULL;
            CHECK(kui_native_gd_sound_map(context, addresses[a], 4, access) == NULL && chain.calls == 2);
        }
    /* Sound memory with a code other than a write: the resident's (it stops). */
    for(int access = 0; access <= 4; ++access) {
        if(access == 1) continue;
        bus_reset(0, 0, 0, 0, 0x60000000u);
        chain.answer = NULL;
        CHECK(kui_native_gd_sound_map(ram_page, 0xa0830040u, 32, access) == NULL);
        CHECK(chain.calls == 1 && chain.address == 0xa0830040u && chain.access == access && !bus.stores);
    }
    /* A write outside sound memory, any area: the resident's. */
    static const uint32_t others[] = {0xa0a00000u, 0x007ffffcu, 0x20830040u, 0xc0830040u, 0xa5830040u};
    for(unsigned i = 0; i < sizeof(others) / sizeof(others[0]); ++i) {
        bus_reset(0, 0, 0, 0, 0x60000000u);
        chain.answer = NULL;
        CHECK(kui_native_gd_sound_map(ram_page, others[i], 32, 1) == NULL);
        CHECK(chain.calls == 1 && chain.address == others[i] && chain.access == 1 && !bus.stores);
    }
}

/* ---- The rebase and write_out's call (4.1 (b), (c)) ----------------------- */
static void rebase(void) {
    static const uint32_t areas[] = {0x0c000000u, 0x8c000000u, 0xac000000u};
    for(unsigned a = 0; a < 3; ++a) {
        for(uint32_t at = 0; at <= 0x01000000u; at += 0x1000u) {
            const uint32_t list[] = {at, at - 4u, at + 4u, at - 32u};
            for(unsigned k = 0; k < 4; ++k) {
                if(list[k] >= 0x01000000u) continue;
                const uint32_t d = areas[a] | list[k];
                CHECK(KUI_NATIVE_GD_SOUND_REBASE(d) == ((d & 0x00ffffffu) | 0x8c000000u));
            }
        }
        const uint32_t ends[] = {0x00ffffe0u, 0x00fffffcu, 0x00000000u, 0x00010000u};
        for(unsigned k = 0; k < 4; ++k)
            CHECK(KUI_NATIVE_GD_SOUND_REBASE(areas[a] | ends[k]) == ((ends[k]) | 0x8c000000u));
    }
    CHECK(KUI_NATIVE_GD_SOUND_REBASE(UINT32_C(0x00830040)) == UINT32_C(0x80830040));
    CHECK(KUI_NATIVE_GD_SOUND_REBASE(UINT32_C(0xa0830040)) == UINT32_C(0x80830040));
    CHECK(KUI_NATIVE_GD_SOUND_REBASE(UINT32_C(0x80830040)) == UINT32_C(0x80830040));
}
/* write_out's sequence (retail_async.c, non-stream) over a read's pieces:
 * the destination rebased at the start, each piece's map call with its
 * source, then the copy onto what the map returned. */
static void write_out_model(uint32_t destination, uint32_t sectors) {
    static uint8_t data[6 * 2048];
    fill_source(data, sectors * 2048u, destination);
    const uint32_t start = KUI_NATIVE_GD_SOUND_REBASE(destination);
    memset(sound, 0x5a, sizeof(sound));
    bus_reset(0, 0, 0, 0, 0x60000000u);
    chain.answer = NULL;
    if(setjmp(stopped)) CHECK(!"a piece stopped");
    for(uint32_t offset = 0; offset < sectors * 2048u; offset += 2048u) {
        const uint8_t *bytes = data + offset;
        void *service_context = NULL; /* the service's ops.context in this recipe */
        (void)service_context;
        uint8_t *out = kui_native_gd_sound_map(KUI_NATIVE_GD_SOUND_PIECE(bytes, service_context),
                                               start + offset, 2048u, 1);
        CHECK(out);
        memcpy(out, bytes, 2048u); /* onto itself */
    }
    CHECK(!chain.calls);
    const uint32_t o = (destination & 0x1fffffffu) - KUI_NATIVE_GD_SOUND_BEGIN;
    CHECK(!memcmp(sound + o, data, sectors * 2048u));
    CHECK(bus.stores == sectors * 512u);
}

/* ---- The GD service with the switch (4.1 (a)) ---------------------------- */
static struct kui_retail_gd service;
static const union kui_retail_slot tracks[] = {
    {.track={.start_lba=0, .end_lba=8, .control=4}},
    {.track={.start_lba=16, .end_lba=24, .control=0}},
    {.track={.start_lba=45000, .end_lba=60000, .control=4}}
};
static int check_range(void *unused, uint32_t lba, uint32_t count, uint32_t bytes) {
    (void)unused; (void)bytes;
    return lba >= 45000u && lba + count <= 60000u ? 0 : -1;
}
static uint32_t service_reads;
static int read_sectors(void *unused, uint32_t lba, uint32_t count, uint32_t bytes, void *output) {
    (void)unused; (void)lba; (void)count; (void)bytes; (void)output;
    ++service_reads;
    return -1;
}
#define PARAM (BEGIN + 0x100u)
#define STATUS (BEGIN + 0x200u)
static void put(uint32_t a, uint32_t n) { memcpy(ram + a - BEGIN, &n, 4); }
static uint32_t get(uint32_t a) { uint32_t n; memcpy(&n, ram + a - BEGIN, 4); return n; }
/* The sound map in front of a resident's RAM map. */
static uint8_t *service_map(void *context, uint32_t address, uint32_t bytes, int access) {
    return kui_native_gd_sound_map(context, address, bytes, access);
}
static const struct kui_gd_ops ops = {NULL, service_map, check_range, read_sectors};
static int32_t call(uint32_t fn, uint32_t a, uint32_t b) {
    return kui_retail_gd_dispatch(&service, a, b, 0, fn);
}
static void service_reset(void) {
    memset(ram, 0xa5, sizeof(ram));
    CHECK(kui_retail_gd_init(&service, tracks, 3, &ops, BEGIN, END) == 0);
    service_reads = 0;
}
static int32_t read_request(uint32_t command, uint32_t destination, uint32_t count) {
    put(PARAM, 45000u + 150u); put(PARAM + 4, count); put(PARAM + 8, destination); put(PARAM + 12, 0);
    memset(&chain, 0, sizeof(chain));
    bus_reset(0, 0, 0, 0, 0x60000000u);
    return call(KUI_GD_REQUEST, command, PARAM);
}
static void service_requests(void) {
    service_mode = true;
    /* DMA reads into sound memory: admitted, no I/O, no write at EXEC. */
    static const uint32_t admitted[] = {0xa0830040u, 0x00830040u, 0x80830040u, 0xa0810000u, 0x00818000u};
    for(unsigned i = 0; i < sizeof(admitted) / sizeof(admitted[0]); ++i)
        for(uint32_t command = KUI_GD_PIOREAD; command <= KUI_GD_DMAREAD; ++command) {
            service_reset();
            const int32_t token = read_request(command, admitted[i], 6);
            CHECK(token > 0 && service.pending && service.command == command);
            CHECK(service.destination == admitted[i]);
            /* Only the parameters went to the resident (access 0). */
            CHECK(chain.calls == 1 && chain.access == 0 && chain.address == PARAM);
            CHECK(!bus.stores && !service_reads);
#if KUI_RETAIL_GD_REJECTION_DETAILS
            CHECK(service.diag.reject_reason == KUI_RETAIL_GD_REJECT_NONE);
#endif
            CHECK(call(KUI_GD_EXEC, 0, 0) == 0 && !bus.stores && !service_reads && chain.calls == 1);
            kui_retail_gd_progress(&service, 6, 0);
            CHECK(call(KUI_GD_CHECK, (uint32_t)token, STATUS) == KUI_GD_COMPLETED);
            CHECK(get(STATUS + 8) == 6u * 2048u);
            write_out_model(admitted[i], 6);
        }
    /* PIO misaligned by 2 and 4-aligned; DMA by 4. */
    service_reset();
    CHECK(read_request(KUI_GD_PIOREAD, 0xa0830044u, 1) > 0);
    service_reset();
    CHECK(read_request(KUI_GD_DMAREAD, 0xa0830044u, 1) == 0);
    service_reset();
    CHECK(read_request(KUI_GD_PIOREAD, 0xa0830042u, 1) == 0);
    /* Refused: the reader's rings, outside sound memory, other areas. */
    static const uint32_t refused[] = {0xa080d000u, 0xa080f800u, 0xa0814c00u, 0xa0817800u,
                                       0xa09ffc00u, 0xa07ff800u, 0x20830040u, 0xa5830040u, 0x04830040u};
    for(unsigned i = 0; i < sizeof(refused) / sizeof(refused[0]); ++i)
        for(uint32_t command = KUI_GD_PIOREAD; command <= KUI_GD_DMAREAD; ++command) {
            service_reset();
            CHECK(read_request(command, refused[i], 1) == 0);
            CHECK(!service.pending && !service.command && !bus.stores && !service_reads);
#if KUI_RETAIL_GD_REJECTION_DETAILS
            CHECK(service.diag.reject_reason == KUI_RETAIL_GD_REJECT_DESTINATION);
#endif
        }
    /* RAM destinations: unchanged, the resident's VALIDATE with the P1 address. */
    static const uint32_t rams[] = {0x0c020000u, 0x8c020000u, 0xac020000u};
    for(unsigned i = 0; i < 3; ++i) {
        service_reset();
        CHECK(read_request(KUI_GD_DMAREAD, rams[i], 2) > 0);
        CHECK(chain.calls == 2 && chain.access == KUI_RETAIL_MAP_VALIDATE && chain.address == 0x8c020000u &&
              chain.bytes == 4096u);
        service_reset();
        CHECK(read_request(KUI_GD_DMAREAD, rams[i] | 0x10u, 2) == 0);
    }
    /* GETSCD into sound memory: refused (0x41); into RAM, as before. */
    service_reset();
    put(PARAM, 1); put(PARAM + 4, 14); put(PARAM + 8, 0xa0830040u);
    memset(&chain, 0, sizeof(chain));
    CHECK(call(KUI_GD_REQUEST, KUI_RETAIL_GD_GETSCD, PARAM) == 0 && !service.pending);
    put(PARAM + 8, BEGIN + 0x400u);
    CHECK(call(KUI_GD_REQUEST, KUI_RETAIL_GD_GETSCD, PARAM) > 0);
    service_mode = false;
}

int main(void) {
    forms_and_spans();
    writes();
    chained();
    rebase();
    service_requests();
    printf("native GD sound map: %u assertions passed\n", assertions);
    return 0;
}
