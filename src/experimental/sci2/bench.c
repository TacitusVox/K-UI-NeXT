/* SPDX-License-Identifier: GPL-3.0-only
 * K-UI SCI2 by TacitusVox. Standalone comparison on a spare card.
 * The legacy SCI/KOS adaptation handles the baseline and the final TXT save.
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

/* Bracket the short reads with the original controls in opposite orders.
 * Zero in the burst list selects K-UI's synchronous reference driver. */
static const unsigned patterns[] = {SEQUENTIAL, STEP, 2, 4, 5, 6, 8, 15, 16, MIXED, STEP, SEQUENTIAL};
static const unsigned caps[] = {0, 128, 30, 15, 14, 6};
enum { PHASES = sizeof patterns / sizeof patterns[0], PROFILES = sizeof caps / sizeof caps[0] };
_Static_assert(SCI2_CAPTURE_BYTES(15) <= 8192 && SCI2_CAPTURE_BYTES(16) > 8192,
               "CDDA wire segment limit");
_Static_assert(SCI2_WORKSPACE_BYTES(30) <= 32768 && SCI2_WORKSPACE_BYTES(14) <= 16384 &&
               SCI2_WORKSPACE_BYTES(6) <= 8192, "SCI2 reader memory budgets");

struct result {
    uint32_t elapsed, blocks, tail, retry, gap, bursts, dma_retries, end_cap;
    struct latency call, audio;
};
struct summary {
    uint64_t seq, step;
    uint32_t mix, retry, tail;
};
static struct summary totals[PROFILES];
static struct sci2_sh4 port;
static struct sci2_reader reader;
static _Alignas(32) uint8_t slots[SCI2_SLOT_BYTES(128) + 32];
/* Diagnostic storage only. This keeps verification and sorting out of the
 * measurement and gives each completed read its own destination. */
static timer_val_t stamp[VISITS * 2 + 1];
static _Alignas(32) uint32_t data[SAMPLE_BYTES / 4];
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

/* Completion intervals include the loop and clock read. Save raw TMU2
 * stamps while measuring. Convert them only after releasing the port. */
static const char *analyze(unsigned pattern, struct result *out) {
    static uint32_t intervals[VISITS], audio[VISITS];
    uint64_t begin = time_us(stamp[0]), last = begin;
    for (unsigned i = 0; i < calls(pattern); ++i) {
        struct request r = request_at(pattern, i);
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
        /* One 1 KiB delivery per cycle. A real audio buffer can absorb
         * variation, so a long cycle alone does not imply an underrun. */
        out->call = summarize(intervals, VISITS, AUDIO_BLOCKS * 512000000u / AUDIO_BYTES_S);
        out->audio = summarize(audio, VISITS, WINDOW_US);
    } else out->call = summarize(intervals, calls(pattern), WINDOW_US);
    return NULL;
}

