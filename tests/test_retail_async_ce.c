/* SPDX-License-Identifier: GPL-3.0-only */
/* Windows CE's background reader on the host: CE's GD driver calls and its
 * interrupt dispatch reaching the reader through CE's handler table, against
 * the card/SCI/DMA model. Ordinary reads (P1 and CE virtual destinations),
 * DMA streams in transfers of any size, PIO streams through read_part, the
 * interrupts CE's driver waits for, and every output byte compared to the
 * ordinary image reader's. */
#include "retail_async.h"
#include "sci_stream_model.h"
#include "kui/retail_image.h"
#include "kui/retail_loader_layout.h"
#ifndef KUI_SCI3
#define KUI_SCI3 0 /* 1: SCI3 in place of sci_stream.c (tests/run_sci3_ce.sh) */
#endif

#define BEGIN 0x8c010000u
#define END 0x8c200000u
#define PARAM (BEGIN + 0x100u)
#define STATUS (BEGIN + 0x200u)
#define PIECE (BEGIN + 0x300u)
#define OUTPUT (BEGIN + 0x1000u)
/* A CE process's virtual window (its MMU on), mapped by the resident as is. */
#define VBASE 0x00100000u
#define VBYTES 0x40000u
#define IPRB 0xffd00008u
#define MMUCR 0xff000010u
/* CE's handler table (KData + 0x404) and its own default handler. */
#define TABLE 0x8c145c04u
#define CE_DEFAULT 0x8c0130a0u
#define R kui_retail_async_region

static uint8_t ram[END - BEGIN], vram[VBYTES];
#if KUI_CE_FILM
/* The movies' RAM, or none, as before CE runs and on every other disc. */
#include "kui/ce_film.h"
static uint8_t film[90u * 2048u + 64u] __attribute__((aligned(32)));
static bool film_on;
uint8_t *kui_ce_film_ram(void) { return film_on ? film : NULL; }
#endif
static uint8_t image_card[2048u * 512u];
static uint8_t expected[64u * 2352u];
static struct kui_retail_manifest manifest;
static struct kui_retail_image reference;
static unsigned checks;
static bool cooked_fixture;
#define CHECK(test) do { ++checks; assert(test); } while(0)

/* ---- Resident, CE and CPU hooks ---- */
static struct {
    uint16_t iprb;
    uint32_t mmucr, table[2]; /* the SCI's ERI and RXI entries */
    unsigned acquires, writes, virtual_writes, pvr_writes, pvr_irq_writes;
    bool frozen, in_irq;
} hw;
static struct { unsigned drive, dma_end; } ev;
volatile uint32_t kui_retail_ce_kernel[KUI_RETAIL_CE_KERNEL_WORDS] = {0x8c145b40u, 0x8c145b44u, 0x8c145b68u, TABLE};
void kui_retail_ce_isr(void) {}
static uint32_t isr(void) { return (uint32_t)(uintptr_t)kui_retail_ce_isr; }
uint16_t kui_retail_async_test_read16(uint32_t address) { assert(address == IPRB); return hw.iprb; }
void kui_retail_async_test_write16(uint32_t address, uint16_t value) { assert(address == IPRB); hw.iprb = value; }
uint32_t kui_retail_async_test_read32(uint32_t address) {
    if(address == MMUCR) return hw.mmucr;
    assert(address == TABLE + 0x9cu || address == TABLE + 0xa0u);
    return hw.table[(address - TABLE - 0x9cu) / 4u];
}
void kui_retail_async_test_write32(uint32_t address, uint32_t value) {
    assert(!hw.in_irq && (address == TABLE + 0x9cu || address == TABLE + 0xa0u));
    hw.table[(address - TABLE - 0x9cu) / 4u] = value;
}
volatile uint32_t kui_retail_hook_sr;
enum kui_loader_sd_result kui_sci_sd_acquire(void) {
    ++hw.acquires;
#if KUI_ARMADA_CE_VMU_WRITE_RUNTIME || KUI_SCI3 /* SCI3 answers its port's health from here */
    R.shared.port.acquired=true;R.shared.port.fault=false;
#endif
    return KUI_LOADER_SD_OK;
}

/* ---- Image: the cursor test's track bytes, mapped onto the model card ---- */
static uint8_t source(uint32_t track, uint32_t file_byte) {
    bool cooked = cooked_fixture && track != 1u && track != 3u;
    uint32_t stride = cooked ? 2048u : 2352u;
    uint32_t sector = file_byte / stride, inside = file_byte % stride;
    if(cooked) inside += 16u;
    if(track != 1) {
        if(inside == 0 || inside == 11) return 0;
        if(inside < 11) return 255;
        if(inside == 15) return 1;
    }
    return (uint8_t)(track * 91u + sector * 53u + inside * 11u + (inside >> 8));
}
static uint8_t content(uint32_t lba, unsigned i) { return lba < 2048u ? image_card[lba * 512u + i] : 0xee; }
static int read_block(void *context, uint32_t lba, uint8_t out[512]) {
    (void)context;
    memcpy(out, image_card + lba * 512u, 512);
    return 0;
}
static void fixture(unsigned take_max) {
    memset(&manifest, 0, sizeof(manifest));
    memset(image_card, 0xf3, sizeof(image_card));
    manifest.card_sectors = 2048;
    manifest.partition_start = 50; manifest.partition_end = 2000;
    manifest.track_count = 4;
    manifest.session_lba = 45000; manifest.boot_lba = 45001; manifest.boot_bytes = 4567;
    strcpy(manifest.title, "CE async test"); strcpy(manifest.bootfile, "0WINCEOS.BIN");
    static const uint32_t starts[4] = {0, 3, 45000, 45300};
    static const uint32_t ends[4] = {3, 5, 45300, 45302};
    /* Small extents scattered across the card (so runs end and the stream
     * restarts); whole tracks in one extent each, back to back. */
    const bool scattered = take_max < 100u;
    uint32_t used = 0;
    for(unsigned i = 0; i < 4; ++i) {
        struct kui_retail_track *t = &manifest.slots[i].track;
        *t = (struct kui_retail_track){.start_lba=starts[i], .end_lba=ends[i],
            .control=i == 1 ? 0u : 4u, .first_extent=(uint16_t)(4u + manifest.extent_count)};
        if(cooked_fixture && i != 1u && i != 3u) t->control |= KUI_RETAIL_TRACK_COOKED;
        uint32_t bytes = (t->end_lba - t->start_lba) * kui_retail_track_sector_bytes(t);
        uint32_t blocks = (bytes + 511u) / 512u;
        for(uint32_t n = 0; n < blocks;) {
            uint32_t take = blocks - n > take_max ? take_max : blocks - n;
            uint32_t index = manifest.extent_count;
            uint32_t physical = scattered ? 100u + (index & 1u ? 900u : 0u) + (index >> 1) * (take_max + 1u) :
                100u + used;
            CHECK(4u + index < KUI_RETAIL_ASYNC_SLOTS && physical + take <= 1990u);
            manifest.slots[4u + manifest.extent_count++].extent = (struct kui_retail_extent){n, physical, take};
            ++t->extent_count;
            for(uint32_t p = 0; p < take * 512u; ++p)
                if(n * 512u + p < bytes) image_card[physical * 512u + p] = source(i, n * 512u + p);
            n += take; used += take;
        }
    }
    CHECK(kui_retail_manifest_validate(&manifest) == KUI_GAME_OK);
    CHECK(kui_retail_image_init(&reference, &manifest, read_block, NULL) == KUI_GAME_OK);
}

/* ---- Guest memory and GD calls, as the resident makes them ---- */
#if KUI_RETAIL_CE_VRAM_DMA
#include "kui/retail_vram_dma.h"
/* PVR memory's 64-bit view, as the resident maps a DMA stream's piece there
 * (retail_resident.c map_guest): its uncached P2 address, also from the
 * interrupt. */
/* PVR memory's 64-bit and 32-bit views (0x04000000 and 0x05000000). */
static uint8_t pvr[0x800000], pvr32[0x800000], big[257u * 2048u];
#endif
static uint8_t *map(void *unused, uint32_t address, uint32_t bytes, int writing) {
    (void)unused;
#if KUI_RETAIL_CE_VRAM_DMA
    if((address >> 29) - 4u < 2u && (address & 0xff000000u) != 0x8c000000u &&
       (address & 0xff000000u) != 0xac000000u) {
        uint32_t p2 = kui_retail_vram_dma_span(address, bytes);
        CHECK(p2 && (p2 & 0xfe000000u) == 0xa4000000u);
        uint8_t *view = p2 & 0x01000000u ? pvr32 : pvr;
        if(writing == KUI_RETAIL_MAP_VALIDATE) return view + sizeof(pvr);
        CHECK(!hw.frozen && writing == 1);
        ++hw.pvr_writes;
        if(hw.in_irq) ++hw.pvr_irq_writes;
        return view + (p2 & 0x007fffffu);
    }
#endif
    if(address < VBASE + VBYTES && address >= VBASE) {
        /* CE's virtual memory: only in CE's own calls, never the interrupt. */
        CHECK(!hw.in_irq && bytes <= VBASE + VBYTES - address);
        if(writing == KUI_RETAIL_MAP_VALIDATE) return vram + sizeof(vram);
        if(writing == 1) {CHECK(!hw.frozen); ++hw.virtual_writes;}
        return vram + (address - VBASE);
    }
    CHECK(address >= BEGIN && address < END && bytes <= END - address);
    if(writing == KUI_RETAIL_MAP_VALIDATE) return ram + sizeof(ram);
    if(writing == 1 && address >= OUTPUT) {CHECK(!hw.frozen); ++hw.writes;}
    return ram + (address - BEGIN);
}
static int check(void *unused, uint32_t lba, uint32_t count, uint32_t bytes) {
    (void)unused;
    return kui_retail_image_check_validated(&manifest, lba, count,
        bytes == 2352u ? KUI_GAME_SECTOR_RAW : KUI_GAME_SECTOR_MODE1) == KUI_GAME_OK ? 0 : -1;
}
static void put(uint32_t a, uint32_t n) { for(unsigned i = 0; i < 4; ++i) ram[a - BEGIN + i] = (uint8_t)(n >> (i * 8)); }
static uint32_t get(uint32_t a) {
    uint32_t n = 0;
    for(unsigned i = 0; i < 4; ++i) n |= (uint32_t)ram[a - BEGIN + i] << (i * 8);
    return n;
}
/* The interrupts raised, as the resident hands them to CE (ce_events). */
static void take_events(void) {
    uint32_t raised = R.shared.service.interrupts;
    R.shared.service.interrupts = 0;
    if(raised & KUI_RETAIL_GD_IRQ_DRIVE) ++ev.drive;
    if(raised & KUI_RETAIL_GD_IRQ_DMA_END) ++ev.dma_end;
}
static int32_t gd(uint32_t function, uint32_t r4, uint32_t r5) {
    kui_retail_async_call(function);
    int32_t result = kui_retail_gd_dispatch(&R.shared.service, r4, r5, 0, function);
    kui_retail_async_after(function, result);
    take_events();
    return result;
}
static bool level_up(void) { return (hw.iprb & 0x00f0u) == 0x0010u; }
static bool installed(void) { return hw.table[0] == isr() && hw.table[1] == isr(); }
/* Time passing: a block in flight arrives (RECEIVE_POLLS register reads
 * otherwise). */
#define RECEIVE_POLLS 1000u
static void elapse(void) { if(m.rx) m.rx_delay = 0; }
/* CE's dispatch: each finished block raises the SCI's ERI, which reaches the
 * reader through CE's table while the SCI's level is up. Every third comes
 * early (still receiving), which must be harmless. */
static unsigned spurious;
static unsigned interrupts(unsigned limit) {
    unsigned n = 0;
    while(n < limit && level_up() && installed() && kui_sci_stream_busy()) {
        if(++spurious % 3u) elapse();
        hw.in_irq = true;
        CHECK(kui_retail_async_irq() == 0);
        hw.in_irq = false;
        take_events();
        ++n;
    }
    return n;
}
static void arrived_irq(void) {
    elapse();
    unsigned before = R.engine.stats.irq_blocks;
    hw.in_irq = true;
    CHECK(kui_retail_async_irq() == 0);
    hw.in_irq = false;
    take_events();
    CHECK(R.engine.stats.irq_blocks - before <= 2u);
}

