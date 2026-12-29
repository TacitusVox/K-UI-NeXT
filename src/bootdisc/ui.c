/* SPDX-License-Identifier: GPL-3.0-only */
#include "ui.h"
#include "kui/shell_font.h"
#include "kui/storage.h"
#include <stdio.h>
#include <string.h>

void kui_b5_init(struct kui_b5_ui *ui, bool tools) {
    memset(ui, 0, sizeof(*ui));
    ui->transport = KUI_STORAGE_AUTO;
    ui->tools = tools;
}

unsigned kui_b5_rows(const struct kui_b5_ui *ui, enum kui_b5_page page, bool from_card) {
    (void)from_card;
    switch(page) {
        case KUI_B5_HOME: return 6;
        case KUI_B5_DIAGNOSTICS: return ui->rehearsal ? 3 : 2;
        case KUI_B5_REHEARSAL: return KUI_B5_REHEARSAL_ROWS;
        case KUI_B5_FAULT: return !ui->can_retry ? 1 : ui->tools ? 2 : 3;
        case KUI_B5_DISC: return 4;
        case KUI_B5_FOLDER: return ui->offer || (ui->test_target && ui->compared) ? 4 : 3;
        default: return 0;
    }
}

static void open_log(struct kui_b5_ui *ui) {
    if(ui->page != KUI_B5_LOG) ui->return_page = ui->page;
    ui->page = KUI_B5_LOG;
    ui->scroll = 0;
}
static void go(struct kui_b5_ui *ui, enum kui_b5_page page) {
    ui->page = page;
    ui->selected[page] = 0;
}

void kui_b5_fault(struct kui_b5_ui *ui, bool can_retry) {
    ui->can_retry = can_retry;
    go(ui, KUI_B5_FAULT);
}

enum kui_b5_action kui_b5_folder_row(const struct kui_b5_ui *ui, unsigned row, const char **label) {
    static const char *const offers[] = {"", "Put K-UI on this card", "Repair", "Replace the card's K-UI"};
    if(ui->offer) {
        if(!row) { *label = offers[ui->offer & 3u]; return KUI_B5_FOLDER_INSTALL; }
        row--;
    }
    if(!row) { *label = ui->compared ? "Compare again" : "Compare"; return KUI_B5_FOLDER_COMPARE; }
    if(!ui->offer && ui->test_target && ui->compared) {
        if(row == 1u) { *label = "Spoil the test folder"; return KUI_B5_FOLDER_SPOIL; }
        row--;
    }
    if(row == 1u) { *label = "Start K-UI"; return KUI_B5_START_KUI; }
    *label = "Card tools menu";
    return KUI_B5_FOLDER_LEAVE;
}