static const char *measure(unsigned cap, unsigned pattern, struct result *out) {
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
    for (unsigned i = 0; !err && i < calls(pattern); ++i) {
        struct request r = request_at(pattern, i);
        uint8_t *dst = (uint8_t *)data + r.offset * 512u;
        if (cap) {
            if (media.read(media.ctx, first + r.offset, r.blocks, dst))
                err = explain(device.result);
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
        out->end_cap = sci2_burst_limit(&reader, &card);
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
    return err ? err : analyze(pattern, out);
}

static void capture(unsigned phase, unsigned profile, const struct result *r) {
    unsigned pattern = patterns[phase];
    struct summary *s = &totals[profile];
    if (pattern == SEQUENTIAL) s->seq += r->elapsed;
    if (pattern == STEP) s->step += r->elapsed;
    s->retry += r->retry;
    s->tail += r->tail;
    record("%u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u\r\n", phase + 1, caps[profile],
           pattern, calls(pattern), r->blocks, r->elapsed, kib_s(r->blocks, r->elapsed),
           r->call.min, r->call.p95, r->call.max, r->call.over, r->bursts, r->tail, r->retry, r->gap,
           r->dma_retries, r->end_cap);
    if (pattern == MIXED) {
        s->mix = kib_s(VISITS * GAME_BLOCKS, r->elapsed);
        record("Mix cap %u game_KiB/s %u audio_B/s %u audio_us min %u p95 %u max %u over3ms %u\r\n",
               caps[profile], s->mix, (unsigned)((uint64_t)VISITS * AUDIO_BLOCKS * 512000000u / r->elapsed),
               r->audio.min, r->audio.p95, r->audio.max, r->audio.over);
    }
}

static void summary(void) {
    line(4, "Cap    Seq    Step    Game   Hold   PIO-R");
    record("Summary. Rates in KiB/s. Hold = %% of SCI2 128 sequential rate.\r\n"
           "Cap Seq Step Mixed_game Hold_pct Planned_PIO Recovery_PIO\r\n");
    for (unsigned i = 0; i < PROFILES; ++i) {
        struct summary *s = &totals[i];
        unsigned seq = kib_s(SAMPLE_SECTORS * 2, s->seq);
        unsigned step = kib_s(SAMPLE_SECTORS * 2, s->step);
        unsigned hold = (unsigned)((totals[1].seq * 1000u + s->seq / 2) / s->seq);
        record("%u %u %u %u %u.%u %u %u\r\n", caps[i], seq, step, s->mix, hold / 10,
               hold % 10, s->tail, s->retry);
        line(5 + i, "%3u   %4u    %4u    %4u   %3u.%u%%  %4u", caps[i], seq, step, s->mix,
             hold / 10, hold % 10, s->retry);
    }
    line(11, "KiB/s. 0 = K-UI. Hold vs SCI2 cap 128.");
    line(12, "Game = data share of mixed read test.");
    line(13, "PIO-R = blocks reread via programmed I/O.");
    line(14, "All %u passes verified.", PHASES * PROFILES);
    record("All %u passes verified. Synthetic reads only.\r\n", PHASES * PROFILES);
}

static const char *run(void) {
    if (kui_storage_boot_transport(&boot_marker) != KUI_STORAGE_SCI)
        return "Boot the spare card via SCI";
    period = *(volatile uint32_t *)(uintptr_t)0xffd80020u + 1u;
    if (!period) return "Missing TMU2 period";
    line(2, "Mapping 1 MiB sample on SCI...");
    const char *err = find_sample();
    if (err) return err;
    line(2, "LBA %u   TMU2 %u Hz", first, period);
    record("Sample LBA %u, TMU2 %u Hz, stock clock, CRC16 on\r\n"
           "Cap 0 = synchronous K-UI. SCI2 workspace = reader state + two slots.\r\n"
           "Separate card %u B, port %u B. Excludes stack, output and diagnostics.\r\n"
           "Cap_blocks Slot_bytes Workspace_bytes Fits_8192_wire\r\n",
           first, period, (unsigned)sizeof(struct sci2_card), (unsigned)sizeof port);
    for (unsigned i = 1; i < PROFILES; ++i)
        record("%u %u %u %s\r\n", caps[i], SCI2_CAPTURE_BYTES(caps[i]),
               (unsigned)SCI2_WORKSPACE_BYTES(caps[i]), SCI2_CAPTURE_BYTES(caps[i]) <= 8192 ? "yes" : "no");
    record("Req in 512 B blocks. 2048 sequential, 64 scattered, 2..16 short.\r\n"
           "Req 0 = 128 cycles of 12 game + 2 audio blocks, separate regions.\r\n"
           "Latency us per call, over counts >3000 us. Req 0 uses cycle latency and\r\n"
           "counts cycles longer than 1024 B at 176400 B/s. No audio playback.\r\n"
           "Tail and recovery are PIO blocks. Gap in bytes. Bursts count SCI2 DMA starts.\r\n"
           "DMA_retry counts two-block retries inside Bursts. EndCap = final burst limit.\r\n"
           "Phase Cap Req Calls Blocks Time_us KiB/s Min P95 Max Over Bursts Tail Recovery Gap DMA_retry EndCap\r\n");
    for (unsigned phase = 0; phase < PHASES; ++phase) {
        for (unsigned j = 0; j < PROFILES; ++j) {
            unsigned i = phase & 1u ? PROFILES - 1 - j : j;
            struct result r = {0};
            line(3, "Pass %u/%u   %s   Cap %u", phase * PROFILES + j + 1, PHASES * PROFILES,
                 i ? "SCI2" : "K-UI", caps[i]);
            err = measure(caps[i], patterns[phase], &r);
            if (err) {
                record("Stopped phase %u cap %u req %u after %u blocks. Tail %u recovery %u gap %u DMA_retry %u\r\n",
                       phase + 1, caps[i], patterns[phase], r.blocks, r.tail, r.retry, r.gap, r.dma_retries);
                return err;
            }
            capture(phase, i, &r);
            if (used >= sizeof report) return "Report too long";
        }
    }
    summary();
    return NULL;
}

int main(void) {
    vid_set_mode(DM_640x480, PM_RGB565);
    vid_clear(0, 0, 0);
    line(0, "K-UI SCI2   %s   Gap test", SCI2_BUILD);
    record("K-UI SCI2 adaptive gap test %s\r\n", SCI2_BUILD);
    line(1, "Automatic TXT   Keep power on until Saved");
    const char *err = run();
    if (err) {
        line(14, "STOP  %s", err);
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
