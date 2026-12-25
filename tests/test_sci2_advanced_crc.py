#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the GUI Advanced CRC worker with controlled session transitions."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / "src/dreamcast/main.c").read_text()
start = source.index("static void scan_operation(void) {")
operation = source[start:source.index("static void repair_progress(", start)]
report = source[source.index('kui_log("Capture result:'):source.index('save_report(action==4?')]
assert "(!capture_network_pending && capture_mode==KUI_CAPTURE_VERIFY)" in report
assert "if(storage_reset) report_unavailable();" in report

program = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "kui/recovery_scan.h"
#define KUI_SCI2_RIPPER 1
#define KUI_SCI2_SPECIAL_GUI 1
#define KUI_OPT_UI_FULL 60
#define KUI_STORAGE_AUTO 0
static const char *scan_path_pending="/Games/test";
static struct { bool complete; unsigned errors; } scan_status;
static int lock;
struct kui_storage_session {bool sci2;};
enum scenario { SUCCESS, OTHER, OPEN_FAIL, EARLY_STOP, SWAP, TRIAL_STOP, DURING_STOP,
                LATE_STOP, RELEASE_FAIL, HALT };
static enum scenario mode;
static bool active,playing,checked,ran,halt,cancelled,reported;
static enum kui_scan_result result;
static void kui_sci2_reset_failure(void) {assert(!active);}
static bool kui_sci2_storage_blocked(void) {return active || halt;}
static const char *kui_sci2_failure(void) {return "Card changed";}
static void kui_sd_set_params(unsigned t,bool select) {assert(!t && select);}
static bool kui_cancelled(void) {return cancelled;}
static const char *kui_storage_session_open(struct kui_storage_session *s,bool write) {
    assert(!write && !active && !playing);
    if(mode==OPEN_FAIL) return "Busy";
    active=true; s->sci2=mode!=OTHER;
    cancelled=mode==EARLY_STOP;
    return NULL;
}
static bool kui_storage_session_stopped(const char *e) {return e && !strcmp(e,"Stopped");}
static void kui_music_capture_begin(void) {assert(active && !playing); playing=true;}
static void kui_music_capture_end(bool halted) {assert(!active && playing && halted==halt);playing=false;}
static bool kui_sci2_native_trial(struct kui_storage_session *s,bool write) {
    assert(active && s->sci2 && write && playing && !cancelled);
    checked=true;
    if(mode==SWAP) {active=false;halt=true;return false;}
    cancelled=mode==TRIAL_STOP;
    return !cancelled;
}
static const char *kui_storage_session_close(struct kui_storage_session *s) {
    (void)s;
    if(!active) {assert(mode==SWAP || mode==OPEN_FAIL);return NULL;}
    active=false;
    if(mode==HALT) halt=true;
    return mode==RELEASE_FAIL || mode==LATE_STOP?"Sync failed":NULL;
}
static void kui_log(const char *msg,...) {(void)msg;}
static void scan_progress(void *arg,const struct kui_scan_status *s) {
    (void)arg; assert(!active && !playing && s->message[0]);
    if(s->result==KUI_SCAN_FAILED) assert(!s->complete);
    result=s->result;
}
static bool scan_cancel(void *arg) {(void)arg;return cancelled;}
static uint64_t scan_now(void *arg) {(void)arg;return 1;}
enum kui_scan_result kui_recovery_scan(const char *path,const struct kui_scan_ops *ops,
                                       struct kui_scan_status *out) {
    assert(path==scan_path_pending && ops->progress==scan_progress && active && !cancelled);
    assert(mode==OTHER?(!playing && !checked):(playing && checked));
    ran=true; cancelled=mode==DURING_STOP || mode==LATE_STOP;
    out->complete=true; strcpy(out->message,"End");
    return out->result=cancelled?KUI_SCAN_STOPPED:KUI_SCAN_CLEAN;
}
static void mutex_lock(int *p) {assert(p==&lock && !*p);*p=1;}
static void mutex_unlock(int *p) {assert(*p);*p=0;}
static void kui_ui_set_hz(int hz) {assert(hz==60);}
static void save_report(const char *label,const char *outcome,bool automatic) {
    assert(!active && !playing && !lock && scan_status.complete && automatic && label[0]);
    assert(!strcmp(outcome,result==KUI_SCAN_FAILED?"failed":result==KUI_SCAN_STOPPED?"stopped":"clean"));
    reported=true;
}
""" + operation + r"""
int main(void) {
    for(mode=SUCCESS;mode<=HALT;mode++) {
        memset(&scan_status,0,sizeof(scan_status));
        checked=ran=halt=cancelled=reported=false;
        scan_operation();
        assert(!active && !playing && reported && ran==(mode<=OTHER || mode>=DURING_STOP));
        assert(result==(mode<=OTHER?KUI_SCAN_CLEAN:mode==EARLY_STOP || mode==TRIAL_STOP ||
            mode==DURING_STOP?KUI_SCAN_STOPPED:KUI_SCAN_FAILED));
        assert(scan_status.errors==(result==KUI_SCAN_FAILED));
    }
    puts("PASS Advanced CRC storage, Stop, writable evidence and release ordering");
}
"""
with tempfile.TemporaryDirectory() as tmp:
    exe = Path(tmp) / "worker"
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-Wall", "-Wextra",
                    "-Werror", "-Iinclude", "-I.deps/fatfs/source", "-x", "c", "-", "-o", exe],
                   input=program, text=True, cwd=root, check=True)
    subprocess.run([exe], check=True)
