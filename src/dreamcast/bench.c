/* SPDX-License-Identifier: GPL-3.0-only */
#include "platform.h"
#include "capture_dma.h"
#if KUI_SCI2_BOOT
#include "boot_storage.h"
#endif
#if KUI_SCI2_STORAGE_GUI
#include "storage_session.h"
#include "sci2_gate.h"
struct bench_worker {
    struct capture_dma dma;
    struct kui_storage_session card;
    bool failed;
};
#endif
#include "kui/settings.h"
#include <kos/thread.h>
#include <kos/timer.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

/* The console side of the bench: everything that needs KOS, the GD-ROM
 * syscalls, or the SD adapter lives here; src/core/bench.c never sees them.
 * This mirrors src/dreamcast/capture.c, which plays the same role for the
 * capture engine. */

struct kui_options kui_options;   /* last loaded /KUI/bench.cfg; defaults until then */

static bool cancelled(void *ctx) { (void)ctx; return kui_cancelled(); }

#if KUI_SCI2_BOOT
/* The portable sweep calls every nonzero interface SCI. The CD can also
 * target IDE/CF, which has no SD CRC switch. Keep its reports accurate. */
static void ide_log(const char *format,...) {
    char line[256];va_list args;
    va_start(args,format);vsnprintf(line,sizeof(line),format,args);va_end(args);
    if(!strncmp(line,"OPTIONS sd_if=",14)) {
        kui_log("OPTIONS sd_if=ide sd_crc=na");
        return;
    }
    char *tag=strstr(line," if=sci crc=on");
    if(tag && !strncmp(line,"BENCH ",6))
        memcpy(tag," if=ide crc=na",sizeof(" if=ide crc=na")-1);
    kui_log("%s",line);
}

/* The bootstrap rejects all storage I/O while a GD command is pending.
 * Complete the capture prefetch here, just as the IDE adapter does, and
 * return its status through the normal paired capture_read_end callback.
 * The optical-only pipeline still measures overlapping reads. */
static bool boot_capture_begin(void *ctx,uint32_t fad,unsigned sectors,uint8_t *out) {
    struct capture_dma *dma=ctx;
    if(dma->serialized || !kui_disc_read_begin(ctx,fad,sectors,out)) return false;
    dma->result=kui_disc_read_end(ctx);
    dma->serialized=true;
    return true;
}
#endif

/* Explicit benchmark transports fail independently; never silently benchmark
 * a different card than the requested one. The normal boot choice is kept. */
static int reconnect(void *ctx, unsigned use_sci, bool crc) {
#if KUI_SCI2_STORAGE_GUI
    struct bench_worker *worker=ctx;
    const char *error=kui_storage_session_close(&worker->card);
    if(error) {
        kui_log("BENCH card release failed: %s",error);
        worker->failed=true;
    }
    if(worker->failed) return -1;
#else
    (void)ctx;
    kui_sd_disconnect();
#endif
#if KUI_SCI2_BOOT
    /* The portable capture pass always requests SCIF. That default must
     * never redirect a write away from the confirmed bootstrap device. */
    if(kui_boot_storage_halted() || kui_cancelled()) return -1;
    use_sci=kui_options.sd_if[0];
    if(use_sci>=KUI_STORAGE_AUTO || !crc) return -1;
#endif
    if(use_sci==KUI_STORAGE_SCI && !crc) {
        kui_log("SCI benchmark skipped: this transport always verifies read CRCs");
        return -1;
    }
    kui_sd_set_params(use_sci, crc);
#if KUI_SCI2_STORAGE_GUI
    error=kui_storage_session_open_benchmark(&worker->card);
    if(error) {
        kui_log("BENCH card skipped: %s",error);
        /* An absent optional adapter is skippable. Never hide a refused
         * SCI2 handoff behind a successful later row. */
        if(kui_sci2_storage_blocked() || *kui_sci2_failure()) worker->failed=true;
        return -1;
    }
    kui_log("BENCH sd driver=%s",worker->card.sci2?"SCI2":kui_storage_name(kui_storage_active()));
#else
    if(!kui_sd_connect()) return -1;
#if KUI_SCI2_BOOT
    if(kui_storage_active()!=use_sci || kui_boot_storage_halted()) {
        kui_log("BENCH refused: storage changed or unavailable");
        kui_boot_storage_halt();
        kui_sd_disconnect();
        return -1;
    }
    kui_log("BENCH driver=%s",kui_storage_name(use_sci));
#endif
#endif
    return (int)kui_sd_active_sci();
}
static uint64_t now_us(void *ctx) { (void)ctx; return timer_us_gettime64(); }
static uint64_t now(void *ctx) { (void)ctx; return timer_ms_gettime64(); }
/* The bench runs the engine dozens of times; its per-run chatter would flood the
 * bounded diagnostic report, so only problems get through. */
