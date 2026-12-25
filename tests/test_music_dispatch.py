#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replay the actual main.c song step and preload helpers.

music_step must never wait for the audio mutex: it reads the published
snapshot, asks the audio service for a cached song and leaves an uncached one
to the worker, continuing rapid presses from the newest request. music_cache
reads through the open Games storage session instead of unmounting it, and
only an unexplained failure gives that session up. The helpers are extracted
verbatim and run with ASan/UBSan against recording stubs.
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
    """Return the definition (not a forward declaration) of a static function."""
    match = re.search(r"static [^;{}]*\b" + re.escape(name) + r"\([^;{}]*\)\s*\{", SOURCE)
    assert match, name
    at = match.start()
    brace = SOURCE.index("{", match.end() - 1)
    depth, end = 1, brace + 1
    while depth:
        depth += (SOURCE[end] == "{") - (SOURCE[end] == "}")
        end += 1
    return SOURCE[at:end]


def block(start, after=""):
    i = SOURCE.index(start, SOURCE.index(after))
    end = SOURCE.index("{", i) + 1
    depth = 1
    while depth:
        depth += (SOURCE[end] == "{") - (SOURCE[end] == "}")
        end += 1
    return SOURCE[i:end]


assert "music.enabled && !music.loaded" not in function("games_warm_idle_work")
assert "bool paused_music=mutation && music.playing" in SOURCE
PROGRAM = r'''
#include "kui/music.h"
#include "kui/shell.h"
#include "kui/games_storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int lock,locked;
static void mutex_lock(int *m) {assert(m==&lock && !locked);locked=1;}
static void mutex_unlock(int *m) {assert(m==&lock && locked);locked=0;}
static struct kui_music_status music_snapshot,live;
''' + function("music_silent_reason") + r'''
/* The reason takes the title's place only while music that is on is silent. */
static void silent_reason(void) {
    char out[128];
    music_snapshot=(struct kui_music_status){.enabled=true,.volume=30u,.problem=true,
        .message="Not enough RAM; previous song retained"};
    music_silent_reason(out,sizeof(out));assert(!strcmp(out,"Not enough RAM"));
    music_snapshot.playing=true;music_silent_reason(out,sizeof(out));assert(!out[0]);
    music_snapshot.playing=false;music_snapshot.volume=0;music_silent_reason(out,sizeof(out));assert(!out[0]);
    music_snapshot.volume=30u;music_snapshot.enabled=false;music_silent_reason(out,sizeof(out));assert(!out[0]);
    music_snapshot.enabled=true;music_snapshot.problem=false;music_silent_reason(out,sizeof(out));assert(!out[0]);
    music_snapshot=(struct kui_music_status){0};
}
static int music_requested=-1;
static unsigned music_request_generation,music_cache_attempted;
static uint64_t music_retry_at,now_ms=1000;
static uint64_t timer_ms_gettime64(void) {return now_ms;}
static unsigned skips;
/* The folder of the owner's songs has its own test, test_music_folder.py. */
static struct {unsigned generation;int step;bool known;char next[2];} music_folder;
static bool music_folder_on(void) {return false;}
static bool music_folder_waiting(void) {return false;}
void kui_music_skip(unsigned index) {assert(!locked);++skips;live.skipped_mask|=1u<<index;}
const char *kui_music_track_name(unsigned index) {(void)index;return "song";}
static unsigned requests,request_index,request_number,publishes,status_copies;
static unsigned mounted_reads,own_reads,releases,opens;
static bool session_active,session_ok=true,cache_ok=true,mark_missing,cancelled;
static void kui_log(const char *format,...) {(void)format;}
/* The control path must not touch the audio mutex in any form. */
unsigned kui_music_next_index_in(const struct kui_music_status *s,unsigned current,int direction) {
    assert((locked && s==&music_snapshot) || (!locked && s!=&music_snapshot));
    unsigned count=s->cached_mask>>KUI_MUSIC_CUSTOM_INDEX&1u?KUI_MUSIC_TRACKS+1u:KUI_MUSIC_TRACKS;
    return direction<0?(current+count-1u)%count:(current+1u)%count;
}
void kui_music_request_select(unsigned index,unsigned number) {
    assert(!locked && number);++requests;request_index=index;request_number=number;
}
static void publish_music_if_ready(void) {assert(!locked);++publishes;}
void kui_music_status_copy(struct kui_music_status *out) {assert(!locked);++status_copies;*out=live;}
/* Worker-side storage stubs. */
static bool music_preload_cancelled(void) {return cancelled;}
bool kui_games_storage_active(void) {return session_active;}
enum kui_games_storage_result kui_games_storage_open(kui_log_fn log) {
    (void)log;assert(session_active);++opens;return session_ok?KUI_GAMES_STORAGE_OK:KUI_GAMES_STORAGE_NO_MOUNT;
}
bool kui_games_storage_release(void) {++releases;session_active=false;return true;}
static bool cache_result(unsigned index) {
    if(!cache_ok && mark_missing) live.missing_mask|=1u<<index;
    return cache_ok;
}
bool kui_music_cache_menu_mounted(unsigned index,kui_cancel_fn cancel) {
    assert(cancel==music_preload_cancelled && session_active);++mounted_reads;return cache_result(index);
}
bool kui_music_cache_menu(unsigned index,kui_cancel_fn cancel) {
    assert(cancel==music_preload_cancelled && !session_active);++own_reads;return cache_result(index);
}
''' + function("music_step") + "\n" + function("music_cache") + r'''

/* Exercise the worker's settings and player-result publications with an
 * empty settings volume and a session-only music selection. */
static struct kui_system_settings system_current,system_pending,settings_current,stored;
static enum kui_system_feedback system_feedback;
static char system_note[128];
static bool system_ok,system_loaded,startup_finished=true,write_failed,cd_owned;
static unsigned system_generation,config_calls,cd_volume,connections;
static void publish_music(void) {music_snapshot=live;}
static bool music_folder_work(const struct kui_music_status *status) {(void)status;return false;}
void kui_music_set_config(bool enabled,unsigned volume) {
    assert(!locked);++config_calls;live.enabled=enabled;live.volume=volume;if(!enabled) live.playing=false;
}
static unsigned selects;
bool kui_music_select_cached(unsigned index) {
    assert(locked && (live.cached_mask&(1u<<index)));
    ++selects;live.current_index=index;return true;
}
void kui_music_resume(void) {assert(!locked);live.playing=live.enabled && live.loaded;}
void kui_cd_audio_set_volume(unsigned level) {cd_volume=level;}
bool kui_cd_audio_owns_drive(void) {return cd_owned;}
void kui_system_settings_default(struct kui_system_settings *s) {
    *s=(struct kui_system_settings){.show_memory=true,.music_volume=75};
}
bool kui_system_settings_load(struct kui_system_settings *s,bool legacy,kui_log_fn log) {
    (void)legacy;(void)log;kui_system_settings_default(s);return true;
}
bool kui_system_settings_save(const struct kui_system_settings *s,kui_log_fn log) {
    (void)log;if(write_failed) return false;stored=*s;return true;
}
#define kui_sd_set_params(mode,crc) ((void)0)
#define kui_sd_connect() (++connections,true)
#define kui_sd_disconnect() ((void)0)
#define kui_mount(fs,log) ((void)(fs),true)
#define kui_games_scan_log_show(log) ((void)0)
static bool kui_cancelled(void) {return false;}
#define theme_startup_load() assert(0)
/* Startup runs in test_startup_first_frame.py. Normal settings work must
 * never touch the game cursor or VMU preferences. */
static struct kui_games_selection games_selection_loaded,games_selection_requested;
static unsigned games_selection_generation,games_selection_saved,games_selection_request;
static struct {unsigned vmu_emulation_generation;bool vmu_emulation_background;} shell;
static struct {unsigned generation,slot;bool ok,enabled;} vmu_tools_preference;
static bool vmu_tools_warm_ready;
#define kui_games_selection_default(s) ((void)(s),assert(0))
#define kui_games_selection_load(s,log) ((void)(s),assert(0),false)
#define kui_vmu_emulation_settings_load_full(on,slot,log) (assert(0),false)
#define f_mount(fs,root,mode) FR_OK
#include "storage_session.h"
''' + "\n".join(re.findall(r"^#define MUSIC_\w*TRIES .*$", SOURCE, re.M)) + "\n" + function("music_retry_waiting") + "\n" + function("music_read_failed") + "\n" + function("next_after_missing") + "\n" + function("music_idle_work") + "\n" + function("configure_music") + "\n" + function("system_transfer") + "\n" + function("system_operation") + r'''
static unsigned cd_track_pending=3,cd_publications;
static bool cd_failure;
static struct kui_cd_audio_status cd;
void kui_music_pause(void) {live.playing=false;live.paused=live.loaded;}
void kui_cd_audio_status_copy(struct kui_cd_audio_status *out) {*out=cd;}
void kui_cd_audio_run(enum kui_cd_audio_action action,unsigned track,struct kui_cd_audio_status *out,
                      kui_log_fn log,kui_cancel_fn cancel) {
    (void)log;(void)cancel;assert(!out && track==cd_track_pending);
    cd.playing=!cd_failure && (action==KUI_CD_AUDIO_PLAY || action==KUI_CD_AUDIO_RESUME);
    cd.paused=action==KUI_CD_AUDIO_PAUSE;
    cd_owned=cd.playing || cd.paused;
}
static void publish_cd_audio(void) {++cd_publications;}
static void cd_action(int action) {
    ''' + block("if(action>=49 && action<=53) {\n                if(action==50 || action==52) {") + r'''
}
static void cd_settings(void) {
    unsigned generation=system_generation;
    system_pending=system_current;
    system_pending.show_memory=!system_current.show_memory;
    bool edit=system_pending.show_memory;
    music_requested=3;
    cd_action(50);
    assert(cd_owned && cd_volume==system_current.music_volume && live.enabled && !live.playing);
    assert(!system_current.music_enabled && music_requested==-1 && system_generation==generation);
    cd_action(51);cd_action(52);
    assert(cd_volume==system_current.music_volume && cd.playing);
    cd_failure=true;cd_action(50);
    assert(!cd.playing && cd_publications==4 && system_generation==generation);
    assert(system_pending.show_memory==edit && !system_pending.music_enabled);
    system_operation(true);
    assert(stored.show_memory==edit && !stored.music_enabled);
    puts("PASS standalone CD: independent playback publication, gain survives Pause/Resume and edits survive both Play outcomes");
}
static void preferences(void) {
    enum kui_shell_action requested=KUI_SHELL_LOAD_SYSTEM;
    ''' + block("if(requested==KUI_SHELL_LOAD_SYSTEM && system_loaded)") + r'''
    assert(requested==KUI_SHELL_LOAD_SYSTEM);
    system_operation(false);
    assert(system_ok && system_loaded && !live.enabled && connections==1u && config_calls==1u);
    unsigned generation=system_generation;
    live.enabled=live.loaded=live.playing=true;
    music_requested=2;
    const struct kui_app_status result={.passed=true};
    ''' + block("if(result.passed)", "if(files_music) files_song_result(&result);") + r'''
    assert(!system_current.music_enabled && generation==system_generation && music_requested==-1);
    for(unsigned paused=0;paused<=1;paused++) {
        live.playing=!paused;
        requested=KUI_SHELL_LOAD_SYSTEM;
        unsigned before=connections;
        ''' + block("if(requested==KUI_SHELL_LOAD_SYSTEM && system_loaded)") + r'''
        assert(requested==KUI_SHELL_NONE && before==connections);
        system_pending=system_current;
        system_pending.show_memory=!system_pending.show_memory;
        system_operation(true);
        assert(stored.show_memory==system_current.show_memory && !stored.music_enabled);
        assert(live.enabled && live.playing==!paused && config_calls==1u);
    }
    system_pending.music_volume=60;
    write_failed=true;system_operation(true);
    assert(!system_ok && live.volume==75 && config_calls==1u);
    write_failed=false;system_operation(true);
    assert(live.volume==60 && live.enabled && !live.playing && !stored.music_enabled);
    live.playing=true;
    int action=21;
    ''' + block("if(action==21) {\n                static const unsigned levels[]") + r'''
    assert(live.volume==75 && live.playing && stored.music_enabled);
    write_failed=true;
    ''' + block("if(action==21) {\n                static const unsigned levels[]") + r'''
    assert(!system_ok && system_feedback==KUI_SYSTEM_NOTICE && strstr(system_note,"not saved"));
    assert(live.volume==100 && live.playing && stored.music_volume==75 && system_current.music_volume==75);
    /* Saving an unrelated draft later must not persist the unconfirmed gain. */
    write_failed=false;
    system_pending=system_current;system_pending.show_memory=!system_current.show_memory;
    system_operation(true);
    assert(system_ok && live.volume==100 && stored.music_volume==75 && system_current.music_volume==75);
    music_requested=3;system_pending=system_current;system_pending.music_enabled=false;
    system_operation(true);
    assert(!live.enabled && !live.playing && music_requested==-1);
    puts("PASS music preferences: open without a second load, session Play and Pause survive display edits, volume retry, explicit Home save and Off");
}
int main(void) {
    silent_reason();
    /* Cached: one request to the audio service, nothing waits for audio. */
    music_step(1);assert(music_requested==-1 && !requests && !locked);
    music_snapshot.enabled=true;
    music_step(-1);assert(music_requested==-1 && !requests && !locked);
    music_snapshot.volume=40;
    music_snapshot.current_index=1;music_snapshot.cached_mask=0x3fu;
    music_step(1);
    assert(music_requested==2 && requests==1 && request_index==2 && request_number==music_request_generation);
    assert(publishes==1 && !status_copies && !locked);
    /* A rapid second press continues from the newest request, not the stale snapshot. */
    music_step(1);
    assert(music_requested==3 && requests==2 && request_index==3 && request_number==music_request_generation);
    music_step(-1);music_step(-1);music_step(-1);
    assert(music_requested==0 && request_index==0 && requests==5 && !status_copies);
    /* Uncached: supersede the queued request, leaving all reads to the worker. */
    music_snapshot.cached_mask=0x01u;
    music_step(1);assert(music_requested==1 && requests==6 && request_index==1 && publishes==6);
    /* The request number skips zero when the generation wraps. */
    music_snapshot.cached_mask=0x3fu;music_requested=-1;music_request_generation=UINT32_MAX;
    music_step(1);assert(request_number==1u && music_request_generation==1u && music_requested==2);
    /* A retained custom song joins the cycle from the snapshot. */
    music_snapshot.cached_mask=(1u<<(KUI_MUSIC_CUSTOM_INDEX+1u))-1u;music_requested=KUI_MUSIC_TRACKS-1u;
    music_step(1);assert(music_requested==KUI_MUSIC_CUSTOM_INDEX && request_index==KUI_MUSIC_CUSTOM_INDEX);

    /* Preload with the Games session open: read through it, keep it. */
    session_active=true;
    assert(music_cache(2) && mounted_reads==1 && !own_reads && !releases && opens==1);
    /* A missing song keeps the session; any other failure gives it up. */
    cache_ok=false;mark_missing=true;
    assert(!music_cache(3) && mounted_reads==2 && !releases && session_active && status_copies==1);
    mark_missing=false;
    assert(!music_cache(4) && mounted_reads==3 && releases==1 && !session_active);
    /* A cancelled preload is not treated as a storage failure. */
    session_active=true;cancelled=true;
    assert(!music_cache(1) && mounted_reads==4 && releases==1 && session_active);
    cancelled=false;cache_ok=true;
    /* A session that cannot be reopened is released and music mounts alone. */
    session_ok=false;
    assert(music_cache(5) && own_reads==1 && releases==2 && mounted_reads==4);
    /* No session: the original connect/mount/release path. */
    session_ok=true;
    assert(music_cache(0) && own_reads==2 && releases==3 && opens==5);
    /* The worker may run before the audio mailbox has been consumed.
     * A custom file must never enter the bundled-only cache routine. */
    unsigned prior=own_reads;
    live=music_snapshot;live.enabled=true;live.volume=40u;
    music_idle_work();
    assert(live.current_index==KUI_MUSIC_CUSTOM_INDEX && selects==1 && music_requested==-1 && own_reads==prior);
    live=(struct kui_music_status){.enabled=true,.volume=50u,.invalid_mask=1u<<6};
    cache_ok=false;music_requested=6;
    music_idle_work();assert(music_requested==7 && own_reads==prior+1u);
    /* An unexplained failure keeps the request, but not at every idle pass. */
    music_idle_work();assert(music_requested==7 && own_reads==prior+2u && music_cache_attempted==1u);
    music_idle_work();assert(own_reads==prior+2u && music_retry_waiting());
    now_ms+=5000;music_idle_work();music_idle_work();assert(own_reads==prior+3u && music_requested==7);
    now_ms+=14999;music_idle_work();assert(own_reads==prior+3u && !skips);
    now_ms+=1;music_idle_work();assert(own_reads==prior+4u && skips==1u && live.skipped_mask==1u<<7);
    /* The song after it gets one try, and then the request ends. */
    assert(music_requested==8 && !music_retry_waiting());
    music_idle_work();assert(own_reads==prior+5u && music_requested==-1 && skips==1u);
    prior+=3u;
    live=(struct kui_music_status){.enabled=true,.playing=true,.adpcm=true,.next_index=7,.current_index=6};
    music_idle_work();assert(own_reads==prior+2u);
    live.volume=40;cache_ok=true;
    music_idle_work();assert(own_reads==prior+2u);
    ++music_request_generation;
    music_idle_work();assert(own_reads==prior+3u);
    live.cached_mask=1u<<7;
    music_idle_work();assert(own_reads==prior+3u);
    live.cached_mask=0;
    music_idle_work();assert(own_reads==prior+4u);
    live.collection=KUI_MUSIC_ORIGINAL;live.current_index=0;live.next_index=1;
    live.cached_mask=3u|(1u<<KUI_MUSIC_CUSTOM_INDEX);
    music_idle_work();assert(own_reads==prior+4u);
    live=(struct kui_music_status){0};
    preferences();
    cd_settings();
    puts("PASS music dispatch: actual step/preload C, no audio wait on L/R, newest-request stepping, paced retries with an end, cached/uncached routing, Games session shared and released only on unexplained failure");
    return 0;
}
'''

with tempfile.TemporaryDirectory(prefix="kui-music-dispatch-") as work:
    source = Path(work) / "music_dispatch.c"
    source.write_text(PROGRAM)
    binary = Path(work) / "music_dispatch"
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
                    "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-fsanitize=address,undefined",
                    "-fno-omit-frame-pointer",
                    "-I" + str(ROOT / "include"), "-I" + str(ROOT / ".deps/fatfs/source"),
                    "-I" + str(ROOT / "src/dreamcast"),
                    "-I" + str(ROOT / "firmware/kui-wifi/components/kwlink/include"),
                    str(source), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True,
                   env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0", UBSAN_OPTIONS="halt_on_error=1"))
