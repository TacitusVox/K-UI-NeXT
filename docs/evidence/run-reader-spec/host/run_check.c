/* SPDX-License-Identifier: GPL-3.0-only */
/* The run reader on the host (docs/run-reader-spec.md): the scheduler, the
 * cursor, the GD service and SCI3 with its runs, as they are, on the card,
 * SCI and DMA model of the stand-alone reader's demand proof, with a monitor
 * that stands for what the model does not have: the console's cache and the
 * time a reception takes. A host model, not a console result.
 *
 * The monitor's rules (each a CHECK, so a broken rule stops the run):
 *   place    a run's reception lies in whole cache lines inside the part of
 *            the read's destination that is not delivered yet, its token's
 *            byte and the byte behind it included, and the last word a
 *            block is read with stays inside the destination; a run begins
 *            on the first cache line at or above everything delivered;
 *   plan     a reception is exactly as many blocks as the plan allows in
 *            the room the run has left: the room the read has above the
 *            run's first byte, in whole cache lines, no more than the blocks
 *            it still needs from the card file's piece take up, no more
 *            than 65,535 bytes, less what the run's receptions have used;
 *   alive    a run's reception is started only for a read that is in
 *            flight and has not failed;
 *   wait     the wire is never waited for inside an interrupt entry (the
 *            scheduler's waits come through this file);
 *   purge    every one of those lines was purged after the game last could
 *            have had it in its cache (every request begins with the game
 *            holding all of its buffer there, written);
 *   store    the channel stores only inside the reception it was started
 *            for, at or above everything delivered, and never once a read
 *            is over (completed, failed or cancelled);
 *   flight   the bytes of a reception are not in memory before the channel
 *            stores them: the model stores a reception all at once when its
 *            time is up, and until then its place holds zero bytes, which are
 *            neither fill nor a token nor any block's data with its CRC.
 *            Built with the address sanitizer, the place is closed to every
 *            read and write besides, from its second byte on, and each
 *            byte opens as the channel stores it, with the three behind
 *            it (the byte the receiver holds, and the two that a block's
 *            last word read may reach): the driver reads no byte of a run
 *            that the channel has not stored;
 *   deliver  delivered bytes follow one another without a gap, inside the
 *            destination, below the reception in flight;
 *   visit    a visit ends with a reception in flight, or the read over, or
 *            a block read by programmed bytes left for the next call; an
 *            interrupt entry delivers at most 15 blocks, and a run never
 *            holds more than 15 unread.
 * Every read is compared byte for byte with the image reader's output, with
 * the bytes around the destination. */
#define KUI_STANDALONE_DEMAND_MAIN standalone_demand_main
#include "test_retail_async_standalone.c"

#if !defined(KUI_SCI3_RUN) || !KUI_SCI3_RUN
#error "the run reader's checks are built with KUI_SCI3_RUN"
#endif
#ifdef __SANITIZE_ADDRESS__
#include <sanitizer/asan_interface.h>
#define CLOSE(p, n) ASAN_POISON_MEMORY_REGION(p, n)
#define OPEN(p, n) ASAN_UNPOISON_MEMORY_REGION(p, n)
#else
#define CLOSE(p, n) ((void)(p), (void)(n))
#define OPEN(p, n) ((void)(p), (void)(n))
#endif

enum { RUN_FLAG = 1, GAP_NEVER = 0xff, SCORE_MISS = 8, SCORE_LIMIT = 24, BLOCKS = 8, IRQ_MOST = 15, EARLY_LEAST = 5 };
enum { NONE, LOSE, FOREIGN, FAULT, STALL };
#define PHYS(a) ((a) & UINT32_C(0x1fffffff))
#define MEMORY PHYS(BEGIN)
#define LINE(a) (((a) - MEMORY) >> 5)

static struct {
    uint8_t purged[(END - BEGIN) / 32u];
    uint32_t begin, end, edge;   /* the read in flight (physical); begin 0: none */
    uint32_t rx_first, rx_end;   /* the channel's bytes of the run's last reception */
    bool rx_run;
    unsigned index;              /* the run's receptions since the request */
    unsigned target, last, event, position; /* something planted in receptions target to last */
    bool losing, counted;
    unsigned lost;               /* bytes lost that way since the request */
    bool bare;                   /* the driver by hand, with no read of the scheduler's */
    uint32_t room, loose;        /* what the run may still use, as the plan has it */
    unsigned fail_write;         /* refuse the n-th delivered write from now on */
    unsigned last_bytes;
} mon;
static struct {
    unsigned reads, receptions, stores, lines, writes, visits, max_irq, max_have, by_blocks[BLOCKS + 1];
    unsigned lost_positions, cases, early, runs, tight_ends, waits;
} total;

/* ---- The run's words, as the return page and the driver keep them ---- */
static unsigned run_have(void) { uint16_t v; memcpy(&v, R.shared.stream.hold, 2); return v; }
static unsigned run_flags(void) { return R.shared.stream.unrepaired; }
static unsigned receptions(void) { return R.shared.stream.stats.repaired; }
static unsigned lifted(void) { return R.shared.stream.stats.ahead & 0xffffffu; }
static unsigned score(void) { return R.shared.stream.stats.ahead >> 24; }
static unsigned planned_ends(void) { return R.shared.stream.stats.deferred & 0xffffffu; }
static unsigned gap_code(void) { return R.shared.stream.stats.deferred >> 24; }
static unsigned per_block(void) { return 514u + (gap_code() && gap_code() != GAP_NEVER ? gap_code() : 2u); }

/* ---- The monitor ---- */
static unsigned lengths[64]; /* the channel's bytes of each of the run's receptions since the request */
/* The blocks of the reception a run starts with this much room: up to eight,
 * never one, each with the card's gap as it is planned with, and four bytes
 * around them. Written from the design, not from the driver. */
