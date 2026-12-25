#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run action 93 with simulated media, cancel races and an allocation counter."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/dreamcast/main.c").read_text()


def section(start, end):
    at = source.index(start)
    return source[at:source.index(end, at)]


program = r'''
#include "kui/apps.h"
#include "kui/shell.h"
#include <assert.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#define KUI_STORAGE_AUTO 0
#define kui_log NULL
#define app_progress NULL
static unsigned active_app,reads,live,total=65;
static bool fail_alloc,fail_close,stop_read,late_cancel,cancel_requested,lock;
#if KUI_SCI2_RIPPER
static bool halted;
static bool kui_sci2_storage_blocked(void) {return halted;}
#endif
static bool kui_cancelled(void) {assert(!lock);return cancel_requested;}
static void mutex_lock(bool *p) {assert(!*p);*p=true;if(late_cancel) cancel_requested=true;}
static void mutex_unlock(bool *p) {assert(*p);*p=false;}
static void kui_sd_set_params(unsigned mode,bool read) {assert(!mode && read && !lock);}
static void *allocate(size_t size) {
    assert(!lock && size==sizeof(struct kui_vmu_backup_view));
    if(fail_alloc) return NULL;
    assert(++live<=6);return malloc(size);
}
static void release(void *p) {assert(!lock && p && live);--live;free(p);}
void kui_vmu_collection_run(unsigned page,struct kui_vmu_backup_view *view,
    kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    assert(!lock && active_app==93 && !log && !progress && !cancel());
    ++reads;memset(view,0,sizeof(*view));view->page=page;view->total=total;
    view->count=total-page*KUI_VMU_ROWS;
    if(view->count>KUI_VMU_ROWS) view->count=KUI_VMU_ROWS;
    view->entries[0].identity[0]=(uint8_t)reads;
    view->status.complete=true;view->status.passed=!fail_close && !stop_read;
    view->status.stopped=stop_read;view->status.errors=fail_close;
    if(stop_read) cancel_requested=true;
}
#define malloc allocate
#define free release
''' + section('enum { VMU_COLLECTION_PAGES=', '\n#endif\nstatic void *worker') + section(
    'static struct kui_vmu_backup_view vmu_collection_snapshot;', 'static char vmu_name_path_pending') + r'''
static struct vmu_collection_pages collection_pages;
static void leave_collection(void) {
    enum kui_shell_page page_before_input=KUI_SHELL_VMU_COLLECTION;
    struct {enum kui_shell_page page;} shell={KUI_SHELL_VMU_CARD};
''' + section('if(page_before_input==KUI_SHELL_VMU_COLLECTION', 'games_layout_request_update(requested);') + r'''
}
static void dispatch(unsigned action,bool release_failed) {
''' + section('bool clear_collection=', 'bool inspection_passed=') + section(
    'if(clear_collection ||', '/* The worker exclusively owns') + r'''
    if(!action) return;
''' + section(
    'if(action!=93) vmu_collection_forget', 'if((action==23') + section(
    'if(action==93) {', 'if(action==94 || action==95) {') + section(
    'if(cancel_requested) vmu_collection_clear_pending=true;', 'storage_test_running=false;') + r'''
    cancel_requested=false;
}
static unsigned turn(unsigned page,unsigned prior,bool failed) {
    vmu_collection_page_pending=page;vmu_collection_total_pending=prior;
    ++vmu_collection_request_pending;
    dispatch(93,failed);
    assert(!lock && vmu_collection_snapshot.page==page);
    assert(vmu_collection_request_result==vmu_collection_request_pending);
    assert(vmu_collection_generation==vmu_collection_request_pending);
    if(!vmu_collection_snapshot.status.passed) {
        assert(!vmu_collection_snapshot.count && !vmu_collection_snapshot.total);
        return 0;
    }
    return vmu_collection_snapshot.entries[0].identity[0];
}
int main(void) {
    assert(6*sizeof(struct kui_vmu_backup_view)<=48*1024);
    for(unsigned i=0;i<6;++i) assert(turn(i,i?total:0,false)==i+1);
    for(unsigned i=6;i--;) assert(turn(i,total,false)==i+1);
    assert(reads==6 && live==6);
    assert(turn(6,total,false)==7 && live==6);
    assert(turn(0,total,false)==8 && live==6); /* direct-mapped eviction */
    assert(turn(1,0,false)==9 && live==1); /* Y */
    assert(turn(0,total,false)==10);
    total=66;assert(turn(2,65,false)==11 && live==1);
    assert(turn(1,total,false)==12);
    assert(!turn(1,total,true) && reads==12 && !live); /* prior job release failed */
    assert(turn(1,total,false)==13);
    fail_close=true;assert(!turn(3,total,false) && !live);fail_close=false;
    assert(turn(1,total,false)==15);
    stop_read=true;assert(!turn(3,total,false) && !live);stop_read=false;
    assert(turn(1,total,false)==17);
    late_cancel=true;assert(!turn(1,total,false));late_cancel=false;
    assert(turn(1,total,false)==18);
    dispatch(0,false);assert(live==1);
    leave_collection();dispatch(0,false);assert(!live);
    for(unsigned i=1;i<128;i++) if(i!=93) {
        assert(turn(0,0,false) && live==1);
        dispatch(i,false);assert(!live);
    }
    fail_alloc=true;assert(turn(1,0,false) && !live);fail_alloc=false;
    assert(turn(1,total,false) && live==1);
#if KUI_SCI2_RIPPER
    halted=true;assert(!turn(1,total,false) && !live);halted=false;
#endif
    total=8;assert(turn(0,0,false) && !live);
    printf("PASS Virtual VMUs: 6 pages (%zu bytes), eviction, refresh, stop, release, failure, exit, jobs\n",
           6*sizeof(struct kui_vmu_backup_view));
}
'''
with tempfile.TemporaryDirectory(prefix="kui-collection-pages-") as folder:
    code = Path(folder) / "pages.c"
    code.write_text(program)
    for sci2 in (0, 1):
        binary = Path(folder) / "pages"
        subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
                        "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-fsanitize=address,undefined",
                        "-fno-omit-frame-pointer", "-fno-pie", "-no-pie", f"-DKUI_SCI2_RIPPER={sci2}",
                        "-Iinclude", "-I.deps/fatfs/source", "-Ifirmware/kui-wifi/components/kwlink/include",
                        code, "-o", binary], cwd=ROOT, check=True)
        subprocess.run([binary], check=True)
