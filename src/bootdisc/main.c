/* SPDX-License-Identifier: GPL-3.0-only */
/* Boot disc version 5: the main program of the disc program (never writes)
 * and of the tools program. docs/boot-disc-plan.md. The older boot programs
 * are built from src/dreamcast/main.c, which this file leaves alone. */
#include "platform.h"
#include "boot_storage.h"
#include "sci2_gate.h"
#include "sci2_session.h"
#include "kui/version.h"
#include "kui/vmu_lcd.h"
#include "kui/ui_rate.h"
#include "kui/report.h"
#include "kui/clock_platform.h"
#include "kui/worker_stack.h"
#include "kui/boot_image.h"
#include "load.h"
#include "origin.h"
#include "rehearse.h"
#include "ui.h"
#include "kui/core.h"
#include <kos/mm.h>
#include <kos.h>
#include <kos/sem.h>
#include <inttypes.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* No KOS CD/VFS polling and no serial console competing with the SD adapter. */
KOS_INIT_FLAGS(INIT_IRQ | INIT_CONTROLLER | INIT_NO_DCLOAD | INIT_QUIET);

#ifndef KUI_BUILD_ID
#define KUI_BUILD_ID "local-unversioned"
#endif
#define KUI_BUTTON_BENCH (1u<<29)
#define KUI_BUTTON_BOOT_LEFT (1u<<30)
#ifndef KUI_BOOT5_TOOLS
#define KUI_BOOT5_TOOLS 0
#endif
#define KUI_ROLE (KUI_BOOT5_TOOLS ? "card tools 5" : "boot disc 5")

#define LOG_LINES 1500
#define LINE_BYTES 77
#define VISIBLE_LINES 19
static mutex_t lock = MUTEX_INITIALIZER;

/* KOS mutex unlock wakes a waiter but permits immediate reacquisition.
 * A single semaphore permit reserves the next turn for the queued thread.
 * Never wait under the UI lock. Release before logging or waiting for VBL. */
static semaphore_t sci2_bus_window = SEM_INITIALIZER(1);
void kui_sci2_transfer_begin(void) {sem_wait(&sci2_bus_window);}
void kui_sci2_transfer_end(void) {sem_signal(&sci2_bus_window);}

static char lines[LOG_LINES][LINE_BYTES];
static unsigned line_head,line_count;
static bool log_truncated, busy, cancel_requested, saving_report;
static unsigned pending;
#if !KUI_BOOT_READONLY
static char report[LOG_LINES * LINE_BYTES + 256];
#endif

static struct kui_b5_ui ui;
static bool worker_available;
static unsigned held_navigation;
static uint64_t repeat_at;
static char notice[128];

/* The UI thread is main(). It shares the one CPU with the I/O worker, and a
 * full-screen software redraw plus vid_waitvbl (a busy-wait in this KOS) is a
 * lot of CPU. The cap below lets an operation trade screen updates for speed;
 * KUI_OPT_UI_FULL is the loop exactly as it always was. */
static kthread_t *ui_thread;
static volatile unsigned ui_hz_busy = KUI_OPT_UI_FULL;
void kui_ui_set_hz(unsigned hz) { ui_hz_busy = hz; }

/* Per-thread CPU time in ms from the scheduler. A running thread's current
 * slice is not in its total until the next switch, so add it here. */
static uint64_t cpu_ms(kthread_t *t, uint64_t now_ms) {
    uint64_t ms = thd_get_cpu_time(t);
    if(t == thd_get_current()) ms += now_ms - t->cpu_time.scheduled;
    return ms;
}
void kui_cpu_census_mark(struct kui_cpu_census *out) {
    irq_mask_t irq = irq_disable();   /* one consistent snapshot: no switch mid-sum */
    uint64_t ms = timer_ms_gettime64();
    kthread_t *self = thd_get_current();
    out->wall_us = timer_us_gettime64();
    out->worker_ms = cpu_ms(self, ms);
    out->ui_ms = ui_thread ? cpu_ms(ui_thread, ms) : 0;
    out->total_ms = thd_get_total_cpu_time() + (ms - self->cpu_time.scheduled);
    irq_restore(irq);
}

/* The caller holds lock. Row zero is the oldest retained line. Both the
 * index and line_head are below LOG_LINES, so at most one wrap is needed. */
static char *log_row(unsigned index) {
    unsigned slot=line_head+index;
    return lines[slot<LOG_LINES?slot:slot-LOG_LINES];
}

static void append_log_locked(const char *text) {
    size_t left=strlen(text);
    do {
        if(line_count==LOG_LINES) {
            if(++line_head==LOG_LINES)line_head=0;
            log_truncated=true;
        } else ++line_count;
        char *row=log_row(line_count-1u);
        size_t bytes=left<LINE_BYTES?left:LINE_BYTES-1u;
        memcpy(row,text,bytes);
        row[bytes]=0;
        text+=bytes;
        left-=bytes;
    } while(left);
}

static const char *log_line(void *context, unsigned index) { (void)context; return log_row(index); }

