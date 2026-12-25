/* SPDX-License-Identifier: GPL-3.0-only */
/* The screens of boot disc 5 (src/bootdisc/ui.c, draw.c): what the buttons
 * do, how the log is broken into rows, where pixels may change, and every
 * page written out as a picture (PPM) into the folder given.
 * Usage: test_boot5_ui <scene 0..2> <folder> */
#include "../src/bootdisc/ui.h"
#include "kui/shell_font.h"
#include "kui/splash.h"
#include "kui/storage.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static unsigned scene;
/* boot_splash.c chooses its picture from these two clocks. */
time_t rtc_boot_time(void) { return 1700000000; }
uint64_t timer_us_gettime64(void) {
    static const unsigned pick[3] = {2, 0, 1};  /* found by tests/test_boot_v4.c's search */
    return pick[scene];
}

static uint16_t frame[640 * 480], backdrop[640 * 480], picture[640 * 480];
static const char *folder;
static unsigned pictures;

static void save(const char *name) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.ppm", folder, name);
    FILE *out = fopen(path, "wb");
    assert(out);
    fprintf(out, "P6\n640 480\n255\n");
    for(unsigned i = 0; i < 640 * 480; i++) {
        unsigned p = frame[i];
        fputc((int)(((p >> 11) & 31) * 255 / 31), out);
        fputc((int)(((p >> 5) & 63) * 255 / 63), out);
        fputc((int)((p & 31) * 255 / 31), out);
    }
    assert(!fclose(out));
    pictures++;
}
/* Nothing is drawn outside the part of the screen every television shows. */
static void inside(const uint16_t *base, unsigned top, unsigned bottom) {
    for(unsigned y = 0; y < 480; y++)
        for(unsigned x = 0; x < 640; x++)
            if(x < 32 || x >= 608 || y < top || y >= bottom)
                assert(frame[y * 640 + x] == base[y * 640 + x]);
}
static void page(const struct kui_b5_ui *ui, const struct kui_b5_view *view, const char *name) {
    kui_b5_draw(frame, ui, view);
    inside(backdrop, 24, 450);
    save(name);
}

static const char *const sample[] = {
    "Running K-UI boot disc 5, build 0123456789ab",
    "Video: 640x480 NTSC interlaced, buffered",
    "SCI2 card port: init 331 ms; load/check 2831 ms",
    "KUI/boot.kui: file missing",
    "KUI/runtime.kui: 4011260 bytes; 1383.4 KiB/s with checks",
    "A line of words that is much too long for the panel and so has to go on underneath, where it is set in",
    "Averyveryverylongwordwithoutanyspacesatallthatcannotbebrokenatawordandsoiscutwhereitnolongerfitsthepanel",
    "",
    "Checked. Starting SCI2 card port build 0123456789ab",
};
static const char *sample_line(void *context, unsigned index) { (void)context; return sample[index]; }
static char many[300][80];
static const char *many_line(void *context, unsigned index) { (void)context; return many[index]; }

static void log_rows(void) {
    char rows[KUI_B5_LOG_ROWS][KUI_B5_ROW_BYTES];
    unsigned scroll = 0, count = sizeof(sample) / sizeof(sample[0]);
    unsigned filled = kui_b5_log_window(sample_line, NULL, count, &scroll, KUI_B5_LOG_WIDTH, rows);
    assert(filled > count && filled <= KUI_B5_LOG_ROWS && !strcmp(rows[filled - 1], sample[count - 1]));
    /* Every row fits, none ends in dots, and what follows a break is set in. */
    unsigned continued = 0;
    for(unsigned i = 0; i < filled; i++) {
        assert(kui_shell_font_width(rows[i], false) <= KUI_B5_LOG_WIDTH);
        assert(!strstr(rows[i], "..."));
        continued += !strncmp(rows[i], "  ", 2);
    }
    assert(continued >= 2);
    /* The rows of a long line give back its words in order. */
    for(unsigned line = 5; line <= 6; line++) {
        char joined[256] = "";
        scroll = count - 1u - line;
        filled = kui_b5_log_window(sample_line, NULL, count, &scroll, KUI_B5_LOG_WIDTH, rows);
        unsigned first = filled;
        while(first && !strncmp(rows[first - 1], "  ", 2)) first--;
        assert(first);
        for(unsigned i = first - 1; i < filled; i++) {
            const char *part = rows[i] + (i >= first ? 2 : 0);
            if(i >= first && line == 5) strcat(joined, " ");
            strcat(joined, part);
        }
        assert(!strcmp(joined, sample[line]));
    }
    /* Scrolling: one line at a time, and never past the oldest line. */
    for(unsigned i = 0; i < 300; i++) snprintf(many[i], sizeof(many[i]), "line %u", i);
    for(unsigned back = 0; back < 400; back++) {
        scroll = back;
        filled = kui_b5_log_window(many_line, NULL, 300, &scroll, KUI_B5_LOG_WIDTH, rows);
        unsigned expected = back < 300 ? back : 299;
        assert(scroll == expected && !strcmp(rows[filled - 1], many[299 - expected]));
        assert(filled == (299 - expected >= KUI_B5_LOG_ROWS - 1 ? KUI_B5_LOG_ROWS : 300 - expected));
    }
    scroll = 5;
    assert(!kui_b5_log_window(many_line, NULL, 0, &scroll, KUI_B5_LOG_WIDTH, rows) && !scroll);
    puts("PASS log rows: broken at words, set in, nothing cut with dots, scroll in range");
}