static unsigned planned(uint32_t room) {
    unsigned n = 1;
    if(gap_code() == GAP_NEVER) return 0;
    while(n < BLOCKS && 513u + n * per_block() + 4u <= room) ++n;
    return n > 1u ? n : 0;
}
static void look_start(void) {
    mon.losing = mon.counted = false; mon.rx_run = false;
    /* A block, into its receive area (the model places both in front of
     * anything else). */
    for(unsigned i = 0; i < 2u; ++i)
        if(m.dar - (AREA_BASE + i * 0x1000u) < KUI_SCI_STREAM_AREA_BYTES) {
            /* Started before the block in front of it was delivered, as
             * blocks fetched alone are without runs. */
            if(R.engine.active && R.shared.stream.position == R.engine.cursor.block + 1u) ++total.early;
            if(getenv("RUN_CHECK_TRACE") && getenv("RUN_CHECK_TRACE")[0] == '2')
                fprintf(stderr, "  alone: block %u, cursor at %u (%u more), edge +%#x\n", (unsigned)R.shared.stream.position,
                    (unsigned)R.engine.cursor.block, (unsigned)R.engine.cursor.run, (unsigned)(mon.edge - PHYS(OUTPUT)));
            return;
        }
    CHECK(m.dar >= MEMORY && m.dar - MEMORY < sizeof(ram));
    const uint32_t first = m.dar, bytes = m.tcr, token = first - 1u, tail = first + bytes;
    CHECK(mon.begin && !hw.frozen);
    CHECK(mon.bare || (R.engine.active && !R.engine.failed));
    if(!((token & ~31u) >= mon.edge && (tail | 31u) < mon.end && tail + 2u < mon.end))
        fprintf(stderr, "place: token %#x bytes %u tail %#x edge %#x begin %#x end %#x index %u reads %u\n",
            (unsigned)token, (unsigned)bytes, (unsigned)tail, (unsigned)mon.edge, (unsigned)mon.begin, (unsigned)mon.end, mon.index, total.reads);
    CHECK((token & ~31u) >= mon.edge && (tail | 31u) < mon.end && tail + 2u < mon.end);
    for(uint32_t a = token & ~31u; a <= tail; a += 32u) CHECK(mon.purged[LINE(a)]);
    if(!run_have()) OPEN(ram, sizeof(ram)); /* nothing of an earlier run is left closed */
    OPEN(ram + (first - MEMORY), bytes + 1u);
    memset(ram + (first - MEMORY), 0, bytes + 1u);
    {
        const uint32_t from = first + 1u - MEMORY;
        CLOSE(ram + from, sizeof(ram) - from < bytes + 4096u ? sizeof(ram) - from : bytes + 4096u);
    }
    mon.rx_run = true; mon.rx_first = first; mon.rx_end = tail; mon.last_bytes = bytes;
    if(mon.index < sizeof(lengths) / sizeof(lengths[0])) lengths[mon.index] = bytes;
    if(run_have() > total.max_have) total.max_have = run_have(); /* all that ended receptions left unread */
    CHECK(run_have() <= IRQ_MOST * per_block());
    unsigned blocks = 0;
    for(unsigned n = 2; n <= BLOCKS; ++n) if(bytes == 513u + (n - 1u) * per_block()) blocks = n;
    if(!run_have() && !mon.bare) {
        /* A run's first reception. */
        const uint32_t to = (mon.edge + 31u) & ~31u, end = mon.end & ~31u;
        CHECK(token == to && to < end && R.engine.cursor.run > 1u);
        uint32_t room = R.engine.cursor.run * 516u + 4u, loose = room;
        if(room > end - to) room = end - to;
        if(loose > mon.end - to) loose = mon.end - to;
        mon.room = room > 65535u ? 65535u : room;
        mon.loose = loose > 65535u ? 65535u : loose; /* the same with the destination's last, partial line */
        ++total.runs;
    }
    if(!mon.bare) {
        if(planned(mon.loose) != planned(mon.room)) ++total.tight_ends; /* that line would have made this one longer */
        mon.loose -= bytes + 2u;
    }
    if(!(blocks && blocks == planned(mon.room)))
        fprintf(stderr, "plan: %u bytes (%u blocks) in a room of %u, where the plan has %u blocks; index %u reads %u\n",
            (unsigned)bytes, blocks, (unsigned)mon.room, planned(mon.room), mon.index, total.reads);
    CHECK(blocks && blocks == planned(mon.room));
    mon.room -= bytes + 2u;
    ++total.by_blocks[blocks]; ++total.receptions;
    if(getenv("RUN_CHECK_TRACE") && getenv("RUN_CHECK_TRACE")[0] == '2')
        fprintf(stderr, "  run: %u blocks (%u bytes) from block %u at +%#x, cursor at %u (%u more), edge +%#x, unread %u\n", blocks,
            (unsigned)bytes, (unsigned)R.shared.stream.position, (unsigned)(token - PHYS(OUTPUT)), (unsigned)R.engine.cursor.block,
            (unsigned)R.engine.cursor.run, (unsigned)(mon.edge - PHYS(OUTPUT)), run_have());
    if(mon.event && mon.index >= mon.target && mon.index <= (mon.last > mon.target ? mon.last : mon.target)) {
        if(mon.event == LOSE) mon.losing = true;
        if(mon.event == FOREIGN) m.foreign_during_rx = true;
        if(mon.event == FAULT) m.healthy = false;
        if(mon.event == STALL) m.stall = true;
    }
    ++mon.index;
}
/* A lost byte: the channel does not take the byte at this place in time,
 * the next one finds the receiver full and is lost. */
static bool look_byte(void) {
    if(!mon.losing || m.rx_bytes - m.tcr != mon.position) return false;
    if(!mon.counted) { mon.counted = true; ++mon.lost; }
    return true; /* for the next byte too: that one finds the receiver full */
}
static void look_store(uint32_t address) {
    CHECK(mon.begin && !hw.frozen && mon.rx_run);
    CHECK(address >= mon.rx_first && address < mon.rx_end);
    CHECK(address >= mon.edge && address < mon.end && mon.purged[LINE(address)]);
    OPEN(ram + (address - MEMORY), 4u);
    ++total.stores;
}
static void look_purge(uint32_t address, unsigned bytes) {
    CHECK(mon.begin && address >= mon.edge && ((address + bytes - 1u) | 31u) < mon.end);
    for(uint32_t a = address; a < address + bytes; a += 32u) {mon.purged[LINE(a)] = 1; ++total.lines;}
}
static bool look_map(uint32_t address, uint32_t bytes) {
    const uint32_t p = PHYS(address);
    if(mon.fail_write && !--mon.fail_write) return false;
    CHECK(mon.begin && p == mon.edge && p + bytes <= mon.end);
    CHECK(!(m.rx && mon.rx_run) || p + bytes < mon.rx_first);
    mon.edge = p + bytes;
    OPEN(ram + (p - MEMORY), bytes); /* delivered bytes take their place, whatever a run left there */
    /* The resident's map purges the lines it writes past the cache. */
    for(uint32_t a = p & ~31u; a < p + bytes; a += 32u) mon.purged[LINE(a)] = 1;
    ++total.writes;
    return true;
}
/* The fill in front of each block, where a case has a rule for it: set as
 * the block before it begins. */
static unsigned (*gap_rule)(uint32_t lba);
static uint8_t gap_content(uint32_t lba, unsigned i) {
    if(!i && gap_rule) card.nac = gap_rule(lba + 1u);
    return content(lba, i);
}
enum kui_sci_stream_result run_check_wait(void);
enum kui_sci_stream_result run_check_wait(void) {
    CHECK(!R.engine.in_irq);
    ++total.waits;
    return kui_sci_stream_wait();
}
static void visited(unsigned polled, unsigned irq_blocks) {
    ++total.visits;
    if(irq_blocks > total.max_irq) total.max_irq = irq_blocks;
    if(run_have() > total.max_have) total.max_have = run_have();
    CHECK(irq_blocks <= IRQ_MOST && run_have() <= IRQ_MOST * per_block() + 1u);
    CHECK(!R.engine.active || R.engine.failed || kui_sci_stream_busy() ||
          kui_sci_stream_stats()->polled != polled);
}
static int32_t call(uint32_t function, uint32_t a, uint32_t b) {
    const unsigned polled = kui_sci_stream_stats()->polled;
    const int32_t result = gd(function, a, b);
    visited(polled, 0);
    return result;
}
static void irq(unsigned round) {
    const unsigned polled = kui_sci_stream_stats()->polled, before = R.engine.stats.irq_blocks;
    CHECK(sci_irq(round & 1u ? 0x500u : 0x4e0u) == 0u);
    visited(polled, R.engine.stats.irq_blocks - before);
}
static unsigned wipe_sectors = 64;
static void watch(void);
static void fresh(bool cooked, bool scattered) {
    OPEN(ram, sizeof(ram));
    setup_standalone(cooked, true, scattered);
    wipe_sectors = 64;
    watch();
}
/* The same with each track's card file in one piece, as on a card that is
 * not fragmented: the fixture's own setup with a longer piece. */
