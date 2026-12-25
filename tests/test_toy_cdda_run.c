/* SPDX-License-Identifier: GPL-3.0-only
 * docs/cdda-run-spec.md 11.3: the worker's rules for runs
 * (src/loader/toy_cdda_run.inc), compiled with the worker's definitions and
 * run with a mock receiver and mock low operations.
 *
 * Checked, case by case: 7.1 (a plain read), 7.2 (the guard), 7.3 (HARVEST,
 * with the call rule: a pending run returns at once for any wait), 7.4
 * (BEGIN), 7.6 (the rate rule); 7.5 (the region) as a property over many
 * cursors; and invariant 6.4.1 as an assertion in the mocks: no operation
 * of the low reader's stream is called while a reception is live.
 *
 * A host model: it checks the rules' logic, never bus timing. */
#define _GNU_SOURCE
#include <sys/mman.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* The worker's view of the reader's region, as src/loader/toy_cdda_player.c
 * compiles it. */
#include "kui/vmu_native_background.h"
#ifndef KUI_RETAIL_ASYNC
#define KUI_RETAIL_ASYNC 1
#define KUI_RETAIL_GD_ASYNC 1
#define KUI_RETAIL_TRANSPORT 1
#define KUI_SCI_SD_NO_BLOCK 1
#define KUI_GENERAL_SCI_RESUME_FIX 1
#endif
#include "retail_async.h"
#include "kui/native_readahead.h"
#include "kui/retail_gd.h"
#include "kui/retail_image.h"

#if !KUI_TOY_CDDA_RUN || !KUI_TOY_CDDA_HOOK || !KUI_TOY_WIRE_STREAM
#error "build with -DKUI_TOY_CDDA_RUN=1 and the worker's definitions"
#endif
#ifndef KUI_TOY_CDDA_RUN_FIX
#define KUI_TOY_CDDA_RUN_FIX 0
#endif
#include "toy_cdda_run.inc"

static kui_retail_async_region_type region;
#define R (&region)
#define E (&region.engine)
#define SV (&region.shared.service)
#define ST (&region.shared.stream)
static struct kui_retail_manifest manifest;

/* ---- the read: cooked 2048-byte sectors, four card blocks each, on card
 * blocks that run on from `first` and jump to `jump_to` after `jump_at`
 * (0: no jump). ---- */
static uint32_t extent_first, jump_at, jump_to;
static uint32_t card_of(uint32_t block_index) {
    return jump_at && block_index >= jump_at ? jump_to + (block_index - jump_at) : extent_first + block_index;
}
static uint32_t fed_index;   /* blocks of the read fed */
static void cursor_place(void) {
    struct kui_retail_cursor *c = &E->cursor;
    const uint32_t total = c->count * 4u;
    c->done = fed_index / 4u;
    c->offset = (fed_index % 4u) * 512u;
    c->block = card_of(fed_index);
    uint32_t run = 0;
    for(uint32_t i = fed_index; i < total && card_of(i) == c->block + (i - fed_index); ++i) ++run;
    c->run = run ? run : 1u;
}
static void read_new(uint32_t token, uint32_t sectors, uint32_t first) {
    memset(&region, 0, sizeof region);
    memset(&manifest, 0, sizeof manifest);
    manifest.track_count = 1u;
    manifest.slots[0].track.control = KUI_RETAIL_TRACK_COOKED;
    E->manifest = &manifest;
    E->cursor.manifest = &manifest;
    E->cursor.count = sectors;
    E->cursor.raw = 0u;
    E->cursor.track = 0u;
    extent_first = first; jump_at = jump_to = 0;
    fed_index = 0;
    cursor_place();
    E->active = 1u; E->token = token; E->destination = UINT32_C(0x8c600000);
    E->native_loan_state = KUI_VMU_NATIVE_ASYNC_LOAN_IDLE;
    SV->pending = 1u; SV->token = token; SV->command = KUI_GD_DMAREAD;
    R->shared.port.acquired = true;
    ST->state = 1u; ST->position = E->cursor.block;
}

