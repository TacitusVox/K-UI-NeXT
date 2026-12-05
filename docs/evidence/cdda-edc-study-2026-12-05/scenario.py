#!/usr/bin/env python3
"""Study tool (EDC rule, 5 December 2026). Adds one measuring scenario to a
COPY of the whole reader's host model (tests/test_toy_wire_integration.c):
an image some of whose raw sectors fail the window's check as stored, read
by consecutive requests. Nothing in the repository is changed by it.

usage: python3 -I scenario.py TREE

The built test then takes, in place of its own scenarios:
  EDC_PROTO=none | all | LO | LO-HI     which sectors fail as stored (HI excluded)
  EDC_KIND=edc | addr   how they fail: the stored EDC is stale (the default),
                or the header carries another address (the track's place
                plus 1,000) with an EDC that fits it. The data is right
                either way.
  EDC_R=4       sectors a request      EDC_N=30   requests
  EDC_AT=45010  the first request's sector
  EDC_JUMP=K:LBA[,K:LBA]  request K (counted from 0) begins at LBA, not where
                the one before ended: it follows nothing, so it opens no window
  EDC_GESTURE=K the statistics gesture behind request K
  EDC_RESTART=K the reader started anew behind request K (a new launch)
  EDC_CRC=K     the next K blocks the card sends from request EDC_CRC_AT
                (1 unless given) on arrive damaged: their CRC16 refuses them
  EDC_MOVIE=1   the verified title's movie file lies over the track and
                plays: the requests are its refills, from the fixture's
                first (EDC_AT is not used), "open" counts its windows, and
                a last line counts the requests the auxiliary's movie path
                began again on the plain path after its own EDC check
The pace. As the model stands, nothing takes time: a call of the game's does
all the card work its 64 steps allow. With
  EDC_BLOCK=T   each programmed block of the window's seek costs T ticks of
                the reader's clock (1.28 microseconds a tick; 953 is the
                console's 1.22 ms), so the seek's 1.5 ms a call bounds it
  EDC_FRAME=T   T ticks pass between two rounds of the game's loop (13021
                is a sixtieth of a second); the wire runs meanwhile, up to
                what the stream's best pace brings in that time
  EDC_CALLS=2|1 the game's loop: EXEC and CHECK each round, or one of the
                two in turn. Unset: the model's own loop (CHECK each round,
                EXEC every third)
the game's loop is paced, and the quarter second a waiting read gives a
window that does not grow (toy_wire_stay) is measured as well.

It prints one line a request and the totals: windows opened so far (open),
given up for an error (gone), given up because the read waited and the
window did not grow (wait), requests served from a window (hit); then for
this request the window's programmed blocks (seekb), the bytes clocked on
the card (cardbyte), the rounds of the game's loop until it was complete
and the ticks they took; then sectors that failed their check so far (bad),
sampled ones that failed the EDC (LB), sectors through the lighter check and
through the EDC, the rule's word and the flag that makes the disc a source
of windows (src). The track is 45000 to 45299; the fixture's movie file is
moved to the track's end, so every read here is an ordinary one."""
import sys
import pathlib

tree = pathlib.Path(sys.argv[1])
p = tree / "tests/test_toy_wire_integration.c"
t = p.read_text()


def once(old, new):
    global t
    assert t.count(old) == 1, (t.count(old), old[:60])
    t = t.replace(old, new)


# 0. the reader's clock: time passes with the window's programmed blocks
q = tree / "tests/test_toy_sdk_liveness.c"
u = q.read_text()
for old, new in (
    ("uint32_t kui_native_readahead_aux_test_read(uint32_t address, unsigned width) {\n",
     "static uint32_t (*edc_time_hook)(void);\n"
     "uint32_t kui_native_readahead_aux_test_read(uint32_t address, unsigned width) {\n"),
    ("        clock_counter -= refill_clock_extra_ticks;\n",
     "        clock_counter -= refill_clock_extra_ticks + (edc_time_hook ? edc_time_hook() : 0u);\n"),
):
    assert u.count(old) == 1, (u.count(old), old[:60])
    u = u.replace(old, new)
q.write_text(u)

# 1. sectors that fail the window's check as stored
once("""static void install_raw_sector(uint32_t lba, bool with_parity) {""",
     """static uint32_t stale_lo, stale_hi;
static bool stale_addr;
static void install_raw_sector(uint32_t lba, bool with_parity) {""")
once("""    const uint32_t fad = lba + 150u;
    raw[12] = bcd_field(fad / 4500u);
    raw[13] = bcd_field((fad / 75u) % 60u);
    raw[14] = bcd_field(fad % 75u);
""",
     """    const uint32_t fad = lba + 150u;
    const bool stale = lba >= stale_lo && lba < stale_hi;
    /* another address in the header, with an EDC that fits it */
    const uint32_t head = stale && stale_addr ? fad + 1000u : fad;
    raw[12] = bcd_field(head / 4500u);
    raw[13] = bcd_field((head / 75u) % 60u);
    raw[14] = bcd_field(head % 75u);
""")
once("""    CHECK(kui_sector_edc_valid_at(raw, fad));
    for(unsigned i = 0u; i < sizeof(raw); ++i) {""",
     """    if(stale && !stale_addr) raw[16u + KUI_GAME_DATA_BYTES] ^= 0x5au; /* the stored EDC is stale */
    if(stale) CHECK(!kui_sector_edc_valid_at(raw, fad) && kui_sector_edc_valid(raw) == stale_addr);
    else CHECK(kui_sector_edc_valid_at(raw, fad));
    for(unsigned i = 0u; i < sizeof(raw); ++i) {""")