void kui_log(const char *format, ...) {
    char text[256];
    va_list args;
    va_start(args, format); vsnprintf(text, sizeof(text), format, args); va_end(args);
    mutex_lock(&lock);
    append_log_locked(text);
    mutex_unlock(&lock);
}
bool kui_cancelled(void) {
    mutex_lock(&lock);
    bool requested = cancel_requested;
    mutex_unlock(&lock);
    return requested;
}
#if !KUI_BOOT_READONLY
static void save_report(const char *trigger,const char *outcome,bool automatic) {
    /* A new B press can cancel saving. The earlier capture Stop must not
     * suppress its own report. Keep busy set until all report I/O has ended. */
    mutex_lock(&lock);
    if(cancel_requested) {mutex_unlock(&lock);return;}
    saving_report=true;
    mutex_unlock(&lock);
    char path[96]={0};enum kui_report_result result=KUI_REPORT_FAILED;
    if(kui_sd_connect()) {
        mutex_lock(&lock);
        size_t used=(size_t)snprintf(report,sizeof(report),
            KUI_RELEASE_SHORT " %s %s\nLog truncated: %s\nReport trigger: %s\nOperation result: %s\n",
            KUI_ROLE,KUI_BUILD_ID,log_truncated?"YES":"no",trigger,outcome);
        /* Whole rows only. A log full of full-width rows and the longest
         * header do not fit together; the length must stay in the buffer. */
        for(unsigned i=0;i<line_count;i++) {
            const char *line=log_row(i);
            size_t bytes=strlen(line);
            if(bytes+1u>=sizeof(report)-used) break;
            memcpy(report+used,line,bytes);used+=bytes;report[used++]='\n';
        }
        mutex_unlock(&lock);
        result=kui_report_save(report,used,path,kui_log,kui_cancelled);
        kui_sd_disconnect();
        if(kui_boot_storage_halted()) result=KUI_REPORT_FAILED;
        else if(result==KUI_REPORT_SAVED && !kui_boot_verify_report(path,report,used)) {
            kui_log("Report readback not verified. Check the file before relying on it.");
            result=KUI_REPORT_FAILED;
        }
    }
    {
        if(result==KUI_REPORT_SAVED) kui_log("Report saved: %s",path+2);
        else {
            kui_log("Report save %s.",result==KUI_REPORT_STOPPED?"cancelled":"FAILED");
            if(automatic) kui_log("Benchmark result remains: %s",outcome);
        }
    }
    mutex_lock(&lock);saving_report=false;mutex_unlock(&lock);
}
#endif

#if KUI_BOOT5_TOOLS
static void *worker(void *unused) {
    (void)unused;
    for(;;) {
        mutex_lock(&lock);
        unsigned action = pending;
        pending = 0;
        mutex_unlock(&lock);
        if(!action) {
            thd_sleep(16);continue;
        }
        if(kui_cancelled()) {
            kui_log("Operation stopped before starting.");
        }
        else {
            if(action == 1) kui_disc_probe();
            if(action == 2) {
                if(kui_sd_connect()) {
                    kui_storage_probe(kui_log,kui_cancelled);
                    kui_sd_disconnect();
                }
            }
            if(action == 3) save_report("manual","see operation log",false);
            if(action == 7) {
                enum kui_bench_result result=kui_bench_start();
                kui_ui_set_hz(KUI_OPT_UI_FULL);   /* the cap is for the measurement, not the report save */
                const char *outcome=result==KUI_BENCH_COMPLETE?"complete":result==KUI_BENCH_STOPPED?"stopped":"failed";
                kui_log("Bench result: %s",outcome);
                if(result!=KUI_BENCH_COMPLETE || kui_cancelled() || kui_boot_storage_halted())
                    kui_log("No automatic report after failure or stop.");
                else {
                    kui_log("Saving diagnostic report automatically; B cancels log save.");
                    save_report("auto bench",outcome,true);
                }
            }
        }
        if(action==1 || action==7) (void)kui_disc_stop();
        kui_log("Operation ended.");
        mutex_lock(&lock);
        busy = false;
        cancel_requested = false;
        ui_hz_busy = KUI_OPT_UI_FULL;   /* no operation leaves its cap behind for the next */
        mutex_unlock(&lock);
    }
    return NULL;
}
#endif

/* ---- the screen ---- */

/* Frames are painted in cached RAM and reach the back buffer in one
 * store-queue copy; painting video memory pixel by pixel is several times
 * slower. Without the 600 KiB canvas, video memory is painted directly. */
static uint16_t *canvas;
static bool canvas_tried;
static const char *screen_path;     /* the file the start screen on show names; NULL: a menu page */
static const char no_path[] = "0:/";    /* the start screen before any file is read */
static int screen_mode;
static uint64_t last_draw_ms;

static uint16_t *paint_begin(void) {
    if(!canvas_tried) {
        canvas_tried = true;
        canvas = aligned_alloc(32u, 640u * 480u * sizeof(*canvas));
    }
    /* Never hold the transfer permit over a wait for vertical blank. */
    if(!canvas) kui_sci2_transfer_begin();
    return canvas ? canvas : vram_s;
}
static void paint_end(bool wait) {
    if(canvas) {
        kui_sci2_transfer_begin();
        sq_cpy(vram_s, canvas, 640u * 480u * sizeof(*canvas));
        sq_wait();
    }
    kui_sci2_transfer_end();
    if(wait) vid_waitvbl();
    vid_flip(-1);
    last_draw_ms = timer_ms_gettime64();
}

static const struct kui_b5_fault_view *fault_shown;
static struct kui_b5_fault_view fault_view;
static char fault_reason[96];
static bool menu_drawn;

