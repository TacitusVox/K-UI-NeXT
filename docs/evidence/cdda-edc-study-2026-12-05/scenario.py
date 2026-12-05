#!/usr/bin/env python3
"""Study tool (EDC rule, 5 December 2026). Adds one measuring scenario to a
COPY of the whole reader's host model (tests/test_toy_wire_integration.c):
an image some of whose raw sectors carry a stale EDC, read by consecutive
requests. Nothing in the repository is changed by it.

usage: python3 -I scenario.py TREE

The built test then takes, in place of its own scenarios:
  EDC_PROTO=none | all | LO | LO-HI     which sectors are stale (HI excluded)
  EDC_R=4       sectors a request      EDC_N=30   requests
  EDC_AT=45010  the first request's sector
  EDC_GESTURE=K the statistics gesture behind request K (counted from 0)
  EDC_CRC=K     the next K blocks the card sends from request EDC_CRC_AT
                (1 unless given) on arrive damaged: their CRC16 refuses them
  EDC_MOVIE=1   the verified title's movie file lies over the track and
                plays: the requests are its refills, from the fixture's
                first (EDC_AT is not used), "open" counts its windows, and
                a last line counts the requests the low reader's movie path
                began again on the plain path after its own EDC check
and prints one line a request and the totals: windows opened so far (open),
given up for an error (gone), requests served from a window (hit); then
for this request the window's programmed blocks (seekb), the bytes clocked
on the card (cardbyte) and the calls of the game's until it was complete;
then sectors that failed their check so far (bad), sampled ones that failed
the EDC (LB), sectors through the lighter check and through the EDC, the
rule's word and the flag that makes the disc a source of windows (src).
The track is 45000 to 45299;
the fixture's movie file is moved to the track's end, so every read here is
an ordinary one."""
import sys
import pathlib

tree = pathlib.Path(sys.argv[1])
p = tree / "tests/test_toy_wire_integration.c"
t = p.read_text()


def once(old, new):
    global t
    assert t.count(old) == 1, (t.count(old), old[:60])
    t = t.replace(old, new)


# 1. sectors whose stored EDC is stale
once("""static void install_raw_sector(uint32_t lba, bool with_parity) {""",
     """static uint32_t stale_lo, stale_hi;
static void install_raw_sector(uint32_t lba, bool with_parity) {""")
once("""    CHECK(kui_sector_edc_valid_at(raw, fad));
    for(unsigned i = 0u; i < sizeof(raw); ++i) {""",
     """    if(lba >= stale_lo && lba < stale_hi) raw[16u + KUI_GAME_DATA_BYTES] ^= 0x5au; /* the stored EDC is stale */
    else CHECK(kui_sector_edc_valid_at(raw, fad));
    for(unsigned i = 0u; i < sizeof(raw); ++i) {""")
# 2. the calls a request took until it was complete
once("""static void plain_finish(int32_t token, uint32_t lba, uint32_t count) {
    invariants();
    int32_t status = KUI_GD_PROCESSING;
    for(unsigned n = 0u; status == KUI_GD_PROCESSING; ++n) {
        CHECK(n < 200000u);""",
     """static unsigned long plain_rounds;
static void plain_finish(int32_t token, uint32_t lba, uint32_t count) {
    invariants();
    int32_t status = KUI_GD_PROCESSING;
    for(unsigned n = 0u; status == KUI_GD_PROCESSING; ++n) {
        ++plain_rounds;
        CHECK(n < 200000u);""")
