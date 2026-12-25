/* SPDX-License-Identifier: GPL-3.0-only */
/* The pages of boot disc 5 as pixels. Colours, fonts and the two-panel menu
 * are version 4's (src/dreamcast/boot_draw.c). New: six rows, a panel behind
 * the status line and the key hints, text that is broken at words and never
 * ends in "...", a page for a start that failed, and the screen with the bar
 * that is shown while a program is read. */
#include "ui.h"
#include "kui/shell_font.h"
#include "kui/splash.h"
#include "kui/storage.h"
#include <stdio.h>
#include <string.h>

enum { WHITE = 0xff9b, MUTED = 0xcdd4, HIGHLIGHT = 0xfe2d, ORANGE = 0xfc44,
    PANEL = 0x1061, SELECTED = 0x5182, EDGE = 0xa2a4, AMBER = 0xfd6f };
enum { BAR_X = 48, BAR_Y = 47, BAR_W = 544, BAR_H = 6 };

/* Two pixels per aligned 32-bit store; halfword and word stores only, so a
 * box can also be drawn straight into video memory. */
typedef uint32_t __attribute__((may_alias)) pixel_pair;
static void box(uint16_t *frame, unsigned x, unsigned y, unsigned w, unsigned h, uint16_t c) {
    if(x >= 640u || y >= 480u || !w || !h) return;
    if(w > 640u - x) w = 640u - x;
    if(h > 480u - y) h = 480u - y;
    const uint32_t pair = (uint32_t)c << 16 | c;
    for(unsigned row = 0; row < h; row++) {
        uint16_t *p = frame + (y + row) * 640u + x;
        unsigned n = w;
        if(((uintptr_t)p & 2u) != 0) { *p++ = c; --n; }
        pixel_pair *q = (pixel_pair *)(void *)p;
        for(; n >= 2u; n -= 2u) *q++ = pair;
        if(n) *(uint16_t *)(void *)q = c;
    }
}
/* One line; what does not fit is left out, with nothing put in its place. */
static void text(uint16_t *frame, unsigned x, unsigned y, unsigned right, uint16_t color,
    const char *s, bool large) {
    char clipped[KUI_B5_ROW_BYTES];
    if(!s || right <= x) return;
    size_t n = 0;
    while(s[n] && s[n] != '\n' && n + 1 < sizeof(clipped)) {
        unsigned char c = (unsigned char)s[n];
        clipped[n] = (c >= 32 && c < 127) ? (char)c : '?';
        n++;
    }
    clipped[n] = 0;
    while(n && kui_shell_font_width(clipped, large) > right - x) clipped[--n] = 0;
    kui_shell_font_draw(frame, (int)x, (int)y, color, clipped, large);
}
/* Text broken at words into lines of `pitch` pixels; returns the next y. */
static unsigned paragraph(uint16_t *frame, unsigned x, unsigned y, unsigned right, unsigned pitch,
    uint16_t color, const char *s, bool large) {
    unsigned length = s ? (unsigned)strlen(s) : 0u;
    for(unsigned at = 0, lines = 0; at < length && lines < 4u; lines++) {
        char part[KUI_B5_ROW_BYTES];
        unsigned take = kui_b5_fit(s + at, length - at, right - x, large);
        memcpy(part, s + at, take);
        part[take] = 0;
        text(frame, x, y, right, color, part, large);
        y += pitch;
        at += take;
        while(at < length && s[at] == ' ') at++;
    }
    return y;
}