static void fresh_long(bool cooked) {
    OPEN(ram, sizeof(ram));
    cooked_fixture = cooked;
    setup(TEST_VBR, X, 1400u, false);
    publication_visits = 0u; kui_retail_hook_active = 1u; kui_retail_hook_fault = 0u;
    host_sr = UINT32_C(0x600000f0);
    source_context(true); mode(2048u);
    CHECK(manifest.slots[2].track.extent_count == 1u);
    wipe_sectors = 300;
    watch();
}
static void watch(void) {
    memset(&mon, 0, sizeof(mon));
    m.on_dma_start = look_start; m.extra_store = look_store; m.stall_hook = look_byte;
    run_purge_look = look_purge; map_look = look_map;
    card_content = gap_content; gap_rule = NULL;
}
static void over(void) { mon.begin = mon.end = mon.edge = 0; mon.rx_run = false; OPEN(ram, sizeof(ram)); }
static int32_t ask(uint32_t lba, unsigned count, uint32_t destination) {
    /* The game may hold any line of memory in its cache, written. */
    memset(mon.purged, 0, sizeof(mon.purged));
    OPEN(ram, sizeof(ram));
    mon.begin = PHYS(destination);
    mon.end = mon.begin + count * R.shared.service.sector_bytes;
    mon.edge = mon.begin; mon.rx_run = false; mon.index = 0; mon.lost = 0;
    put(PARAM, lba + 150); put(PARAM + 4, count); put(PARAM + 8, destination); put(PARAM + 12, 0);
    /* The service takes a DMA read only on a cache line's first byte; a PIO
     * read on any even address. */
    const int32_t token = call(KUI_GD_REQUEST, (destination & 31u) || (total.reads & 3u) == 3u ?
        KUI_GD_PIOREAD : KUI_GD_DMAREAD, PARAM);
    if(token <= 0) fprintf(stderr, "ask: lba %u count %u destination %#x token %d reads %u\n", (unsigned)lba, count, (unsigned)destination, (int)token, total.reads);
    CHECK(token > 0);
    ++total.reads;
    return token;
}
enum { BY_IRQ = 1, BY_CALL = 2, EARLY = 4 };
/* A read to its end as a game drives it: the interrupt at each reception's
 * end, CHECK calls, or both; EARLY: every third interrupt comes while the
 * reception still runs, and every third call too. */
static int32_t drive(int32_t token, unsigned how) {
    for(unsigned round = 0; round < 40000u; ++round) {
        if((how & BY_IRQ) && kui_sci_stream_busy()) {
            if(!(how & EARLY) || round % 3u) elapse();
            irq(round);
        } else if(!(how & EARLY) || round % 3u != 1u) elapse();
        if((how & BY_CALL) || !R.engine.active || R.engine.failed || !kui_sci_stream_busy()) {
            const int32_t status = call(KUI_GD_CHECK, (uint32_t)token, STATUS);
            if(status != KUI_GD_PROCESSING) return status;
        }
    }
    CHECK(!"the read never ended");
    return -1;
}
/* A read's bytes against the image reader's, and the byte behind them. */
static void compared(uint32_t lba, unsigned count, uint32_t destination) {
    const uint32_t each = R.shared.service.sector_bytes;
    OPEN(ram, sizeof(ram));
    for(unsigned at = 0; at < count; at += 64u) {
        const unsigned n = count - at > 64u ? 64u : count - at;
        CHECK(kui_retail_image_read(&reference, lba + at, n, each == 2352u ? KUI_GAME_SECTOR_RAW : KUI_GAME_SECTOR_MODE1,
            expected, sizeof(expected)) == KUI_GAME_OK);
        CHECK(!memcmp(ram + (destination - BEGIN) + at * each, expected, n * each));
    }
    CHECK(ram[destination - BEGIN + count * each] == 0xa5);
}
static void wipe(void) { OPEN(ram, sizeof(ram)); memset(ram + (OUTPUT - BEGIN) - 256u, 0xa5, wipe_sectors * 2352u + 8192u); }
/* A whole read, compared, with no error of any kind counted. */
static void read_clean(uint32_t lba, unsigned count, uint32_t destination, unsigned how) {
    const struct kui_sci_stream_stats before = *kui_sci_stream_stats();
    const unsigned early = total.early, lifts = lifted(), runs = receptions();
    wipe();
    const int32_t token = ask(lba, count, destination);
    CHECK(drive(token, how) == KUI_GD_COMPLETED);
    CHECK(get(STATUS + 8u) == count * R.shared.service.sector_bytes && !get(STATUS + 4u));
    compared(lba, count, destination);
    CHECK(ram[destination - BEGIN - 1u] == 0xa5);
    CHECK(!R.engine.active && !kui_sci_stream_busy() && !run_flags());
    over();
    const struct kui_sci_stream_stats *after = kui_sci_stream_stats();
    CHECK(after->overruns == before.overruns && after->crc_errors == before.crc_errors &&
          after->token_errors == before.token_errors && after->foreign == before.foreign);
    if(getenv("RUN_CHECK_TRACE"))
        fprintf(stderr, "read %u x %u at +%#x (%u bytes each) how %u: alone %u early %u lifted %u receptions %u cmd18 %u\n",
            (unsigned)lba, count, (unsigned)(destination - OUTPUT), (unsigned)R.shared.service.sector_bytes, how,
            after->blocks + after->polled - before.blocks - before.polled, total.early - early, lifted() - lifts,
            receptions() - runs, card.cmd18);
}
/* A read that meets something planted, to its end; then what it left. */
static void read_through(uint32_t lba, unsigned count, uint32_t destination, unsigned how) {
    wipe();
    const int32_t token = ask(lba, count, destination);
    CHECK(drive(token, how) == KUI_GD_COMPLETED);
    compared(lba, count, destination);
    CHECK(ram[destination - BEGIN - 1u] == 0xa5);
    CHECK(!R.engine.active && !kui_sci_stream_busy() && !run_flags());
    over();
}
static uint32_t first_block(void) {
    return manifest.slots[manifest.slots[2].track.first_extent].extent.card_lba;
}

/* ---- 1. Runs as they are meant to go ---- */
static void clean_runs(void) {
    static const unsigned counts[] = {1, 2, 3, 5, 16, 17, 40, 64};
    static const uint32_t places[] = {OUTPUT, OUTPUT + 4u, OUTPUT + 18u, OUTPUT + 2016u, OUTPUT + 34u};
    static const unsigned hows[] = {BY_IRQ, BY_CALL, BY_IRQ | BY_CALL, BY_IRQ | BY_CALL | EARLY, BY_CALL | EARLY};
    unsigned n = 0;
    for(unsigned cooked = 0; cooked < 2u; ++cooked)
        for(unsigned scattered = 0; scattered < 2u; ++scattered)
            for(unsigned h = 0; h < sizeof(hows) / sizeof(hows[0]); ++h) {
                fresh(cooked, scattered);
                const unsigned early = total.early;
                for(unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c, ++n)
                    read_clean(45001u + (n % 7u), counts[c], places[n % 5u], hows[h]);
                /* The stream goes on across requests that follow one another. */
                for(uint32_t lba = 45100u; lba < 45160u; lba += 6u, ++n)
                    read_clean(lba, 6, places[n % 5u], hows[h]);
                CHECK(receptions() > 20u && lifted() > 150u && planned_ends() == receptions());
                CHECK(gap_code() == 2u && !score());
                if(getenv("RUN_CHECK_TRACE")) fprintf(stderr, "clean: cooked %u scattered %u how %u: early %u\n",
                    cooked, scattered, hows[h], total.early - early);
                /* Where a read's last blocks have no room for a run (a
                 * 2352-byte image gives 2048 bytes of each sector, less
                 * than its blocks take raw), they come alone, and each but
                 * the first of them is started early as without runs. */
                if(!cooked) CHECK(total.early - early >= EARLY_LEAST);
                if(!cooked) {
                    /* Whole 2352-byte sectors, whose end is no cache line's. */
                    mode(2352);
                    for(unsigned c = 0; c < 6u; ++c, ++n) read_clean(45200u + c, counts[c] > 20u ? 21u : counts[c], places[n % 5u], hows[h]);
                    mode(2048);
                }
                ++total.cases;
            }
    /* One card file in one piece: one CMD18 for the whole read and no stop;
     * every reception a planned one that ended where planned. */
    fresh(true, false);
    read_clean(45001u, 64, OUTPUT, BY_IRQ);
    CHECK(card.cmd18 == 1u && !card.cmd12 && planned_ends() == receptions() && !score());
    /* 256 blocks: the first alone, then runs up to each extent's end. */
    CHECK(lifted() >= 240u && kui_sci_stream_stats()->blocks + lifted() == 256u);
    ++total.cases;
}