static void setup(unsigned take_max, bool mmu) {
    fixture(take_max);
    manifest.reader = KUI_RETAIL_READER_ASYNC;
    memset(&card, 0, sizeof(card));
    card.nac = 1; card.nac_first = 30; card.busy = 4; card.blocks = 2048; card.high_capacity = true;
    card_content = content;
    memset(&m, 0, sizeof(m));
#if KUI_CE_FAST_CHECK
    m.sdir_answer = 1u; /* as the console's receiver does (docs/toy-wire-stream-test-74.md) */
#endif
    m.smr = 0x80u; m.brr = 0; m.scr = 0x30u; m.ssr = 0x84u; m.sptr = 0; m.cs_high = true; m.healthy = true;
    m.sar = 0x11111111u; m.dar = 0x22222222u; m.tcr = 0x33u; m.chcr = 0; m.dmaor = 0x8201u;
    m.delay = RECEIVE_POLLS; m.late_take = true;
    memset(&R, 0, sizeof(R)); /* _start clears resident BSS */
#if KUI_RETAIL_CE_READAHEAD
    /* No pool until a test installs one, as before the stage's relay. */
    memset(&kui_retail_ce_pool, 0, sizeof(kui_retail_ce_pool));
#endif
    m.areas[0] = R.area0; m.areas[1] = R.area1;
    struct kui_loader_sd *sd = &R.shared.card.device.sd;
    R.shared.card.transport = KUI_STORAGE_SCI;
    sd->bus.select = bus_select; sd->bus.transfer = bus_transfer;
    sd->high_capacity = true; sd->ready = true; sd->blocks = 2048;
    kui_retail_async_init(&manifest);
    const struct kui_gd_ops ops = {NULL, map, check, NULL};
    kui_retail_gd_init_validated(&R.shared.service, manifest.slots, manifest.track_count,
        &ops, BEGIN, END);
    R.shared.service.read_part = kui_retail_async_read_part;
    memset(&hw, 0, sizeof(hw));
    memset(&ev, 0, sizeof(ev));
    hw.iprb = 0x5a0f; hw.mmucr = mmu ? 0x105u : 0; hw.table[0] = hw.table[1] = CE_DEFAULT;
    memset(ram, 0xa5, sizeof(ram));
    memset(vram, 0xa5, sizeof(vram));
    kui_retail_hook_sr = 0;
}
static void reference_read(uint32_t lba, uint32_t count) {
    enum kui_game_sector_format format = R.shared.service.sector_bytes == 2352u ?
        KUI_GAME_SECTOR_RAW : KUI_GAME_SECTOR_MODE1;
    CHECK(kui_retail_image_read(&reference, lba, count, format, expected, sizeof(expected)) == KUI_GAME_OK);
}
static void untouched(const uint8_t *bytes, uint32_t count) {
    for(uint32_t i = 0; i < count; ++i) CHECK(bytes[i] == 0xa5);
}
static void mode(uint32_t bytes) {
    put(PARAM, 0); put(PARAM + 4, bytes == 2048 ? 0x2000 : 0x1000);
    put(PARAM + 8, bytes == 2048 ? 1024 : 0); put(PARAM + 12, bytes);
    CHECK(gd(KUI_GD_DATATYPE, PARAM, 0) == 0);
}
static int32_t request(uint32_t command, uint32_t lba, uint32_t count, uint32_t destination) {
    put(PARAM, lba + 150); put(PARAM + 4, count); put(PARAM + 8, destination); put(PARAM + 12, 0);
    int32_t token = gd(KUI_GD_REQUEST, command, PARAM);
    CHECK(token > 0);
    return token;
}
static int32_t status(int32_t token) { return gd(KUI_GD_CHECK, (uint32_t)token, STATUS); }

/* ---- Ordinary reads ---- */
/* CE's driver: REQUEST, then CHECK while it waits for the drive's
 * interrupt; whatever interrupts the hardware delivers in between. */
static int32_t finish(int32_t token, unsigned irqs) {
    for(unsigned round = 0; round < 100000u; ++round) {
        if(irqs) (void)interrupts(irqs + round % 3u);
        else elapse();
        int32_t s = status(token);
        if(s != KUI_GD_PROCESSING) return s;
    }
    CHECK(!"read never finished");
    return -1;
}
static void test_dma_reads_by_interrupt(void) {
    setup(48, true);
    const struct kui_retail_async_stats *st = &R.engine.stats;
    mode(2048);
    for(uint32_t lba = 45000, n = 0; lba < 45060; lba += 6, ++n) {
        /* Physical (as the G1 DMA takes it), P1 and P2 destinations. */
        uint32_t dest = OUTPUT + n * 0x4000u;
        uint32_t given = n % 3u == 0 ? (dest & 0x1fffffffu) : n % 3u == 1 ? dest : dest | 0x20000000u;
        unsigned drive = ev.drive;
        int32_t token = request(KUI_GD_DMAREAD, lba, 6, given);
        /* CE's table now leads the SCI's events to the reader. */
        CHECK(installed() && R.engine.isr && level_up());
        CHECK(finish(token, 12) == KUI_GD_COMPLETED);
        /* One drive interrupt, at completion: CE's driver waits for it. */
        CHECK(ev.drive == drive + 1u && !ev.dma_end);
        reference_read(lba, 6);
        CHECK(!memcmp(ram + (dest - BEGIN), expected, 6u * 2048u));
        CHECK(ram[dest - BEGIN + 6u * 2048u] == 0xa5);
    }
    /* The interrupt delivered nearly every block; calls never waited. */
    CHECK(st->irq_blocks > 200u && st->call_blocks < st->irq_blocks / 4u && !st->waits);
    CHECK(!kui_sci_stream_stats()->crc_errors && !hw.virtual_writes);
    /* Idle between requests: the SCI's level is CE's again. */
    CHECK(hw.iprb == 0x5a0f && st->hooks == st->releases);
    /* An SCI event while idle: not the stream's, its level dropped. */
    CHECK(kui_retail_async_irq() == 1 && hw.iprb == 0x5a0f);
    /* Raw sectors across into the last track. */
    mode(2352);
    int32_t token = request(KUI_GD_DMAREAD, 45298, 4, OUTPUT & 0x1fffffffu);
    CHECK(finish(token, 5) == KUI_GD_COMPLETED);
    reference_read(45298, 4);
    CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 4u * 2352u));
}
static void test_before_ce_runs(void) {
    /* The bootstrap loading CE: its MMU off, CE's table not yet in use.
     * Nothing is installed and the SCI's level never changes; calls read
     * (topping up as the native reader does). */
    setup(2000, false);
    card.nac_first = 3u * 256u; /* Bootstrap still waits for the whole token. */
    hw.table[0] = hw.table[1] = 0;
    mode(2048);
    const struct kui_retail_async_stats *st = &R.engine.stats;
    int32_t token = request(KUI_GD_PIOREAD, 45001, 40, OUTPUT);
    CHECK(!R.engine.isr && hw.iprb == 0x5a0f && !installed());
    CHECK(kui_sci_stream_busy() && card.cmd18 == 1u);
    CHECK(finish(token, 0) == KUI_GD_COMPLETED);
    CHECK(st->waits && !st->irq_blocks && !st->hooks && hw.iprb == 0x5a0f);
    CHECK(!hw.table[0] && !hw.table[1]);
    reference_read(45001, 40);
    CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 40u * 2048u));
    /* MMU on but the table not CE's handlers yet (not in P1): still none. */
    hw.mmucr = 1; hw.table[0] = 0x00001234u; hw.table[1] = CE_DEFAULT;
    token = request(KUI_GD_DMAREAD, 45041, 8, OUTPUT);
    CHECK(!R.engine.isr && hw.table[0] == 0x00001234u && hw.iprb == 0x5a0f);
    CHECK(finish(token, 0) == KUI_GD_COMPLETED);
    /* Then CE's: installed at the next call. */
    card.nac_first = 30;
    hw.table[0] = CE_DEFAULT;
    token = request(KUI_GD_DMAREAD, 45049, 8, OUTPUT);
    CHECK(R.engine.isr && installed() && level_up());
    CHECK(finish(token, 4) == KUI_GD_COMPLETED);
    reference_read(45049, 8);
    CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 8u * 2048u));
}
static void test_virtual_pio_read(void) {
    /* A PIOREAD into CE's virtual buffer: interrupts stage verified bytes
     * without mapping it; CE's own calls drain those bytes in order. */
    setup(48, true);
    mode(2048);
    const struct kui_retail_async_stats *st = &R.engine.stats;
    uint32_t dest = VBASE + 0x800u;
    int32_t token = request(KUI_GD_PIOREAD, 45010, 30, dest);
    CHECK(installed() && level_up());
    unsigned drive = ev.drive, woken = 0;
    for(unsigned round = 0; round < 100000u; ++round) {
        (void)interrupts(3);
        if(ev.drive != drive) {++woken; drive = ev.drive;}
        if(status(token) != KUI_GD_PROCESSING) break;
    }
    CHECK(get(STATUS) == (uint32_t)KUI_GD_COMPLETED || !R.shared.service.pending);
    CHECK(st->irq_blocks && R.engine.prefetched_bytes > 512u && woken);
    reference_read(45010, 30);
    CHECK(!memcmp(vram + (dest - VBASE), expected, 30u * 2048u));
    CHECK(vram[dest - VBASE + 30u * 2048u] == 0xa5 && !hw.writes);
}

static void test_prefetched_virtual_tail(void) {
    /* This sector's 16-byte header ends at a card-block boundary, so all
     * 2048 payload bytes can fit the queue before CE supplies a call. The
     * image cursor being done must not complete an undelivered request. */
    setup(2000, true);
    mode(2048);
    const uint32_t dest = VBASE + 0x800u;
    int32_t token = request(KUI_GD_PIOREAD, 45005, 1, dest);
    CHECK(interrupts(64));
    CHECK(!R.engine.active && R.engine.cursor.done == 1u);
    CHECK(R.engine.spill_bytes == 2048u && !R.engine.piece_filled);
    CHECK(R.shared.service.pending && !R.shared.service.completed_bytes);
    CHECK(!hw.virtual_writes && !hw.writes && ev.drive && !ev.dma_end);
    untouched(vram + dest - VBASE, 2049u);
    reference_read(45005, 1);
    CHECK(status(token) == KUI_GD_COMPLETED && get(STATUS + 8) == 2048u);
    CHECK(!memcmp(vram + dest - VBASE, expected, 2048u));
    CHECK(vram[dest - VBASE + 2048u] == 0xa5 && !R.engine.spill_bytes);
}

static void test_prefetch_between_dma_pieces(void) {
    /* No physical piece is supplied during each interrupt-only burst.
     * Tiny pieces force repeated ring wrap; guards distinguish a wrong
     * destination or an old piece being filled past its end. */
    static const uint32_t sizes[7] = {32, 96, 480, 160, 64, 320, 288};
    setup(48, true);
    mode(2048);
    const uint32_t total = 8u * 2048u;
    int32_t token = request(KUI_RETAIL_GD_DMAREAD_STREAM, 45000, 8, 0);
    reference_read(45000, 8);
    CHECK(interrupts(64));
    CHECK(R.engine.spill_bytes > 512u && R.engine.spill_bytes <= KUI_RETAIL_ASYNC_SPILL_BYTES);
    CHECK(!R.shared.service.completed_bytes && !hw.writes && !hw.virtual_writes);
    unsigned staged_gaps = 0, wraps = 0;
    uint32_t done = 0, dest = OUTPUT;
    for(unsigned i = 0; done < total; ++i) {
        (void)interrupts(64);
        if(R.engine.spill_bytes > 512u) ++staged_gaps;
        CHECK(R.engine.spill_bytes <= KUI_RETAIL_ASYNC_SPILL_BYTES);
        uint32_t bytes = sizes[i % 7u], before = R.engine.spill_from;
        if(bytes > total - done) bytes = total - done;
        put(PIECE, dest & 0x1fffffffu); put(PIECE + 4, bytes);
        unsigned end = ev.dma_end;
        CHECK(gd(KUI_GD_DMA_TRANSFER, (uint32_t)token, PIECE) == 0);
        CHECK(!R.shared.service.xfer_left && ev.dma_end == end + 1u);
        CHECK(!memcmp(ram + dest - BEGIN, expected + done, bytes));
        untouched(ram + dest - BEGIN + bytes, 64u);
        if(R.engine.spill_from < before) ++wraps;
        done += bytes; dest += bytes + 64u;
        CHECK(R.shared.service.completed_bytes == done);
    }
    CHECK(staged_gaps > 8u && wraps > 3u);
    CHECK(status(token) == KUI_GD_COMPLETED && get(STATUS + 8) == total);
    CHECK(!R.engine.spill_bytes && !hw.virtual_writes);
}

static void test_prefetched_stream_tail(void) {
    /* The complete request is already verified in the queue, with no
     * active producer. Both stream APIs still deliver later small pieces
     * and complete only when the final destination has received its tail. */
    for(unsigned pio = 0; pio < 2; ++pio) {
        setup(2000, true);
        mode(2048);
        int32_t token = request(pio ? KUI_RETAIL_GD_PIOREAD_STREAM :
            KUI_RETAIL_GD_DMAREAD_STREAM, 45005, 1, 0);
        CHECK(interrupts(64));
        CHECK(!R.engine.active && R.engine.spill_bytes == 2048u);
        CHECK(R.shared.service.pending && !R.shared.service.completed_bytes);
        CHECK(!hw.writes && !hw.virtual_writes && !ev.dma_end);
        reference_read(45005, 1);
        for(uint32_t done = 0; done < 2048u; done += 32u) {
            uint32_t dest = pio ? VBASE + done : OUTPUT + done;
            put(PIECE, pio ? dest : dest & 0x1fffffffu); put(PIECE + 4, 32u);
            CHECK(gd(pio ? KUI_GD_PIO_TRANSFER : KUI_GD_DMA_TRANSFER,
                (uint32_t)token, PIECE) == 0);
            CHECK(R.shared.service.completed_bytes == done + 32u);
            CHECK(R.shared.service.pending == (done + 32u < 2048u));
            CHECK(R.engine.spill_bytes == 2048u - done - 32u);
        }
        CHECK(status(token) == KUI_GD_COMPLETED && get(STATUS + 8) == 2048u);
        const uint8_t *out = pio ? vram : ram + OUTPUT - BEGIN;
        CHECK(!memcmp(out, expected, 2048u) && out[2048] == 0xa5);
        CHECK(!pio || !hw.writes);
    }
}

