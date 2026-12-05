/* SPDX-License-Identifier: GPL-3.0-only
 * Test 104 (WHOSE): the report with the two rows of the game's spare timers
 * (CD T, CD TF), as the worker formats it. The formatter is the production
 * source under the recipe's switches, with the scaffold of
 * tests/test_toy_cdda_report_slots.c.
 *
 * usage: test-toy-cdda-report-whose STREAM.TXT
 *
 * 1. Room. With every counter of every block at its widest (all ones) the
 *    report holds every row it holds with every counter at zero, in the same
 *    order, the two new rows with all their digits, and its end mark. A row
 *    that does not fit is left out whole by the formatter, so a missing
 *    label is how a report too long would show. That is the report of a
 *    title the reader does not hold for the verified Toy Commander: Test
 *    103's console reports, Toy Commander's among them, are all of that
 *    kind. With the verified title's five movie rows behind the music's,
 *    the widest report leaves movie rows out: three with this test's two
 *    rows (and one without them, by the rows' lengths). Every CD row is
 *    there in both, and the left-out rows are printed.
 * 2. STREAM.TXT, for the report tool's test
 *    (tests/test_toy_cdda_report_whose.py): slots whose session memory is
 *    authored here. */
#define KUI_TOY_CDDA_REPORT_WHOSE 1
#include "test_toy_cdda_report_slots.c"

#if !KUI_TOY_WIRE_WHOSE
#error "Test 104's report: build it with the recipe's switches and TOY_WIRE_WHOSE=1"
#endif

static kui_retail_async_region_type region_;
static struct kui_native_ra_public ra_;
static char text_[2][KUI_TOY_REPORT_FILE_BYTES + 2u];

static void format(char *text) {
    memset(text, 0, KUI_TOY_REPORT_FILE_BYTES + 2u);
    toy_report_format(text, &ra_, &region_.shared.stream.stats, 66u);
    assert(!text[KUI_TOY_REPORT_FILE_BYTES]);
    assert(!memcmp(text + KUI_TOY_REPORT_FILE_BYTES - 12u, "\nEND REPORT\n", 12u));
}
static void fill(int byte, bool movies) {
    memset(&wire, byte, sizeof(wire));
    wire.magic = KUI_TOY_WIRE_REPORT_MAGIC;
    memset(&ra_, byte, sizeof(ra_));
    memset(&region_, byte, sizeof(region_));
    memset(&kui_toy_cdda_drive, byte, sizeof(kui_toy_cdda_drive));
    memset(&kui_toy_cdda_mail, byte, sizeof(kui_toy_cdda_mail));
    memset(&kui_toy_cdda_output, byte, sizeof(kui_toy_cdda_output));
    /* The verified title's movie rows are in the report or not, whatever
     * the counters hold. */
    ra_.demand.owner_verified = movies;
}
/* The label lines of a report: the head's four lines, then of each row its
 * first line. Returns how many, and the text's used length before the pad. */
static unsigned labels(const char *text, const char *found[], unsigned most, unsigned *used) {
    unsigned n = 0, line = 0;
    const char *at = text, *const end = text + KUI_TOY_REPORT_FILE_BYTES - 12u;
    while(at < end && *at != ' ') {
        const char *stop = memchr(at, '\n', (size_t)(end - at));
        assert(stop);
        if(line < 4u || !((line - 4u) & 1u)) {
            assert(n < most);
            found[n++] = at;
        }
        ++line;
        at = stop + 1;
    }
    /* Every row has both its lines, and only blanks follow. */
    assert(line >= 4u && !((line - 4u) & 1u));
    for(const char *p = at; p < end; ++p) assert(*p == ' ');
    *used = (unsigned)(at - text);
    return n;
}
static bool same_line(const char *a, const char *b) {
    for(;; ++a, ++b) {
        if(*a != *b) return false;
        if(*a == '\n') return true;
    }
}
static const char *row(const char *text, const char *label) {
    char line[64];
    const int n = snprintf(line, sizeof(line), "\n%s\n", label);
    assert(n > 0 && (size_t)n < sizeof(line));
    const char *at = strstr(text, line);
    assert(at);
    return at + n;
}