static void bench_log(const char *format,...) {
    char line[128];va_list args;va_start(args,format);vsnprintf(line,sizeof(line),format,args);va_end(args);
    if(strstr(line,"fail")||strstr(line,"FAIL")||strstr(line,"mismatch")||strstr(line,"Insufficient")||
       strstr(line,"refused")||strstr(line,"exhausted")||strstr(line,"Unexpected")) kui_log("%s",line);
}
enum kui_capture_result kui_capture_bench_run(uint32_t fad,unsigned sectors,bool audio,
    enum kui_capture_mode mode,const struct kui_capture_options *options,struct kui_capture_stats *stats) {
    /* The card is the bench's, not this function's: bench_capture (src/core/bench.c) opens it,
     * mounts it to check free space before the first run and again after every run to delete
     * the job, and the console closes it when the bench ends. Opening and closing it here left
     * it closed for both of those. */
    struct capture_dma dma={0};
    struct kui_capture_ops ops={
        .ctx=&dma,.read=kui_disc_read_raw,.cancelled=cancelled,.now_ms=now,
        .log=bench_log,.build="000000000000",.now_us=now_us,.read_phase=kui_disc_timing_phase,
        .read_begin=capture_read_begin,.read_end=capture_read_end,.options=options,.stats=stats
    };
#if KUI_SCI2_BOOT
    ops.read_begin=boot_capture_begin;
#endif
    return kui_capture_bench(&ops,fad,sectors,audio,mode);
}
static void set_ui(void *ctx, unsigned hz) { (void)ctx; kui_ui_set_hz(hz); }

/* KOS's own CRC16 (kernel/net/net_crc.c), the one the SD driver runs over every block it
 * writes. Declared here instead of including <kos/net.h>, which pulls in the network stack
 * for one prototype. It is already linked: the SD driver calls it. */
extern uint16_t net_crc16ccitt(const uint8_t *data, int size, uint16_t start);
static uint16_t crc16_kos(void *ctx, const uint8_t *data, size_t bytes, uint16_t start) {
    (void)ctx;
    return net_crc16ccitt(data, (int)bytes, start);
}

#ifdef KUI_EXPERIMENTAL_DMA   /* the competing thread exists for the DMA probe experiment (Trip 6) */
/* A CPU-bound thread at the worker's priority: what an SD-writing thread would be. It bumps a
 * counter every 64 iterations while enabled and sleeps while not, so the count is a direct
 * measure of the CPU it was given. The counter is one 32-bit word, read atomically, that
 * cannot wrap for hours (a 64-bit one could be read half-updated when the thread is
 * preempted between its two stores). Created on first use and kept for the rest of the boot,
 * asleep, at the cost of one idle wake-up every 10 ms. */