/* ---- the low reader's operations, and invariant 6.4.1 ---- */
static bool live;            /* a reception of the mock receiver stores */
static unsigned feeds, polls, takes, busies, low_calls;
static bool low_busy;
static enum kui_sci_stream_result poll_result, take_result;
static bool take_has;
static enum kui_game_result feed_answer;
static uint8_t last_fed[512];
static enum kui_game_result op_feed(struct kui_retail_cursor *c, const uint8_t block[512]) {
    assert(c == &E->cursor);
    ++feeds;
    /* Every block fed is the cursor's next: its first word names it. */
    uint32_t named;
    memcpy(&named, block, 4);
    assert(named == c->block);
    memcpy(last_fed, block, 512);
    if(feed_answer != KUI_GAME_OK) return feed_answer;
    ++fed_index;
    if(fed_index == c->count * 4u) { c->done = c->count; c->offset = 0; }
    else cursor_place();
    return KUI_GAME_OK;
}
static bool op_busy(void) { assert(!live); ++busies; ++low_calls; return low_busy; }
static enum kui_sci_stream_result op_poll(bool interrupt) {
    (void)interrupt; assert(!live); ++polls; ++low_calls;
    if(poll_result != KUI_SCI_STREAM_PENDING) low_busy = false;
    return poll_result;
}
static uint8_t low_block[512];
static const uint8_t *op_take(uint32_t lba, enum kui_sci_stream_result *result) {
    assert(!live); ++takes; ++low_calls;
    *result = take_result;
    if(!take_has) return NULL;
    memcpy(low_block, &lba, 4);
    ST->arrived = 0;
    return low_block;
}
static enum kui_sci_stream_result op_fetch(uint32_t lba, uint32_t limit, bool polled) {
    (void)lba; (void)limit; (void)polled; assert(!live); ++low_calls; return KUI_SCI_STREAM_OK;
}
static enum kui_sci_stream_result op_stop(void) { assert(!live); ++low_calls; return KUI_SCI_STREAM_OK; }
static void op_deliver(uint32_t wait) { (void)wait; assert(!live); ++low_calls; }
static const struct kui_native_ra_low_ops ops = {
    .deliver = op_deliver, .fetch = op_fetch, .poll = op_poll, .take = op_take, .stop = op_stop,
    .busy = op_busy, .feed = op_feed,
};

/* ---- the mock receiver: a script of what next() finds ---- */
enum { GIVE_BLOCK, GIVE_PENDING, GIVE_CRC, GIVE_OVERRUN, GIVE_WRONG };
static struct {
    int armed_answer;
    uint32_t base, bytes, lba, next_lba;
    unsigned arms, stops, nexts;
    unsigned script[512], script_n, script_at;
} rx;
static uint8_t rx_block[512];
static int rx_arm(struct kui_toy_cdda_run *run, kui_retail_async_region_type *r, uint32_t base, uint32_t bytes, uint32_t lba) {
    assert(r == R && run == &toy_run.run);
    assert(!live);
    ++rx.arms;
    rx.base = base; rx.bytes = bytes; rx.lba = rx.next_lba = lba;
    if(rx.armed_answer > 0) { run->state = 1u; run->lba = lba; live = true; ST->state = 2u; }
    return rx.armed_answer;
}
static const uint8_t *rx_next(struct kui_toy_cdda_run *run, kui_retail_async_region_type *r, uint32_t *lba,
                              enum kui_sci_stream_result *result) {
    assert(r == R && run == &toy_run.run && run->state);
    ++rx.nexts;
    const unsigned what = rx.script_at < rx.script_n ? rx.script[rx.script_at++] : GIVE_PENDING;
    switch(what) {
    case GIVE_BLOCK: case GIVE_WRONG: {
        /* The receiver's run names the card block its next token opens. */
        const uint32_t at = rx.next_lba++ + (what == GIVE_WRONG ? 7u : 0u);
        run->lba = rx.next_lba;
        memcpy(rx_block, &at, 4);
        *lba = at; *result = KUI_SCI_STREAM_OK;
        return rx_block;
    }
    case GIVE_PENDING: *result = KUI_SCI_STREAM_PENDING; return NULL;
    case GIVE_CRC: *result = KUI_SCI_STREAM_CRC; return NULL;
    default:
        /* The reception has ended by itself: the low stream lost. */
        live = false; run->state = 2u; ST->state = 3u;
        *result = KUI_SCI_STREAM_OVERRUN; return NULL;
    }
}
static void rx_stop(struct kui_toy_cdda_run *run, kui_retail_async_region_type *r) {
    assert(r == R && run == &toy_run.run);
    ++rx.stops;
    if(live) ST->state = 3u;
    live = false;
    run->state = 0u;
}
static struct kui_toy_cdda_run_call call_of(uint32_t wait) {
    return (struct kui_toy_cdda_run_call){wait, {rx_arm, rx_next, rx_stop}};
}
static void script(unsigned what, unsigned times) {
    for(unsigned i = 0; i < times; ++i) { assert(rx.script_n < 512u); rx.script[rx.script_n++] = what; }
}
static void fresh(void) {
    memset(&toy_run, 0, sizeof toy_run);
    memset(&rx, 0, sizeof rx);
    rx.armed_answer = 1;
    live = false; low_busy = false;
    feeds = polls = takes = busies = low_calls = 0;
    poll_result = KUI_SCI_STREAM_OK; take_result = KUI_SCI_STREAM_PENDING; take_has = false;
    feed_answer = KUI_GAME_OK;
}
/* A run armed for a plain read of `sectors` sectors from card block 5000. */
static void held(uint32_t token, uint32_t sectors) {
    fresh();
    read_new(token, sectors, 5000u);
    struct kui_toy_cdda_run_call c = call_of(20u);
    assert(toy_run_begin(R, &ops, &c) && c.wait == 0u && rx.arms == 1u && live && toy_run.arms == 1u);
    assert(rx.lba == 5000u);
}

