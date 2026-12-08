/* SPDX-License-Identifier: GPL-3.0-only
 * Test 94 (RETURN): the report as the worker formats it, for the report
 * tool's test (tests/test_toy_cdda_report.py). The formatter is the
 * production source, included as the worker includes it, under the recipe's
 * switches (as tests/test_toy_wire_report.c builds it); only the output's
 * state of each slot is authored here. The slots are written as the survey
 * file holds them (tools/toy_survey.py): a header sector, then a slot's
 * launch sector and its two sectors of report text.
 *
 * usage: test-toy-cdda-report-slots STREAM.TXT
 *
 * The slots: AUDIO64 playing after seven returns of nine takes; AUDIO64
 * lent at the save; the driver lost after the ring was placed (no family);
 * MANATEE 2, MANATEE 1 from 1.01.37, the older MANATEE 1 and NAMIHEI, each
 * with a take, which is its play's end; and a play with no ring placed.
 * Test 95 (LEND), built with it: and AUDIO64 lent for a pitch the game
 * wrote, with MV, WR and the plays lent, and the card's heartbeats. */
#include <assert.h>
#include <setjmp.h>
#include <stdio.h>
#include <string.h>

#define KUI_TOY_SUITE_MODE 66
#define KUI_TOY_WIRE_STREAM 1
#define KUI_TOY_WIRE_REPORT_HOST_TEST 1
#define KUI_NATIVE_BACKGROUND_COMPACT 1
#define KUI_NATIVE_GENERAL_LEAN_LAYOUT 1
#define KUI_NATIVE_TOY_MOVIE_CAPTURE 1
#define KUI_NATIVE_TOY_PLAYBACK_CAPTURE 1
#define KUI_RETAIL_ASYNC 1
#define KUI_RETAIL_GD_ASYNC 1
#define KUI_RETAIL_ASYNC_TEST 1
#define KUI_RETAIL_TRANSPORT 1
#define KUI_SCI_SD_NO_BLOCK 1
#define KUI_GENERAL_SCI_RESUME_FIX 1
#define KUI_VMU_NATIVE_BACKGROUND 1
#define KUI_BUILD_ID "DEADBEEF0123"
#ifndef KUI_TOY_CDDA_DRIVE
#define KUI_TOY_CDDA_DRIVE 0
#endif
#ifndef KUI_TOY_CDDA_SURVEY
#define KUI_TOY_CDDA_SURVEY 0
#endif
#ifndef KUI_TOY_CDDA_CARD
#define KUI_TOY_CDDA_CARD 0
#endif
#ifndef KUI_TOY_CDDA_OUTPUT
#define KUI_TOY_CDDA_OUTPUT 0
#endif

#include "kui/native_readahead.h"
#include "kui/toy_suite_report_wire.h"
#include "kui/toy_wire_report.h"
#include "kui/vmu_sd_lease.h"

static struct { struct kui_toy_report_wire toy_report; uintptr_t sd_lease; } config;
static struct { bool armed, pending; unsigned submitted, completed; } state;
static unsigned char issued_chain[3u * KUI_TOY_REPORT_SECTOR_BYTES];
static bool reader_only(void) { return true; }
static bool lease_valid(void) { return true; }
static bool stack_valid(void) { return true; }
static uint32_t current_sr(void) { return 0xf0u; }
static int kui_vmu_native_persistent_sd_transaction(void *c, struct kui_loader_sd *l) {
    (void)c; (void)l;
    assert(!"no report is saved here");
    return 0;
}
#if KUI_TOY_WIRE_TITLES
/* (The worker's screen and its pause between pages, which the formatter's
 * source names; nothing here shows a page.) */