enum kui_b5_action kui_b5_input(struct kui_b5_ui *ui, unsigned pressed, bool busy,
    bool worker_available, bool from_card) {
    if(busy) {
        if(pressed & KUI_B5_B) return KUI_B5_STOP;
        if((pressed & KUI_B5_Y) && ui->page != KUI_B5_LOG) open_log(ui);
        /* The log can be read while a job runs; nothing else can be chosen. */
        if(ui->page != KUI_B5_LOG) return KUI_B5_NONE;
        pressed &= KUI_B5_UP | KUI_B5_DOWN | KUI_B5_START;
    }
    if(ui->page == KUI_B5_LOG) {
        if((pressed & KUI_B5_UP) && ui->scroll < 1500u) ++ui->scroll;
        if((pressed & KUI_B5_DOWN) && ui->scroll) --ui->scroll;
        if(pressed & KUI_B5_START) ui->scroll = 0;
        if(pressed & (KUI_B5_B | KUI_B5_Y)) ui->page = ui->return_page;
        return KUI_B5_NONE;
    }
    if(pressed & KUI_B5_Y) { open_log(ui); return KUI_B5_NONE; }
    unsigned rows = kui_b5_rows(ui, ui->page, from_card);
    uint8_t *selected = &ui->selected[ui->page];
    if(rows) {
        if(pressed & KUI_B5_UP) *selected = (uint8_t)((*selected + rows - 1u) % rows);
        if(pressed & KUI_B5_DOWN) *selected = (uint8_t)((*selected + 1u) % rows);
    }
    /* Left and right choose the card port where a job asks for one: on the
     * disc's Diagnostics page, and on the tools program's first page. */
    unsigned port = ui->transport;
    if(ui->page == (ui->tools ? KUI_B5_HOME : KUI_B5_DIAGNOSTICS) || ui->page == KUI_B5_FOLDER) {
        if(pressed & KUI_B5_LEFT) ui->transport = (ui->transport + 3u) % 4u;
        if(pressed & KUI_B5_RIGHT) ui->transport = (ui->transport + 1u) % 4u;
    }
    /* What was found on one card says nothing about another. */
    if(ui->page == KUI_B5_FOLDER && ui->transport != port) {
        ui->offer = KUI_B5_OFFER_NONE;
        ui->compared = false;
        *selected = 0;
        return KUI_B5_NONE;
    }
    bool a = (pressed & KUI_B5_A) != 0;
    switch(ui->page) {
    case KUI_B5_CONFIRM:
    {
        enum kui_b5_page back = ui->confirm == KUI_B5_FOLDER_INSTALL ? KUI_B5_FOLDER : KUI_B5_HOME;
        if(pressed & KUI_B5_B) { ui->page = back; return KUI_B5_NONE; }
        if(a && worker_available && ui->transport < KUI_STORAGE_AUTO) {
            if(ui->asks > 1u) { ui->asks--; return KUI_B5_NONE; }
            ui->page = back;
            return ui->confirm;
        }
        return KUI_B5_NONE;
    }
    case KUI_B5_DISC:
        if(pressed & KUI_B5_B) {
            ui->page = ui->pack_file ? KUI_B5_REHEARSAL : KUI_B5_HOME;
            return KUI_B5_LEAVE_DISC;
        }
        return a ? (enum kui_b5_action)(KUI_B5_START_DISC + *selected) : KUI_B5_NONE;
    case KUI_B5_FOLDER: {
        if(pressed & KUI_B5_B) { ui->page = KUI_B5_HOME; return KUI_B5_FOLDER_LEAVE; }
        if(!a) return KUI_B5_NONE;
        const char *label;
        enum kui_b5_action what = kui_b5_folder_row(ui, *selected, &label);
        if(what == KUI_B5_START_KUI) return what;
        if(what == KUI_B5_FOLDER_LEAVE) { ui->page = KUI_B5_HOME; return what; }
        if(!worker_available || ui->transport >= KUI_STORAGE_AUTO) return KUI_B5_NONE;
        if(what != KUI_B5_FOLDER_INSTALL) return what;
        ui->confirm = what;
        ui->asks = ui->offer == KUI_B5_OFFER_REPLACE ? 2u : 1u;
        ui->page = KUI_B5_CONFIRM;
        return KUI_B5_NONE;
    }
    case KUI_B5_HELP:
        if(pressed & (KUI_B5_B | KUI_B5_A)) ui->page = KUI_B5_HOME;
        return KUI_B5_NONE;
    case KUI_B5_FAULT:
        if(pressed & KUI_B5_B) { ui->page = KUI_B5_HOME; return KUI_B5_NONE; }
        if(!a) return KUI_B5_NONE;
        if(ui->can_retry && *selected == 0) return KUI_B5_RETRY;
        if(rows == 3u && *selected == 1) { ui->pack_file = false; return KUI_B5_START_DISC; }
        ui->page = KUI_B5_HOME;
        return KUI_B5_NONE;
    case KUI_B5_DIAGNOSTICS:
        if(pressed & KUI_B5_B) { ui->page = KUI_B5_HOME; return KUI_B5_NONE; }
        if(!a) return KUI_B5_NONE;
        if(*selected == 0) return KUI_B5_CHECK_CARD;
        if(*selected == 2) { go(ui, KUI_B5_REHEARSAL); return KUI_B5_NONE; }
        open_log(ui);
        return KUI_B5_NONE;
    case KUI_B5_REHEARSAL:
        if(pressed & KUI_B5_B) { ui->page = KUI_B5_DIAGNOSTICS; return KUI_B5_NONE; }
        if(!a) return KUI_B5_NONE;
        switch(*selected) {
            case 0: return KUI_B5_REHEARSE_START;
            case 1: return KUI_B5_REHEARSE_TAKEOVER;
            case 2: ui->old_exec = !ui->old_exec; return KUI_B5_NONE;
            case 3: ui->old_clear = !ui->old_clear; return KUI_B5_NONE;
            case 4: return KUI_B5_DRILL;
            case 5: return KUI_B5_PULL;
            case 6: ui->pack_file = true; go(ui, KUI_B5_DISC); return KUI_B5_OPEN_DISC;
            default: return KUI_B5_HAND_LOG;
        }
    default: break;
    }
    /* The first page. */
    if(pressed & KUI_B5_B) { *selected = 0; return KUI_B5_NONE; }
    if(ui->tools) {
        if(!a) return KUI_B5_NONE;
        switch(*selected) {
            case 0: return KUI_B5_START_KUI;
            case 1: return worker_available ? KUI_B5_PROBE : KUI_B5_NONE;
            case 5: go(ui, KUI_B5_HELP); return KUI_B5_NONE;
            default:
                if(!worker_available || ui->transport >= KUI_STORAGE_AUTO) return KUI_B5_NONE;
                ui->confirm = (enum kui_b5_action)(KUI_B5_WRITE_TEST + *selected - 2u);
                ui->asks = 1;
                ui->page = KUI_B5_CONFIRM;
                return KUI_B5_NONE;
        }
    }
    if(pressed & KUI_B5_X) { *selected = 1; return KUI_B5_START_SPARE; }
    if(!a) return KUI_B5_NONE;
    switch(*selected) {
        case 0: return KUI_B5_START_KUI;
        case 1: return KUI_B5_START_SPARE;
        case 2: ui->pack_file = false; go(ui, KUI_B5_DISC); return KUI_B5_OPEN_DISC;
        case 3: return KUI_B5_START_TOOLS;
        case 4: go(ui, KUI_B5_DIAGNOSTICS); return KUI_B5_NONE;
        default: go(ui, KUI_B5_HELP); return KUI_B5_NONE;
    }
}