static bool same_ui(const struct kui_b5_ui *a, const struct kui_b5_ui *b) {
    return a->page == b->page && a->return_page == b->return_page && a->confirm == b->confirm &&
        !memcmp(a->selected, b->selected, sizeof(a->selected)) && a->transport == b->transport &&
        a->scroll == b->scroll && a->can_retry == b->can_retry && a->old_exec == b->old_exec &&
        a->old_clear == b->old_clear && a->rehearsal == b->rehearsal;
}
/* The frame on show is kept until something on it changes. */
static void draw_menu(void) {
    static struct kui_b5_ui last_ui;
    static bool last_busy, last_stopping;
    static unsigned last_lines;
    static char last_rows[KUI_B5_LOG_ROWS][KUI_B5_ROW_BYTES], last_status[128];
    char rows[KUI_B5_LOG_ROWS][KUI_B5_ROW_BYTES], status[128];
    memset(rows, 0, sizeof(rows));
    struct kui_b5_view view = {.build = KUI_BUILD_ID, .worker_available = worker_available,
        .from_card = kui_storage_boot_from_card(), .fault = fault_shown};
    mutex_lock(&lock);
    if(ui.page == KUI_B5_LOG)
        view.log_rows = kui_b5_log_window(log_line, NULL, line_count, &ui.scroll, KUI_B5_LOG_WIDTH, rows);
    view.log_lines = line_count;
    view.busy = busy;
    view.stopping = cancel_requested;
    if(busy) snprintf(status, sizeof(status), "%s", saving_report ? "Saving the log..." :
        line_count ? log_row(line_count - 1u) : "Working...");
    else snprintf(status, sizeof(status), "%s", notice);
    mutex_unlock(&lock);
    for(unsigned i = 0; i < view.log_rows; i++) view.rows[i] = rows[i];
    view.status = status;
    if(menu_drawn && !screen_path && same_ui(&ui, &last_ui) && view.busy == last_busy &&
       view.stopping == last_stopping && view.log_lines == last_lines && !strcmp(status, last_status) &&
       !memcmp(rows, last_rows, sizeof(rows))) return;
    kui_b5_draw(paint_begin(), &ui, &view);
    /* A frame drawn while a job runs changes only words; it does not wait
     * for vertical blank. */
    paint_end(!view.busy);
    last_ui = ui;
    last_busy = view.busy;
    last_stopping = view.stopping;
    last_lines = view.log_lines;
    strcpy(last_status, status);
    memcpy(last_rows, rows, sizeof(rows));
    menu_drawn = true;
    screen_path = NULL;
}

/* ---- the controller ---- */

static unsigned raw_buttons(void) {
    maple_device_t *controller = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    cont_state_t *state = controller ? maple_dev_status(controller) : NULL;
    return state ? state->buttons : 0;
}
/* A load runs on the main thread in pieces of about 90 ms, between which it
 * looks at the buttons; a short press would fall between two looks. Sixty
 * times a second this ORs the state the library already holds into one
 * word. It calls nothing that can wait. */
static volatile unsigned latched;
static void latch(uint32_t code, void *data) {
    (void)code; (void)data;
    latched |= raw_buttons();
}
static unsigned latch_take(void) {
    irq_mask_t irq = irq_disable();
    unsigned buttons = latched;
    latched = 0;
    irq_restore(irq);
    return buttons | raw_buttons();
}

static unsigned menu_buttons(void) {
    maple_device_t *controller = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    cont_state_t *state = controller ? maple_dev_status(controller) : NULL;
    if(!state) return 0;
    unsigned buttons = state->buttons;
    static enum kui_ui_stick stick;     /* only the main thread reads the controller */
    stick = kui_ui_stick_direction(stick, state->joyx, state->joyy, 48);
    if(stick == KUI_UI_STICK_LEFT) buttons |= CONT_DPAD_LEFT;
    if(stick == KUI_UI_STICK_RIGHT) buttons |= CONT_DPAD_RIGHT;
    if(stick == KUI_UI_STICK_UP) buttons |= CONT_DPAD_UP;
    if(stick == KUI_UI_STICK_DOWN) buttons |= CONT_DPAD_DOWN;
    if(state->ltrig > 128) buttons |= KUI_BUTTON_BOOT_LEFT;
    if(state->rtrig > 128) buttons |= KUI_BUTTON_BENCH;
    return buttons;
}
static unsigned page_buttons(unsigned buttons) {
    unsigned out = 0;
    if(buttons & CONT_DPAD_UP) out |= KUI_B5_UP;
    if(buttons & CONT_DPAD_DOWN) out |= KUI_B5_DOWN;
    if(buttons & (CONT_DPAD_LEFT | KUI_BUTTON_BOOT_LEFT)) out |= KUI_B5_LEFT;
    if(buttons & (CONT_DPAD_RIGHT | KUI_BUTTON_BENCH)) out |= KUI_B5_RIGHT;
    if(buttons & CONT_A) out |= KUI_B5_A;
    if(buttons & CONT_B) out |= KUI_B5_B;
    if(buttons & CONT_X) out |= KUI_B5_X;
    if(buttons & CONT_Y) out |= KUI_B5_Y;
    if(buttons & CONT_START) out |= KUI_B5_START;
    return out;
}
/* Only scrolling the log repeats while a button is held. */
static unsigned input_events(unsigned buttons, unsigned pressed, uint64_t now) {
    unsigned held = ui.page == KUI_B5_LOG ? buttons & (CONT_DPAD_UP | CONT_DPAD_DOWN) : 0;
    if(held != held_navigation) {
        held_navigation = held;
        repeat_at = now + 400u;
    } else if(held && now >= repeat_at) {
        pressed |= held;
        repeat_at = now + 80u;
    }
    return page_buttons(pressed);
}

/* ---- starting a program from the card (main thread) ---- */

static struct {
    enum kui_boot_mode mode;
    unsigned stop;          /* the button that stopped it: CONT_B, CONT_X or CONT_Y */
    unsigned transport;
    char note[96];
} load;
/* Who started this program (2.3), and the takeover (2.8): a newer boot
 * program on the card is looked for once, in the first card session of an
 * automatic start, and never by a program that was itself taken over to. */
