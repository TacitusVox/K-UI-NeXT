/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_PACK_ROUTE_H
#define KUI_PACK_ROUTE_H
#include "kui/game_metadata.h"
#include <stdbool.h>

/* Discs whose first program starts others (docs/pack-auto-route-spec.md): a
 * reader that keeps memory of the game does not outlive that. K-UI starts
 * them on one that keeps none, whatever the settings say: the pack New
 * reader, the standalone New reader, or the pack reader, here in the other
 * order. */
#define KUI_GAMES_RETAIL_PACK_PACKAGE "0:/KUI/apps/games/retail-native-foreground.kui"
/* The standalone New reader that also reads into sound memory and keeps the
 * card's interrupt in the programs started later (docs/pack-new-spec.md). */
#define KUI_GAMES_RETAIL_PACK_NEW_PACKAGE "0:/KUI/apps/games/retail-native-pack.kui"

enum kui_pack_route_kind {
    KUI_PACK_ROUTE_UNLISTED,
    KUI_PACK_ROUTE_MENU,        /* either reader */
    KUI_PACK_ROUTE_SOUND        /* Generator's start-up program reads into sound memory */
};
/* A listed disc, by IP.BIN's product number (spaces and hyphens aside, and
 * with or without the European "50" at its end). Reads no file. UNLISTED for
 * Windows CE and for a disc that is not a valid native GD-ROM. */
enum kui_pack_route_kind kui_pack_route_disc(const struct kui_game_metadata *);
#endif
