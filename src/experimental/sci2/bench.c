/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by Michael Goers (TacitusVox)
 * Standalone comparison on a spare card.
 * The existing SCI/KOS adapter handles the baseline and all file management.
 */
#include <kos.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include "kui/storage_policy.h"
#include "kui/clock_platform.h"
#include "sci_sd_storage.h"
#include "save.h"
#include "sci_sd_bus.h"
#include "media.h"
#include "plan.h"
#include "sh4.h"

KOS_INIT_FLAGS(INIT_IRQ | INIT_NO_DCLOAD | INIT_QUIET);
static volatile struct kui_storage_boot_marker boot_marker = KUI_STORAGE_BOOT_INITIALIZER;

#ifdef SCI2_WRITE_TEST
#include "write_bench.h"
#else
enum reader_mode { KUI, BURSTS, STREAM };
struct trial {
    enum reader_mode mode;
    unsigned pattern, batch;
    const char *name;
};

/* Read identical LBA ranges in both orders. Compare the same 15-block
 * slots with CMD18 reopened for every arm and kept open where possible. */
static const struct trial trials[] = {
    {KUI,    MIXED,       1, "KUI-1"},
    {BURSTS, MIXED,       1, "Burst-1"},
    {BURSTS, MIXED,       2, "Burst-2"},
    {BURSTS, MIXED,       4, "Burst-4"},
    {BURSTS, SEQUENTIAL,  1, "Burst-S"},
    {BURSTS, STEP,        1, "Burst-R"},
    {STREAM, SEQUENTIAL,  1, "Open-S"},
    {STREAM, STEP,        1, "Open-R"},
    {STREAM, MIXED,       2, "Open-2"},
    {STREAM, MIXED,       4, "Open-4"}
};
enum { TRIALS = sizeof trials / sizeof trials[0], CAP = 15 };
_Static_assert(SCI2_CAPTURE_BYTES(CAP) <= 8192, "CDDA wire segment limit");
_Static_assert(SCI2_WORKSPACE_BYTES(CAP) + AUDIO_FIFO_BYTES +
               sizeof(struct sci2_card) + sizeof(struct sci2_sh4) <= 32768,
               "Reader and modeled FIFO must fit the ring budget");

struct result {
    uint32_t elapsed, blocks, tail, retry, gap, bursts, dma_retries, end_cap;
    uint32_t commands, arms, restarts, spacing, reserve;
    struct latency call, audio;
};
static struct candidate results[TRIALS];
static struct sci2_reader reader;
static _Alignas(32) uint8_t slots[SCI2_SLOT_BYTES(CAP) + 32];
/* Diagnostic storage only. This keeps verification and sorting out of the
 * measurement and gives each completed read its own destination. */
static timer_val_t stamp[VISITS * 2 + 1];
static _Alignas(32) uint32_t data[SAMPLE_BYTES / 4];
#endif
static struct sci2_sh4 port;
static uint32_t period, first;
static uint64_t capacity;
static bool quarantined;
static char report[SCI2_REPORT_BYTES];
static size_t used;

static void record(const char *fmt, ...) {
    if (used >= sizeof report) return;
    va_list args;
    va_start(args, fmt);
    int n = vsnprintf(report + used, sizeof report - used, fmt, args);
    va_end(args);
    if (n < 0 || (size_t)n >= sizeof report - used) used = sizeof report;
    else used += (size_t)n;
}

static void line(unsigned row, const char *fmt, ...) {
    char text[49];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof text, fmt, args);
    va_end(args);
    size_t len = strlen(text);
    memset(text + len, ' ', 48 - len);
    text[48] = 0;
    bfont_draw_str(vram_s + (24 + row * 24) * 640 + 32, 640, true, text);
}

/* KOS uses a nominal 80 ns per tick. Scale the raw TMU2 count by the
 * actual one-second reload period, including across second boundaries. */
static timer_val_t clock_sample(void) {
    __asm__ volatile("" ::: "memory");
    timer_val_t t = __dreamcast_get_ticks();
    __asm__ volatile("" ::: "memory");
    return t;
}

static uint64_t time_us(timer_val_t t) {
    return (uint64_t)t.secs * 1000000 + (uint64_t)t.ticks * 1000000 / period;
}

