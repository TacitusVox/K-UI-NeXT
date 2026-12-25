/* SPDX-License-Identifier: GPL-3.0-only */
/* The renderer's pixel check: one command shows that a drawing change moved
 * no pixel.
 *
 * Every page tests/render_shell.c can build (each mode and its press-
 * variant), and the pages built below that it has no mode for (Appearance,
 * Japanese titles, the hover movie), is drawn by the production renderer
 * under each look in px_looks: the built-in look, three bundled theme packs,
 * one of them again with a full-screen backdrop, and two looks squeezed by
 * the Safe area setting. The pictures of one look fold into one digest,
 * which must equal the value recorded beside it.
 *
 * A change that keeps every pixel leaves the digests alone. A change that
 * is meant to alter a page records new digests in the same commit: save
 * `build/test-shell-pixels --pages` before and after, compare the two lists
 * to name the pages that moved, look at them with `--ppm LOOK PAGE OUT.ppm`,
 * then copy the digests the test prints.
 *
 * Each page is built in a child process of its own, so no page sees another
 * page's fixture state. The canvas holds noise before each draw, and each
 * picture is drawn a second time over different noise on a canvas two bytes
 * off a four-byte boundary (the alignment tests/test_shell.c uses): the two
 * must be equal, so a pixel the renderer leaves unwritten, or a fast path
 * that only works on an aligned canvas, fails the page. Text that the footer
 * rule would strike through fails its page too. */
#define _POSIX_C_SOURCE 200809L
#include "kui/shell.h"
#include "kui/hash.h"
#include "kui/media_container.h"
#include "kui/viewport.h"
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

/* tests/render_shell.c stays the page factory: its main() becomes
 * px_render_shell() and its single draw call arrives in px_page(). */
static void px_page(uint16_t *,const struct kui_shell *,const struct kui_shell_view *,
        kui_shell_text_fn,void *);
int px_render_shell(int,char **);
#define main px_render_shell
#define kui_shell_draw px_page
#include "render_shell.c"
#undef kui_shell_draw
#undef main

#define PX_PIXELS (640u*480u)
#define PX_COUNT(array) (sizeof(array)/sizeof((array)[0]))

struct px_look {
    const char *name;
    const char *pack;     /* A prepared pack folder; NULL is the built-in look. */
    bool backdrop;        /* The pack's 640x480 splash is also its menu backdrop. */
    unsigned inset;       /* Safe area margin in pixels, squeezed after the draw. */
    const char *recorded; /* The digest of every page under this look. */
};
static const struct px_look px_looks[]={
    {"original",NULL,false,0,"0af5762efd1a89f57bfd4309e598d4eedb152c9e2e193a6aa7237fb8df6151a2"},
    /* The factory theme: a banner image and its own palette. */
    {"moonlit-muramasa","resources/themes/moonlit-muramasa",false,0,"b14d35019e896cee5113343dbfc94322e84d751a92604d4b714d89f626783024"},
    /* A palette that is neither Original nor factory: highlighted rows take the selection ink. */
    {"gravy-racer","resources/themes/gravy-racer",false,0,"a772f0ff026b80e99d254bec903b7707f049dac5c16dc9fa66987ea99045e3c4"},
    /* A banner-only pack: the header text moves beside the wide logo. */
    {"midnight-forge","resources/themes/midnight-forge",false,0,"ce36ffea056113f1011b4ba1a8c31f73d6620a48d3d4ddcabe7b61dd3b0390cb"},
    /* No bundled pack has a backdrop, so the factory splash stands in for one. */
    {"backdrop","resources/themes/moonlit-muramasa",true,0,"5ced4b6a986bbb2d2d1b65e40c2cdddc16fe28d233e3e62ef28b2468ea3a5688"},
    {"safe-area-16",NULL,false,16,"58831c57d7508ddd57ffd96c3f7d8ccd31c7f03bc023364f8550a248e225ec28"},
    {"safe-area-32","resources/themes/moonlit-muramasa",false,32,"f5a7ce900a2aacf14009375010b0e254a211e757302fce5419e470cc1af3f8d8"},
};
#define PX_LOOKS PX_COUNT(px_looks)

