/* SPDX-License-Identifier: GPL-3.0-only */
/* Found as the measuring program found the starter on 25 December 2026:
 * the table of contents, the volume's first page, the root folder, the name.
 * One thread uses the drive at a time: main() in the disc program, the I/O
 * worker in the tools program. */
#include "disc_pack.h"
#include "platform.h"
#include "../bootmeasure/boot_measure.h"
#include <kos/timer.h>
#include <inttypes.h>
#include <stdlib.h>

static bool read_sectors(void *ctx, uint32_t fad, unsigned sectors, void *out) {
    (void)ctx;
    return kui_disc_measure_read(fad, sectors, out);
}
static bool read_pack(void *ctx, unsigned copy, uint32_t sector, unsigned sectors, void *out) {
    const struct kui_disc_place *place = ctx;
    if(copy > 1u || (uint64_t)(sector + sectors) * KUI_PACK_SECTOR > place->bytes) return false;
    return kui_disc_measure_read(place->fad[copy] + sector, sectors, out);
}
/* After a command that could not be ended the drive may still write into
 * the buffer it was given: that memory is not used again. */
static void give_back(void *buffer) { if(!kui_disc_reset_required()) free(buffer); }

/* A drive that has read says that it is playing, and the next readiness is
 * then refused for a CD (disc.c, "CD is not ready": the console, 26 December
 * 2026). One stopped first gets ready again. */
static bool at_work;

void kui_boot_disc_stop(void) {
    at_work = false;
    if(!kui_disc_reset_required()) (void)kui_disc_stop();
}

const char *kui_boot_disc_ready(struct kui_disc_place *place, kui_cancel_fn cancelled) {
    static struct kui_toc sessions[2];
    bool cd = false;
    *place = (struct kui_disc_place){0};
    if(kui_disc_reset_required()) return "the drive does not answer";
    if(at_work) kui_boot_disc_stop();
    at_work = true;
    switch(kui_disc_prepare_launch(sessions, &cd, cancelled)) {
        case KUI_DISC_LAUNCH_PREPARED: break;
        case KUI_DISC_LAUNCH_OPEN: return "the lid is open";
        case KUI_DISC_LAUNCH_NO_DISC: return "no disc in the drive";
        case KUI_DISC_LAUNCH_CANCELLED: return "Stopped";
        default: return "the drive did not get ready";
    }
    if(!cd) return "this is not a CD";
    for(unsigned i = 0; i < sessions[0].count; i++)
        if(sessions[0].tracks[i].control & 4u) place->track = sessions[0].tracks[i].start;
    if(!place->track) return "no data on it";
    return kui_disc_measure_begin() ? NULL : "its sectors were refused";
}

const char *kui_boot_disc_pack(struct kui_disc_place *place, struct kui_pack *pack) {
    static const char *const names[2] = {"KUIPAD1.BIN", "KUIPAD2.BIN"};
    uint8_t *work = aligned_alloc(32u, KUI_MEASURE_STAGE_BYTES);
    if(!work) return "not enough memory";
    const char *problem = NULL;
    uint32_t bytes[2];
    for(unsigned i = 0; i < 2 && !problem; i++)
        problem = kui_measure_find_file(read_sectors, NULL, place->track, work, names[i], &place->fad[i], &bytes[i]);
    give_back(work);
    if(problem) return problem;
    place->bytes = bytes[0] < bytes[1] ? bytes[0] : bytes[1];
    return kui_pack_open(pack, read_pack, kui_disc_reset_required, place, 2u, place->bytes);
}

uint32_t kui_boot_disc_copies(const struct kui_disc_place *place, kui_log_fn log, kui_cancel_fn cancelled) {
    static struct kui_boot_copies table;
    uint8_t *work = aligned_alloc(32u, 2u * KUI_MEASURE_STAGE_BYTES);
    if(!work) { log("Program copies: not enough memory"); return UINT32_MAX; }
    const char *problem = kui_measure_find_table(read_sectors, NULL, place->track, work, &table);
    if(problem) { log("Program copies: %s", problem); give_back(work); return UINT32_MAX; }
    uint32_t bad = 0;
    const uint32_t piece = table.chunk_sectors * KUI_BOOT_COPIES_SECTOR_BYTES;
    for(uint32_t copy = 0; copy < table.copy_count && !cancelled(); copy++) {
        uint64_t start = timer_us_gettime64();
        uint32_t unread = 0, wrong = 0, whole = 0;
        for(uint32_t i = 0; i < table.chunk_count && !cancelled(); i++) {
            uint32_t at = i * piece, bytes = table.image_bytes - at < piece ? table.image_bytes - at : piece;
            uint32_t sectors = (bytes + KUI_BOOT_COPIES_SECTOR_BYTES - 1u) / KUI_BOOT_COPIES_SECTOR_BYTES;
            if(!kui_disc_measure_read(table.copy_fad[copy] + i * table.chunk_sectors, sectors, work)) {
                /* Three failures say enough about a copy. */
                if(++unread >= 3u) break;
                continue;
            }
            wrong += kui_crc32(0, work, bytes) != table.chunk_crc32[i];
            whole = kui_crc32(whole, work, bytes);
        }
        uint64_t us = timer_us_gettime64() - start;
        if(cancelled()) break;
        bool good = !unread && !wrong && whole == table.image_crc32;
        bad += !good;
        log("Program copy %lu: %s, %lu bytes, %lu KiB/s", (unsigned long)copy + 1u,
            good ? "good" : unread ? "COULD NOT BE READ" : "DAMAGED", (unsigned long)table.image_bytes,
            us ? (unsigned long)((uint64_t)table.image_bytes * 1000000u / 1024u / us) : 0ul);
    }
    give_back(work);
    return bad;
}
