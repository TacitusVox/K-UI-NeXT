/* rev-data: random reads, faults, aborts and looks over the real low reader,
 * helper, window, player and GD service. What the game may see is looked at
 * after every event. */
static uint32_t rs = 1u;
static uint32_t rnd(uint32_t n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return n ? rs % n : rs; }
enum { R_FIRST = 45000u, R_LAST = 45302u };
static uint8_t want_cooked[(R_LAST - R_FIRST) * 2048u], want_raw[(R_LAST - R_FIRST) * 2352u];
static uint32_t dma_lo, dma_hi;          /* physical bounds of the destination owed; 0: none */
static uint32_t dma_told;                /* physical end of what the game has been told of */
static unsigned long dma_into_told;
static bool rnd_running;
void rev_dma_store(uint32_t address);
void rev_dma_store(uint32_t address) {
    if(!rnd_running) return;
    if(address < dma_lo || address >= dma_hi) {
        fprintf(stderr, "DMA store at %08x outside the destination [%08x,%08x)\n", address, dma_lo, dma_hi);
        abort();
    }
    if(address < dma_told) ++dma_into_told;
}
static struct {
    unsigned long requests, done, failed, aborted, looks, bad_looks, bad_requests, returned, arms, blocks, shorts, bad, windows, served, foreign, events, late, max_wrong;
} T;
static uint32_t run_stall;               /* a byte in so many is held off, in runs */
static bool in_game_memory(uint32_t dar) { return dar >= 0x0c102000u && dar < 0x0c200000u; }
static bool run_live(void) { return m.rx && in_game_memory(m.dar); }
static bool rev_stall(void) {
    static bool held;
    if(!in_game_memory(m.dar)) return stall();
    if(!run_stall) return false;
    if(held) { held = false; return true; }
    if(rnd(run_stall)) return false;
    held = true; m.late_take = rnd(2u);
    return true;
}
static void rev_started(void) { m.pause = false; }
static uint32_t r_dest, r_bytes, r_sector, r_told, r_token, r_returned;
static const uint8_t *r_want;
static uint8_t r_guard;
enum { GUARD = 4096u };
#define RAM(a) (ram + ((a) - BEGIN))
static void guards(const char *when) {
    for(uint32_t i = 0u; i < GUARD; ++i)
        if(RAM(r_dest - GUARD)[i] != r_guard || RAM(r_dest + r_bytes)[i] != r_guard) {
            fprintf(stderr, "seed state: memory beside the destination changed (%s) at offset %u\n", when, i); abort();
        }
}
static bool r_bad;
static unsigned long resets;
static unsigned long early_reads, early_owed, early_most, abort_raw, abort_all; static bool r_early;
static void look(void) {
    ++T.looks;
    /* N1: the buffer's last line changed while sectors are still owed */
    if(!r_early && R.shared.service.pending && r_bytes >= 8192u) {
        const uint32_t last = (r_dest + r_bytes - 32u) & ~31u;
        bool changed = false;
        for(unsigned i = 0; i < 32u && last + i < r_dest + r_bytes; ++i) changed |= RAM(last)[i] != r_guard;
        if(changed) { r_early = true; ++early_reads; const uint32_t owed = r_bytes / r_sector - R.engine.cursor.done; early_owed += owed; if(owed > early_most) early_most = owed; }
    }
    if(memcmp(RAM(r_dest), r_want, r_told)) {
        ++T.bad_looks;
        if(!r_bad) { r_bad = true; ++T.bad_requests; }
        unsigned wrong = 0;
        for(uint32_t i = 0; i < r_told / r_sector; ++i) wrong += !!memcmp(RAM(r_dest) + i * r_sector, r_want + i * r_sector, r_sector);
        if(wrong > T.max_wrong) T.max_wrong = wrong;
        if(report()->large_returned == r_returned) {
            fprintf(stderr, "wrong data in told sectors with NO request returned by a window: told %u, cursor %u\n",
                (unsigned)r_told, (unsigned)R.engine.cursor.done);
            abort();
        }
    }
}
static void wire(void) {
    if(stream_on()) { m.pause = false; (void)hardware(); return; }
    if(m.rx) {
        if(run_live()) {
            static const uint32_t moves[] = {3u, 40u, 600u, 3000u, 12000u, 70000u};
            m.pause = true; m.pause_at = m.received + rnd(moves[rnd(6u)]); m.rx_delay = 0u;
            const unsigned drip = rev_drip; rev_drip = 0u;
            (void)kui_sci_stream_test_read(SSR, 1u);
            rev_drip = drip;
        } else { m.pause = false; elapse(); (void)kui_sci_stream_test_read(SSR, 1u); }
    }
    if(!stream_on() && kui_sci_stream_busy() && (m.ssr & ORER) && m.scr == 0x50u && rnd(4u)) {
        CHECK(kui_retail_sdk_sci_dispatch(0x4e0u) == 0u);
        check_original_sdk_owner();
    }
}
static void still(void) {
    /* A call of the game's: a run goes on dripping under it, or stands. */
    m.pause = run_live();
    if(m.pause) { m.pause_at = m.received; m.rx_delay = 0u; }
}
static void after(void) {
    if(R.shared.service.pending) dma_told = (r_dest & 0x1fffffffu) + r_told;
}
/* One read of the game's, to its end, its failure or its abort. */
static uint32_t r_next = R_FIRST;
static bool music;
static unsigned long beats, plays;
static void one_read(bool cooked_track, uint32_t last_lba) {
    const bool raw = !cooked_track && !rnd(4u);
    mode(raw ? 2352u : 2048u);
    r_sector = raw ? 2352u : 2048u;
    uint32_t lba = rnd(3u) ? r_next : R_FIRST + rnd(last_lba - R_FIRST);
    if(lba >= last_lba) lba = R_FIRST + rnd(last_lba - R_FIRST);
    static const uint32_t sizes[] = {4u, 20u, 60u, 140u, 260u};
    uint32_t count = 1u + rnd(sizes[rnd(5u)]);
    if(count > last_lba - lba) count = last_lba - lba;
    r_bytes = count * r_sector;
    const bool pio = !rnd(3u);
    const uint32_t lo = BEGIN + 0x104000u, hi = END - 0x2000u - r_bytes;
    r_dest = lo + rnd(hi - lo);
    r_dest &= pio ? ~1u : ~31u;
    r_guard = (uint8_t)(rnd(255u) + 1u);
    memset(RAM(r_dest - GUARD), r_guard, r_bytes + 2u * GUARD);
    r_want = (raw ? want_raw : want_cooked) + (lba - R_FIRST) * r_sector;
    r_told = 0u; r_bad = false; r_early = false; r_returned = report()->large_returned;
    dma_lo = (r_dest + 31u) & 0x1fffffe0u; dma_hi = (r_dest + r_bytes) & 0x1fffffe0u;
    dma_told = 0u;
    put(PARAM, lba + 150u); put(PARAM + 4, count); put(PARAM + 8, r_dest ^ (rnd(4u) ? 0u : 0x20000000u)); put(PARAM + 12, 0);
    still();
    const int32_t token = gd(KUI_GD_REQUEST, pio ? KUI_GD_PIOREAD : KUI_GD_DMAREAD, PARAM);
    if(token <= 0) fprintf(stderr, "refused: lba %u count %u bytes %u dest %08x raw %d pio %d pending %u status %d command %u fault %d\n", (unsigned)lba, (unsigned)count,
        (unsigned)r_bytes, (unsigned)r_dest, raw, pio, (unsigned)R.shared.service.pending, (int)R.shared.service.status, (unsigned)R.shared.service.command, R.shared.port.fault);
    CHECK(token > 0);
    ++T.requests;
    r_next = lba + count;
    const uint32_t abort_at = rnd(12u) ? 0u : 1u + rnd(60u);
    int32_t status = KUI_GD_PROCESSING;
    for(uint32_t n = 1u; status == KUI_GD_PROCESSING; ++n) {
        CHECK(n < 3000000u);
        ++T.events;
        look();
        switch(rnd(8u)) {
        case 0: still(); CHECK(gd(KUI_GD_EXEC, 0, 0) == 0); break;
        case 1: case 2:
            still();
            status = gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
            CHECK(status == KUI_GD_FAILED || get(STATUS + 8u) >= r_told);
            if(status != KUI_GD_FAILED) r_told = get(STATUS + 8u);
            after();
            break;
        case 3:
            clock_counter -= rnd(2000u);
            if(music && rnd(2u)) { still(); clock_counter -= 13021u; cd_beat(); ++beats; }
            break;
        case 4: if(!rnd(40u)) clock_counter -= 200000u; break;
        default: wire(); break;
        }
        look();
        guards("during a read");
        /* faults */
        if(!getenv("REV_CLEAN") && !rnd(300u)) { card.corrupt_lba = card.lba + rnd(12u); card.corrupt_count = 1u + rnd(3u); card.corrupt_custom = true;
            card.corrupt_index = rnd(512u); card.corrupt_mask = (uint8_t)(1u + rnd(255u)); }
        if(!getenv("REV_CLEAN") && !rnd(400u)) { card.bad_token_lba = card.lba + rnd(12u); card.bad_token_count = 1u + rnd(2u); }
        if(!getenv("REV_CLEAN") && !rnd(500u) && run_live()) { m.foreign_during_rx = true; ++T.foreign; }
        if(m.sar == 0x0c200000u && !m.rx && (m.chcr & 1u) && !rnd(6u)) m.chcr = 0u; /* its owner is done with the channel */
        if(!m.rx && !stream_on() && !rnd(300u)) m.chcr = 1u;
        else if(!m.rx && m.chcr == 1u && !rnd(20u)) m.chcr = 0u;
        if(abort_at && n == abort_at && status == KUI_GD_PROCESSING) {
            still();
            const bool owed = R.shared.service.pending;
            static unsigned long how_many[3]; const unsigned how = rnd(3u); ++how_many[how];
            const int32_t answer = how == 0u ? gd(KUI_GD_ABORT, (uint32_t)token, 0) : gd(how == 1u ? KUI_GD_INIT : KUI_GD_RESET, 0, 0);
            if(how) { CHECK(!answer && !R.shared.service.pending); ++resets; }
            if(answer) { CHECK(!owed || !R.shared.service.pending); continue; } /* it was over already */
            ++T.aborted;
            look();
            static uint8_t kept[0x80000 * 2];
            CHECK(r_bytes <= sizeof kept);
            memcpy(kept, RAM(r_dest), r_bytes);
            dma_lo = dma_hi = 0u; /* the destination is the game's again */
            { /* N2: bytes beyond the read's next block that are no longer the game's own */
                const uint32_t from = R.engine.cursor.done * r_sector + r_sector + 512u; unsigned long n = 0;
                for(uint32_t i = from; i < r_bytes; ++i) n += RAM(r_dest)[i] != r_guard;
                ++abort_all; if(n > 64u) ++abort_raw; }
            for(unsigned i = rnd(30u); i; --i) {
                if(rnd(3u)) wire(); else { still(); (void)gd(rnd(2u) ? KUI_GD_EXEC : KUI_GD_CHECK, (uint32_t)token, STATUS); }
                CHECK(!memcmp(kept, RAM(r_dest), r_bytes));
                guards("after an abort");
            }
            still(); (void)gd(KUI_GD_CHECK, (uint32_t)token, STATUS); /* the abort's answer is collected */
            status = KUI_GD_FAILED;
            r_next = R_FIRST + rnd(last_lba - R_FIRST);
            goto over;
        }
    }
    if(status == KUI_GD_COMPLETED) {
        ++T.done;
        CHECK(get(STATUS + 8u) == r_bytes);
        if(memcmp(RAM(r_dest), r_want, r_bytes)) { fprintf(stderr, "a FINISHED read holds wrong data\n"); abort(); }
        guards("at the end");
    } else { ++T.failed; r_next = R_FIRST + rnd(last_lba - R_FIRST); }
over:
    T.returned += report()->large_returned - r_returned;
    dma_lo = dma_hi = dma_told = 0u;
    /* The finished buffer is the game's: nothing more goes there. */
    static uint8_t kept2[0x80000 * 2];
    memcpy(kept2, RAM(r_dest), r_bytes);
    for(unsigned i = rnd(12u); i; --i) {
        if(rnd(3u)) wire(); else { still(); (void)gd(KUI_GD_EXEC, 0, 0); }
        CHECK(!memcmp(kept2, RAM(r_dest), r_bytes));
    }
    if(music && rnd(3u)) {
        /* The game starts a track, and frames go by before its next read. */
        still(); m.pause = false;
        cd_play(rnd(2u) ? cd_a : cd_b, cd_c, rnd(2u) ? 15u : 0u); ++plays;
        for(unsigned i = rnd(40u); i; --i) { clock_counter -= 13021u; if(rnd(5u)) wire(); m.pause = false; cd_beat(); ++beats; }
        CHECK(!memcmp(kept2, RAM(r_dest), r_bytes));
    }
}
static void rev_random(uint32_t seed, unsigned reads) {
    rs = seed * 2654435761u + 0x9e3779b9u; if(!rs) rs = 1u;
    for(unsigned i = 0; i < 16u; ++i) (void)rnd(0u);
    static const unsigned takes[] = {2000u, 2000u, 1000u, 333u, 129u, 61u, 37u, 27u};
    const unsigned take = takes[rnd(8u)];
    const bool scattered = take < 100u && rnd(3u);
    card_cooked = !rnd(4u);
    track_file_offset = !card_cooked && !rnd(3u) ? 2u * rnd(120u) : 0u;
    const bool stale = !card_cooked && !rnd(3u);
    if(stale) { fail_lo = R_FIRST + rnd(280u); fail_hi = fail_lo + 1u + rnd(30u); if(fail_hi > 45299u) fail_hi = 45299u; fail_addr = rnd(2u); }
    light_bad_expected = 1000000u; shut_case_running = true;
    rnd_running = false;
    music = !card_cooked && !track_file_offset && !stale && rnd(2u);
    if(getenv("REV_MUSIC")) { music = true; card_cooked = false; track_file_offset = 0u; fail_lo = fail_hi = 0u; }
    if(getenv("REV_QUIET")) music = false;
    if(music) cd_open(); else open_card(take, scattered, rnd(2u), file_amid, false);
    const bool cooked = card_cooked;
    const uint32_t last = track_file_offset ? 45298u : R_LAST;
    for(uint32_t lba = R_FIRST; lba < last; ++lba) {
        CHECK(kui_retail_image_read(&reference, lba, 1u, KUI_GAME_SECTOR_MODE1, want_cooked + (lba - R_FIRST) * 2048u, 2048u) == KUI_GAME_OK);
        if(!cooked) CHECK(kui_retail_image_read(&reference, lba, 1u, KUI_GAME_SECTOR_RAW, want_raw + (lba - R_FIRST) * 2352u, 2352u) == KUI_GAME_OK);
    }
    m.stall_hook = rev_stall; m.on_dma_start = rev_started;
    card.nac = rnd(3u) ? 1u : 1u + rnd(40u); card.nac_first = 1u + rnd(60u);
    m.delay = rnd(2u) ? 1000u : rnd(4000u);
    static const uint32_t stalls_of[] = {0u, 0u, 0u, 30000u, 9000u, 2500u};
    run_stall = stalls_of[rnd(6u)];
    static const uint32_t means[] = {0u, 0u, 4000u, 1500u};
    stall_mean = means[rnd(4u)]; stall_dense = rnd(60u); stall_seed = seed | 1u;
    rev_drip = rnd(2u) ? 0u : 1u + rnd(300u); rev_drip_seed = seed;
    rnd_running = true;
    r_next = R_FIRST + rnd(200u);
    const uint32_t *run = kui_toy_cdda_run_counts();
    const uint32_t a0 = run[0], s0 = run[1], b0 = run[2], r0 = run[3];
    for(unsigned i = 0; i < reads; ++i) one_read(cooked, last);
    T.arms += run[0] - a0; T.shorts += run[1] - s0; T.blocks += run[2] - b0; T.bad += run[3] - r0;
    if(music) cd_close();
    T.windows += report()->other_windows; T.served += kui_native_readahead_aux_context.stats.hit_requests;
    rnd_running = false;
    m.pause = false; rev_drip = 0u; m.on_dma_start = NULL; stall_mean = 0u; run_stall = 0u;
    card_cooked = false; track_file_offset = 0u; fail_lo = fail_hi = 0u; fail_addr = false;
}
static int rev_random_main(uint32_t from, uint32_t seeds, unsigned reads) {
    for(uint32_t s = from; s < from + seeds; ++s) { if(getenv("REV_SAY")) fprintf(stderr, "seed %u\n", (unsigned)s); rev_random(s, reads); }
    printf("random: %lu reads (%lu finished exact, %lu failed, %lu aborted), %lu events, %lu looks\n"
           "  runs armed %lu, blocks from runs %lu, short %lu, ended on a bad block %lu; windows %lu, requests served by them %lu; "
           "channel taken under a run %lu\n"
           "  requests a window gave back %lu; reads with WRONG told sectors %lu (looks %lu, up to %lu sectors); raw bytes stored into told sectors %lu\n",
        T.requests, T.done, T.failed, T.aborted, T.events, T.looks, T.arms, T.blocks, T.shorts, T.bad, T.windows, T.served, T.foreign,
        T.returned, T.bad_requests, T.bad_looks, T.max_wrong, dma_into_told);
    printf("  of the reads ended early, %lu by INIT or RESET\n", resets);
    printf("  N1: reads of 8 KiB and more whose last line changed with sectors still owed: %lu (owed then: %lu.%lu on average, %lu at most); N2: aborted reads with other bytes left past the delivered part: %lu of %lu\n",
        early_reads, early_reads ? early_owed / early_reads : 0, early_reads ? early_owed * 10u / early_reads % 10u : 0, early_most, abort_raw, abort_all);
    printf("  music: %lu plays begun, %lu heartbeats of the worker\n", plays, beats);
    return 0;
}