static const char *const px_modes[]={
    "advanced","advanced-cd","advanced-destination","advanced-inplace","advanced-label",
    "advanced-network","advanced-new-copy","advanced-repair","advanced-saved-job","audio-cd",
    "bios-image-pick","clock","clock-confirm","complete","confirm","crc-scan","defaults",
    "destination","diagnostics","disc-tools","disc-tools-recovery","disc-tools-verify",
    "dma-fallback","files","files-actions","files-actions-locked","files-copy","files-copying",
    "files-delete","files-info","files-info-file","files-keyboard","files-pick","files-refused",
    "files-root","files-view","flash-image-pick","ftp-busy","ftp-failed","ftp-ready","ftp-starting",
    "ftp-stopped","ftp-wifi","g1-mode-result","g1-mode-working","game-vmu-picker","games",
    "games-advanced","games-art-loading","games-baseline","games-ce-options","games-ce-probe",
    "games-check","games-codec","games-compact","games-detail","games-detail-2048",
    "games-detail-art","games-disc-groups","games-discs","games-error","games-favorites",
    "games-flow","games-flow-cold","games-flow-end","games-flow-mid","games-flow-t15",
    "games-flow-t25","games-flow-t35","games-flow-t45","games-flow-t5",
    "games-gallery","games-gallery-turn-unheld","games-gallery-turning","games-image-probe",
    "games-image-probe-loading","games-layout-flow","games-layout-unsaved","games-list-art",
    "games-options","games-options-advanced","games-patches","games-patches-edit","games-probe",
    "games-probe-loading","games-recent","games-refresh","games-regions","games-retail",
    "games-retail-2048","games-retail-cd-plain","games-retail-cd-scrambled","games-retail-invalid",
    "games-retail-loading","games-rows-loading","games-scan","games-variants","games-variants-2048",
    "games-zso","games-zso-advanced","games-zso-ce","games-zso-information","games-zso-inspect",
    "games-zso-options","gd-cards-ask","gd-cards-blank","gd-cards-copy","gd-cards-default",
    "gd-cards-empty","gd-cards-error","gd-cards-imports","gd-cards-link","gd-cards-linked",
    "gd-cards-loading","gd-cards-share","gd-checked","gd-confirm","gd-direct-confirm","gd-error",
    "gd-options","gd-options-a1","gd-play","gd-stopped","gd-vmu-loading","gd-vmu-off","home",
    "home-diagnostics","home-files","home-games","home-gd","home-memory","home-music",
    "home-network","home-ripper","home-settings","home-vmu","idle","inplace-confirm","internet-avc",
    "internet-copy","internet-findings","internet-folder","internet-folder-result",
    "internet-incomplete","internet-page-data","internet-page-resume","internet-page-wait",
    "internet-retry","internet-retry-failed","keyboard","medium-browser","medium-controls",
    "medium-edit","medium-gallery","medium-history","medium-profile","medium-query","medium-report",
    "medium-restore","memory","music","music-clear","music-queued","network","new-copy","partial",
    "per-game-options","quick-resume","quick-resume-selected","recovery-check-confirm",
    "recovery-dashboard","recovery-dashboard-blocked","recovery-dashboard-complete",
    "recovery-dashboard-error","recovery-dashboard-long","recovery-dashboard-reset",
    "recovery-dashboard-stopped","recovery-dashboard-unknown","recovery-diagnostics",
    "recovery-options","reset","restart","retry","ripper","ripper-export","ripper-format-0",
    "ripper-format-1","ripper-format-2","ripper-format-3","ripper-format-4","ripper-format-5",
    "ripper-format-6","ripper-job","ripper-job-browser","ripper-job-long","ripper-label-confirm",
    "ripper-label-keyboard","ripper-settings","safe-area","salvage","salvage-audio",
    "salvage-collecting","salvage-confirm","salvage-defer-confirm","salvage-deferred",
    "salvage-drive","salvage-drive-g1","salvage-drive-read-trial","salvage-drive-retries",
    "salvage-drive-return","salvage-drive-revalidate","salvage-drive-saved-reads",
    "salvage-drive-speed-probe","salvage-drive-trial","salvage-profile","salvage-read-trial-result",
    "salvage-read-trial-working","salvage-resume","salvage-retrying","salvage-revalidate-result",
    "salvage-revalidate-stopped","salvage-revalidate-working","salvage-trial-result",
    "salvage-trial-working","salvage-uncertain","salvage-verified","salvage-working",
    "salvage-working-details","saved-reads-result","saved-reads-working","scan-folder",
    "sci-async-bus-failure","sci-async-dma-failure","sci-async-failure","sci-async-handoff-failure",
    "sci-async-probe","sci-async-quiet-fault","sci-async-reset-failure","sci-async-result",
    "sci-async-stress-busy","sci-async-stress-failure","sci-async-stress-result","settings",
    "settings-updates","speed-probe-result","speed-probe-working","stopped","storage-test-busy",
    "storage-test-confirm","storage-test-details","storage-test-history","storage-test-mismatch",
    "storage-test-result","storage-tests","system-compare","system-tools","updates-baseline",
    "updates-complete","updates-empty","updates-error","updates-folders","updates-nested",
    "updates-restart","updates-restore","updates-review","updates-review-long",
    "updates-review-stable","updates-space","updates-stopping","updates-uncertain",
    "updates-working","verify-direct","video","vmu","vmu-actions","vmu-auto-game",
    "vmu-auto-missing","vmu-auto-questions","vmu-card-backup","vmu-card-details","vmu-card-rename",
    "vmu-card-unavailable","vmu-cards","vmu-copy","vmu-copy-all","vmu-copy-all-confirm",
    "vmu-copy-all-partial","vmu-delete","vmu-image","vmu-image-working","vmu-import-complete",
    "vmu-import-pick","vmu-import-preview","vmu-pergame-review","vmu-pergame-saves","vmu-restore",
    "vmu-restore-confirm","vmu-restore-images","vmu-restore-warning","vmu-save-details",
    "vmu-save-details-companion","vmu-save-details-empty","vmu-tools","vmu-tools-a1",
    "vmu-tools-long-notice","vmu-tools-off","vmu-tools-physical","vmu-tools-saving",
    "vmu-tools-slot","vmu-tools-unavailable","vmu-users","vmu-wizard-done","vmu-wizard-done-off",
    "vmu-wizard-games","vmu-wizard-off","vmu-wizard-reset","vmu-wizard-retry","vmu-wizard-review",
    "wifi","wifi-absent","wifi-forget","wifi-joining","wifi-name","wifi-online","wifi-password",
};

/* Pages tests/render_shell.c has no mode for. Each starts from one of its
 * pages and changes the copy handed to the renderer. */
