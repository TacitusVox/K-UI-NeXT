/* SPDX-License-Identifier: GPL-3.0-only */
/* Which reader a listed pack disc or Sega Smash Pack starts on, whatever CD
 * music and the other settings say (docs/pack-auto-route-spec.md). Built in
 * with KUI_PACK_ROUTE (GUI_PACK_ROUTE=1, Makefile.dc). */
#include "kui/pack_route.h"

enum pack_route {
    PACK_ROUTE_NONE,        /* not asked, or the launch stays as it is */
    PACK_ROUTE_NEW,         /* standalone New, if its check knows the first program */
    PACK_ROUTE_PACK_NEW,    /* the pack New reader, by the same check */
    PACK_ROUTE_READER,      /* the pack reader */
    PACK_ROUTE_SMASH,       /* Smash Pack's own modules, with the virtual card */
    PACK_ROUTE_AS_SET       /* New did not know the program and there is no pack reader: as the settings say */
};
/* A GD-ROM's data tracks: one in the low-density area, at most two in the other. */
#define PACK_ROUTE_DATA_TRACKS 3u
static bool pack_route_new(unsigned route) {return route==PACK_ROUTE_NEW || route==PACK_ROUTE_PACK_NEW;}
static uint32_t pack_route_options(unsigned route,uint32_t asked) {
    return pack_route_new(route)?KUI_RETAIL_READER_ASYNC:
        route==PACK_ROUTE_READER || route==PACK_ROUTE_SMASH?KUI_RETAIL_READER_STANDARD:asked;
}
static bool pack_route_installed(const char *path) {
    char resolved[192];FILINFO found;
    return kui_runtime_bundle_contains(path) ||
        (kui_runtime_resolve_path(path,resolved,sizeof(resolved)) && f_stat(resolved,&found)==FR_OK);
}
static enum pack_route pack_route_foreground(enum pack_route otherwise,kui_log_fn log) {
    if(!pack_route_installed(KUI_GAMES_RETAIL_PACK_PACKAGE)) {
        log("Pack disc: no retail-native-foreground.kui on this card; starts as before");
        return otherwise;
    }
    log("Pack disc: its first program starts others; taking the pack reader");
    return PACK_ROUTE_READER;
}
/* A disc image any of this applies to. */
static bool pack_route_image(const struct kui_game_image *image,uint32_t transport,uint32_t options,bool patched) {
    const uint32_t reader=options&~KUI_GAMES_RETAIL_CDDA;
    return !patched && transport==KUI_STORAGE_SCI && image->format==KUI_GAME_IMAGE_GDI && !image->compressed &&
        !image->scrambled && !image->cd_image && (reader==KUI_RETAIL_READER_STANDARD ||
        reader==KUI_RETAIL_READER_ASYNC || reader==KUI_RETAIL_READER_ASYNC_EAGER);
}
/* Smash Pack's own modules start its menu and all its games only with their
 * own save card, so it has that card whatever the Virtual VMU setting says
 * (Mike's choice, 1 January 2027). */
static bool pack_route_own_card(const struct kui_game_metadata *metadata,const struct kui_game_image *image,
    uint32_t transport,uint32_t options,bool patched,kui_log_fn log) {
    if(!kui_smash_native_child_candidate(metadata) || !pack_route_image(image,transport,options,patched) ||
       !pack_route_installed(KUI_SMASH_MENU_LOADER_PACKAGE))return false;
    log("Smash Pack: its own save card, whatever the Virtual VMU setting says");
    return true;
}
/* `options` are the reader's bits as asked for, the card's slot aside. */
static enum pack_route pack_route_choose(const struct kui_game_metadata *metadata,
    const struct kui_game_image *image,uint32_t transport,uint32_t options,bool patched,
    bool emulation_enabled,kui_log_fn log) {
    const bool cdda=(options&KUI_GAMES_RETAIL_CDDA)!=0u;
    const uint32_t reader=options&~KUI_GAMES_RETAIL_CDDA;
    if(!pack_route_image(image,transport,options,patched))return PACK_ROUTE_NONE;
    enum kui_pack_route_kind kind=kui_pack_route_disc(metadata);
    if(kui_smash_native_child_candidate(metadata)) {
        if(emulation_enabled) {
            /* With both Off these settings choose it already. */
            if(!options || !pack_route_installed(KUI_SMASH_MENU_LOADER_PACKAGE))return PACK_ROUTE_NONE;
            log("Pack disc: Smash Pack takes its own reader, whatever the settings say");
            return PACK_ROUTE_SMASH;
        }
        kind=KUI_PACK_ROUTE_MENU;
    } else if(kui_pack_disc_candidate(metadata)) {
        /* Quake III (US) has its own ways with New (X). */
        if(reader==KUI_RETAIL_READER_ASYNC)return PACK_ROUTE_NONE;
        kind=KUI_PACK_ROUTE_MENU;
    }
    if(kind==KUI_PACK_ROUTE_UNLISTED)return PACK_ROUTE_NONE;
    /* Both pack readers list 64 tracks and pieces of files. Rogue Spear (US)
     * has 98 tracks: standalone New lists 128, and like the pack readers it
     * keeps no memory of a game. With another Background setting the launch
     * stays as it is: Standard lists 160. */
    if(image->count+PACK_ROUTE_DATA_TRACKS>KUI_NATIVE_MAP_LEGACY_SLOTS) {
        if(reader!=KUI_RETAIL_READER_ASYNC || !pack_route_installed(KUI_GAMES_RETAIL_NATIVE_STANDALONE_PACKAGE)) {
            log("Pack disc: %u tracks are more than the pack readers list; starts as set",(unsigned)image->count);
            return PACK_ROUTE_NONE;
        }
        log("Pack disc: its first program starts others; taking the standalone New reader, for its %u tracks",
            (unsigned)image->count);
        if(cdda)log("Pack disc: CD music does not apply to it");
        return PACK_ROUTE_NEW;
    }
    if(reader==KUI_RETAIL_READER_ASYNC) {
        /* Without it, standalone New does for a disc that reads nothing into sound memory. */
        const bool own=pack_route_installed(KUI_GAMES_RETAIL_PACK_NEW_PACKAGE);
        if(own || (kind!=KUI_PACK_ROUTE_SOUND && pack_route_installed(KUI_GAMES_RETAIL_NATIVE_STANDALONE_PACKAGE))) {
            log("Pack disc: its first program starts others; taking the %s New reader",own?"pack":"standalone");
            if(cdda)log("Pack disc: CD music does not apply to it");
            return own?PACK_ROUTE_PACK_NEW:PACK_ROUTE_NEW;
        }
    }
    const enum pack_route route=pack_route_foreground(PACK_ROUTE_NONE,log);
    if(route!=PACK_ROUTE_NONE && options)log("Pack disc: Background loading and CD music do not apply to it");
    return route;
}