void retail_display_line(const char *text) { (void)text; }
void retail_display_restore(const struct retail_display_state *display) { (void)display; }
static void toy_report_pause(unsigned frames, bool *start_released, bool *reboot_refused) {
    (void)frames; (void)start_released; (void)reboot_refused;
    assert(!"no page is shown here");
}
#endif
static struct kui_toy_wire_report wire;
static const struct kui_toy_wire_report *toy_wire_report_block(void) { return &wire; }
#if KUI_TOY_CDDA_DRIVE
#include "kui/toy_cdda_player.h"
struct kui_toy_cdda_drive kui_toy_cdda_drive;
#endif
#if KUI_TOY_CDDA_SURVEY
#include "kui/toy_cdda_survey.h"
struct kui_toy_cdda_survey kui_toy_cdda_survey;
#endif
#if KUI_TOY_CDDA_CARD
#include "kui/toy_cdda_mail.h"
struct kui_toy_cdda_mail kui_toy_cdda_mail;
#endif
#include "kui/toy_cdda_output.h"
#include "kui/toy_cdda_survey.h"         /* (the families' names) */
struct kui_toy_cdda_output kui_toy_cdda_output;
#include "toy_suite_report_save.inc"

#if !KUI_TOY_CDDA_OUTPUT_RETURN
#error "the report tool's test reads Test 94's rows: build it with the recipe's switches and TOY_CDDA_RETURN=1"
#endif

/* One slot: its launch sector, then the report the formatter writes. */
static void slot(FILE *file, unsigned number, const char *what) {
    static kui_retail_async_region_type region;
    static struct kui_native_ra_public ra;
    static char text[KUI_TOY_REPORT_FILE_BYTES + 2u];
    char launch[512];
    memset(launch, ' ', sizeof(launch));
    const int n = snprintf(launch, sizeof(launch), "==== SLOT %03u ==== LAUNCH ====\nSURVEY 83 BUILD DEADBEEF0123\n%s\n",
        number, what);
    assert(n > 0 && (size_t)n < sizeof(launch));
    launch[n] = ' ';
    memset(text, 0, sizeof(text));
    toy_report_format(text, &ra, &region.shared.stream.stats, 66u);
    assert(!text[KUI_TOY_REPORT_FILE_BYTES]);
    assert(fwrite(launch, 1, sizeof(launch), file) == sizeof(launch));
    assert(fwrite(text, 1, KUI_TOY_REPORT_FILE_BYTES, file) == KUI_TOY_REPORT_FILE_BYTES);
}

