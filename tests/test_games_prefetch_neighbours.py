#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Turn Games pages with main.c's own idle prefetch over the real cover cache.

The worker functions are taken from main.c and run against games_covers.c and
FatFs on a FAT32 card with a cover record for every game. Only the catalogue,
the lock and the display are stand-ins. It checks which covers of the two
neighbouring pages are read, when, and that a page turn then reads none.
"""
import os
from pathlib import Path
import re
import shlex
import shutil
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
from test_games_library_images import fatfs_source, private_formatter
SOURCE = (ROOT / "src/dreamcast/main.c").read_text()


def function(name):
    match = re.search(r"static [^;{}]*\b" + re.escape(name) + r"\([^;{}]*\)\s*\{", SOURCE)
    if not match:
        return ""
    at, brace = match.start(), SOURCE.index("{", match.end() - 1)
    depth, end = 1, brace + 1
    while depth:
        depth += (SOURCE[end] == "{") - (SOURCE[end] == "}")
        end += 1
    return SOURCE[at:end]


def between(start, last):
    at = SOURCE.index(start)
    return SOURCE[at:SOURCE.index(last, at) + len(last)]


PROGRAM = r'''
#define _POSIX_C_SOURCE 200809L
#define _FILE_OFFSET_BITS 64
#include "kui/games_covers.h"
#include "kui/games_media_storage.h"
#include "kui/games_storage.h"
#include "kui/media.h"
#include "kui/shell.h"
#include "kui/storage.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define GAMES 40u
static FILE *card;
static uint64_t card_blocks;
static struct kui_shell shell;
static int lock,locked;
static bool busy,cd_owned,connected,read_fail,no_rows_block,no_cache,look;
static unsigned total=GAMES,sectors,turn_at,cover_sectors;
static enum {TURN_NONE,TURN_BUSY,TURN_ART,TURN_HOVER,TURN_PAGE} turn_to;
static struct kui_shell_preview_focus games_hover_focus;
static unsigned games_hover_served;
static struct kui_shell_games_art_key games_art_requested,games_art_done;
static bool games_art_request_valid,games_art_done_valid;
static struct kui_games_page games_idle_rows;
static struct {bool art,directory,disabled;} odd[GAMES];
/* Covers asked for by the worker that were not in the cache, in order. */
static unsigned asked[64],asks,calls;

static void mutex_lock(int *m) {assert(m==&lock && !locked);locked=1;}
static void mutex_unlock(int *m) {assert(m==&lock && locked);locked=0;}
static void kui_log(const char *format,...) {(void)format;}
void kui_sd_set_params(unsigned storage,bool crc) {assert(!locked && storage==KUI_STORAGE_AUTO && crc);}
bool kui_cd_audio_owns_drive(void) {return cd_owned;}
unsigned kui_storage_active(void) {return KUI_STORAGE_SCIF;}
static bool games_idle_cancelled(void) {return busy;}
unsigned kui_shell_games_view(const struct kui_shell *s) {return s->games_view;}
bool kui_shell_games_art_same(const struct kui_shell_games_art_key *a,const struct kui_shell_games_art_key *b) {
    return a->generation==b->generation && a->page==b->page && a->row==b->row;
}
static uint64_t blocks(void *ctx) {(void)ctx;return card_blocks;}
static int read_card(void *ctx,uint32_t block,size_t count,uint8_t *data) {
    (void)ctx;
    assert(!locked && block+count<=card_blocks);
    sectors+=(unsigned)count;cover_sectors+=(unsigned)count;
    if(read_fail) return -1;
    if(turn_to!=TURN_NONE && cover_sectors>=turn_at) {
        if(turn_to==TURN_BUSY) busy=true;
        if(turn_to==TURN_ART) ++games_art_requested.generation;
        if(turn_to==TURN_HOVER) {games_hover_focus.due=true;++games_hover_focus.generation;}
        if(turn_to==TURN_PAGE) ++shell.games_page;
        turn_to=TURN_NONE;
    }
    return fseeko(card,(off_t)block*512,SEEK_SET) || fread(data,512u,count,card)!=count ? -1 : 0;
}
static int write_card(void *ctx,uint32_t block,size_t count,const uint8_t *data) {
    (void)ctx;assert(block+count<=card_blocks);
    return fseeko(card,(off_t)block*512,SEEK_SET) || fwrite(data,512u,count,card)!=count ? -1 : 0;
}
static int sync_card(void *ctx) {(void)ctx;return 0;}
static const struct kui_media_ops media={NULL,blocks,read_card,write_card,sync_card};
bool kui_sd_connect(void) {assert(!connected);connected=true;kui_media_set(&media);return true;}
void kui_sd_disconnect(void) {assert(connected);connected=false;kui_media_set(NULL);}

static void game(unsigned n,struct kui_games_entry *e) {
    memset(e,0,sizeof(*e));
    snprintf(e->name,sizeof(e->name),"Game %02u",n);
    snprintf(e->path,sizeof(e->path),"/Games/Game %02u/disc.gdi",n);
    snprintf(e->title,sizeof(e->title),"GAME %02u",n);
    e->directory=odd[n].directory;e->disabled=odd[n].disabled;
    if(odd[n].art) strcpy(e->cover_path,"/KUI/covers/mine.png");
}
static void fill(unsigned offset,unsigned view,struct kui_games_page *out) {
    memset(out,0,sizeof(*out));out->view=view;strcpy(out->root,"/Games");
    for(unsigned n=offset;n<total && out->count<KUI_GAMES_ROWS;n++) game(n,&out->entries[out->count++]);
    out->total=total;out->has_more=offset+out->count<total;
}
bool kui_games_library_rows_query(const char *root,const char *group,unsigned offset,unsigned view,
    const struct kui_games_query *query,struct kui_games_page *out,kui_log_fn log,kui_cancel_fn cancel) {
    assert(!locked && !strcmp(root,"/Games") && !*group && query && log && !(offset%KUI_GAMES_ROWS));
    assert(offset<total); /* Never a page past either end. */
    if(cancel()) return false;
    fill(offset,view,out);return true;
}
void *__real_malloc(size_t bytes);
void *__wrap_malloc(size_t bytes) {
    if(no_rows_block && bytes==sizeof(struct kui_games_page)) return NULL;
    /* The cover cache keeps nothing: its Gallery blocks are pixels and keys. */
    if(no_cache && bytes>2u*KUI_COVER_MEDIUM*KUI_COVER_MEDIUM && bytes<2u*KUI_COVER_LARGE*KUI_COVER_LARGE) return NULL;
    return __real_malloc(bytes);
}
static unsigned number(const struct kui_games_entry *e) {return (unsigned)atoi(e->name+5);}
static bool worker_cover(const struct kui_games_entry *entry,enum kui_cover_size size,uint16_t *pixels,
    struct kui_games_cover_result *out,kui_log_fn log,kui_cancel_fn cancel) {
    assert(!locked && size==kui_games_view_size(shell.games_view));
    cover_sectors=0;++calls;
    bool ok=kui_games_selected_cover(entry,size,pixels,out,log,cancel);
    if(cover_sectors || !ok) {assert(asks<64u);asked[asks++]=number(entry);}
    if(ok && out->cover) assert(pixels[0]==(uint16_t)(0x1000u+number(entry)));
    return ok;
}
#define kui_games_selected_cover worker_cover
@CODE@
#undef kui_games_selected_cover

/* The display side: it releases tiles that no longer match the page. */
static void frame(void) {
    struct kui_shell_view v={0};
    mutex_lock(&lock);games_tiles_snapshot_locked(&v);mutex_unlock(&lock);
}
static void rest(void) {turn_to=TURN_NONE;busy=read_fail=no_rows_block=no_cache=false;look=true;asks=calls=0;}
/* The rows of a page arrive and the selected cover is read for the panel. */
static unsigned turn(unsigned page,unsigned row) {
    static uint16_t panel[KUI_COVER_PIXELS];
    struct kui_games_cover_result result;
    shell.page=KUI_SHELL_GAMES;shell.games_page=page;strcpy(shell.games_path,"/Games");
    fill(page*KUI_GAMES_ROWS,shell.games_view,&shell.games_listing);
    assert(row<shell.games_listing.count);
    ++games_art_requested.generation;games_art_requested.page=page;games_art_requested.row=row;
    games_art_request_valid=true;
    unsigned before=sectors;
    assert(kui_games_selected_cover(&shell.games_listing.entries[row],kui_games_view_size(shell.games_view),
        panel,&result,kui_log,NULL));
    games_art_done=games_art_requested;games_art_done_valid=true;
    frame();
    return sectors-before;
}
static bool shown(unsigned n) {return n/KUI_GAMES_ROWS==shell.games_page;}
/* Idle passes until the page on screen is complete; returns the card reads. */
static unsigned complete(void) {
    unsigned before=sectors;
    asks=0;
    assert(games_prefetch_idle_work());
    for(unsigned i=0;i<asks;i++) assert(shown(asked[i]));
    if(shell.games_view==KUI_GAMES_VIEW_COMPACT || shell.games_view==KUI_GAMES_VIEW_GALLERY)
        for(unsigned r=0;r<shell.games_listing.count;r++)
            assert(games_tile_info[r].published && !strcmp(games_tile_info[r].path,shell.games_listing.entries[r].path));
    return sectors-before;
}
/* Idle passes until the worker has nothing left. Each reads one cover at
 * most, none of them from the page on screen, and draws nothing. */
static unsigned settle(void) {
    unsigned before=sectors,passes=0;
    games_tiles_changed=false;asks=calls=0;
    for(;;) {
        unsigned a=asks,c=calls;
        if(!games_prefetch_idle_work()) break;
        assert(asks<=a+1u && calls<=c+1u && ++passes<=17u && !games_tiles_changed);
        if(asks>a) assert(!shown(asked[a]));
    }
    assert(games_prefetch.step==GAMES_PREFETCH_DONE);
    unsigned still=sectors;
    for(unsigned i=0;i<5u;i++) assert(!games_prefetch_idle_work());
    assert(still==sectors);
    /* Every cover of the page on screen is still in memory. Looking counts as
     * a use, so the page walks do without it. */
    static uint16_t panel[KUI_COVER_PIXELS];struct kui_games_cover_result result;
    if(look) for(unsigned r=0;r<shell.games_listing.count;r++) if(!shell.games_listing.entries[r].cover_path[0])
        assert(kui_games_selected_cover(&shell.games_listing.entries[r],kui_games_view_size(shell.games_view),
            panel,&result,kui_log,NULL));
    assert(still==sectors);
    return still-before;
}
static void expect(const char *numbers) {
    char got[256]="";
    for(unsigned i=0;i<asks;i++) snprintf(got+strlen(got),sizeof(got)-strlen(got),"%s%u",i?" ":"",asked[i]);
    if(strcmp(got,numbers)) {fprintf(stderr,"read '%s', expected '%s'\n",got,numbers);abort();}
}
static void fresh(unsigned view,unsigned page) {
    rest();kui_games_covers_content_clear();games_prefetch_reset();memset(odd,0,sizeof(odd));
    games_hover_focus.due=false;total=GAMES;shell.games_view=view;
    (void)turn(page,0);(void)complete();
}
static const char *const names[KUI_GAMES_VIEW_COUNT]={"List","Compact","Gallery","Flow"};
static void measure(unsigned view) {
    fresh(view,2);look=false;(void)settle();
    unsigned landing=view==KUI_GAMES_VIEW_FLOW?7u:0u,panel[2],page[2],after[2];
    panel[0]=turn(3,0);page[0]=complete();after[0]=settle();
    panel[1]=turn(2,landing);page[1]=complete();after[1]=settle();
    printf("Page turn, %s: forwards %u sectors for the selected cover, %u more for the page, %u afterwards; "
        "back %u, %u, %u\n",names[view],panel[0],page[0],after[0],panel[1],page[1],after[1]);
    fflush(stdout);
}
static void views(void) {
    /* Compact and Gallery: both neighbours whole, so a turn reads nothing
     * and then only the one new neighbour follows. */
    for(unsigned view=KUI_GAMES_VIEW_COMPACT;view<=KUI_GAMES_VIEW_GALLERY;view++) {
        fresh(view,2);look=false;(void)settle();expect("24 25 26 27 28 29 30 31 8 9 10 11 12 13 14 15");
        assert(!turn(3,5) && !complete());expect("");
        (void)settle();expect("32 33 34 35 36 37 38 39");
        assert(!turn(2,0) && !complete());(void)settle();
        /* Compact still holds page 1; Gallery dropped it for page 4. */
        expect(view==KUI_GAMES_VIEW_COMPACT?"":"8 9 10 11 12 13 14 15");
        assert(!turn(1,0) && !complete());(void)settle();expect("0 1 2 3 4 5 6 7");
    }
    /* List and Flow: only the row the selection lands on. */
    fresh(KUI_GAMES_VIEW_LIST,2);(void)settle();expect("24 8");
    assert(!turn(3,0));
    fresh(KUI_GAMES_VIEW_LIST,2);(void)settle();assert(!turn(1,0));
    fresh(KUI_GAMES_VIEW_FLOW,2);(void)settle();expect("24 15");
    assert(!turn(3,0));
    fresh(KUI_GAMES_VIEW_FLOW,2);(void)settle();assert(!turn(1,7));
    /* Large covers looked at since (a game's details) are newer in the cache
     * than the page on screen. Its covers still outlast them. */
    fresh(KUI_GAMES_VIEW_GALLERY,2);
    for(unsigned n=34;n<39u;n++) {
        static uint16_t large[KUI_COVER_PIXELS];
        struct kui_games_cover_result result;struct kui_games_entry e;
        game(n,&e);assert(kui_games_selected_cover(&e,KUI_COVER_SIZE_LARGE,large,&result,kui_log,NULL) && result.cover);
    }
    (void)settle();expect("24 25 26 27 28 29 30 31 8 9 10 11 12 13 14 15");
    /* The ends of the library, a short last page and a single page. */
    fresh(KUI_GAMES_VIEW_GALLERY,0);(void)settle();expect("8 9 10 11 12 13 14 15");
    fresh(KUI_GAMES_VIEW_GALLERY,4);(void)settle();expect("24 25 26 27 28 29 30 31");
    fresh(KUI_GAMES_VIEW_FLOW,0);(void)settle();expect("8");
    fresh(KUI_GAMES_VIEW_FLOW,4);(void)settle();expect("31");
    rest();fresh(KUI_GAMES_VIEW_COMPACT,1);total=19;(void)turn(1,0);(void)settle();
    expect("16 17 18 0 1 2 3 4 5 6 7");
    fresh(KUI_GAMES_VIEW_GALLERY,1);total=8;(void)turn(0,0);(void)complete();
    assert(!settle());expect("");
}
static void stops(void) {
    /* A tile slot that still shows the old page keeps the work at this page. */
    fresh(KUI_GAMES_VIEW_GALLERY,2);
    games_prefetch_reset();strcpy(games_tile_info[3].name,"old");
    asks=0;for(unsigned i=0;i<4u;i++) assert(games_prefetch_idle_work());
    expect("");assert(games_prefetch.step==GAMES_PREFETCH_ART);
    frame();(void)complete();(void)settle();expect("24 25 26 27 28 29 30 31 8 9 10 11 12 13 14 15");
    /* Each kind of request, before a neighbour's read and part-way into it:
     * at most that one cover is finished, the step stays and the same game is
     * read later. */
    for(unsigned kind=TURN_BUSY;kind<=TURN_HOVER;kind++) for(unsigned when=0;when<2u;when++) {
        fresh(KUI_GAMES_VIEW_GALLERY,2);asks=0;
        assert(games_prefetch_idle_work());expect("24");
        unsigned step=games_prefetch.step,before=sectors;
        if(!when) {
            if(kind==TURN_BUSY) busy=true;
            if(kind==TURN_ART) ++games_art_requested.generation;
            if(kind==TURN_HOVER) {games_hover_focus.due=true;++games_hover_focus.generation;}
            for(unsigned i=0;i<3u;i++) (void)games_prefetch_idle_work();
            assert(sectors==before);
        } else {
            turn_to=kind;turn_at=8;
            assert(games_prefetch_idle_work() && turn_to==TURN_NONE && sectors-before<=45u);
            before=sectors;
            for(unsigned i=0;i<3u;i++) (void)games_prefetch_idle_work();
            assert(sectors==before);
        }
        assert(games_prefetch.step==step);
        busy=false;games_art_done=games_art_requested;games_hover_served=games_hover_focus.generation;
        asks=0;assert(games_prefetch_idle_work());expect("25");
        (void)settle();games_hover_focus.due=false;
    }
    /* The page changes under a read: the new page starts from the beginning. */
    fresh(KUI_GAMES_VIEW_GALLERY,2);turn_to=TURN_PAGE;turn_at=8;asks=0;
    assert(games_prefetch_idle_work());expect("24");
    (void)turn(3,0);(void)complete();
    assert(games_prefetch.page==3u);(void)settle();
}
static void ends(void) {
    /* A card that cannot be read, or no memory for the rows: no more work. */
    fresh(KUI_GAMES_VIEW_GALLERY,2);read_fail=true;asks=0;
    assert(games_prefetch_idle_work());expect("24");
    unsigned before=sectors;
    for(unsigned i=0;i<5u;i++) assert(!games_prefetch_idle_work());
    assert(sectors==before && games_prefetch.step==GAMES_PREFETCH_DONE);
    fresh(KUI_GAMES_VIEW_GALLERY,2);no_rows_block=true;asks=0;before=sectors;
    assert(games_prefetch_idle_work() && !games_prefetch_idle_work());
    expect("");assert(sectors==before);
    /* An assigned picture, a folder and a game that cannot start are passed over. */
    fresh(KUI_GAMES_VIEW_GALLERY,2);
    odd[25].art=odd[26].directory=odd[27].disabled=odd[15].art=true;
    calls=0;(void)settle();expect("24 28 29 30 31 8 9 10 11 12 13 14");assert(calls==12);
    /* A cache that keeps nothing still ends: one read a neighbour. */
    fresh(KUI_GAMES_VIEW_GALLERY,2);kui_games_covers_content_clear();no_cache=true;look=false;
    (void)settle();expect("24 25 26 27 28 29 30 31 8 9 10 11 12 13 14 15");
    rest();
}
static void write_cards(void) {
    static uint8_t file[KUI_COVER_FILE_BYTES];
    static FATFS fs;
    kui_media_set(&media);assert(f_mount(&fs,"0:",1)==FR_OK);
    assert(f_mkdir("0:/KUI")==FR_OK && f_mkdir(KUI_GAMES_COVERS_FOLDER)==FR_OK);
    for(unsigned n=0;n<GAMES;n++) {
        struct kui_cover_record record={.source=KUI_COVER_SOURCE_DISC};
        snprintf(record.gdi_path,sizeof(record.gdi_path),"/Games/Game %02u/disc.gdi",n);
        snprintf(record.title,sizeof(record.title),"GAME %02u",n);
        assert(kui_cover_header_encode(file,&record));
        uint16_t colour=(uint16_t)(0x1000u+n);
        for(size_t i=KUI_COVER_HEADER_BYTES;i<sizeof(file);i+=2u) {file[i]=(uint8_t)colour;file[i+1u]=(uint8_t)(colour>>8);}
        char path[96];snprintf(path,sizeof(path),KUI_GAMES_COVERS_FOLDER "/Game %02u.kcv",n);
        FIL out;UINT got;
        assert(f_open(&out,path,FA_WRITE|FA_CREATE_ALWAYS)==FR_OK);
        assert(f_write(&out,file,sizeof(file),&got)==FR_OK && got==sizeof(file) && f_close(&out)==FR_OK);
    }
    assert(f_mount(NULL,"0:",0)==FR_OK);kui_media_set(NULL);
}
int main(int argc,char **argv) {
    assert(argc==2);
    card=fopen(argv[1],"r+b");assert(card && !fseeko(card,0,SEEK_END));
    card_blocks=(uint64_t)ftello(card)/512u;assert(card_blocks);
    write_cards();
    kui_games_storage_hold(true);
    for(unsigned view=0;view<KUI_GAMES_VIEW_COUNT;view++) measure(view);
    views();stops();ends();
    mutex_lock(&lock);games_tiles_free_locked();mutex_unlock(&lock);
    kui_games_covers_cache_clear();assert(kui_games_storage_release() && !connected);
    assert(!fclose(card));
    puts("PASS Games page turns: neighbours' covers read one a pass after the page on screen, only what a turn shows, "
        "yielding at once, no cover on screen dropped, no read at the turn");
    return 0;
}
'''
CODE = "\n".join([
    between("#define GAMES_PREFETCH_ART", "static uint16_t games_prefetch_pixels[KUI_COVER_PIXELS];"),
    between("#define GAMES_TILE_BYTES", "static bool games_tiles_changed,games_tiles_invalid;"),
    *map(function, ("games_prefetch_reset", "games_tiles_free_locked", "games_tiles_snapshot_locked",
                    "games_prefetch_current", "games_prefetch_cancelled", "games_prefetch_rows", "games_tile_publish",
                    "games_prefetch_side", "games_prefetch_near", "games_prefetch_idle_work"))])
SOURCES = ("apps/compact_cover apps/cover_image apps/cover_jpeg apps/cover_png_rows apps/game_launch_settings_file "
           "apps/game_profile_file apps/games apps/games_covers apps/games_storage core/clock core/command core/data "
           "core/destination core/diskio core/game_cover core/game_image core/game_launch_settings core/game_metadata "
           "core/game_profile core/game_ram_patches core/hash core/japanese_text core/lzo1x core/pvr_texture "
           "core/retail_image core/smash_native_child core/storage_probe core/zso").split()


def main():
    cc = shlex.split(os.environ.get("CC", "cc"))
    with tempfile.TemporaryDirectory(prefix="kui-games-neighbours-") as work:
        base = Path(work)
        image, program, binary, inflate = base / "card.img", base / "turn.c", base / "turn", base / "miniz.o"
        with image.open("wb") as stream:
            stream.truncate(2200 * 1024 * 1024)  # Sparse; 32 KiB clusters, as on an SD card.
        mkfs = shutil.which("mkfs.fat")
        if mkfs:
            subprocess.run([mkfs, "-F", "32", "-s", "64", str(image)], check=True, stdout=subprocess.DEVNULL)
        else:
            subprocess.run([str(private_formatter(base)), "fat32", str(image)], check=True)
        program.write_text(PROGRAM.replace("@CODE@", CODE))
        subprocess.run([*cc, "-O2", "-std=c11", "-DMINIZ_NO_ARCHIVE_APIS", "-DMINIZ_NO_STDIO", "-DMINIZ_NO_TIME", "-c",
                        str(ROOT / "third_party/miniz/miniz.c"), "-o", str(inflate)], check=True)
        subprocess.run([*cc, "-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-Wpedantic",
                        "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-fno-omit-frame-pointer",
                        "-Iinclude", "-I" + str(fatfs_source()), "-Ifirmware/kui-wifi/components/kwlink/include",
                        "-Isrc/dreamcast", str(program), *(f"src/{name}.c" for name in SOURCES),
                        "third_party/tjpgd/tjpgd.c", str(fatfs_source() / "ff.c"), str(fatfs_source() / "ffunicode.c"),
                        str(inflate), "-Wl,--wrap=malloc", "-lm", "-o", str(binary)], cwd=ROOT, check=True)
        subprocess.run([str(binary), str(image)], check=True,
                       env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0", UBSAN_OPTIONS="halt_on_error=1"))


main()