unsigned kui_b5_fit(const char *text, unsigned length, unsigned width, bool large) {
    char part[KUI_B5_ROW_BYTES];
    if(length >= sizeof(part)) length = sizeof(part) - 1u;
    memcpy(part, text, length);
    part[length] = 0;
    unsigned take = length;
    while(take > 1u && kui_shell_font_width(part, large) > width) part[--take] = 0;
    if(take == length) return take;
    unsigned word = take;
    while(word && text[word] != ' ') --word;
    while(word && text[word - 1u] == ' ') --word;
    return word > take / 2u ? word : take;     /* a very long word is cut */
}

unsigned kui_b5_log_window(kui_b5_line_fn line, void *context, unsigned count, unsigned *scroll,
    unsigned width, char rows[KUI_B5_LOG_ROWS][KUI_B5_ROW_BYTES]) {
    if(!count) { *scroll = 0; return 0; }
    if(*scroll > count - 1u) *scroll = count - 1u;
    /* Filled from the newest line shown, upwards. */
    char build[KUI_B5_LOG_ROWS][KUI_B5_ROW_BYTES];
    unsigned filled = 0;
    for(unsigned index = count - 1u - *scroll; filled < KUI_B5_LOG_ROWS; index--) {
        const char *text = line(context, index);
        unsigned length = text ? (unsigned)strlen(text) : 0u, parts = 0;
        char part[4][KUI_B5_ROW_BYTES];
        for(unsigned at = 0; parts < 4u && (at < length || !parts); parts++) {
            /* What follows a break is set in by two spaces. */
            unsigned indent = parts ? 2u : 0u;
            unsigned room = width - (indent ? kui_shell_font_width("  ", false) : 0u);
            unsigned take = kui_b5_fit(text + at, length - at, room, false);
            if(parts == 3u) take = length - at < KUI_B5_ROW_BYTES - 3u ? length - at : KUI_B5_ROW_BYTES - 3u;
            memcpy(part[parts], "  ", indent);
            memcpy(part[parts] + indent, text + at, take);
            part[parts][indent + take] = 0;
            at += take;
            while(at < length && text[at] == ' ') at++;
        }
        while(parts && filled < KUI_B5_LOG_ROWS) strcpy(build[filled++], part[--parts]);
        if(!index) break;
    }
    for(unsigned i = 0; i < filled; i++) strcpy(rows[i], build[filled - 1u - i]);
    return filled;
}

