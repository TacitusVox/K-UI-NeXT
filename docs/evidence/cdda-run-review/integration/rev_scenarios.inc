/* rev-data: runs behind a window that is given up under a large request.
 * Real low reader, helper, player (with the run rules), GD service; the
 * project's own card and register model. */
#include <pthread.h>
unsigned long run_bytes_stored;
uint32_t kui_wire_test_late_offset(void);
uint32_t kui_wire_test_late_offset(void) { return 0u; }
const uint32_t *kui_toy_cdda_run_counts(void);
#if !KUI_TOY_CDDA_RUN
const uint32_t *kui_toy_cdda_run_counts(void) { static const uint32_t none[4]; return none; }
#endif

/* The first sector below what the game has been TOLD is complete that does
 * not hold the image's bytes; ~0 if none. *wrong: how many. */
static uint32_t told_wrong(uint32_t lba, uint32_t told_bytes, uint32_t dest, unsigned *wrong) {
    uint32_t first = ~0u; *wrong = 0u;
    static uint8_t one[2352];
    for(uint32_t i = 0; i < told_bytes / 2048u; ++i) {
        CHECK(kui_retail_image_read(&reference, lba + i, 1u, KUI_GAME_SECTOR_MODE1, one, sizeof one) == KUI_GAME_OK);
        if(memcmp(ram + (dest - BEGIN) + (size_t)i * 2048u, one, 2048u)) { if(first == ~0u) first = i; ++*wrong; }
    }
    return first;
}
/* `bytes` more bytes on the wire, and the SCI's error interrupt if one is due. */
static void wire_moment(unsigned bytes) {
    if(m.rx) {
        m.pause = true; m.pause_at = m.received + bytes; m.rx_delay = 0;
        (void)kui_sci_stream_test_read(SSR, 1u);
    }
    if((stream_on() || kui_sci_stream_busy()) && (m.ssr & ORER) && m.scr == 0x50u) {
        CHECK(kui_retail_sdk_sci_dispatch(0x4e0u) == 0u);
        check_original_sdk_owner();
    }
}
static void follow(const char *what, int32_t token, uint32_t lba, uint32_t count, unsigned bytes) {
    const uint32_t *run = kui_toy_cdda_run_counts();
    const uint32_t arms = run[0], blocks = run[2];
    unsigned looks = 0, bad_looks = 0, most = 0, rounds = 0;
    uint32_t first_told = 0, first_bad = ~0u, first_cursor = 0; uint8_t sample[16] = {0};
    int32_t status = KUI_GD_PROCESSING;
    while(status == KUI_GD_PROCESSING) {
        CHECK(++rounds < 400000u);
        if(stream_on()) (void)hardware(); else wire_moment(bytes);
        if(rounds % 3u == 0u) CHECK(gd(KUI_GD_EXEC, 0, 0) == 0);
        status = gd(KUI_GD_CHECK, (uint32_t)token, STATUS);
        const uint32_t told = get(STATUS + 8u);       /* gdGdcGetCmdStat's transferred bytes */
        unsigned wrong; const uint32_t at = told_wrong(lba, told, ANY_OUTPUT, &wrong);
        ++looks;
        if(wrong) {
            if(!bad_looks) { first_told = told; first_bad = at; first_cursor = R.engine.cursor.done;
                memcpy(sample, ram + (ANY_OUTPUT - BEGIN) + (size_t)at * 2048u + 512u, sizeof sample); }
            ++bad_looks; if(wrong > most) most = wrong;
        }
    }
    m.pause = false;
    printf("%s: runs armed %u, blocks from runs %u; the game's CHECK looked %u times", what,
        (unsigned)(run[0] - arms), (unsigned)(run[2] - blocks), looks);
    if(!bad_looks) printf(": every sector it was told of was right each time");
    else {
        printf(": %u looks with WRONG data in sectors already reported complete, up to %u sectors at once\n"
               "     first: told %u bytes (%u sectors) while the reader's cursor stood at sector %u; sector %u wrong, its bytes from 512 on: ",
            bad_looks, most, (unsigned)first_told, (unsigned)(first_told / 2048u), (unsigned)first_cursor, (unsigned)first_bad);
        for(unsigned i = 0; i < sizeof sample; ++i) printf("%02x ", sample[i]);
    }
    printf("\n     end: status %d, %u bytes; ", (int)status, (unsigned)get(STATUS + 8u));
    if(status == KUI_GD_COMPLETED) { any_compare(lba, count); printf("the finished read is exact\n"); }
    else printf("not completed\n");
}
/* A: the project's any_returned(): the window marked in error under a read. */
static void rev_error(uint32_t count, unsigned bytes) {
    open_card(2000u, false, true, file_amid, false);
    plain_read(45010u, 5u);
    const int32_t token = any_begin(45015u, count);
    for(unsigned n = 0u; n < 100000u && R.engine.cursor.done < 40u; ++n)
        if(!hardware()) CHECK(gd(KUI_GD_EXEC, 0, 0) == 0);
    CHECK(kui_native_readahead_aux_context.movie_ahead.variant && R.engine.cursor.done >= 40u);
    CHECK(gd(KUI_GD_CHECK, (uint32_t)token, STATUS) == KUI_GD_PROCESSING);
    kui_native_readahead_aux_context.movie_ahead.error = true;
    char what[160]; snprintf(what, sizeof what, "  A window in error under a read of %u sectors after %u, wire %u bytes a look",
        (unsigned)count, (unsigned)(get(STATUS + 8u) / 2048u), bytes);
    follow(what, token, 45015u, count, bytes);
}
/* B: nothing set by hand: one sector of the disc image carries a stale EDC
 * (the data right), as a patched image has. */
