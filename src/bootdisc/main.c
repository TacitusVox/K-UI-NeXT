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
#include "kui/boot_ui.h"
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
#define KUI_ROLE "CD bootstrap"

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

static struct kui_boot_ui boot_ui;
static bool boot_worker_available,boot_attempt_cancelled;
static unsigned boot_attempt_previous,boot_held_navigation;
static uint64_t boot_last_draw,boot_repeat_at;
static uint64_t boot_draw_us;
static unsigned boot_draw_count;

static char boot_notice[128]="Left/Right selects a source. Power off before swapping cards.";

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

/* Snapshot the visible rows before either renderer releases the lock. */
static unsigned log_window_locked(unsigned *scroll,unsigned rows,char visible[][LINE_BYTES],const char *out[]) {
    unsigned count=line_count<rows?line_count:rows;
    unsigned maximum=line_count-count;
    if(*scroll>maximum)*scroll=maximum;
    unsigned first=maximum-*scroll;
    for(unsigned i=0;i<count;i++) {
        strcpy(visible[i],log_row(first+i));
        out[i]=visible[i];
    }
    return count;
}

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
            KUI_RELEASE_SHORT " " KUI_ROLE " %s\nLog truncated: %s\nReport trigger: %s\nOperation result: %s\n",
            KUI_BUILD_ID,log_truncated?"YES":"no",trigger,outcome);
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
#if !KUI_BOOT_READONLY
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
#endif
        }
        if(action==1 || action==7) (void)kui_disc_stop();
        kui_log("Operation ended. View Log; saving a report is a separate write action.");
        mutex_lock(&lock);
        busy = false;
        cancel_requested = false;
        ui_hz_busy = KUI_OPT_UI_FULL;   /* no operation leaves its cap behind for the next */
        mutex_unlock(&lock);
    }
    return NULL;
}

/* Boot frames are painted in cached RAM and reach the back buffer in one
 * store-queue copy. Painting VRAM pixel by pixel made every repaint several
 * times slower, including those made from the loader's cancel callback while
 * an image is read. Without the 600 KiB canvas, VRAM is painted directly as
 * before. Frame order, flips and vertical-blank waits are unchanged. */
static uint16_t *boot_canvas;
static bool boot_canvas_tried;
static void draw_boot(void) {
    /* Keep the displayed frame until something visible changes. In particular,
     * reading another 32 KiB must not copy/dim 600 KiB of VRAM and wait for
     * vertical blank again. Each changed frame fully repaints the back buffer. */
    static bool drawn;
    static struct kui_boot_ui last_ui;
    static struct kui_boot_view last_view;
    static char last_lines[KUI_BOOT_LOG_ROWS][LINE_BYTES],last_status[128];
    char visible[KUI_BOOT_LOG_ROWS][LINE_BYTES]={{0}},status[128];
    struct kui_boot_view view={.build=KUI_BUILD_ID,.worker_available=boot_worker_available,
        .from_card=kui_storage_boot_from_card()};
    mutex_lock(&lock);
    view.line_count=log_window_locked(&boot_ui.scroll,KUI_BOOT_LOG_ROWS,visible,view.lines);
    view.total_lines=line_count;
    view.busy=busy;view.cancelled=cancel_requested;
    if(busy) snprintf(status,sizeof(status),"%s",cancel_requested?"Stopping safely...":
        saving_report?"Saving diagnostic report...":line_count?log_row(line_count-1u):"Working...");
    else snprintf(status,sizeof(status),"%s",boot_notice);
    mutex_unlock(&lock);
    uint64_t now=timer_ms_gettime64();
    if(boot_ui.autoboot_until>now)
        view.countdown=(unsigned)((boot_ui.autoboot_until-now+999u)/1000u);
    view.status=status;
    bool same=drawn && boot_ui.page==last_ui.page && boot_ui.selected==last_ui.selected &&
        boot_ui.transport==last_ui.transport && boot_ui.confirm==last_ui.confirm &&
        boot_ui.scroll==last_ui.scroll && boot_ui.log_column==last_ui.log_column &&
        view.busy==last_view.busy && view.cancelled==last_view.cancelled &&
        view.worker_available==last_view.worker_available && view.from_card==last_view.from_card &&
        view.countdown==last_view.countdown &&
        view.line_count==last_view.line_count && view.total_lines==last_view.total_lines &&
        !strcmp(status,last_status) && !memcmp(visible,last_lines,sizeof(visible));
    if(same) return;
    uint64_t started=timer_us_gettime64();
    if(!boot_canvas_tried) {
        boot_canvas_tried=true;boot_canvas=aligned_alloc(32u,640u*480u*sizeof(*boot_canvas));
    }
    /* Never wait under the UI mutex or hold the transfer permit over VBL. */
    if(!boot_canvas) kui_sci2_transfer_begin();
    kui_boot_ui_draw(boot_canvas?boot_canvas:vram_s,&boot_ui,&view);
    if(boot_canvas) kui_sci2_transfer_begin();
    if(boot_canvas) {sq_cpy(vram_s,boot_canvas,640u*480u*sizeof(*boot_canvas));sq_wait();}
    kui_sci2_transfer_end();
    /* A busy repaint runs on the loader's thread between reads. It changes
     * only status/log text, so it flips without idling for vertical blank;
     * at most a status line can tear for one refresh. Idle frames wait. */
    if(!view.busy) vid_waitvbl();
    vid_flip(-1);
    boot_draw_us+=timer_us_gettime64()-started;++boot_draw_count;
    boot_last_draw=timer_ms_gettime64();
    last_ui=boot_ui;
    /* Only retain scalar fields: the snapshot's text pointers are stack-local. */
    last_view=(struct kui_boot_view){.busy=view.busy,.cancelled=view.cancelled,
        .worker_available=view.worker_available,.from_card=view.from_card,.countdown=view.countdown,
        .line_count=view.line_count,.total_lines=view.total_lines};
    strcpy(last_status,status);memcpy(last_lines,visible,sizeof(visible));drawn=true;
}