static uint32_t reference_ticks(void *ctx) {
    (void)ctx;
    return (uint32_t)(timer_us_gettime64() * 25u / 2u);
}

static void release(void *ctx) {
    (void)ctx;
    irq_mask_t mask = irq_disable();
    kui_sci_sd_release();
    irq_restore(mask);
}

static const char *open_reference(struct kui_loader_sd *card) {
    irq_mask_t mask = irq_disable();
    enum kui_loader_sd_result rc = kui_sci_sd_acquire();
    irq_restore(mask);
    if (rc != KUI_LOADER_SD_OK) return "Cannot claim reference SCI";
    struct kui_loader_sd_bus bus = *kui_sci_sd_bus();
    bus.ticks = reference_ticks;
    bus.end = release;
    rc = kui_loader_sd_init_bus(card, &bus);
    if (rc == KUI_LOADER_SD_OK && kui_sci_sd_healthy()) return NULL;
    release(NULL);
    return rc == KUI_LOADER_SD_OK ? "Reference bus" : kui_loader_sd_result_name(rc);
}

static void close_reference(struct kui_loader_sd *card) {
    if (card->ready) kui_loader_sd_shutdown(card);
    else release(NULL);
}

static uint64_t blocks(void *ctx) {
    return ((struct kui_loader_sd *)ctx)->blocks;
}

static int reference_read(void *ctx, uint32_t lba, size_t n, uint8_t *out) {
    while (n) {
        uint32_t run = n > KUI_LOADER_SD_MAX_READ_BLOCKS ? KUI_LOADER_SD_MAX_READ_BLOCKS : n;
        enum kui_loader_sd_result rc = run == 1 ? kui_loader_sd_read(ctx, lba, 1, out)
            : kui_loader_sd_read_multi(ctx, lba, run, out);
        if (rc != KUI_LOADER_SD_OK || !kui_sci_sd_healthy()) return -1;
        lba += run;
        out += run * 512u;
        n -= run;
    }
    return 0;
}

static int reference_write(void *ctx, uint32_t lba, size_t n, const uint8_t *src) {
    if (!n || n > UINT32_MAX / 512u) return -1;
    return kui_sci_sd_write(ctx, lba, (uint32_t)n, src) == KUI_LOADER_SD_OK &&
           kui_sci_sd_healthy() ? 0 : -1;
}

static int reference_sync(void *ctx) {
    return kui_sci_sd_sync(ctx) == KUI_LOADER_SD_OK && kui_sci_sd_healthy() ? 0 : -1;
}

/* Acquire a fresh reference lease only after the measurements. A quarantined
 * port can still own DMA memory, so no other driver may try to reclaim it. */
static const char *save_report(char path[SCI2_PATH_BYTES]) {
    if (quarantined || port.poisoned || port.active) return "SCI quarantined";
    if (!capacity || kui_storage_boot_transport(&boot_marker) != KUI_STORAGE_SCI)
        return "SCI card unavailable";
    if (used >= sizeof report) return "Report too long";

    struct kui_loader_sd card;
    const char *err = open_reference(&card);
    if (err) return err;
    struct kui_media_ops media = {.ctx = &card, .blocks = blocks, .read = reference_read,
                                  .write = reference_write, .sync = reference_sync};
    if (card.blocks != capacity) err = "Card capacity changed";
    if (!err && first) {
        uint32_t mapped;
        if (sci2_sample_lba(&media, &mapped) || mapped != first)
            err = "Cannot confirm sample";
    }
    if (!err) {
        kui_clock_start(NULL);
        err = sci2_save(&media, report, path);
    }
    close_reference(&card);
    return err;
}

static const char *find_sample(void) {
    struct kui_loader_sd card;
    const char *err = open_reference(&card);
    if (err) return err;
    struct kui_media_ops media = {.ctx = &card, .blocks = blocks, .read = reference_read};
    capacity = card.blocks;
    err = sci2_sample_lba(&media, &first);
#ifdef SCI2_WRITE_TEST
    /* A known sample on the spare card is required before ANY mutation. */
    static _Alignas(32) uint32_t words[8192];
    for (unsigned i = 0; !err && i < SAMPLE_SECTORS; i += 64) {
        if (reference_read(&card, first + i, 64, (uint8_t *)words)) {
            err = "Cannot read test sample";
            break;
        }
        for (unsigned j = 0; j < 8192; ++j) {
            if (words[j] != (i * 128u + j + 1u) * UINT32_C(0x9e3779b1)) {
                err = "Wrong test sample";
                break;
            }
        }
    }
#endif
    close_reference(&card);
    return err;
}