struct row {
    const char *label, *heading, *detail[6];
};
static const struct row disc_home[6] = {
    {"Start K-UI", "START K-UI", {"Reads KUI/runtime.kui from", "the card, then the spare", "KUI/recovery.kui if needed.",
        NULL, "The disc can come out once", "K-UI is on the screen."}},
    {"Spare K-UI", "SPARE K-UI", {"Reads KUI/recovery.kui only.", "Keep a K-UI that works", "under that name.",
        NULL, "X does the same."}},
    {"K-UI on this disc", "K-UI ON THIS DISC", {"Start K-UI without a card,", "put K-UI on a card, or", "compare a card with the disc.",
        NULL, "This disc carries no K-UI."}},
    {"Card tools", "CARD TOOLS", {"Reads KUI/tools.kui from the", "card: write test, save the", "log, benchmark, optical",
        "drive check.", NULL, "This program never writes."}},
    {"Diagnostics", "DIAGNOSTICS", {"Choose the card port, check", "the card's K-UI files,", "read the log.",
        NULL, "Nothing is written."}},
    {"Help", "HELP", {"File names, buttons, and", "what to do when K-UI does", "not start."}},
};
static const struct row disc_diagnostics[3] = {
    {"Check the card", "CHECK THE CARD", {"Reads every K-UI file on the", "card with all checks and", "times each one.",
        NULL, "Starts nothing and writes", "nothing."}},
    {"Show the log", "THE LOG", {"Everything this program has", "done since it started.", NULL, "Y opens it from any page."}},
    {"Rehearsal", "REHEARSAL", {"Tests of this program before", "it is burned. Only shown when", "today's disc started it",
        "from the card."}},
};
/* Labels two and three are written out by menu(): they show a switch. */
static const struct row disc_rehearsal[KUI_B5_REHEARSAL_ROWS] = {
    {"Start like the disc", "START LIKE THE DISC", {"The automatic start of the", "new disc: KUI/boot.kui,",
        "KUI/runtime.kui, then the", "spare, and the hand-over.", NULL, "B stops it, X starts the spare."}},
    {"Start: test takeover", "TEST TAKEOVER FILE", {"The same start, through", "KUI/bootdisc-test.kui: a boot",
        "program of 4.2 MiB that", "stops at its menu and says", "how it was started."}},
    {"", "HAND-OVER", {"New: this program's own", "routine. As today: the", "library's, as disc version 4.",
        NULL, "Change it only if K-UI does", "not appear with New."}},
    {"", "CLEARING", {"None: sound and video memory", "are left as they are.", "As today: both are cleared,",
        "as disc version 4 does.", NULL, "Change it only if asked."}},
    {"Fault drill", "FAULT DRILL", {"Reads K-UI five times with", "planted faults and says what", "it expected and what it got.",
        NULL, "Starts nothing. About half", "a minute."}},
    {"Pull the card", "PULL THE CARD", {"Reads K-UI and starts", "nothing. Pull the card before", "A, or while the bar fills.",
        "Then put it back and choose", "Try again."}},
    {"Save log", "SAVE THE LOG", {"Starts Card tools from", "KUI/tools.kui and hands it", "this log. Card tools saves",
        "it and shows the file name."}},
};
static const struct row tools_home[6] = {
    {"Start K-UI", "START K-UI", {"Reads KUI/runtime.kui from", "the card, then the spare", "KUI/recovery.kui if needed."}},
    {"Check optical drive", "OPTICAL DRIVE", {"Inspects the disc in the", "drive. Writes nothing.", NULL,
        "For a retail disc check,", "put a game disc that works", "in the drive first."}},
    {"Storage write test", "WRITES TEST DATA", {"Creates a test file and", "checks what it reads back.", NULL,
        "Needs a card with one", "FAT32 or exFAT volume."}},
    {"Save log to card", "SAVE THE LOG", {"Writes the whole log to the", "card as a report.", NULL,
        "Needs a card with one", "FAT32 or exFAT volume."}},
    {"Run benchmark", "BENCHMARK", {"Follows KUI/bench.cfg. May", "write temporary files and", "a result report.",
        NULL, "B asks it to stop."}},
    {"Help", "HELP", {"File names, buttons, and", "what the tools write."}},
};