/* ---- DMA streams: transfers of any size ---- */
/* DMAREAD_STREAM, then transfers: each piece of the given sizes goes to
 * its own physical destination, 64 bytes apart. As CE's driver, its DMA
 * thread waits for the DMA end interrupt and then asks DMA_CHECK whether the
 * transfer is done (waiting again if not), and its interrupt thread calls
 * EXEC on the drive's. Nothing else calls: a stall fails the test. */
static void dma_stream(uint32_t lba, uint32_t count, const uint32_t *sizes, unsigned irqs) {
    uint32_t total = count * R.shared.service.sector_bytes, done = 0, dest = OUTPUT;
    memset(ram + (OUTPUT - BEGIN), 0xa5, 0x40000u);
    int32_t token = request(KUI_RETAIL_GD_DMAREAD_STREAM, lba, count, 0);
    CHECK(status(token) == KUI_RETAIL_GD_STREAMING);
    reference_read(lba, count);
    unsigned drive = ev.drive;
    for(unsigned i = 0; done < total; ++i) {
        uint32_t bytes = sizes[i % 7u];
        if(bytes > total - done) bytes = total - done;
        put(PIECE, dest & 0x1fffffffu); put(PIECE + 4, bytes);
        unsigned end = ev.dma_end, woken = ev.drive;
        CHECK(gd(KUI_GD_DMA_TRANSFER, (uint32_t)token, PIECE) == 0);
        for(unsigned round = 0;; ++round) {
            CHECK(round < 100000u);
            if(ev.drive != woken) {woken = ev.drive; (void)gd(KUI_GD_EXEC, 0, 0);}
            if(ev.dma_end != end) {
                end = ev.dma_end;
                if(gd(KUI_GD_DMA_CHECK, (uint32_t)token, STATUS) == 0) break;
                continue;
            }
            if(!irqs || !interrupts(irqs)) elapse();
        }
        CHECK(!R.shared.service.xfer_left && get(STATUS) == 0);
        CHECK(!memcmp(ram + (dest - BEGIN), expected + done, bytes));
        CHECK(ram[dest - BEGIN + bytes] == 0xa5);
        done += bytes; dest += bytes + 64u;
        if(done < total) CHECK(status(token) == KUI_RETAIL_GD_STREAMING);
    }
    /* The last bytes complete the request, with the drive's interrupt. */
    CHECK(status(token) == KUI_GD_COMPLETED && get(STATUS + 8) == total);
    CHECK(ev.drive > drive && !R.engine.spill_bytes);
}
static void test_dma_stream_pieces(void) {
    /* Pieces smaller than a block, ending mid-block or mid-sector, and
     * larger than many blocks: the spill carries what a piece cannot hold. */
    static const uint32_t sizes[7] = {32, 4096, 2080, 96, 8192, 512, 1600};
    setup(48, true);
    mode(2048);
    const struct kui_retail_async_stats *st = &R.engine.stats;
    dma_stream(45000, 40, sizes, 4);
    CHECK(st->irq_blocks > st->call_blocks && !hw.virtual_writes);
    /* Raw sectors: 2352 bytes each, pieces across sector boundaries (an
     * even count: the G1 DMA moves 32-byte multiples). */
    mode(2352);
    dma_stream(45100, 20, sizes, 2);
    /* Without interrupts (masked by CE): DMA_CHECK reads, and CE's driver
     * is woken after each call while its transfer lasts. */
    mode(2048);
    hw.table[0] = 0; /* not CE's: nothing installed, the level stays down */
    dma_stream(45200, 12, sizes, 0);
    CHECK(!R.engine.isr && hw.iprb == 0x5a0f);
    /* One whole-request transfer, as ARMADA's DMA thread gives. */
    hw.table[0] = CE_DEFAULT;
    static const uint32_t whole[7] = {0x10000u, 0, 0, 0, 0, 0, 0};
    dma_stream(45010, 32, whole, 8);
}

#if KUI_RETAIL_CE_VRAM_DMA
/* KISS Psycho Circus's and Virtua Cop 2's pieces (WCEDATA session, 19 Nov
 * 2026): 32 bytes of RAM, the locked buffer's body in PVR memory, then
 * 2016 bytes of RAM, through the background reader and its interrupt, as
 * CE's driver waits for them; and KISS's shape in the 32-bit view, which the
 * reader's P1 alias of the piece must keep. */
static void test_vram_stream_pieces(void) {
    static const struct { uint32_t sectors, vram, body; } shapes[] = {
        {10, 0x044c0360u, 0x4800u}, {257, 0x04575600u, 0x80000u}, {10, 0x054c0360u, 0x4800u}};
    for(unsigned k = 0; k < 3; ++k) {
        setup(48, true);
        mode(2048);
        memset(pvr, 0x3c, sizeof(pvr)); memset(pvr32, 0x3c, sizeof(pvr32));
        uint8_t *view = shapes[k].vram & 0x01000000u ? pvr32 : pvr;
        const uint8_t *other = view == pvr ? pvr32 : pvr;
        const uint32_t total = shapes[k].sectors * 2048u, body = shapes[k].body;
        const uint32_t offset = shapes[k].vram & 0x007fffffu;
        CHECK(0x20u + body + 0x7e0u == total);
        for(uint32_t at = 0; at < shapes[k].sectors; at += KUI_RETAIL_IMAGE_MAX_SECTORS) {
            uint32_t n = shapes[k].sectors - at;
            if(n > KUI_RETAIL_IMAGE_MAX_SECTORS) n = KUI_RETAIL_IMAGE_MAX_SECTORS;
            CHECK(kui_retail_image_read(&reference, 45000 + at, n, KUI_GAME_SECTOR_MODE1,
                big + at * 2048u, sizeof(big) - at * 2048u) == KUI_GAME_OK);
        }
        int32_t token = request(KUI_RETAIL_GD_DMAREAD_STREAM, 45000, shapes[k].sectors, 0);
        const uint32_t dest[3] = {OUTPUT & 0x1fffffffu, shapes[k].vram, (OUTPUT + 0x40u) & 0x1fffffffu};
        const uint32_t size[3] = {0x20u, body, 0x7e0u};
        for(unsigned i = 0; i < 3; ++i) {
            put(PIECE, dest[i]); put(PIECE + 4, size[i]);
            unsigned end = ev.dma_end, woken = ev.drive;
            CHECK(gd(KUI_GD_DMA_TRANSFER, (uint32_t)token, PIECE) == 0);
            for(unsigned round = 0;; ++round) {
                CHECK(round < 1000000u);
                if(ev.drive != woken) {woken = ev.drive; (void)gd(KUI_GD_EXEC, 0, 0);}
                if(ev.dma_end != end) {
                    end = ev.dma_end;
                    if(gd(KUI_GD_DMA_CHECK, (uint32_t)token, STATUS) == 0) break;
                    continue;
                }
                if(!interrupts(4)) elapse();
            }
            CHECK(!R.shared.service.xfer_left);
        }
        CHECK(status(token) == KUI_GD_COMPLETED && get(STATUS + 8) == total);
        CHECK(!memcmp(ram + OUTPUT - BEGIN, big, 0x20u) && ram[OUTPUT - BEGIN + 0x20u] == 0xa5);
        CHECK(!memcmp(view + offset, big + 0x20u, body));
        CHECK(view[offset - 1u] == 0x3c && view[offset + body] == 0x3c);
        for(uint32_t i = 0; i < sizeof(pvr); i += 4093u) CHECK(other[i] == 0x3c);
        CHECK(other[offset] == 0x3c && other[offset + body - 1u] == 0x3c);
        CHECK(!memcmp(ram + OUTPUT + 0x40u - BEGIN, big + 0x20u + body, 0x7e0u));
        CHECK(ram[OUTPUT - BEGIN + 0x40u + 0x7e0u] == 0xa5);
        CHECK(hw.pvr_irq_writes && hw.pvr_writes >= hw.pvr_irq_writes && !hw.virtual_writes);
        CHECK(!R.engine.spill_bytes);
    }
}
/* An ordinary DMA read whose destination is PVR memory. Midway's Greatest
 * Arcade Hits Volume 2 (US): 1,024 sectors at LBA 0x85041, straight to
 * 0x0433A600 (console, 24 Dec 2026; docs/wince-vram-stream.md). */
#define MIDWAY_LBA 0x85041u
#define MIDWAY_SECTORS 0x400u
#define MIDWAY_DESTINATION 0x0433a600u
#define MIDWAY_CARD 3000u /* that track's file on the model card */
#define MIDWAY_BLOCKS (((MIDWAY_SECTORS + 3u) * 2352u + 511u) / 512u)
static uint8_t midway_content(uint32_t lba, unsigned i) {
    return lba - MIDWAY_CARD < MIDWAY_BLOCKS ? source(3, (lba - MIDWAY_CARD) * 512u + i) : content(lba, i);
}
/* The fixture's last track, moved to the game's and long enough. */
static void midway_disc(void) {
    manifest.slots[3].track.start_lba = MIDWAY_LBA - 2u;
    manifest.slots[3].track.end_lba = MIDWAY_LBA + MIDWAY_SECTORS + 1u;
    CHECK(manifest.slots[3].track.extent_count == 1u);
    manifest.slots[kui_retail_track_first_extent(&manifest.slots[3].track)].extent =
        (struct kui_retail_extent){0, MIDWAY_CARD, MIDWAY_BLOCKS};
    manifest.card_sectors = card.blocks = R.shared.card.device.sd.blocks = 8192;
    manifest.partition_end = 8000;
    manifest.storage_transport = KUI_STORAGE_SCI;
    card_content = midway_content;
    CHECK(kui_retail_manifest_validate(&manifest) == KUI_GAME_OK);
}
#if KUI_RETAIL_CE_VRAM_READ
static void pvr_read(uint32_t lba, uint32_t sectors, uint32_t destination, uint32_t sector_bytes, bool irqs) {
    setup(irqs ? 48 : 2000, irqs);
    if(!irqs) hw.table[0] = hw.table[1] = 0; /* before CE's table is in use: calls alone deliver */
    const bool midway = lba >= MIDWAY_LBA;
    if(midway) midway_disc();
    mode(sector_bytes);
    memset(pvr, 0x3c, sizeof(pvr)); memset(pvr32, 0x3c, sizeof(pvr32));
    uint8_t *view = destination & 0x01000000u ? pvr32 : pvr;
    const uint8_t *other = view == pvr ? pvr32 : pvr;
    const uint32_t total = sectors * sector_bytes, offset = destination & 0x007fffffu;
    const unsigned drive = ev.drive;
    int32_t token = request(KUI_GD_DMAREAD, lba, sectors, destination);
    CHECK(R.engine.piece_physical && R.engine.piece_bytes == total);
    CHECK(finish(token, irqs ? 12 : 0) == KUI_GD_COMPLETED && get(STATUS + 8) == total);
    /* One drive interrupt at completion, as for a read into RAM; no
     * transfer was submitted, so no DMA end. */
    if(irqs) CHECK(ev.drive == drive + 1u);
    CHECK(!ev.dma_end && !R.engine.spill_bytes);
    CHECK(R.shared.service.position_lba == lba + sectors - 1u);
    const uint32_t track = midway ? 3u : 2u, first = midway ? lba - (MIDWAY_LBA - 2u) : lba - 45000u;
    const uint32_t header = sector_bytes == 2048u ? 16u : 0u;
    for(uint32_t n = 0; n < sectors; ++n)
        for(uint32_t i = 0; i < sector_bytes; ++i)
            if(view[offset + n * sector_bytes + i] != source(track, (first + n) * 2352u + header + i))
                CHECK(!"PVR read delivered a wrong byte");
    /* Both views whole: the read's bytes and nothing else. */
    for(uint32_t i = 0; i < sizeof(pvr); ++i)
        if(other[i] != 0x3c || ((i < offset || i >= offset + total) && view[i] != 0x3c))
            CHECK(!"PVR read wrote outside its destination");
    CHECK(hw.pvr_writes && !hw.virtual_writes && !hw.writes);
    CHECK(irqs ? hw.pvr_irq_writes > hw.pvr_writes / 2u : !hw.pvr_irq_writes);
}
static void test_vram_reads(void) {
    pvr_read(MIDWAY_LBA, MIDWAY_SECTORS, MIDWAY_DESTINATION, 2048, true);
    pvr_read(MIDWAY_LBA, MIDWAY_SECTORS, MIDWAY_DESTINATION, 2048, false);
    pvr_read(45000, 257, 0x05000000u, 2048, true);
    pvr_read(45010, 1, 0x047ff800u, 2048, true);   /* to the window's end */
    pvr_read(45003, 9, 0x8433a620u, 2048, true); pvr_read(45003, 9, 0xa533a620u, 2048, true);
    pvr_read(45290, 6, MIDWAY_DESTINATION, 2352, true);
    /* Refused before anything is read: across a window's end, the holes, an
     * unaligned address, CE's P3 or U0-like addresses. */
    static const struct { uint32_t address, sectors; } refused[] = {
        {0x047ff800u, 2}, {0x057ff820u, 1}, {0x04800000u, 1}, {0x05800000u, 1}, {0x06000000u, 1},
        {0x10000000u, 1}, {0x0433a610u, 1}, {0xc433a600u, 1}, {0x2433a600u, 1}};
    setup(48, true);
    mode(2048);
    for(unsigned k = 0; k < sizeof(refused) / sizeof(refused[0]); ++k) {
        put(PARAM, 45150); put(PARAM + 4, refused[k].sectors); put(PARAM + 8, refused[k].address); put(PARAM + 12, 0);
        CHECK(gd(KUI_GD_REQUEST, KUI_GD_DMAREAD, PARAM) == 0 && !R.shared.service.pending);
        CHECK(!kui_sci_stream_busy() && !R.engine.active);
    }
    CHECK(!hw.pvr_writes && !hw.writes && !hw.virtual_writes);
    /* Aborted or reset in the middle: not one more byte of video memory,
     * and the next read is unaffected. */
    for(unsigned how = 0; how < 3; ++how) {
        setup(2000, true);
        mode(2048);
        int32_t token = request(KUI_GD_DMAREAD, 45000, 30, MIDWAY_DESTINATION);
        (void)interrupts(5);
        CHECK(hw.pvr_writes && R.shared.service.pending);
        if(how == 0) CHECK(gd(KUI_GD_ABORT, (uint32_t)token, 0) == 0);
        else if(how == 1) CHECK(gd(KUI_GD_INIT, 0, 0) == 0);
        else CHECK(gd(KUI_GD_RESET, 0, 0) == 0);
        hw.frozen = true;
        (void)interrupts(50);
        for(unsigned i = 0; i < 10; ++i) {(void)gd(KUI_GD_EXEC, 0, 0); (void)status(token);}
        CHECK(!kui_sci_stream_busy() && hw.iprb == 0x5a0f && !R.engine.piece_set);
        hw.frozen = false;
        token = request(KUI_GD_DMAREAD, 45030, 6, OUTPUT & 0x1fffffffu);
        CHECK(finish(token, 12) == KUI_GD_COMPLETED);
        reference_read(45030, 6);
        CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 6u * 2048u));
    }
    /* A PIO read's 0x04... stays CE's virtual address, never video memory. */
    setup(48, true);
    mode(2048);
    put(PARAM, 45150); put(PARAM + 4, 1); put(PARAM + 8, VBASE); put(PARAM + 12, 0);
    int32_t token = gd(KUI_GD_REQUEST, KUI_GD_PIOREAD, PARAM);
    CHECK(token > 0 && !R.engine.piece_physical && finish(token, 3) == KUI_GD_COMPLETED);
    CHECK(hw.virtual_writes && !hw.pvr_writes);
}
#else
/* Without KUI_RETAIL_CE_VRAM_READ the background reader refuses it and
 * reads nothing. */