/* ---- 2. A lost byte at every place of a reception ---- */
static void lost_at(unsigned target, unsigned position, unsigned how, unsigned *length) {
    fresh(true, false);
    mon.event = LOSE; mon.target = target; mon.position = position;
    wipe();
    const int32_t token = ask(45001u, 64, OUTPUT);
    CHECK(drive(token, how) == KUI_GD_COMPLETED);
    compared(45001u, 64, OUTPUT);
    over();
    const struct kui_sci_stream_stats *st = kui_sci_stream_stats();
    /* Exactly one lost byte, found as such; the blocks stored whole in front
     * of it were used, nothing was taken for a block that was none, and the
     * card was started once more. */
    if(!(st->overruns == 1u && !st->crc_errors && !st->token_errors && !st->foreign && card.cmd18 == 2u && card.cmd12 == 1u))
        fprintf(stderr, "lost byte: reception %u position %u how %u: overruns %u crc %u token %u foreign %u cmd18 %u cmd12 %u receptions %u planned %u\n",
            target, position, how, st->overruns, st->crc_errors, st->token_errors, st->foreign, card.cmd18, card.cmd12, receptions(), planned_ends());
    CHECK(st->overruns == 1u && !st->crc_errors && !st->token_errors && !st->foreign);
    CHECK(card.cmd18 == 2u && card.cmd12 == 1u && !R.shared.service.error);
    CHECK(!run_flags() && !kui_sci_stream_busy());
    (void)length;
    ++total.lost_positions;
}
static void lost_bytes(void) {
    /* The receptions of this read as they go without a lost byte: the
     * second of its first run is a full one, the sixth the last of its run
     * (the card file's first piece ends there) and shorter. */
    fresh(true, false);
    read_clean(45001u, 64, OUTPUT, BY_IRQ);
    CHECK(lengths[0] == 513u + 7u * 516u && lengths[1] == lengths[0] && lengths[5] == 513u + 2u * 516u);
    const unsigned full = lengths[1], last = lengths[5];
    for(unsigned position = 0; position < full; ++position)
        lost_at(1, position, position % 3u == 0 ? BY_IRQ : position % 3u == 1 ? BY_CALL : BY_IRQ | BY_CALL | EARLY, NULL);
    /* The first reception of a run, and the last of one. */
    for(unsigned position = 0; position < full; position += 5u) lost_at(0, position, BY_IRQ | BY_CALL, NULL);
    for(unsigned position = 0; position < last; ++position) lost_at(5, position, position & 1u ? BY_IRQ : BY_CALL, NULL);
    ++total.cases;
}

/* ---- 3. Every other way a reception ends ---- */
static unsigned rule_lba, rule_fill, rule_base;
static unsigned once_longer(uint32_t lba) { return lba == rule_lba ? rule_fill : 1u; }
static unsigned always(uint32_t lba) { (void)lba; return rule_fill; }
static unsigned alternating(uint32_t lba) { return 1u + (lba & 1u); }
static unsigned shrinking(uint32_t lba) { return lba < rule_lba ? rule_fill : 1u; }
static unsigned every_ninth(uint32_t lba) { return (lba - rule_base) % 72u == 20u ? 3u : 1u; }
static void gaps(void) {
    /* One longer wait of the card inside a reception: that reception ends
     * short of its plan, its whole blocks are used, the card is started
     * again, and the plan stays. */
    for(unsigned at = 9; at < 17u; ++at) {
        fresh(true, false);
        gap_rule = once_longer; rule_lba = first_block() + 4u + at; rule_fill = 3u + at;
        read_clean(45001u, 64, OUTPUT, at & 1u ? BY_IRQ : BY_IRQ | BY_CALL);
        /* In front of a reception's first block the wait is the token
         * search's and nothing ends elsewhere. */
        const unsigned missed = at != 9u;
        if(getenv("RUN_CHECK_TRACE")) fprintf(stderr, "gap once at %u: cmd18 %u receptions %u planned %u code %u score %u\n",
            at, card.cmd18, receptions(), planned_ends(), gap_code(), score());
        CHECK(card.cmd18 == 1u + missed && planned_ends() + missed == receptions() && gap_code() == 2u);
        CHECK(score() <= SCORE_MISS);
    }
    /* Cards with another gap: the first reception shows it. */
    static const unsigned fills[] = {2, 3, 7, 30, 200};
    for(unsigned i = 0; i < sizeof(fills) / sizeof(fills[0]); ++i) {
        fresh(true, false);
        gap_rule = always; rule_fill = fills[i]; card.nac = fills[i];
        read_clean(45001u, 64, OUTPUT, BY_IRQ | BY_CALL);
        CHECK(gap_code() == fills[i] + 1u && card.cmd18 == 2u);
        CHECK(planned_ends() + 1u == receptions() && planned_ends() > 10u);
        read_clean(45070u, 30, OUTPUT + 4u, BY_IRQ);
        CHECK(planned_ends() + 1u == receptions() && !score());
    }
    /* A card whose fill is longer than a byte can count: never planned with. */
    fresh(true, false);
    gap_rule = always; rule_fill = 300u; card.nac = 300u;
    read_clean(45001u, 64, OUTPUT, BY_IRQ | BY_CALL);
    CHECK(gap_code() == GAP_NEVER);
    /* A card whose gap changes from block to block: after three receptions
     * that ended elsewhere, blocks are fetched alone as without runs. */
    fresh(true, false);
    gap_rule = alternating;
    read_clean(45001u, 64, OUTPUT, BY_IRQ | BY_CALL);
    CHECK(gap_code() == GAP_NEVER && receptions() == 3u && !planned_ends());
    unsigned runs = receptions(), blocks = kui_sci_stream_stats()->blocks, starts = card.cmd18, early = total.early;
    read_clean(45070u, 60, OUTPUT, BY_IRQ);
    CHECK(receptions() == runs && kui_sci_stream_stats()->blocks - blocks >= 236u && card.cmd18 == starts + 1u);
    /* Each but the first of a piece of the card file was started before
     * the block in front of it was checked and copied. */
    CHECK(total.early - early >= 225u);
    CHECK(!kui_sci_stream_runs(65535u));
    /* A card that waits longer once in nine receptions: the plan is kept
     * (each such reception costs a restart, eight good ones pay for it). */
    fresh(true, false);
    gap_rule = every_ninth; rule_base = first_block();
    for(uint32_t lba = 45000u; lba < 45240u; lba += 60u) read_clean(lba, 60, OUTPUT, BY_IRQ | BY_CALL);
    CHECK(gap_code() == 2u && receptions() - planned_ends() >= 10u && score() < SCORE_LIMIT);
    /* A gap that gets shorter: the shorter one is the card's own. */
    fresh(true, false);
    gap_rule = shrinking; rule_fill = 4u; card.nac = 4u; rule_lba = first_block() + 100u;
    read_clean(45001u, 64, OUTPUT, BY_IRQ | BY_CALL);
    CHECK(gap_code() == 2u);
    read_clean(45070u, 60, OUTPUT, BY_IRQ);
    CHECK(gap_code() == 2u && score() < SCORE_LIMIT);
    ++total.cases;
}
static void card_errors(void) {
    /* A token that is none, at each place of a run: in front of a reception
     * and inside one. */
    for(unsigned at = 1; at < 20u; ++at) {
        fresh(true, false);
        card.bad_token_lba = first_block() + 4u + at; card.bad_token_count = 1u;
        read_through(45001u, 64, OUTPUT, at & 1u ? BY_IRQ : BY_IRQ | BY_CALL);
        const struct kui_sci_stream_stats *st = kui_sci_stream_stats();
        CHECK(st->token_errors >= 1u && st->token_errors <= 2u && !st->crc_errors && !st->overruns);
        CHECK(!R.shared.service.error && card.cmd18 == 2u);
    }
    /* A block the card sends wrong, once and twice, at each place of a run. */
    for(unsigned at = 1; at < 20u; ++at)
        for(unsigned times = 1; times < 3u; ++times) {
            fresh(true, false);
            card.corrupt_lba = first_block() + 4u + at; card.corrupt_count = times;
            read_through(45001u, 64, OUTPUT, at & 1u ? BY_IRQ : BY_IRQ | BY_CALL);
            const struct kui_sci_stream_stats *st = kui_sci_stream_stats();
            CHECK(st->crc_errors == times && !st->token_errors && !st->overruns && !R.shared.service.error);
        }
    /* A block that stays wrong ends the read, and nothing more is stored. */
    fresh(true, false);
    card.corrupt_lba = first_block() + 30u; card.corrupt_count = 100u;
    wipe();
    int32_t token = ask(45001u, 64, OUTPUT);
    CHECK(drive(token, BY_IRQ | BY_CALL) == KUI_GD_FAILED && get(STATUS + 4u) == KUI_GD_ERROR_IO);
    over(); hw.frozen = true;
    for(unsigned i = 0; i < 8u; ++i) { elapse(); (void)sci_irq(0x4e0u); (void)gd(KUI_GD_EXEC, 0u, 0u); }
    CHECK(!kui_sci_stream_busy() && !run_flags());
    hw.frozen = false;
    ++total.cases;
}
static void channel_and_port(void) {
    /* Another owner takes the channel during a run's reception: it is left
     * to it, the run is forgotten, the read goes on by programmed bytes. */
    for(unsigned target = 0; target < 3u; ++target) {
        fresh(true, false);
        mon.event = FOREIGN; mon.target = target;
        wipe();
        int32_t token = ask(45001u, 16, OUTPUT);
        CHECK(drive(token, BY_IRQ | BY_CALL) == KUI_GD_COMPLETED);
        compared(45001u, 16, OUTPUT);
        over();
        CHECK(kui_sci_stream_stats()->foreign == 1u && m.sar == 0x0c200000u);
        CHECK(!run_flags() && kui_sci_stream_stats()->polled > 10u);
    }
    /* The channel is another owner's from the start: no run begins. */
    fresh(true, false);
    m.sar = UINT32_C(0x0c123450); m.dar = UINT32_C(0x0c156780); m.tcr = 0x345u; m.chcr = 1u;
    wipe();
    int32_t token = ask(45001u, 8, OUTPUT);
    CHECK(drive(token, BY_CALL) == KUI_GD_COMPLETED);
    compared(45001u, 8, OUTPUT);
    over();
    CHECK(!receptions() && m.sar == UINT32_C(0x0c123450) && m.dar == UINT32_C(0x0c156780) &&
          m.tcr == 0x345u && m.chcr == 1u);
    /* The port fails during a run's reception: the read fails, and nothing
     * more is stored. */
    for(unsigned target = 0; target < 3u; ++target) {
        fresh(true, false);
        mon.event = FAULT; mon.target = target;
        wipe();
        token = ask(45001u, 64, OUTPUT);
        CHECK(drive(token, BY_IRQ | BY_CALL) == KUI_GD_FAILED);
        over(); hw.frozen = true;
        for(unsigned i = 0; i < 8u; ++i) { elapse(); (void)sci_irq(0x4e0u); (void)gd(KUI_GD_EXEC, 0u, 0u); }
        CHECK(!kui_sci_stream_busy() && !run_flags());
        hw.frozen = false;
    }
    /* A receiver that stops clocking in a run's reception: a waiting call
     * ends it as a lost byte would, and the read goes on. */
    fresh(true, false);
    mon.event = STALL; mon.target = 2u;
    wipe();
    token = ask(45001u, 64, OUTPUT);
    int32_t status = KUI_GD_PROCESSING;
    for(unsigned round = 0; round < 4000u && status == KUI_GD_PROCESSING; ++round) {
        if(m.stall && round > 40u && !m.rx) m.stall = false; /* it ended there */
        if(kui_sci_stream_busy() && !m.stall) { elapse(); irq(round); }
        status = call(KUI_GD_CHECK, (uint32_t)token, STATUS);
    }
    CHECK(status == KUI_GD_COMPLETED);
    compared(45001u, 64, OUTPUT);
    over();
    CHECK(!kui_sci_stream_stats()->crc_errors && !kui_sci_stream_stats()->token_errors);
    ++total.cases;
}