# 3. the scenario
once("""/* Reads that reach over the track's end into the next track. One that""",
     r"""static void stale_proto(const char *what) {
    const unsigned r = getenv("EDC_R") ? (unsigned)atoi(getenv("EDC_R")) : 4u;
    const unsigned n = getenv("EDC_N") ? (unsigned)atoi(getenv("EDC_N")) : 30u;
    if(!strcmp(what, "all")) {stale_lo = 45000u; stale_hi = 45300u;}
    else if(!strcmp(what, "none")) {stale_lo = stale_hi = 0u;}
    else {
        stale_lo = (uint32_t)atoi(what);
        stale_hi = strchr(what, '-') ? (uint32_t)atoi(strchr(what, '-') + 1) : stale_lo + 1u;
    }
    light_bad_expected = 100000u;
    const bool movie = getenv("EDC_MOVIE") && atoi(getenv("EDC_MOVIE"));
    const int gesture = getenv("EDC_GESTURE") ? atoi(getenv("EDC_GESTURE")) : -1;
    const unsigned crc = getenv("EDC_CRC") ? (unsigned)atoi(getenv("EDC_CRC")) : 0u;
    const int crc_at = getenv("EDC_CRC_AT") ? atoi(getenv("EDC_CRC_AT")) : 1;
    if(movie) open_movie(2000u, false, true);
    else open_card(2000u, false, true, (struct kui_toy_movie_range){45290u, 8u}, false);
    const struct kui_toy_wire_report *w = report();
    const struct kui_native_readahead_aux_context *c = &kui_native_readahead_aux_context;
    const uint32_t *staged = c->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
    uint32_t lba = movie ? FIRST : getenv("EDC_AT") ? (uint32_t)atoi(getenv("EDC_AT")) : 45010u;
    printf("stale EDC in [%u,%u), requests of %u sectors from %u\n", (unsigned)stale_lo, (unsigned)stale_hi, r, (unsigned)lba);
    printf("%6s %3s | %4s %4s %4s | %5s %8s %5s | %4s %3s %5s %5s | %8s %3s\n", "lba", "n", "open", "gone", "hit",
        "seekb", "cardbyte", "calls", "bad", "LB", "light", "edc", "word", "src");
    unsigned requests = 0u;
    for(unsigned i = 0u; i <= n && lba + r <= (movie ? WINDOW_END : 45289u); ++i) {
        const uint32_t seek = w->seek_blocks, clocks = card.clocks;
        const unsigned long rounds = plain_rounds;
        const unsigned count = i || movie ? r : 5u;
        if(crc && (int)i == crc_at) {
            /* Whatever block the card sends next, changed by more than the
             * low reader can put right from its CRC16. */
            card.corrupt_lba = 0u; card.corrupt_span = 0xffffffffu; card.corrupt_count = crc;
            card.corrupt_custom = true; card.corrupt_index = 100u; card.corrupt_mask = 0xffu; card.corrupt_fits = false;
            printf("  -- the next %u blocks from the card arrive damaged --\n", crc);
        }
        if(movie) {
            /* read_request() without its own count of rounds */
            memset(ram + (OUTPUT - BEGIN), 0xa5, 64u * 2352u + 16u);
            const uint32_t token = (uint32_t)request(lba, count, OUTPUT);
            invariants();
            for(unsigned n = 0u; R.shared.service.pending; ++n) {
                CHECK(n < 200000u && !R.engine.failed);
                const bool moved = hardware();
                if(!moved || n % 3u == 0u) {game_poll(); ++plain_rounds;}
            }
            CHECK(sdk_poll(KUI_GD_CHECK, token, movie_async_poll) == KUI_GD_COMPLETED);
            CHECK(get(STATUS + 8u) == count * KUI_GAME_DATA_BYTES && !get(STATUS + 4u));
            compare(lba, count, OUTPUT);
            invariants();
        } else plain_read(lba, count);
        ++requests;
        printf("%6u %3u | %4u %4u %4u | %5u %8u %5lu | %4u %3u %5u %5u | %08x %3u\n", (unsigned)lba, count,
            (unsigned)(movie ? staged[2] + staged[3] : w->other_windows),
            (unsigned)(w->drops[KUI_TOY_WIRE_DROP_ERROR] + c->stats.abandoned),
            (unsigned)c->stats.hit_requests, (unsigned)(w->seek_blocks - seek), (unsigned)(card.clocks - clocks),
            plain_rounds - rounds, (unsigned)w->check_bad, (unsigned)w->light_bad,
            (unsigned)w->light, (unsigned)w->edc,
#if defined(KUI_TOY_WIRE_SHUT) && KUI_TOY_WIRE_SHUT
            (unsigned)w->shut
#else
            0u
#endif
            , (unsigned)c->suite_source);
        lba += count;
        if((int)i == gesture) {
            CHECK(kui_native_readahead_aux_visit(KUI_NATIVE_RA_CAPTURE_START, 0u, &R, 0u) == 1u);
            printf("  -- the statistics gesture: every counter of the report begins anew --\n");
        }
    }
    printf("totals: requests %u, windows opened %u, given up for an error %u, requests served from a window %u, "
           "programmed blocks of the window %u, card bytes %u, calls %lu, checks failed %u, sampled EDC failed %u, "
           "CMD18 %u, CMD12 %u\n", requests, (unsigned)(movie ? staged[2] + staged[3] : w->other_windows),
        (unsigned)(w->drops[KUI_TOY_WIRE_DROP_ERROR] + c->stats.abandoned), (unsigned)c->stats.hit_requests,
        (unsigned)w->seek_blocks, (unsigned)card.clocks, plain_rounds, (unsigned)w->check_bad,
        (unsigned)w->light_bad, card.cmd18, card.cmd12);
    /* The verified title's movie path checks the EDC itself: a request whose
     * sector fails there is begun again on the plain path, and counted. */
    if(movie) printf("the low reader's movie path: requests it began again on the plain path after its own check %u\n",
        (unsigned)(c->suite[2] + c->suite[3]));
}

/* Reads that reach over the track's end into the next track. One that""")
once("""    printf("Test %u reader, real low reader + auxiliary + stream on the card model:\\n",""",
     """    if(getenv("EDC_PROTO")) {stale_proto(getenv("EDC_PROTO")); return 0;}
    printf("Test %u reader, real low reader + auxiliary + stream on the card model:\\n",""")
p.write_text(t)
print("patched", p)
