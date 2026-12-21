/* SPDX-License-Identifier: GPL-3.0-only */
/* The tail trial (KUI_BG_TAIL, docs/bgtail-test.md) on the real native
 * hybrid reader and the SCI/card/DMA model: an EXEC or CHECK that finds a
 * read in its last four sectors waits for all of them, so the read completes
 * in that call, never waiting for more blocks than the call's target. With
 * five sectors left the call is as before: the interrupts have already
 * delivered the target since the previous call, so it does not wait. */
#define KUI_NATIVE_HYBRID_MAIN hybrid_suite_main
#include "test_retail_async_native_hybrid.c"

static void tail_case(bool cooked, unsigned how, uint32_t bytes, unsigned left, bool exec) {
    cooked_fixture = cooked; setup(GAME_VBR, how, 48, false); mode(bytes);
    const unsigned target = how == Y ? 25u : 20u, count = 30u;
    memset(ram + (OUTPUT - BEGIN), 0xa5, 64u * 2352u + 16u);
    int32_t token = request(45001u, count, OUTPUT);
    /* The interrupts alone carry the read to `left` sectors (one block a
     * reception; done moves one sector at a time). */
    for(unsigned n = 0; R.engine.cursor.count - R.engine.cursor.done > left; ++n) {
        CHECK(n < 100000u && R.engine.active);
        (void)interrupts(1);
    }
    CHECK(R.engine.active && R.engine.cursor.count - R.engine.cursor.done == left);
    CHECK(R.engine.since >= target); /* the previous rule would not wait */
    const unsigned before = R.engine.stats.call_blocks;
    int32_t status = exec ? gd(KUI_GD_EXEC, 0, 0) : gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
    const unsigned taken = R.engine.stats.call_blocks - before;
    CHECK(taken <= target);
    if(left <= 4u) {
        /* Finished and reported in this call. */
        CHECK(!R.engine.active && !R.shared.service.pending);
        CHECK(exec ? status == 0 : status == KUI_GD_COMPLETED);
        if(exec) CHECK(gd(KUI_GD_CHECK, (uint32_t)token, STATUS) == KUI_GD_COMPLETED);
    } else {
        /* As before: only a block already arrived, no wait. */
        CHECK(taken <= 1u && R.engine.active && R.shared.service.pending);
        CHECK(exec ? status == 0 : status == KUI_GD_PROCESSING);
        CHECK(finish(token, 1, 2) == KUI_GD_COMPLETED);
    }
    CHECK(get(STATUS + 8) == count * R.shared.service.sector_bytes && get(STATUS + 4) == 0);
    compare(45001u, count, OUTPUT);
}
int main(void) {
    unsigned cases = 0;
    for(unsigned cooked = 0; cooked < 2u; ++cooked)
        for(unsigned how = X; how <= Y; ++how)
            for(unsigned raw = 0; raw < 2u; ++raw)
                for(unsigned left = 1; left <= 5u; ++left)
                    for(unsigned exec = 0; exec < 2u; ++exec) {
                        if(cooked && raw) continue; /* a cooked image has no 2352-byte sectors */
                        tail_case(cooked, how, raw ? 2352u : 2048u, left, exec);
                        ++cases;
                    }
    printf("native tail: %u cases, %u checks passed; a call with at most four sectors left finishes the read\n",
           cases, checks);
    return 0;
}