enum px_kind {PX_APPEARANCE,PX_PICKER,PX_COLORS,PX_MENU_PREVIEW,PX_SPLASH_PREVIEW,PX_JAPANESE,PX_MOVIE,
    PX_SMASH_TESTS,PX_UPDATE_DETAILS};
enum {PX_SAVED,PX_EDITED,PX_PREVIEWED,PX_STALE,PX_LOADING,PX_FAILED};
struct px_extra {
    const char *name,*base;
    enum px_kind kind;
    unsigned row;    /* Appearance row, picker component or colour row. */
    unsigned state;  /* PX_SAVED..PX_FAILED; for the picker its preview status. */
    unsigned detail; /* Picker: preview rows. Splash: 1 disables it. */
    unsigned packs;  /* Picker: catalogue size, where the list must scroll. */
};
static const struct px_extra px_extras[]={
    {"appearance","settings",PX_APPEARANCE,KUI_APPEAR_THEME,PX_SAVED,0,0},
    {"appearance-banner","settings",PX_APPEARANCE,KUI_APPEAR_BANNER,PX_SAVED,0,0},
    {"appearance-colors-row","settings",PX_APPEARANCE,KUI_APPEAR_COLORS,PX_EDITED,0,0},
    {"appearance-soundtrack","settings",PX_APPEARANCE,KUI_APPEAR_SOUNDTRACK,PX_SAVED,0,0},
    {"appearance-previewed","settings",PX_APPEARANCE,KUI_APPEAR_PREVIEW,PX_PREVIEWED,0,0},
    {"appearance-stale","settings",PX_APPEARANCE,KUI_APPEAR_APPLY,PX_STALE,0,0},
    {"appearance-loading","settings",PX_APPEARANCE,KUI_APPEAR_APPLY,PX_LOADING,0,0},
    {"appearance-failed","settings",PX_APPEARANCE,KUI_APPEAR_DEFAULTS,PX_FAILED,0,0},
    {"theme-picker-theme","settings",PX_PICKER,KUI_APPEAR_THEME,KUI_THEME_ASSET_READY,KUI_THEME_THUMB_HEIGHT,0},
    {"theme-picker-splash-loading","settings",PX_PICKER,KUI_APPEAR_SPLASH,KUI_THEME_ASSET_CANCELLED,0,0},
    {"theme-picker-splash-failed","settings",PX_PICKER,KUI_APPEAR_SPLASH,KUI_THEME_ASSET_FAILED,0,0},
    {"theme-picker-splash-none","settings",PX_PICKER,KUI_APPEAR_SPLASH,KUI_THEME_ASSET_DISABLED,0,0},
    {"theme-picker-banner","settings",PX_PICKER,KUI_APPEAR_BANNER,KUI_THEME_ASSET_READY,KUI_THEME_THUMB_HEADER_HEIGHT,0},
    {"theme-picker-banner-wide","settings",PX_PICKER,KUI_APPEAR_BANNER,KUI_THEME_ASSET_READY,KUI_THEME_THUMB_BRANDED_HEIGHT,0},
    {"theme-picker-banner-original","settings",PX_PICKER,KUI_APPEAR_BANNER,KUI_THEME_ASSET_DEFAULT,0,0},
    {"theme-picker-banner-none","settings",PX_PICKER,KUI_APPEAR_BANNER,KUI_THEME_ASSET_DISABLED,0,0},
    {"theme-picker-background","settings",PX_PICKER,KUI_APPEAR_BACKGROUND,KUI_THEME_ASSET_READY,KUI_THEME_THUMB_HEIGHT,0},
    {"theme-picker-background-color","settings",PX_PICKER,KUI_APPEAR_BACKGROUND,KUI_THEME_ASSET_DEFAULT,0,0},
    {"theme-picker-background-none","settings",PX_PICKER,KUI_APPEAR_BACKGROUND,KUI_THEME_ASSET_DISABLED,0,0},
    {"theme-picker-long-list","settings",PX_PICKER,KUI_APPEAR_THEME,KUI_THEME_ASSET_READY,KUI_THEME_THUMB_HEIGHT,14},
    {"theme-colors","settings",PX_COLORS,1,PX_SAVED,0,0},
    {"theme-colors-custom","settings",PX_COLORS,3,PX_EDITED,0,0},
    {"theme-colors-loading","settings",PX_COLORS,0,PX_LOADING,0,0},
    {"theme-colors-failed","settings",PX_COLORS,4,PX_FAILED,0,0},
    {"theme-menu-preview","home",PX_MENU_PREVIEW,KUI_APPEAR_PREVIEW,PX_PREVIEWED,0,0},
    {"theme-menu-preview-banner","home",PX_MENU_PREVIEW,KUI_APPEAR_BANNER,PX_PREVIEWED,0,0},
    {"theme-menu-preview-background","home",PX_MENU_PREVIEW,KUI_APPEAR_BACKGROUND,PX_PREVIEWED,0,0},
    {"theme-menu-preview-loading","home",PX_MENU_PREVIEW,KUI_APPEAR_PREVIEW,PX_LOADING,0,0},
    {"theme-menu-preview-failed","home",PX_MENU_PREVIEW,KUI_APPEAR_PREVIEW,PX_FAILED,0,0},
    {"theme-splash-preview","settings",PX_SPLASH_PREVIEW,KUI_APPEAR_SPLASH,PX_PREVIEWED,0,0},
    {"theme-splash-preview-none","settings",PX_SPLASH_PREVIEW,KUI_APPEAR_SPLASH,PX_PREVIEWED,1,0},
    {"theme-splash-preview-loading","settings",PX_SPLASH_PREVIEW,KUI_APPEAR_SPLASH,PX_LOADING,0,0},
    {"theme-splash-preview-failed","settings",PX_SPLASH_PREVIEW,KUI_APPEAR_SPLASH,PX_FAILED,0,0},
    {"japanese-list","games-list-art",PX_JAPANESE,0,0,0,0},
    {"japanese-compact","games-compact",PX_JAPANESE,0,0,0,0},
    {"japanese-gallery","games-gallery",PX_JAPANESE,0,0,0,0},
    {"japanese-flow","games-flow-mid",PX_JAPANESE,0,0,0,0},
    {"movie-list","games-list-art",PX_MOVIE,0,0,0,0},
    {"movie-compact","games-compact",PX_MOVIE,0,0,0,0},
    {"movie-gallery","games-gallery",PX_MOVIE,0,0,0,0},
    {"movie-flow","games-flow",PX_MOVIE,0,0,0,0},
    {"games-tests-smash","games-retail",PX_SMASH_TESTS,2,0,0,0},
    {"updates-details-truncated","updates-review",PX_UPDATE_DETAILS,0,0,0,0},
};