static struct kui_boot_origin origin;
static bool takeover_open;
static const char *takeover_path = "0:/KUI/bootdisc.kui";
static enum kui_boot_request takeover_request = KUI_BOOT_REQUEST_NONE;
/* Set from the rehearsal page only (2.10). */
static bool rehearse_no_start;  /* read and check, then stop before the hand-over */
static bool rehearse_save_log;  /* the tools program is asked to save the log it is handed */
extern bool kui_boot5_library_shutdown;

/* The log, handed to the next boot program in memory: this program may not
 * be able to write. Only when nothing of this program lies that high. */
static void log_hand_over(struct kui_boot_origin *record) {
    if(!record) return;
    if((uintptr_t)mm_sbrk(0) >= KUI_BOOT_LOG_ADDRESS) {
        kui_log("The log is not handed over: memory is in use at its place");
        return;
    }
    char *to = (char *)KUI_BOOT_LOG_ADDRESS;
    uint32_t used = 0;
    mutex_lock(&lock);
    for(unsigned i = 0; i < line_count; i++) {
        const char *line = log_row(i);
        uint32_t bytes = (uint32_t)strlen(line);
        if(used + bytes + 1u > KUI_BOOT_LOG_MAX) break;
        memcpy(to + used, line, bytes);
        used += bytes;
        to[used++] = '\n';
    }
    mutex_unlock(&lock);
    kui_boot_origin_log(record, KUI_BOOT_LOG_ADDRESS, used, kui_crc32(0, to, used));
}
/* First thing in main(): the log of the program that started this one. */
static void log_take(void) {
    if(origin.log_address != KUI_BOOT_LOG_ADDRESS || !origin.log_bytes || origin.log_bytes > KUI_BOOT_LOG_MAX) return;
    const char *from = (const char *)KUI_BOOT_LOG_ADDRESS;
    if(kui_crc32(0, from, origin.log_bytes) != origin.log_crc) {
        kui_log("A log was handed over and its checksum is wrong: not shown");
        return;
    }
    kui_log("--- the log of the program that started this one ---");
    for(uint32_t at = 0; at < origin.log_bytes;) {
        char line[LINE_BYTES];
        uint32_t bytes = 0;
        while(at + bytes < origin.log_bytes && from[at + bytes] != '\n' && bytes < sizeof(line) - 1u) bytes++;
        memcpy(line, from + at, bytes);
        line[bytes] = 0;
        mutex_lock(&lock);
        append_log_locked(line);
        mutex_unlock(&lock);
        at += bytes;
        if(at < origin.log_bytes && from[at] == '\n') at++;
    }
    kui_log("--- its end; this program's own log follows ---");
}

static const char *load_what(bool sentence) {
    return load.mode == KUI_BOOT_MODE_RECOVERY ? (sentence ? "The spare K-UI" : "the spare K-UI") :
        load.mode == KUI_BOOT_MODE_TOOLS ? "Card tools" : "K-UI";
}
static void load_screen(const char *path, unsigned transport, uint32_t done, uint32_t total) {
    const struct kui_b5_load_view view = {.what = path == takeover_path ? "the boot program on the card" :
        load_what(false), .path = path, .transport = transport,
        .done = done, .total = total, .note = load.note[0] ? load.note : KUI_BOOT5_TOOLS ||
            load.mode == KUI_BOOT_MODE_RECOVERY ? "B Menu   Y Log" : NULL};
    kui_b5_draw_load(paint_begin(), &view);
    paint_end(false);
    screen_path = path;
    screen_mode = (int)load.mode;
    menu_drawn = false;
}
/* One whole redraw per file; between them only the bar, straight into the
 * frame on show. */
static void load_progress(unsigned transport, const char *path, uint32_t done, uint32_t total) {
    if(path != screen_path || transport != load.transport) {
        load.transport = transport;
        load_screen(path, transport, done, total);
    } else kui_b5_draw_bar((uint16_t *)(PVR_RAM_BASE | vid_get_start(-1)), done, total);
}
static void load_file(unsigned transport, const char *path, enum kui_boot_fault fault) {
    if(fault_view.transport != transport) {
        fault_view.transport = transport;
        fault_view.files = 0;
    }
    struct kui_b5_file_fault *entry = NULL;
    for(unsigned i = 0; i < fault_view.files; i++) if(!strcmp(fault_view.file[i].path, path)) entry = &fault_view.file[i];
    if(entry) {
        /* Read again after a failed read: one line, with the number of tries. */
        entry->tries += fault == KUI_BOOT_FAULT_READ;
        if(entry->fault != KUI_BOOT_FAULT_READ) entry->fault = fault;
    } else if(fault_view.files < KUI_B5_FILES)
        fault_view.file[fault_view.files++] = (struct kui_b5_file_fault){path, fault, 1};
    /* A file that is simply not there is no news on the way to the next. */
    if(fault != KUI_BOOT_FAULT_FILE_MISSING)
        snprintf(load.note, sizeof(load.note), "%s: %s", path + 3, kui_b5_file_text(fault));
    /* The card is started again now, which takes a moment: say so at once. */
    if(fault == KUI_BOOT_FAULT_READ) {
        snprintf(load.note, sizeof(load.note), "%s could not be read. Starting the card again.", path + 3);
        load_screen(path, transport, 0, 1);
    }
}
/* Only B (menu), X (the spare) and Y (the log) act while a program is read:
 * a touched stick does not stop a start. */