/* ---- 7.5: the region as a property ---- */
static void region_property(void) {
    uint32_t seed = 12345u, checked = 0, none = 0;
    for(unsigned trial = 0; trial < 200000u; ++trial) {
        seed = seed * 1664525u + 1013904223u;
        const uint32_t sectors = 1u + (seed >> 8) % 64u;
        seed = seed * 1664525u + 1013904223u;
        const uint32_t at = (seed >> 8) % (sectors * 4u);
        seed = seed * 1664525u + 1013904223u;
        read_new(1u, sectors, 100u);
        E->destination = UINT32_C(0x8c600000) + 4u * ((seed >> 8) % 1024u);
        if((seed >> 20) & 1u) { jump_at = 1u + (seed >> 9) % (sectors * 4u); jump_to = 90000u; }
        fed_index = at;
        cursor_place();
        uint32_t base = 0xdeadbeefu;
        const uint32_t bytes = toy_run_region(R, &base);
        const uint32_t from = E->destination + E->cursor.done * 2048u + E->cursor.offset;
        const uint32_t end = E->destination + sectors * 2048u;
        if(!bytes) { ++none; continue; }
        ++checked;
        assert(bytes >= RUN_MIN && bytes <= RUN_MAX && !(bytes & 31u) && !(base & 31u));
        assert(base >= from + 512u && base + bytes <= end);
        assert(base + bytes <= from + E->cursor.run * 516u + 1024u);
        /* Every block k that could lie whole in it: its token at or above
         * base + 515k, its output ending at or below from + 512(k+1),
         * which lies below the line its raw bytes begin in. */
        for(uint32_t k = 0; base + 515u * k + 515u <= base + bytes; ++k) {
            const uint32_t token = base + 515u * k, out_end = from + 512u * (k + 1u);
            assert(out_end <= (token & ~31u));
        }
        /* The read's last block never lies whole in it. */
        const uint32_t left = sectors * 4u - at;
        assert(base + 515u * (left - 1u) + 515u > base + bytes);
    }
    printf("  7.5 the region: %u cursors with a region, %u without; every region whole lines inside the destination, "
           "above the output by a block, and no output line meets a raw byte still to be read\n", checked, none);
}

/* ---- 7.5 on tracks whose sectors carry a header, and on raw reads: a card
 * block and a sector do not begin together. Output is what
 * kui_retail_cursor_feed writes for each block; the region must keep the
 * same promises against it. ---- */