/* One page of the run: a render_shell mode, its press- variant, or an extra. */
#define PX_PAGES (2u*PX_COUNT(px_modes)+PX_COUNT(px_extras))
static const struct px_extra *px_page_extra(unsigned page) {
    return page<2u*PX_COUNT(px_modes)?NULL:&px_extras[page-2u*PX_COUNT(px_modes)];
}
static void px_page_name(unsigned page,char *out,size_t capacity) {
    const struct px_extra *extra=px_page_extra(page);
    if(extra) snprintf(out,capacity,"%s",extra->name);
    else snprintf(out,capacity,"%s%s",page&1u?"press-":"",px_modes[page/2u]);
}

struct px_theme {
    struct kui_theme_definition definition;
    struct kui_theme_palette palette;
    struct kui_theme_image images[KUI_THEME_ASSET_COUNT];
    enum kui_theme_asset_status status[KUI_THEME_ASSET_COUNT];
};
static struct px_theme px_themes[PX_LOOKS];

static bool px_read(const char *folder,const char *name,uint8_t *out,size_t capacity,size_t *bytes) {
    char path[512];
    int n=snprintf(path,sizeof(path),"%s/%s",folder,name);
    if(n<0 || (size_t)n>=sizeof(path)) return false;
    FILE *file=fopen(path,"rb");
    if(!file) return false;
    *bytes=fread(out,1,capacity,file);
    bool failed=ferror(file)!=0;
    return !fclose(file) && !failed;
}
/* The same checks the console makes before it publishes a theme image. */
static bool px_load_image(const char *folder,const char *name,enum kui_theme_asset_kind kind,
        struct kui_theme_image *image) {
    unsigned rows=kind==KUI_THEME_HEADER?KUI_THEME_HEADER_HEIGHT:KUI_THEME_HEIGHT;
    size_t payload=(size_t)KUI_THEME_WIDTH*rows*2u,bytes=0;
    uint8_t *raw=malloc(KUI_THEME_IMAGE_HEADER_SIZE+payload+1u);
    uint16_t *pixels=malloc(payload);
    uint32_t expected=0;
    bool ok=raw && pixels && px_read(folder,name,raw,KUI_THEME_IMAGE_HEADER_SIZE+payload+1u,&bytes) &&
        bytes==KUI_THEME_IMAGE_HEADER_SIZE+payload &&
        kui_theme_image_header(raw,KUI_THEME_IMAGE_HEADER_SIZE,kind,bytes,&expected) &&
        kui_crc32(0,raw+KUI_THEME_IMAGE_HEADER_SIZE,payload)==expected;
    if(ok) {
        const uint8_t *wire=raw+KUI_THEME_IMAGE_HEADER_SIZE;
        for(size_t i=0;i<payload/2u;i++) pixels[i]=(uint16_t)(wire[i*2u]|((unsigned)wire[i*2u+1u]<<8));
        *image=(struct kui_theme_image){pixels,KUI_THEME_WIDTH,rows};
    } else free(pixels);
    free(raw);
    return ok;
}
static bool px_load_pack(const struct px_look *look,struct px_theme *theme) {
    static uint8_t manifest[KUI_THEME_MANIFEST_MAX+1u];
    size_t bytes=0;
    const char *id=strrchr(look->pack,'/');
    id=id?id+1:look->pack;
    if(!px_read(look->pack,"theme.ini",manifest,sizeof(manifest),&bytes) ||
       !kui_theme_parse(&theme->definition,id,manifest,bytes)) return false;
    for(unsigned kind=0;kind<KUI_THEME_ASSET_COUNT;kind++) {
        const char *name=theme->definition.assets[kind];
        if(!name[0]) continue;
        if(!strcmp(name,"none")) {theme->status[kind]=KUI_THEME_ASSET_DISABLED;continue;}
        if(!px_load_image(look->pack,name,(enum kui_theme_asset_kind)kind,&theme->images[kind])) return false;
        theme->status[kind]=KUI_THEME_ASSET_READY;
    }
    if(look->backdrop) {
        if(!theme->images[KUI_THEME_SPLASH].pixels) return false;
        theme->images[KUI_THEME_BACKDROP]=theme->images[KUI_THEME_SPLASH];
        theme->status[KUI_THEME_BACKDROP]=KUI_THEME_ASSET_READY;
    }
    struct kui_theme_settings settings;
    kui_theme_settings_default(&settings);
    snprintf(settings.theme_id,sizeof(settings.theme_id),"%s",theme->definition.id);
    kui_theme_effective_palette(&theme->palette,&theme->definition,&settings);
    return true;
}