static enum kui_b5_action press(struct kui_b5_ui *ui, unsigned buttons) {
    return kui_b5_input(ui, buttons, false, true, false);
}
static void buttons(void) {
    struct kui_b5_ui ui;
    kui_b5_init(&ui, false);
    assert(ui.page == KUI_B5_HOME && ui.transport == KUI_STORAGE_AUTO);
    /* The disc's six rows, in order, and round again. */
    static const enum kui_b5_action home[6] = {KUI_B5_START_KUI, KUI_B5_START_SPARE, KUI_B5_NONE,
        KUI_B5_START_TOOLS, KUI_B5_NONE, KUI_B5_NONE};
    static const enum kui_b5_page opens[6] = {KUI_B5_HOME, KUI_B5_HOME, KUI_B5_DISC, KUI_B5_HOME,
        KUI_B5_DIAGNOSTICS, KUI_B5_HELP};
    for(unsigned row = 0; row < 6; row++) {
        assert(ui.selected[KUI_B5_HOME] == row);
        assert(press(&ui, KUI_B5_A) == home[row] && ui.page == opens[row]);
        if(ui.page != KUI_B5_HOME) { assert(press(&ui, KUI_B5_B) == KUI_B5_NONE && ui.page == KUI_B5_HOME); }
        assert(press(&ui, KUI_B5_DOWN) == KUI_B5_NONE);
    }
    assert(ui.selected[KUI_B5_HOME] == 0 && press(&ui, KUI_B5_UP) == KUI_B5_NONE && ui.selected[KUI_B5_HOME] == 5);
    /* X is the spare from the first page; left and right do nothing there. */
    assert(press(&ui, KUI_B5_X) == KUI_B5_START_SPARE && ui.selected[KUI_B5_HOME] == 1);
    assert(press(&ui, KUI_B5_LEFT | KUI_B5_RIGHT) == KUI_B5_NONE && ui.transport == KUI_STORAGE_AUTO);
    assert(press(&ui, KUI_B5_START) == KUI_B5_NONE);
    /* Diagnostics: the port keys act here, and only here. */
    ui.selected[KUI_B5_HOME] = 4;
    assert(press(&ui, KUI_B5_A) == KUI_B5_NONE && ui.page == KUI_B5_DIAGNOSTICS);
    assert(press(&ui, KUI_B5_X) == KUI_B5_NONE);
    assert(press(&ui, KUI_B5_RIGHT) == KUI_B5_NONE && ui.transport == KUI_STORAGE_SCIF);
    assert(press(&ui, KUI_B5_RIGHT) == KUI_B5_NONE && ui.transport == KUI_STORAGE_SCI);
    assert(press(&ui, KUI_B5_LEFT) == KUI_B5_NONE && press(&ui, KUI_B5_LEFT) == KUI_B5_NONE &&
        ui.transport == KUI_STORAGE_AUTO && press(&ui, KUI_B5_LEFT) == KUI_B5_NONE && ui.transport == KUI_STORAGE_IDE);
    assert(press(&ui, KUI_B5_A) == KUI_B5_CHECK_CARD && ui.page == KUI_B5_DIAGNOSTICS);
    assert(press(&ui, KUI_B5_DOWN) == KUI_B5_NONE && press(&ui, KUI_B5_A) == KUI_B5_NONE && ui.page == KUI_B5_LOG);
    /* The log: Y or B goes back to where it was opened. */
    assert(press(&ui, KUI_B5_UP) == KUI_B5_NONE && ui.scroll == 1 && press(&ui, KUI_B5_START) == KUI_B5_NONE && !ui.scroll);
    assert(press(&ui, KUI_B5_A | KUI_B5_X | KUI_B5_LEFT) == KUI_B5_NONE && ui.page == KUI_B5_LOG && ui.transport == KUI_STORAGE_IDE);
    assert(press(&ui, KUI_B5_B) == KUI_B5_NONE && ui.page == KUI_B5_DIAGNOSTICS);
    assert(press(&ui, KUI_B5_Y) == KUI_B5_NONE && ui.page == KUI_B5_LOG && press(&ui, KUI_B5_Y) == KUI_B5_NONE &&
        ui.page == KUI_B5_DIAGNOSTICS);
    /* A start that failed: Try again, or the menu. */
    kui_b5_fault(&ui, true);
    assert(ui.page == KUI_B5_FAULT && kui_b5_rows(&ui, KUI_B5_FAULT, false) == 2);
    assert(press(&ui, KUI_B5_A) == KUI_B5_RETRY);
    assert(press(&ui, KUI_B5_DOWN) == KUI_B5_NONE && press(&ui, KUI_B5_A) == KUI_B5_NONE && ui.page == KUI_B5_HOME);
    kui_b5_fault(&ui, false);
    assert(kui_b5_rows(&ui, KUI_B5_FAULT, false) == 1 && press(&ui, KUI_B5_X | KUI_B5_START) == KUI_B5_NONE);
    assert(press(&ui, KUI_B5_A) == KUI_B5_NONE && ui.page == KUI_B5_HOME);

    /* The tools program: a chosen port and a second A before anything writes. */
    kui_b5_init(&ui, true);
    assert(press(&ui, KUI_B5_A) == KUI_B5_START_KUI && press(&ui, KUI_B5_X) == KUI_B5_NONE);
    assert(press(&ui, KUI_B5_DOWN) == KUI_B5_NONE && press(&ui, KUI_B5_A) == KUI_B5_PROBE);
    assert(kui_b5_input(&ui, KUI_B5_A, false, false, false) == KUI_B5_NONE);
    for(unsigned row = 2; row <= 4; row++) {
        ui.selected[KUI_B5_HOME] = (uint8_t)row;
        ui.transport = KUI_STORAGE_AUTO;
        assert(press(&ui, KUI_B5_A) == KUI_B5_NONE && ui.page == KUI_B5_HOME);
        assert(press(&ui, KUI_B5_RIGHT) == KUI_B5_NONE && press(&ui, KUI_B5_RIGHT) == KUI_B5_NONE && ui.transport == KUI_STORAGE_SCI);
        assert(kui_b5_input(&ui, KUI_B5_A, false, false, false) == KUI_B5_NONE && ui.page == KUI_B5_HOME);
        assert(press(&ui, KUI_B5_A) == KUI_B5_NONE && ui.page == KUI_B5_CONFIRM);
        assert(press(&ui, KUI_B5_B) == KUI_B5_NONE && ui.page == KUI_B5_HOME);
        assert(press(&ui, KUI_B5_A) == KUI_B5_NONE && ui.page == KUI_B5_CONFIRM);
        assert(press(&ui, KUI_B5_A) == (enum kui_b5_action)(KUI_B5_WRITE_TEST + row - 2) && ui.page == KUI_B5_HOME);
    }
    /* While a job runs: B stops it, Y shows the log, nothing else acts. */
    ui.selected[KUI_B5_HOME] = 2;
    assert(kui_b5_input(&ui, KUI_B5_A | KUI_B5_X | KUI_B5_LEFT | KUI_B5_DOWN, true, true, false) == KUI_B5_NONE);
    assert(ui.page == KUI_B5_HOME && ui.selected[KUI_B5_HOME] == 2 && ui.transport == KUI_STORAGE_SCI);
    assert(kui_b5_input(&ui, KUI_B5_Y, true, true, false) == KUI_B5_NONE && ui.page == KUI_B5_LOG);
    assert(kui_b5_input(&ui, KUI_B5_UP, true, true, false) == KUI_B5_NONE && ui.scroll == 1);
    assert(kui_b5_input(&ui, KUI_B5_B, true, true, false) == KUI_B5_STOP);
    puts("PASS buttons: six rows, X spare, port keys only where a port is asked for, confirm before writing");
}

