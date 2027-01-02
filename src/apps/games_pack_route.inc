/* SPDX-License-Identifier: GPL-3.0-only */
/* Which listed pack discs start on the pack reader, and Smash Pack on its
 * own, whatever Background loading and CD music say
 * (docs/pack-auto-route-spec.md). */
#include "kui/pack_route.h"

enum pack_route {PACK_ROUTE_NONE,PACK_ROUTE_READER,PACK_ROUTE_SMASH};

static bool pack_route_installed(const char *path) {
    char resolved[192];FILINFO found;
    return kui_runtime_bundle_contains(path) ||
        (kui_runtime_resolve_path(path,resolved,sizeof(resolved)) && f_stat(resolved,&found)==FR_OK);
}
/* `options` are the reader's bits as asked for, the card's slot aside. NONE
 * leaves the launch as it is; with `*problem` set it is refused. */
static enum pack_route pack_route_choose(const struct kui_game_metadata *metadata,
    const struct kui_game_image *image,uint32_t transport,uint32_t options,bool patched,
    bool emulation_enabled,const char **problem,kui_log_fn log) {
    const bool cdda=(options&KUI_GAMES_RETAIL_CDDA)!=0u;
    const uint32_t reader=options&~KUI_GAMES_RETAIL_CDDA;
    if(patched || transport!=KUI_STORAGE_SCI || image->format!=KUI_GAME_IMAGE_GDI || image->compressed ||
       image->scrambled || image->cd_image || (reader!=KUI_RETAIL_READER_STANDARD &&
       reader!=KUI_RETAIL_READER_ASYNC && reader!=KUI_RETAIL_READER_ASYNC_EAGER))return PACK_ROUTE_NONE;
    if(kui_smash_native_child_candidate(metadata) && pack_route_installed(KUI_SMASH_MENU_LOADER_PACKAGE)) {
        if(!emulation_enabled) {
            *problem="Smash Pack runs on its own reader, which needs the virtual card."
                " Set Virtual VMU On";
            return PACK_ROUTE_NONE;
        }
        if(!options)return PACK_ROUTE_NONE; /* These settings choose it already. */
        log("Pack disc: Smash Pack takes its own reader, whatever the settings say");
        return PACK_ROUTE_SMASH;
    }
    if(!kui_pack_route_disc(metadata))return PACK_ROUTE_NONE;
    if(reader==KUI_RETAIL_READER_ASYNC) {
        /* Quake III (US) has its own ways with New (X). */
        if(!cdda && kui_pack_disc_candidate(metadata))return PACK_ROUTE_NONE;
#if KUI_NATIVE_DIRECT_START
        if(cdda && kui_native_direct_start_candidate(metadata))return PACK_ROUTE_NONE;
#endif
    }
    if(!pack_route_installed(KUI_GAMES_RETAIL_PACK_PACKAGE)) {
        log("Pack disc: no retail-native-foreground.kui on this card; starts as before");
        return PACK_ROUTE_NONE;
    }
    log("Pack disc: its first program starts others; taking the pack reader");
    if(options)log("Pack disc: Background loading and CD music do not apply to it");
    return PACK_ROUTE_READER;
}