static struct kui_theme_catalog px_catalog;
static struct kui_theme_image px_thumbnail;
static uint16_t px_thumbnail_pixels[KUI_THEME_THUMB_WIDTH*KUI_THEME_THUMB_HEIGHT];
static uint16_t px_movie[KUI_PREVIEW_WIDTH*KUI_PREVIEW_HEIGHT];
static bool px_splash_off;

static void px_theme_state(struct kui_shell *s,unsigned state) {
    s->theme_loading=state==PX_LOADING;s->theme_failed=state==PX_FAILED;
    s->theme_preview_active=state==PX_PREVIEWED || state==PX_STALE;
    s->theme_preview_stale=state==PX_STALE;
    if(state==PX_EDITED || state==PX_STALE) {
        s->theme_draft.override_mask=1u<<KUI_THEME_ACCENT;
        s->theme_draft.palette.colors[KUI_THEME_ACCENT]=0x33cc88u;s->theme_color_preset=4u;
    }
    s->theme_notice[0]=0;
    if(state==PX_LOADING) strcpy(s->theme_notice,"Loading appearance preview...");
    if(state==PX_FAILED) strcpy(s->theme_notice,"Cannot read the theme. Saved appearance kept.");
}
static void px_appearance(struct kui_shell *s,struct kui_shell_view *v,unsigned row,unsigned packs) {
    static const char *const ids[]={KUI_THEME_FACTORY_ID,"gravy-racer","midnight-forge"};
    static const char *const names[]={"Moonlight Muramasa","Gravy Racer","Midnight Forge"};
    px_catalog.count=0;px_catalog.truncated=false;
    for(unsigned i=0;i<(packs>3u?packs:3u) && i<KUI_THEME_CATALOG_MAX;i++) {
        struct kui_theme_definition *d=&px_catalog.themes[px_catalog.count++];
        kui_theme_definition_default(d);
        if(i<3u) {strcpy(d->id,ids[i]);strcpy(d->name,names[i]);}
        else {snprintf(d->id,sizeof(d->id),"pack-%02u",i);snprintf(d->name,sizeof(d->name),"Installed artwork pack %02u",i);}
        d->banner_only=i==2u;
        d->palette.colors[KUI_THEME_ACCENT]=0xffbe79u-i*0x101010u;
        strcpy(d->assets[KUI_THEME_HEADER],"header.kuiimg");
        if(i!=2u) strcpy(d->assets[KUI_THEME_SPLASH],"splash.kuiimg");
    }
    struct kui_theme_settings settings;
    kui_theme_settings_default(&settings);
    kui_shell_set_theme_preferences(s,&settings);
    s->theme_catalog=&px_catalog;s->page=KUI_SHELL_APPEARANCE;s->theme_selected=row;
    v->busy=v->saving=false;
}
static void px_adjust(const struct px_extra *extra,struct kui_shell *s,struct kui_shell_view *v) {
    switch(extra->kind) {
    case PX_APPEARANCE:
        px_appearance(s,v,extra->row,0);px_theme_state(s,extra->state);
        break;
    case PX_PICKER:
        px_appearance(s,v,extra->row,extra->packs);
        if(extra->packs) strcpy(s->theme_draft.theme_id,px_catalog.themes[extra->packs-2u].id);
        (void)kui_shell_input(s,KUI_SHELL_A,false);
        if(s->page!=KUI_SHELL_THEME_PICKER) {fputs("pixels: the theme picker did not open\n",stderr);_exit(3);}
        v->theme_picker_status=(enum kui_theme_asset_status)extra->state;
        if(extra->detail) {
            for(unsigned i=0;i<PX_COUNT(px_thumbnail_pixels);i++)
                px_thumbnail_pixels[i]=(uint16_t)((((i%KUI_THEME_THUMB_WIDTH)*31u/KUI_THEME_THUMB_WIDTH)<<11) |
                    (((i/KUI_THEME_THUMB_WIDTH)*63u/KUI_THEME_THUMB_HEIGHT)<<5) | ((i*7u)&31u));
            px_thumbnail=(struct kui_theme_image){px_thumbnail_pixels,KUI_THEME_THUMB_WIDTH,extra->detail};
            v->theme_picker_image=&px_thumbnail;
        }
        break;
    case PX_COLORS:
        px_appearance(s,v,KUI_APPEAR_COLORS,0);px_theme_state(s,extra->state);
        s->page=KUI_SHELL_THEME_COLORS;s->theme_color_selected=extra->row;s->theme_color_role=KUI_THEME_ACCENT;
        break;
    case PX_MENU_PREVIEW:
        px_appearance(s,v,extra->row,0);px_theme_state(s,extra->state);
        s->theme_preview_return=KUI_SHELL_APPEARANCE;s->page=KUI_SHELL_THEME_MENU_PREVIEW;
        break;
    case PX_SPLASH_PREVIEW:
        px_appearance(s,v,extra->row,0);px_theme_state(s,extra->state);
        s->theme_preview_return=KUI_SHELL_APPEARANCE;s->page=KUI_SHELL_THEME_SPLASH_PREVIEW;
        px_splash_off=extra->detail!=0;
        break;
    case PX_JAPANESE: {
        /* Katakana, kanji, half-width kana, a full-width digit, a letter the
         * font lacks, a malformed byte and one title too long for its row. */
        static const char *const titles[]={
            "\xe3\x82\xbd\xe3\x83\x8b\xe3\x83\x83\xe3\x82\xaf\xe3\x82\xa2\xe3\x83\x89\xe3\x83\x99\xe3\x83\xb3\xe3\x83\x81\xe3\x83\xa3\xe3\x83\xbc",
            "\xe3\x82\xb7\xe3\x82\xa7\xe3\x83\xb3\xe3\x83\xa0\xe3\x83\xbc \xe4\xb8\x80\xe7\xab\xa0 \xe6\xa8\xaa\xe9\xa0\x88\xe8\xb3\x80",
            "\xef\xbd\xbb\xef\xbd\xb8\xef\xbe\x97\xe5\xa4\xa7\xe6\x88\xa6 Sakura Wars",
            "\xe3\x82\xaf\xe3\x83\xac\xe3\x82\xa4\xe3\x82\xb8\xe3\x83\xbc\xe3\x82\xbf\xe3\x82\xaf\xe3\x82\xb7\xe3\x83\xbc\xef\xbc\x92",
            "Caf\xc3\xa9 de \xe3\x81\xb7\xe3\x82\x88\xe3\x81\xb7\xe3\x82\x88\xe3\x80\x9c\xe3\x82\x93",
            "Broken \xc0\xaf title",
            "\xe3\x83\x90\xe3\x82\xa4\xe3\x82\xaa\xe3\x83\x8f\xe3\x82\xb6\xe3\x83\xbc\xe3\x83\x89 \xe3\x82\xb3\xe3\x83\xbc\xe3\x83\x89:\xe3\x83\x99\xe3\x83\xad\xe3\x83\x8b\xe3\x82\xab \xe5\xae\x8c\xe5\x85\xa8\xe7\x89\x88 Resident Evil Code: Veronica Complete",
            "\xe3\x82\xb0\xe3\x83\xa9\xe3\x83\xb3\xe3\x83\x87\xe3\x82\xa3\xe3\x82\xa2II"};
        for(unsigned i=0;i<s->games_listing.count && i<KUI_GAMES_ROWS;i++)
            snprintf(s->games_listing.entries[i].title,sizeof(s->games_listing.entries[i].title),"%s",titles[i%PX_COUNT(titles)]);
        v->music_title=titles[1];v->inserted_title=titles[0];
        break;
    }
    case PX_MOVIE:
        for(unsigned i=0;i<PX_COUNT(px_movie);i++)
            px_movie[i]=(uint16_t)((((i%KUI_PREVIEW_WIDTH)*31u/KUI_PREVIEW_WIDTH)<<11) |
                (((i/KUI_PREVIEW_WIDTH)*63u/KUI_PREVIEW_HEIGHT)<<5) | ((i/KUI_PREVIEW_WIDTH+i)&31u));
        v->game_preview_frame=px_movie;v->busy=false;
        break;
    case PX_SMASH_TESTS:
        /* Four rows and two lines: the fullest form of Developer tests. */
        s->page=KUI_SHELL_GAMES_TESTS;s->games_tests_from_options=true;s->game_tests_selected=extra->row;
        s->games_loading=false;s->games_detail.stopped=false;s->games_detail.smash_native_child=true;
        if(!kui_shell_games_smash_native_ready(s)) {fputs("pixels: the Smash Pack tests are not ready\n",stderr);_exit(3);}
        break;
    case PX_UPDATE_DETAILS: {
        /* More changed files than the comparison keeps, with long paths. */
        static struct kui_update_changes changes={.known=true,.added=300,.replaced=20,.removed=3,.count=3,.rows={
            {"KUI/loaders/game-boot-general-prefetch-vmu.kui",KUI_UPDATE_CHANGE_REPLACE},
            {"KUI/themes/moonlit-muramasa/variants/an-unusually-long-folder/header.kuiimg",KUI_UPDATE_CHANGE_ADD},
            {"KUI/themes/moonlit-muramasa/variants/an-unusually-long-folder/splash.kuiimg",KUI_UPDATE_CHANGE_REMOVE}}};
        s->update.changes=&changes;s->update_details=true;s->update_detail_page=0;
        s->update.online_info.note_count=0;
        break;
    }
    }
}

