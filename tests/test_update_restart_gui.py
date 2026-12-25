#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the actual GUI runtime guard and exclusive restart worker helper."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "src/dreamcast/main.c").read_text()


def block(at):
    brace = SOURCE.index("{", at)
    depth, end = 1, brace + 1
    while depth:
        depth += (SOURCE[end] == "{") - (SOURCE[end] == "}")
        end += 1
    return SOURCE[at:end]


def function(name):
    return block(SOURCE.rfind("static ", 0, SOURCE.index(name + "(")))


# Delivery stays on main, after the worker has parked; no BIOS/game image alias.
delivery = SOURCE[SOURCE.index("if(restart_kui) {"):SOURCE.index("if(launch_probe) {")]
assert delivery.index("update_runtime_handoff_refusal") < delivery.index("kui_cancelled()") < delivery.index("arch_exec(")
assert delivery.index("kui_runtime_free") < delivery.index("kui_update_boot_reload_abort") < delivery.index("update_restart_ready=false")
assert "kui_gd_play_boot" not in delivery and "probe_image" not in delivery
assert "worker_active_action==126u" in function("screenshot_request")
assert "if(action==126)update_restart_operation();" in SOURCE
assert '"Restart K-UI stopped before starting."' in SOURCE

program = r'''
#define KUI_BUILD_ID "012345abcdef"
#include "kui/update_boot.h"
#include "kui/storage_policy.h"
#include "kui/shell.h"
#include "kui/music.h"
#include "kui/menu_sound.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int lock,disc_idle;
static bool locked,audio_on,sound_on,connected,mounted,cancelled,update_restart_ready;
static unsigned scenario,shutdowns,inits,menu_inits,published,reloads,aborts,frees,waits;
static unsigned update_restart_generation,update_generation;
static struct kui_shell_update_view update_snapshot;
static struct kui_shell_update_request update_pending;
static struct {struct kui_shell_update_view update;struct kui_shell_update_request update_request;} shell;
static const struct {
    const char *selected,*loaded;
    bool fallback,allowed;
} targets[]={
    {"","",false,true}, /* Also exercise regular mount, read, release and stop failures on ROOT. */
    {"111111111111","111111111111",false,true},
    {"111111111111","222222222222",true,false}, /* Older kit, same GUI. */
    {"111111111111","",true,false},             /* Automatic ROOT recovery. */
    {"111111111111","",false,false},            /* Selectors disappeared after review. */
    {"","222222222222",false,false},
    {"111111111111","222222222222",false,false},
    {"111111111111","111111111111",true,true},  /* Damaged other slot. */
    {"","",true,true},                          /* Explicit ROOT with damaged other slot. */
    {NULL,"",false,false}
};
static unsigned target;
static unsigned music_cache_attempted;
static char payload;
static struct kui_runtime_image update_restart_image;
static struct kui_system_settings system_current;
static void mutex_lock(int *p) {assert(p==&lock && !locked);locked=true;}
static void mutex_unlock(int *p) {assert(p==&lock && locked);locked=false;}
static void kui_log(const char *format,...) {(void)format;}
void kui_menu_sound_shutdown(void) {assert(locked && sound_on);sound_on=false;}
void kui_music_shutdown(void) {assert(!locked && audio_on && !sound_on);audio_on=false;++shutdowns;}
static void publish_music(void) {assert(!locked);++published;}
static void kui_disc_idle_cancel(int *p) {assert(p==&disc_idle && !audio_on);}
static void kui_sd_set_params(unsigned transport,bool checked) {assert(transport==KUI_STORAGE_AUTO && checked && !audio_on);}
static bool kui_sd_connect(void) {assert(!audio_on && !sound_on && !connected);connected=scenario!=1u;return connected;}
bool kui_mount(FATFS *fs,kui_log_fn log) {(void)fs;assert(connected && log==kui_log);mounted=scenario!=2u;return mounted;}
unsigned kui_storage_selected(void) {return KUI_STORAGE_SCI;}
enum kui_update_boot_result kui_update_boot_reload(const char *compiled,unsigned transport,
    struct kui_runtime_image *out,struct kui_update_boot_view *view,kui_log_fn log,kui_cancel_fn cancel) {
    assert(!strcmp(compiled,KUI_BUILD_ID) && transport==KUI_STORAGE_SCI && mounted && connected && !audio_on && !sound_on);
    assert(out==&update_restart_image && log==kui_log && cancel);++reloads;
    if(scenario==3u) {strcpy(view->notice,"Selected GUI refused");return KUI_UPDATE_BOOT_ERROR;}
    strcpy(view->build,KUI_BUILD_ID);strcpy(view->bank,targets[target].loaded);
    view->fallback=targets[target].fallback;
    if(view->fallback)strcpy(view->notice,"Using a retained selection");
    out->data=&payload;out->info.payload_bytes=4096u;
    if(scenario==5u)cancelled=true;
    return KUI_UPDATE_BOOT_CHAIN;
}
FRESULT f_mount(FATFS *fs,const TCHAR *path,BYTE immediate) {
    assert(!fs && !strcmp(path,"0:") && !immediate && (mounted || scenario==2u) && !audio_on);mounted=false;
    return scenario==4u?FR_DISK_ERR:FR_OK;
}
static void kui_sd_disconnect(void) {connected=false;mounted=false;}
#include "storage_session.h"
static bool kui_cancelled(void) {return cancelled;}
void kui_runtime_free(struct kui_runtime_image *image) {assert(image==&update_restart_image);*image=(struct kui_runtime_image){0};++frees;}
void kui_update_boot_reload_abort(void) {assert(!connected && !mounted);++aborts;}
''' + function("update_failure") + "\n" + function("update_restart_failure") + r'''
static void dispatch(unsigned action) {
''' + block(SOURCE.index("if(action==126u) {")) + r'''
}
static void thd_sleep(unsigned milliseconds) {
    assert(milliseconds==16u && !connected && !mounted && !audio_on && !sound_on && update_restart_ready && update_restart_image.data);
    ++waits;
    /* Simulate main refusing a fully staged image: release it and restore
     * its old pin BEFORE the worker is allowed to rebuild audio services. */
    kui_runtime_free(&update_restart_image);kui_update_boot_reload_abort();update_restart_ready=false;
}
void kui_music_init(kui_log_fn log) {assert(log==kui_log && !audio_on && !connected && !mounted && !update_restart_ready);audio_on=true;++inits;}
static struct {struct kui_theme_settings settings;} theme_saved_bundle={.settings={.music_collection=1,.music_mode=2}};
bool kui_music_set_playlist(unsigned collection,unsigned mode) {assert(audio_on && collection==1 && mode==2);return true;}
static void configure_music(struct kui_system_settings s,bool volume_only,bool resume) {
    assert(!volume_only && !resume && audio_on && s.music_enabled==system_current.music_enabled && s.music_volume==system_current.music_volume);
}
bool kui_menu_sound_init(void) {assert(locked && audio_on && !sound_on);sound_on=true;++menu_inits;return true;}
void kui_menu_sound_config(bool enabled,unsigned volume) {assert(locked && sound_on && enabled==system_current.menu_sounds && volume==system_current.music_volume);}
''' + function("restore_menu_music") + "\n" + function("update_runtime_handoff_refusal") + "\n" + function("needs_cd_handoff") + "\n" + function("worker_action") + "\n" + function("update_restart_operation") + r'''
int main(void) {
    assert(worker_action(KUI_SHELL_SCI2_RUN)==KUI_SCI2_CHECK_JOB);
    assert(KUI_SCI2_CHECK_JOB>KUI_GAMES_MEDIA_DETAILS_JOB && !needs_cd_handoff(KUI_SCI2_CHECK_JOB));
    assert(worker_action(KUI_SHELL_RESTART_KUI)==126u && worker_action(KUI_SHELL_RESTART)==44u);
    assert(needs_cd_handoff(126u) && !needs_cd_handoff(44u));
    assert(!update_runtime_handoff_refusal(0x8c800000u,KUI_RUNTIME_MAX_BYTES,0x8cc10000u));
    assert(update_runtime_handoff_refusal(0x8c00fffcu,4096u,0x8cff0000u));
    assert(update_runtime_handoff_refusal(0x8d000000u,4096u,0x8cff0000u));
    assert(update_runtime_handoff_refusal(0x8c800002u,4096u,0x8cff0000u));
    assert(update_runtime_handoff_refusal(0x8c800000u,0u,0x8cff0000u));
    assert(update_runtime_handoff_refusal(0x8c800000u,4097u,0x8cff0000u));
    assert(update_runtime_handoff_refusal(0x8c800000u,KUI_RUNTIME_MAX_BYTES+4u,0x8cff0000u));
    assert(update_runtime_handoff_refusal(0x8cffff00u,4096u,0x8cff0000u));
    assert(update_runtime_handoff_refusal(0x8c800000u,KUI_RUNTIME_MAX_BYTES,0x8cc0fffcu));
    assert(update_runtime_handoff_refusal(0x8c800000u,4096u,0x8d000000u));
    for(target=0;target<sizeof(targets)/sizeof(targets[0]);target++)
    for(scenario=0;scenario<(target?1u:6u);scenario++) {
        locked=connected=mounted=cancelled=update_restart_ready=false;audio_on=sound_on=true;
        shutdowns=inits=menu_inits=published=reloads=aborts=frees=waits=0u;music_cache_attempted=255u;
        system_current.music_enabled=scenario%2u;system_current.menu_sounds=scenario%3u;system_current.music_volume=40u+scenario;
        /* The last worker snapshot may be preferences, distinct from the visible selection. */
        update_snapshot=(struct kui_shell_update_view){.selection_known=true,.selected="333333333333"};
        shell.update.selection_known=targets[target].selected!=NULL;
        strcpy(shell.update.selected,shell.update.selection_known?targets[target].selected:"");
        shell.update_request.generation=17u;update_generation=0;
        dispatch(126u);
        update_restart_operation();
        assert(!connected && !mounted && !locked && !update_restart_ready && !update_restart_image.data);
        assert(update_snapshot.generation==17u && update_snapshot.stage==KUI_SHELL_UPDATE_RESULT);
        bool allowed=scenario==0u && targets[target].allowed;
        assert(waits==(unsigned)allowed && update_generation==(allowed?1u:2u));
        assert(update_snapshot.status.complete==!allowed && update_snapshot.status.stopped==cancelled);
        if(!allowed)assert(update_snapshot.restart_required && update_snapshot.status.message[0]);
        if(!shell.update.selection_known) {
            assert(strstr(update_snapshot.status.message,"Press X"));
            assert(audio_on && sound_on && !shutdowns && !reloads && !aborts && !frees);
            continue;
        }
        if(!scenario && !allowed)assert(strstr(update_snapshot.status.message,"target changed") &&
            strstr(update_snapshot.status.message,"Y previous, R SD"));
        if(scenario==3u)assert(!strcmp(update_snapshot.status.message,"Selected GUI refused"));
        assert(audio_on && sound_on && shutdowns==1u && inits==1u && menu_inits==1u && published==2u && !music_cache_attempted);
        assert(reloads==(scenario==1u || scenario==2u?0u:1u));
        assert(aborts==1u && frees==1u);
    }
    puts("PASS direct K-UI restart GUI: reviewed bank/ROOT only, visible fallback refusal, separate BIOS action, runtime bounds, quiesced worker delivery, mount/read/release/Stop aborts, restored audio services");
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="kui-update-restart-") as temporary:
    source, binary = Path(temporary) / "restart.c", Path(temporary) / "restart"
    source.write_text(program)
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
        "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-fsanitize=address,undefined",
        "-fno-omit-frame-pointer", "-fno-pie", "-no-pie", "-Iinclude", "-Isrc/dreamcast", "-I.deps/fatfs/source",
        "-Ifirmware/kui-wifi/components/kwlink/include", str(source), "-o", str(binary)], cwd=ROOT, check=True)
    subprocess.run([str(binary)], check=True, env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0", UBSAN_OPTIONS="halt_on_error=1"))