static volatile bool spin_enabled;
static volatile uint32_t spin_total;
static kthread_t *spin_thread;
static void *spin_main(void *arg) {
    (void)arg;
    for(;;) {
        if(!spin_enabled) { thd_sleep(10); continue; }
        for(unsigned i = 0; i < 64; ++i) __asm__ volatile("" ::: "memory");
        ++spin_total;
    }
    return NULL;
}
static void spin(void *ctx, bool on) {
    (void)ctx;
    if(on && !spin_thread) spin_thread = thd_create(1, spin_main, NULL);
    spin_enabled = on;
}
static uint64_t spin_count(void *ctx) { (void)ctx; return spin_total; }
static void sleep_ms(void *ctx, unsigned ms) { (void)ctx; thd_sleep((int)ms); }
#endif
static void cpu_mark(void *ctx, struct kui_cpu_census *out) { (void)ctx; kui_cpu_census_mark(out); }
static enum kui_capture_result capture_run(void *ctx, uint32_t fad, unsigned sectors, bool audio,
    enum kui_capture_mode mode, const struct kui_capture_options *options, struct kui_capture_stats *stats) {
    (void)ctx;
    return kui_capture_bench_run(fad, sectors, audio, mode, options, stats);
}

/* Re-read bench.cfg from the card and echo it into the log. Called at the
 * start of every operation that consumes an option, so a report always
 * shows the values that were actually in effect. The yield quantum is
 * applied to disc.c here because it affects captures, not just benches. */
