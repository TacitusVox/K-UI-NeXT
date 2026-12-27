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
        NULL, "Reads the disc first."}},
    {"Card tools", "CARD TOOLS", {"Reads KUI/tools.kui from the", "card, else from this disc:", "write test, save the log,",
        "benchmark, drive check.", NULL, "This program never writes."}},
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
    {"Folder: test file", "K-UI FOLDER, TEST FILE", {"The page K-UI on this disc,", "with KUI/disc-pack.bin on the",
        "card in place of the disc.", "It writes into KUITEST only."}},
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
    /* Eight rows stand closer together than six. */
    unsigned pitch = count > 6u ? 27u : 36u, high = pitch - 2u;
    box(f, 32, 112, 280, 224, PANEL);
    box(f, 320, 112, 288, 224, PANEL);
    for(unsigned i = 0; i < count; i++) {
        unsigned y = 116 + i * pitch;
        const char *label = rows[i].label;
        if(ui->page == KUI_B5_REHEARSAL && i == 2) label = ui->old_exec ? "Hand-over: as today" : "Hand-over: new";
        if(ui->page == KUI_B5_REHEARSAL && i == 3) label = ui->old_clear ? "Clearing: as today" : "Clearing: none";
        if(i == selected) { box(f, 38, y, 268, high, SELECTED); box(f, 38, y, 4, high, ORANGE); }
        text(f, 50, y + (high - 24u + 1u) / 2u, 300, i == selected ? WHITE : MUTED, label, true);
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
        "Y shows the log. Card tools: from the card, else the disc.",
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
static void option(uint16_t *f, unsigned x, unsigned y, unsigned w, unsigned h, const char *label, bool on) {
    if(on) { box(f, x, y, w, h, SELECTED); box(f, x, y, 4, h, ORANGE); }
    text(f, x + 12u, y + (h - 24u) / 2u, x + w - 6u, on ? WHITE : MUTED, label, true);
}
static void disc_page(uint16_t *f, const struct kui_b5_ui *ui, const struct kui_b5_disc_view *disc) {
    static const struct row rows[4] = {
        {"Start this K-UI", "START THIS K-UI", {"Runs the disc's K-UI. Games", "and settings still come from", "the card. Writes nothing."}},
        {"Put K-UI on the card", "PUT K-UI ON THE CARD", {"Compares first, then asks.", "Settings, saves and games", "are never touched."}},
        {"Compare", "COMPARE", {"Which of the card's K-UI", "files are the disc's.", "Writes nothing."}},
        {"Check this disc", "CHECK THIS DISC", {"Reads every copy on the", "disc against its checksum.", "About 2 minutes."}},
    };
    const struct row *row = &rows[ui->selected[KUI_B5_DISC] & 3u];
    box(f, 32, 112, 280, 152, PANEL);
    box(f, 320, 112, 288, 152, PANEL);
    for(unsigned i = 0; i < 4; i++) option(f, 38, 116 + i * 36, 268, 34, rows[i].label, i == ui->selected[KUI_B5_DISC]);
    text(f, 336, 126, 598, HIGHLIGHT, row->heading, false);
    for(unsigned i = 0; i < 4; i++) text(f, 336, 159 + i * 26, 598, MUTED, row->detail[i], false);
    box(f, 32, 274, 576, 106, PANEL);
    char line[96];
    if(!disc || disc->state == KUI_B5_DISC_READING) {
        text(f, 46, 284, 598, WHITE, ui->pack_file ? "Reading the test file..." : "Reading the disc...", false);
        return;
    }
    if(disc->state == KUI_B5_DISC_NONE) {
        bool none = disc->problem && !strcmp(disc->problem, "no K-UI folder");
        snprintf(line, sizeof(line), none ? "%s carries no K-UI folder." : "%s: %.60s.",
            ui->pack_file ? "The test file" : "This disc", disc->problem ? disc->problem : "");
        text(f, 46, 284, 598, AMBER, line, false);
        text(f, 46, 312, 598, MUTED, none && !ui->pack_file ? "Check this disc still checks its program copies." :
            "Nothing was started or written.", false);
    } else {
        snprintf(line, sizeof(line), "%s: K-UI %s of %.11s", ui->pack_file ? "Test file" : "Disc", disc->build, disc->made);
        text(f, 46, 284, 598, WHITE, line, false);
        snprintf(line, sizeof(line), "%u files, %u.%u MB%s", disc->files, disc->kib / 1024u, disc->kib % 1024u * 10u / 1024u,
            ui->pack_file ? "; goes into KUITEST" : "");
        text(f, 46, 312, 598, MUTED, line, false);
    }
    snprintf(line, sizeof(line), "Card: %s", disc->card ? disc->card : "not asked");
    text(f, 46, 340, 598, HIGHLIGHT, line, false);
}

static void folder_page(uint16_t *f, const struct kui_b5_ui *ui, const struct kui_b5_view *v) {
    const struct kui_b5_folder_view *folder = v->folder;
    char line[128];
    box(f, 32, 112, 576, 268, PANEL);
    if(!folder) return;
    if(folder->disc_build[0]) snprintf(line, sizeof(line), "%s: K-UI %s of %.11s", ui->pack_file ? "Test file" : "Disc", folder->disc_build, folder->disc_made);
    else snprintf(line, sizeof(line), "%s", ui->test_target ? "The K-UI folder in the test file" : "The disc's K-UI folder");
    text(f, 46, 120, 598, WHITE, line, false);
    if(ui->compared && !v->busy) snprintf(line, sizeof(line), "Card (%s), %s: %s%s", kui_b5_port_short(ui->transport),
        ui->test_target ? "KUITEST" : "KUI", folder->card_build[0] ? "K-UI " : "no whole K-UI", folder->card_build);
    else snprintf(line, sizeof(line), "Card port: %s", kui_b5_port_name(ui->transport));
    text(f, 46, 145, 598, HIGHLIGHT, line, false);
    if(v->busy) {
        text(f, 46, 185, 598, WHITE, folder->step ? folder->step : "Working...", true);
        if(folder->count) {
            snprintf(line, sizeof(line), "%u of %u   %.70s", folder->index < folder->count ? folder->index + 1u : folder->count,
                folder->count, folder->path ? folder->path : "");
            text(f, 46, 222, 598, MUTED, line, false);
            box(f, 48, 254, 544, 8, SELECTED);
            box(f, 48, 254, 544u * folder->index / folder->count, 8, ORANGE);
        }
        text(f, 46, 280, 598, MUTED, "Leave the card and the disc where they are.", false);
        return;
    }
    if(folder->problem) {
        snprintf(line, sizeof(line), "Not finished: %.90s.", folder->problem);
        (void)paragraph(f, 46, 175, 598, 24, AMBER, line, false);
    } else if(!ui->compared)
        text(f, 46, 175, 598, MUTED, ui->transport < KUI_STORAGE_AUTO ? "Compare reads both and writes nothing." :
            "Choose the card port first: Left or Right.", false);
    else {
        if(folder->same == folder->files) snprintf(line, sizeof(line), "All %u files match.", folder->files);
        else snprintf(line, sizeof(line), "%u files: %u match, %u missing, %u damaged, %u differ", folder->files,
            folder->same, folder->missing, folder->damaged, folder->other);
        text(f, 46, 170, 598, WHITE, line, false);
        line[0] = 0;
        switch(ui->offer) {
        case KUI_B5_OFFER_PUT: snprintf(line, sizeof(line), "The card has no K-UI. Every file of the disc is copied."); break;
        case KUI_B5_OFFER_REPAIR: snprintf(line, sizeof(line), "The same version: missing and damaged files are put right%s.",
            folder->other ? ", the others stay" : ""); break;
        case KUI_B5_OFFER_REPLACE: snprintf(line, sizeof(line), "%s The old files are kept in a folder of their own.",
            folder->card_build[0] ? "Another version is on the card." : "The card's K-UI is damaged."); break;
        default:
            if(folder->replaced) snprintf(line, sizeof(line), "The old files are in %s/replaced-%02u.", ui->test_target ? "KUITEST" : "KUI", folder->replaced);
            else if(folder->other) snprintf(line, sizeof(line), "The same version. The files that differ are left alone.");
            else snprintf(line, sizeof(line), "%s", folder->done ? "Written, read back and in place." : "Nothing to do.");
        }
        (void)paragraph(f, 46, 194, 598, 24, MUTED, line, false);
    }
    unsigned rows = kui_b5_rows(ui, KUI_B5_FOLDER, false);
    for(unsigned i = 0; i < rows; i++) {
        const char *label;
        (void)kui_b5_folder_row(ui, i, &label);
        option(f, 44, 376u - (rows - i) * 32u, 340, 30, label, i == ui->selected[KUI_B5_FOLDER]);
    }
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
        unsigned pitch = rows > 2u ? 32u : 36u;
        option(f, 44, 376u - (rows - i) * pitch, 340, pitch - 2u, ui->can_retry && i == 0 ? "Try again" :
            i + 1u == rows ? "Boot menu" : "Start K-UI from this disc", i == selected);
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
    case KUI_B5_DISC: disc_page(frame, ui, view->disc); break;
    case KUI_B5_FOLDER: folder_page(frame, ui, view); break;
    case KUI_B5_FAULT: fault_page(frame, ui, view->fault); break;
    case KUI_B5_CONFIRM:
        box(frame, 32, 112, 576, 268, PANEL);
        text(frame, 48, 130, 598, AMBER, "This writes to the card", true);
        text(frame, 48, 174, 598, MUTED, kui_b5_port_name(ui->transport), false);
        if(ui->confirm == KUI_B5_FOLDER_INSTALL) {
            const char *folder = ui->test_target ? "KUITEST" : "KUI";
            char what[96];
            snprintf(what, sizeof(what), ui->offer == KUI_B5_OFFER_REPLACE ? "The K-UI in %s is replaced with the disc's." :
                ui->offer == KUI_B5_OFFER_REPAIR ? "Missing and damaged files in %s are put right." :
                "K-UI is copied into %s.", folder);
            text(frame, 48, 204, 598, WHITE, what, false);
            text(frame, 48, 232, 598, MUTED, "Old files are moved into a folder of their own.", false);
            text(frame, 48, 260, 598, MUTED, "Settings, saves and games stay as they are.", false);
            text(frame, 48, 288, 598, MUTED, "Leave the power on until it says it is done.", false);
            text(frame, 48, 334, 598, WHITE, ui->asks > 1u ? "A Yes, go on     B Cancel" :
                ui->offer == KUI_B5_OFFER_REPLACE ? "Sure?  A Replace it     B Cancel" : "A Write     B Cancel", true);
            break;
        }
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
        ui->page == KUI_B5_HELP ? "B Back   Y Log" :
        ui->page == KUI_B5_DISC ? "Up/Down Select   A Choose   B Back   Y Log" :
        ui->page == KUI_B5_FOLDER ? "Up/Down Select   A Choose   Left/Right Port   B Menu   Y Log" :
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
        view->from_disc ? "disc" : view->transport < KUI_STORAGE_AUTO ? kui_b5_port_short(view->transport) : "");
    unsigned width = kui_shell_font_width(line, false);
    text(frame, width < 200u ? 594u - width : 394u, 23, 594, HIGHLIGHT, line, false);
    box(frame, BAR_X, BAR_Y, BAR_W, BAR_H, SELECTED);
    kui_b5_draw_bar(frame, view->done, view->total);
    text(frame, 46, 57, 594, MUTED, view->note ? view->note : "B Menu   X Spare K-UI   Y Log", false);
}