# 2. the rounds a request took until it was complete, and the paced loop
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
     r"""static uint32_t edc_block_ticks, edc_blocks_seen, edc_frame;
static unsigned edc_calls;
/* What the window's programmed blocks since the last look cost. */
static uint32_t edc_time(void) {
    const uint32_t now = report()->seek_blocks;
    if(now < edc_blocks_seen) edc_blocks_seen = now; /* the count began anew */
    const uint32_t ticks = (now - edc_blocks_seen) * edc_block_ticks;
    edc_blocks_seen = now;
    return ticks;
}
/* A read by a game whose loop comes round every edc_frame ticks. */
static void paced_read(uint32_t lba, uint32_t count) {
    memset(ram + (OUTPUT - BEGIN), 0xa5, 64u * 2352u + 16u);
    const int32_t token = request(lba, count, OUTPUT);
    invariants();
    int32_t status = KUI_GD_PROCESSING;
    for(unsigned n = 0u; status == KUI_GD_PROCESSING; ++n) {
        CHECK(n < 200000u);
        ++plain_rounds;
        if(n && edc_frame) {
            /* Meanwhile the wire runs: at most what the stream's best pace
             * (two bytes a tick) brings in that time. */
            clock_counter -= edc_frame;
            const uint32_t clocked = card.clocks;
            for(unsigned step = 0u; step < 4096u && hardware() && card.clocks - clocked < 2u * edc_frame; ++step) {}
        } else (void)hardware();
        if(edc_calls == 1u) {
            if(n & 1u) status = gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
            else CHECK(gd(KUI_GD_EXEC, 0, 0) == 0);
        } else {
            CHECK(gd(KUI_GD_EXEC, 0, 0) == 0);
            status = gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
        }
        invariants();
    }
    CHECK(status == KUI_GD_COMPLETED);
    CHECK(get(STATUS + 8u) == count * R.shared.service.sector_bytes && !get(STATUS + 4u));
    compare(lba, count, OUTPUT);
}
static void stale_proto(const char *what) {
    const unsigned r = getenv("EDC_R") ? (unsigned)atoi(getenv("EDC_R")) : 4u;
    const unsigned n = getenv("EDC_N") ? (unsigned)atoi(getenv("EDC_N")) : 30u;
    if(!strcmp(what, "all")) {stale_lo = 45000u; stale_hi = 45300u;}
    else if(!strcmp(what, "none")) {stale_lo = stale_hi = 0u;}
    else {
        stale_lo = (uint32_t)atoi(what);
        stale_hi = strchr(what, '-') ? (uint32_t)atoi(strchr(what, '-') + 1) : stale_lo + 1u;
    }
    stale_addr = getenv("EDC_KIND") && !strcmp(getenv("EDC_KIND"), "addr");
    light_bad_expected = 100000u;
    const bool movie = getenv("EDC_MOVIE") && atoi(getenv("EDC_MOVIE"));
    const int gesture = getenv("EDC_GESTURE") ? atoi(getenv("EDC_GESTURE")) : -1;
    const int restart = getenv("EDC_RESTART") ? atoi(getenv("EDC_RESTART")) : -1;
    const unsigned crc = getenv("EDC_CRC") ? (unsigned)atoi(getenv("EDC_CRC")) : 0u;
    const int crc_at = getenv("EDC_CRC_AT") ? atoi(getenv("EDC_CRC_AT")) : 1;
    edc_block_ticks = getenv("EDC_BLOCK") ? (uint32_t)atoi(getenv("EDC_BLOCK")) : 0u;
    edc_frame = getenv("EDC_FRAME") ? (uint32_t)atoi(getenv("EDC_FRAME")) : 0u;
    edc_calls = getenv("EDC_CALLS") ? (unsigned)atoi(getenv("EDC_CALLS")) : 0u;
    const bool paced = edc_calls || edc_frame;
    if(movie) open_movie(2000u, false, true);
    else open_card(2000u, false, true, (struct kui_toy_movie_range){45290u, 8u}, false);
    edc_blocks_seen = 0u;
    edc_time_hook = edc_time;
    const struct kui_toy_wire_report *w = report();
    const struct kui_native_readahead_aux_context *c = &kui_native_readahead_aux_context;
    const uint32_t *staged = c->diagnostics.stage_result[KUI_NATIVE_RA_STAGE_NONE];
    uint32_t lba = movie ? FIRST : getenv("EDC_AT") ? (uint32_t)atoi(getenv("EDC_AT")) : 45010u;
    printf("%s in [%u,%u), requests of %u sectors from %u\n", stale_addr ? "another address in the header" : "stale EDC",
        (unsigned)stale_lo, (unsigned)stale_hi, r, (unsigned)lba);
    if(paced || edc_block_ticks)
        printf("pace: a programmed block of the window %u ticks, %u ticks between rounds, %s\n", (unsigned)edc_block_ticks,
            (unsigned)edc_frame, edc_calls == 1u ? "EXEC and CHECK in turn, one a round" : edc_calls ? "EXEC and CHECK each round" :
            "the model's own loop");
    printf("%6s %3s | %4s %4s %4s %4s | %5s %8s %6s %8s | %4s %3s %5s %5s | %8s %3s\n", "lba", "n", "open", "gone", "wait", "hit",
        "seekb", "cardbyte", "rounds", "ticks", "bad", "LB", "light", "edc", "word", "src");
    unsigned requests = 0u;
    const uint32_t clock_first = clock_counter;
    for(unsigned i = 0u; i <= n; ++i) {
        const char *jump = getenv("EDC_JUMP");
        for(; jump && *jump; jump = strchr(jump, ',') ? strchr(jump, ',') + 1 : NULL)
            if((unsigned)atoi(jump) == i && strchr(jump, ':')) {
                lba = (uint32_t)atoi(strchr(jump, ':') + 1);
                printf("  -- the game reads elsewhere: from %u --\n", (unsigned)lba);
            }
        if(lba + r > (movie ? WINDOW_END : 45289u)) break;
        const uint32_t seek = w->seek_blocks, clocks = card.clocks, clock_before = clock_counter;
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
        } else if(paced) paced_read(lba, count);
        else plain_read(lba, count);
        ++requests;
        printf("%6u %3u | %4u %4u %4u %4u | %5u %8u %6lu %8u | %4u %3u %5u %5u | %08x %3u\n", (unsigned)lba, count,
            (unsigned)(movie ? staged[2] + staged[3] : w->other_windows),
            (unsigned)(w->drops[KUI_TOY_WIRE_DROP_ERROR] + c->stats.abandoned),
            (unsigned)w->drops[KUI_TOY_WIRE_DROP_WAITING],
            (unsigned)c->stats.hit_requests, (unsigned)(w->seek_blocks - seek), (unsigned)(card.clocks - clocks),
            plain_rounds - rounds, (unsigned)(clock_before - clock_counter), (unsigned)w->check_bad, (unsigned)w->light_bad,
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
        if((int)i == restart) {
            if(movie) open_movie(2000u, false, true);
            else open_card(2000u, false, true, (struct kui_toy_movie_range){45290u, 8u}, false);
            printf("  -- the reader started anew: word %08x, src %u --\n",
#if defined(KUI_TOY_WIRE_SHUT) && KUI_TOY_WIRE_SHUT
                (unsigned)w->shut,
#else
                0u,
#endif
                (unsigned)c->suite_source);
        }
    }
    printf("totals: requests %u, windows opened %u, given up for an error %u, given up waiting %u, "
           "requests served from a window %u, programmed blocks of the window %u, card bytes %u, rounds %lu, ticks %u, "
           "checks failed %u, sampled EDC failed %u, CMD18 %u, CMD12 %u\n", requests,
        (unsigned)(movie ? staged[2] + staged[3] : w->other_windows),
        (unsigned)(w->drops[KUI_TOY_WIRE_DROP_ERROR] + c->stats.abandoned), (unsigned)w->drops[KUI_TOY_WIRE_DROP_WAITING],
        (unsigned)c->stats.hit_requests, (unsigned)w->seek_blocks, (unsigned)card.clocks, plain_rounds,
        (unsigned)(clock_first - clock_counter), (unsigned)w->check_bad, (unsigned)w->light_bad, card.cmd18, card.cmd12);
    /* The verified title's movie path checks the EDC itself: a request whose
     * sector fails there is begun again on the plain path, and counted. */
    if(movie) printf("the auxiliary's movie path: requests it began again on the plain path after its own check %u\n",
        (unsigned)(c->suite[2] + c->suite[3]));
}

/* Reads that reach over the track's end into the next track. One that""")
once("""    printf("Test %u reader, real low reader + auxiliary + stream on the card model:\\n",""",
     """    if(getenv("EDC_PROTO")) {stale_proto(getenv("EDC_PROTO")); return 0;}
    printf("Test %u reader, real low reader + auxiliary + stream on the card model:\\n",""")
p.write_text(t)
print("patched", p)
