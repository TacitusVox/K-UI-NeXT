/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_STAGE_LIVE_LIMIT_H
#define KUI_STAGE_LIVE_LIMIT_H

/* The stage's live limit (docs/cdda-sakatsuku-option-b.md, design B1).
 *
 * A reader built with TOY_STAGE_LIVE_LIMIT gets KUI_RETAIL_STAGE_LIVE_LIMIT.
 * The buffers that only the relay uses, before the game's heap initializer
 * runs, are then marked KUI_STAGE_EARLY and placed after every other BSS
 * object (retail_stage.ld): what the stage still uses once the game's pool
 * exists ends at __retail_stage_live_end, and the link fails if that end
 * passes the limit. Without the switch the mark is empty: same objects, same
 * sections, same bytes. */
/* The module says so in a record K-UI reads: sixteen bytes at payload 0x140,
 * the magic, version 1, and the limit. The slot is the Windows CE map
 * record's ("KUICEM01"), which only the generic CE module carries; a
 * regular-game reader cannot be that module (retail_entry.S stops a build
 * that asks for both). */
#define KUI_STAGE_LIVE_LIMIT_OFFSET 0x140
#define KUI_STAGE_LIVE_LIMIT_MAGIC "KUISTL01"
#define KUI_STAGE_LIVE_LIMIT_VERSION 1

#if defined(KUI_RETAIL_STAGE_LIVE_LIMIT) && KUI_RETAIL_STAGE_LIVE_LIMIT
#define KUI_STAGE_EARLY(name) __attribute__((section(".sbss.stage_early." #name)))
#else
#define KUI_STAGE_EARLY(name)
#endif

#endif
