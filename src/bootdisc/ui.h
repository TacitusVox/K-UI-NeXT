/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOTDISC_UI_H
#define KUI_BOOTDISC_UI_H
/* The screens of boot disc 5: what a button does (ui.c) and how a page is
 * drawn (draw.c). No console calls, no files, no allocation: the same code
 * runs on the console and in tests/test_boot5_ui.c, which also writes every
 * page out as a picture. Safe TV area: x 32..607, y 16..455. */
#include "kui/boot_fault.h"
#include <stdbool.h>
#include <stdint.h>

#define KUI_B5_LOG_ROWS 12u
#define KUI_B5_ROW_BYTES 96u
#define KUI_B5_FILES 4u

enum kui_b5_page { KUI_B5_HOME, KUI_B5_DIAGNOSTICS, KUI_B5_DISC, KUI_B5_LOG, KUI_B5_HELP,
    KUI_B5_FAULT, KUI_B5_CONFIRM, KUI_B5_REHEARSAL, KUI_B5_PAGES };
#define KUI_B5_REHEARSAL_ROWS 7u
enum kui_b5_button { KUI_B5_UP = 1u, KUI_B5_DOWN = 2u, KUI_B5_LEFT = 4u, KUI_B5_RIGHT = 8u,
    KUI_B5_A = 16u, KUI_B5_B = 32u, KUI_B5_X = 64u, KUI_B5_Y = 128u, KUI_B5_START = 256u };
enum kui_b5_action { KUI_B5_NONE,
    KUI_B5_START_KUI,       /* runtime.kui, then recovery.kui */
    KUI_B5_START_SPARE,     /* recovery.kui only */
    KUI_B5_START_TOOLS,     /* the tools program */
    KUI_B5_RETRY,           /* the start that failed, once more */
    KUI_B5_CHECK_CARD,      /* read every program file with all checks; start nothing */
    KUI_B5_PROBE, KUI_B5_WRITE_TEST, KUI_B5_SAVE_LOG, KUI_B5_BENCH,     /* tools program */
    /* The rehearsal page (docs/boot-disc-plan.md 2.10). */
    KUI_B5_REHEARSE_START,      /* the automatic start, as the disc makes it */
    KUI_B5_REHEARSE_TAKEOVER,   /* the same, through the test takeover file */
    KUI_B5_DRILL,               /* four loads with one planted fault each; nothing is started */
    KUI_B5_PULL,                /* one load without a start, for pulling the card */
    KUI_B5_HAND_LOG,            /* hand the log to the tools program, which saves it */
    KUI_B5_STOP };

struct kui_b5_ui {
    enum kui_b5_page page, return_page;
    enum kui_b5_action confirm;
    uint8_t selected[KUI_B5_PAGES];
    unsigned transport, scroll;
    bool tools;         /* the tools program: its own first page */
    bool can_retry;     /* the fault page offers Try again */
    /* Only the disc program started from a card by today's disc has the
     * rehearsal page, and only that page sets the two switches. */
    bool rehearsal;
    bool old_exec;      /* hand over with the library's routine, as today's disc */
    bool old_clear;     /* clear sound and video memory at the hand-over, as today's disc */
};

struct kui_b5_file_fault {
    const char *path;   /* "0:/KUI/runtime.kui" */
    enum kui_boot_fault fault;
    unsigned tries;
};
struct kui_b5_fault_view {
    const char *what;   /* "K-UI", "The spare K-UI", "Card tools" */
    enum kui_boot_fault fault;
    unsigned transport; /* the port the fault is about; KUI_STORAGE_AUTO: all of them */
    unsigned files;
    struct kui_b5_file_fault file[KUI_B5_FILES];
    const char *reason; /* halted: the port's own words */
};
struct kui_b5_view {
    bool busy, stopping, worker_available, from_card;
    const char *build, *status;
    unsigned log_rows, log_lines;
    const char *rows[KUI_B5_LOG_ROWS];
    const struct kui_b5_fault_view *fault;
};
/* The screen while a program is read from a card: the picture, and one
 * panel above its title. */
struct kui_b5_load_view {
    const char *what, *path;    /* "K-UI", "0:/KUI/runtime.kui" */
    unsigned transport;
    uint32_t done, total;       /* bytes of this file */
    const char *note;           /* an extra line in the place of the hints; may be NULL */
};

void kui_b5_init(struct kui_b5_ui *ui, bool tools);
/* Buttons newly pressed. busy: a worker job runs (tools program only). */
enum kui_b5_action kui_b5_input(struct kui_b5_ui *ui, unsigned pressed, bool busy,
    bool worker_available, bool from_card);
/* Open the fault page. */
void kui_b5_fault(struct kui_b5_ui *ui, bool can_retry);
unsigned kui_b5_rows(const struct kui_b5_ui *ui, enum kui_b5_page page, bool from_card);

/* The log's last lines, `*scroll` lines back from the newest, broken at
 * words so that each fits `width` pixels. Returns how many rows were filled,
 * oldest first; *scroll is brought into range. */
typedef const char *(*kui_b5_line_fn)(void *context, unsigned index);
unsigned kui_b5_log_window(kui_b5_line_fn line, void *context, unsigned count, unsigned *scroll,
    unsigned width, char rows[KUI_B5_LOG_ROWS][KUI_B5_ROW_BYTES]);
#define KUI_B5_LOG_WIDTH 552u

/* How many of text's first `length` bytes fit `width` pixels: all of them,
 * or up to the last word that fits (a word longer than half a line is cut). */
unsigned kui_b5_fit(const char *text, unsigned length, unsigned width, bool large);

const char *kui_b5_port_name(unsigned transport);
const char *kui_b5_port_short(unsigned transport);     /* "SCI2" */
/* What is wrong with a file, and with a card. */
const char *kui_b5_file_text(enum kui_boot_fault fault);
void kui_b5_card_text(const struct kui_b5_fault_view *fault, char *line1, char *line2, unsigned bytes);

void kui_b5_draw(uint16_t *frame, const struct kui_b5_ui *ui, const struct kui_b5_view *view);
void kui_b5_draw_load(uint16_t *frame, const struct kui_b5_load_view *view);
/* The bar alone, into a frame that already shows this file's screen. */
void kui_b5_draw_bar(uint16_t *frame, uint32_t done, uint32_t total);
#endif