static unsigned px_page_now;
static _Alignas(32) uint16_t px_canvas[PX_PIXELS],px_squeezed[PX_PIXELS];
static _Alignas(32) uint16_t px_offset_canvas[PX_PIXELS+1u];
static const struct px_extra *px_extra_now;
static int px_result_fd=-1;
static const char *px_ppm_path;
static unsigned px_ppm_look;

static void px_ppm(unsigned look,const uint16_t *pixels) {
    if(!px_ppm_path || look!=px_ppm_look) return;
    FILE *out=fopen(px_ppm_path,"wb");
    bool ok=out && fprintf(out,"P6\n640 480\n255\n")>0;
    for(unsigned i=0;ok && i<PX_PIXELS;i++) {
        unsigned v=pixels[i];
        unsigned char rgb[3]={(unsigned char)(((v>>11)&31u)*255u/31u),
            (unsigned char)(((v>>5)&63u)*255u/63u),(unsigned char)((v&31u)*255u/31u)};
        ok=fwrite(rgb,1,3,out)==3;
    }
    if(out && fclose(out)) ok=false;
    if(!ok) {fprintf(stderr,"pixels: cannot write %s\n",px_ppm_path);_exit(7);}
}

/* Whatever was on the canvas before must not show: start each draw from noise. */
static void px_noise(uint16_t *pixels,uint32_t seed) {
    uint32_t x=seed*2654435761u+0x9e3779b9u;
    if(!x) x=1u;
    for(unsigned i=0;i<PX_PIXELS;i++) {x^=x<<13;x^=x>>17;x^=x<<5;pixels[i]=(uint16_t)(x>>8);}
}
/* FNV-1a over pixel values. Each step is a bijection of the running value,
 * so two pictures that differ in a single pixel can never share a hash. */
