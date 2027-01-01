/* SPDX-License-Identifier: GPL-3.0-only */
/* Host check of the Windows CE music's runs: the music transport and SCI3's
 * Windows CE form as built, on the SCI, DMA and card model. A host test on a
 * model, not a console result. docs/wince-music-runs.md.
 *
 * The source worker submits job after job of a fragmented audio track and
 * visits them; wherever it has interrupts enabled the model may let the
 * reception go on, raise the reader's interrupt, or let the game read its own
 * blocks through the same card. Every job's audio, and every block the game
 * reads, is compared with the card's. The bank is read through a cache that
 * keeps a line as it was first read, so a line read before the channel had
 * finished it shows. */
#define MODEL_SLOW_RECEIVE 1
#include "sci3_model.h"
#include "sci_sd_bus.h"
#include "retail_async.h"
#include "kui/armada_ce_stream_model.h"
#include "kui/armada_ce_stream_seed.h"
#include "kui/armada_ce_stream_transport.h"
#include "kui/retail_image.h"

#define LIMIT 65536u
#define JOB KUI_ARMADA_CE_STREAM_BATCH_SECTORS
#define JOB_BYTES (JOB * KUI_GAME_RAW_BYTES)
#define TRACK_LBA 300u
#define TRACK_SECTORS 4000u
#define BANK KUI_ARMADA_CE_STREAM_WORK_BEGIN
#define BANK_BYTES (KUI_ARMADA_CE_STREAM_WORK_END - KUI_ARMADA_CE_STREAM_WORK_BEGIN)
static unsigned checks;
#define CHECK(x) do { ++checks; if(!(x)) { \
    fprintf(stderr, "seed %u line %d: %s\n", (unsigned)seed_now, __LINE__, #x); abort(); } } while(0)
static uint32_t seed_now, rng;
static uint32_t rnd(uint32_t n) {
    rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
    return rng % n;
}

struct kui_retail_async_region kui_retail_async_region __attribute__((aligned(32)));
#define R kui_retail_async_region
#define E R.engine
bool sci3_host_held(void) { return R.shared.port.acquired; }
static uint8_t area0[KUI_SCI_STREAM_AREA_BYTES] __attribute__((aligned(32)));
static uint8_t area1[KUI_SCI_STREAM_AREA_BYTES] __attribute__((aligned(32)));
static struct kui_loader_sd sd;
static struct kui_retail_manifest manifest;
static struct kui_retail_image image;
static struct { uint8_t before[64], bytes[JOB_BYTES], after[64]; } raw;
static uint8_t expected[JOB_BYTES];

/* The bank: memory the channel writes, and the lines the CPU has read. */
static uint8_t bank[BANK_BYTES] __attribute__((aligned(32))), cache[BANK_BYTES];
static bool cached[BANK_BYTES / 32u];
static uint32_t purged_at, purged;
static struct {
    bool hooked, masked, worker, game;
    uint32_t irqs, reads, game_blocks, runs, blocks_receptions, slow_runs, max_masked;
    uint32_t loss_odds, corrupt_odds, token_odds, game_odds;
    uint32_t block_loss; /* pace(): one block in this many loses a byte at 12.5 MHz */
} w;

static int card_block(void *context, uint32_t lba, uint8_t out[512]) {
    (void)context;
    for(unsigned i = 0; i < 512u; ++i) out[i] = data_at(lba, i);
    return 0;
}

/* ---- the bus the low reader publishes ---- */
static bool open_bus(void) {
    if(kui_sci_sd_acquire() != KUI_LOADER_SD_OK) return false;
    E.opened = kui_sci_stream_open(&sd, area0, area1, false) == KUI_SCI_STREAM_OK;
    return E.opened;
}
static void hook(void) { w.hooked = true; }
static void unhook(void) { w.hooked = false; }
static void wake(void) {}
static enum kui_sci_stream_result fetch(uint32_t lba, uint32_t limit, bool polled) {
    m.rx_total = 0;
    m.loss_armed = w.loss_odds && !rnd(w.loss_odds * 16u);
    m.loss_at = rnd(513);
    if(w.block_loss) m.loss_armed = !rnd(w.block_loss);
    enum kui_sci_stream_result r = kui_sci_stream_fetch(lba, limit, polled);
    if(w.block_loss && m.rx_brr) m.loss_armed = false;
    if(!w.game) ++w.blocks_receptions;
    return r;
}
static enum kui_sci_stream_result run(uint32_t lba, uint32_t base, uint32_t bytes, bool slow) {
    CHECK(base >= BANK && base - BANK <= BANK_BYTES && bytes <= BANK_BYTES - (base - BANK) && !(bytes & 31u));
    CHECK(purged_at == base - BANK && purged >= bytes);
    CHECK(!E.active);
    purged = 0;
    if(w.corrupt_odds && !rnd(w.corrupt_odds)) { card.corrupt_lba = lba + rnd(80); card.corrupt_count = 1; }
    if(w.token_odds && !rnd(w.token_odds)) { card.bad_token_lba = lba + rnd(80); card.bad_token_count = 1; }
    m.rx_total = bytes;
    m.loss_armed = w.loss_odds && !rnd(w.loss_odds);
    m.loss_at = rnd(2) ? rnd(bytes) : rnd(3000);
    if(w.block_loss) {
        uint32_t good = 0;
        while(rnd(w.block_loss)) ++good;
        m.loss_at = good * 515u + rnd(515); m.loss_armed = !slow && m.loss_at < bytes;
    }
    enum kui_sci_stream_result r = kui_sci_stream_run(lba, base, bytes, slow);
    if(kui_sci_stream_busy()) {
        ++w.runs; w.slow_runs += slow;
        CHECK(m.rx_brr == slow && (m.scmr & 8u));
    }
    return r;
}
static const struct kui_armada_ce_stream_bus bus = {
    KUI_ARMADA_CE_STREAM_BUS_VERSION, sizeof(struct kui_armada_ce_stream_bus), &R,
    open_bus, hook, unhook, wake, kui_sci_stream_busy, kui_sci_stream_ready, kui_sci_stream_poll,
    kui_sci_stream_wait, fetch, kui_sci_stream_take, kui_sci_stream_discard,
    kui_sci_stream_token_budget, run, kui_sci_stream_stored
};
static uintptr_t event(uint32_t e, uintptr_t argument) {
    return kui_armada_ce_stream_transport_event(e, argument);
}

/* ---- the game: a read of its own blocks, as the low reader's loop does ---- */
static void game_read(void) {
    uint32_t lba = 50000u + rnd(1000), left = 1u + rnd(40);
    w.game = true;
    ++w.reads;
    E.active = 1; E.failed = 0; ++E.token;
    R.shared.service.pending = 1; R.shared.service.token = E.token;
    if(!E.opened) CHECK(open_bus());
    unsigned guard = 0;
    while(left) {
        CHECK(++guard < 4000u);
        E.cursor.block = lba; E.cursor.run = left;
        E.in_irq = !rnd(2);
        kui_sci_stream_token_budget(E.in_irq != 0);
        if(!event(KUI_ARMADA_CE_STREAM_BUS_DATA_ENTER, !E.in_irq)) {
            /* The music's block is still coming in. */
            (void)event(KUI_ARMADA_CE_STREAM_BUS_IRQ, 0);
            continue;
        }
        enum kui_sci_stream_result r = KUI_SCI_STREAM_OK;
        if(kui_sci_stream_busy()) r = kui_sci_stream_wait();
        struct kui_armada_ce_stream_data_take held = {lba, KUI_SCI_STREAM_PENDING, 0, NULL};
        const uint8_t *block;
        if(event(KUI_ARMADA_CE_STREAM_BUS_DATA_TAKE, (uintptr_t)&held)) {
            block = held.block; r = (enum kui_sci_stream_result)held.result;
        } else block = kui_sci_stream_take(lba, &r);
        if(block) {
            for(unsigned i = 0; i < 512u; ++i) if(block[i] != data_at(lba, i)) CHECK(!"the game's block");
            ++lba; --left; ++w.game_blocks;
            E.cursor.block = lba; E.cursor.run = left;
            if(!left) E.active = 0;
            (void)event(KUI_ARMADA_CE_STREAM_BUS_DATA_BLOCK, 0);
            E.in_irq = 0;
            continue;
        }
        (void)fetch(lba, LIMIT, false);
        E.in_irq = 0;
    }
    R.shared.service.pending = 0;
    E.in_irq = 0;
    (void)event(KUI_ARMADA_CE_STREAM_BUS_IDLE, 0);
    w.game = false;
}
/* Wherever the worker has interrupts enabled. */
static void interrupts(void) {
    CHECK(!w.masked);
    if(!w.worker) return;
    w.masked = true;
    /* The reader's vector: an overrun raises it wherever it is hooked. */
    if(kui_sci_stream_busy() && !rnd(4)) (void)kui_sci_stream_stored(); /* time passes */
    if((m.ssr & F_ORER) && kui_sci_stream_busy()) {
        CHECK(w.hooked); ++w.irqs;
        CHECK(event(KUI_ARMADA_CE_STREAM_BUS_IRQ, 0));
    }
    if(w.game_odds && !rnd(w.game_odds)) game_read();
    w.masked = false;
}
uint32_t kui_armada_ce_run_test_mask(void) { CHECK(!w.masked); w.masked = true; return 1; }
void kui_armada_ce_run_test_unmask(uint32_t sr) { CHECK(w.masked && sr == 1); w.masked = false; interrupts(); }
void kui_armada_ce_run_test_purge(uint32_t at, uint32_t bytes) {
    CHECK(!(m.rx && (m.scmr & 8u)) && !((at | bytes) & 31u) && bytes <= BANK_BYTES - at);
    memset(cached + at / 32u, 0, bytes / 32u);
    purged_at = at; purged = bytes;
}
uint8_t kui_armada_ce_run_test_byte(uint32_t at) {
    CHECK(at < BANK_BYTES);
    if(!cached[at / 32u]) { memcpy(cache + (at & ~31u), bank + (at & ~31u), 32); cached[at / 32u] = true; }
    if(!w.masked && !rnd(64)) interrupts();
    return cache[at];
}
const uint8_t *kui_armada_ce_run_test_block(uint32_t at) {
    static uint8_t block[514];
    for(unsigned i = 0; i < 514u; ++i) block[i] = kui_armada_ce_run_test_byte(at + i);
    return block;
}

/* ---- one disc, one worker ---- */
static void disc(void) {
    memset(&manifest, 0, sizeof(manifest));
    manifest.card_sectors = 100000u;
    manifest.partition_start = 50u; manifest.partition_end = 99000u;
    manifest.storage_transport = KUI_STORAGE_SCI; manifest.reader = KUI_RETAIL_READER_ASYNC;
    manifest.track_count = 2u;
    manifest.session_lba = manifest.boot_lba = 45000u; manifest.boot_bytes = 2048u;
    strcpy(manifest.title, "Music runs test"); strcpy(manifest.bootfile, "0WINCEOS.BIN");
    const uint32_t start[2] = {TRACK_LBA, 45000u}, end[2] = {TRACK_LBA + TRACK_SECTORS, 45002u};
    const uint32_t offset = rnd(2) ? rnd(512) : 0;
    uint32_t physical = 100u;
    for(unsigned i = 0; i < 2u; ++i) {
        struct kui_retail_track *t = &manifest.slots[i].track;
        uint32_t at = i ? 0 : offset, blocks = (at + (end[i] - start[i]) * 2352u + 511u) / 512u;
        *t = (struct kui_retail_track){.start_lba = start[i], .end_lba = end[i],
            .first_extent = (uint16_t)((2u + manifest.extent_count) | ((at & 255u) << 8)),
            .control = (uint8_t)((i ? 4u : 0u) | (at > 255u ? KUI_RETAIL_TRACK_OFFSET_HIGH : 0u))};
        for(uint32_t n = 0; n < blocks;) {
            uint32_t take = manifest.extent_count > 40u ? blocks : rnd(3) ? 1u + rnd(900) : 1u + rnd(8);
            if(take > blocks - n) take = blocks - n;
            manifest.slots[2u + manifest.extent_count++].extent = (struct kui_retail_extent){n, physical, take};
            ++t->extent_count;
            n += take; physical += take + 1u + rnd(50);
        }
    }
    CHECK(physical < 50000u && kui_retail_manifest_validate(&manifest) == KUI_GAME_OK);
    CHECK(kui_retail_image_init(&image, &manifest, card_block, NULL) == KUI_GAME_OK);
}
static void start(void) {
    memset(&R, 0, sizeof(R)); memset(&w, 0, sizeof(w));
    model_reset();
    m.areas[0] = area0; m.areas[1] = area1;
    m.extra = bank; m.extra_addr = BANK; m.extra_bytes = sizeof(bank);
    memset(bank, 0, sizeof(bank)); memset(cached, 0, sizeof(cached));
    memset(&sd, 0, sizeof(sd));
    sd.blocks = card.blocks; sd.high_capacity = card.high_capacity; sd.ready = true;
    purged = 0;
    disc();
    memset(&raw, 0xa5, sizeof(raw));
    kui_armada_ce_stream_transport_test_reset();
    CHECK(kui_armada_ce_stream_transport_init(&manifest, (uintptr_t)raw.bytes, (uintptr_t)raw.bytes + JOB_BYTES));
    CHECK(event(KUI_ARMADA_CE_STREAM_BUS_ATTACH, (uintptr_t)&bus) == 1u);
}
static struct kui_armada_ce_stream_transport_snapshot snap(uint32_t epoch) {
    struct kui_armada_ce_stream_transport_snapshot s;
    CHECK(kui_armada_ce_stream_transport_snapshot(epoch, &s) != KUI_ARMADA_CE_STREAM_TRANSPORT_STALE);
    return s;
}
/* The player's source visits (armada_ce_stream_player.c, source_run) until
 * the job ends; the audio in RAW grows only by checked bytes. */
static uint32_t job(uint32_t epoch, uint32_t lba, uint32_t sectors, bool cancel) {
    CHECK(kui_retail_image_read(&image, lba, sectors, KUI_GAME_SECTOR_RAW, expected, sizeof(expected)) == KUI_GAME_OK);
    w.masked = true;
    enum kui_armada_ce_stream_transport_status s;
    unsigned tries = 0;
    do {
        (void)kui_armada_ce_stream_transport_pump();
        s = kui_armada_ce_stream_transport_submit(epoch, lba, sectors, (uintptr_t)raw.bytes, JOB_BYTES);
        CHECK(++tries < 1000u);
    } while(s == KUI_ARMADA_CE_STREAM_TRANSPORT_BUSY);
    CHECK(s == KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING);
    w.masked = false;
    uint32_t bytes = 0, stop_at = cancel ? rnd(sectors * 2352u) : ~0u;
    for(unsigned visit = 0;; ++visit) {
        CHECK(visit < 20000u);
        kui_armada_ce_stream_transport_run_visit();
        for(unsigned n = 0; n < 32u; ++n) {
            w.masked = true;
            (void)kui_armada_ce_stream_transport_pump_worker();
            s = kui_armada_ce_stream_transport_snapshot(epoch, &(struct kui_armada_ce_stream_transport_snapshot){0});
            bool more = s == KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING && kui_armada_ce_stream_transport_worker_can_pump();
            w.masked = false;
            interrupts();
            if(!more) break;
        }
        struct kui_armada_ce_stream_transport_snapshot p = snap(epoch);
        CHECK(p.bytes >= bytes && p.bytes <= sectors * 2352u);
        CHECK(!memcmp(raw.bytes + bytes, expected + bytes, p.bytes - bytes));
        bytes = p.bytes;
        if(p.status == KUI_ARMADA_CE_STREAM_TRANSPORT_DONE) {
            CHECK(bytes == sectors * 2352u && !memcmp(raw.bytes, expected, bytes));
            return KUI_ARMADA_CE_STREAM_TRANSPORT_DONE;
        }
        if(p.status != KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING) return p.status;
        if(bytes >= stop_at || (cancel && !rnd(200))) {
            w.masked = true;
            CHECK(kui_armada_ce_stream_transport_cancel(epoch) == KUI_ARMADA_CE_STREAM_TRANSPORT_CANCELLED);
            for(unsigned n = 0; snap(epoch).owner == 2u; ++n) { (void)kui_armada_ce_stream_transport_pump(); CHECK(n < 1000u); }
            CHECK(snap(epoch).bytes == bytes);
            w.masked = false;
            return KUI_ARMADA_CE_STREAM_TRANSPORT_CANCELLED;
        }
        /* sleep(1) */
        for(unsigned n = rnd(6); n; --n) interrupts();
    }
}
static void quiet(void) {
    CHECK(!kui_sci_stream_busy() && !R.shared.port.fault);
    CHECK(m.sar == 0x11111111u && m.dar == 0x22222222u && m.tcr == 0x33u && !m.chcr);
    CHECK(!E.opened || (m.brr == 0 && m.scr == 0x30u && m.scmr == 0 && cs_high()));
    for(unsigned i = 0; i < sizeof(raw.before); ++i) CHECK(raw.before[i] == 0xa5u && raw.after[i] == 0xa5u);
}
static uint32_t total_runs, total_singles, total_irqs, total_reads, total_slow, total_jobs, total_cancelled;
static void life(uint32_t seed) {
    static const uint32_t gaps[] = {1, 1, 1, 2, 8, 100}, firsts[] = {1, 40, 330, 900, 2500};
    static const uint32_t steps[] = {0, 97, 512, 1560, 6000};
    seed_now = seed; rng = seed * 2654435761u + 1u;
    start();
    w.worker = true;
    card.nac = gaps[rnd(6)]; card.nac_first = firsts[rnd(5)]; card.busy = rnd(300);
    m.rx_step = steps[rnd(5)];
    if(rnd(2)) w.loss_odds = 1u + rnd(6);
    if(!rnd(3)) w.corrupt_odds = 1u + rnd(6);
    if(!rnd(3)) w.token_odds = 1u + rnd(6);
    if(rnd(2)) w.game_odds = 40u + rnd(2000);
    uint32_t lba = TRACK_LBA + rnd(1000);
    for(uint32_t epoch = 1; epoch <= 12u; ++epoch) {
        uint32_t sectors = rnd(5) ? JOB : 1u + rnd(JOB);
        uint32_t s = job(epoch, lba, sectors, !rnd(6));
        CHECK(s == KUI_ARMADA_CE_STREAM_TRANSPORT_DONE || s == KUI_ARMADA_CE_STREAM_TRANSPORT_CANCELLED);
        total_cancelled += s == KUI_ARMADA_CE_STREAM_TRANSPORT_CANCELLED;
        ++total_jobs;
        lba = s == KUI_ARMADA_CE_STREAM_TRANSPORT_DONE ? lba + sectors : TRACK_LBA + rnd(3000);
        if(kui_sci_stream_busy()) { w.masked = true; (void)kui_sci_stream_wait(); w.masked = false; }
        quiet();
    }
    total_runs += w.runs; total_singles += w.blocks_receptions; total_irqs += w.irqs;
    total_reads += w.reads; total_slow += w.slow_runs;
}
/* A clean card and an idle game: a job of one extent is one run, one
 * interrupt at most, and no block of its own. */
static void clean(void) {
    seed_now = 0; rng = 77;
    start();
    w.worker = true; m.rx_step = 1560;
    manifest.extent_count = 0;
    unsigned at = 2;
    uint32_t blocks[2] = {(TRACK_SECTORS * 2352u + 511u) / 512u, (2u * 2352u + 511u) / 512u};
    for(unsigned i = 0; i < 2u; ++i) {
        struct kui_retail_track *t = &manifest.slots[i].track;
        t->first_extent = (uint16_t)at; t->extent_count = 1; t->control = i ? 4u : 0u;
        manifest.slots[at++].extent = (struct kui_retail_extent){0, i ? 40000u : 200u, blocks[i]};
        ++manifest.extent_count;
    }
    CHECK(kui_retail_manifest_validate(&manifest) == KUI_GAME_OK);
    CHECK(kui_retail_image_init(&image, &manifest, card_block, NULL) == KUI_GAME_OK);
    for(uint32_t n = 0; n < 50u; ++n)
        CHECK(job(n + 1u, TRACK_LBA + n * JOB, JOB, false) == KUI_ARMADA_CE_STREAM_TRANSPORT_DONE);
    CHECK(*wire_text()); /* only a clean card's bytes, never compared here */
    CHECK(w.runs == 50u && !w.blocks_receptions && w.irqs <= 50u && !R.shared.stream.stats.overruns);
    quiet();
    printf("ok  50 jobs, clean card: %u runs, %u interrupts, no block of its own\n", (unsigned)w.runs, (unsigned)w.irqs);
    /* A read of the game's in the middle of a run ends it at once, and the
     * blocks it had brought are not read again. */
    uint32_t before = card.cmd18;
    CHECK(kui_armada_ce_stream_transport_submit(100u, TRACK_LBA + 900u, JOB, (uintptr_t)raw.bytes, JOB_BYTES) ==
        KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING);
    kui_armada_ce_stream_transport_run_visit();
    CHECK(kui_sci_stream_busy());
    while(kui_sci_stream_stored() < 20000u) {}
    uint32_t stored = kui_sci_stream_stored();
    E.active = 1; ++E.token; R.shared.service.pending = 1; R.shared.service.token = E.token;
    uint32_t clocks = card.clocks;
    CHECK(event(KUI_ARMADA_CE_STREAM_BUS_DATA_ENTER, 0) == 1u && !kui_sci_stream_busy());
    CHECK(card.clocks - clocks <= m.rx_step);
    E.active = 0; R.shared.service.pending = 0;
    (void)event(KUI_ARMADA_CE_STREAM_BUS_IDLE, 0);
    CHECK(kui_sci_stream_busy()); /* the run goes on without the worker */
    kui_armada_ce_stream_transport_run_visit();
    CHECK(snap(100u).bytes + 1024u >= (stored / 515u - 2u) * 512u);
    CHECK(kui_sci_stream_busy() || snap(100u).status == KUI_ARMADA_CE_STREAM_TRANSPORT_DONE);
    CHECK(card.cmd18 == before + 2u);
    printf("ok  a game read ends a run at once; its %u bytes are kept\n", (unsigned)snap(100u).bytes);
}
/* The player's steps a job needs when the worker wakes only every so often
 * (56 ms on average in Armada's play of 21 November 2026, four steps in the
 * 213 ms a job plays): between two steps every reception and interrupt has
 * had its time. One block in block_loss loses a byte at 12.5 MHz; reads,
 * the game's reads between two steps. */
static bool source(uint32_t *epoch, uint32_t *next, uint32_t *bytes) {
    struct kui_armada_ce_stream_transport_snapshot p;
    if(!*epoch || snap(*epoch).status == KUI_ARMADA_CE_STREAM_TRANSPORT_DONE) {
        w.masked = true;
        (void)kui_armada_ce_stream_transport_pump();
        CHECK(kui_armada_ce_stream_transport_submit(*epoch + 1u, *next, JOB, (uintptr_t)raw.bytes, JOB_BYTES) ==
            KUI_ARMADA_CE_STREAM_TRANSPORT_PENDING);
        w.masked = false;
        CHECK(kui_retail_image_read(&image, *next, JOB, KUI_GAME_SECTOR_RAW, expected, sizeof(expected)) == KUI_GAME_OK);
        ++*epoch; *next += JOB; *bytes = 0;
    }
    kui_armada_ce_stream_transport_run_visit();
    for(unsigned n = 0; n < 32u; ++n) {
        w.masked = true;
        (void)kui_armada_ce_stream_transport_pump_worker();
        bool more = kui_armada_ce_stream_transport_worker_can_pump();
        w.masked = false;
        if(!more) break;
    }
    p = snap(*epoch);
    CHECK(p.status != KUI_ARMADA_CE_STREAM_TRANSPORT_IO);
    bool moved = p.bytes != *bytes;
    CHECK(!memcmp(raw.bytes, expected, p.bytes));
    *bytes = p.bytes;
    return moved;
}
static uint32_t pace(uint32_t block_loss, uint32_t reads) {
    seed_now = 1000000u + block_loss * 10u + reads; rng = seed_now;
    start();
    m.rx_step = 97; card.nac = 1; card.nac_first = 330;
    w.block_loss = block_loss;
    uint32_t epoch = 0, next = TRACK_LBA, bytes = 0, steps = 0;
    while(epoch < 201u) {
        ++steps;
        if(source(&epoch, &next, &bytes)) (void)source(&epoch, &next, &bytes);
        w.masked = true;
        for(uint32_t n = 0; n <= reads; ++n) {
            unsigned guard = 0;
            /* A reception's end raises the reader's interrupt. */
            while(kui_sci_stream_busy() && ++guard < 100000u) {
                (void)kui_sci_stream_stored();
                if(!(m.ssr & F_ORER)) continue;
                CHECK(w.hooked); ++w.irqs;
                CHECK(event(KUI_ARMADA_CE_STREAM_BUS_IRQ, 0));
                /* Part of the way into a run, or its end. */
                if(n < reads && !rnd(8)) break;
            }
            if(n < reads) game_read();
        }
        w.masked = false;
    }
    printf("ok  pace: one block in %u lost, %u game reads a step: %u.%02u steps a job, %u.%02u interrupts\n",
        (unsigned)block_loss, (unsigned)reads, (unsigned)(steps / 200u), (unsigned)(steps % 200u / 2u),
        (unsigned)(w.irqs / 200u), (unsigned)(w.irqs % 200u / 2u));
    return steps;
}
int main(int argc, char **argv) {
    const unsigned seeds = argc > 1 ? (unsigned)strtoul(argv[1], NULL, 0) : 1500u;
    clean();
    /* No drop and no read of the game's waits for the worker's next step:
     * 14 is Armada's play of 21 November, 5 its intro movie. */
    static const uint32_t loss[] = {1000000u, 14, 5};
    for(unsigned i = 0; i < 3u; ++i) for(unsigned reads = 0; reads < 3u; ++reads) CHECK(pace(loss[i], reads) <= 300u);
    for(unsigned seed = 1; seed <= seeds; ++seed) life(seed);
    printf("ok  %u lives: %u jobs (%u cancelled), %u runs (%u at 6.25 MHz), %u single receptions, "
        "%u interrupts, %u game reads\n", seeds, (unsigned)total_jobs, (unsigned)total_cancelled, (unsigned)total_runs,
        (unsigned)total_slow, (unsigned)total_singles, (unsigned)total_irqs, (unsigned)total_reads);
    CHECK(total_slow && total_singles && total_cancelled && total_reads);
    printf("Windows CE music runs: %u checks passed\n", checks);
    return 0;
}