static const char *explain(enum sci2_result rc) {
    static const char *const name[] = {
        "OK", "busy", "I/O", "timeout", "short DMA", "CRC16/CRC7",
        "data token", "invalid argument", "LBA range", "card response",
        "protocol", "bus quarantined"
    };
    return name[rc];
}

#ifdef SCI2_WRITE_TEST
/* Every writer and verifier gets a fresh port. Keep DMA storage alive
 * even if a failed transfer requires a hardware reset. */
static struct kui_loader_sd ref;
static struct kui_sci_sd_stats before;
static struct sci2_card card;
static struct sci2_writer writer;
static struct sci2_media device;
static enum tx_mode mode;

/* Read raw TMU2 ticks only in the two diagnostic passes. A single
 * ready wait fits comfortably within the 32-bit wrapping interval. */
static uint32_t tx_ticks(void) {
    timer_val_t t = clock_sample();
    return (uint32_t)t.secs * period + (uint32_t)t.ticks;
}

static uint32_t ticks_to_us(uint64_t ticks) {
    return (uint32_t)((ticks * 1000000u + period / 2u) / period);
}

static const char *open_tx(enum tx_mode which, struct kui_media_ops *media) {
    mode = which;
    if (mode == TX_REFERENCE) {
        const char *err = open_reference(&ref);
        if (err) return err;
        *media = (struct kui_media_ops){&ref, blocks, reference_read, reference_write, reference_sync};
        kui_sci_sd_stats_get(&before);
        return NULL;
    }
    struct sci2_io io;
    if (!sci2_sh4_open(&port, &io)) return sci2_sh4_fault(&port);
    enum sci2_result rc = sci2_card_init(&card, &io);
    if (rc != SCI2_OK) {
        if (!sci2_sh4_close(&port)) return sci2_sh4_fault(&port);
        return explain(rc);
    }
    port.reuse_tx = true;
    port.stage_tx = tx_stage(mode);
    writer = (struct sci2_writer){
        .frame = sci2_sh4_tx_frame, .prepare = sci2_sh4_tx_prepare,
        .finish = sci2_sh4_tx_finish, .pipeline = true,
        .poll = sci2_sh4_tx_poll, .ticks = tx_profile(mode) ? tx_ticks : NULL,
        .slow_threshold = period / 1000u + (period % 1000u != 0)
    };
    device = (struct sci2_media){.card = &card, .writer = &writer};
    *media = sci2_read_write(&device);
    return NULL;
}

static const char *close_tx(struct tx_counts *out) {
    if (mode == TX_REFERENCE) {
        struct kui_sci_sd_stats after;
        kui_sci_sd_stats_get(&after);
        out->blocks = after.tx_blocks - before.tx_blocks;
        bool ok = kui_sci_sd_healthy() && ref.ready && after.failures == before.failures;
        close_reference(&ref);
        return ok ? NULL : "Reference SCI failure";
    }
    out->blocks = writer.blocks;
    out->busy_bytes = writer.busy_bytes;
    out->staged_frames = port.staged_frames;
    out->poll_calls = writer.poll_calls;
    out->ready_us = ticks_to_us(writer.ready_ticks);
    out->max_ready_us = ticks_to_us(writer.max_ready_ticks);
    out->ready_calls = writer.ready_calls;
    out->slow_us = ticks_to_us(writer.slow_ticks);
    out->slow_calls = writer.slow_calls;
    if (!sci2_sh4_close(&port)) return sci2_sh4_fault(&port);
    if (device.result != SCI2_OK) return explain(device.result);
    if (card.poisoned || !card.ready || card.active) return "SCI2 state after TX";
    return NULL;
}

static uint64_t now_us(void) {
    return time_us(clock_sample());
}

static const char *run_test(void) {
    kui_clock_start(NULL);
    const struct tx_bench ops = {open_tx, close_tx, now_us, line, record};
    record("Sample LBA %u, TMU2 %u Hz. Stock clock. CRC16 on. Writer %u bytes.\r\n",
           first, period, (unsigned)sizeof writer);
    line(14, "147 blocks = ripper   256 blocks = 128 KiB");
    line(13, "13-14 rematch     15-16 ready wait timing");
    return sci2_write_bench(&ops, first, capacity, &quarantined);
}