static void menu(uint16_t *f, const struct kui_b5_ui *ui, const struct kui_b5_view *v) {
    const struct row *rows = ui->page == KUI_B5_DIAGNOSTICS ? disc_diagnostics :
        ui->page == KUI_B5_REHEARSAL ? disc_rehearsal : ui->tools ? tools_home : disc_home;
    unsigned count = kui_b5_rows(ui, ui->page, v->from_card), selected = ui->selected[ui->page];
    /* Seven rows stand closer together than six. */
    unsigned pitch = count > 6u ? 31u : 36u, high = pitch - 2u;
    box(f, 32, 112, 280, 224, PANEL);
    box(f, 320, 112, 288, 224, PANEL);
    for(unsigned i = 0; i < count; i++) {
        unsigned y = 116 + i * pitch;
        const char *label = rows[i].label;
        if(ui->page == KUI_B5_REHEARSAL && i == 2) label = ui->old_exec ? "Hand-over: as today" : "Hand-over: new";
        if(ui->page == KUI_B5_REHEARSAL && i == 3) label = ui->old_clear ? "Clearing: as today" : "Clearing: none";
        if(i == selected) { box(f, 38, y, 268, high, SELECTED); box(f, 38, y, 4, high, ORANGE); }
        text(f, 50, y + (high - 24u) / 2u, 300, i == selected ? WHITE : MUTED, label, true);
    }
    const struct row *row = &rows[selected < count ? selected : 0];
    text(f, 336, 126, 598, HIGHLIGHT, row->heading, false);
    for(unsigned i = 0; i < 6; i++) text(f, 336, 159 + i * 26, 598, MUTED, row->detail[i], false);
    if(ui->tools && ui->page == KUI_B5_HOME && selected >= 2 && selected <= 4 &&
       ui->transport >= KUI_STORAGE_AUTO) {
        box(f, 328, 284, 272, 46, PANEL);
        text(f, 336, 285, 598, AMBER, "Choose a card port first:", false);
        text(f, 336, 309, 598, AMBER, "Left or Right.", false);
    } else if(ui->tools && !v->worker_available && selected >= 1 && selected <= 4)
        text(f, 336, 309, 598, AMBER, "Not available.", false);
    box(f, 32, 346, 576, 34, PANEL);
    char label[80];
    snprintf(label, sizeof(label), "Card port: %s", kui_b5_port_name(ui->transport));
    text(f, 46, 354, 470, HIGHLIGHT, label, false);
    if(ui->page == (ui->tools ? KUI_B5_HOME : KUI_B5_DIAGNOSTICS)) text(f, 500, 354, 598, MUTED, "Left/Right", false);
}

static void lines(uint16_t *f, const char *const *list, unsigned count) {
    box(f, 32, 112, 576, 268, PANEL);
    for(unsigned i = 0; i < count; i++) text(f, 46, 122 + i * 28, 598, MUTED, list[i], false);
}
static void help(uint16_t *f, bool tools) {
    static const char *const disc[] = {
        "The disc starts KUI/boot.kui if the card has one, else",
        "KUI/runtime.kui, else the spare KUI/recovery.kui.",
        "B during the start opens this menu. X starts the spare.",
        "Y shows the log. Card tools reads KUI/tools.kui.",
        "The disc can come out once K-UI is on the screen.",
        "Auto asks SCI2, then SCIF, then IDE.",
        "This program never writes to a card.",
        "A FAT boot partition is used before an ext4 volume.",
        "Power off before changing adapters or wiring.",
    };
    static const char *const card[] = {
        "Start K-UI reads KUI/runtime.kui, else KUI/recovery.kui.",
        "Left and Right choose the card port. Writing needs one",
        "port chosen: Auto is not enough.",
        "Every job that writes asks first. B asks a job to stop.",
        "Y shows the log. Save log to card writes it as a report.",
        "Nothing here formats or repairs a card.",
        "Use a card with one FAT32 or exFAT volume for writing.",
        "Power off before changing adapters or wiring.",
    };
    if(tools) lines(f, card, sizeof(card) / sizeof(card[0]));
    else lines(f, disc, sizeof(disc) / sizeof(disc[0]));
}
static void disc_page(uint16_t *f) {
    static const char *const list[] = {
        "This disc carries no K-UI folder.",
        "",
        "A disc that has one can start K-UI with no card in the",
        "console, put its K-UI on a card, and compare a card's",
        "K-UI with its own.",
        "",
        "Until then K-UI is started from the card: Start K-UI.",
    };
    lines(f, list, sizeof(list) / sizeof(list[0]));
    text(f, 46, 122, 598, HIGHLIGHT, list[0], false);
}

