/* SPDX-License-Identifier: GPL-3.0-only
 * docs/cdda-run-spec.md 11.2: the auxiliary's receiver for a run
 * (src/loader/toy_cdda_run_aux.inc), compiled as the auxiliary compiles it
 * and run against a model of its three card steps (src/loader/
 * toy_wire_stream.c, 11.1 has their own test). The region lies where a
 * game's buffer lies on the console (0x8c600000, mapped here), so the
 * receiver reads it through the same addresses.
 *
 * Checked: arm's refusals touch nothing; arm purges every line of the
 * region and arms; the line rule (only whole lines below the channel's
 * address, less one, are read while it stores); the 256 looks; token and
 * CRC faults; order and numbering; sorting after the end; the stream's
 * fields after a finish in each of the three ends; the fault latch; stop;
 * and the call of the player with the receiver's three functions.
 *
 * A host model: it checks the receiver's logic, never bus timing. */
#define _GNU_SOURCE
#include <sys/mman.h>
#include <ucontext.h>
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/native_readahead.h"
#include "toy_wire_stream.h"

#if !KUI_TOY_CDDA_RUN || !KUI_TOY_CDDA_HOOK
#error "build with -DKUI_TOY_CDDA_RUN=1 and the recipe's KUI_TOY_CDDA_HOOK"
#endif

/* The auxiliary's surroundings, as native_readahead_aux.c gives them. */
enum { RA_CLOSED=0u,RA_PAUSED=1u,RA_DMA=2u,RA_LOST=3u,RA_RESUME=4u };
static struct { struct kui_native_ra_config config; } C;
static struct kui_wire_stream wire;
static struct kui_wire_stream *toy_wire_stream(void) { return &wire; }
static uint32_t purged[4096];
static unsigned purges;
#define TOY_RUN_FRONT
#define TOY_RUN_PURGE(address) (assert(purges < 4096u), purged[purges++] = (address))
#include "toy_cdda_run_aux.inc"

#define BASE UINT32_C(0x8c600000)
#define AREA_BYTES 0x20000u
static uint8_t *const area = (uint8_t *)(uintptr_t)BASE;
static kui_retail_async_region_type region;
#define R (&region)
#define S (&region.shared.stream)

/* ---- the card steps' model ---- */
static struct {
    bool arm_ok, running, foreign;
    int end_result;
    uint32_t to, bytes, sptr, dar;
    const uint32_t *saved;
    unsigned arms, looks, ends;
} m;
bool kui_wire_run_arm(uint32_t to, uint32_t bytes, uint32_t sptr, uint32_t *saved) {
    ++m.arms;
    m.to = to; m.bytes = bytes; m.sptr = sptr; m.saved = saved;
    return m.arm_ok;
}
uint32_t kui_wire_run_stored(uint32_t to, uint32_t bytes, bool *running) {
    assert(to == m.to && bytes == m.bytes);
    ++m.looks;
    *running = m.running;
    return m.foreign ? UINT32_C(0xffffffff) : m.dar;
}
int kui_wire_run_end(struct kui_wire_stream *w, uint32_t to, uint32_t bytes, uint32_t sptr,
                     const uint32_t *saved, uint32_t *left) {
    assert(w == &wire && to == m.to && bytes == m.bytes && sptr == m.sptr && saved == m.saved);
    ++m.ends;
    m.running = false;
    if(m.end_result > 0) *left = m.bytes - m.dar;
    return m.end_result;
}