/* ---- 4. Reads that end before their end ---- */
static void cancelled(void) {
    for(unsigned how = 0; how < 3u; ++how)
        for(unsigned depth = 1; depth < 6u; ++depth) {
            fresh(true, false);
            wipe();
            int32_t token = ask(45001u, 64, OUTPUT);
            for(unsigned i = 0; i < depth; ++i) { elapse(); irq(i); }
            /* A run's reception is in flight as the game cancels. */
            CHECK((run_flags() & RUN_FLAG) && kui_sci_stream_busy() && R.engine.cursor.done < 64u);
            if(depth & 1u) elapse();
            CHECK(!gd(how == 0u ? KUI_GD_ABORT : how == 1u ? KUI_GD_INIT : KUI_GD_RESET,
                how == 0u ? (uint32_t)token : 0u, 0u));
            over(); hw.frozen = true;
            const unsigned writes = hw.writes, stores = total.stores;
            CHECK(!run_flags() && !kui_sci_stream_busy() && !R.engine.active);
            for(unsigned i = 0; i < 8u; ++i) { elapse(); (void)sci_irq(0x4e0u); (void)gd(KUI_GD_EXEC, 0u, 0u); }
            CHECK(hw.writes == writes && total.stores == stores && !kui_sci_stream_busy());
            /* A reception that was stopped lost no byte. */
            CHECK(!kui_sci_stream_stats()->overruns && !kui_sci_stream_stats()->foreign);
            hw.frozen = false;
            /* The game takes note of its cancelled command; the next read is
             * a read like any other. */
            (void)gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
            if(how != 1u) read_clean(45020u, 30, OUTPUT + 4u, BY_IRQ | BY_CALL);
        }
    ++total.cases;
}
/* A read that fails while its run's reception is in flight, on any block
 * an interrupt entry delivers: the run is dropped by the next visit at the
 * latest, before another reception is started, and the read after it, which
 * begins at the very block the run was at, stores only into its own
 * destination. */
static void dead_read(void) {
    for(unsigned nth = 1; nth <= 8u; ++nth) {
        fresh(true, false);
        wipe();
        int32_t token = ask(45001u, 64, OUTPUT);
        elapse(); irq(0);
        elapse(); irq(1);
        CHECK((run_flags() & RUN_FLAG) && kui_sci_stream_busy());
        mon.fail_write = nth;
        elapse(); irq(2);
        CHECK(R.engine.failed == KUI_GD_ERROR_MEMORY);
        const uint32_t done = R.engine.cursor.done;
        /* The reception that was in flight ends and its interrupt comes
         * before the game has asked: nothing more is started (the monitor's
         * rule), and the run is gone. */
        const unsigned started = total.receptions;
        for(unsigned i = 0; i < 3u; ++i) { elapse(); (void)sci_irq(0x4e0u); }
        CHECK(total.receptions == started && !run_flags() && !kui_sci_stream_busy());
        CHECK(call(KUI_GD_CHECK, (uint32_t)token, STATUS) == KUI_GD_FAILED);
        over(); hw.frozen = true;
        CHECK(!run_flags() && !kui_sci_stream_busy());
        for(unsigned i = 0; i < 6u; ++i) { elapse(); (void)sci_irq(0x4e0u); (void)gd(KUI_GD_EXEC, 0u, 0u); }
        hw.frozen = false;
        read_clean(45001u + done, 20, OUTPUT + 0x20000u, BY_IRQ | BY_CALL);
    }
    ++total.cases;
}
/* A block received alone and never taken, a run that then uses its receive
 * area, and a read that asks for that block again: it is read again. */