static bool load_cancelled(void) {
    if(!load.stop) {
        unsigned buttons = latch_take();
        if(buttons & CONT_B) load.stop = CONT_B;
        else if((buttons & CONT_X) && !KUI_BOOT5_TOOLS && load.mode != KUI_BOOT_MODE_RECOVERY) load.stop = CONT_X;
        else if(buttons & CONT_Y) load.stop = CONT_Y;
    }
    return load.stop != 0;
}
static void show_halted(void) {
    snprintf(fault_reason, sizeof(fault_reason), "%.90s", kui_sci2_failure());
    fault_view = (struct kui_b5_fault_view){.fault = KUI_BOOT_FAULT_HALTED, .transport = KUI_STORAGE_AUTO,
        .reason = fault_reason};
    fault_shown = &fault_view;
    notice[0] = 0;
    kui_b5_fault(&ui, false);
    menu_drawn = false;
}

/* Returns only when nothing was started; the page to show is then set. */
static void start(enum kui_boot_mode mode) {
    static const struct kui_boot_hooks hooks = {kui_log, load_cancelled, load_progress, load_file};
    for(;;) {
        struct kui_boot_files files;
        struct kui_boot_loaded image;
        unsigned transport;
        load.mode = mode;
        load.stop = 0;
        load.transport = KUI_STORAGE_AUTO;
        load.note[0] = 0;
        fault_view = (struct kui_b5_fault_view){.what = load_what(true), .transport = KUI_STORAGE_AUTO};
        (void)kui_boot_files_for(mode, &files);
        if(takeover_open && mode == KUI_BOOT_MODE_AUTOBOOT) (void)kui_boot_files_takeover(&files, takeover_path);
        kui_log("Start %s from %s", load_what(false), kui_b5_port_name(ui.transport));
        if(screen_path != no_path || screen_mode != (int)mode) load_screen(no_path, KUI_STORAGE_AUTO, 0, 1);
        enum kui_boot_fault fault = kui_boot_load(ui.transport, &files, &hooks, &image, &transport);
        /* Once a card has been read, or a button pressed, the takeover file
         * is not looked for again. */
        if(fault != KUI_BOOT_FAULT_NO_DEVICE) takeover_open = false;
        if(fault == KUI_BOOT_FAULT_NONE && image.role == KUI_BOOT_ROLE_DISC &&
           !strcmp(image.header.build, KUI_BUILD_ID)) {
            kui_log("%s is this same build: not used", image.path + 3);
            kui_boot_loaded_free(&image);
            continue;
        }
        if(fault == KUI_BOOT_FAULT_NONE && rehearse_no_start) {
            kui_log("Rehearsal: %s is whole, build %s, after %u restart(s) of the card. Nothing was started.",
                image.path + 3, image.header.build, kui_boot_restarts());
            kui_boot_loaded_free(&image);
            snprintf(notice, sizeof(notice), "Read whole. Nothing was started. Y shows the log.");
            if(ui.page == KUI_B5_FAULT) ui.page = KUI_B5_REHEARSAL;
            menu_drawn = false;
            return;
        }
        if(fault == KUI_BOOT_FAULT_NONE) {
            kui_log("Checked. Starting %s build %s", kui_storage_name(transport), image.header.build);
            if(load_cancelled()) {
                kui_boot_loaded_free(&image);
                fault = KUI_BOOT_FAULT_STOPPED;
            } else {
                /* A boot program is told who starts it and what for. */
                if(image.role == KUI_BOOT_ROLE_DISC) {
                    kui_log("Takeover: %s goes on from here", image.path + 3);
                    kui_boot_origin_fill(image.origin, KUI_BOOT_ORIGIN_TAKEOVER, takeover_request, 0);
                } else if(image.role == KUI_BOOT_ROLE_TOOLS)
                    kui_boot_origin_fill(image.origin, KUI_BOOT_ORIGIN_MENU, rehearse_save_log ?
                        KUI_BOOT_REQUEST_SAVE_LOG : KUI_BOOT_REQUEST_TOOLS_MENU, 0);
#if !KUI_BOOT5_TOOLS
                /* The rehearsal page's two switches: today's disc's way. */
                if(ui.rehearsal && (ui.old_exec || ui.old_clear))
                    kui_log("Rehearsal: hand-over %s, clearing %s", ui.old_exec ? "as today's disc" : "new",
                        ui.old_clear ? "as today's disc" : "none");
                kui_boot5_library_shutdown = ui.rehearsal && ui.old_clear;
                log_hand_over(image.origin);
                if(ui.rehearsal && ui.old_exec && !kui_boot_storage_halted())
                    kui_boot_rehearse_exec(image.payload, image.header.payload_bytes);
#else
                log_hand_over(image.origin);
#endif
                fault = kui_boot_hand_over(&image, kui_log);
            }
        }
        if(fault == KUI_BOOT_FAULT_STOPPED && load.stop == CONT_X) {
            kui_log("X: the spare K-UI");
            mode = KUI_BOOT_MODE_RECOVERY;
            continue;
        }
        kui_log("Not started: %s%s%s", image.path ? image.path + 3 : "", image.path ? ": " : "",
            kui_boot_fault_name(fault));
        if(fault == KUI_BOOT_FAULT_HALTED || kui_boot_storage_halted()) { show_halted(); return; }
        if(fault == KUI_BOOT_FAULT_STOPPED) {
            snprintf(notice, sizeof(notice), "Stopped. Nothing was started.");
            if(ui.page == KUI_B5_FAULT) ui.page = KUI_B5_HOME;
            if(load.stop == CONT_Y) (void)kui_b5_input(&ui, KUI_B5_Y, false, worker_available, false);
            menu_drawn = false;
            return;
        }
        fault_view.fault = fault;
        if(transport == KUI_STORAGE_AUTO) transport = ui.transport;
        if(fault_view.transport != transport) fault_view.files = 0;
        fault_view.transport = transport;
        if(!fault_view.files && image.path && fault >= KUI_BOOT_FAULT_FILE_MISSING)
            fault_view.file[fault_view.files++] = (struct kui_b5_file_fault){image.path, fault, 1};
        fault_shown = &fault_view;
        snprintf(notice, sizeof(notice), "If it keeps failing: take the card out, put it back, then Try again.");
        kui_b5_fault(&ui, true);
        menu_drawn = false;
        return;
    }
}

