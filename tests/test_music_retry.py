#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A failed song read must not silence the menu or confine the rotation.

Runs the actual main.c song helpers against the actual music.c and the real
bundled recordings over simulated time: the audio service and one worker idle
pass every 32 ms, an AICA stream that takes a half ring every 1.3 s, and a card
that fails when told to. Counts the card sessions, because a retry without an
end would open the card for ever and keep the Games library from warming.
"""
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "src/dreamcast/main.c").read_text()


def function(name):
    match = re.search(r"static [^;{}]*\b" + re.escape(name) + r"\([^;{}]*\)\s*\{", SOURCE)
    if not match:
        return ""  # An older source without this helper still runs, and fails.
    depth, end = 1, SOURCE.index("{", match.end() - 1) + 1
    while depth:
        depth += (SOURCE[end] == "{") - (SOURCE[end] == "}")
        end += 1
    return SOURCE[match.start():end]


STATE = "\n".join(re.findall(
    r"^(?:static int music_requested=-1;|static unsigned music_request_generation[^;]*;|static unsigned music_cache_attempted;"
    r"|static uint64_t music_retry_at;|#define MUSIC_\w*TRIES .*)$", SOURCE, re.M))
PRELUDE = r'''
#include "kui/music.h"
#include "kui/games_covers.h"
#include "kui/games_library.h"
#include "kui/shell.h"
#include "kui/games_storage.h"
#include "platform.h"
#include <dc/sound/stream.h>
#include <dc/sound/sound.h>
#include <kos/timer.h>
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint64_t now_ms;
uint64_t timer_ms_gettime64(void) {return now_ms;}
static snd_stream_callback_t callback;static bool streaming;static uint64_t refill;
int snd_stream_init_ex(int channels,size_t bytes) {(void)channels;(void)bytes;return 0;}
void snd_stream_shutdown(void) {}
uint32_t snd_mem_available(void) {return 2097152u;}
snd_stream_hnd_t snd_stream_alloc(snd_stream_callback_t cb,int bytes) {(void)bytes;callback=cb;return 0;}
void snd_stream_destroy(snd_stream_hnd_t h) {(void)h;streaming=false;}
void snd_stream_queue_enable(snd_stream_hnd_t h) {(void)h;}
void snd_stream_queue_disable(snd_stream_hnd_t h) {(void)h;}
void snd_stream_queue_go(snd_stream_hnd_t h) {(void)h;streaming=true;refill=now_ms+1300u;}
void snd_stream_volume(snd_stream_hnd_t h,int level) {(void)h;(void)level;}
void snd_stream_start(snd_stream_hnd_t h,uint32_t rate,int stereo) {(void)h;(void)rate;(void)stereo;}
void snd_stream_start_adpcm(snd_stream_hnd_t h,uint32_t rate,int stereo) {
    (void)h;(void)rate;(void)stereo;int got;callback(0,14336,&got);callback(0,14336,&got);
}
int snd_stream_poll(snd_stream_hnd_t h) {
    (void)h;
    while(streaming && now_ms>=refill) {int got=0;if(!callback(0,14336,&got)) return -3;refill+=1300u;}
    return 0;
}
/* Failures: `track` for reads of one song, `card` for the whole card, `ram`
 * for buffers over a MiB. Each lasts for that many attempts. */
#define EVER 1000000u
static struct {FILE *file;char name[64];unsigned sessions,open,reads;
    unsigned track,track_fails,card_fails,ram_fails;bool absent;} card;
bool kui_sd_connect(void) {
    ++card.sessions;assert(!card.open);
    if(card.card_fails) {--card.card_fails;return false;}
    card.open=1;return true;
}
void kui_sd_disconnect(void) {assert(card.open);card.open=0;}
bool kui_mount(FATFS *fs,kui_log_fn log) {(void)fs;(void)log;return true;}
FRESULT f_mount(FATFS *fs,const TCHAR *path,BYTE opt) {(void)fs;(void)path;(void)opt;return FR_OK;}
FRESULT f_open(FIL *file,const TCHAR *path,BYTE mode) {
    (void)mode;char host[512];snprintf(card.name,sizeof(card.name),"%s",strrchr(path,'/')+1);
    if(card.absent && !strncmp(card.name,"shibuya",7)) return FR_NO_FILE;
    snprintf(host,sizeof(host),"%s/%s",getenv("KUI_MUSIC_DIR"),card.name);
    card.file=fopen(host,"rb");assert(card.file);
    fseek(card.file,0,SEEK_END);memset(file,0,sizeof(*file));file->obj.objsize=(FSIZE_t)ftell(card.file);
    fseek(card.file,0,SEEK_SET);return FR_OK;
}
FRESULT f_read(FIL *file,void *out,UINT bytes,UINT *got) {
    (void)file;++card.reads;*got=0;
    if(card.track_fails && !strcmp(card.name,kui_music_track_file(card.track))) {--card.track_fails;return FR_DISK_ERR;}
    *got=(UINT)fread(out,1,bytes,card.file);return FR_OK;
}
/* A cancelled read of a bundled song continues from its bytes. */
FRESULT f_lseek(FIL *file,FSIZE_t at) {(void)file;return fseek(card.file,(long)at,SEEK_SET)?FR_DISK_ERR:FR_OK;}
FRESULT f_close(FIL *file) {(void)file;fclose(card.file);return FR_OK;}
void *__real_malloc(size_t bytes);
void *__wrap_malloc(size_t bytes);
void *__wrap_malloc(size_t bytes) {
    if(bytes>1048576u && card.ram_fails) {--card.ram_fails;return NULL;}
    return __real_malloc(bytes);
}
/* The parts of main.c around the helpers. */
static int lock,locked;
static void mutex_lock(int *m) {assert(m==&lock && !locked);locked=1;}
static void mutex_unlock(int *m) {assert(m==&lock && locked);locked=0;}
static bool busy,video_preview,cancel_requested;static unsigned pending;
static struct kui_music_status music_snapshot;
static bool games_warm_done;static unsigned warmed;static struct kui_games_page games_idle_rows;
static bool games_warm_cancelled(void) {return false;}
static void games_cache_invalidate(void) {}
#define kui_sd_set_params(mode,crc) ((void)0)
bool kui_games_library_rows(const char *path,const char *search,unsigned offset,unsigned view,
    struct kui_games_page *page,kui_log_fn log,kui_cancel_fn cancel) {
    (void)path;(void)search;(void)offset;(void)view;(void)page;(void)log;(void)cancel;++warmed;return true;
}
void kui_log(const char *format,...) {(void)format;}
bool kui_cd_audio_owns_drive(void) {return false;}
bool kui_games_storage_active(void) {return false;}
enum kui_games_storage_result kui_games_storage_open(kui_log_fn log) {(void)log;return KUI_GAMES_STORAGE_NO_CARD;}
bool kui_games_storage_release(void) {return true;}
/* The folder of the owner's songs has its own test, test_music_folder.py. */
static struct {int step;bool known;char next[2];} music_folder;
static bool music_folder_on(void) {return false;}
static bool music_folder_waiting(void) {return false;}
static bool music_folder_work(const struct kui_music_status *status) {(void)status;return false;}
'''
TESTS = r'''
static struct kui_music_status state(void) {struct kui_music_status s;kui_music_status_copy(&s);return s;}
static unsigned heard;            /* Songs that were audible since the last reset. */
static void run(unsigned seconds) {
    for(uint64_t end=now_ms+seconds*1000u;now_ms<end;now_ms+=32u) {
        kui_music_service();music_idle_work();games_warm_idle_work();
        struct kui_music_status s=state();
        if(s.playing) heard|=1u<<s.current_index;
    }
}
static void boot(unsigned collection) {
    memset(&card,0,sizeof(card));now_ms=5000;heard=0;games_warm_done=false;warmed=0;
    music_requested=-1;music_cache_attempted=0;
    kui_music_init(kui_log);kui_music_set_playlist(collection,KUI_MUSIC_SEQUENCE);
    kui_music_set_config(true,30);
    struct kui_music_status s=state();
    music_requested=(int)s.next_index;++music_request_generation;   /* configure_music at startup */
    publish_music();
}
static unsigned failures;
static void check(bool ok,const char *what) {
    if(!ok) {printf("FAIL %s: heard=0x%04x sessions=%u warmed=%u\n",what,heard,card.sessions,warmed);++failures;}
}
#define SONGS(from,count) (((1u<<(count))-1u)<<(from))
static const struct {unsigned collection,first,songs;const char *name;} sets[]={
    {KUI_MUSIC_NEXT,KUI_MUSIC_CLASSIC,SONGS(6,14),"NeXT"},{KUI_MUSIC_ORIGINAL,0,SONGS(0,6),"Classic"},
    {KUI_MUSIC_ALL,0,SONGS(0,20),"All"}};
int main(void) {
    for(unsigned c=0;c<3;c++) {
        char what[96];
#define NAMED(text) (snprintf(what,sizeof(what),"%s, %s",sets[c].name,text),what)
        /* Without a fault: every song, one card session each while they fit. */
        boot(sets[c].collection);run(30u*60u);
        check(heard==sets[c].songs && warmed==1,NAMED("no fault"));
        unsigned clean=card.sessions;
        /* The first song after boot: one failure, then for ever. */
        boot(sets[c].collection);card.track=sets[c].first;card.track_fails=1;
        run(4);check(!heard && card.sessions==1 && warmed==1,NAMED("the warm-up runs while the first song waits"));
        run(3);check(heard==1u<<sets[c].first,NAMED("the first song plays after one failed read"));
        run(30u*60u);check(heard==sets[c].songs && card.sessions==clean+1u,NAMED("rotation after a failed first song"));
        boot(sets[c].collection);card.track=sets[c].first;card.track_fails=EVER;
        run(22);check(heard && !(heard>>sets[c].first&1u),NAMED("another song plays when the first cannot be read"));
        run(30u*60u);check(heard==(sets[c].songs&~(1u<<sets[c].first)) && EVER-card.track_fails==3,
            NAMED("an unreadable first song is asked for three times and passed over"));
        /* A later song: once, twice, then for ever. */
        for(unsigned at=1;at<4;at+=2) for(unsigned fails=1;fails<=3;fails++) {
            boot(sets[c].collection);card.track=sets[c].first+at;card.track_fails=fails<3?fails:EVER;
            run(30u*60u);
            check(heard==(fails<3?sets[c].songs:sets[c].songs&~(1u<<card.track)),
                NAMED(fails<3?"the whole rotation after a failure that clears":"the rotation passes over an unreadable song"));
            check(card.track_fails==(fails<3?0:EVER-3u),NAMED("tries for one song"));
            check(card.sessions<=clean+3u,NAMED("card sessions with one bad song"));
        }
    }
    /* The card is out at boot: a few sessions, not one every few seconds, and
     * the next request starts afresh. */
    boot(KUI_MUSIC_NEXT);card.card_fails=EVER;run(30u*60u);
    check(!heard && card.sessions==4 && warmed==1 && music_requested==-1,"no card at boot");
    card.card_fails=0;music_step(1);run(2);check(heard,"a new request plays once the card is back");
    /* Pulled while music plays: the song in RAM carries on, L/R tries again. */
    boot(KUI_MUSIC_NEXT);
    while(!heard) {kui_music_service();music_idle_work();now_ms+=32;heard=state().playing;}
    card.card_fails=EVER;unsigned before=card.sessions;heard=0;run(60u*60u);
    check(heard==1u<<6 && state().playing && card.sessions==before+4u,"card pulled during the first song");
    card.card_fails=0;heard=0;music_step(1);run(60u*60u);
    check((heard|1u<<7)==SONGS(6,14) && heard!=(1u<<6),"the rotation returns with the next request");
    /* A press during the pause does not wait for it. */
    boot(KUI_MUSIC_NEXT);card.track=6;card.track_fails=EVER;run(1);music_step(1);run(1);
    check(heard==1u<<7,"a new request does not wait out the old pause");
    /* L/R passes over the song that was given up, and can still reach it. */
    boot(KUI_MUSIC_NEXT);card.track=7;card.track_fails=EVER;run(60);
    check(kui_music_next_index(6,1)==8 && !strcmp(state().next_title,"Electric Summer"),"Next names a song that can play");
    card.track_fails=0;assert(kui_music_load(7,NULL));
    check(kui_music_next_index(6,1)==7,"a song that loads again returns to the cycle");
    kui_music_clear_cache();
    /* Not enough RAM for a buffer over a MiB: passes, or stays. */
    boot(KUI_MUSIC_NEXT);card.ram_fails=2;run(22);check(heard==1u<<6 && card.sessions>=3,"RAM free again after two tries");
    boot(KUI_MUSIC_ALL);card.ram_fails=EVER;run(60u*60u);
    check((heard&SONGS(0,6))==SONGS(0,6) && card.sessions<=6u+4u,"RAM short for the long songs only");
    boot(KUI_MUSIC_NEXT);card.ram_fails=EVER;run(60u*60u);
    check(!heard && card.sessions==4 && warmed==1,"RAM short for ever");
    /* A song this card never had is passed over at once, without a pause. */
    boot(KUI_MUSIC_NEXT);card.absent=true;run(30u*60u);
    check(heard==(SONGS(6,14)&~(1u<<7)) && state().missing_mask==1u<<7,"a missing song");
    /* A drawn first song: always one of the soundtrack, every song of it can
     * come first, the rest of the rotation follows, and 0 draws nothing. */
    for(unsigned c=0;c<3;c++) {
        char what[96];
        unsigned firsts=0,outside=0;
        for(uint32_t seed=1;seed<=400u;seed++) {
            kui_music_first_song(seed);boot(sets[c].collection);
            unsigned first=state().next_index;
            if(first>=KUI_MUSIC_TRACKS || !(sets[c].songs>>first&1u))++outside;else firsts|=1u<<first;
        }
        check(!outside && firsts==sets[c].songs,NAMED("every song can be drawn first, and no other"));
        kui_music_first_song(12345u);boot(sets[c].collection);
        unsigned first=state().next_index;run(8);
        check(heard==1u<<first,NAMED("the drawn song is the first heard"));
        run(40u*60u);check(heard==sets[c].songs,NAMED("the whole rotation after a drawn first song"));
        /* A drawn song that cannot be read: the others play. */
        kui_music_first_song(12345u);boot(sets[c].collection);
        card.track=first;card.track_fails=EVER;run(40u*60u);
        check(heard==(sets[c].songs&~(1u<<first)),NAMED("a drawn song that cannot be read"));
        kui_music_first_song(0);boot(sets[c].collection);
        check(state().next_index==sets[c].first,NAMED("no draw starts at the first song"));
    }
    kui_music_shutdown();assert(!card.open);
    if(failures) {printf("%u checks failed\n",failures);return 1;}
    puts("PASS song read failures: NeXT, Classic and All recover from one or two, pass over an unreadable song after three tries, stop after four in a row, warm-up not held back, L/R starts afresh, RAM shortage");
    return 0;
}
'''
NAMES = ("music_snapshot_store publish_music publish_music_if_ready music_preload_cancelled music_retry_waiting "
         "music_read_failed next_after_missing music_cache music_idle_work music_step games_warm_idle_work").split()

with tempfile.TemporaryDirectory(prefix="kui-music-retry-") as work:
    source = Path(work) / "music_retry.c"
    source.write_text(PRELUDE + STATE + "\n" + "\n".join(function(name) for name in NAMES) + TESTS)
    binary = Path(work) / "music_retry"
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
                    "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-fsanitize=address,undefined",
                    "-fno-omit-frame-pointer", "-I" + str(ROOT / "include"),
                    "-I" + str(ROOT / ".deps/fatfs/source"), "-I" + str(ROOT / "tests/stubs"),
                    "-I" + str(ROOT / "src/dreamcast"),
                    "-I" + str(ROOT / "firmware/kui-wifi/components/kwlink/include"),
                    str(source), *(str(ROOT / p) for p in ("src/apps/music.c", "src/core/data.c",
                                                          "src/apps/wav.c", "src/apps/music_ogg.c")),
                    "-Wl,--wrap=malloc", "-lm", "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True,
                   env=dict(os.environ, KUI_MUSIC_DIR=str(ROOT / "resources/music"),
                            ASAN_OPTIONS="detect_leaks=0", UBSAN_OPTIONS="halt_on_error=1"))