static void stale_block(void) {
    for(unsigned how = 0; how < 2u; ++how) {
        fresh(true, false);
        wipe();
        /* Cancelled with the read's first block, which is always received
         * alone, in flight. */
        int32_t token = ask(45001u, 2, OUTPUT);
        CHECK(kui_sci_stream_busy() && !run_flags());
        CHECK(!gd(KUI_GD_ABORT, (uint32_t)token, 0u));
        over();
        elapse(); (void)sci_irq(0x4e0u); (void)gd(KUI_GD_EXEC, 0u, 0u); /* it arrives, for nobody */
        CHECK(!kui_sci_stream_busy());
        CHECK(R.shared.stream.ready[0] || R.shared.stream.ready[1]);
        (void)gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
        if(how) {
            /* A read elsewhere, cancelled once its run has lifted blocks
             * into both areas: neither counts as holding a received block. */
            token = ask(45030u, 30, OUTPUT);
            for(unsigned i = 0; i < 3u; ++i) { elapse(); irq(i); }
            CHECK(lifted() >= 2u && (run_flags() & RUN_FLAG));
            CHECK(!gd(KUI_GD_ABORT, (uint32_t)token, 0u));
            over();
            CHECK(!R.shared.stream.ready[0] && !R.shared.stream.ready[1]);
            (void)gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
        } else {
            read_clean(45030u, 30, OUTPUT, BY_IRQ | BY_CALL);
            CHECK(!R.shared.stream.ready[0] && !R.shared.stream.ready[1]);
        }
        read_clean(45001u, 2, OUTPUT + 4u, BY_IRQ | BY_CALL);
        read_clean(45001u, 30, OUTPUT, BY_IRQ);
    }
    ++total.cases;
}

/* A block of a run that fails its check is lifted into the receive area
 * that does not hold the block taken before it: that one is still held as
 * it was, and a read that begins with it gets it right. */
static void kept_block(void) {
    for(unsigned sector = 5; sector < 9u; ++sector) {
        fresh(true, false);
        /* The block behind the first of a sector. */
        const uint32_t x = first_block() + sector * 4u + 1u;
        card.corrupt_lba = x; card.corrupt_count = 1u;
        wipe();
        const int32_t token = ask(45001u, 64, OUTPUT);
        for(unsigned i = 0; i < 40u && !kui_sci_stream_stats()->crc_errors; ++i) { elapse(); irq(i); }
        CHECK(kui_sci_stream_stats()->crc_errors == 1u && R.engine.cursor.block == x && lifted() >= 8u);
        CHECK(!gd(KUI_GD_ABORT, (uint32_t)token, 0u));
        over();
        (void)gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
        const unsigned kept = kui_sci_stream_stats()->kept;
        read_clean(45000u + sector, 2, OUTPUT + 4u, BY_IRQ | BY_CALL);
        CHECK(kui_sci_stream_stats()->kept == kept + 1u);
    }
    ++total.cases;
}

/* ---- 5. The interrupt's bound ---- */
static void interrupt_bound(void) {
    /* A call that stops at its 20 blocks leaves blocks of a reception
     * unread. The interrupt entries behind it deliver eight each while a
     * reception is in flight, and those left over with the run's last
     * reception, where nothing is in flight until the entry has started the
     * next: never more than 15. */
    unsigned most = 0;
    for(unsigned cooked = 0; cooked < 2u; ++cooked)
        for(unsigned calls = 1; calls < 6u; ++calls)
            for(unsigned longer = 0; longer < 2u; ++longer) {
                fresh(cooked, false);
                if(longer) { gap_rule = once_longer; rule_lba = first_block() + 40u + calls * 9u; rule_fill = 5u; }
                wipe();
                const int32_t token = ask(45001u, 64, OUTPUT);
                int32_t status = KUI_GD_PROCESSING;
                for(unsigned i = 0; i < calls && status == KUI_GD_PROCESSING; ++i)
                    status = call(KUI_GD_CHECK, (uint32_t)token, STATUS);
                for(unsigned round = 0; round < 4000u && status == KUI_GD_PROCESSING; ++round) {
                    if(kui_sci_stream_busy()) {
                        elapse();
                        const unsigned before = R.engine.stats.irq_blocks;
                        irq(round);
                        if(R.engine.stats.irq_blocks - before > most) most = R.engine.stats.irq_blocks - before;
                    } else status = call(KUI_GD_CHECK, (uint32_t)token, STATUS);
                }
                CHECK(status == KUI_GD_COMPLETED);
                compared(45001u, 64, OUTPUT);
                over();
            }
    if(getenv("RUN_CHECK_TRACE")) fprintf(stderr, "most blocks in one interrupt entry: %u\n", most);
    CHECK(most > 8u && most <= IRQ_MOST);
    ++total.cases;
}

