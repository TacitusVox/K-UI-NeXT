/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_BOOT_MEASURE_H
#define KUI_BOOT_MEASURE_H
/* The boot disc measuring program (docs/boot-disc-measure.md): Card tools with
 * one job that starts by itself, times what a boot disc does at every start
 * and saves the log. Only `config/sci2-bootstrap.mk boot-measure` defines
 * KUI_MEASURE_PROGRAM, and `pack-times` with KUI_PACK_TIMES for the compressed
 * sector times (src/packtime/pack_time.c). Boot disc 5 (KUI_BOOT5) shares the way to find things on
 * the disc and the two read functions; no other program contains any of this. */
#include "kui/boot_copies.h"
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define KUI_MEASURE_ACTION 200u               /* the I/O worker's job number */
#define KUI_MEASURE_STAGE_BYTES (32u*1024u)   /* STAGE1_LIMIT, tools/boot_disc.py */

/* The start of this very program, up to the menu. */
enum kui_measure_step { KUI_MEASURE_MAIN, KUI_MEASURE_PICTURE, KUI_MEASURE_STOP,
    KUI_MEASURE_VMU, KUI_MEASURE_STEPS };
void kui_measure_mark(enum kui_measure_step step);

/* Set while a part is timed: the menu thread then leaves the screen alone. */
extern volatile bool kui_measure_quiet;

/* I/O worker only, storage closed before and after each call. The card part
 * runs and is saved first, because a drive that does not let go of a command
 * halts the card as well. False when anything was missing or wrong. */
bool kui_measure_card(unsigned device);
bool kui_measure_disc(void);
void kui_measure_saved(const char *path);     /* one report was written and read back */
void kui_measure_finish(void);                /* the results again, on one page */

/* Portable. TRACK is the first frame of the disc's data track; WORK holds
 * 2*KUI_MEASURE_STAGE_BYTES. NULL when OUT is the valid table that stage 1
 * carries on this disc, else the reason in a few words. */
typedef bool (*kui_measure_read_fn)(void *ctx, uint32_t fad, unsigned sectors, void *out);
const char *kui_measure_find_table(kui_measure_read_fn read, void *ctx, uint32_t track,
    uint8_t *work, struct kui_boot_copies *out);
/* One file of the disc's root folder; WORK holds KUI_MEASURE_STAGE_BYTES. */
const char *kui_measure_find_file(kui_measure_read_fn read, void *ctx, uint32_t track,
    uint8_t *work, const char *name, uint32_t *fad, uint32_t *size);

/* src/dreamcast/disc.c: stage 1's sector mode and its one read command, under
 * the drive adapter's own deadlines, Stop and reset rules. */
bool kui_disc_measure_begin(void);
bool kui_disc_measure_read(uint32_t fad, unsigned sectors, void *out);
/* src/apps/boot_splash.c: a picture as it is stored; NULL past the last. */
const uint8_t *kui_boot_splash_scene(unsigned index, size_t *bytes);
#endif