bool kui_options_refresh(void) {
    kui_options_default(&kui_options);
#if KUI_SCI2_BOOT
    /* The CD menu has already set the confirmed transport. Read its config
     * without arming a writer, then close before any measured operation. */
    if(kui_boot_storage_halted()) return false;
    kui_boot_config_read(true);
    bool connected=kui_sd_connect();
    kui_boot_config_read(false);
#else
    /* A benchmark's explicit transport never changes the normal card. */
    kui_sd_set_params(KUI_STORAGE_AUTO, true);
#endif
    bool ok = false;
#if KUI_SCI2_STORAGE_GUI
    struct kui_storage_session settings_card={0};
    if(!kui_storage_session_open_media(&settings_card,false)) {
#elif KUI_SCI2_BOOT
    if(connected) {
        unsigned link=kui_storage_active();
#else
    if(kui_sd_connect()) {
#endif
        FATFS fs;
        if(kui_mount(&fs, kui_log)) {
            struct kui_settings settings;
            ok = kui_settings_load(&settings, kui_log);
            if(ok) {
                kui_options.capture_crc_only[0] = settings.crc_only;
                kui_options.end_readback[0] = settings.end_readback;
                kui_options.capture_format = settings.capture_format;
                kui_options.capture_retry_limit=settings.retry_limit;
                kui_options.capture_strict_sectors=settings.strict_sectors;
                kui_log("Settings: capture_hash=%s end_readback=%s memory=%s",
                    settings.crc_only ? "crc32" : "both", settings.end_readback ? "on" : "off",
                    settings.show_memory ? "on" : "off");
                kui_log("Option precedence: defaults, saved settings, explicit bench.cfg keys");
                ok = kui_options_overlay(&kui_options, "0:/KUI/bench.cfg", kui_log);
            }
#if !KUI_SCI2_STORAGE_GUI && !KUI_SCI2_BOOT
            f_mount(NULL, "0:", 0);
#endif
        }
#if KUI_SCI2_STORAGE_GUI
        if(kui_storage_session_close(&settings_card)) ok=false;
#elif KUI_SCI2_BOOT
        /* FatFs registers the local fs even on a failed mount. */
        if(f_mount(NULL,"0:",0)!=FR_OK || link>=KUI_STORAGE_AUTO)
            kui_boot_storage_halt();
        kui_sd_disconnect();
        if(kui_boot_storage_halted()) return false;
        if(ok) {
            kui_sd_set_params(link,true);
            kui_options.sd_if_count=1;
            kui_options.sd_if[0]=link;
            kui_options.sd_crc_count=1;
            kui_options.sd_crc[0]=true;
            kui_log("BENCH locked to %s. Transport and CRC sweeps disabled.",kui_storage_name(link));
            if(kui_options.sections & KUI_SEC_CAPTURE)
                kui_log("BENCH capture completes GD reads before writing to storage.");
        }
#else
        kui_sd_disconnect();
#endif
    }
#if KUI_SCI2_BOOT
    kui_options_log(&kui_options,kui_options.sd_if[0]==KUI_STORAGE_IDE?ide_log:kui_log);
#else
    kui_options_log(&kui_options, kui_log);
#endif
    kui_disc_set_yield_us(kui_options.yield_us);
    /* The first ui_hz value applies to the whole operation; a bench overrides it
     * per pass. Defaults to 2 (see kui_options_default for the measurements behind
     * that); 'ui_hz=full' restores the unthrottled loop. */
    kui_ui_set_hz(kui_options.ui_hz[0]);
    /* A rejected overlay leaves defaults plus saved settings intact; all
     * accepted transport settings still came through the parser. */
    return ok;
}

/* A failed abort can leave the drive owning its buffer. A cancelled run
 * or a skipped pipeline row must not hide that reset requirement. */
static bool bench_drive_failed(void) {
    if(!kui_disc_reset_required()) return false;
    kui_log("BENCH failed: drive reset required. Restart the console.");
    return true;
}

enum kui_bench_result kui_bench_start(void) {
    if(!kui_options_refresh()) {
        kui_log("Bench refused: bench.cfg rejected or SD unavailable; see lines above");
        return KUI_BENCH_FAILED;
    }
    struct kui_toc sessions[2];
    kui_disc_timing_reset();
    bool disc = kui_disc_prepare(sessions);
    if(bench_drive_failed()) return KUI_BENCH_FAILED;
    if(disc) kui_disc_timing_phase(NULL, true);   /* single-read capture policy */
    else kui_log("No readable disc; hash and SD benches will still run");
    /* Say so before a long run measures the wrong thing (see kui_bench_fad_note). */
    if(disc && (kui_options.sections & KUI_SEC_CAPTURE)) {
        const char *note = kui_bench_fad_note(sessions,
            kui_options.capture_fad ? kui_options.capture_fad : kui_options.optical_fad,
            kui_options.capture_audio);
        if(note) kui_log("BENCH WARNING: %s", note);
    }
    if(kui_cancelled()) return KUI_BENCH_STOPPED;
    /* No connect here: kui_bench opens the link itself once per swept
     * transport, so the SD benches and the link always agree. */
#if KUI_SCI2_STORAGE_GUI
    struct bench_worker worker={0}; /* DMA context is the first member. */
#else
    struct capture_dma worker={0};
#endif
    struct kui_bench_ops ops={
        .ctx=&worker,.read=disc?kui_disc_read_raw:NULL,.reconnect=reconnect,
        .cancelled=cancelled,.now_us=now_us,.log=kui_log,.set_ui=set_ui,.cpu_mark=cpu_mark,
        .read_probe=disc?kui_disc_read_probe:NULL,.capture_run=disc?capture_run:NULL,
        .crc16_kos=crc16_kos,
#ifdef KUI_EXPERIMENTAL_DMA
        .read_probe_dma=disc?kui_disc_read_probe_dma:NULL,
        .spin=spin,.spin_count=spin_count,.sleep_ms=sleep_ms,
#endif
        .read_begin=disc?capture_read_begin:NULL,.read_end=disc?capture_read_end:NULL
    };
#if KUI_SCI2_BOOT
    if(kui_options.sd_if[0]==KUI_STORAGE_IDE) ops.log=ide_log;
#endif
    enum kui_bench_result result = kui_bench(&ops, &kui_options);
#if KUI_SCI2_STORAGE_GUI
    const char *error=kui_storage_session_close(&worker.card);
    if(error) kui_log("BENCH card release failed: %s",error);
    if(error || worker.failed) result=KUI_BENCH_FAILED;
#else
    kui_sd_disconnect();
#endif
#if KUI_SCI2_BOOT
    if(kui_boot_storage_halted()) result=KUI_BENCH_FAILED;
    else kui_sd_set_params(kui_options.sd_if[0],true); /* Same target for the report. */
#else
    kui_sd_set_params(KUI_STORAGE_AUTO,true);
#endif
    /* Prints the OPTICAL capture subtimers (submit/poll/wait) for the bench
     * reads, the same breakdown a capture report shows. */
    if(disc) kui_disc_timing_report();
    return bench_drive_failed()?KUI_BENCH_FAILED:result;
}