/* ---- the card: blocks as sent, each [FF gap][FE][512][CRC16] ---- */
static uint8_t card[70000];
static uint32_t card_len, token_at[140];
static unsigned card_blocks;
static uint16_t crc16(const uint8_t *p, unsigned n) {
    uint16_t c = 0;
    for(unsigned i = 0; i < n; ++i) { c ^= (uint16_t)(p[i] << 8); for(int b = 0; b < 8; ++b) c = (uint16_t)(c & 0x8000 ? c << 1 ^ 0x1021 : c << 1); }
    return c;
}
static uint8_t data_of(uint32_t lba, unsigned i) {
    uint32_t x = (lba * 40503u + 7u) ^ (i * 2654435761u); x ^= x >> 13; x *= 0x5bd1e995u; x ^= x >> 15;
    if(lba % 3u == 1u && i < 3u) return i < 2u ? 0xff : 0xfe;   /* FF FF FE ... */
    if((x & 0x1f) == 7) return 0xff;
    if((x & 0x1f) == 9) return 0xfe;
    return (uint8_t)(x >> 8);
}
/* `blocks` blocks from card block `lba`, the gap before block k (k % 4)
 * bytes of 0xff, the first block's `first_gap`. */
static void card_make(uint32_t lba, unsigned blocks, unsigned first_gap) {
    uint32_t at = 0;
    for(unsigned k = 0; k < blocks; ++k) {
        const unsigned gap = k ? k % 4u : first_gap;
        memset(card + at, 0xff, gap); at += gap;
        token_at[k] = at;
        card[at++] = 0xfe;
        for(unsigned i = 0; i < 512u; ++i) card[at + i] = data_of(lba + k, i);
        const uint16_t crc = crc16(card + at, 512u);
        card[at + 512u] = (uint8_t)(crc >> 8); card[at + 513u] = (uint8_t)crc;
        at += 514u;
    }
    card_blocks = blocks;
    card_len = at;
    assert(at <= sizeof card);
}
/* The channel stores up to `to` bytes of the reception. */
static void store(uint32_t to) {
    assert(to <= m.bytes && to <= card_len && to >= m.dar);
    memcpy(area + m.dar, card + m.dar, to - m.dar);
    m.dar = to;
}

/* ---- set-up ---- */
static struct kui_toy_cdda_run run;
static void paused(uint32_t position) {
    memset(&region, 0, sizeof region);
    S->state = RA_PAUSED; S->position = position; S->sptr = 0x05u;
    S->ready[0] = S->ready[1] = 1u; S->kept = 1u; S->arrived = position;
    memset(&run, 0, sizeof run);
    memset(&m, 0, sizeof m);
    m.arm_ok = true; m.running = true; m.end_result = 1;
    memset(area, 0x5a, AREA_BYTES);
    purges = 0;
}
static void armed(uint32_t lba, uint32_t bytes, unsigned first_gap, unsigned blocks) {
    paused(lba);
    card_make(lba, blocks, first_gap);
    assert(toy_run_arm(&run, R, BASE, bytes, lba) == 1);
}
/* What the line rule lets the receiver read while the channel stores. */
static uint32_t readable(uint32_t stored) { return stored >= 64u ? (stored & ~31u) - 32u : 0u; }
static unsigned whole_blocks(uint32_t have) {
    unsigned k = 0;
    while(k < card_blocks && token_at[k] + 515u <= have) ++k;
    return k;
}
/* The next block, checked against the card. */
static void expect_block(unsigned k, uint32_t lba) {
    uint32_t at = 0xffffffffu;
    enum kui_sci_stream_result result = KUI_SCI_STREAM_RESET;
    const uint8_t *block = toy_run_next(&run, R, &at, &result);
    assert(block && result == KUI_SCI_STREAM_OK && at == lba + k);
    assert(block == area + token_at[k] + 1u);
    for(unsigned i = 0; i < 512u; ++i) assert(block[i] == data_of(lba + k, i));
}
static enum kui_sci_stream_result expect_none(void) {
    uint32_t at = 0xffffffffu;
    enum kui_sci_stream_result result = KUI_SCI_STREAM_OK;
    assert(!toy_run_next(&run, R, &at, &result) && at == 0xffffffffu);
    return result;
}
/* The stream's fields after any end of a reception. */
static void stream_left_lost(void) {
    assert(S->state == RA_LOST && !S->ready[0] && !S->ready[1] && !S->kept && !S->arrived);
}