static void test_vram_reads(void) {
    setup(48, true);
    midway_disc();
    mode(2048);
    static const uint32_t destinations[] = {MIDWAY_DESTINATION, 0x0533a600u, 0x8433a600u, 0xa433a600u};
    for(unsigned k = 0; k < sizeof(destinations) / sizeof(destinations[0]); ++k) {
        put(PARAM, MIDWAY_LBA + 150u); put(PARAM + 4, MIDWAY_SECTORS); put(PARAM + 8, destinations[k]); put(PARAM + 12, 0);
        CHECK(gd(KUI_GD_REQUEST, KUI_GD_DMAREAD, PARAM) == 0 && !R.shared.service.pending);
        CHECK(!kui_sci_stream_busy() && !R.engine.active && !hw.pvr_writes);
    }
}
#endif
#endif

/* ---- PIO streams: CE's driver's own (virtual) buffer, through read_part ---- */
static void test_pio_stream(void) {
    static const uint32_t sizes[7] = {2, 4096, 1000, 512, 2048, 66, 4094};
    setup(48, true);
    mode(2048);
    const struct kui_retail_async_stats *st = &R.engine.stats;
    uint32_t lba = 45020, count = 30, total = count * 2048u, done = 0, dest = VBASE;
    int32_t token = request(KUI_RETAIL_GD_PIOREAD_STREAM, lba, count, 0);
    reference_read(lba, count);
    CHECK(gd(KUI_GD_PIO_CALLBACK, 0x8c0f0000u, 0x1234u) == 0);
    unsigned calls = 0;
    for(unsigned i = 0; done < total; ++i) {
        /* CE may run long enough between pieces to fill the ring. The
         * pending virtual buffer is never touched by those interrupts. */
        (void)interrupts(32 + i % 3u);
        CHECK(gd(KUI_GD_PIO_CHECK, (uint32_t)token, STATUS) == 0);
        uint32_t offered = get(STATUS), bytes = sizes[i % 7u];
        CHECK(offered == (total - done < 4096u ? total - done : 4096u));
        if(bytes > offered) bytes = offered;
        put(PIECE, dest); put(PIECE + 4, bytes);
        CHECK(gd(KUI_GD_PIO_TRANSFER, (uint32_t)token, PIECE) == 0);
        ++calls;
        CHECK(!memcmp(vram + (dest - VBASE), expected + done, bytes));
        CHECK(R.shared.service.callback_due);
        (void)gd(KUI_GD_EXEC, 0, 0);
        R.shared.service.callback_due = 0; /* the resident made the callback */
        done += bytes; dest += bytes;
        CHECK(R.engine.pio_calls == calls && R.engine.pio_bytes == done);
    }
    CHECK(status(token) == KUI_GD_COMPLETED && vram[dest - VBASE] == 0xa5);
    CHECK(!hw.writes && st->call_blocks && !R.engine.spill_bytes && !R.engine.piece_set);
}