static void rev_stale_edc(uint32_t count, uint32_t stale, unsigned bytes) {
    fail_lo = 45015u + stale; fail_hi = fail_lo + 1u;
    shut_case_running = true;
    open_card(2000u, false, true, file_amid, false);
    fail_lo = fail_hi = 0u;
    plain_read(45010u, 5u);
    const int32_t token = any_begin(45015u, count);
    char what[160]; snprintf(what, sizeof what, "  B read of %u sectors whose sector %u has a stale EDC in the image, wire %u bytes a look",
        (unsigned)count, (unsigned)stale, bytes);
    follow(what, token, 45015u, count, bytes);
    printf("     window given up in error %u times, request returned %u times\n",
        (unsigned)report()->drops[KUI_TOY_WIRE_DROP_ERROR], (unsigned)report()->large_returned);
    shut_case_running = false;
}
/* B2: a patched image: a stretch of sectors with a stale EDC (the data right),
 * or one sector whose header carries another address; nothing set by hand. */
static void rev_patched(uint32_t count, uint32_t lo, uint32_t n, bool addr, unsigned bytes) {
    const uint32_t light_before = light_bad_expected; light_bad_expected = 100000u;
    fail_lo = 45015u + lo; fail_hi = fail_lo + n; fail_addr = addr;
    shut_case_running = true;
    open_card(2000u, false, true, file_amid, false);
    plain_read(45010u, 5u);
    const int32_t token = any_begin(45015u, count);
    char what[200]; snprintf(what, sizeof what, "  B2 read of %u sectors, image with %s at sector %u of it (%u long), wire %u bytes a look",
        (unsigned)count, addr ? "another header address" : "a stale EDC", (unsigned)lo, (unsigned)n, bytes);
    follow(what, token, 45015u, count, bytes);
    printf("     window given up in error %u times, waiting %u, request returned %u times\n",
        (unsigned)report()->drops[KUI_TOY_WIRE_DROP_ERROR], (unsigned)report()->drops[KUI_TOY_WIRE_DROP_WAITING], (unsigned)report()->large_returned);
    fail_lo = fail_hi = 0u; fail_addr = false; light_bad_expected = light_before;
    shut_open(false);
    shut_case_running = false;
}
/* C: the project's any_in_vain(): the wire brings nothing for a quarter second. */
static void rev_in_vain(uint32_t count, unsigned bytes) {
    any_filled();
    m.delay = 100000u;
    const int32_t token = any_begin(45020u, count);
    for(unsigned calls = 0u, same = 0u; same < 4u; ++calls) {
        CHECK(calls < 200u);
        const uint32_t before = R.engine.cursor.done;
        CHECK(gd(KUI_GD_EXEC, 0, 0) == 0);
        CHECK(gd(KUI_GD_CHECK, (uint32_t)token, STATUS) == KUI_GD_PROCESSING);
        same = R.engine.cursor.done == before ? same + 1u : 0u;
    }
    CHECK(get(STATUS + 8u) == R.engine.cursor.done * KUI_GAME_DATA_BYTES);
    clock_counter -= 195312u + 1000u;
    CHECK(gd(KUI_GD_EXEC, 0, 0) == 0);
    m.delay = 0u;
    char what[200]; snprintf(what, sizeof what, "  C a read of %u sectors, told of %u, then a quarter second without a sector, wire %u bytes a look",
        (unsigned)count, (unsigned)(get(STATUS + 8u) / 2048u), bytes);
    follow(what, token, 45020u, count, bytes);
    printf("     window given up waiting %u times, request returned %u times\n",
        (unsigned)report()->drops[KUI_TOY_WIRE_DROP_WAITING], (unsigned)report()->large_returned);
}
#include "rev_random.inc"
static int rev_main(void) {
    setvbuf(stdout, NULL, _IOLBF, 0);
    toy_cdda_test_player = hook_player;
    toy_cdda_test_mail = &kui_toy_cdda_mail;
    for(unsigned i = 0; i < 256u; ++i) {
        unsigned j = i << 1; if(j & 0x100u) j ^= 0x11du;
        ecc_f[i] = (uint8_t)j; ecc_b[i ^ j] = (uint8_t)i;
    }
    sdir_answer = 1u;
    if(getenv("REV_SEEDS")) return rev_random_main((uint32_t)atoi(getenv("REV_FROM") ? getenv("REV_FROM") : "1"), (uint32_t)atoi(getenv("REV_SEEDS")), 12u);
    rev_error(150u, 100000u);
    rev_error(150u, 6000u);
    rev_error(150u, 1500u);
    rev_error(80u, 6000u);
    rev_stale_edc(150u, 90u, 6000u);
    rev_stale_edc(120u, 40u, 6000u);
    rev_patched(150u, 70u, 40u, false, 6000u);
    rev_patched(150u, 70u, 1u, true, 6000u);
    rev_patched(150u, 110u, 1u, true, 1500u);
    rev_patched(250u, 200u, 1u, true, 6000u);
    rev_in_vain(150u, 6000u);
    rev_in_vain(250u, 1500u);
    printf("run bytes stored in all: %lu\n", run_bytes_stored);
    return 0;
}
static int rc_main;
static void *low_stack(void *unused) { (void)unused; rc_main = getenv("REV_ALL") ? fixture_main() : rev_main(); return NULL; }
int main(void) {
    /* The run call passes a pointer to a stack variable in 32 bits: a stack below 4 GiB. */
    void *stack = mmap(NULL, 64u << 20, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT, -1, 0);
    CHECK(stack != MAP_FAILED);
    pthread_attr_t a; pthread_t t;
    pthread_attr_init(&a); CHECK(!pthread_attr_setstack(&a, stack, 64u << 20));
    CHECK(!pthread_create(&t, &a, low_stack, NULL)); pthread_join(t, NULL);
    return rc_main;
}