static void region_tracks(void) {
    static const struct {uint8_t control, raw; uint32_t stride, header, sector;} kinds[] = {
        {KUI_RETAIL_TRACK_COOKED, 0u, 2048u, 0u, 2048u}, {0u, 0u, 2352u, 16u, 2048u},
        {KUI_RETAIL_TRACK_MODE2, 0u, 2352u, 24u, 2048u}, {KUI_RETAIL_TRACK_2336, 0u, 2336u, 8u, 2048u},
        {0u, 1u, 2352u, 0u, 2352u}};
    uint32_t seed = 777u, checked = 0;
    for(unsigned trial = 0; trial < 200000u; ++trial) {
        seed = seed * 1664525u + 1013904223u;
        const unsigned kind = (seed >> 9) % 5u;
        const uint32_t stride = kinds[kind].stride, header = kinds[kind].header, sector = kinds[kind].sector;
        seed = seed * 1664525u + 1013904223u;
        const uint32_t sectors = 1u + (seed >> 8) % 64u;
        seed = seed * 1664525u + 1013904223u;
        /* The read's first byte lies `start` into the file's block 0. */
        const uint32_t start = ((seed >> 8) % 64u) * stride % 512u;
        const uint32_t needed = kinds[kind].raw ? sector : header + sector;
        const uint32_t last = start + (sectors - 1u) * stride + needed;   /* one past the read's last byte */
        const uint32_t blocks = (last + 511u) / 512u;
        seed = seed * 1664525u + 1013904223u;
        const uint32_t at = (seed >> 8) % blocks;
        read_new(1u, sectors, 100u);
        manifest.slots[0].track.control = kinds[kind].control;
        struct kui_retail_cursor *c = &E->cursor;
        c->raw = kinds[kind].raw;
        E->destination = UINT32_C(0x8c600000) + 4u * (seed % 1024u);
        /* Where the cursor stands with `at` blocks fed. */
        const uint32_t fed = at ? at * 512u - start : 0u;
        c->done = fed / stride; c->offset = fed % stride;
        if(c->offset >= needed) { ++c->done; c->offset = 0u; }
        c->run = blocks - at;
        if((seed >> 20) & 1u) c->run = 1u + (seed >> 21) % c->run;
        uint32_t base = 0xdeadbeefu;
        const uint32_t bytes = toy_run_region(R, &base), end = E->destination + sectors * sector;
        if(!bytes) continue;
        ++checked;
        assert(bytes >= RUN_MIN && bytes <= RUN_MAX && !(bytes & 31u) && !(base & 31u));
        assert(base >= E->destination && base + bytes <= end);
        /* Block k's output ends below the line its raw bytes begin in. */
        for(uint32_t k = 0; base + 515u * k + 515u <= base + bytes; ++k) {
            const uint32_t to = (at + k + 1u) * 512u - start;
            uint32_t whole = to / stride, part = to % stride;
            part = part < header ? 0u : part - header;
            if(part > sector) part = sector;
            assert(E->destination + whole * sector + part <= ((base + 515u * k) & ~31u));
            assert(at + k + 1u < blocks);   /* never the read's last block */
        }
    }
    assert(checked > 100000u);
    printf("  7.5 on tracks with headers and raw reads: %u regions, the same promises\n", checked);
}