/* ---- Cancelling, failing, CE changing its table ---- */
static void test_abort_writes_nothing_more(void) {
    static const uint32_t sizes[7] = {4096, 4096, 4096, 4096, 4096, 4096, 4096};
    for(unsigned how = 0; how < 3; ++how) {
        setup(2000, true);
        mode(2048);
        int32_t token = request(KUI_RETAIL_GD_DMAREAD_STREAM, 45000, 30, 0);
        put(PIECE, OUTPUT & 0x1fffffffu); put(PIECE + 4, 0x8000u);
        CHECK(gd(KUI_GD_DMA_TRANSFER, (uint32_t)token, PIECE) == 0);
        (void)interrupts(5);
        if(how == 0) CHECK(gd(KUI_GD_ABORT, (uint32_t)token, 0) == 0);
        else if(how == 1) CHECK(gd(KUI_GD_INIT, 0, 0) == 0);
        else CHECK(gd(KUI_GD_RESET, 0, 0) == 0);
        hw.frozen = true;
        (void)interrupts(50);
        for(unsigned i = 0; i < 10; ++i) {(void)gd(KUI_GD_EXEC, 0, 0); (void)status(token);}
        CHECK(!kui_sci_stream_busy() && hw.iprb == 0x5a0f);
        CHECK(!R.engine.spill_bytes && !R.engine.piece_set);
        hw.frozen = false;
        dma_stream(45040, 9, sizes, 3);
    }
}
static void test_abort_discards_prefetch(void) {
    for(unsigned how = 0; how < 3; ++how) {
        setup(2000, true);
        mode(2048);
        int32_t token = request(KUI_RETAIL_GD_DMAREAD_STREAM, 45000, 12, 0);
        CHECK(interrupts(64) && R.engine.spill_bytes > 512u);
        CHECK(!hw.writes && !R.shared.service.completed_bytes);
        if(how == 0) CHECK(gd(KUI_GD_ABORT, (uint32_t)token, 0) == 0);
        else if(how == 1) CHECK(gd(KUI_GD_INIT, 0, 0) == 0);
        else CHECK(gd(KUI_GD_RESET, 0, 0) == 0);
        hw.frozen = true;
        (void)interrupts(64);
        (void)gd(KUI_GD_EXEC, 0, 0);
        CHECK(!R.engine.spill_bytes && !R.engine.piece_set && !kui_sci_stream_busy());
        untouched(ram + OUTPUT - BEGIN, 2048u);
        hw.frozen = false;
        CHECK(status(token) == (how == 0 ? KUI_GD_FAILED : KUI_GD_NOT_FOUND));
        /* Different source data makes a stale queue visible. */
        token = request(KUI_GD_DMAREAD, 45100, 3, OUTPUT);
        CHECK(finish(token, 8) == KUI_GD_COMPLETED);
        reference_read(45100, 3);
        CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 3u * 2048u));
        CHECK(ram[OUTPUT - BEGIN + 3u * 2048u] == 0xa5);
    }
}
static void test_prefetch_crc_failure(void) {
    setup(2000, true);
    mode(2048);
    /* Two valid card blocks precede a persistent corrupt one. The valid
     * prefix may be staged, but none of the failing block reaches the
     * queue or a virtual destination. IRQ-only retries must wake CE with
     * failure, even when the retry path uses programmed transfers. */
    card.corrupt_lba = manifest.slots[6].extent.card_lba + 2u;
    card.corrupt_count = 1000u;
    int32_t token = request(KUI_GD_PIOREAD, 45000, 4, VBASE);
    for(unsigned i = 0; i < 64u && R.shared.service.pending; ++i) (void)interrupts(8);
    CHECK(!R.shared.service.pending && R.shared.service.error == KUI_GD_ERROR_IO);
    CHECK(kui_sci_stream_stats()->crc_errors && ev.drive);
    CHECK(!hw.virtual_writes && !hw.writes);
    CHECK(R.engine.spill_bytes == 1008u);
    reference_read(45000, 4);
    for(uint32_t i = 0; i < R.engine.spill_bytes; ++i)
        CHECK(R.spill[(R.engine.spill_from + i) & (KUI_RETAIL_ASYNC_SPILL_BYTES - 1u)] == expected[i]);
    untouched(vram, 4u * 2048u);
    CHECK(status(token) == KUI_GD_FAILED && get(STATUS + 4) == KUI_GD_ERROR_IO);
    untouched(vram, 4u * 2048u);
    CHECK(!R.engine.spill_bytes && !R.engine.piece_set);
}
static void test_pio_prefetch_crc_failure(void) {
    setup(2000, true);
    mode(2048);
    card.corrupt_lba = manifest.slots[6].extent.card_lba + 2u;
    card.corrupt_count = 1000u;
    int32_t token = request(KUI_RETAIL_GD_PIOREAD_STREAM, 45000, 4, 0);
    /* No destination exists yet: a terminal prefetch error itself must
     * wake the driver and publish failure, without needing PIO_TRANSFER. */
    for(unsigned i = 0; i < 64u && !R.engine.failed; ++i) (void)interrupts(8);
    CHECK(R.engine.failed == KUI_GD_ERROR_IO && ev.drive);
    CHECK(!R.shared.service.pending && R.shared.service.error == KUI_GD_ERROR_IO);
    CHECK(!R.shared.service.callback_due); /* No PIO_TRANSFER was submitted. */
    CHECK(!hw.virtual_writes && !hw.writes && !R.shared.service.completed_bytes);
    CHECK(status(token) == KUI_GD_FAILED && get(STATUS + 4) == KUI_GD_ERROR_IO);
    CHECK(!R.engine.spill_bytes && !R.engine.piece_set);
}
static void test_token_slices(void) {
    setup(2000, true); mode(2048);
    const uint32_t slice = KUI_SCI_STREAM_TOKEN_SLICE;
    card.nac_first = 3u * slice + 7u;
    int32_t token = request(KUI_RETAIL_GD_DMAREAD_STREAM, 45000, 3, 0);
    CHECK(card.frame == slice && card.cmd18 == 1u && !card.cmd12);
    CHECK(kui_sci_stream_token_pending() && !kui_sci_stream_busy());
    CHECK(!R.engine.retries && !R.shared.stream.stats.token_errors);
    unsigned drive = ev.drive, dma_end = ev.dma_end;
    put(PIECE, OUTPUT & 0x1fffffffu); put(PIECE + 4, 3u * 2048u);
    CHECK(gd(KUI_GD_DMA_TRANSFER, (uint32_t)token, PIECE) == 0);
    /* Its before and after hooks share one allowance, despite the new
     * physical piece. No SCI reception exists to provide a later IRQ. */
    CHECK(card.frame == 2u * slice && !kui_sci_stream_busy());
    CHECK(ev.drive > drive && ev.dma_end > dma_end && !level_up());
    CHECK(!R.engine.retries && !R.shared.service.completed_bytes);
    untouched(ram + OUTPUT - BEGIN, 3u * 2048u);
    CHECK(status(token) == KUI_RETAIL_GD_STREAMING && card.frame == 3u * slice);
    CHECK(status(token) == KUI_RETAIL_GD_STREAMING && kui_sci_stream_busy());
    CHECK(!kui_sci_stream_token_pending() && card.cmd18 == 1u && !card.cmd12);
    CHECK(!R.engine.retries && !R.shared.stream.stats.token_errors);
    CHECK(interrupts(64));
    CHECK(status(token) == KUI_GD_COMPLETED);
    reference_read(45000, 3);
    CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 3u * 2048u));

    /* The IRQ finishes one block, preserves it while its successor's
     * token pauses, then wakes CE to continue without a fresh CMD18. */
    setup(2000, true); mode(2048); card.nac = 3u * slice;
    token = request(KUI_GD_DMAREAD, 45000, 3, OUTPUT);
    unsigned before = bus_bytes; drive = ev.drive;
    arrived_irq();
    CHECK(bus_bytes - before == slice && kui_sci_stream_token_pending());
    CHECK(!kui_sci_stream_busy() && !level_up() && ev.drive > drive);
    CHECK(R.engine.piece_filled && !R.engine.retries && card.cmd18 == 1u);
    CHECK(finish(token, 8) == KUI_GD_COMPLETED);
    reference_read(45000, 3);
    CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 3u * 2048u));

    /* A synchronous PIO transfer must still return all requested bytes,
     * even when the pending token needs more than one normal allowance. */
    setup(2000, true); mode(2048); card.nac_first = 4u * slice;
    token = request(KUI_RETAIL_GD_PIOREAD_STREAM, 45000, 2, 0);
    CHECK(kui_sci_stream_token_pending());
    put(PIECE, VBASE); put(PIECE + 4, 4096u);
    CHECK(gd(KUI_GD_PIO_TRANSFER, (uint32_t)token, PIECE) == 0);
    CHECK(!R.shared.service.error && R.shared.service.completed_bytes == 4096u);
    reference_read(45000, 2);
    CHECK(!memcmp(vram, expected, 4096u) && vram[4096] == 0xa5);
}
static void test_token_pause_abort(void) {
    static const uint32_t stop[] = {KUI_GD_ABORT, KUI_GD_INIT, KUI_GD_RESET};
    for(unsigned i = 0; i < 3u; ++i) {
        setup(2000, true); mode(2048); card.nac_first = 4u * KUI_SCI_STREAM_TOKEN_SLICE;
        int32_t token = request(KUI_GD_DMAREAD, 45000, 3, OUTPUT);
        CHECK(kui_sci_stream_token_pending());
        CHECK(gd(stop[i], (uint32_t)token, 0) == 0);
        CHECK(!R.engine.active && !kui_sci_stream_busy());
        hw.frozen = true;
        (void)gd(KUI_GD_EXEC, 0, 0);
        untouched(ram + OUTPUT - BEGIN, 3u * 2048u);
        hw.frozen = false;
        CHECK(status(token) == (i == 0 ? KUI_GD_FAILED : KUI_GD_NOT_FOUND));
        card.nac_first = 30;
        token = request(KUI_GD_DMAREAD, 45100, 1, OUTPUT);
        CHECK(card.cmd12 == 1u && card.cmd18 == 2u);
        CHECK(finish(token, 8) == KUI_GD_COMPLETED);
        reference_read(45100, 1);
        CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 2048u));
    }
}
static void test_polled_irq_yields(void) {
    setup(2000, true);
    mode(2048);
    int32_t token = request(KUI_GD_DMAREAD, 45000, 8, OUTPUT);
    /* Complete the current DMA, then make DMA unavailable before its IRQ
     * starts the next block. The ISR's programmed fallback must not run
     * through this whole physical destination with interrupts blocked. */
    elapse();
    CHECK(kui_sci_stream_test_read(CHCR, 4) & 2u);
    m.dmaor &= ~1u;
    unsigned before = R.engine.stats.irq_blocks, drive = ev.drive;
    hw.in_irq = true;
    CHECK(kui_retail_async_irq() == 0);
    hw.in_irq = false;
    take_events();
    CHECK(R.engine.stats.irq_blocks - before <= 2u);
    CHECK(kui_sci_stream_stats()->polled && !kui_sci_stream_busy());
    CHECK(R.engine.polled_irq_max == kui_sci_stream_stats()->polled);
    CHECK(!R.engine.polled_call_max);
    CHECK(R.shared.service.pending && ev.drive > drive);
    uint32_t polled = kui_sci_stream_stats()->polled;
    int32_t state = status(token);
    CHECK(state == KUI_GD_PROCESSING || state == KUI_GD_COMPLETED);
    CHECK(R.engine.polled_call_max == kui_sci_stream_stats()->polled - polled);
    CHECK(R.engine.polled_call_max > 0u);
    uint32_t call_max = R.engine.polled_call_max, irq_max = R.engine.polled_irq_max;
    m.dmaor |= 1u;
    if(state != KUI_GD_COMPLETED) CHECK(finish(token, 8) == KUI_GD_COMPLETED);
    reference_read(45000, 8);
    CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 8u * 2048u));
    CHECK(ram[OUTPUT - BEGIN + 8u * 2048u] == 0xa5);
    CHECK(R.engine.polled_call_max == call_max && R.engine.polled_irq_max == irq_max);
}
static void __attribute__((unused)) test_first_unrecovered_overrun(void) {
    setup(2000, true);
    mode(2048);
    int32_t token = request(KUI_GD_DMAREAD, 45000, 3, OUTPUT);
    uint32_t first = R.engine.cursor.block;
    unsigned dma = m.dma_starts;
    /* The lost CRC byte is outside the single-data-byte repair path. On
     * this first unrecovered overrun, reread this exact block by programmed
     * transfers, then yield without exposing its still-unchecked bytes. */
    m.overrun_after = 512u;
    arrived_irq();
    const struct kui_sci_stream_stats *ss = kui_sci_stream_stats();
    CHECK(ss->overruns == 1u && !ss->repaired && ss->polled == 1u);
    CHECK(R.engine.polled_irq_max == 1u && !R.engine.polled_call_max);
    CHECK(R.engine.retries == 1u && R.engine.early_polled);
    CHECK(R.engine.cursor.block == first && kui_sci_stream_ready(first));
    CHECK(m.dma_starts == dma && !kui_sci_stream_busy());
    CHECK(R.shared.service.pending && !R.shared.service.completed_bytes && !R.engine.piece_filled);
    CHECK(ev.drive);
    untouched(ram + OUTPUT - BEGIN, 3u * 2048u);
    /* Taking that CRC-checked block resumes normal DMA at its successor. */
    CHECK(status(token) == KUI_GD_PROCESSING);
    CHECK(!R.engine.early_polled && !R.engine.retries);
    CHECK(m.dma_starts == dma + 1u && kui_sci_stream_busy());
    CHECK(R.engine.cursor.block == first + 1u && ss->polled == 1u);
    CHECK(!R.shared.service.completed_bytes && R.engine.piece_filled == 496u);
    reference_read(45000, 3);
    CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 496u));
    untouched(ram + OUTPUT - BEGIN + 496u, 3u * 2048u - 496u);
    CHECK(finish(token, 5) == KUI_GD_COMPLETED && ss->polled == 1u);
    CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 3u * 2048u));
    CHECK(ram[OUTPUT - BEGIN + 3u * 2048u] == 0xa5);
}
#if KUI_CE_SCI_SLOW_AFTER_OVERRUN
/* The policy under test: a first unrecovered overrun at 12.5 MHz is
 * refetched by DMA at 6.25 MHz, not by programmed transfers; a second one,
 * at 6.25 MHz, keeps the existing programmed refetch. Payload stays exact. */
static void test_first_unrecovered_overrun_slow(void) {
    for(unsigned twice = 0; twice < 2; ++twice) {
        setup(2000, true);
        mode(2048);
        int32_t token = request(KUI_GD_DMAREAD, 45000, 3, OUTPUT);
        uint32_t first = R.engine.cursor.block;
        unsigned dma = m.dma_starts;
        const struct kui_sci_stream_stats *ss = kui_sci_stream_stats();
        const struct kui_sci_stream_stats before = *ss;
        m.overrun_after = 512u; /* the second CRC byte held off */
        m.overrun_again = twice ? 512u : 0u;
        arrived_irq();
        CHECK(ss->overruns - before.overruns == 1u && ss->polled == before.polled);
        CHECK(R.engine.retries == 1u && !R.engine.early_polled);
        CHECK(R.engine.cursor.block == first && kui_sci_stream_busy());
        CHECK(m.dma_starts == dma + 1u && m.rx_brr == 1u);
        untouched(ram + OUTPUT - BEGIN, 3u * 2048u);
        arrived_irq();
        if(twice) {
            /* The 6.25 MHz refetch overran too: back to 12.5 MHz, and the
             * block is refetched by programmed transfers. */
            CHECK(ss->slow_overruns - before.slow_overruns == 1u);
            CHECK(R.engine.early_polled && !kui_sci_stream_slow_pending());
        } else {
            CHECK(ss->slow_blocks - before.slow_blocks >= 1u && ss->polled == before.polled);
        }
        CHECK(finish(token, 5) == KUI_GD_COMPLETED);
        CHECK(ss->polled - before.polled == twice);
        reference_read(45000, 3);
        CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 3u * 2048u));
        CHECK(ram[OUTPUT - BEGIN + 3u * 2048u] == 0xa5);
        CHECK(m.brr == 0 && !kui_sci_stream_busy());
    }
}
#endif
static void test_deferred_repair_stays_dma(void) {
    setup(2000, true);
    mode(2048);
    int32_t token = request(KUI_GD_DMAREAD, 45000, 3, OUTPUT);
    uint32_t first = R.engine.cursor.block;
    unsigned dma = m.dma_starts;
    m.overrun_after = 100u; /* A repairable data-byte loss. */
    arrived_irq();
    const struct kui_sci_stream_stats *ss = kui_sci_stream_stats();
#if KUI_SCI3
    /* SCI3 does not resume the damaged block, whose take the old engine
     * always refused: its interrupt already refetches it at 6.25 MHz. */
    CHECK(ss->overruns == 1u && !ss->repaired && !ss->deferred);
    CHECK(R.engine.retries == 1u && !R.engine.early_polled && !ss->polled);
    CHECK(R.engine.cursor.block == first && m.dma_starts == dma + 1u && m.rx_brr == 1u);
    CHECK(!R.engine.piece_filled && R.shared.service.pending && kui_sci_stream_busy());
    untouched(ram + OUTPUT - BEGIN, 3u * 2048u);
    CHECK(finish(token, 5) == KUI_GD_COMPLETED && !ss->polled && !ss->crc_errors);
    reference_read(45000, 3);
    CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 3u * 2048u));
    return;