static uint64_t px_hash(const uint16_t *pixels) {
    uint64_t hash=UINT64_C(0xcbf29ce484222325);
    for(unsigned i=0;i<PX_PIXELS;i++) hash=(hash^pixels[i])*UINT64_C(0x100000001b3);
    return hash;
}
static bool px_same_art(const struct px_look *a,const struct px_look *b) {
    return a->backdrop==b->backdrop && (a->pack==b->pack || (a->pack && b->pack && !strcmp(a->pack,b->pack)));
}
/* The footer rule is rows 416 and 417. Text whose ink reaches it is struck
 * through. The lowest ink of the small font, the tail of a g or a j, is in
 * its 16th row, that of the large font in its 24th. */
static bool px_rule_struck;
static void px_rule_check(void *ctx,unsigned x,unsigned y,uint16_t color,const char *text,bool large) {
    (void)ctx;(void)color;
    if(y>=418u || y+(large?24u:16u)<=416u) return;
    char name[96];px_page_name(px_page_now,name,sizeof(name));
    fprintf(stderr,"pixels: %s draws \"%s\" at %u,%u across the footer rule\n",name,text,x,y);
    px_rule_struck=true;
}
static void px_draw(uint16_t *canvas,uint32_t seed,const struct kui_shell *s,const struct kui_shell_view *v,
        kui_shell_text_fn text) {
    px_noise(canvas,seed);
    /* The console's order: background first, then content. */
    kui_shell_draw_background(canvas,s,v);
    kui_shell_draw_content(canvas,s,v,text,NULL);
}
static void px_page(uint16_t *frame_,const struct kui_shell *s,const struct kui_shell_view *v,
        kui_shell_text_fn text,void *ctx) {
    (void)frame_;(void)text;(void)ctx;
    static struct kui_shell adjusted;
    struct kui_shell_view view=*v;
    if(px_extra_now) {
        adjusted=*s;
        px_adjust(px_extra_now,&adjusted,&view);
        s=&adjusted;
    }
    uint64_t hashes[PX_LOOKS];
    for(unsigned i=0;i<PX_LOOKS;i++) {
        const struct px_look *look=&px_looks[i];
        if(look->inset) continue;
        struct kui_shell_view themed=view;
        struct px_theme theme=px_themes[i];
        struct kui_theme_palette palette;
        kui_theme_palette_default(&palette);
        if(look->pack) {
            if(px_splash_off) {
                theme.images[KUI_THEME_SPLASH]=(struct kui_theme_image){0};
                theme.status[KUI_THEME_SPLASH]=KUI_THEME_ASSET_DISABLED;
            }
            palette=theme.palette;
            themed.theme_palette=&theme.palette;themed.theme_images=theme.images;
            themed.theme_asset_status=theme.status;themed.branded_banner=theme.definition.banner_only;
        }
        px_draw(px_canvas,px_page_now*31u+i,s,&themed,i || s->page==KUI_SHELL_THEME_SPLASH_PREVIEW?NULL:px_rule_check);
        if(px_rule_struck) _exit(8);
        hashes[i]=px_hash(px_canvas);
        px_ppm(i,px_canvas);
        /* Again over other noise, two bytes off a four-byte boundary. */
        px_draw(px_offset_canvas+1,px_page_now*37u+i+101u,s,&themed,NULL);
        if(memcmp(px_canvas,px_offset_canvas+1,sizeof(px_canvas))) {
            char name[96];px_page_name(px_page_now,name,sizeof(name));
            fprintf(stderr,"pixels: %s under %s depends on the canvas alignment or on what the canvas\n"
                "held before the draw\n",name,look->name);
            _exit(4);
        }
        for(unsigned k=0;k<PX_LOOKS;k++) if(px_looks[k].inset && px_same_art(look,&px_looks[k])) {
            memcpy(px_squeezed,px_canvas,sizeof(px_canvas));
            kui_viewport_inset(px_squeezed,640,480,px_looks[k].inset,
                kui_theme_rgb565(palette.colors[KUI_THEME_BACKGROUND]));
            hashes[k]=px_hash(px_squeezed);
            px_ppm(k,px_squeezed);
        }
    }
    const uint8_t *out=(const uint8_t *)hashes;
    for(size_t sent=0;sent<sizeof(hashes);) {
        ssize_t n=write(px_result_fd,out+sent,sizeof(hashes)-sent);
        if(n<=0) _exit(5);
        sent+=(size_t)n;
    }
    _exit(0);
}
/* Runs in the child. Returns only when the page was never drawn. */
static void px_child(unsigned page) {
    char mode[96],program[]="render-shell",output[]="unused";
    px_page_now=page;px_extra_now=px_page_extra(page);
    if(px_extra_now) snprintf(mode,sizeof(mode),"%s",px_extra_now->base);
    else px_page_name(page,mode,sizeof(mode));
    char *arguments[]={program,mode,output,NULL};
    (void)px_render_shell(3,arguments);
}