#if !KUI_BOOT5_TOOLS
/* Diagnostics, Check the card: on the main thread, the log on show. */
static bool check_stop;
static bool check_cancelled(void) {
    check_stop = check_stop || (latch_take() & CONT_B);
    if(timer_ms_gettime64() - last_draw_ms >= 250u) draw_menu();
    return check_stop;
}
static void check_card(void) {
    static const struct kui_boot_hooks hooks = {kui_log, check_cancelled, NULL, NULL};
    (void)kui_b5_input(&ui, KUI_B5_Y, false, false, false);     /* the log page; B comes back here */
    mutex_lock(&lock); busy = true; mutex_unlock(&lock);
    check_stop = false;
    (void)latch_take();
    kui_log("Check the card: %s", kui_b5_port_name(ui.transport));
    draw_menu();
    bool sound = kui_boot_check_card(ui.transport, &hooks);
    kui_log(check_stop ? "Check stopped." : "Check ended. Nothing was started or written.");
    mutex_lock(&lock); busy = false; mutex_unlock(&lock);
    if(!sound || kui_boot_storage_halted()) show_halted();
    else snprintf(notice, sizeof(notice), "Check ended. Up and Down scroll the log.");
}

/* The rehearsal page's fault drill (2.10): K-UI is read five times, once
 * clean and four times with one planted fault, and nothing is started.
 * Each run says what it expected and what happened. */
static void drill(void) {
    static const struct kui_boot_hooks hooks = {kui_log, check_cancelled, NULL, NULL};
    static const char *const what[5] = {"no fault", "one read fails once", "one read fails twice",
        "one bit of the first file is wrong", "the first file is missing"};
    static const char *const expected[5] = {"K-UI whole", "the card is started again and the same file is whole",
        "given up after two reads; the next file, or the page", "its checksum is wrong; the next file, or the page",
        "the next file is whole"};
    (void)kui_b5_input(&ui, KUI_B5_Y, false, false, false);     /* the log page; B comes back here */
    mutex_lock(&lock); busy = true; mutex_unlock(&lock);
    check_stop = false;
    (void)latch_take();
    kui_log("Fault drill: %s. Nothing is started.", kui_b5_port_name(ui.transport));
    draw_menu();
    const char *first = NULL;       /* the file a clean start loads */
    char first_build[13] = "";
    unsigned passed = 0, run = 0;
    for(; run < 5 && !check_stop && !kui_boot_storage_halted(); run++) {
        struct kui_boot_files files;
        struct kui_boot_loaded image;
        unsigned port;
        (void)kui_boot_files_for(KUI_BOOT_MODE_NORMAL, &files);
        if(run == 4) {
            /* A name no card has, before the others. */
            for(unsigned i = KUI_BOOT_FILES - 1u; i; i--) { files.path[i] = files.path[i - 1u]; files.role[i] = files.role[i - 1u]; }
            files.path[0] = "0:/KUI/no-such-file.kui";
            files.role[0] = KUI_BOOT_ROLE_KUI;
            files.main++;
        }
        kui_boot_plant(run == 1 ? KUI_BOOT_PLANT_READ_ONCE : run == 2 ? KUI_BOOT_PLANT_READ_TWICE :
            run == 3 ? KUI_BOOT_PLANT_WRONG_BIT : KUI_BOOT_PLANT_NONE);
        if(run) kui_log("Drill %u of 4: %s. Expected: %s.", run, what[run], expected[run]);
        enum kui_boot_fault fault = kui_boot_load(ui.transport, &files, &hooks, &image, &port);
        unsigned again = kui_boot_restarts();
        bool same = fault == KUI_BOOT_FAULT_NONE && first && !strcmp(image.path, first) &&
            !strcmp(image.header.build, first_build);
        bool other = fault == KUI_BOOT_FAULT_NONE && first && strcmp(image.path, first);
        bool as_expected =
            run == 0 ? fault == KUI_BOOT_FAULT_NONE && !again :
            run == 1 ? same && again == 1u :
            run == 2 ? again == 2u && (other || (fault == KUI_BOOT_FAULT_READ && first && !strcmp(image.path, first))) :
            run == 3 ? !again && (other || (fault == KUI_BOOT_FAULT_CHECKSUM && first && !strcmp(image.path, first))) :
            same && !again;
        if(fault == KUI_BOOT_FAULT_STOPPED) break;
        kui_log("%s%s%s: %s, %u restart(s) of the card. %s", run ? "Happened: " : "Clean read: ",
            image.path ? image.path + 3 : "", fault == KUI_BOOT_FAULT_NONE ? " whole" : "",
            fault == KUI_BOOT_FAULT_NONE ? image.header.build : kui_boot_fault_name(fault), again,
            as_expected ? "AS EXPECTED." : "NOT AS EXPECTED.");
        if(!run && fault == KUI_BOOT_FAULT_NONE) {
            first = image.path;
            snprintf(first_build, sizeof(first_build), "%s", image.header.build);
        }
        kui_boot_loaded_free(&image);
        if(!run && !as_expected) { kui_log("The drill needs a card whose K-UI starts. Stopped."); break; }
        passed += run && as_expected;
    }
    kui_boot_plant(KUI_BOOT_PLANT_NONE);
    if(check_stop) kui_log("Fault drill stopped.");
    else kui_log("Fault drill ended: %u of 4 as expected.", passed);
    mutex_lock(&lock); busy = false; mutex_unlock(&lock);
    if(kui_boot_storage_halted()) show_halted();
    else snprintf(notice, sizeof(notice), "Fault drill: %u of 4 as expected. Up and Down scroll the log.", passed);
}
#endif

