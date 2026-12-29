/* SPDX-License-Identifier: GPL-3.0-only */
/* The generic Windows CE module's background reader (ce-boot.kui) on its two
 * card drivers, sci_stream.c and SCI3 (docs/wince-loader-sci3.md). Built once
 * with each on the CE reader suite's model (test_retail_async_ce.c), it plays
 * the same seeded readers' lives: reads into RAM and into video memory,
 * programmed reads and DMA streams, in every service state, while the card or
 * the port fails: a CRC error once, twice or for good, a lost byte once,
 * twice or in every reception, a bad token, a late token, a busy DMA channel,
 * the read cancelled, the card gone, the port faulted.
 *
 *   test_ce_loader_drivers LIVES  prints one line for each request: what was
 *   asked, the fault, the result and a check of the bytes. Both drivers must
 *   print the same lines; run_sci3_ce.sh compares them. Every delivered byte
 *   is also checked against the disc image, and nothing may be written after
 *   a cancel or outside the destination.
 *   The work of the interrupts and of the GD calls, which CE spends with
 *   interrupts masked, goes to stderr in one line for each fault: programmed
 *   bytes, receptions started and blocks delivered.
 * SCI3 alone then plays both faults that met in no life above: a CRC error
 * from a card whose tokens come later than one visit waits. Every such
 * read must end, once in full and, where the error stays, in a read error
 * (sci_stream.c asks for the wrong block for ever; its bytes are kept).
 * A host test on a model: no SH-4 timing, no G1 or PVR bus, no console. */
#define kui_retail_async_irq measured_irq
#define kui_retail_async_call measured_call
#define kui_retail_async_after measured_after
#define main existing_ce_reader_main
#include "test_retail_async_ce.c"
#undef main
#undef kui_retail_async_irq
#undef kui_retail_async_call
#undef kui_retail_async_after
uint32_t kui_retail_async_irq(void);
void kui_retail_async_call(uint32_t function);
void kui_retail_async_after(uint32_t function, int32_t result);

enum fault {NONE, CRC_ONCE, CRC_TWICE, CRC_ALWAYS, LOST_ONCE, LOST_TWICE, LOST_EVERY, BAD_TOKEN, LATE_TOKEN,
    CHANNEL_BUSY, CANCEL, CARD_GONE, PORT_FAULT, FAULTS, LATE_CRC_ONCE = FAULTS, LATE_CRC_ALWAYS, ALL_FAULTS};
static const char *const fault_name[ALL_FAULTS] = {"none", "crc once", "crc twice", "crc always", "lost once",
    "lost twice", "lost every", "bad token", "late token", "channel busy", "cancel", "card gone", "port fault",
    "late, crc once", "late, crc always"};
/* Interrupts, then calls: how many, the most in one, and all their programmed bytes. */
static struct work { unsigned entries, bytes, starts, blocks, all_bytes; } work[ALL_FAULTS][2];
static enum fault now, wanted = ALL_FAULTS;
static FILE *lines;
static struct { unsigned bytes, starts, blocks; } from;
static unsigned delivered(void) { return R.engine.stats.irq_blocks + R.engine.stats.call_blocks; }
static void begin_work(void) { from.bytes = bus_bytes; from.starts = m.dma_starts; from.blocks = delivered(); }
static void end_work(unsigned call) {
    struct work *w = &work[now][call];
    unsigned bytes = bus_bytes - from.bytes, starts = m.dma_starts - from.starts, blocks = delivered() - from.blocks;
    ++w->entries; w->all_bytes += bytes;
    if(bytes > w->bytes) w->bytes = bytes;
    if(starts > w->starts) w->starts = starts;
    if(blocks > w->blocks) w->blocks = blocks;
}
uint32_t measured_irq(void) {
    begin_work();
    uint32_t result = kui_retail_async_irq();
    end_work(0);
    return result;
}
void measured_call(uint32_t function) { begin_work(); kui_retail_async_call(function); }
void measured_after(uint32_t function, int32_t result) { kui_retail_async_after(function, result); end_work(1); }

static uint32_t state;
static uint32_t any(uint32_t below) { /* the same sequence in both builds */
    state ^= state << 13; state ^= state >> 17; state ^= state << 5;
    return state % below;
}
/* The card pulled out: it hears nothing and the line stays high. */
static void card_gone(void) {
    card.cmd_len = 0; card.qlen = 0; card.streaming = card.start_after_queue = false;
}
static uint32_t sum(const uint8_t *p, uint32_t n) {
    uint32_t h = 2166136261u;
    for(uint32_t i = 0; i < n; ++i) h = (h ^ p[i]) * 16777619u;
    return h;
}

enum kind {READ_RAM, READ_VRAM, READ_PIO, STREAM_RAM, STREAM_VRAM, KINDS};
static const char *const kind_name[KINDS] = {"dma-ram", "dma-vram", "pio", "stream-ram", "stream-vram"};
#define VRAM_AT 0x33a600u