int main(int argc, char **argv) {
    assert(argc == 3);
    scene = (unsigned)atoi(argv[1]);
    folder = argv[2];
    assert(scene < 3);
    kui_boot_splash_draw(picture);
    kui_boot_splash_draw_dimmed(backdrop);
    log_rows();
    buttons();

    struct kui_b5_ui ui;
    struct kui_b5_view view = {.worker_available = true, .build = "0123456789ab",
        .status = "B opened the menu. Start K-UI reads the card."};
    char name[64];
    kui_b5_init(&ui, false);
    for(unsigned row = 0; row < 6; row++) {
        ui.selected[KUI_B5_HOME] = (uint8_t)row;
        snprintf(name, sizeof(name), "disc-menu-%u", row + 1);
        page(&ui, &view, name);
    }
    ui.page = KUI_B5_DISC; page(&ui, &view, "disc-kui-on-this-disc");
    ui.page = KUI_B5_HELP; page(&ui, &view, "disc-help");
    ui.page = KUI_B5_DIAGNOSTICS; ui.transport = KUI_STORAGE_SCI;
    view.status = "Check the card reads the port chosen here.";
    page(&ui, &view, "disc-diagnostics-1");
    ui.selected[KUI_B5_DIAGNOSTICS] = 1; ui.transport = KUI_STORAGE_AUTO;
    page(&ui, &view, "disc-diagnostics-2");
    /* The rehearsal page: only when today's disc started the program. */
    assert(kui_b5_rows(&ui, KUI_B5_DIAGNOSTICS, true) == 2);
    ui.rehearsal = true;
    assert(kui_b5_rows(&ui, KUI_B5_DIAGNOSTICS, true) == 3);
    ui.selected[KUI_B5_DIAGNOSTICS] = 2;
    view.from_card = true;
    view.status = "Started from the card. Diagnostics has the Rehearsal page.";
    page(&ui, &view, "disc-diagnostics-3");
    assert(kui_b5_input(&ui, KUI_B5_A, false, false, true) == KUI_B5_NONE && ui.page == KUI_B5_REHEARSAL);
    static const enum kui_b5_action rehearsal_actions[KUI_B5_REHEARSAL_ROWS] = {KUI_B5_REHEARSE_START,
        KUI_B5_REHEARSE_TAKEOVER, KUI_B5_NONE, KUI_B5_NONE, KUI_B5_DRILL, KUI_B5_PULL, KUI_B5_HAND_LOG};
    for(unsigned row = 0; row < KUI_B5_REHEARSAL_ROWS; row++) {
        assert(ui.selected[KUI_B5_REHEARSAL] == row);
        snprintf(name, sizeof(name), "disc-rehearsal-%u", row + 1);
        page(&ui, &view, name);
        bool exec = ui.old_exec, clear = ui.old_clear;
        assert(kui_b5_input(&ui, KUI_B5_A, false, false, true) == rehearsal_actions[row] && ui.page == KUI_B5_REHEARSAL);
        /* Only rows three and four change a switch, and only their own. */
        assert(ui.old_exec == (row == 2 ? !exec : exec) && ui.old_clear == (row == 3 ? !clear : clear));
        if(row == 3) page(&ui, &view, "disc-rehearsal-as-today");
        (void)kui_b5_input(&ui, KUI_B5_DOWN, false, false, true);
    }
    assert(ui.old_exec && ui.old_clear && ui.selected[KUI_B5_REHEARSAL] == 0);
    assert(kui_b5_input(&ui, KUI_B5_B, false, false, true) == KUI_B5_NONE && ui.page == KUI_B5_DIAGNOSTICS);
    ui.rehearsal = ui.old_exec = ui.old_clear = false;
    view.from_card = false;
    char rows[KUI_B5_LOG_ROWS][KUI_B5_ROW_BYTES];
    ui.page = KUI_B5_LOG;
    view.log_lines = sizeof(sample) / sizeof(sample[0]);
    view.log_rows = kui_b5_log_window(sample_line, NULL, view.log_lines, &ui.scroll, KUI_B5_LOG_WIDTH, rows);
    for(unsigned i = 0; i < view.log_rows; i++) view.rows[i] = rows[i];
    page(&ui, &view, "disc-log");

    /* A start that failed. */
    struct kui_b5_fault_view fault = {.what = "K-UI", .fault = KUI_BOOT_FAULT_READ, .transport = KUI_STORAGE_SCI, .files = 3,
        .file = {{"0:/KUI/boot.kui", KUI_BOOT_FAULT_CHECKSUM, 1}, {"0:/KUI/runtime.kui", KUI_BOOT_FAULT_READ, 2},
            {"0:/KUI/recovery.kui", KUI_BOOT_FAULT_FILE_MISSING, 1}}};
    view.fault = &fault;
    view.status = "If it keeps failing: take the card out, put it back, then Try again.";
    kui_b5_fault(&ui, true);
    page(&ui, &view, "disc-fault-files");
    static const enum kui_boot_fault cards[] = {KUI_BOOT_FAULT_NO_DEVICE, KUI_BOOT_FAULT_CARD_START,
        KUI_BOOT_FAULT_OTHER_CARD, KUI_BOOT_FAULT_LAYOUT_UNSUPPORTED, KUI_BOOT_FAULT_LAYOUT_AMBIGUOUS,
        KUI_BOOT_FAULT_LAYOUT_INVALID, KUI_BOOT_FAULT_NO_FILESYSTEM};
    static const char *const card_names[] = {"no-card", "card-start", "other-card", "layout-unknown",
        "layout-two", "layout-damaged", "no-file-system"};
    fault.files = 0;
    view.status = "";
    for(unsigned i = 0; i < sizeof(cards) / sizeof(cards[0]); i++) {
        fault.fault = cards[i];
        fault.transport = i ? KUI_STORAGE_SCI : KUI_STORAGE_AUTO;
        snprintf(name, sizeof(name), "disc-fault-%s", card_names[i]);
        page(&ui, &view, name);
    }
    fault.fault = KUI_BOOT_FAULT_HALTED;
    fault.reason = "SCI2: the port did not return to rest after a read";
    kui_b5_fault(&ui, false);
    page(&ui, &view, "disc-fault-power-off");
    view.fault = NULL;

    /* The screen while a program is read. */
    struct kui_b5_load_view load = {.what = "K-UI", .path = "0:/KUI/runtime.kui", .transport = KUI_STORAGE_SCI,
        .done = 0, .total = 4011324};
    struct kui_b5_load_view first = {.what = "K-UI", .path = "0:/", .transport = KUI_STORAGE_AUTO, .total = 1};
    kui_b5_draw_load(frame, &first);
    inside(picture, 16, 80);
    save("disc-start-first");
    kui_b5_draw_load(frame, &load);
    inside(picture, 16, 80);
    save("disc-start-0");
    unsigned before = 0, after = 0;
    for(unsigned i = 0; i < 640 * 480; i++) before += frame[i] == 0xfc44;
    /* The bar alone, as the console draws it between two pieces. */
    static uint16_t whole[640 * 480];
    for(uint32_t done = 131072; done < load.total + 131072u; done += 131072) {
        kui_b5_draw_bar(frame, done, load.total);
        unsigned count = 0;
        for(unsigned i = 0; i < 640 * 480; i++) count += frame[i] == 0xfc44;
        assert(count >= after && count >= before);
        after = count;
        load.done = done < load.total ? done : load.total;
        kui_b5_draw_load(whole, &load);
        assert(!memcmp(whole, frame, sizeof(frame)));   /* the same as a whole redraw */
        if(done == 131072u * 15u) save("disc-start-half");
    }
    assert(after - before == 544u * 6u);
    save("disc-start-full");
    load.what = "the spare K-UI"; load.path = "0:/KUI/recovery.kui"; load.done = 0;
    load.note = "KUI/runtime.kui could not be read. Trying the spare.";
    kui_b5_draw_load(frame, &load);
    inside(picture, 16, 80);
    save("disc-start-spare");

    /* The tools program. */
    kui_b5_init(&ui, true);
    view.status = "Left/Right chooses the card port.";
    for(unsigned row = 0; row < 6; row++) {
        ui.selected[KUI_B5_HOME] = (uint8_t)row;
        ui.transport = row == 3 ? KUI_STORAGE_SCI : KUI_STORAGE_AUTO;
        snprintf(name, sizeof(name), "tools-menu-%u", row + 1);
        page(&ui, &view, name);
    }
    ui.page = KUI_B5_HELP; page(&ui, &view, "tools-help");
    ui.page = KUI_B5_CONFIRM; ui.confirm = KUI_B5_SAVE_LOG; ui.transport = KUI_STORAGE_SCI;
    page(&ui, &view, "tools-confirm");
    ui.page = KUI_B5_HOME; view.busy = true; view.status = "Saving the log...";
    page(&ui, &view, "tools-working");
    printf("PASS pages: %u pictures in %s, nothing drawn outside the safe area\n", pictures, folder);
    return 0;
}