#else

/* Completion intervals include the loop and clock read. Save raw TMU2
 * stamps while measuring. Convert them only after releasing the port. */
static const char *analyze(const struct trial *t, struct result *out) {
    unsigned pattern = t->pattern;
    unsigned count = batch_calls(pattern, t->batch);
    static uint32_t intervals[VISITS], audio[VISITS];
    uint64_t begin = time_us(stamp[0]), last = begin;
    for (unsigned i = 0; i < count; ++i) {
        struct request r = batch_request(pattern, t->batch, i);
        uint64_t now = time_us(stamp[i + 1]);
        /* Even an unframed block needs 327.68 us at the stock SCI clock. */
        if (now <= last || now - last < r.blocks * 8192u / 25u || now - begin > UINT32_MAX)
            return "Check TMU2 timing";
        if (pattern != MIXED) intervals[i] = (uint32_t)(now - last);
        else if (i & 1u) {
            audio[i / 2] = (uint32_t)(now - last);
            intervals[i / 2] = (uint32_t)(now - time_us(stamp[i - 1]));
        }
        last = now;
        /* Short reads leave holes in the fixture. Verify every requested
         * word against its absolute sample offset, including both streams. */
        unsigned start = r.offset * 128u;
        for (unsigned j = start; j < start + r.blocks * 128u; ++j) {
            if (data[j] != (j + 1u) * UINT32_C(0x9e3779b1)) {
                record("Mismatch request %u byte %u\r\n", i + 1, j * 4u);
                return "Fixture mismatch";
            }
        }
    }
    out->elapsed = (uint32_t)(last - begin);
    if (pattern == MIXED) {
        unsigned budget = (unsigned)((uint64_t)t->batch * AUDIO_BLOCKS * 512000000u / AUDIO_BYTES_S);
        out->reserve = reserve_bytes(intervals, count / 2, t->batch);
        out->call = summarize(intervals, count / 2, budget);
        out->audio = summarize(audio, count / 2, WINDOW_US);
    } else out->call = summarize(intervals, count, WINDOW_US);
    return NULL;
}

static const char *measure(const struct trial *t, struct result *out) {
    unsigned cap = t->mode == KUI ? 0 : CAP;
    unsigned pattern = t->pattern;
    unsigned count = batch_calls(pattern, t->batch);
    if (!count || count > VISITS * 2) return "Invalid schedule";
    struct kui_loader_sd ref;
    struct sci2_card card = {0};
    struct kui_sci_sd_stats before, after;
    struct sci2_io io;
    struct sci2_media device = {.reader = &reader, .card = &card};
    struct kui_media_ops media = sci2_read_only(&device);
    const char *err = NULL;
    memset(data, 0, sizeof data);
    if (cap) {
        if (!sci2_prepare(&reader, slots, SCI2_SLOT_BYTES(cap), cap)) return "Slot layout";
        memset(slots + SCI2_SLOT_BYTES(cap), 0xa5, 32);
        if (!sci2_sh4_open(&port, &io)) return sci2_sh4_fault(&port);
        enum sci2_result rc = sci2_card_init(&card, &io);
        if (rc != SCI2_OK) err = explain(rc);
        else if (card.blocks != capacity) err = "Card capacity changed";
    } else {
        err = open_reference(&ref);
        if (err) return err;
        if (ref.blocks != capacity) err = "Card capacity changed";
        kui_sci_sd_stats_get(&before);
    }

    stamp[0] = clock_sample();
    for (unsigned i = 0; !err && i < count; ++i) {
        struct request r = batch_request(pattern, t->batch, i);
        uint8_t *dst = (uint8_t *)data + r.offset * 512u;
        if (cap) {
            enum sci2_result rc = t->mode == STREAM
                ? sci2_read_stream(&reader, &card, first + r.offset, r.blocks, dst)
                : sci2_read(&reader, &card, first + r.offset, r.blocks, dst);
            if (rc != SCI2_OK) err = explain(rc);
            out->tail += reader.tail_blocks;
            out->retry += reader.pio_blocks - reader.tail_blocks;
            out->bursts += reader.bursts;
            out->dma_retries += reader.dma_retries;
            if (reader.max_gap > out->gap) out->gap = reader.max_gap;
        } else if (reference_read(&ref, first + r.offset, r.blocks, dst)) {
            err = "Reference read or CRC";
        }
        stamp[i + 1] = clock_sample();
        if (err) record("Failed request %u offset %u blocks %u\r\n", i + 1, r.offset, r.blocks);
        else out->blocks += r.blocks;
    }

    if (cap) {
        /* Snapshot before the out-of-band card map check. */
        out->end_cap = sci2_burst_limit(&reader, &card);
        out->commands = card.commands;
        out->arms = card.stream_arms;
        out->restarts = card.stream_restarts;
        out->spacing = card.stream_gap;
        if (!err) {
            uint32_t mapped;
            err = sci2_sample_lba(&media, &mapped);
            if (!err && mapped != first) err = "SCI2 sample LBA mismatch";
        }
        quarantined = card.poisoned;
        if (!sci2_sh4_close(&port)) {
            quarantined = true;
            err = sci2_sh4_fault(&port);
        }
        if (!err && quarantined) err = "SCI quarantined";
        if (!err) {
            for (unsigned i = 0; i < 32; ++i)
                if (slots[SCI2_SLOT_BYTES(cap) + i] != 0xa5) return "Slot boundary";
        }
    } else {
        kui_sci_sd_stats_get(&after);
        close_reference(&ref);
        if (!err && (after.rx_blocks - before.rx_blocks != out->blocks ||
                     after.tx_blocks != before.tx_blocks || after.failures != before.failures))
            err = "Reference DMA incomplete";
    }
    return err ? err : analyze(t, out);
}