/* ---- 6. The driver's own answers ---- */
static void driver_answers(void) {
    fresh(true, false);
    /* A run's room: two blocks and the four bytes around them at least. */
    CHECK(!kui_sci_stream_runs(0u) && !kui_sci_stream_runs(513u + 516u + 3u) && kui_sci_stream_runs(513u + 516u + 4u));
    /* No run from a stream that is not paused in front of the block. */
    CHECK(kui_sci_stream_run(first_block(), OUTPUT, 8192u) == KUI_SCI_STREAM_PENDING && !receptions());
    wipe();
    const int32_t token = ask(45001u, 64, OUTPUT);
    elapse(); irq(0);
    CHECK((run_flags() & RUN_FLAG) && kui_sci_stream_busy());
    /* While a run exists nothing is fetched past it, and none is started. */
    CHECK(kui_sci_stream_fetch(R.shared.stream.position, 65536u, false) == KUI_SCI_STREAM_BUSY);
    CHECK(kui_sci_stream_run(R.shared.stream.position, OUTPUT + 0x8000u, 8192u) == KUI_SCI_STREAM_PENDING);
    /* A stop drops the run, stops the channel and the card. */
    const unsigned stops = card.cmd12;
    CHECK(!gd(KUI_GD_ABORT, (uint32_t)token, 0u));
    over(); hw.frozen = true;
    CHECK(kui_sci_stream_stop() == KUI_SCI_STREAM_OK && card.cmd12 == stops + 1u && !card.streaming);
    CHECK(!run_flags() && !kui_sci_stream_busy());
    hw.frozen = false;
    (void)gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
    read_clean(45001u, 64, OUTPUT, BY_IRQ | BY_CALL);
    /* The driver by hand, with no read of the scheduler's: the card is
     * paused behind the last block read. */
    enum { PAUSED = 1 };
    const uint32_t p = R.shared.stream.position;
    CHECK(R.shared.stream.state == PAUSED && p == first_block() + 4u + 256u);
    memset(mon.purged, 0, sizeof(mon.purged));
    mon.begin = PHYS(OUTPUT); mon.end = mon.begin + 4096u; mon.edge = mon.begin; mon.index = 0; mon.bare = true;
    /* Not at another block, and not with room for one block only. */
    CHECK(kui_sci_stream_run(p + 1u, OUTPUT, 1536u) == KUI_SCI_STREAM_PENDING);
    CHECK(kui_sci_stream_run(p, OUTPUT, 1032u) == KUI_SCI_STREAM_PENDING && !run_flags());
    const unsigned runs = receptions(), starts = card.cmd18;
    mon.room = 1536u;
    CHECK(kui_sci_stream_run(p, OUTPUT, 1536u) == KUI_SCI_STREAM_OK && receptions() == runs + 1u);
    CHECK(kui_sci_stream_busy() && (run_flags() & RUN_FLAG) && mon.last_bytes == 513u + 516u);
    CHECK(kui_sci_stream_fetch(p, 65536u, false) == KUI_SCI_STREAM_BUSY);
    CHECK(kui_sci_stream_run(p, OUTPUT, 1536u) == KUI_SCI_STREAM_PENDING);
    elapse();
    CHECK(kui_sci_stream_wait() == KUI_SCI_STREAM_OK);
    /* It has ended with both blocks unread: the run is still there, nothing
     * is fetched past it and none is started over it. */
    CHECK(!kui_sci_stream_busy() && (run_flags() & RUN_FLAG) && run_have() == 1u + 1029u + 1u);
    CHECK(kui_sci_stream_fetch(p, 65536u, false) == KUI_SCI_STREAM_BUSY);
    CHECK(kui_sci_stream_fetch(p + 2u, 65536u, false) == KUI_SCI_STREAM_BUSY);
    CHECK(kui_sci_stream_run(p, OUTPUT + 2048u, 1536u) == KUI_SCI_STREAM_PENDING);
    CHECK(card.cmd18 == starts && receptions() == runs + 1u && R.shared.stream.position == p);
    for(unsigned i = 0; i < 2u; ++i) {
        enum kui_sci_stream_result result = KUI_SCI_STREAM_RESET;
        const uint8_t *block = kui_sci_stream_take(p + i, &result);
        CHECK(block && result == KUI_SCI_STREAM_OK && !memcmp(block, image_card + (p + i) * 512u, 512u));
    }
    /* Taken to its last block, it is gone and the card is paused behind it. */
    CHECK(!run_flags() && R.shared.stream.state == PAUSED && R.shared.stream.position == p + 2u);
    /* A stop with a run's reception in flight: the run is dropped, the
     * channel stopped and the card stopped, and nothing is stored after. */
    mon.edge = mon.begin; mon.room = 4096u;
    memset(mon.purged, 0, sizeof(mon.purged));
    CHECK(kui_sci_stream_run(p + 2u, OUTPUT, 4096u) == KUI_SCI_STREAM_OK && kui_sci_stream_busy());
    const unsigned stopped = card.cmd12, stores = total.stores;
    hw.frozen = true;
    CHECK(kui_sci_stream_stop() == KUI_SCI_STREAM_OK && card.cmd12 == stopped + 1u && !card.streaming);
    CHECK(!run_flags() && !kui_sci_stream_busy() && R.shared.stream.state != PAUSED);
    for(unsigned i = 0; i < 4u; ++i) { elapse(); (void)sci_irq(0x4e0u); }
    CHECK(total.stores == stores && !kui_sci_stream_stats()->overruns);
    hw.frozen = false; mon.bare = false;
    over();
    read_clean(45001u, 64, OUTPUT, BY_IRQ | BY_CALL);
    ++total.cases;
}

/* ---- 7. A destination's ends ---- */
static void ends(void) {
    /* Every place a destination can begin and end in a cache line, with
     * both sector sizes: a run keeps to the whole lines between. */
    static const unsigned counts[] = {1, 2, 3, 4, 5, 6, 7, 9, 12};
    static const unsigned hows[] = {BY_IRQ, BY_CALL, BY_IRQ | BY_CALL, BY_IRQ | BY_CALL | EARLY, BY_CALL | EARLY};
    unsigned n = 0;
    for(unsigned cooked = 0; cooked < 2u; ++cooked)
        for(unsigned raw = 0; raw < 2u - cooked; ++raw) {
            fresh(cooked, false);
            if(raw) mode(2352);
            for(uint32_t d = 0; d < 32u; d += 2u)
                for(unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c, ++n)
                    read_clean(45001u + (n % 9u) * 7u, counts[c], OUTPUT + d, hows[n % 5u]);
            ++total.cases;
        }
    /* Reads in which a reception would be a block longer if the
     * destination's last, partial cache line could be used (found by
     * search on this model): it is not used. */
    static const struct { uint8_t raw, count, d, sector; } tight[] = {
        {0, 5, 18, 2}, {0, 5, 30, 2}, {0, 6, 28, 2}, {0, 7, 10, 2}, {0, 3, 24, 12}, {0, 5, 12, 12}, {0, 3, 12, 17},
        {0, 10, 22, 19}, {0, 1, 18, 22}, {0, 2, 30, 22}, {0, 8, 26, 24},
        {1, 8, 18, 1}, {1, 3, 4, 4}, {1, 8, 14, 11}, {1, 7, 10, 12}, {1, 9, 6, 13}, {1, 1, 2, 16}, {1, 2, 22, 20}, {1, 5, 8, 24},
    };
    for(unsigned i = 0; i < sizeof(tight) / sizeof(tight[0]); ++i) {
        fresh(false, false);
        if(tight[i].raw) mode(2352);
        const unsigned before = total.tight_ends;
        read_clean(45000u + tight[i].sector, tight[i].count, OUTPUT + tight[i].d, BY_IRQ);
        CHECK(total.tight_ends > before);
    }
    ++total.cases;
}

/* ---- 8. A card file in one long piece ---- */
/* What a read of `blocks` card blocks that deliver 512 bytes each takes,
 * from the design: the first block alone unless the card is paused in front
 * of it, then runs for as long as two blocks fit above everything delivered
 * (each run within 65,535 bytes), and the blocks alone that no run has room
 * for. */
static void foreseen(unsigned blocks, uint32_t destination, bool paused, unsigned *alone, unsigned *runs,
                     unsigned *started, unsigned *lifts) {
    const uint32_t begin = PHYS(destination), end = (begin + blocks * 512u) & ~31u;
    unsigned done = 0;
    *alone = *runs = *started = *lifts = 0;
    if(!paused) { ++*alone; ++done; }
    while(done < blocks) {
        const uint32_t to = (begin + done * 512u + 31u) & ~31u;
        uint32_t room = 0;
        if(blocks - done > 1u && to < end) {
            room = (blocks - done) * 516u + 4u;
            if(room > end - to) room = end - to;
            if(room > 65535u) room = 65535u;
        }
        unsigned got = 0;
        for(unsigned k; (k = planned(room)) != 0; room -= 513u + (k - 1u) * 516u + 2u) { ++*started; got += k; }
        if(got) { ++*runs; *lifts += got; done += got; }
        else { ++*alone; ++done; }
    }
}
static void long_pieces(void) {
    static const unsigned hows[] = {BY_IRQ, BY_IRQ | BY_CALL, BY_CALL, BY_IRQ | BY_CALL | EARLY};
    static const uint32_t places[] = {OUTPUT, OUTPUT + 18u, OUTPUT + 2016u};
    for(unsigned h = 0; h < sizeof(hows) / sizeof(hows[0]); ++h) {
        /* Sectors of 2048 bytes, four card blocks each: what the design
         * foresees is what happens, to the block. */
        fresh_long(true);
        uint32_t lba = 45001u;
        static const unsigned counts[] = {250, 3, 40};
        for(unsigned c = 0; c < sizeof(counts) / sizeof(counts[0]); ++c) {
            const struct kui_sci_stream_stats before = *kui_sci_stream_stats();
            const unsigned runs = total.runs, started = receptions(), lifts = lifted();
            unsigned alone_, runs_, started_, lifts_;
            foreseen(counts[c] * 4u, places[(h + c) % 3u], c != 0u, &alone_, &runs_, &started_, &lifts_);
            read_clean(lba, counts[c], places[(h + c) % 3u], hows[h]);
            const struct kui_sci_stream_stats *after = kui_sci_stream_stats();
            if(getenv("RUN_CHECK_TRACE")) fprintf(stderr, "long: %u sectors how %u: alone %u (%u), runs %u (%u), receptions %u (%u), lifted %u (%u)\n",
                counts[c], hows[h], after->blocks + after->polled - before.blocks - before.polled, alone_,
                total.runs - runs, runs_, receptions() - started, started_, lifted() - lifts, lifts_);
            CHECK(after->blocks + after->polled - before.blocks - before.polled == alone_ && total.runs - runs == runs_ &&
                  receptions() - started == started_ && lifted() - lifts == lifts_);
            lba += counts[c];
        }
        /* One start of the card for all of it, no stop, no reception that
         * ended elsewhere than planned; the first read took several runs
         * (each within 65,535 bytes). */
        CHECK(card.cmd18 == 1u && !card.cmd12 && planned_ends() == receptions() && !score());
        ++total.cases;
        /* A 2352-byte image, as 2048 bytes of each sector and whole. */
        fresh_long(false);
        read_clean(45001u, 250, places[h % 3u], hows[h]);
        read_clean(45251u, 40, places[(h + 1u) % 3u], hows[h]);
        mode(2352);
        read_clean(45002u, 251, places[(h + 2u) % 3u], hows[h]);
        CHECK(card.cmd18 == 2u && card.cmd12 == 1u && planned_ends() == receptions() && !score());
        ++total.cases;
    }
}