int main(void) {
    kui_storage_boot_begin();
    ui_thread = thd_get_current();
    vid_set_mode(DM_640x480 | DM_MULTIBUFFER, PM_RGB565);
    /* Before anything is allocated: what the starting program left. */
    kui_boot_origin_take(&origin);
    log_take();
    kui_log("Running " KUI_RELEASE_SHORT " %s build " KUI_BUILD_ID, KUI_ROLE);
    kui_clock_start(kui_log);
    kui_log("Video: %ux%u %s %s, buffered",
        (unsigned)vid_mode->width, (unsigned)vid_mode->height,
        vid_mode->cable_type == CT_VGA ? "VGA" :
            (vid_mode->flags & VID_PAL ? "PAL" : "NTSC"),
        vid_mode->flags & VID_INTERLACE ? "interlaced" : "progressive");
    (void)vblank_handler_add(latch, NULL);
    kui_b5_init(&ui, KUI_BOOT5_TOOLS);
    /* The start table of docs/boot-disc-plan.md 2.3. The disc starts K-UI
     * at once, and so does a program the disc handed over to. Started from a
     * card by anything else, or as the tools program, this is a menu. */
    bool taken_over = !KUI_BOOT5_TOOLS && kui_storage_boot_from_card() && origin.origin == KUI_BOOT_ORIGIN_TAKEOVER;
    bool acts_as_disc = !KUI_BOOT5_TOOLS && (!kui_storage_boot_from_card() || taken_over);
    takeover_open = acts_as_disc && !taken_over;
    /* The program that knows its port stays on it. */
    if(kui_storage_boot_from_card() && origin.origin != KUI_BOOT_ORIGIN_NONE) ui.transport = kui_storage_selected();
    kui_log("Started by: %s", !kui_storage_boot_from_card() ? "the disc's starter" :
        origin.origin == KUI_BOOT_ORIGIN_TAKEOVER ? "a boot disc, through takeover" :
        origin.origin == KUI_BOOT_ORIGIN_MENU ? "a version 5 boot disc's menu" : "a version 4 boot disc");
    kui_log(acts_as_disc ? "Disc: KUI/boot.kui if the card has one, else KUI/runtime.kui, else KUI/recovery.kui" :
        KUI_BOOT5_TOOLS ? "Card tools: nothing is written until a job is chosen and confirmed" :
        "Started from a card: the menu; nothing starts by itself");
    snprintf(notice, sizeof(notice), KUI_BOOT5_TOOLS ? "Left and Right choose the card port." :
        "Started from the card. Start K-UI reads KUI/runtime.kui.");
    /* The rehearsal page: only for the disc program that today's disc
     * started from a card. The CD's starter never leads to it. */
    ui.rehearsal = !KUI_BOOT5_TOOLS && kui_storage_boot_from_card() && origin.origin == KUI_BOOT_ORIGIN_NONE;
    if(ui.rehearsal) snprintf(notice, sizeof(notice), "Started from the card. Diagnostics has the Rehearsal page.");
    bool stop_at_menu = taken_over && origin.request == KUI_BOOT_REQUEST_STOP_AT_MENU;
    if(stop_at_menu) {
        acts_as_disc = false;
        snprintf(notice, sizeof(notice), "Started through takeover, as asked: stopped at this menu.");
    }
    /* Code, fonts and pictures are in RAM: the first picture comes before
     * the drive is told to stop, and nothing is read from the disc. */
    load.mode = KUI_BOOT_MODE_AUTOBOOT;
    if(acts_as_disc) load_screen(no_path, KUI_STORAGE_AUTO, 0, 1);
    else draw_menu();
    (void)kui_disc_stop();
    kui_vmu_lcd_startup();
    if(acts_as_disc) {
        /* A button held since power-on counts, and so does one pressed
         * while another program was still handing over. */
        unsigned held = latch_take() | (origin.buttons & KUI_BOOT_ORIGIN_B ? CONT_B : 0) |
            (origin.buttons & KUI_BOOT_ORIGIN_X ? CONT_X : 0);
        if(held & CONT_B) snprintf(notice, sizeof(notice), "B opened the menu. Nothing was started.");
        else start(held & CONT_X ? KUI_BOOT_MODE_RECOVERY : KUI_BOOT_MODE_AUTOBOOT);
    }
#if KUI_BOOT5_TOOLS
    kthread_attr_t attrs = {.stack_size = KUI_IO_WORKER_STACK_BYTES, .label = "kui-io"};
    worker_available = thd_create_ex(&attrs, worker, NULL) != NULL;
    if(!worker_available) {
        kui_log("No worker thread: only Start K-UI and the log remain.");
        snprintf(notice, sizeof(notice), "The tools are not available. Start K-UI still works.");
    }
    /* Asked by the disc program's rehearsal page, which cannot write: save
     * the log it handed over, on the port this program was loaded from. */
    if(worker_available && origin.origin == KUI_BOOT_ORIGIN_MENU && origin.request == KUI_BOOT_REQUEST_SAVE_LOG &&
       ui.transport < KUI_STORAGE_AUTO) {
        kui_log("Asked to save the log: writing it to the card on %s", kui_b5_port_name(ui.transport));
        kui_sd_set_params(ui.transport, true);
        mutex_lock(&lock);
        pending = 3u;
        busy = true;
        cancel_requested = false;
        ui_hz_busy = 2;
        mutex_unlock(&lock);
        (void)kui_b5_input(&ui, KUI_B5_Y, false, true, false);      /* the log page */
    }
#endif
    unsigned previous = menu_buttons();
    uint64_t last_draw = 0;
    bool was_busy = false;
    for(;;) {
        unsigned buttons = menu_buttons();
        unsigned pressed = buttons & ~previous;
        previous = buttons;
        uint64_t now = timer_ms_gettime64();
        mutex_lock(&lock); bool working = busy; mutex_unlock(&lock);
        if(was_busy && !working) snprintf(notice, sizeof(notice), "Finished. Y shows the log.");
        enum kui_b5_action requested = kui_b5_input(&ui, input_events(buttons, pressed, now), working,
            worker_available, kui_storage_boot_from_card());
        if(requested != KUI_B5_NONE && requested != KUI_B5_STOP && !working && kui_boot_storage_halted()) {
            show_halted();
            requested = KUI_B5_NONE;
        }
        static enum kui_boot_mode last_mode = KUI_BOOT_MODE_NORMAL;
        enum kui_boot_mode mode = requested == KUI_B5_START_SPARE ? KUI_BOOT_MODE_RECOVERY :
            requested == KUI_B5_START_TOOLS || requested == KUI_B5_HAND_LOG ? KUI_BOOT_MODE_TOOLS :
            requested == KUI_B5_REHEARSE_START || requested == KUI_B5_REHEARSE_TAKEOVER ? KUI_BOOT_MODE_AUTOBOOT :
            requested == KUI_B5_RETRY ? last_mode : KUI_BOOT_MODE_NORMAL;
        switch(requested) {
        case KUI_B5_STOP:
            mutex_lock(&lock); if(busy) cancel_requested = true; mutex_unlock(&lock);
            break;
        case KUI_B5_START_KUI: case KUI_B5_START_SPARE: case KUI_B5_START_TOOLS: case KUI_B5_RETRY:
        case KUI_B5_REHEARSE_START: case KUI_B5_REHEARSE_TAKEOVER: case KUI_B5_PULL: case KUI_B5_HAND_LOG:
            mutex_lock(&lock); bool free_now = !busy && !pending; mutex_unlock(&lock);
            if(!free_now) break;
            /* Try again takes whatever card is in the slot now, and keeps
             * what the failed start was: a rehearsal stays one. */
            if(requested == KUI_B5_RETRY) (void)kui_boot_card_forget();
            else {
                rehearse_no_start = requested == KUI_B5_PULL;
                rehearse_save_log = requested == KUI_B5_HAND_LOG;
                /* As the disc would: the takeover file is looked for once more. */
                takeover_open = requested == KUI_B5_REHEARSE_START || requested == KUI_B5_REHEARSE_TAKEOVER;
                takeover_path = requested == KUI_B5_REHEARSE_TAKEOVER ? "0:/KUI/bootdisc-test.kui" : "0:/KUI/bootdisc.kui";
                takeover_request = requested == KUI_B5_REHEARSE_TAKEOVER ? KUI_BOOT_REQUEST_STOP_AT_MENU :
                    KUI_BOOT_REQUEST_NONE;
                if(takeover_open) ui.transport = KUI_STORAGE_AUTO;      /* the disc asks every port */
                if(takeover_open) kui_log("Rehearsal: the automatic start, as the disc makes it%s",
                    requested == KUI_B5_REHEARSE_TAKEOVER ? ", through KUI/bootdisc-test.kui" : "");
                if(requested == KUI_B5_PULL) kui_log("Rehearsal: K-UI is read and not started. Pull the card when you like.");
            }
            last_mode = mode;
            (void)latch_take();     /* what was pressed in the menu does not stop the start */
            start(mode);
            previous = menu_buttons();
            held_navigation = 0;
            last_draw = 0;
            break;
#if !KUI_BOOT5_TOOLS
        case KUI_B5_CHECK_CARD: case KUI_B5_DRILL:
            if(requested == KUI_B5_DRILL) drill();
            else check_card();
            previous = menu_buttons();
            held_navigation = 0;
            last_draw = 0;
            break;
#else
        case KUI_B5_PROBE: case KUI_B5_WRITE_TEST: case KUI_B5_SAVE_LOG: case KUI_B5_BENCH:
            mutex_lock(&lock);
            if(worker_available && !busy && !pending && !(buttons & CONT_B)) {
                kui_sd_set_params(ui.transport, true);
                pending = requested == KUI_B5_PROBE ? 1u : requested == KUI_B5_WRITE_TEST ? 2u :
                    requested == KUI_B5_SAVE_LOG ? 3u : 7u;
                busy = true;
                cancel_requested = false;
                ui_hz_busy = 2;
                (void)kui_b5_input(&ui, KUI_B5_Y, false, true, false);      /* the log page */
            }
            mutex_unlock(&lock);
            break;
#endif
        default: break;
        }
        mutex_lock(&lock); bool is_busy = busy; mutex_unlock(&lock);
        /* Idle: the controls run every loop, whatever the redraw cadence.
         * Busy: at most ui_hz_busy redraws a second, plus one at each start
         * and end. Keyed on when the last draw happened, so a cap changed
         * during a job applies at once. */
        uint64_t t = timer_ms_gettime64();
        bool due = kui_ui_redraw_due(is_busy, was_busy, ui_hz_busy, t, last_draw);
        was_busy = is_busy;
        if(due) {
            draw_menu();
            last_draw = t;
        }
        thd_sleep(33);
    }
}
