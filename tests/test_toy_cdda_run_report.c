/* SPDX-License-Identifier: GPL-3.0-only
 * docs/cdda-run-spec.md 11.6: the report with the run row. The production
 * formatter, included as Test 68's report test includes it, writes the
 * report three ways (every value nought, every byte 0x5A, every byte 0xFF)
 * and prints each body. tests/test_toy_cdda_run_report.py compares the
 * build with runs against the build without: the same text with the run
 * row taken out, so every row written today is still written. */
#define main toy_wire_report_main
#include "test_toy_wire_report.c"
#undef main

#if KUI_TOY_CDDA_RUN
static uint32_t run_counts[4];
const uint32_t *kui_toy_cdda_run_counts(void) { return run_counts; }
#endif

static void fill(int byte) {
#if KUI_TOY_CDDA_RUN
    memset(run_counts, byte, sizeof(run_counts));
#endif
    memset(&wire, byte, sizeof(wire));
    if(byte) wire.magic = KUI_TOY_WIRE_REPORT_MAGIC;
#if KUI_TOY_CDDA_DRIVE
    memset(&kui_toy_cdda_drive, byte, sizeof(kui_toy_cdda_drive));
#endif
#if KUI_TOY_CDDA_SURVEY
    memset(&kui_toy_cdda_survey, byte, sizeof(kui_toy_cdda_survey));
#endif
#if KUI_TOY_CDDA_CARD
    memset(&kui_toy_cdda_mail, byte, sizeof(kui_toy_cdda_mail));
#endif
#if KUI_TOY_CDDA_OUTPUT
    memset(&kui_toy_cdda_output, byte, sizeof(kui_toy_cdda_output));
#endif
}

int main(int argc, char **argv) {
    (void)argc; (void)argv; (void)toy_wire_report_main;
    static kui_retail_async_region_type region;
    static struct kui_native_ra_public ra;
    static char text[KUI_TOY_REPORT_FILE_BYTES];
    static const int bytes[] = {0, 0x5a, 0xff};
    for(unsigned i = 0; i < sizeof(bytes) / sizeof(bytes[0]); ++i) {
        fill(bytes[i]);
        memset(&ra, bytes[i], sizeof(ra));
        memset(&region, bytes[i], sizeof(region));
        toy_report_format(text, &ra, &region.shared.stream.stats, 66u);
        assert(!memcmp(text + KUI_TOY_REPORT_FILE_BYTES - 12u, "\nEND REPORT\n", 12u));
        size_t body = KUI_TOY_REPORT_FILE_BYTES - 12u;
        while(body && text[body - 1u] == ' ') --body;
        printf("== FILL %02X %zu\n%.*s", bytes[i], body, (int)body, text);
    }
    return 0;
}