int main(void) {
    void *mapped = mmap((void *)(uintptr_t)UINT32_C(0x8c600000), 0x40000u, PROT_READ | PROT_WRITE,
        MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if(mapped != (void *)(uintptr_t)UINT32_C(0x8c600000)) { perror("mmap"); return 2; }

    /* 7.1: a plain read, and each condition that makes one not plain. */
    for(unsigned k = 0; k < 12u; ++k) {
        fresh();
        read_new(7u, 32u, 5000u);
        switch(k) {
        case 0: break;
        case 1: E->active = 0u; break;
        case 2: E->failed = KUI_GD_ERROR_IO; break;
        case 3: SV->pending = 0u; break;
        case 4: SV->token = 8u; break;
        case 5: SV->command = 0u; break;
        case 6: E->destination = UINT32_C(0x0c600000); break;
        case 7: ST->toy_suite_active = 1u; break;
        case 8: E->native_loan_state = KUI_VMU_NATIVE_ASYNC_LOAN_IDLE + 1u; break;
        case 9: R->shared.port.acquired = false; break;
        case 10: R->shared.port.fault = true; break;
        default: SV->command = KUI_GD_PIOREAD; break;
        }
        const bool plain = k == 0u || k == 11u;
        assert(toy_run_plain(R) == plain);
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(toy_run_begin(R, &ops, &c) == plain && rx.arms == (plain ? 1u : 0u));
        assert(c.wait == (plain ? 0u : 20u));
        if(!plain) assert(!low_calls);
    }
    printf("  7.1 a plain read: 10 conditions each refuse a run, the ops untouched; DMA and PIO reads get one\n");

    /* 7.2: the guard. */
    {
        static const uint32_t keeps[] = {KUI_NATIVE_RA_DELIVER, KUI_NATIVE_RA_TICK, KUI_NATIVE_RA_RESUME,
            KUI_NATIVE_RA_WIRE_TIMER, KUI_TOY_CDDA_VISIT_END};
        for(unsigned i = 0; i < sizeof keeps / sizeof keeps[0]; ++i) {
            held(9u, 32u);
            toy_run_guard(R, keeps[i]);
            assert(live && !rx.stops);
        }
        static const uint32_t ends[] = {KUI_NATIVE_RA_QUIESCE, KUI_NATIVE_RA_RESET};
        for(unsigned i = 0; i < 2u; ++i) {
            held(9u, 32u);
            toy_run_guard(R, ends[i]);
            assert(!live && rx.stops == 1u && !toy_run.run.state);
        }
        for(unsigned k = 0; k < 6u; ++k) {
            held(9u, 32u);
            if(k == 0) SV->pending = 0u;              /* the read ended, or was aborted */
            if(k == 1) E->failed = KUI_GD_ERROR_IO;
            if(k == 2) { E->token = 10u; SV->token = 10u; }  /* another read */
            if(k == 3) E->native_loan_state = KUI_VMU_NATIVE_ASYNC_LOAN_IDLE + 1u;
            if(k == 4) R->shared.port.fault = true;
            if(k == 5) E->active = 0u;
            /* The stream's timer visit reads no request state. */
            toy_run_guard(R, KUI_NATIVE_RA_WIRE_TIMER);
            assert(live);
            toy_run_guard(R, KUI_NATIVE_RA_DELIVER);
            assert(!live && rx.stops == 1u && !toy_run.run.state);
            /* A visit with no run held: nothing. */
            toy_run_guard(R, KUI_NATIVE_RA_DELIVER);
            assert(rx.stops == 1u);
        }
    }
    printf("  7.2 the guard: quiesce, reset, an ended, failed, other or lent read end a held run; the timer's visit never looks\n");

    /* 7.3: HARVEST. No run held: nothing. */
    fresh();
    read_new(11u, 32u, 5000u);
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(!toy_run_harvest(R, &ops, &c) && c.wait == 20u && !rx.nexts);
    }
    /* The call rule: nothing arrived yet, the run going: the visit is done
     * whatever it waits for, and the low reader is not asked. */
    {
        static const uint32_t waits[] = {0u, 1u, 20u, 25u, UINT32_C(0xffffffff)};
        for(unsigned i = 0; i < 5u; ++i) {
            held(11u, 32u);
            const unsigned before = low_calls;
            struct kui_toy_cdda_run_call c = call_of(waits[i]);
            assert(toy_run_harvest(R, &ops, &c) && c.wait == waits[i] && live && low_calls == before && !feeds);
        }
    }
    /* Blocks, then pending: fed in order, the visit done. Each fed block:
     * retries cleared, since and the call or interrupt counter advanced. */
    held(11u, 32u);
    script(GIVE_BLOCK, 5); script(GIVE_PENDING, 1);
    E->retries = 3u; E->since = 2u;
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(toy_run_harvest(R, &ops, &c) && feeds == 5u && live);
        assert(!E->retries && E->since == 7u && E->stats.call_blocks == 5u && !E->stats.irq_blocks);
        assert(toy_run.blocks == 5u && toy_run.taken == 4u && E->cursor.block == 5005u);
        E->in_irq = 1u;
        script(GIVE_BLOCK, 2);
        assert(toy_run_harvest(R, &ops, &c) && feeds == 7u && E->stats.irq_blocks == 2u);
        E->in_irq = 0u;
    }
    /* 64 blocks a visit at most. */
    held(11u, 64u);
    script(GIVE_BLOCK, 100);
    {
        struct kui_toy_cdda_run_call c = call_of(0u);
        assert(toy_run_harvest(R, &ops, &c) && feeds == 64u && live);
        assert(toy_run_harvest(R, &ops, &c) && feeds == 100u && live);
    }
    /* A bad block: the run over, counted, the visit goes on with the
     * blocks fed taken off its wait. */
    held(11u, 32u);
    script(GIVE_BLOCK, 2); script(GIVE_CRC, 1);
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(!toy_run_harvest(R, &ops, &c) && c.wait == 18u && feeds == 2u && !live && rx.stops == 1u);
        assert(toy_run.returned == 1u && !toy_run.run.state);
    }
    /* A block that is not the cursor's next, and nothing whole left: over,
     * not counted as bad. */
    held(11u, 32u);
    script(GIVE_BLOCK, 1); script(GIVE_WRONG, 1);
    {
        struct kui_toy_cdda_run_call c = call_of(1u);
        assert(!toy_run_harvest(R, &ops, &c) && c.wait == 0u && feeds == 1u && !live && !toy_run.returned);
    }
    held(11u, 32u);
    script(GIVE_BLOCK, 6); script(GIVE_OVERRUN, 1);
    {
        struct kui_toy_cdda_run_call c = call_of(3u);
        assert(!toy_run_harvest(R, &ops, &c) && c.wait == 0u && feeds == 6u && rx.stops == 1u && !toy_run.returned);
        assert(toy_run.taken == 0u && !toy_run.shorts);  /* six blocks: not short */
    }
    /* The read's next card block is not the run's next (the file goes on
     * elsewhere): over after that block. */
    held(11u, 32u);
    jump_at = 3u; jump_to = 70000u;
    script(GIVE_BLOCK, 10);
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(!toy_run_harvest(R, &ops, &c) && feeds == 3u && c.wait == 17u && !live && E->cursor.block == 70000u);
    }
    /* The read ends or fails with a block: over, and the visit done. */
    held(11u, 3u);
    script(GIVE_BLOCK, 20);
    {
        /* (The mock hands on the read's last block too, which a real
         * region never holds whole: 7.5.) */
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(toy_run_harvest(R, &ops, &c) && feeds == 12u && !E->active && !live);
    }
    held(11u, 32u);
    script(GIVE_BLOCK, 10);
    feed_answer = KUI_GAME_RANGE;
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(toy_run_harvest(R, &ops, &c) && feeds == 1u && E->failed == KUI_GD_ERROR_IO && !live);
    }
    printf("  7.3 HARVEST: the call rule for every wait; 64 blocks a visit; bad, wrong and missing blocks, the extent's "
           "end, the read's end and its failure end the run as the spec has them\n");

    /* 7.4: BEGIN. */
    /* The rate rule starts afresh with each read; before `resume` no run. */
    fresh();
    read_new(21u, 32u, 5000u);
    toy_run.token = 20u; toy_run.resume = 9000u; toy_run.short_once = 1u;
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(toy_run_begin(R, &ops, &c) && toy_run.token == 21u && toy_run.resume == 5000u && !toy_run.short_once);
    }
    fresh();
    read_new(21u, 32u, 5000u);
    toy_run.token = 21u; toy_run.resume = 5001u;
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(!toy_run_begin(R, &ops, &c) && c.wait == 20u && !low_calls && !rx.arms);
    }
    /* A read's tail: no region of RUN_MIN, today's delivery with today's wait. */
    for(uint32_t sectors = 1u; sectors <= 3u; ++sectors) {
        fresh();
        read_new(22u, sectors, 5000u);
        struct kui_toy_cdda_run_call c = call_of(20u);
        const bool tail = sectors < 3u;
        assert(toy_run_begin(R, &ops, &c) == !tail && c.wait == (tail ? 20u : 0u) && (!tail || !low_calls) && rx.arms == !tail);
    }
    /* The last eight blocks of a longer read; nine still get a run. */
    for(uint32_t left = 8u; left <= 9u; ++left) {
        fresh();
        read_new(22u, 32u, 5000u);
        fed_index = 128u - left;
        cursor_place();
        toy_run.token = 22u; toy_run.resume = 5000u;
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(toy_run_begin(R, &ops, &c) == (left == 9u) && rx.arms == (left == 9u));
    }
    /* A block of the low reader's own in flight: still coming, the visit
     * done with no wait; failed, one retry and single blocks for a while. */
    fresh();
    read_new(23u, 32u, 5000u);
    low_busy = true; poll_result = KUI_SCI_STREAM_PENDING;
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(toy_run_begin(R, &ops, &c) && c.wait == 0u && polls == 1u && !rx.arms);
        poll_result = KUI_SCI_STREAM_OVERRUN;
        c = call_of(20u);
        assert(!toy_run_begin(R, &ops, &c) && c.wait == 0u && E->retries == 1u && toy_run.resume == 5000u + 64u &&
            !rx.arms && !E->failed);
    }
    /* More than eight retries, or a reset, fail the read. */
    for(unsigned k = 0; k < 2u; ++k) {
        fresh();
        read_new(24u, 32u, 5000u);
        low_busy = true;
        poll_result = k ? KUI_SCI_STREAM_RESET : KUI_SCI_STREAM_CRC;
        E->retries = k ? 0u : 8u;
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(!toy_run_begin(R, &ops, &c) && E->failed == KUI_GD_ERROR_IO);
    }
    /* The read's next block has arrived: taken and fed (nothing started
     * behind it), then the run armed behind it. */
    fresh();
    read_new(25u, 32u, 5000u);
    ST->arrived = 5001u; take_has = true; take_result = KUI_SCI_STREAM_OK;
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(toy_run_begin(R, &ops, &c) && takes == 1u && feeds == 1u && rx.arms == 1u && rx.lba == 5001u && live);
        assert(toy_run.port.arm == rx_arm && toy_run.port.next == rx_next && toy_run.port.stop == rx_stop);
        assert(E->stats.call_blocks == 1u && E->since == 1u);
    }
    /* A bad block of its own: a retry, single blocks for a while. */
    fresh();
    read_new(26u, 32u, 5000u);
    ST->arrived = 5001u; take_has = false; take_result = KUI_SCI_STREAM_CRC;
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(!toy_run_begin(R, &ops, &c) && E->retries == 1u && toy_run.resume == 5064u && !rx.arms);
    }
    /* Not there after all: no failure, on to arm. */
    fresh();
    read_new(27u, 32u, 5000u);
    ST->arrived = 5001u; take_has = false; take_result = KUI_SCI_STREAM_PENDING;
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(toy_run_begin(R, &ops, &c) && !E->retries && rx.arms == 1u);
    }
    /* Not paused in front of the read's block: the low reader delivers with
     * wait 0 (which starts the card there). Refused by the bus or the
     * channel: single blocks for 64 card blocks. */
    for(int answer = 0; answer >= -1; --answer) {
        fresh();
        read_new(28u, 32u, 5000u);
        rx.armed_answer = answer;
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(!toy_run_begin(R, &ops, &c) && c.wait == 0u && rx.arms == 1u && !live && !toy_run.arms);
        assert(toy_run.resume == (answer ? 5064u : 5000u));
    }
    /* A run held: BEGIN does nothing. */
    held(29u, 32u);
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(!toy_run_begin(R, &ops, &c) && c.wait == 20u && rx.arms == 1u);
    }
    printf("  7.4 BEGIN: the rate rule per read, the tail, a block in flight, an arrived block, each refusal of arm\n");

    /* 7.6: the rate rule. Two short runs in a row in one read: no run for
     * 64 card blocks; a run of four blocks or more clears the count. */
    held(30u, 64u);
    script(GIVE_BLOCK, 2); script(GIVE_OVERRUN, 1);
    {
        struct kui_toy_cdda_run_call c = call_of(0u);
        assert(!toy_run_harvest(R, &ops, &c) && toy_run.shorts == 1u && toy_run.short_once == 1u);
        const uint32_t resume = toy_run.resume;
        c = call_of(0u);
        assert(toy_run_begin(R, &ops, &c) && live);
        rx.script_n = rx.script_at = 0;
        script(GIVE_BLOCK, 3); script(GIVE_OVERRUN, 1);
        c = call_of(0u);
        assert(!toy_run_harvest(R, &ops, &c) && toy_run.shorts == 2u && !toy_run.short_once);
        assert(toy_run.resume == E->cursor.block + 64u && toy_run.resume != resume);
        c = call_of(0u);
        assert(!toy_run_begin(R, &ops, &c) && c.wait == 0u + 0u && !live);
    }
    held(31u, 64u);
    script(GIVE_BLOCK, 2); script(GIVE_OVERRUN, 1);
    {
        struct kui_toy_cdda_run_call c = call_of(0u);
        assert(!toy_run_harvest(R, &ops, &c) && toy_run.short_once == 1u);
        c = call_of(0u);
        assert(toy_run_begin(R, &ops, &c) && live);
        rx.script_n = rx.script_at = 0;
        script(GIVE_BLOCK, 4); script(GIVE_OVERRUN, 1);
        c = call_of(0u);
        assert(!toy_run_harvest(R, &ops, &c) && toy_run.shorts == 1u && !toy_run.short_once);
        c = call_of(0u);
        assert(toy_run_begin(R, &ops, &c) && live);
    }
    printf("  7.6 the rate rule: two short runs in a row hold runs off for 64 card blocks; four blocks clear the count\n");

    region_property();
    region_tracks();

    /* A read the window gave back part way (toy_ahead_restart): the cursor
     * begins again below what the game already has. With the fix no run
     * until the low reader is past it, and the visit keeps its wait. */
    fresh();
    read_new(32u, 64u, 5000u);
    SV->completed_bytes = 24u * 2048u;
    for(uint32_t at = 0; at <= 24u * 4u; ++at) {
        const bool past = !KUI_TOY_CDDA_RUN_FIX || at >= 24u * 4u;
        uint32_t base = 0u;
        fed_index = at;
        cursor_place();
        assert((toy_run_region(R, &base) != 0u) == past);
        if(!past) {
            struct kui_toy_cdda_run_call c = call_of(20u);
            assert(!toy_run_begin(R, &ops, &c) && c.wait == 20u && !rx.arms && !low_calls);
        }
    }
    printf("  A read given back part way: %s\n", KUI_TOY_CDDA_RUN_FIX ?
        "no run below what the window delivered" : "runs from its first block (the accepted readers' rule)");

    /* A single block that never arrives: calls look without a wait; with
     * the fix every 256th goes to the low reader with a wait for
     * one block (which has a limit). An interrupt never waits nor counts,
     * and an armed run starts the count again. */
    fresh();
    read_new(33u, 32u, 5000u);
    low_busy = true; poll_result = KUI_SCI_STREAM_PENDING;
    for(unsigned look = 1u; look <= 1024u; ++look) {
        struct kui_toy_cdda_run_call c = call_of(20u);
        E->in_irq = 1u;
        assert(toy_run_begin(R, &ops, &c) && c.wait == 0u);
        E->in_irq = 0u;
        c = call_of(20u);
        const bool handed = KUI_TOY_CDDA_RUN_FIX && look % 256u == 0u;
        assert(toy_run_begin(R, &ops, &c) == !handed && c.wait == (handed ? 1u : 0u) && !rx.arms && !E->retries);
    }