#endif
    CHECK(ss->repaired == 1u && ss->deferred == 1u && !ss->overruns);
    CHECK(!R.engine.early_polled && !R.engine.retries && !ss->polled);
    CHECK(R.engine.cursor.block == first && m.dma_starts == dma);
    CHECK(!R.engine.piece_filled && R.shared.service.pending);
    CHECK(status(token) == KUI_GD_PROCESSING && kui_sci_stream_busy());
    CHECK(m.dma_starts == dma + 1u && !R.engine.early_polled && !ss->polled);
    CHECK(finish(token, 5) == KUI_GD_COMPLETED && !ss->polled);
    reference_read(45000, 3);
    CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 3u * 2048u));
}
static void test_other_errors_keep_retry_threshold(void) {
    for(unsigned failures = 1; failures <= 2; ++failures) {
        setup(2000, true);
        mode(2048);
        card.bad_token_lba = manifest.slots[6].extent.card_lba;
        card.bad_token_count = failures;
        int32_t token = request(KUI_GD_DMAREAD, 45000, 3, OUTPUT);
        CHECK(!R.engine.early_polled && kui_sci_stream_stats()->token_errors == failures);
        CHECK(kui_sci_stream_stats()->polled == failures - 1u);
        CHECK(finish(token, 5) == KUI_GD_COMPLETED);
        reference_read(45000, 3);
        CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 3u * 2048u));
    }
    setup(2000, true);
    mode(2048);
    card.corrupt_lba = manifest.slots[6].extent.card_lba;
    card.corrupt_count = 2u;
    int32_t token = request(KUI_GD_DMAREAD, 45000, 3, OUTPUT);
    const struct kui_sci_stream_stats *ss = kui_sci_stream_stats();
    bool saw_first = false;
    for(unsigned i = 0; i < 64u && R.shared.service.pending; ++i) {
        if(kui_sci_stream_busy()) arrived_irq();
        else (void)status(token);
        CHECK(!R.engine.early_polled);
        if(ss->crc_errors == 1u) {saw_first = true; CHECK(!ss->polled);}
        if(ss->polled) CHECK(ss->crc_errors == 2u);
    }
    CHECK(saw_first && ss->crc_errors == 2u && ss->polled == 1u);
    CHECK(finish(token, 5) == KUI_GD_COMPLETED);
    reference_read(45000, 3);
    CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 3u * 2048u));
}
static void test_failures_complete_the_request(void) {
    /* A block that never passes its CRC fails the read: the drive's
     * interrupt tells CE's driver, and CHECK reports the error. */
    setup(2000, true);
    mode(2048);
    card.corrupt_lba = manifest.slots[4 + 2].extent.card_lba + 3; card.corrupt_count = 1000;
    unsigned drive = ev.drive;
    int32_t token = request(KUI_GD_DMAREAD, 45000, 20, OUTPUT);
    CHECK(finish(token, 3) == KUI_GD_FAILED && get(STATUS + 4) == KUI_GD_ERROR_IO);
    CHECK(R.engine.retries == 9u && kui_sci_stream_stats()->crc_errors == 9u);
    CHECK(ev.drive > drive);
    card.corrupt_count = 0;
    /* A stream's too: its transfer ends with the error. */
    setup(2000, true);
    mode(2048);
    card.corrupt_lba = manifest.slots[4 + 2].extent.card_lba + 3; card.corrupt_count = 1000;
    token = request(KUI_RETAIL_GD_DMAREAD_STREAM, 45000, 20, 0);
    put(PIECE, OUTPUT & 0x1fffffffu); put(PIECE + 4, 20u * 2048u);
    CHECK(gd(KUI_GD_DMA_TRANSFER, (uint32_t)token, PIECE) == 0);
    for(unsigned round = 0; round < 1000u && R.shared.service.pending; ++round) {
        (void)interrupts(2);
        (void)gd(KUI_GD_DMA_CHECK, (uint32_t)token, STATUS);
    }
    CHECK(!R.shared.service.pending && status(token) == KUI_GD_FAILED);
    card.corrupt_count = 0;
    /* A PIO stream piece that does not continue the stream is refused. */
    setup(2000, true);
    mode(2048);
    token = request(KUI_RETAIL_GD_PIOREAD_STREAM, 45000, 4, 0);
    ++R.engine.token;
    CHECK(kui_retail_async_read_part(NULL, 45000, 2048, 512, 512, vram) == -1);
    CHECK(!R.engine.pio_calls && !R.engine.pio_bytes);
    --R.engine.token;
    CHECK(kui_retail_async_read_part(NULL, 45000, 2048, 512, 512, vram) == -1);
    CHECK(R.engine.pio_calls == 1u && R.engine.pio_bytes == 512u);
}
static void test_table_replaced(void) {
    /* CE puts its own handlers back mid-read: the next call drops the
     * SCI's level, and calls finish the read. */
    setup(2000, true);
    mode(2048);
    int32_t token = request(KUI_GD_DMAREAD, 45000, 40, OUTPUT);
    CHECK(level_up() && interrupts(5) == 5);
    hw.table[0] = hw.table[1] = CE_DEFAULT + 0x40u;
    hw.mmucr = 0; /* and reports its MMU off: nothing is installed again */
    CHECK(status(token) == KUI_GD_PROCESSING);
    CHECK(!R.engine.isr && hw.iprb == 0x5a0f && hw.table[0] == CE_DEFAULT + 0x40u);
    CHECK(finish(token, 0) == KUI_GD_COMPLETED);
    reference_read(45000, 40);
    CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 40u * 2048u));
}
static void test_level_dropped_in_a_call(void) {
    /* kui_retail_ce_isr reached inside a GD call (CE unmasked in an
     * exception path) only drops the SCI's level; the call raises it again
     * and the read goes on by interrupt. */
    setup(2000, true);
    mode(2048);
    int32_t token = request(KUI_GD_DMAREAD, 45000, 30, OUTPUT);
    CHECK(level_up() && interrupts(3) == 3);
    hw.iprb &= (uint16_t)~0x00f0u;
    CHECK(interrupts(3) == 0);
    CHECK(status(token) == KUI_GD_PROCESSING && level_up() && R.engine.stats.hooks == 1);
    CHECK(finish(token, 4) == KUI_GD_COMPLETED);
    CHECK(hw.iprb == 0x5a0f);
    reference_read(45000, 30);
    CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 30u * 2048u));
}
static void test_stress(void) {
    setup(48, true);
    srand(9191);
    const struct kui_retail_async_stats *st = &R.engine.stats;
    for(unsigned round = 0; round < 200; ++round) {
        uint32_t count = 1u + (uint32_t)rand() % 24u;
        uint32_t lba = 45000u + (uint32_t)rand() % (300u - count);
        int fault = rand() % 6;
        if(fault == 0) {card.corrupt_lba = 100u + (uint32_t)rand() % 1800u; card.corrupt_count = 1;}
        if(fault == 1) {m.overrun_after = 1u + (unsigned)rand() % 512u; m.in_flight = rand() % 2;}
        if(fault == 2) m.chcr = 1;
        card.nac = 1u + (unsigned)rand() % 3u;
        uint32_t sizes[7];
        for(unsigned i = 0; i < 7; ++i) sizes[i] = 32u * (1u + (uint32_t)rand() % 300u);
        int kind = rand() % 3;
        /* CE's DMA thread only waits: its interrupts must arrive. */
        if(kind == 0) dma_stream(lba, count, sizes, 1u + (unsigned)rand() % 5u);
        else {
            memset(ram + (OUTPUT - BEGIN), 0xa5, 64u * 2352u);
            int32_t token = request(kind == 1 ? KUI_GD_DMAREAD : KUI_GD_PIOREAD, lba, count, OUTPUT);
            CHECK(finish(token, (unsigned)rand() % 6u) == KUI_GD_COMPLETED);
            reference_read(lba, count);
            CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, count * 2048u));
        }
        m.chcr = 0; m.overrun_after = 0; card.corrupt_count = 0; m.in_flight = false;
    }
    const struct kui_sci_stream_stats *ss = kui_sci_stream_stats();
    printf("stress CE: irq %u call %u waits %u hooks %u | dma %u polled %u repaired %u deferred %u\n",
        st->irq_blocks, st->call_blocks, st->waits, st->hooks, ss->blocks, ss->polled,
        ss->repaired, ss->deferred);
    CHECK(st->irq_blocks > st->call_blocks && (ss->repaired || (KUI_SCI3 && ss->overruns)));
}

static void test_cooked_reads(void) {
    cooked_fixture = true;
    setup(48, true);
    mode(2048);
    int32_t token = request(KUI_GD_DMAREAD, 45298, 4, OUTPUT);
    CHECK(finish(token, 5) == KUI_GD_COMPLETED);
    reference_read(45298, 4); /* Cooked to raw data transition. */
    CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 4u * 2048u));
    static const uint32_t sizes[7] = {32, 4096, 2080, 96, 8192, 512, 1600};
    dma_stream(45000, 40, sizes, 4); /* Page pieces and mid-sector spill. */
    mode(2352);
    unsigned blocks = kui_sci_stream_stats()->blocks;
    put(PARAM, 45150); put(PARAM + 4, 1); put(PARAM + 8, OUTPUT); put(PARAM + 12, 0);
    CHECK(gd(KUI_GD_REQUEST, KUI_GD_DMAREAD, PARAM) == 0);
    CHECK(kui_sci_stream_stats()->blocks == blocks);
    token = request(KUI_GD_DMAREAD, 3, 2, OUTPUT);
    CHECK(finish(token, 5) == KUI_GD_COMPLETED);
    reference_read(3, 2);
    CHECK(!memcmp(ram + OUTPUT - BEGIN, expected, 2u * 2352u));
    test_virtual_pio_read();
    test_pio_stream();
    test_abort_writes_nothing_more();
    test_stress();
    cooked_fixture = false;
}
#if KUI_CE_FILM
/* ---- Movies from RAM (docs/wince-ram-movie-test.md) ---- */
static uint32_t card_blocks(void) { return R.engine.stats.irq_blocks + R.engine.stats.call_blocks; }
/* CE's driver at its strictest: one EXEC and CHECK after the request, then
 * nothing until the drive's interrupt. A wake that is missing fails here. */
