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
#include "sample.h"
#include "sh4.h"

KOS_INIT_FLAGS(INIT_IRQ | INIT_NO_DCLOAD | INIT_QUIET);
static volatile struct kui_storage_boot_marker boot_marker = KUI_STORAGE_BOOT_INITIALIZER;

enum { LONG_PAIRS = 4, PAIRS = LONG_PAIRS + 2, TARGET = 1450 };
static struct sci2_sh4 port;
static struct sci2_reader reader;
static _Alignas(32) uint32_t data[SAMPLE_BYTES / 4];
static uint32_t period, first, max_gap, fallback;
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
static uint64_t now_us(void) {
    __asm__ volatile("" ::: "memory");
    timer_val_t t = __dreamcast_get_ticks();
    __asm__ volatile("" ::: "memory");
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

/* 1 MiB sequential, or 32 separate 32 KiB reads in the same non-linear
 * order for both readers. Each writes the sample at its original offset. */
static const char *measure(bool candidate, bool scattered, uint32_t *time_us) {
    struct kui_loader_sd ref;
    struct sci2_card card = {0};
    struct kui_sci_sd_stats before, after;
    struct sci2_io io;
    struct sci2_media device = {.reader = &reader, .card = &card};
    struct kui_media_ops media = sci2_read_only(&device);
    const char *err = NULL;
    memset(data, 0, sizeof data);
    if (candidate) {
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

    uint32_t count = scattered ? 64u : SAMPLE_SECTORS;
    uint64_t start = now_us();
    for (uint32_t i = 0; !err && i < SAMPLE_SECTORS / count; ++i) {
        uint32_t offset = ((i * 13u) * count) % SAMPLE_SECTORS;
        uint8_t *out = (uint8_t *)data + offset * 512u;
        if (candidate) {
            if (media.read(media.ctx, first + offset, count, out))
                err = explain(device.result);
            fallback += reader.pio_blocks;
            if (reader.max_gap > max_gap) max_gap = reader.max_gap;
        } else if (reference_read(&ref, first + offset, count, out)) {
            err = "Reference read or CRC";
        }
    }
    uint64_t elapsed = now_us() - start;

    if (candidate) {
        /* Prove the card returns to command mode. Read the file map through
         * SCI2 itself after each timed pass, outside the throughput total. */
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
    } else {
        kui_sci_sd_stats_get(&after);
        close_reference(&ref);
        if (!err && (after.rx_blocks - before.rx_blocks != SAMPLE_SECTORS ||
                     after.tx_blocks != before.tx_blocks || after.failures != before.failures))
            err = "Reference DMA incomplete";
    }
    if (err) return err;
    for (unsigned i = 0; i < SAMPLE_BYTES / 4; ++i) {
        if (data[i] != (i + 1u) * UINT32_C(0x9e3779b1)) {
            line(13, "First mismatch at byte %u", i * 4u);
            record("First mismatch at byte %u\r\n", i * 4u);
            return "Fixture mismatch";
        }
    }
    /* Reject impossible results even if the fixture matches. */
    if (elapsed < 671088 || elapsed > UINT32_MAX) return "Check TMU2 timing";
    *time_us = (uint32_t)elapsed;
    return NULL;
}

static const char *run(void) {
    if (kui_storage_boot_transport(&boot_marker) != KUI_STORAGE_SCI)
        return "Boot the spare card via SCI";
    period = *(volatile uint32_t *)(uintptr_t)0xffd80020u + 1u;
    if (!period) return "Missing TMU2 period";
    sci2_prepare(&reader);
    line(2, "Mapping 1 MiB sample on SCI...");
    const char *err = find_sample();
    if (err) return err;
    line(2, "LBA %u   TMU2 %u Hz", first, period);
    line(3, "          K-UI     SCI2   SCI2 us    First");
    record("Sample LBA %u, TMU2 %u Hz, CRC16 on, stock clock\r\n"
           "1 MiB per verified pass. 32KiB step visits 32 chunks in strides of 13.\r\n"
           "Pair  Pattern     Reader  Time_us     KiB/s\r\n", first, period);
    bool reached = true;
    for (unsigned pair = 0; pair < PAIRS; ++pair) {
        uint32_t us[2] = {0};
        bool scattered = pair >= LONG_PAIRS;
        for (unsigned pass = 0; pass < 2; ++pass) {
            unsigned which = (pair + pass) & 1u;
            line(11, "Pair %u/%u  Reading via %s...", pair + 1, PAIRS,
                 which ? "SCI2" : "K-UI");
            err = measure(which, scattered, &us[which]);
            if (err) {
                record("Stopped at pair %u, %s, %s\r\n", pair + 1,
                       scattered ? "32 KiB scattered" : "1 MiB sequential",
                       which ? "SCI2" : "K-UI");
                return err;
            }
            record("%4u  %-10s  %s  %9u  %8u\r\n", pair + 1,
                   scattered ? "32KiB step" : "1MiB seq", which ? "SCI2" : "K-UI",
                   us[which], 1024000000u / us[which]);
        }
        uint32_t base = 1024000000u / us[0], rate = 1024000000u / us[1];
        line(4 + pair, "%s %u   %5u    %5u   %7u    %s",
             scattered ? "32K " : "1MiB", pair + 1, base, rate, us[1],
             (pair & 1u) ? "SCI2" : "K-UI");
        if (!scattered && (rate < TARGET || us[1] >= us[0])) reached = false;
    }
    line(11, "12 passes verified. Max fill gap %u bytes", max_gap);
    line(12, "Timed PIO blocks %u   Target %u KiB/s", fallback, TARGET);
    const char *result = reached && !fallback ? "PASS  4/4 sequential wins at target"
                                              : "Verified data. Speed target unproven.";
    line(14, "%s", result);
    record("12 passes verified. %s\r\n", result);
    return NULL;
}

int main(void) {
    vid_set_mode(DM_640x480, PM_RGB565);
    vid_clear(0, 0, 0);
    line(0, "K-UI   SCI2   %s   Auto TXT", SCI2_BUILD);
    record("K-UI SCI2 benchmark %s   Target %u KiB/s\r\n", SCI2_BUILD, TARGET);
    line(1, "Stock clock   CRC16 on   Rates in KiB/s");
    const char *err = run();
    if (err) {
        line(12, "SCI2 bursts %u   Max gap %u", reader.bursts, reader.max_gap);
        line(14, "STOP  %s", err);
        record("STOP  %s\r\nSCI2 bursts in last request %u\r\n", err, reader.bursts);
    }
    record("Timed SCI2 PIO blocks %u, max fill gap %u bytes\r\n", fallback, max_gap);
    line(16, "Saving TXT... Keep power on.");
    char path[SCI2_PATH_BYTES];
    const char *save_error = save_report(path);
    if (save_error) line(16, "No TXT  %s", save_error);
    else line(16, "Saved  %s", path + 2);
    line(17, "Power off before removing the card.");
    for (;;) thd_sleep(1000);
}