static unsigned controller_buttons(void) {
    maple_device_t *controller = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);
    cont_state_t *state = controller ? maple_dev_status(controller) : NULL;
    if(!state) return 0;
    unsigned buttons=state->buttons;
    int deadzone=48;
    /* Only the main thread reads the controller. */
    static enum kui_ui_stick stick;
    stick=kui_ui_stick_direction(stick,state->joyx,state->joyy,deadzone);
    if(stick==KUI_UI_STICK_LEFT) buttons|=CONT_DPAD_LEFT;
    if(stick==KUI_UI_STICK_RIGHT) buttons|=CONT_DPAD_RIGHT;
    if(stick==KUI_UI_STICK_UP) buttons|=CONT_DPAD_UP;
    if(stick==KUI_UI_STICK_DOWN) buttons|=CONT_DPAD_DOWN;
    if(state->ltrig>128) buttons|=KUI_BUTTON_BOOT_LEFT;
    if(state->rtrig>128) buttons|=KUI_BUTTON_BENCH;
    return buttons;
}

static unsigned boot_buttons(unsigned buttons) {
    unsigned out=0;
    if(buttons&CONT_DPAD_UP) out|=KUI_BOOT_UP;
    if(buttons&CONT_DPAD_DOWN) out|=KUI_BOOT_DOWN;
    if(buttons&(CONT_DPAD_LEFT|KUI_BUTTON_BOOT_LEFT)) out|=KUI_BOOT_LEFT;
    if(buttons&(CONT_DPAD_RIGHT|KUI_BUTTON_BENCH)) out|=KUI_BOOT_RIGHT;
    if(buttons&CONT_A) out|=KUI_BOOT_A;
    if(buttons&CONT_B) out|=KUI_BOOT_B;
    if(buttons&CONT_X) out|=KUI_BOOT_X;
    if(buttons&CONT_Y) out|=KUI_BOOT_Y;
    if(buttons&CONT_START) out|=KUI_BOOT_START;
    return out;
}
static unsigned boot_input_events(unsigned buttons,unsigned pressed,uint64_t now) {
    /* Repeat only vertical log navigation; boot and write actions remain
     * edge-triggered. This also runs while the synchronous loader owns main. */
    unsigned held=boot_ui.page==KUI_BOOT_LOG?
        buttons&(CONT_DPAD_UP|CONT_DPAD_DOWN):0;
    if(held!=boot_held_navigation) {
        boot_held_navigation=held;boot_repeat_at=now+400u;
    } else if(held && now>=boot_repeat_at) {
        pressed|=held;boot_repeat_at=now+80u;
    }
    if(pressed && (buttons&CONT_B)) pressed|=CONT_B;
    return boot_buttons(pressed);
}
static bool boot_cancelled(void) {
    unsigned buttons=controller_buttons();
    uint64_t now=timer_ms_gettime64();
    unsigned pressed=boot_input_events(buttons,buttons&~boot_attempt_previous,now);
    boot_attempt_previous=buttons;
    /* Busy input can only open/scroll the log or request Stop. It cannot
     * change transport, queue a worker, or start a second boot attempt. */
    (void)kui_boot_ui_input(&boot_ui,pressed,now,true,boot_worker_available);
    /* Sticky only for this attempt; retry resets it after B is released. */
    boot_attempt_cancelled=boot_attempt_cancelled || (buttons&CONT_B)!=0;
    mutex_lock(&lock);cancel_requested=boot_attempt_cancelled;mutex_unlock(&lock);
    if(now-boot_last_draw>=125u) draw_boot();
    return boot_attempt_cancelled;
}