static int32_t driver_waits(int32_t token) {
    for(unsigned round = 0; round < 100000u; ++round) {
        unsigned woken = ev.drive;
        (void)gd(KUI_GD_EXEC, 0, 0);
        int32_t s = status(token);
        if(s != KUI_GD_PROCESSING) return s;
        for(unsigned i = 0; ev.drive == woken; ++i) CHECK(i < 100000u && interrupts(1) == 1u);
    }
    CHECK(!"read never finished");
    return -1;
}
static const uint32_t film_ends[KUI_CE_FILM_MOVIES + 1u] = KUI_CE_FILM_AT;
/* The movie in RAM is the disc's, and nothing lies past it. */
static void film_checked(void) {
    const uint32_t first = R.engine.film_first;
    unsigned i = 0;
    while(i < KUI_CE_FILM_MOVIES && film_ends[i] != first) ++i;
    CHECK(i < KUI_CE_FILM_MOVIES);
    for(uint32_t lba = first, n; lba < film_ends[i + 1u]; lba += n) {
        n = film_ends[i + 1u] - lba;
        if(n > KUI_RETAIL_IMAGE_MAX_SECTORS) n = KUI_RETAIL_IMAGE_MAX_SECTORS;
        reference_read(lba, n);
        CHECK(!memcmp(film + (lba - first) * 2048u, expected, n * 2048u));
    }
}
static void film_setup(unsigned take_max) {
    setup(take_max, true);
    mode(2048);
    film_on = true;
    memset(film, 0x5a, sizeof(film));
}
/* One read by the strict driver. from_ram: no card block may move. */
static void film_read(uint32_t command, uint32_t lba, uint32_t count, uint32_t dest, bool from_ram) {
    const bool virtual = dest < OUTPUT && dest >= VBASE;
    uint8_t *out = virtual ? vram + (dest - VBASE) : ram + (OUTPUT - BEGIN);
    memset(out, 0xa5, count * 2048u + 1u);
    uint32_t blocks = card_blocks(), first = R.engine.film_first;
    int32_t token = request(command, lba, count, dest);
    if(from_ram) {untouched(out, count * 2048u); CHECK(R.engine.film_serve && !R.engine.film_fill);}
    CHECK(driver_waits(token) == KUI_GD_COMPLETED && get(STATUS + 8) == count * 2048u);
    if(from_ram) CHECK(card_blocks() == blocks && R.engine.film_first == first);
    CHECK(!kui_sci_stream_busy() && hw.iprb == 0x5a0f && !R.engine.spill_bytes);
    reference_read(lba, count);
    CHECK(!memcmp(out, expected, count * 2048u) && out[count * 2048u] == 0xa5);
}
static void test_film_loads_first(void) {
    /* The first read of a movie: the game's buffer stays as it was until
     * the whole movie is in RAM, brought by the interrupt; then every read
     * of the movie, in any order and size, moves no card block. */
    for(unsigned scattered = 0; scattered < 2u; ++scattered) {
        film_setup(scattered ? 48 : 2000);
        int32_t token = request(KUI_GD_DMAREAD, 45000, 32, OUTPUT & 0x1fffffffu);
        CHECK(R.engine.film_fill && R.engine.film_serve);
        while(R.engine.film_fill) {
            untouched(ram + (OUTPUT - BEGIN), 33u * 2048u);
            CHECK(status(token) == KUI_GD_PROCESSING && !get(STATUS + 8));
            CHECK(interrupts(1) == 1u);
        }
        CHECK(R.engine.stats.irq_blocks * 10u > card_blocks() * 9u && !R.engine.stats.waits);
        CHECK(R.engine.film_first == 45000u);
        film_checked();
        CHECK(driver_waits(token) == KUI_GD_COMPLETED);
        reference_read(45000, 32);
        CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 32u * 2048u) && ram[OUTPUT - BEGIN + 65536u] == 0xa5);
        film_read(KUI_GD_DMAREAD, 45032, 8, OUTPUT, true);
        film_read(KUI_GD_PIOREAD, 45007, 1, OUTPUT, true);
        film_read(KUI_GD_PIOREAD, 45001, 20, VBASE + 0x800u, true); /* CE's own address space */
        film_read(KUI_GD_DMAREAD, 45000, 40, OUTPUT, true);
        /* The next movies take its place, the one-sector movie too. */
        film_read(KUI_GD_DMAREAD, 45060, 32, OUTPUT, false);
        CHECK(R.engine.film_first == 45040u); film_checked();
        film_read(KUI_GD_DMAREAD, 45129, 1, OUTPUT, true);
        film_read(KUI_GD_PIOREAD, 45130, 1, VBASE, false);
        film_read(KUI_GD_DMAREAD, 45190, 10, OUTPUT, false);
        film_checked();
        film_read(KUI_GD_DMAREAD, 45000, 32, OUTPUT, false);
        film_checked();
        CHECK(film[sizeof(film) - 1u] == 0x5a);
    }
}
static void test_film_slices(void) {
    /* A call copies at most eight sectors with interrupts masked, and each
     * call but the last has the driver woken for the next. */
    film_setup(2000);
    film_read(KUI_GD_DMAREAD, 45000, 1, OUTPUT, false);
    int32_t token = request(KUI_GD_DMAREAD, 45000, 32, OUTPUT);
    for(uint32_t n = 1; n <= 4u; ++n) {
        unsigned drive = ev.drive;
        (void)gd(KUI_GD_EXEC, 0, 0);
        CHECK(R.engine.piece_filled == n * 8u * 2048u && ev.drive == drive + 1u);
    }
    CHECK(status(token) == KUI_GD_COMPLETED);
}
static void test_film_other_reads(void) {
    /* Reads outside a movie, across two, or of whole raw sectors go to the
     * card, and leave the movie in RAM as it is. */
    film_setup(48);
    film_read(KUI_GD_DMAREAD, 45010, 8, OUTPUT, false);
    static const uint32_t others[3][2] = {{45036, 8}, {45198, 4}, {45250, 20}};
    for(unsigned i = 0; i < 3u; ++i) {
        uint32_t blocks = card_blocks();
        film_read(KUI_GD_DMAREAD, others[i][0], others[i][1], OUTPUT, false);
        CHECK(card_blocks() > blocks && !R.engine.film_serve && R.engine.film_first == 45000u);
        film_checked();
        film_read(KUI_GD_DMAREAD, 45020, 20, OUTPUT, true);
    }
    mode(2352);
    int32_t token = request(KUI_GD_DMAREAD, 45010, 4, OUTPUT);
    CHECK(!R.engine.film_serve && driver_waits(token) == KUI_GD_COMPLETED);
    reference_read(45010, 4);
    CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 4u * 2352u));
}
static void test_film_streams(void) {
    /* DMA streams in transfers of any size, by the driver that only waits,
     * from the first (which loads the movie) on. */
    static const uint32_t sizes[2][7] = {{32, 4096, 2080, 96, 8192, 512, 1600}, {0x10000u, 0, 0, 0, 0, 0, 0}};
    for(unsigned k = 0; k < 2u; ++k) {
        film_setup(48);
        dma_stream(45040, 32, sizes[k], 3);
        CHECK(R.engine.film_first == 45040u); film_checked();
        uint32_t blocks = card_blocks();
        dma_stream(45072, 32, sizes[k], 3);
        dma_stream(45104, 26, sizes[k], 3);
        CHECK(card_blocks() == blocks && !hw.virtual_writes);
    }
}
static void test_film_abort(void) {
    /* Given up while the movie loads, or while it is copied: nothing more
     * is written, and the movie is loaded afresh or still there. */
    for(unsigned how = 0; how < 6u; ++how) {
        film_setup(2000);
        const bool copying = how >= 3u;
        if(copying) film_read(KUI_GD_DMAREAD, 45000, 4, OUTPUT, false);
        memset(ram + (OUTPUT - BEGIN), 0xa5, 65536u);
        int32_t token = request(KUI_GD_DMAREAD, 45000, 32, OUTPUT);
        if(copying) (void)gd(KUI_GD_EXEC, 0, 0);
        else CHECK(interrupts(41) == 41u && R.engine.film_fill);
        CHECK(R.shared.service.pending);
        if(how % 3u == 0) CHECK(gd(KUI_GD_ABORT, (uint32_t)token, 0) == 0);
        else if(how % 3u == 1) CHECK(gd(KUI_GD_INIT, 0, 0) == 0);
        else CHECK(gd(KUI_GD_RESET, 0, 0) == 0);
        hw.frozen = true;
        (void)interrupts(50);
        for(unsigned i = 0; i < 10; ++i) {(void)gd(KUI_GD_EXEC, 0, 0); (void)status(token);}
        CHECK(!kui_sci_stream_busy() && hw.iprb == 0x5a0f && !R.shared.service.pending);
        hw.frozen = false;
        CHECK(R.engine.film_first == (copying ? 45000u : 0u));
        film_read(KUI_GD_DMAREAD, 45250, 8, OUTPUT, false);
        film_read(KUI_GD_DMAREAD, 45000, 32, OUTPUT, copying);
        film_checked();
    }
}
static void test_film_after_abort_in_flight(void) {
    /* Another read given up with its block still on the way: a movie's read
     * does not wait for that block, nor take it for one of its own, also when
     * it ends in an error; and the card is read as before afterwards. */
    for(unsigned lost = 0; lost < 2u; ++lost) {
        film_setup(48);
        film_read(KUI_GD_DMAREAD, 45000, 4, OUTPUT, false);
        int32_t token = request(KUI_GD_DMAREAD, 45250, 20, OUTPUT);
        CHECK(interrupts(3) == 3u);
        if(lost) m.overrun_after = 100u;
        CHECK(gd(KUI_GD_ABORT, (uint32_t)token, 0) == 0);
        (void)status(token); /* the driver takes the end of its request */
        CHECK(kui_sci_stream_busy());
        token = request(KUI_GD_DMAREAD, 45000, 32, OUTPUT);
        memset(ram + (OUTPUT - BEGIN), 0xa5, 65537u);
        (void)gd(KUI_GD_EXEC, 0, 0);
        CHECK(R.engine.piece_filled == 8u * 2048u && !R.engine.failed);
        CHECK(driver_waits(token) == KUI_GD_COMPLETED);
        reference_read(45000, 32);
        CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 65536u) && ram[OUTPUT - BEGIN + 65536u] == 0xa5);
        (void)interrupts(10);
        m.overrun_after = 0;
        film_read(KUI_GD_DMAREAD, 45240, 20, OUTPUT, false);
        film_checked();
    }
}
static void test_film_card_errors(void) {
    /* A block that fails once is read again as in any read. One that never
     * passes fails the game's request, with its interrupt, and the movie is
     * not taken for loaded. */
    film_setup(2000);
    const uint32_t bad = manifest.slots[4 + 2].extent.card_lba + 77u;
    card.corrupt_lba = bad; card.corrupt_count = 1u;
    film_read(KUI_GD_DMAREAD, 45000, 32, OUTPUT, false);
    CHECK(kui_sci_stream_stats()->crc_errors == 1u); film_checked();
    film_setup(2000);
    card.corrupt_lba = bad; card.corrupt_count = 1000u;
    int32_t token = request(KUI_GD_DMAREAD, 45000, 32, OUTPUT);
    CHECK(driver_waits(token) == KUI_GD_FAILED && get(STATUS + 4) == KUI_GD_ERROR_IO);
    CHECK(!R.engine.film_first && !hw.writes);
    card.corrupt_count = 0;
    film_read(KUI_GD_DMAREAD, 45000, 32, OUTPUT, false);
    film_checked();
}
static void test_film_wakes(void) {
    /* While a movie loads by interrupt, no call waits for blocks, whatever
     * the request's own destination; and when a call that brings no data of
     * the driver's (the drive's state) finds the last block, the driver is
     * woken all the same. */
    film_setup(2000);
    int32_t token = request(KUI_GD_PIOREAD, 45000, 32, VBASE);
    while(R.engine.cursor.count - R.engine.cursor.done > 1u || R.engine.cursor.run > 1u) {
        CHECK(R.engine.film_fill && status(token) == KUI_GD_PROCESSING && !R.engine.stats.waits);
        CHECK(interrupts(1) == 1u);
    }
    for(unsigned i = 0; R.engine.film_fill; ++i) {
        CHECK(i < 10u);
        unsigned drive = ev.drive;
        elapse();
        (void)gd(KUI_GD_DRIVE, STATUS, 0);
        CHECK(R.engine.film_fill || ev.drive == drive + 1u);
    }
    CHECK(!kui_sci_stream_busy() && !R.engine.stats.waits);
    CHECK(driver_waits(token) == KUI_GD_COMPLETED);
    reference_read(45000, 32);
    CHECK(!memcmp(vram, expected, 32u * 2048u) && vram[32u * 2048u] == 0xa5);
}
static void test_film_before_ce(void) {
    /* No interrupt installed: the calls alone load and copy it. */
    film_setup(2000);
    hw.table[0] = hw.table[1] = 0;
    int32_t token = request(KUI_GD_PIOREAD, 45000, 32, OUTPUT);
    CHECK(finish(token, 0) == KUI_GD_COMPLETED && !R.engine.isr);
    reference_read(45000, 32);
    CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 32u * 2048u));
    film_checked();
}
static void test_film_end(void) {
    /* The reader's other suites' random reads, streams and faults, with the
     * movies in RAM. */
    film_on = true;
    test_stress();
    CHECK(R.engine.film_first);
    film_checked();
    test_pio_stream();
    film_on = false;
}
#endif
#if KUI_RETAIL_CE_READAHEAD
/* ---- Read-ahead into the stage's pool ---- */
static uint8_t pool[64u * 1024u] __attribute__((aligned(32)));
#define POOL_BLOCKS (sizeof(pool) / 512u)
/* What the stage's relay writes once its checks pass. */
static void pool_install(void) {
    kui_retail_ce_pool = (struct kui_ce_ram_pool_record){KUI_CE_RAM_POOL_MAGIC, sizeof(pool), (uintptr_t)pool};
}
/* What the pool says it holds is the card's own blocks, in one extent. */
static void pool_checked(void) {
    const struct kui_retail_async *g = &R.engine;
    CHECK(g->ra_count <= g->ra_limit && g->ra_limit <= POOL_BLOCKS);
    for(uint32_t i = 0; i < g->ra_count; ++i)
        CHECK(!memcmp(pool + i * 512u, image_card + (g->ra_first + i) * 512u, 512u));
    if(!g->ra_limit) return;
    bool inside = false;
    for(uint32_t i = 0; i < manifest.extent_count; ++i) {
        const struct kui_retail_extent *x = &manifest.slots[4u + i].extent;
        if(g->ra_first - x->card_lba < x->blocks)
            inside = g->ra_first + g->ra_limit <= x->card_lba + x->blocks;
    }
    CHECK(inside);
}
/* The card block holding the first byte of sector lba. */
static uint32_t card_block(uint32_t lba) {
    struct kui_retail_cursor c;
    CHECK(kui_retail_cursor_begin(&c, &manifest, lba, 1, KUI_GAME_SECTOR_MODE1, NULL, NULL) == KUI_GAME_OK);
    return c.block;
}
/* An ordinary read into P1 RAM, compared with the image reader's bytes. */
static void read_ok(uint32_t command, uint32_t lba, uint32_t count, unsigned irqs) {
    uint32_t bytes = count * R.shared.service.sector_bytes;
    memset(ram + (OUTPUT - BEGIN), 0xa5, bytes + 1u);
    int32_t token = request(command, lba, count, OUTPUT);
    CHECK(finish(token, irqs) == KUI_GD_COMPLETED);
    reference_read(lba, count);
    CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, bytes));
    CHECK(ram[OUTPUT - BEGIN + bytes] == 0xa5);
}
static void test_readahead_needs_pool(void) {
    /* Before the relay publishes the pool (or on a kernel that kept all
     * its RAM): sequential reads, and nothing read ahead; idle, the SCI's
     * level is CE's again after every read. */
    cooked_fixture = true;
    setup(2000, true);
    mode(2048);
    const struct kui_retail_async *g = &R.engine;
    for(uint32_t n = 0; n < 6u; ++n) {
        read_ok(KUI_GD_DMAREAD, 45000u + n * 8u, 8, 12);
        CHECK(!kui_sci_stream_busy() && hw.iprb == 0x5a0f && g->stats.hooks == g->stats.releases);
    }
    CHECK(!g->ra_stored && !g->ra_served && !g->ra_fill);
    CHECK(g->ra_expect == card_block(45048u));
    cooked_fixture = false;
}
static void test_readahead_sequential(void) {
    /* A game streaming 16 sectors at a time and working between reads.
     * Two reads make a sequence: from the third on, the blocks that arrived
     * meanwhile come from the pool, then the stream's own block in flight.
     * The card's one CMD18 runs throughout. */
    cooked_fixture = true;
    setup(2000, true);
    pool_install();
    mode(2048);
    const struct kui_retail_async *g = &R.engine;
    for(uint32_t n = 0; n < 10u; ++n) {
        uint32_t served = g->ra_served, lba = 45000u + n * 16u;
        read_ok(KUI_GD_DMAREAD, lba, 16, 12);
        CHECK(n < 2u ? g->ra_served == served : g->ra_served > served);
        /* The next read's first block: in the pool or on its way. */
        if(n) CHECK(g->ra_fill && g->ra_first + g->ra_count >= card_block(lba + 16u) &&
                    g->ra_first <= card_block(lba + 16u) && kui_sci_stream_busy() && level_up());
        else CHECK(!g->ra_fill && !kui_sci_stream_busy());
        CHECK(g->ra_expect == card_block(lba + 16u));
        (void)interrupts(24); /* the game works */
        pool_checked();
    }
    CHECK(card.cmd18 == 1u && !card.cmd12 && !kui_sci_stream_stats()->crc_errors);
    CHECK(g->ra_served > 8u * 10u && g->ra_stored >= g->ra_served);
    cooked_fixture = false;
}
static void test_readahead_shared_blocks(void) {
    /* 2352-byte sectors: the next read often begins in the last block the
     * previous read fed, which the stream still keeps. A window then begins
     * with that block, from there. Data reads, then whole raw sectors. */
    setup(2000, true);
    pool_install();
    const struct kui_retail_async *g = &R.engine;
    unsigned shared = 0, fresh = 0;
    for(unsigned pass = 0; pass < 2u; ++pass) {
        mode(pass ? 2352u : 2048u);
        uint32_t lba = pass ? 45150u : 45000u;
        for(uint32_t n = 0; n < 12u; ++n, lba += 7u) {
            uint32_t served = g->ra_served;
            read_ok(KUI_GD_DMAREAD, lba, 7, 12);
            if(n >= 2u) CHECK(g->ra_served > served);
            if(n && g->ra_count) {
                if(g->ra_first == g->cursor.block) ++shared;
                else {CHECK(g->ra_first == g->cursor.block + 1u); ++fresh;}
            }
            (void)interrupts(18);
            pool_checked();
        }
    }
    CHECK(shared && fresh && !kui_sci_stream_stats()->crc_errors);
}
static void test_readahead_elsewhere(void) {
    /* A read elsewhere stops the read-ahead and moves the stream; the pool
     * stays valid, and a read back where it was is served from it at once,
     * before any interrupt, and the read-ahead goes on from there. */
    cooked_fixture = true;
    setup(2000, true);
    pool_install();
    mode(2048);
    const struct kui_retail_async *g = &R.engine;
    read_ok(KUI_GD_DMAREAD, 45000, 8, 12);
    read_ok(KUI_GD_DMAREAD, 45008, 8, 12);
    CHECK(g->ra_fill && g->ra_first == card_block(45016u));
    (void)interrupts(30);
    uint32_t first = g->ra_first, count = g->ra_count;
    CHECK(count >= 12u && count < g->ra_limit);
    unsigned cmd18 = card.cmd18;
    read_ok(KUI_GD_DMAREAD, 45200, 4, 12);
    CHECK(!g->ra_fill && card.cmd18 == cmd18 + 1u && g->ra_first == first && g->ra_count == count);
    CHECK(g->ra_expect == card_block(45204u));
    pool_checked();
    uint32_t served = g->ra_served;
    memset(ram + (OUTPUT - BEGIN), 0xa5, 3u * 2048u + 1u);
    int32_t token = request(KUI_GD_DMAREAD, 45016, 3, OUTPUT);
    CHECK(status(token) == KUI_GD_COMPLETED && g->ra_served == served + 12u);
    reference_read(45016, 3);
    CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 3u * 2048u) && ram[OUTPUT - BEGIN + 3u * 2048u] == 0xa5);
    /* On in the same window: its next block, after the pool's last. */
    CHECK(g->ra_fill && g->ra_first == first && card.cmd18 == cmd18 + 2u);
    (void)interrupts(30);
    CHECK(g->ra_count > count);
    pool_checked();
    read_ok(KUI_GD_DMAREAD, 45019, 8, 12);
    CHECK(g->ra_served > served + 12u);
    cooked_fixture = false;
}
static void test_readahead_extent_end(void) {
    /* Small extents scattered over the card: a window never passes its
     * extent's end; the read that crosses it goes on by the stream. */
    cooked_fixture = true;
    setup(48, true);
    pool_install();
    mode(2048);
    const struct kui_retail_async *g = &R.engine;
    unsigned limited = 0;
    for(uint32_t n = 0, lba = 45000; n < 24u; ++n, lba += 5u) {
        read_ok(KUI_GD_DMAREAD, lba, 5, 12);
        (void)interrupts(40);
        pool_checked();
        if(g->ra_limit && g->ra_limit < 20u) ++limited;
    }
    CHECK(limited && g->ra_served > 100u && !kui_sci_stream_stats()->crc_errors);
    cooked_fixture = false;
}
static void test_readahead_crc(void) {
    /* A block the read-ahead receives fails its CRC: the read-ahead stops
     * there, keeping what it stored; the next read takes those from the
     * pool and fetches that block afresh. */
    cooked_fixture = true;
    setup(2000, true);
    pool_install();
    mode(2048);
    const struct kui_retail_async *g = &R.engine;
    read_ok(KUI_GD_DMAREAD, 45000, 8, 12);
    read_ok(KUI_GD_DMAREAD, 45008, 8, 12);
    CHECK(g->ra_fill);
    card.corrupt_lba = g->ra_first + 9u;
    card.corrupt_count = 1u;
    (void)interrupts(40);
    CHECK(!g->ra_fill && g->ra_count == 9u && kui_sci_stream_stats()->crc_errors == 1u);
    CHECK(!kui_sci_stream_busy() && hw.iprb == 0x5a0f);
    pool_checked();
    uint32_t served = g->ra_served;
    read_ok(KUI_GD_DMAREAD, 45016, 8, 12);
    CHECK(g->ra_served == served + 9u && !card.corrupt_count);
    cooked_fixture = false;
}
static void test_readahead_dma_only(void) {
    /* Channel 1 not free (the game's own transfer): the read reads by
     * programmed transfers, as before; the read-ahead then stops instead of
     * receiving a block nobody asked for that way, interrupts masked. */
    cooked_fixture = true;
    setup(2000, true);
    pool_install();
    mode(2048);
    const struct kui_retail_async *g = &R.engine;
    read_ok(KUI_GD_DMAREAD, 45000, 8, 12);
    m.chcr = 1;
    unsigned polled = kui_sci_stream_stats()->polled;
    read_ok(KUI_GD_DMAREAD, 45008, 8, 12);
    unsigned after = kui_sci_stream_stats()->polled;
    CHECK(after > polled && !g->ra_fill && !g->ra_count && !kui_sci_stream_busy());
    CHECK(hw.iprb == 0x5a0f && !interrupts(30) && kui_sci_stream_stats()->polled == after);
    m.chcr = 0;
    /* Free again: the next sequential read arms it once more. */
    read_ok(KUI_GD_DMAREAD, 45016, 8, 12);
    CHECK(g->ra_fill && kui_sci_stream_busy());
    cooked_fixture = false;
}
static void test_readahead_quiet_when_full(void) {
    /* A full window: nothing in flight, the SCI's level CE's again, an SCI
     * event not the reader's. A read the pool holds completes at once. */
    cooked_fixture = true;
    setup(2000, true);
    pool_install();
    mode(2048);
    const struct kui_retail_async *g = &R.engine;
    read_ok(KUI_GD_DMAREAD, 45000, 4, 12);
    read_ok(KUI_GD_DMAREAD, 45004, 4, 12);
    for(unsigned i = 0; i < 400u && g->ra_fill; ++i) (void)interrupts(8);
    CHECK(!g->ra_fill && g->ra_count == POOL_BLOCKS && g->ra_limit == POOL_BLOCKS);
    CHECK(!kui_sci_stream_busy() && hw.iprb == 0x5a0f && g->stats.hooks == g->stats.releases);
    CHECK(kui_retail_async_irq() == 1 && hw.iprb == 0x5a0f);
    pool_checked();
    memset(ram + (OUTPUT - BEGIN), 0xa5, 32u * 2048u + 1u);
    unsigned blocks = kui_sci_stream_stats()->blocks;
    int32_t token = request(KUI_GD_DMAREAD, 45008, 32, OUTPUT);
    CHECK(status(token) == KUI_GD_COMPLETED && kui_sci_stream_stats()->blocks == blocks);
    reference_read(45008, 32);
    CHECK(!memcmp(ram + (OUTPUT - BEGIN), expected, 32u * 2048u) && ram[OUTPUT - BEGIN + 32u * 2048u] == 0xa5);
    /* Past the pool's end: a new window from the stream's own next block. */
    read_ok(KUI_GD_DMAREAD, 45040, 4, 12);
    CHECK(g->ra_fill && g->ra_first == card_block(45044u));
    cooked_fixture = false;
}
static void test_readahead_virtual_and_streams(void) {
    /* CE's virtual buffers are filled from the pool only in its own calls
     * (map refuses them in the interrupt); DMA streams take pooled blocks
     * into their transfers' pieces. One extent: every read here goes on
     * where the last stopped (test_readahead_extent_end crosses them). */
    cooked_fixture = true;
    setup(2000, true);
    pool_install();
    mode(2048);
    const struct kui_retail_async *g = &R.engine;
    for(uint32_t n = 0, lba = 45010; n < 6u; ++n, lba += 10u) {
        uint32_t dest = VBASE + 0x800u, served = g->ra_served;
        memset(vram, 0xa5, sizeof(vram));
        int32_t token = request(KUI_GD_PIOREAD, lba, 10, dest);
        for(unsigned round = 0; round < 100000u; ++round) {
            (void)interrupts(3);
            if(status(token) != KUI_GD_PROCESSING) break;
        }
        CHECK(!R.shared.service.pending);
        reference_read(lba, 10);
        CHECK(!memcmp(vram + (dest - VBASE), expected, 10u * 2048u) && vram[dest - VBASE + 10u * 2048u] == 0xa5);
        if(n >= 2u) CHECK(g->ra_served > served);
        (void)interrupts(16);
        pool_checked();
    }
    static const uint32_t sizes[7] = {32, 4096, 2080, 96, 8192, 512, 1600};
    for(uint32_t n = 0, lba = 45100; n < 5u; ++n, lba += 12u) {
        uint32_t served = g->ra_served;
        dma_stream(lba, 12, sizes, 4);
        if(n >= 2u) CHECK(g->ra_served > served);
        (void)interrupts(16);
        pool_checked();
    }
    cooked_fixture = false;
}
static void test_readahead_stress(void) {
    /* Reads that mostly go on where the last stopped, of every kind, with
     * card and channel faults, and the game's work between them. */
    cooked_fixture = true;
    for(unsigned layout = 0; layout < 2u; ++layout) {
        setup(layout ? 48u : 2000u, true);
        pool_install();
        mode(2048);
        srand(4242u + layout);
        const struct kui_retail_async *g = &R.engine;
        uint32_t lba = 45000;
        for(unsigned round = 0; round < 300u; ++round) {
            uint32_t count = 1u + (uint32_t)rand() % 20u;
            if(rand() % 4 == 0 || lba + count > 45300u) lba = 45000u + (uint32_t)rand() % (300u - count);
            int fault = rand() % 8;
            if(fault == 0) {card.corrupt_lba = 100u + (uint32_t)rand() % 1800u; card.corrupt_count = 1;}
            if(fault == 1) {m.overrun_after = 1u + (unsigned)rand() % 512u; m.in_flight = rand() % 2;}
            if(fault == 2) m.chcr = 1;
            uint32_t sizes[7];
            for(unsigned i = 0; i < 7; ++i) sizes[i] = 32u * (1u + (uint32_t)rand() % 300u);
            int kind = rand() % 3;
            if(kind == 0) dma_stream(lba, count, sizes, 1u + (unsigned)rand() % 5u);
            else read_ok(kind == 1 ? KUI_GD_DMAREAD : KUI_GD_PIOREAD, lba, count, (unsigned)rand() % 6u);
            /* Only the fault injected: the read-ahead's own reception may be
             * in flight, and clearing CHCR would stop it mid-block. */
            if(fault == 2) m.chcr = 0;
            m.overrun_after = 0; card.corrupt_count = 0; m.in_flight = false;
            (void)interrupts((unsigned)rand() % 40u);
            pool_checked();
            lba += count;
        }
        printf("read-ahead stress (extents of %u): served %u stored %u\n", layout ? 48u : 2000u,
            g->ra_served, g->ra_stored);
        fflush(stdout);
        CHECK(g->ra_served > 1000u);
    }
    cooked_fixture = false;
}
#endif
int main(void) {
    test_dma_reads_by_interrupt();
    test_before_ce_runs();
    test_virtual_pio_read();
    test_prefetched_virtual_tail();
    test_prefetch_between_dma_pieces();
    test_prefetched_stream_tail();
    test_dma_stream_pieces();
#if KUI_RETAIL_CE_VRAM_DMA
    test_vram_stream_pieces();
    test_vram_reads();
#endif
    test_pio_stream();
    test_abort_writes_nothing_more();
    test_abort_discards_prefetch();
    test_prefetch_crc_failure();
    test_pio_prefetch_crc_failure();
    test_token_slices();
    test_token_pause_abort();
    test_polled_irq_yields();
#if KUI_CE_SCI_SLOW_AFTER_OVERRUN
    test_first_unrecovered_overrun_slow();
#else
    test_first_unrecovered_overrun();
#endif
    test_deferred_repair_stays_dma();
    test_other_errors_keep_retry_threshold();
    test_failures_complete_the_request();
    test_table_replaced();
    test_level_dropped_in_a_call();
    test_stress();
    test_cooked_reads();
#if KUI_CE_FILM
    test_film_loads_first();
    test_film_slices();
    test_film_other_reads();
    test_film_streams();
    test_film_abort();
    test_film_after_abort_in_flight();
    test_film_card_errors();
    test_film_wakes();
    test_film_before_ce();
    cooked_fixture = true;
    test_film_loads_first();
    cooked_fixture = false;
    test_film_end();
#endif
#if KUI_RETAIL_CE_READAHEAD
    test_readahead_needs_pool();
    test_readahead_sequential();
    test_readahead_shared_blocks();
    test_readahead_elsewhere();
    test_readahead_extent_end();
    test_readahead_crc();
    test_readahead_dma_only();
    test_readahead_quiet_when_full();
    test_readahead_virtual_and_streams();
    test_readahead_stress();
#endif
    printf("retail async reader (Windows CE): %u checks passed\n", checks);
    return 0;
}