/* One request under one fault. False: the life ends here. */
static bool one(unsigned seed, unsigned round) {
    const uint32_t sector = R.shared.service.sector_bytes;
    enum kind kind = (enum kind)any(KINDS);
    /* Streams and video memory take multiples of 32 bytes. */
    uint32_t count = 1u + any(30), lba = 45000u + any(300u - count);
    if(sector != 2048u && (count & 1u)) {++count; if(lba + count > 45300u) lba -= 2u;}
    const uint32_t total = count * sector;
#if !KUI_RETAIL_CE_VRAM_READ
    if(kind == READ_VRAM) kind = READ_RAM;
#endif
#if !KUI_RETAIL_CE_VRAM_DMA
    if(kind == STREAM_VRAM) kind = STREAM_RAM;
#endif
    now = (enum fault)any(FAULTS);
    if(wanted != ALL_FAULTS) now = wanted;
    const unsigned position = 1u + any(512), at = 1u + any(12);
    const uint32_t first = lba - 45000u, header = sector == 2048u ? 16u : 0u;
    /* The first card block of the read, for faults that belong to a block. */
    uint32_t file_block = (first * 2352u + header) / 512u + any(3), bad = 0;
    const struct kui_retail_track *track = &manifest.slots[2].track;
    for(unsigned i = 0; i < track->extent_count; ++i) {
        const struct kui_retail_extent *x = &manifest.slots[kui_retail_track_first_extent(track) + i].extent;
        if(file_block - x->file_block < x->blocks) bad = x->card_lba + (file_block - x->file_block);
    }
    CHECK(bad);
    switch(now) {
    case LATE_CRC_ONCE: case LATE_CRC_ALWAYS:
        card.nac = 257u + any(1500); card.nac_first = 257u + any(1500); card.corrupt_lba = bad;
        card.corrupt_count = now == LATE_CRC_ONCE ? 1u : 1000000u; break;
    case CRC_ONCE: case CRC_TWICE: case CRC_ALWAYS:
        card.corrupt_lba = bad; card.corrupt_count = now == CRC_ONCE ? 1u : now == CRC_TWICE ? 2u : 1000000u; break;
    case LOST_ONCE: m.overrun_after = position; m.in_flight = any(2); break;
    case LOST_TWICE: m.overrun_after = position; m.overrun_again = 1u + any(512); break;
    case LOST_EVERY: m.overrun_every = position; m.overrun_fast_only = any(2); break;
    case BAD_TOKEN: card.bad_token_lba = bad; card.bad_token_count = 1u + any(2); break;
    case LATE_TOKEN: card.nac = 200u + any(1500); break;
    case CHANNEL_BUSY: m.chcr = 1; break;
    default: break;
    }
    const bool vram_target = kind == READ_VRAM || kind == STREAM_VRAM;
    uint8_t *out = ram + (OUTPUT - BEGIN);
#if KUI_RETAIL_CE_VRAM_DMA
    if(vram_target) out = pvr + VRAM_AT;
#endif
    memset(out - 64, 0xa5, total + 128u);
    const uint32_t destination = vram_target ? 0x04000000u + VRAM_AT : kind == READ_PIO ? OUTPUT : OUTPUT & 0x1fffffffu;
    const bool stream = kind == STREAM_RAM || kind == STREAM_VRAM;
    int32_t token = request(stream ? KUI_RETAIL_GD_DMAREAD_STREAM : kind == READ_PIO ? KUI_GD_PIOREAD : KUI_GD_DMAREAD,
        lba, count, stream ? 0 : destination);
    /* A stream's pieces and a cancel draw from here on; how many before the
     * cancel is the driver's pace, so the next request starts from this state. */
    const uint32_t next = state;
    uint32_t given = 0, piece = 0;
    int32_t result = KUI_GD_PROCESSING;
    bool cancelled = false;
    for(unsigned entry = 1; entry < 400000u; ++entry) {
        if(entry == at) {
            if(now == CARD_GONE) {m.bus_check = card_gone; card_gone();}
            else if(now == PORT_FAULT) m.healthy = false;
            else if(now == CANCEL) {
                const unsigned how = any(3);
                if(how == 0) (void)gd(KUI_GD_ABORT, (uint32_t)token, 0);
                else (void)gd(how == 1 ? KUI_GD_INIT : KUI_GD_RESET, 0, 0);
                cancelled = !R.shared.service.pending;
                hw.frozen = true;
            }
        }
        if(stream && !cancelled && !R.shared.service.xfer_left && given < total && R.shared.service.pending) {
            piece = 32u * (1u + any(200));
            if(piece > total - given) piece = total - given;
            put(PIECE, destination + given); put(PIECE + 4, piece);
            CHECK(gd(KUI_GD_DMA_TRANSFER, (uint32_t)token, PIECE) == 0);
            given += piece;
        }
        if(entry % 5u) (void)interrupts(1); else elapse();
        if(!cancelled && stream && R.shared.service.xfer_left) (void)gd(KUI_GD_DMA_CHECK, (uint32_t)token, STATUS);
        if(cancelled) {
            (void)gd(KUI_GD_EXEC, 0, 0);
            (void)status(token); /* acknowledges it, as CE's driver does */
            if(entry > at + 40u) break;
            continue;
        }
        result = status(token);
        if(result != KUI_GD_PROCESSING && result != KUI_RETAIL_GD_STREAMING) break;
    }
    CHECK(now != LATE_CRC_ONCE || result == KUI_GD_COMPLETED);
    CHECK(now != LATE_CRC_ALWAYS || result == KUI_GD_FAILED);
    const char *data = "-";
    if(cancelled) {
        CHECK(!kui_sci_stream_busy() && !R.engine.piece_set && hw.iprb == 0x5a0f);
        hw.frozen = false;
    } else if(result == KUI_GD_COMPLETED) {
        reference_read(lba, count);
        CHECK(!memcmp(out, expected, total));
        data = "exact";
    } else {
        CHECK(result == KUI_GD_FAILED && get(STATUS + 4) == KUI_GD_ERROR_IO);
        /* What was delivered before the failure is the disc's; the rest is untouched. */
        reference_read(lba, count);
        for(uint32_t i = 0; i < total; ++i) CHECK(out[i] == expected[i] || out[i] == 0xa5);
    }
    for(unsigned i = 0; i < 64u; ++i) CHECK(out[-1 - (int)i] == 0xa5 && out[total + i] == 0xa5);
    fprintf(lines, "%u.%u %s lba %u sectors %u of %u, %s", seed, round, kind_name[kind], lba, count, sector, fault_name[now]);
    if(now == LOST_ONCE || now == LOST_TWICE || now == LOST_EVERY) fprintf(lines, " at %u", position);
    if(cancelled) fprintf(lines, ": cancelled\n");
    else fprintf(lines, ": %s, bytes %s %08x\n", result == KUI_GD_COMPLETED ? "completed" : "failed", data,
        result == KUI_GD_COMPLETED ? sum(out, total) : 0u);
    m.chcr = 0; m.overrun_after = m.overrun_again = m.overrun_every = 0; m.in_flight = m.overrun_fast_only = false;
    card.corrupt_count = card.bad_token_count = 0; card.nac = 1; card.nac_first = 30;
    state = next;
    return now != CARD_GONE && now != PORT_FAULT;
}
int main(int argc, char **argv) {
    const unsigned seeds = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 10) : 300u;
    unsigned requests = 0;
    setvbuf(stdout, NULL, _IOLBF, 0);
    lines = stdout;
    for(unsigned seed = 1; seed <= seeds; ++seed) {
        state = seed * 2654435761u | 1u;
        static const unsigned take[3] = {20u, 48u, 2000u}; /* 76, 36 and 8 of the 96 map slots */
        setup(take[any(3)], true);
        mode(any(3) ? 2048 : 2352);
        for(unsigned round = 1; round <= 4u; ++round) {
            ++requests;
            if(!one(seed, round)) break;
        }
    }