static void fault_page(uint16_t *f, const struct kui_b5_ui *ui, const struct kui_b5_fault_view *fault) {
    char first[128], second[128];
    box(f, 32, 112, 576, 268, PANEL);
    box(f, 32, 112, 5, 268, AMBER);
    if(!fault) return;
    kui_b5_card_text(fault, first, second, sizeof(first));
    unsigned y = paragraph(f, 48, 120, 598, 24, WHITE, first, false);
    if(second[0]) y = paragraph(f, 48, y, 598, 24, MUTED, second, false);
    y += 6;
    for(unsigned i = 0; i < fault->files && i < KUI_B5_FILES; i++, y += 24) {
        char reason[96];
        const struct kui_b5_file_fault *file = &fault->file[i];
        if(file->tries > 1u) snprintf(reason, sizeof(reason), "%s (%u tries)", kui_b5_file_text(file->fault), file->tries);
        else snprintf(reason, sizeof(reason), "%s", kui_b5_file_text(file->fault));
        text(f, 62, y, 236, HIGHLIGHT, file->path ? file->path + 3 : "", false);
        text(f, 244, y, 598, MUTED, reason, false);
    }
    unsigned rows = kui_b5_rows(ui, KUI_B5_FAULT, false), selected = ui->selected[KUI_B5_FAULT];
    for(unsigned i = 0; i < rows; i++) {
        unsigned row_y = 380u - (rows - i) * 36u - 4u;
        if(i == selected) { box(f, 44, row_y, 280, 34, SELECTED); box(f, 44, row_y, 4, 34, ORANGE); }
        text(f, 56, row_y + 5, 318, i == selected ? WHITE : MUTED,
            ui->can_retry && i == 0 ? "Try again" : "Boot menu", true);
    }
}

