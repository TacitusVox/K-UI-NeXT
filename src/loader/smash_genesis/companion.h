/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_GENESIS_COMPANION_H
#define KUI_GENESIS_COMPANION_H
#include "../vmu_lean/lean.h"
#include "kui/retail_image.h"
#define GENESIS_COMPANION_MAGIC UINT32_C(0x504d4f43)   /* COMP */
#define GENESIS_COMPANION_SLOTS 48u
/* The companion's start, at KUI_SMASH_GENESIS_COMPANION. The module copies
 * the image there, clears the rest, and fills what the pointers name. */
struct genesis_companion {
    uint32_t magic;
    uint32_t maple,answers,read,leave,retire;   /* for the emulator; retire: the return loader */
    uint32_t card_read,card_commit;             /* lean_read, lean_commit */
    struct lean_card *card;
    void *manifest;                             /* GENESIS_COMPANION_SLOTS */
    uint8_t *returning;                         /* smash_menu_return_loader.c's image */
    const uint8_t *returning_end;
    uint32_t *probe_lba;
};
#endif