#if KUI_TOY_CDDA_RUN_FIX
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        for(unsigned look = 0; look < 200u; ++look) assert(toy_run_begin(R, &ops, &c));
        assert(toy_run.looks == 200u);
        poll_result = KUI_SCI_STREAM_OK;
        c = call_of(20u);
        assert(toy_run_begin(R, &ops, &c) && live && !toy_run.looks);
    }
#endif
    printf("  A single block that never arrives: %s\n", KUI_TOY_CDDA_RUN_FIX ?
        "every 256th call gives it to the low reader's bounded wait" : "looked at without a limit (the accepted readers' rule)");

    /* A file that goes on lower on the card: with the fix it still gets
     * runs there, and the 64 blocks before `resume` hold them off still. */
    fresh();
    read_new(34u, 64u, 5000u);
    jump_at = 40u; jump_to = 1000u;
    {
        struct kui_toy_cdda_run_call c = call_of(20u);
        assert(toy_run_begin(R, &ops, &c) && live);
        rx_stop(&toy_run.run, R);
        fed_index = 40u;
        cursor_place();
        assert(E->cursor.block == 1000u);
        c = call_of(20u);
        assert(toy_run_begin(R, &ops, &c) == (KUI_TOY_CDDA_RUN_FIX != 0) && c.wait == (KUI_TOY_CDDA_RUN_FIX ? 0u : 20u));
        if(live) rx_stop(&toy_run.run, R);
        toy_run.resume = 1000u + RUN_BACKOFF;
        for(uint32_t k = 0; k <= RUN_BACKOFF; ++k) {
            fed_index = 40u + k;
            cursor_place();
            c = call_of(20u);
            assert(toy_run_begin(R, &ops, &c) == (k == RUN_BACKOFF));
        }
    }
    printf("  A file that goes on lower on the card: %s\n", KUI_TOY_CDDA_RUN_FIX ?
        "runs there too" : "single blocks to the read's end (the accepted readers' rule)");

    /* The report's four counts lie together, in their order. */
    assert(&toy_run.shorts == &toy_run.arms + 1 && &toy_run.blocks == &toy_run.arms + 2 &&
        &toy_run.returned == &toy_run.arms + 3);
    printf("PASS runs' rules (docs/cdda-run-spec.md 11.3)\n");
    return 0;
}