static bool eligible(const struct trial *t, const struct result *r) {
    if (t->mode == KUI || t->pattern != MIXED || r->retry) return false;
    if (t->mode == STREAM && (!r->arms || r->restarts || r->spacing == UINT8_MAX))
        return false;
    return fits_audio(r->elapsed, r->reserve);
}

static const char *pass(unsigned number, unsigned index, bool confirm) {
    const struct trial *t = &trials[index];
    struct result r = {0};
    line(3, "%s %u   %s", confirm ? "Confirmation" : "Pass", number, t->name);
    const char *err = measure(t, &r);
    if (err) {
        record("Stopped pass %u %s after %u blocks. Gap %u arms %u restarts %u\r\n",
               number, t->name, r.blocks, r.gap, r.arms, r.restarts);
        return err;
    }
    uint32_t rate = kib_s(r.blocks, r.elapsed);
    record("%u %s %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\r\n",
           number, t->name, batch_calls(t->pattern, t->batch), r.blocks, r.elapsed,
           rate, r.call.min, r.call.p95, r.call.max, r.call.over, r.bursts, r.tail,
           r.retry, r.gap, r.dma_retries, r.end_cap, r.commands, r.arms, r.restarts,
           r.spacing, r.reserve);

    if (t->pattern == MIXED) {
        uint32_t game = kib_s(VISITS * GAME_BLOCKS, r.elapsed);
        uint32_t audio = (uint32_t)((uint64_t)VISITS * AUDIO_BLOCKS * 512000000u / r.elapsed);
        record("Mix %s game_KiB/s %u audio_B/s %u audio_us min %u p95 %u max %u "
               "over3ms %u rate_and_fifo %s eligible %s\r\n",
               t->name, game, audio, r.audio.min, r.audio.p95, r.audio.max, r.audio.over,
               fits_audio(r.elapsed, r.reserve) ? "yes" : "no", eligible(t, &r) ? "yes" : "no");
        if (confirm) {
            line(15, "%s %s   Audio %u B/s", t->name, eligible(t, &r) ? "confirmed" : "missed", audio);
            record("Confirmation %s %s\r\n", t->name, eligible(t, &r) ? "met target" : "missed target");
        } else {
            score_pass(&results[index], r.elapsed, eligible(t, &r));
            line(5 + index, "%-8s %4u   %4u   %6u    %5u", t->name, rate, game, audio, r.reserve);
        }
    } else {
        line(5 + index, "%-8s %4u", t->name, rate);
    }
    return used >= sizeof report ? "Report too long" : NULL;
}