int main(int argc, char **argv) {
    (void)toy_suite_save_report;
    (void)slot;
#if KUI_TOY_WIRE_TITLES
    (void)toy_report_pages;
#endif
    assert(argc == 2);
    const char *zero[64], *full[64];
    unsigned used_zero, used_full;
    fill(0, false);
    format(text_[0]);
    fill(0xff, false);
    format(text_[1]);
    unsigned rows_zero = labels(text_[0], zero, 64u, &used_zero), rows_full = labels(text_[1], full, 64u, &used_full);
    assert(!strncmp(text_[1], KUI_TOY_WIRE_SHUT ? "K-UI TOY COMMANDER REPORT\nTEST 105\nBUILD DEADBEEF0123\n" :
        "K-UI TOY COMMANDER REPORT\nTEST 104\nBUILD DEADBEEF0123\n", 54u));
    assert(rows_zero == rows_full);
    for(unsigned i = 0; i < rows_zero; ++i) assert(same_line(zero[i], full[i]));
    /* The two rows, the report's last, behind the music's, with all their
     * digits and with none. */
    assert(!strncmp(row(text_[1], "CD C VIS TICK HB LONG RND SEEK") + 54u, "CD T ON OFF ST LS COR CNT\n", 26u));
    assert(!strncmp(row(text_[1], "CD T ON OFF ST LS COR CNT"),
        "FFFF FFFF FFFFFFFF FFFFFFFF FFFFFFFF FFFFFFFF\nCD TF A B\nFFFFFFFF FFFFFFFF\n ", KUI_TOY_WIRE_SHUT ? 73u : 74u));
    assert(!strncmp(row(text_[0], "CD T ON OFF ST LS COR CNT"), "0 0 0 0 0 0\nCD TF A B\n0 0\n ", KUI_TOY_WIRE_SHUT ? 26u : 27u));
#if KUI_TOY_WIRE_SHUT
    /* Test 105 (SHUT): its row is the report's last, behind them. */
#define SHUT_ROW (KUI_TOY_WIRE_SHUT_CONTROL ? "CD EC OW ER WT BAD ST SRC" : "CD E OW ER WT BAD ST SRC")
    assert(!strncmp(row(text_[1], "CD TF A B") + 18u, SHUT_ROW, strlen(SHUT_ROW)));
    printf("  the row %s at its widest: %.*s; with every counter at zero: %.*s\n", SHUT_ROW,
        (int)strcspn(row(text_[1], SHUT_ROW), "\n"), row(text_[1], SHUT_ROW),
        (int)strcspn(row(text_[0], SHUT_ROW), "\n"), row(text_[0], SHUT_ROW));
    fflush(stdout);
    assert(!strncmp(row(text_[1], SHUT_ROW), "FFFFFFFF FFFFFFFE FFFFFFFF FFFFFFFF FFFFFFFF FFFFFFFF\n ", 55u));
    assert(!strncmp(row(text_[0], SHUT_ROW), "0 0 0 0 0 0\n ", 13u));
#endif
    const unsigned room = KUI_TOY_REPORT_FILE_BYTES - 12u;
    printf("PASS Test %u report at its widest: %u rows, each of the report with every counter at zero, in its order, "
           "CD T and CD TF with all their digits behind the music's rows%s, and the end mark; %u of %u places used, %u "
           "free (Test 104's two rows take 100 of them)\n", KUI_TOY_WIRE_SHUT ? 105u : 104u, rows_full - 4u,
        KUI_TOY_WIRE_SHUT ? ", Test 105's row behind them" : "", used_full, room, room - used_full);
    /* With the verified title's movie rows. */
    const unsigned music = rows_full;
    fill(0, true);
    format(text_[0]);
    fill(0xff, true);
    format(text_[1]);
    rows_zero = labels(text_[0], zero, 64u, &used_zero);
    rows_full = labels(text_[1], full, 64u, &used_full);
    /* (Test 105's row at its widest takes the room of one more of them.) */
    assert(rows_zero == music + 5u && rows_full == music + (KUI_TOY_WIRE_SHUT ? 1u : 2u));
    for(unsigned i = 0; i < rows_full; ++i) assert(same_line(zero[i], full[i]));
    printf("  with the verified title's five movie rows behind them: every CD row and the end mark; at the widest %u "
           "movie rows are left out whole (", rows_zero - rows_full);
    for(unsigned i = rows_full; i < rows_zero; ++i)
        printf("%s%.*s", i > rows_full ? ", " : "", (int)(strchr(zero[i], '\n') - zero[i]), zero[i]);
    printf("), %u places free; Test 103's console reports have none of those rows\n", room - used_full);

    /* The tool's slots. */
    FILE *file = fopen(argv[1], "wb");
    assert(file);
    char sector[512];
    memset(sector, ' ', sizeof(sector));
    memcpy(sector, "HEADER\n", 7u);
    assert(fwrite(sector, 1, sizeof(sector), file) == sizeof(sector));
    /* Test 105 (SHUT): the windows' row of each slot. 1: windows and no
     * failure. 2: three windows counted from the start, and no source
     * any more. 3: failing windows that held sectors, two counted, the
     * windows going on; some given up waiting. 4: no source and no word:
     * the rule acted before the statistics began anew. */
    static const struct { uint32_t open, error, abandoned, waiting, bad, shut, source; } windows[] = {
        {37u, 0u, 0u, 2u, 5u, 0u, 1u}, {3u, 3u, 0u, 0u, 6u, 0x33u, 0u}, {19u, 17u, 1u, 4u, 151u, 0x21u, 1u},
        {0u, 0u, 0u, 0u, 0u, 0u, 0u},
    };
    static const struct { const char *what; struct kui_wire_timers timers; } slots[] = {
        /* 1: 37 streams, each with TMU2, as found at the first start: TMU0
         * running, no priority, both controls 0002; nothing else. */
        {"TIMER KEPT", {.begun = 37u, .state = 0x00000040u, .first = {0x80000001u, 0x00020002u}}},
        /* 2: TMU2 let go under an armed wait for a control of the game's
         * (reason 4) and barred; later streams had TMU1; 3 waits ended by
         * the clock, 2 entries of the callback outside a wait. */
        {"TIMER LET GO", {.begun = 21u | 2u << 16, .state = 0x2301a464u,
            .lost = {0x05u | 0x0004u << 8, 0x00012345u, 0x00012000u}, .first = {0x80001001u, 0x00020002u}}},
        /* 3: no stream ever had a timer: the game's own handlers in both
         * entries at the first start, both barred. */
        {"NO TIMER", {.begun = 9u << 16, .state = 0x00000006u, .first = {0x83000007u, 0x00220022u}}},
        /* 4: the vector base was not the admitted one at the first start;
         * later TMU1 was let go outside a wait, found running (reason 2);
         * both read-back marks; the chosen timer's reload and count read
         * all ones; the counts at their ends. */
        {"MARKS", {.begun = 0xffffffffu, .state = 0xffff1232u,
            .lost = {0x03u | 0x0022u << 8, 0xffffffffu, 0x00000010u}, .first = {0xfc000001u | 0x0010u << 8, 0x00000002u}}},
    };
    memset(&ra_, 0, sizeof(ra_));
    memset(&region_, 0, sizeof(region_));
    memset(&kui_toy_cdda_drive, 0, sizeof(kui_toy_cdda_drive));
    memset(&kui_toy_cdda_mail, 0, sizeof(kui_toy_cdda_mail));
    memset(&kui_toy_cdda_output, 0, sizeof(kui_toy_cdda_output));
    for(unsigned i = 0; i < sizeof(slots) / sizeof(slots[0]); ++i) {
        memset(&wire, 0, sizeof(wire));
        wire.magic = KUI_TOY_WIRE_REPORT_MAGIC;
        wire.timers = slots[i].timers;
        wire.other_windows = windows[i].open;
        wire.drops[KUI_TOY_WIRE_DROP_ERROR] = windows[i].error;
        wire.drops[KUI_TOY_WIRE_DROP_WAITING] = windows[i].waiting;
        wire.check_bad = windows[i].bad;
        wire.shut = windows[i].shut;
        ra_.stats.abandoned = windows[i].abandoned;
        ra_.suite_source = windows[i].source;
        memset(sector, ' ', sizeof(sector));
        const int n = snprintf(sector, sizeof(sector), "==== SLOT %03u ==== LAUNCH ====\nSURVEY 83 BUILD DEADBEEF0123\n%s\n",
            i + 1u, slots[i].what);
        assert(n > 0 && (size_t)n < sizeof(sector));
        sector[n] = ' ';
        format(text_[0]);
        assert(fwrite(sector, 1, sizeof(sector), file) == sizeof(sector));
        assert(fwrite(text_[0], 1, KUI_TOY_REPORT_FILE_BYTES, file) == KUI_TOY_REPORT_FILE_BYTES);
    }
    assert(!fclose(file));
    return 0;
}
