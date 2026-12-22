/* SPDX-License-Identifier: GPL-3.0-only */
/* The wide tail trial (KUI_BG_TAIL_WIDE, docs/bgwide-test.md) on the real
 * native hybrid reader and the SCI/card/DMA model: an EXEC or CHECK whose
 * read still needs more blocks than the call would wait for, but at most ten
 * more, waits for all of them, so the read completes in that call. Eleven
 * more: the call is as before. No call takes more than its target plus ten
 * blocks, also when the read spans extents. */
#define KUI_NATIVE_HYBRID_MAIN hybrid_suite_main
#include "test_retail_async_native_hybrid.c"

enum { EXTRA = 10u, COUNT = 30u };
static unsigned target_of(unsigned how) { return how == Y ? 25u : 20u; }
static unsigned base_wait(unsigned how) {
    return R.engine.since < target_of(how) ? target_of(how) - R.engine.since : 0u;
}
static int32_t status_call(bool exec, int32_t token) {
    return exec ? gd(KUI_GD_EXEC, 0, 0) : gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
}
/* The call under test, with `more` blocks past its own wait still needed. */
static void expect(bool exec, int32_t token, unsigned how, unsigned more) {
    const unsigned wait = base_wait(how), before = R.engine.stats.call_blocks;
    CHECK(R.engine.active && R.engine.cursor.run == wait + more);
    int32_t status = status_call(exec, token);
    const unsigned taken = R.engine.stats.call_blocks - before;
    if(more >= 1u && more <= EXTRA) {
        CHECK(taken == wait + more && !R.engine.active && !R.shared.service.pending);
        CHECK(exec ? status == 0 : status == KUI_GD_COMPLETED);
        if(exec) CHECK(gd(KUI_GD_CHECK, (uint32_t)token, STATUS) == KUI_GD_COMPLETED);
    } else {
        /* As before: the call's own wait (or the one block arrived). */
        CHECK(taken <= (wait ? wait : 1u) && R.engine.active && R.shared.service.pending);
        CHECK(exec ? status == 0 : status == KUI_GD_PROCESSING);
        CHECK(finish(token, 1, 2) == KUI_GD_COMPLETED);
    }
}
static void begin(bool cooked, unsigned how, uint32_t bytes, int32_t *token) {
    cooked_fixture = cooked; setup(GAME_VBR, how, 2000, false); mode(bytes);
    memset(ram + (OUTPUT - BEGIN), 0xa5, 64u * 2352u + 16u);
    *token = request(45001u, COUNT, OUTPUT);
}
static void end(void) {
    CHECK(get(STATUS + 8) == COUNT * R.shared.service.sector_bytes && get(STATUS + 4) == 0);
    compare(45001u, COUNT, OUTPUT);
}
/* The interrupts have delivered the target since the last call: the call's
 * own wait is 0, and `more` is what the read still needs. */
static void after_interrupts(bool cooked, unsigned how, uint32_t bytes, unsigned more, bool exec) {
    int32_t token; begin(cooked, how, bytes, &token);
    for(unsigned n = 0; R.engine.cursor.run > more; ++n) {
        CHECK(n < 100000u && R.engine.active);
        (void)interrupts(1);
    }
    CHECK(R.engine.since >= target_of(how) && base_wait(how) == 0u);
    expect(exec, token, how, more);
    end();
}
/* A call right after another: its own wait is the whole target, and the read
 * needs `more` past it. */
static void after_call(bool cooked, unsigned how, uint32_t bytes, unsigned more, bool exec) {
    int32_t token; begin(cooked, how, bytes, &token);
    const unsigned t = target_of(how);
    /* Bring the read to t + more + 1 blocks by interrupt, then one call that
     * takes at most the one arrived block; the next call starts at since 0. */
    for(unsigned n = 0; R.engine.cursor.run > t + more + 1u; ++n) {
        CHECK(n < 100000u && R.engine.active);
        (void)interrupts(1);
    }
    CHECK(base_wait(how) == 0u);
    (void)gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
    CHECK(R.engine.since == 0u && R.engine.active);
    const unsigned left = R.engine.cursor.run;
    CHECK(left == t + more + 1u || left == t + more);
    expect(exec, token, how, left - t);
    end();
}
/* Many small extents: the run ends at each extent's end, so the call may
 * wait for less than the read; never more than the target plus ten. */
static void scattered(bool cooked, unsigned how) {
    cooked_fixture = cooked; setup(GAME_VBR, how, 48, true); mode(2048);
    memset(ram + (OUTPUT - BEGIN), 0xa5, 64u * 2352u + 16u);
    int32_t token = request(45001u, COUNT, OUTPUT);
    for(unsigned round = 0; ; ++round) {
        CHECK(round < 100000u);
        (void)interrupts(round % 4u);
        if(round % 2u) elapse();
        const unsigned before = R.engine.stats.call_blocks;
        int32_t status = gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
        CHECK(R.engine.stats.call_blocks - before <= target_of(how) + EXTRA);
        if(status != KUI_GD_PROCESSING) { CHECK(status == KUI_GD_COMPLETED); break; }
    }
    compare(45001u, COUNT, OUTPUT);
}
int main(void) {
    unsigned cases = 0;
    for(unsigned cooked = 0; cooked < 2u; ++cooked)
        for(unsigned how = X; how <= Y; ++how) {
            for(unsigned raw = 0; raw < 2u; ++raw) {
                if(cooked && raw) continue; /* a cooked image has no 2352-byte sectors */
                for(unsigned exec = 0; exec < 2u; ++exec) {
                    for(unsigned more = 1; more <= EXTRA + 1u; ++more, ++cases)
                        after_interrupts(cooked, how, raw ? 2352u : 2048u, more, exec);
                    for(unsigned more = 0; more <= EXTRA + 1u; ++more, ++cases)
                        after_call(cooked, how, raw ? 2352u : 2048u, more, exec);
                }
            }
            scattered(cooked, how); ++cases;
        }
    printf("native wide tail: %u cases, %u checks passed; a call finishes a read at most %u blocks past its wait\n",
           cases, checks, (unsigned)EXTRA);
    return 0;
}