void kui_b5_draw(uint16_t *frame, const struct kui_b5_ui *ui, const struct kui_b5_view *view) {
    if(!frame || !ui || !view) return;
    /* The picture is a quiet backdrop; every word stands on a panel. */
    kui_boot_splash_draw_dimmed(frame);
    box(frame, 32, 24, 576, 76, PANEL);
    box(frame, 32, 24, 5, 76, ORANGE);
    text(frame, 48, 34, 380, WHITE, ui->tools ? "K-UI Card tools v5" : "K-UI Bootloader v5", true);
    text(frame, 48, 65, 380, MUTED, ui->tools ? "Writes only when asked" :
        view->from_card ? "Started from the card" : "Reads cards, never writes", false);
    char build[40];
    snprintf(build, sizeof(build), "Build %.12s", view->build ? view->build : "local");
    text(frame, 406, 36, 598, HIGHLIGHT, build, false);
    char status[128];
    snprintf(status, sizeof(status), "%s", view->stopping ? "Stopping..." : view->status ? view->status : "");
    switch(ui->page) {
    case KUI_B5_HOME:
    case KUI_B5_REHEARSAL:
    case KUI_B5_DIAGNOSTICS: menu(frame, ui, view); break;
    case KUI_B5_HELP: help(frame, ui->tools); break;
    case KUI_B5_DISC: disc_page(frame); break;
    case KUI_B5_FAULT: fault_page(frame, ui, view->fault); break;
    case KUI_B5_CONFIRM:
        box(frame, 32, 112, 576, 268, PANEL);
        text(frame, 48, 130, 598, AMBER, "This writes to the card", true);
        text(frame, 48, 174, 598, MUTED, kui_b5_port_name(ui->transport), false);
        text(frame, 48, 210, 598, MUTED, ui->confirm == KUI_B5_WRITE_TEST ? "The write test creates a test file and reads it back." :
            ui->confirm == KUI_B5_SAVE_LOG ? "The whole log is saved as a report." :
            "The benchmark follows KUI/bench.cfg and may write files.", false);
        text(frame, 48, 244, 598, MUTED, "Use a card with one FAT32 or exFAT volume.", false);
        text(frame, 48, 278, 598, MUTED, "Nothing is formatted or repaired.", false);
        text(frame, 48, 330, 598, WHITE, "A Continue     B Cancel", true);
        break;
    default:
        box(frame, 32, 112, 576, 270, PANEL);
        for(unsigned i = 0; i < view->log_rows && i < KUI_B5_LOG_ROWS; i++)
            text(frame, 44, 116 + i * 22, 44 + KUI_B5_LOG_WIDTH, MUTED, view->rows[i], false);
        if(ui->scroll) snprintf(status, sizeof(status), "Log: %u lines, %u back from the newest", view->log_lines, ui->scroll);
        else snprintf(status, sizeof(status), "Log: %u lines, the newest at the bottom", view->log_lines);
        break;
    }
    /* Status and key hints on a panel of their own: the pictures carry
     * their credit lines down here. */
    box(frame, 32, 388, 576, 62, PANEL);
    text(frame, 44, 393, 598, view->busy ? HIGHLIGHT : WHITE, status, false);
    box(frame, 44, 418, 552, 1, EDGE);
    const char *keys = view->busy ? "B Stop   Y Log" :
        ui->page == KUI_B5_LOG ? "Up/Down Scroll   Start Newest   B Back" :
        ui->page == KUI_B5_CONFIRM ? "A Continue   B Cancel" :
        ui->page == KUI_B5_HELP || ui->page == KUI_B5_DISC ? "B Back   Y Log" :
        ui->page == KUI_B5_FAULT ? "Up/Down Select   A Choose   B Boot menu   Y Log" :
        ui->page == KUI_B5_DIAGNOSTICS ? "Up/Down Select   A Choose   Left/Right Port   B Back" :
        ui->page == KUI_B5_REHEARSAL ? "Up/Down Select   A Choose   B Back   Y Log" :
        ui->tools ? "Up/Down Select   A Choose   Left/Right Port   Y Log" :
        "Up/Down Select   A Choose   X Spare K-UI   Y Log";
    text(frame, 44, 425, 598, WHITE, keys, false);
}

void kui_b5_draw_bar(uint16_t *frame, uint32_t done, uint32_t total) {
    if(!frame || !total) return;
    if(done > total) done = total;
    box(frame, BAR_X, BAR_Y, (unsigned)((uint64_t)BAR_W * done / total), BAR_H, ORANGE);
}

void kui_b5_draw_load(uint16_t *frame, const struct kui_b5_load_view *view) {
    if(!frame || !view) return;
    /* The picture stays whole; one panel in the sky above its title. */
    kui_boot_splash_draw(frame);
    box(frame, 32, 16, 576, 64, PANEL);
    box(frame, 32, 16, 4, 64, ORANGE);
    char line[96];
    snprintf(line, sizeof(line), "Starting %s", view->what ? view->what : "K-UI");
    text(frame, 46, 19, 384, WHITE, line, true);
    snprintf(line, sizeof(line), "%s  %s", view->path ? view->path + 3 : "",
        view->transport < KUI_STORAGE_AUTO ? kui_b5_port_short(view->transport) : "");
    unsigned width = kui_shell_font_width(line, false);
    text(frame, width < 200u ? 594u - width : 394u, 23, 594, HIGHLIGHT, line, false);
    box(frame, BAR_X, BAR_Y, BAR_W, BAR_H, SELECTED);
    kui_b5_draw_bar(frame, view->done, view->total);
    text(frame, 46, 57, 594, MUTED, view->note ? view->note : "B Menu   X Spare K-UI   Y Log", false);
}