int main(void) {
    kui_storage_boot_begin();
    ui_thread = thd_get_current();
    vid_set_mode(DM_640x480 | DM_MULTIBUFFER, PM_RGB565);
    kui_log("Running " KUI_RELEASE_SHORT " " KUI_ROLE " build " KUI_BUILD_ID);
    kui_clock_start(kui_log);
    kui_log("Video: %ux%u %s %s, buffered",
        (unsigned)vid_mode->width, (unsigned)vid_mode->height,
        vid_mode->cable_type == CT_VGA ? "VGA" :
            (vid_mode->flags & VID_PAL ? "PAL" : "NTSC"),
        vid_mode->flags & VID_INTERLACE ? "interlaced" : "progressive");
    kui_boot_ui_init(&boot_ui,timer_ms_gettime64());
    kui_log("CD menu: B stays here; X opens recovery; startup boot begins after 3 seconds.");
    kui_log(kui_storage_boot_from_card()?"Card boot: automatic loader override bypassed.":
        "CD autoboot: optional /KUI/boot.kui first; Start K-UI bypasses it.");
    kui_log("Choose Auto, SCIF, SCI2 or IDE/CF. Power off before swapping cards.");
    kui_log("Diagnostic code and fonts are loaded entirely in RAM.");
    kui_log("Replace boot CD with a known-good retail GD-ROM; close lid.");
#if KUI_BOOT_READONLY
    kui_log("Read only. Check optical drive or measure load time. No card writes.");
#else
    kui_log("Open Diagnostics for disc samples, storage write/read checks, or log saving.");
    kui_log("Use a spare test card for write tests. No formatting; existing files preserved.");
    kui_log("Pick a source before writing. A confirms and B requests Stop.");
    kui_log("Bench uses /KUI/bench.cfg on that device. Only success auto-saves.");
#endif
    /* Code, fonts and assets are already in RAM. Show the boot screen before
     * the bounded STOP; no worker or app can own the drive at this point. Do
     * not read the boot disc merely to populate the optional idle title. */
    draw_boot();
    (void)kui_disc_stop();
    kui_vmu_lcd_startup();
    /* A slow STOP must not consume the interval in which input can cancel
     * automatic startup, nor expire the chime before its worker starts. */
    kui_boot_ui_init(&boot_ui,timer_ms_gettime64());
    kthread_attr_t attrs = {.stack_size = KUI_IO_WORKER_STACK_BYTES, .label = "kui-io"};
    kthread_t *io_worker=thd_create_ex(&attrs,worker,NULL);
    boot_worker_available=io_worker!=NULL;
    if(!io_worker) {
        kui_log("Diagnostic worker unavailable; boot, recovery, tools and log viewing remain available.");
        snprintf(boot_notice,sizeof(boot_notice),"Diagnostics unavailable; boot and recovery still work.");
    }
    unsigned previous = 0;
    uint64_t last_draw = 0;
    bool was_busy = false;
    for(;;) {
        unsigned buttons = controller_buttons();
        unsigned pressed = buttons & ~previous;
        previous = buttons;
        /* Only the main thread updates menu state. A CD worker has no idle
         * peripheral activity, and busy remains set until its cleanup ends. */
        uint64_t input_at=timer_ms_gettime64();
        unsigned menu_input=boot_input_events(buttons,pressed,input_at);
        mutex_lock(&lock);bool working=busy;mutex_unlock(&lock);
        if(was_busy && !working)
            snprintf(boot_notice,sizeof(boot_notice),"Operation finished. View Log for the result.");
        enum kui_boot_action requested=kui_boot_ui_input(&boot_ui,menu_input,
            input_at,working,boot_worker_available);
        if(!working && kui_boot_storage_halted()) {
            snprintf(boot_notice,sizeof(boot_notice),"Storage halted. Power off. %.36s",kui_sci2_failure());
            requested=KUI_BOOT_NONE;
        }
        if(requested==KUI_BOOT_STOP) {
            mutex_lock(&lock);if(busy) cancel_requested=true;mutex_unlock(&lock);
        } else if(requested==KUI_BOOT_RUNTIME || requested==KUI_BOOT_RECOVERY ||
                  requested==KUI_BOOT_TOOLS || requested==KUI_BOOT_MEASURE ||
                  requested==KUI_BOOT_AUTOBOOT) {
            mutex_lock(&lock);
            bool claimed=!busy && !pending && !(buttons&CONT_B);
            if(claimed) {busy=true;cancel_requested=false;ui_hz_busy=2;}
            mutex_unlock(&lock);
            if(claimed) {
                enum kui_boot_mode mode=requested==KUI_BOOT_RECOVERY?KUI_BOOT_MODE_RECOVERY:
                    requested==KUI_BOOT_TOOLS?KUI_BOOT_MODE_TOOLS:
                    requested==KUI_BOOT_AUTOBOOT?kui_boot_autostart_mode(kui_storage_boot_from_card()):
                    KUI_BOOT_MODE_NORMAL;
                boot_ui.autoboot_until=0;boot_attempt_cancelled=false;
                boot_attempt_previous=controller_buttons();boot_held_navigation=0;
                bool measure=requested==KUI_BOOT_MEASURE;
                boot_draw_us=0;boot_draw_count=0;
                if(measure) {
                    boot_ui.page=KUI_BOOT_LOG;boot_ui.return_page=KUI_BOOT_DIAGNOSTICS;
                    boot_ui.scroll=boot_ui.log_column=0;
                }
                snprintf(boot_notice,sizeof(boot_notice),"Reading selected boot image...");
                kui_log("%s boot: %s from %s",kui_storage_boot_from_card()?"Card":"CD",
                    requested==KUI_BOOT_RECOVERY?"recovery":requested==KUI_BOOT_TOOLS?"card tools":
                    measure?"measure runtime":mode==KUI_BOOT_MODE_AUTOBOOT?"optional loader/runtime":"runtime",
                    kui_storage_name(boot_ui.transport));
                draw_boot();
                enum kui_runtime_result result=measure?kui_bootstrap_measure(boot_ui.transport,boot_cancelled):
                    kui_bootstrap_start(boot_ui.transport,mode,boot_cancelled);
                /* Successful handoff never returns. Failed/cancelled attempts
                 * release storage before the menu permits another action. */
                mutex_lock(&lock);busy=false;cancel_requested=false;ui_hz_busy=KUI_OPT_UI_FULL;mutex_unlock(&lock);
                if(measure) {
                    kui_log("Boot screen: %u redraws, %" PRIu64 " ms drawing/waiting",boot_draw_count,boot_draw_us/1000u);
                    kui_log("Load measurement: %s; runtime was not started",kui_runtime_result_name(result));
                    snprintf(boot_notice,sizeof(boot_notice),"Measurement finished. B returns to Diagnostics.");
                    boot_ui.page=KUI_BOOT_LOG;boot_ui.return_page=KUI_BOOT_DIAGNOSTICS;
                    boot_ui.selected=4;boot_ui.scroll=boot_ui.log_column=0;
                } else {
                    snprintf(boot_notice,sizeof(boot_notice),"%s. A retries. Power off before swapping cards.",
                        kui_runtime_result_name(result));
                    boot_ui.page=KUI_BOOT_HOME;boot_ui.selected=requested==KUI_BOOT_AUTOBOOT?0u:
                        (unsigned)requested-(unsigned)KUI_BOOT_RUNTIME;
                }
                previous=controller_buttons();boot_held_navigation=0;last_draw=0;was_busy=false;
            }
        } else {
#if KUI_BOOT_READONLY
            unsigned action=requested==KUI_BOOT_PROBE?1u:0u;
#else
            unsigned action=requested==KUI_BOOT_PROBE?1u:requested==KUI_BOOT_WRITE_TEST?2u:
                requested==KUI_BOOT_SAVE_LOG?3u:requested==KUI_BOOT_BENCH?7u:0u;
            if(action>1 && boot_ui.transport==KUI_STORAGE_AUTO) {
                snprintf(boot_notice,sizeof(boot_notice),"Choose a source with Left/Right before writing.");
                action=0;
            }
#endif
            if(action && boot_worker_available) {
                mutex_lock(&lock);
                if(!busy && !pending && !(buttons&CONT_B)) {
                    kui_sd_set_params(boot_ui.transport,true);
                    pending=action;busy=true;cancel_requested=false;ui_hz_busy=2;
                    boot_ui.scroll=boot_ui.log_column=0;
                    boot_ui.return_page=KUI_BOOT_DIAGNOSTICS;boot_ui.page=KUI_BOOT_LOG;
                }
                mutex_unlock(&lock);
            }
        }
        mutex_lock(&lock);bool is_busy=busy;mutex_unlock(&lock);
        /* Idle controls on every shell page run independently of the 33 ms
         * redraw cadence. Busy: at most ui_hz_busy redraws per
         * second, plus one at each start and end so the screen is never stale
         * about what state it is in. The controller is polled every loop either
         * way, so B still stops an operation whatever the cap. Keyed on when
         * the last draw happened, not on a precomputed deadline, so a cap that
         * changes mid-operation (the bench changes it between passes) applies at
         * once instead of waiting out the schedule the old value set. */
        unsigned hz = ui_hz_busy;
        uint64_t t = timer_ms_gettime64();
        bool shown=is_busy;
        bool due = kui_ui_redraw_due(is_busy,was_busy,hz,t,last_draw);
        was_busy = shown;
        if(due) {
            draw_boot();
            last_draw = t;
        }
        thd_sleep(33);
    }
}