struct px_job {pid_t pid;int fd;unsigned page;};
static uint64_t (*px_results)[PX_LOOKS];
static bool px_reap(const struct px_job *job) {
    uint8_t *in=(uint8_t *)px_results[job->page];
    size_t got=0;
    for(;;) {
        ssize_t n=read(job->fd,in+got,sizeof(px_results[0])-got);
        if(n<=0) break;
        got+=(size_t)n;
    }
    close(job->fd);
    int status=0;
    bool ok=waitpid(job->pid,&status,0)==job->pid && WIFEXITED(status) && !WEXITSTATUS(status) &&
        got==sizeof(px_results[0]);
    if(!ok) {
        char name[96];px_page_name(job->page,name,sizeof(name));
        fprintf(stderr,"FAIL pixels: page %s gave no picture (wait status 0x%x)\n",name,(unsigned)status);
    }
    return ok;
}
int main(int argc,char **argv) {
    bool list=false;
    unsigned jobs=2,first=0,last=PX_PAGES;
    for(int i=1;i<argc;i++) {
        if(!strcmp(argv[i],"--pages")) list=true;
        else if(!strcmp(argv[i],"--jobs") && i+1<argc) jobs=(unsigned)strtoul(argv[++i],NULL,10);
        else if(!strcmp(argv[i],"--ppm") && i+3<argc) {
            for(px_ppm_look=0;px_ppm_look<PX_LOOKS && strcmp(px_looks[px_ppm_look].name,argv[i+1]);) ++px_ppm_look;
            for(first=0;first<PX_PAGES;first++) {
                char name[96];px_page_name(first,name,sizeof(name));
                if(!strcmp(name,argv[i+2])) break;
            }
            if(px_ppm_look==PX_LOOKS || first==PX_PAGES) {
                fprintf(stderr,"pixels: no look %s or no page %s\n",argv[i+1],argv[i+2]);return 2;
            }
            px_ppm_path=argv[i+3];last=first+1u;i+=3;
        } else {
            fprintf(stderr,"Usage: %s [--pages] [--jobs N] [--ppm LOOK PAGE OUT.ppm]\n",argv[0]);return 2;
        }
    }
    if(!jobs) jobs=1;
    if(jobs>16u) jobs=16u;
    for(unsigned i=0;i<PX_LOOKS;i++) if(px_looks[i].pack && !px_load_pack(&px_looks[i],&px_themes[i])) {
        fprintf(stderr,"FAIL pixels: cannot load %s (run from the repository root)\n",px_looks[i].pack);
        return 1;
    }
    px_results=calloc(PX_PAGES,sizeof(*px_results));
    if(!px_results) return 1;
    struct px_job running[16];
    unsigned count=0;
    bool ok=true;
    fflush(NULL);
    for(unsigned page=first;page<last && ok;page++) {
        if(count==jobs) {
            ok=px_reap(&running[0]);
            memmove(running,running+1,--count*sizeof(running[0]));
            if(!ok) break;
        }
        int fds[2];
        if(pipe(fds)) {perror("pipe");ok=false;break;}
        pid_t pid=fork();
        if(pid<0) {perror("fork");ok=false;break;}
        if(!pid) {
            close(fds[0]);
            for(unsigned i=0;i<count;i++) close(running[i].fd);
            px_result_fd=fds[1];
            px_child(page);
            _exit(6);
        }
        close(fds[1]);
        running[count++]=(struct px_job){pid,fds[0],page};
    }
    for(unsigned i=0;i<count;i++) if(!px_reap(&running[i])) ok=false;
    if(!ok) return 1;
    if(px_ppm_path) return 0;
    unsigned wrong=0;
    for(unsigned i=0;i<PX_LOOKS;i++) {
        struct kui_sha256 hash;
        kui_sha256_init(&hash);
        for(unsigned page=0;page<PX_PAGES;page++) {
            char name[96];px_page_name(page,name,sizeof(name));
            uint8_t value[8];
            for(unsigned b=0;b<8u;b++) value[b]=(uint8_t)(px_results[page][i]>>(8u*b));
            kui_sha256_update(&hash,name,strlen(name)+1u);
            kui_sha256_update(&hash,value,sizeof(value));
            if(list) printf("%s %s %016" PRIx64 "\n",px_looks[i].name,name,px_results[page][i]);
        }
        uint8_t digest[32];
        char text[65];
        kui_sha256_digest(&hash,digest);
        for(unsigned b=0;b<32u;b++) snprintf(text+b*2u,3,"%02x",digest[b]);
        if(list) continue;
        bool same=!strcmp(text,px_looks[i].recorded);
        if(!same) ++wrong;
        printf("%s pixels %s: %u pages, digest %s%s%s\n",same?"PASS":"FAIL",px_looks[i].name,
            (unsigned)PX_PAGES,text,same?"":", recorded ",same?"":px_looks[i].recorded);
    }
    free(px_results);
    if(wrong) {
        puts("FAIL pixels: pictures changed. --pages prints one hash per page; compare its output\n"
             "with the parent commit's to see which pages moved.");
        return 1;
    }
    return 0;
}