/* ---- 9. Lost bytes do not count against the card's gap ---- */
static void lost_in_a_row(void) {
    for(unsigned position = 3; position < 4000u; position += 997u) {
        fresh(true, false);
        mon.event = LOSE; mon.target = 1u; mon.last = 9u; mon.position = position;
        wipe();
        const int32_t token = ask(45001u, 64, OUTPUT);
        CHECK(drive(token, BY_IRQ | BY_CALL) == KUI_GD_COMPLETED);
        compared(45001u, 64, OUTPUT);
        over();
        const struct kui_sci_stream_stats *st = kui_sci_stream_stats();
        /* Nine receptions in a row lost a byte, but for those too short to
         * have the place: as many lost bytes counted, as many restarts,
         * and the card's gap is planned with as before. */
        const unsigned lost = mon.lost;
        if(getenv("RUN_CHECK_TRACE")) fprintf(stderr, "in a row: position %u: lost %u overruns %u crc %u token %u cmd18 %u\n",
            position, lost, st->overruns, st->crc_errors, st->token_errors, card.cmd18);
        CHECK(lost >= 6u && st->overruns == lost && !st->crc_errors && !st->token_errors && card.cmd18 == 1u + lost);
        CHECK(gap_code() == 2u && !score() && !R.shared.service.error);
        mon.event = NONE;
        read_clean(45070u, 30, OUTPUT, BY_IRQ);
        CHECK(planned_ends() + lost == receptions());
    }
    ++total.cases;
}

#ifdef RUN_CHECK_SEARCH
/* Not a check: reads whose run the destination's last line would lengthen. */
static void search(void) {
    for(unsigned cooked = 0; cooked < 2u; ++cooked)
        for(unsigned raw = 0; raw < 2u - cooked; ++raw)
            for(uint32_t lba = 45001u; lba < 45025u; ++lba)
                for(unsigned count = 1; count < 11u; ++count)
                    for(uint32_t d = 2; d < 32u; d += 2u) {
                        fresh(cooked, false);
                        if(raw) mode(2352);
                        const unsigned tight = total.tight_ends;
                        read_clean(lba, count, OUTPUT + d, BY_IRQ);
                        if(total.tight_ends != tight) printf("tight: cooked %u raw %u lba %u count %u d %u\n", cooked, raw, (unsigned)lba, count, (unsigned)d);
                    }
}
#endif
#ifdef RUN_CHECK_COUNT
/* Not a check: what the design does with reads of several lengths, counted
 * on the model. Each counted read follows a read that ended one sector
 * before it, as a game's reads in a row do; the first line of each kind is
 * a read that has to start the card. */
static void counting(void) {
    static const unsigned counts[] = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 64, 100, 128, 200, 250};
    static const unsigned hows[] = {BY_IRQ, BY_IRQ | BY_CALL};
    for(unsigned kind = 0; kind < 3u; ++kind)
        for(unsigned h = 0; h < 2u; ++h)
            for(unsigned c = 0; c <= sizeof(counts) / sizeof(counts[0]); ++c) {
                const bool cold = c == sizeof(counts) / sizeof(counts[0]);
                const unsigned count = cold ? 64u : counts[c];
                fresh_long(kind == 0u);
                if(kind == 2u) mode(2352);
                if(!cold) read_clean(45001u, 2, OUTPUT, hows[h]);
                const struct kui_sci_stream_stats before = *kui_sci_stream_stats();
                unsigned by[9];
                memcpy(by, total.by_blocks, sizeof(by));
                const unsigned runs = total.runs, started = receptions(), lifts = lifted(), early = total.early;
                const unsigned cmd18 = card.cmd18;
                read_clean(cold ? 45001u : 45003u, count, OUTPUT, hows[h]);
                const struct kui_sci_stream_stats *after = kui_sci_stream_stats();
                printf("COUNT kind %u how %u cold %u sectors %u alone %u early %u kept %u runs %u receptions %u lifted %u by",
                    kind, hows[h], cold, count, after->blocks + after->polled - before.blocks - before.polled,
                    total.early - early, after->kept - before.kept, total.runs - runs, receptions() - started, lifted() - lifts);
                for(unsigned n = 2; n <= 8u; ++n) printf(" %u", total.by_blocks[n] - by[n]);
                printf(" cmd18 %u\n", card.cmd18 - cmd18);
            }
}
#endif

int main(void) {
#ifndef KUI_STANDALONE_DEMAND_ASAN
    void *mapped = mmap((void *)(uintptr_t)UINT32_C(0x8c000000), UINT32_C(0x200000),
        PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    CHECK(mapped == (void *)(uintptr_t)UINT32_C(0x8c000000));
#endif
    (void)standalone_demand_main;
#ifdef RUN_CHECK_COUNT
    counting();
    return 0;
#endif
#ifdef RUN_CHECK_SEARCH
    search();
    return 0;
#endif
    clean_runs();
    gaps();
    card_errors();
    channel_and_port();
    cancelled();
    dead_read();
    stale_block();
    kept_block();
    interrupt_bound();
    driver_answers();
    ends();
    long_pieces();
    lost_in_a_row();
#ifndef RUN_CHECK_QUICK
    lost_bytes();
#else
    (void)lost_bytes;
#endif
    printf("RUN_CHECK_JSON {\"checks\":%u,\"cases\":%u,\"reads\":%u,\"run_receptions\":%u,"
        "\"receptions_by_blocks\":[%u,%u,%u,%u,%u,%u,%u,%u],\"bytes_stored\":%u,\"lines_purged\":%u,"
        "\"delivered_writes\":%u,\"visits\":%u,\"most_blocks_in_one_interrupt\":%u,"
        "\"most_bytes_unread\":%u,\"lost_byte_positions\":%u,\"blocks_alone_started_early\":%u,"
        "\"runs\":%u,\"receptions_the_last_line_would_have_lengthened\":%u,\"waits_in_calls\":%u,"
        "\"hardware_executed\":false}\n",
        checks, total.cases, total.reads, total.receptions,
        total.by_blocks[0], total.by_blocks[2], total.by_blocks[3], total.by_blocks[4], total.by_blocks[5],
        total.by_blocks[6], total.by_blocks[7], total.by_blocks[8], total.stores, total.lines,
        total.writes, total.visits, total.max_irq, total.max_have, total.lost_positions, total.early,
        total.runs, total.tight_ends, total.waits);
    return 0;
}
