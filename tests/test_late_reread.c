/* SPDX-License-Identifier: GPL-3.0-only */
/* A block that fails its check on a card whose tokens come later than one
 * visit waits: every such read must end (tests/run_late_reread.sh).
 *
 * The CD music low reader's scheduler, GD service and auxiliary (Toy suite
 * mode 66) with either driver on the shared card and register model, on the
 * one path of it that cuts the card's waits into slices: a movie read of
 * Toy Commander that the auxiliary leaves to the low reader.
 * The read is driven as the title drives it: the SDK's interrupt while a
 * block is on its way, else the controller's wake or the title's own poll.
 * A host test on a model: no SD hardware, not a console result. */
#define KUI_TOY_SDK_LIVENESS_MAIN toy_retained_sdk_tests
#include "test_toy_sdk_liveness.c"

enum { VISITS = 4000u };
static unsigned reads, most;

/* One read of 14 sectors. bad: how often the damaged block arrives damaged.
 * Its visits, or 0 if it has not ended after VISITS of them. */
static unsigned one(unsigned at, unsigned first, unsigned between, unsigned bad, unsigned caller) {
    setup_movie(1u, true);
    /* The fixture's card has no damaged block of its own. */
    card.corrupt_count = 0u;
    const uint32_t token = (uint32_t)request(MOVIE_LBA, MOVIE_SECTORS, OUTPUT);
    CHECK(R.engine.active && R.shared.service.pending);
    card.corrupt_lba = R.engine.cursor.block + at;
    card.corrupt_count = bad;
    card.nac_first = first;
    card.nac = between;
    unsigned visits = 0u;
    while(R.shared.service.pending) {
        if(++visits > VISITS) return 0u;
        if(kui_sci_stream_busy()) independent_sdk_irq();
        else if(caller == 1u || (caller == 2u && (visits & 1u)))
            CHECK(sdk_poll(KUI_GD_EXEC, 0u, movie_async_poll) == 0);
        else (void)independent_demand_wake();
    }
    card.nac = card.nac_first = 1u;
    card.corrupt_count = 0u;
    if(bad > 1000u) {
        CHECK(R.engine.failed && R.engine.cursor.done < MOVIE_SECTORS);
        CHECK(R.shared.service.status == KUI_GD_FAILED);
    } else {
        CHECK(!R.engine.failed && R.engine.cursor.done == MOVIE_SECTORS);
        CHECK(kui_sci_stream_stats()->crc_errors == bad);
        CHECK(gd(KUI_GD_CHECK, token, STATUS) == KUI_GD_COMPLETED);
        compare(MOVIE_LBA, MOVIE_SECTORS, OUTPUT);
    }
    ++reads;
    if(visits > most) most = visits;
    return visits;
}

int main(void) {
    (void)fixture_movie_started; (void)movie_chunk_classification;
    /* Bytes the card takes to its token: within a slice of 64, around its
     * edge, and up to what a slow card shows. */
    static const unsigned late[] = {1u, 30u, 63u, 64u, 65u, 130u, 400u, 1500u};
    static const unsigned bads[] = {0u, 1u, 2u, 1000000u};
    unsigned endless = 0u;
    for(unsigned c = 0u; c < 3u; ++c)
        for(unsigned b = 0u; b < 4u; ++b)
            for(unsigned f = 0u; f < 8u; ++f)
                for(unsigned n = 0u; n < 8u; ++n)
                    for(unsigned at = 0u; at < 7u; at += 3u) {
                        if(one(at, late[f], late[n], bads[b], c)) continue;
                        if(!endless++)
                            printf("ENDLESS block %u, damaged %u times, token after %u and %u bytes, caller %u: "
                                "%u visits, %u commands, no end\n", at, bads[b], late[f], late[n], c, VISITS, card.cmd18);
                    }
    printf("%u reads ended (the longest after %u visits), %u did not\n", reads, most, endless);
    return endless != 0u;
}