#if KUI_SCI3
    lines = tmpfile(); CHECK(lines);
    for(unsigned seed = 1; seed <= 120u; ++seed) {
        state = seed * 2654435761u | 1u;
        setup(seed % 3u ? 20u : 2000u, true);
        mode(seed % 4u ? 2048 : 2352);
        wanted = seed & 1u ? LATE_CRC_ONCE : LATE_CRC_ALWAYS;
        CHECK(one(seed, 1u));
    }
    fclose(lines);
#endif
    fprintf(stderr, "%-16s| %-35s| %s\n%-16s|", "", "interrupts: the most in one, and all", "GD calls: the same", "fault");
    for(unsigned i = 0; i < 2u; ++i) fprintf(stderr, " %7s %5s %5s %6s %8s%s", "entries", "bytes", "start", "blocks", "all", i ? "\n" : " |");
    for(unsigned f = 0; f < ALL_FAULTS; ++f) {
        fprintf(stderr, "%-16s|", fault_name[f]);
        for(unsigned i = 0; i < 2u; ++i)
            fprintf(stderr, " %7u %5u %5u %6u %8u%s", work[f][i].entries, work[f][i].bytes, work[f][i].starts,
                work[f][i].blocks, work[f][i].all_bytes, i ? "\n" : " |");
    }
    fprintf(stderr, "PASS %u checks\n", checks);
    printf("%u requests in %u lives\n", requests, seeds);
    return 0;
}