static const char *run_test(void) {
    const char *err;
    line(2, "Cap 15   Total and game in KiB/s");
    line(4, "Mode     Total  Game  Audio B/s  Need B");
    record("Sample LBA %u, TMU2 %u Hz, stock clock, CRC16 on\r\n"
           "SCI2 cap %u, slots 2 x %u B, reader with slots %u B, card %u B, port %u B.\r\n"
           "Output and diagnostics separate. FIFO %u B modeled. No audio playing.\r\n"
           "KUI = reference. Burst reopens CMD18. Open continues it where possible.\r\n"
           "S = 1 MiB linear, R = 32 x 32 KiB scattered. Digits = audio KiB per batch.\r\n"
           "Mixed = 768 KiB game and 128 KiB audio. Each cycle reads game then audio.\r\n"
           "Timing us per call or mixed cycle. Over counts >3 ms or mixed cycles above\r\n"
           "batch duration at 176400 B/s. Need = peak audio deficit in bytes.\r\n"
           "Arms = exact DMA starts. Restart = framing changes. Spacing 0 untrained, 255 off.\r\n"
           "Cmd counts SCI2 CMD17/18. Tail, Recovery are PIO blocks. Gap in bytes.\r\n"
           "Pass Mode Calls Blocks Time_us KiB/s Min P95 Max Over Bursts Tail Recovery "
           "Gap DMA_retry EndCap Cmd Arms Restart Spacing Need\r\n",
           first, period, CAP, SCI2_CAPTURE_BYTES(CAP), (unsigned)SCI2_WORKSPACE_BYTES(CAP),
           (unsigned)sizeof(struct sci2_card), (unsigned)sizeof port, AUDIO_FIFO_BYTES);
    for (unsigned i = 0; i < 2 * TRIALS; ++i) {
        unsigned index = i < TRIALS ? i : 2 * TRIALS - 1 - i;
        err = pass(i + 1, index, false);
        if (err) return err;
    }
    unsigned best = choose_batch(results, TRIALS);
    if (best == TRIALS) {
        line(15, "No SCI2 mix qualified in both rounds.");
        record("No SCI2 mix qualified in both rounds.\r\n");
    } else {
        record("Selected %s, slower of two passes %u us. Repeating on a fresh lease.\r\n",
               trials[best].name, results[best].worst_us);
        err = pass(2 * TRIALS + 1, best, true);
        if (err) return err;
    }
    unsigned done = 2 * TRIALS + (best != TRIALS);
    line(3, "Data verified on %u passes. Last round shown.", done);
    record("Data verified on all %u passes. Synthetic reads only.\r\n", done);
    return NULL;
}

#endif

static const char *run(void) {
    if (kui_storage_boot_transport(&boot_marker) != KUI_STORAGE_SCI)
        return "Boot the spare card via SCI";
    period = *(volatile uint32_t *)(uintptr_t)0xffd80020u + 1u;
    if (!period) return "Missing TMU2 period";
    line(2, "Mapping 1 MiB sample on SCI...");
    const char *err = find_sample();
    if (err) {
#ifdef SCI2_WRITE_TEST
        quarantined = true;
#endif
        return err;
    }
    return run_test();
}

int main(void) {
    vid_set_mode(DM_640x480, PM_RGB565);
    vid_clear(0, 0, 0);
#ifdef SCI2_WRITE_TEST
    line(0, "K-UI SCI2   %s   Poll alignment", SCI2_BUILD);
    record("K-UI SCI2 Poll alignment %s\r\n", SCI2_BUILD);
#else
    line(0, "K-UI SCI2   %s   Stream test", SCI2_BUILD);
    record("K-UI SCI2 stream and batch test %s\r\n", SCI2_BUILD);
#endif
    line(1, "Automatic TXT   Keep power on until Saved");
    const char *err = run();
    if (err) {
        line(15, "STOP  %s", err);
        record("STOP  %s\r\n", err);
    }
    line(16, "Saving TXT... Keep power on.");
    char path[SCI2_PATH_BYTES];
    const char *save_error = save_report(path);
    if (save_error) line(16, "No TXT  %s", save_error);
    else line(16, "Saved  %s", path + 2);
    line(17, "Power off before removing the card.");
    for (;;) thd_sleep(1000);
}
