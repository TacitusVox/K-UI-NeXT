/* SPDX-License-Identifier: GPL-3.0-only */
/* tests/test_late_reread.c's card on the stand-alone reader, whose waits
 * are not cut into slices (tests/run_late_reread.sh): the early fetch of the
 * next block either brings it or gives up, so a failed block is read again.
 * With KUI_BG_RUN=1, as the reader is delivered: blocks by runs as well.
 * A host test on a model: no SD hardware, not a console result. */
#define KUI_STANDALONE_DEMAND_ASAN 1 /* starts bound: no memory at the console's addresses */
#define KUI_STANDALONE_SUITE_MAIN standalone_suite_main
#if KUI_BG_RUN
#include "bgrun_demand.c"
#else
#include "test_retail_async_standalone.c"
#endif

enum { VISITS = 20000u };

int main(void) {
    static const unsigned late[] = {1u, 64u, 65u, 400u, 1500u, 60000u, 70000u};
    static const unsigned bads[] = {0u, 1u, 2u, 1000000u};
    unsigned reads = 0u, failed = 0u, most = 0u, endless = 0u;
    for(unsigned irq = 0u; irq < 2u; ++irq)
        for(unsigned b = 0u; b < 4u; ++b)
            for(unsigned f = 0u; f < 7u; ++f)
                for(unsigned n = 0u; n < 7u; ++n) {
                    setup_standalone(true, true, false);
                    const int32_t token = request(45001u, 40u, OUTPUT);
                    card.corrupt_lba = R.engine.cursor.block + 5u;
                    card.corrupt_count = bads[b];
                    card.nac_first = late[f];
                    card.nac = late[n];
                    unsigned visits = 0u;
                    int32_t status = KUI_GD_PROCESSING;
                    while(status == KUI_GD_PROCESSING && ++visits <= VISITS) {
                        elapse();
                        if(irq && kui_sci_stream_busy()) CHECK(sci_irq(0x4e0u) == 0u);
                        status = gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
                    }
                    card.corrupt_count = 0u; card.nac = card.nac_first = 1u;
                    if(visits > VISITS) {
                        if(!endless++) printf("ENDLESS damaged %u times, token after %u and %u bytes, no end\n",
                            bads[b], late[f], late[n]);
                        continue;
                    }
                    if(status == KUI_GD_COMPLETED) compare(45001u, 40u, OUTPUT);
                    else {CHECK(status == KUI_GD_FAILED); ++failed;}
                    /* Only a card past the reader's limit, or a block that never reads, fails. */
                    CHECK(status == KUI_GD_COMPLETED || late[f] > 65536u || late[n] > 65536u || bads[b] > 2u);
                    CHECK(status == KUI_GD_FAILED || bads[b] <= 2u);
                    ++reads;
                    if(visits > most) most = visits;
                }
    printf("%u reads ended (%u in a read error, the longest after %u visits), %u did not\n", reads, failed, most, endless);
    return endless != 0u;
}
