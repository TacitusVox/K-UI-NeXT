/* Study tool (EDC rule, 5 December 2026): the room of the CD music reader's
 * report with the row the study proposes (CD E OW ER BAD LB ST SRC), measured on
 * the prototype tree (rule_prototype.py --row). It is Test 104's fit check
 * (tests/test_toy_cdda_report_whose.c) without its fixed expectations of the
 * report's last rows; the formatter is the production source under the
 * recipe's switches.
 *
 * Build it in the prototype tree with the flags the recipe's
 * toy-cdda-report-whose-test target prints, and this file in the place of
 * tests/test_toy_cdda_report_whose.c. */
#define KUI_TOY_CDDA_REPORT_WHOSE 1
#include "test_toy_cdda_report_slots.c"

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
    ra_.demand.owner_verified = movies;
}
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
static void say(const char *what, bool movies) {
    const char *zero[64], *full[64];
    unsigned used_zero, used_full;
    fill(0, movies);
    format(text_[0]);
    fill(0xff, movies);
    format(text_[1]);
    const unsigned rows_zero = labels(text_[0], zero, 64u, &used_zero), rows_full = labels(text_[1], full, 64u, &used_full);
    const unsigned room = KUI_TOY_REPORT_FILE_BYTES - 12u;
    for(unsigned i = 0; i < rows_full; ++i) assert(same_line(zero[i], full[i]));
    printf("%s: %u rows with every counter at zero (%u places), %u with every counter at its widest (%u of %u places, %u free)\n",
        what, rows_zero - 4u, used_zero, rows_full - 4u, used_full, room, room - used_full);
    if(rows_zero != rows_full) {
        printf("  left out whole at the widest:");
        for(unsigned i = rows_full; i < rows_zero; ++i)
            printf("%s %.*s", i > rows_full ? "," : "", (int)(strchr(zero[i], '\n') - zero[i]), zero[i]);
        printf("\n");
    }
    const char *at = strstr(text_[1], "\nCD TF A B\n");
    assert(at);
    at += 1;
    printf("  from CD TF at the widest:\n");
    for(unsigned line = 0; line < 4u && *at != ' '; ++line) {
        const char *stop = strchr(at, '\n');
        printf("    %.*s\n", (int)(stop - at), at);
        at = stop + 1;
    }
}
int main(void) {
    (void)toy_suite_save_report;
    (void)slot;
#if KUI_TOY_WIRE_TITLES
    (void)toy_report_pages;
#endif
    say("a title not held for the verified Toy Commander", false);
    say("with the verified title's five movie rows", true);
    return 0;
}