#ifndef KUI_TOY_CDDA_REPORT_WHOSE /* (tests/test_toy_cdda_report_whose.c has its own) */
int main(int argc, char **argv) {
    (void)toy_suite_save_report;
#if KUI_TOY_WIRE_TITLES
    (void)toy_report_pages;
#endif
    assert(argc == 2);
    FILE *file = fopen(argv[1], "wb");
    assert(file);
    char header[512];
    memset(header, ' ', sizeof(header));
    memcpy(header, "HEADER\n", 7u);
    assert(fwrite(header, 1, sizeof(header), file) == sizeof(header));
    /* A play of AUDIO64 1.80d in its spare memory after 483 s of music,
     * fifteen rings run dry, nine takes. */
    const struct kui_toy_cdda_output base = {.phase = KUI_TOY_CDDA_OUT_RUN, .family = KUI_TOY_CDDA_FAMILY_AUDIO64,
        .seen_version = 0x645001u, .seen_hash = 0xa9ffu, .channel = {62u, 63u}, .ring = 0xd000u, .frames = 12224u,
        .places = 1u, .spare = 1u, .keys = 24u, .restarts = 15u, .underruns = 15u, .takes = 9u, .heartbeats = 45482u,
        .longest = 0xa48u, .bus_ticks = 0x1f373edu, .bytes = UINT32_C(83249) << 10, .mixer = {0x0d0fu, 0x0d1fu},
#if !KUI_TOY_CDDA_OUTPUT_LEND
        .gap_longest = 0xceu << 6, .chip_ticks = 0xfcaf4u, .tmu_ticks = 0x2ff7bf7bu
#endif
    };
    struct kui_toy_cdda_output *o = &kui_toy_cdda_output;
    /* 1: playing; seven returns, the game's holds 420 steps of 2^16 ticks. */
    *o = base;
    o->back = 7u | 420u << 16;
    slot(file, 1u, "AUDIO64 PLAYING");
    /* 2: lent at the save: silent, reason TAKE (detail 1: the playing byte);
     * eight returns before, 300 steps. */
    *o = base;
    o->phase = KUI_TOY_CDDA_OUT_SILENT;
    o->why = KUI_TOY_CDDA_OUT_WHY_TAKE;
    o->why_detail = 1u;
    o->back = 8u | 300u << 16;
    slot(file, 2u, "AUDIO64 LENT");
    /* 3: the driver lost after the ring was placed: no family, no place, the
     * frames kept; two returns before, 30 steps. */
    *o = base;
    o->family = o->spare = o->placed = 0u;
    o->phase = KUI_TOY_CDDA_OUT_SILENT;
    o->why = KUI_TOY_CDDA_OUT_WHY_TAKE;
    o->why_detail = 1u;
    o->back = 2u | 30u << 16;
    slot(file, 3u, "DRIVER LOST");
    /* 4 to 7: MANATEE 2, MANATEE 1 from 1.01.37, the older MANATEE 1 and
     * NAMIHEI, each with one take, the play's end. */
    static const struct { uint32_t family, ring, frames, version; const char *what; } others[] = {
        {KUI_TOY_CDDA_FAMILY_GEN2, 0x16000u, 8128u, 0x320102u, "MANATEE 2"},
        {KUI_TOY_CDDA_FAMILY_GEN1, 0x15000u, 8128u, 0x370101u, "MANATEE 1"},
        {KUI_TOY_CDDA_FAMILY_GEN1_OLD, 0x15000u, 8128u, 0x280101u, "OLDER MANATEE 1"},
        {KUI_TOY_CDDA_FAMILY_NAMIHEI, 0x15000u, 8128u, 0x0d0001u, "NAMIHEI"},
    };
    for(unsigned i = 0; i < sizeof(others) / sizeof(others[0]); ++i) {
        *o = base;
        o->family = others[i].family;
        o->ring = others[i].ring;
        o->frames = others[i].frames;
        o->seen_version = others[i].version;
        o->channel[0] = 48u;
        o->channel[1] = 49u;
        o->phase = KUI_TOY_CDDA_OUT_SILENT;
        o->why = KUI_TOY_CDDA_OUT_WHY_TAKE;
        o->why_detail = 1u;
        o->takes = 1u;
        o->underruns = 0u;
        slot(file, 4u + i, others[i].what);
    }
    /* 8: no ring placed. */
    *o = base;
    o->phase = KUI_TOY_CDDA_OUT_OFF;
    o->frames = o->places = o->placed = o->spare = 0u;
    o->ring = 0u;
    o->takes = o->keys = o->restarts = o->underruns = 0u;
    o->bytes = 0u;
    slot(file, 8u, "NO RING");
#if KUI_TOY_CDDA_OUTPUT_LEND
    /* 9 (Test 95): lent at the save for a pitch the game wrote within a
     * second of the ring's key-on (TAKE, detail 0x10); 91 rings begun again,
     * 15 run dry and 76 for a pitch written a second and more into the ring,
     * the last 63's 7800; three plays lent so, five returns in all; 360
     * looks of a lent play with both ports idle, 150 finding a pitch; 10,829
     * of the 45,482 heartbeats visited the card. */
    *o = base;
    o->phase = KUI_TOY_CDDA_OUT_SILENT;
    o->why = KUI_TOY_CDDA_OUT_WHY_TAKE;
    o->why_detail = 0x10u;
    o->restarts = 91u;
    o->back = 5u | 300u << 16;
    o->lends = 3u;
    o->lend.half[0] = 76u;
    o->lend.half[1] = 0x7800u | 1u << 10;
    o->lend.half[2] = 360u;
    o->lend.half[3] = 150u;
    kui_toy_cdda_mail.heartbeats = 10829u;
    slot(file, 9u, "AUDIO64 LENT FOR A PITCH");
    kui_toy_cdda_mail.heartbeats = 0u;
#endif
    /* 10 (fix A): AUDIO64's ring at 0xD040, 12,160 frames a plane, playing:
     * the place the tool takes from the frames. */
    *o = base;
    o->ring = 0xd040u;
    o->frames = 12160u;
    o->back = 7u | 420u << 16;
    slot(file, 10u, "AUDIO64 FIX A");
    assert(!fclose(file));
    return 0;
}
#endif
