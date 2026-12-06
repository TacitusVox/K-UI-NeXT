/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_STAGE_STARTUP_FIX_POLICY_H
#define KUI_STAGE_STARTUP_FIX_POLICY_H
/* docs/startup-fixes-every-reader.md. The start-up fixes proved in the CD
 * music reader are the default for every stage that carries the VGA
 * catalog's stage, apart from the families not yet audited for them. A
 * recipe that names a switch keeps its own value (the CD music recipe names
 * both). Host programs that include retail_stage.c see neither default.
 * Include after native_game_vga_policy.h. */
#if defined(__sh__)
#ifndef KUI_STAGE_LEFTOVER_CLEAR
#if KUI_NATIVE_GAME_VGA_STAGE && !defined(KUI_RETAIL_CE) && !KUI_NATIVE_PHYSICAL_DISC && \
    !KUI_SMASH_CE_CHILD && !KUI_SMASH_NATIVE_MENU && !KUI_SMASH_MENU_LOADER && \
    !KUI_SMASH_NATIVE_GIN_ADOPT && !KUI_SMASH_CARD_SESSION
#define KUI_STAGE_LEFTOVER_CLEAR 1
#else
#define KUI_STAGE_LEFTOVER_CLEAR 0
#endif
#endif
/* PAL 60 Hz on a TV cable (docs/pal-60hz-tv-catalog.md): the TV catalog
 * goes wherever the VGA catalog's stage goes. */
#ifndef KUI_GAME_TV60
#define KUI_GAME_TV60 KUI_NATIVE_GAME_VGA_STAGE
#endif
#endif
#endif