const char *kui_b5_port_name(unsigned transport) {
    static const char *const names[] = {"SCIF serial adapter", "SCI2 card port", "IDE / CF",
        "Auto: SCI2, SCIF, IDE"};
    return names[transport <= KUI_STORAGE_AUTO ? transport : KUI_STORAGE_AUTO];
}
const char *kui_b5_port_short(unsigned transport) {
    static const char *const names[] = {"SCIF", "SCI2", "IDE", "SCI2, SCIF or IDE"};
    return names[transport <= KUI_STORAGE_AUTO ? transport : KUI_STORAGE_AUTO];
}

const char *kui_b5_file_text(enum kui_boot_fault fault) {
    switch(fault) {
        case KUI_BOOT_FAULT_NONE: return "whole";
        case KUI_BOOT_FAULT_FILE_MISSING: return "not on the card";
        case KUI_BOOT_FAULT_READ: return "could not be read";
        case KUI_BOOT_FAULT_CHECKSUM: return "damaged: its checksum is wrong";
        case KUI_BOOT_FAULT_NOT_KUI: return "not a K-UI file";
        case KUI_BOOT_FAULT_TOO_BIG: return "larger than 8 MiB";
        case KUI_BOOT_FAULT_NO_RECORD: return "older than this disc can start";
        case KUI_BOOT_FAULT_BOOT_PROGRAM: return "a boot program, not K-UI";
        case KUI_BOOT_FAULT_WRONG_ROLE: return "not the right kind of program";
        case KUI_BOOT_FAULT_MEMORY: return "not enough memory";
        case KUI_BOOT_FAULT_ADDRESS: return "loaded where it cannot be started";
        case KUI_BOOT_FAULT_STOPPED: return "stopped";
        default: return "not read";
    }
}

void kui_b5_card_text(const struct kui_b5_fault_view *fault, char *line1, char *line2, unsigned bytes) {
    const char *what = fault->what ? fault->what : "K-UI", *port = kui_b5_port_short(fault->transport);
    line2[0] = 0;
    if(fault->disc && fault->fault != KUI_BOOT_FAULT_HALTED) {
        snprintf(line1, bytes, "%s did not start from the disc.", what);
        snprintf(line2, bytes, "%s%.60s.", fault->disc[0] ? "The disc: " : "On the disc: ",
            fault->disc[0] ? fault->disc : kui_b5_file_text(fault->fault));
        return;
    }
    switch(fault->fault) {
    case KUI_BOOT_FAULT_NO_DEVICE:
        snprintf(line1, bytes, "No card answered on %s.", port);
        snprintf(line2, bytes, "Put the card in and choose Try again.");
        break;
    case KUI_BOOT_FAULT_CARD_START:
        snprintf(line1, bytes, "The card (%s) answered before and does not start now.", port);
        break;
    case KUI_BOOT_FAULT_OTHER_CARD:
        snprintf(line1, bytes, "Another card is in the slot (%s).", port);
        snprintf(line2, bytes, "Try again takes the new card, unless the first was written to.");
        break;
    case KUI_BOOT_FAULT_LAYOUT_UNSUPPORTED:
        snprintf(line1, bytes, "The card (%s) has partitions of a kind this disc does not know.", port);
        break;
    case KUI_BOOT_FAULT_LAYOUT_AMBIGUOUS:
        snprintf(line1, bytes, "The card (%s) has two partitions this disc cannot choose between.", port);
        break;
    case KUI_BOOT_FAULT_LAYOUT_INVALID:
        snprintf(line1, bytes, "The card's partition table is damaged (%s).", port);
        break;
    case KUI_BOOT_FAULT_NO_FILESYSTEM:
        snprintf(line1, bytes, "No FAT32, exFAT or ext4 on the card (%s).", port);
        break;
    case KUI_BOOT_FAULT_HALTED:
        snprintf(line1, bytes, "Power off.");
        snprintf(line2, bytes, "%.90s", fault->reason && fault->reason[0] ? fault->reason :
            "The card port did not end its last transfer cleanly.");
        break;
    default:
        snprintf(line1, bytes, "%s did not start from the card (%s).", what, port);
        break;
    }
}