/* ---- the player, for the call ---- */
static struct kui_toy_cdda_run_call seen_call;
static uint32_t seen_event, player_answer, player_wait;
static uint32_t player(uint32_t event, uint32_t arg, kui_retail_async_region_type *r,
                       const struct kui_native_ra_low_ops *ops) {
    assert(r == R && ops == C.config.ops);
    seen_event = event;
    struct kui_toy_cdda_run_call *call = (struct kui_toy_cdda_run_call *)(uintptr_t)arg;
    seen_call = *call;
    call->wait = player_wait;
    return player_answer;
}

static void call_checks(void) {
    /* 11. The call of the player: none, nothing changes; one, it is given
     * the visit's wait and the receiver's three functions, and its answer
     * says whether the visit is done. */
    paused(1000u);
    C.config.cdda_player = NULL;
    assert(toy_run_call(KUI_TOY_CDDA_RUN_HARVEST, 17u, R) == 17u);
    C.config.cdda_player = player;
    player_answer = 0u; player_wait = 5u;
    assert(toy_run_call(KUI_TOY_CDDA_RUN_BEGIN, 17u, R) == 5u && seen_event == KUI_TOY_CDDA_RUN_BEGIN);
    player_answer = 1u;
    assert(toy_run_call(KUI_TOY_CDDA_RUN_HARVEST, 17u, R) == TOY_RUN_DONE && seen_event == KUI_TOY_CDDA_RUN_HARVEST);
    assert(seen_call.wait == 17u && seen_call.port.arm == toy_run_arm && seen_call.port.next == toy_run_next &&
        seen_call.port.stop == toy_run_stop);
}
int main(void) {
    /* The region, then a stack of its own above it. */
    void *mapped = mmap(area, AREA_BYTES + 0x8000u, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if(mapped != area) { perror("mmap 0x8c600000"); return 2; }
    const uint32_t L = 1000u;

    /* 1. arm refuses, touching nothing: a run held, the stream not paused,
     * or paused elsewhere. */
    for(unsigned k = 0; k < 4u; ++k) {
        paused(L);
        if(k == 0) run.state = 1u;
        if(k == 1) S->state = RA_LOST;
        if(k == 2) S->state = RA_DMA;
        if(k == 3) S->position = L + 1u;
        const struct kui_sci_stream_state before = *S;
        const struct kui_toy_cdda_run run_before = run;
        assert(toy_run_arm(&run, R, BASE, 8192u, L) == 0);
        assert(!memcmp(&before, S, sizeof before) && !memcmp(&run_before, &run, sizeof run));
        assert(!m.arms && !purges);
    }
    /* 2. The card step refuses: -1, the region purged, nothing armed. */
    paused(L);
    m.arm_ok = false;
    assert(toy_run_arm(&run, R, BASE, 8192u, L) == -1);
    assert(m.arms == 1u && purges == 256u && S->state == RA_PAUSED && run.state == 0u && S->arrived == L);
    /* 3. Armed: every line of the region purged at its cached address, in
     * order; the card step given the physical address, the stream's port
     * setting and its saved array; the stream in the DMA state, nothing
     * arrived; the run live from its first byte. */
    paused(L);
    assert(toy_run_arm(&run, R, BASE + 0x40u, 8192u, L) == 1);
    assert(purges == 256u);
    for(unsigned i = 0; i < 256u; ++i) assert(purged[i] == BASE + 0x40u + 32u * i);
    assert(m.to == ((BASE + 0x40u) & 0x1fffffffu) && m.bytes == 8192u && m.sptr == 0x05u && m.saved == S->saved);
    assert(S->state == RA_DMA && !S->arrived && S->position == L);
    assert(run.state == 1u && run.base == BASE + 0x40u && run.lines == 256u && !run.have && !run.parsed &&
        run.lba == L && !run.bad && !run.still);
    printf("  arm: 4 refusals touch nothing; a refused card step leaves the stream paused; armed, every line purged\n");

    /* 4. The line rule, byte by byte of the channel's address: a block is
     * handed on exactly when it lies whole below the address rounded down
     * to a line, less one line. Bytes above the address are not the
     * card's (0x5a): a look past the rule would fail the block. */
    for(unsigned gap = 0; gap < 4u; ++gap) {
        armed(L, 8192u, gap, 15u);
        unsigned handed = 0;
        for(uint32_t s = 0; s <= 8192u && s <= card_len; ++s) {
            store(s);
            const unsigned want = whole_blocks(readable(s));
            while(handed < want) expect_block(handed++, L);
            assert(expect_none() == KUI_SCI_STREAM_PENDING);
        }
        assert(!m.ends && handed == whole_blocks(readable(card_len < 8192u ? card_len : 8192u)));
        assert(S->stats.blocks == handed && !S->stats.crc_errors && !S->stats.token_errors);
    }
    printf("  the line rule: blocks handed on exactly as they lie whole a line below the channel's line\n");

    /* 5. The 256 looks: the same count at 256 looks in a row after the one
     * that saw it ends the reception as one that ended by itself; what
     * it stored is then all read. */
    armed(L, 8192u, 1u, 15u);
    store(3000u);
    {
        const unsigned looks = m.looks;
        unsigned k = 0;
        for(; k < whole_blocks(readable(3000u)); ++k) expect_block(k, L);
        while(!m.ends) assert(expect_none() == KUI_SCI_STREAM_PENDING || m.ends);
        /* The look that saw the count, 255 that repeated it, and the 256th
         * repeat, which ended it. */
        assert(m.looks - looks == 257u && m.ends == 1u && run.state == 2u && run.have == 3000u);
        assert(S->stats.overruns == 1u);
        stream_left_lost();
        for(; k < whole_blocks(3000u); ++k) expect_block(k, L);
        assert(k == 5u && expect_none() == KUI_SCI_STREAM_OVERRUN && expect_none() == KUI_SCI_STREAM_OVERRUN);
        assert(m.ends == 1u && S->stats.blocks == 5u);
    }
    printf("  256 looks at one count end the reception; then all it stored is sorted\n");

    /* 6. A token fault: a byte between blocks that is neither idle nor a
     * token. The blocks before it are handed on; the run is bad from
     * there, counted once. */
    armed(L, 8192u, 2u, 12u);
    card[token_at[3] - 1u] = 0x12u;  /* the gap before block 3 */
    store(card_len);
    for(unsigned k = 0; k < 3u; ++k) expect_block(k, L);
    assert(expect_none() == KUI_SCI_STREAM_CRC && expect_none() == KUI_SCI_STREAM_CRC);
    assert(S->stats.token_errors == 1u && !S->stats.crc_errors && S->stats.blocks == 3u && run.bad);
    /* The token itself wrong. */
    armed(L, 8192u, 0u, 12u);
    card[token_at[0]] = 0xfcu;
    store(card_len);
    assert(expect_none() == KUI_SCI_STREAM_CRC && S->stats.token_errors == 1u && !S->stats.blocks);
    /* 7. A CRC fault in a block's data, and one in its CRC. */
    for(unsigned where = 0; where < 2u; ++where) {
        armed(L, 8192u, 3u, 12u);
        card[token_at[2] + 1u + (where ? 513u : 100u)] ^= 0x01u;
        store(card_len);
        for(unsigned k = 0; k < 2u; ++k) expect_block(k, L);
        assert(expect_none() == KUI_SCI_STREAM_CRC && expect_none() == KUI_SCI_STREAM_CRC);
        assert(S->stats.crc_errors == 1u && !S->stats.token_errors && S->stats.blocks == 2u && run.bad);
    }
    printf("  token and CRC faults: the blocks before them handed on, the run bad from there, each counted once\n");

    /* 8. Order and numbering over a whole run of 127 blocks, gaps of 0 to
     * 3 bytes, data full of idle- and token-looking bytes; then the run's
     * end by itself at its count, its last block whole. */
    armed(L, 65536u, 1u, 127u);
    {
        const uint32_t most = card_len < 65536u ? card_len : 65536u;
        unsigned k = 0;
        for(uint32_t s = 0; s < most; s += 1000u) {
            store(s);
            while(k < whole_blocks(readable(m.dar))) expect_block(k++, L);
            assert(expect_none() == KUI_SCI_STREAM_PENDING);
        }
        /* The channel's count reached: not running. All it stored is read. */
        store(most);
        m.running = false;
        const unsigned all = whole_blocks(most);
        while(k < all) expect_block(k++, L);
        assert(expect_none() == KUI_SCI_STREAM_OVERRUN && expect_none() == KUI_SCI_STREAM_OVERRUN);
        assert(all >= 126u && m.ends == 1u && S->stats.blocks == all && run.lba == L + all);
        /* An overrun is counted only for bytes of the count not stored. */
        assert(S->stats.overruns == (most < 65536u ? 1u : 0u));
        stream_left_lost();
    }
    printf("  order and numbering: a whole run (64 KiB, every block that fits it) in order, each its card block, sorted to the end after the reception's end\n");

    /* 9. The three ends of a reception, from a live one, and the stream's
     * fields after each. */
    for(int end = 1; end >= -1; --end) {
        armed(L, 8192u, 0u, 15u);
        store(4000u);
        S->ready[0] = 1u; S->kept = 2u; S->arrived = 7u;
        m.end_result = end;
        m.running = false;
        unsigned k = 0;
        const uint32_t overruns = S->stats.overruns, foreign = S->stats.foreign;
        if(end > 0) {
            while(k < whole_blocks(4000u)) expect_block(k++, L);
            assert(expect_none() == KUI_SCI_STREAM_OVERRUN && S->stats.overruns == overruns + 1u);
            assert(!R->shared.port.fault && S->stats.foreign == foreign);
        } else {
            /* Nothing past what was sorted is trusted. */
            assert(expect_none() == KUI_SCI_STREAM_CRC && run.bad);
            if(end == 0) assert(S->stats.foreign == foreign + 1u && !R->shared.port.fault);
            else assert(R->shared.port.fault && S->stats.foreign == foreign);
            assert(S->stats.overruns == overruns);
        }
        assert(m.ends == 1u && run.state == 2u);
        stream_left_lost();
    }
    /* A channel the reception no longer has, seen at a look. */
    armed(L, 8192u, 0u, 15u);
    store(2000u);
    expect_block(0, L);
    m.foreign = true; m.end_result = 0;
    assert(expect_none() == KUI_SCI_STREAM_CRC && S->stats.foreign == 1u && m.ends == 1u);
    stream_left_lost();
    printf("  ends: ours, someone else's channel (counted), a failed hand-back (the port's fault latched); the stream LOST after each\n");

    /* 10. stop: a live reception ended where it stands (no overrun
     * counted), the run idle; an ended one only idle; an idle one left. */
    armed(L, 8192u, 0u, 15u);
    store(3000u);
    toy_run_stop(&run, R);
    assert(m.ends == 1u && run.state == 0u && !S->stats.overruns);
    stream_left_lost();
    toy_run_stop(&run, R);
    assert(m.ends == 1u && run.state == 0u);
    armed(L, 8192u, 0u, 15u);
    m.running = false;
    store(3000u);
    (void)toy_run_next(&run, R, &(uint32_t){0}, &(enum kui_sci_stream_result){0});
    assert(m.ends == 1u && run.state == 2u);
    toy_run_stop(&run, R);
    assert(m.ends == 1u && run.state == 0u);
    printf("  stop: a live reception ended once, an ended one only let go\n");

    /* 11. The call of the player, on a stack of the console's addresses
     * (the call hands the player its structure's address as 32 bits). */
    {
        static ucontext_t back, low;
        getcontext(&low);
        low.uc_stack.ss_sp = area + AREA_BYTES;
        low.uc_stack.ss_size = 0x8000u;
        low.uc_link = &back;
        makecontext(&low, call_checks, 0);
        assert(!swapcontext(&back, &low));
    }
    printf("  the call: no player, the wait as it was; a player's answer ends the visit or gives its wait back\n");
    printf("PASS runs' receiver (docs/cdda-run-spec.md 11.2)\n");
    return 0;
}
