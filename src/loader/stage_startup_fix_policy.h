/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_STAGE_STARTUP_FIX_POLICY_H
#define KUI_STAGE_STARTUP_FIX_POLICY_H
/* docs/startup-fixes-every-reader.md. The start-up fixes proved in the CD
 * music reader are the default for every stage that carries the VGA
 * catalog's stage, apart from the families not yet audited for them:
 * Windows CE, Smash, the physical disc (GD Play) and the VMU lite reader
 * (Standard VMU On), which wait for their own rounds. A recipe that names a
 * switch keeps its own value (the CD music recipe names each). Host
 * programs that include retail_stage.c see neither default. Include after
 * native_game_vga_policy.h. */
#include "kui/target.h"
#if KUI_SH_COMPILER
#if KUI_NATIVE_GAME_VGA_STAGE && !defined(KUI_RETAIL_CE) && !KUI_NATIVE_PHYSICAL_DISC && \
    !KUI_NATIVE_VMU_LITE && !KUI_SMASH_CE_CHILD && !KUI_SMASH_NATIVE_MENU && \
    !KUI_SMASH_MENU_LOADER && !KUI_SMASH_NATIVE_GIN_ADOPT && !KUI_SMASH_CARD_SESSION
#define KUI_STAGE_STARTUP_FIX_AUDITED 1
#else
#define KUI_STAGE_STARTUP_FIX_AUDITED 0
#endif
#ifndef KUI_STAGE_LEFTOVER_CLEAR
#define KUI_STAGE_LEFTOVER_CLEAR KUI_STAGE_STARTUP_FIX_AUDITED
#endif
/* PAL 60 Hz on a TV cable (docs/pal-60hz-tv-catalog.md). */
#ifndef KUI_GAME_TV60
#define KUI_GAME_TV60 KUI_STAGE_STARTUP_FIX_AUDITED
#endif
/* A game's clear of the readers' low area skipped
 * (docs/freestyle-low-keep-spec.md). */
#ifndef KUI_GAME_LOW_KEEP
#define KUI_GAME_LOW_KEEP KUI_STAGE_STARTUP_FIX_AUDITED
#endif
#endif
#endif
