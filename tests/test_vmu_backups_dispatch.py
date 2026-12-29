#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The I/O worker's rule for keeping the sorted VMU backups list.

Runs the worker's own statements from main.c: the rule at the start of every
job, then the backups, restore and image handlers. A look at a backup keeps
the list, so the next page turn needs no card. Everything else drops it.
"""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
source = (ROOT / "src/dreamcast/main.c").read_text()
worker = source.index("struct kui_vmu_backup_index backup_index={0};")


def statement(start, inside):
    """The brace-balanced or one-line statement of the worker at start."""
    at = source.index(start, worker)
    end = at
    depth = 0
    while True:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
        if depth == 0 and source[end - 1] in ";}":
            break
    text = source[at:end]
    assert inside in text, (start, text)
    assert source.count(start) == 1, start
    return text


rule = statement("if(action && action!=31 &&", "kui_vmu_backup_index_clear(&backup_index)")
listing = statement("if(action==31) {\n                struct kui_vmu_backup_view result;", "kui_vmu_backups_browse")
restore = statement("if(action==32 || action==33) {\n                struct kui_vmu_view result;", "kui_vmu_restore_run")
image = statement("if(action>=84 && action<=86) {\n                struct kui_vmu_view result;", "kui_vmu_image_run")

program = r'''
#include "kui/vmu_library.h"
#include "kui/storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define KUI_OPT_UI_FULL 60
static int lock,active_app;
static bool vmu_backup_paging_pending,passes;
static unsigned vmu_backup_page_pending,vmu_backups_request,vmu_backups_result,vmu_backups_generation;
static char vmu_backup_focus[KUI_VMU_BACKUP_PATH_CAP],vmu_restore_path_pending[KUI_VMU_BACKUP_PATH_CAP];
static char vmu_image_path_pending[KUI_VMU_BACKUP_PATH_CAP];
static unsigned vmu_slot_pending,vmu_restore_generation,vmu_image_generation,vmu_image_page_pending,vmu_image_selected_pending;
static struct kui_vmu_backup_view vmu_backups;
static struct kui_vmu_view vmu_snapshot,vmu_image_snapshot;
static struct kui_vmu_backup_item *one[1];
static unsigned builds,pages;
static void mutex_lock(int *p) {assert(!*p);*p=1;}
static void mutex_unlock(int *p) {assert(*p);*p=0;}
static void kui_sd_set_params(unsigned transport,bool crc) {assert(transport==KUI_STORAGE_AUTO && crc);}
static void kui_ui_set_hz(unsigned hz) {(void)hz;}
static void kui_log(const char *format,...) {(void)format;}
static bool kui_cancelled(void) {return false;}
static void app_progress(const struct kui_app_status *status) {(void)status;}
static void save_report(const char *a,const char *b,bool c) {(void)a;(void)b;(void)c;}
void kui_vmu_backup_index_clear(struct kui_vmu_backup_index *index) {memset(index,0,sizeof(*index));}
void kui_vmu_backups_browse(struct kui_vmu_backup_index *index,bool paging,unsigned page,const char *focus,
    struct kui_vmu_backup_view *out,kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    (void)focus;(void)log;(void)cancel;(void)progress;
    memset(out,0,sizeof(*out));out->page=page;out->status.passed=true;
    if(paging && index->count) {++pages;return;}
    ++builds;index->rows=one;index->count=index->capacity=1;
}
void kui_vmu_restore_run(const char *path,unsigned slot,bool commit,struct kui_vmu_view *out,
    kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    (void)path;(void)slot;(void)commit;(void)log;(void)cancel;(void)progress;
    memset(out,0,sizeof(*out));out->status.passed=passes;
}
void kui_vmu_image_run(const char *path,unsigned page,unsigned selected,unsigned action,struct kui_vmu_view *out,
    kui_log_fn log,kui_cancel_fn cancel,kui_app_progress_fn progress) {
    (void)path;(void)page;(void)selected;(void)log;(void)cancel;(void)progress;assert(action<3);
    memset(out,0,sizeof(*out));out->status.passed=passes;
}
static struct kui_vmu_backup_index backup_index;
static void job(unsigned action) {
RULE
LISTING
RESTORE
IMAGE
}
/* One job between opening the list and turning a page. */
static bool kept(unsigned action,bool passed) {
    vmu_backup_paging_pending=false;job(31);
    unsigned built=builds,paged=pages;
    passes=passed;if(action) job(action);
    vmu_backup_paging_pending=true;job(31);
    assert(builds+pages==built+paged+1u && !lock);
    return pages!=paged;
}
int main(void) {
    assert(kept(0,true));
    assert(kept(32,true) && kept(84,true));
    /* The card may have been changed. */
    assert(!kept(32,false) && !kept(84,false));
    for(unsigned action=1;action<256;action++) {
        if(action==31 || action==32 || action==84) continue;
        assert(!kept(action,true));
    }
    /* The page's own refresh still reads the card. */
    vmu_backup_paging_pending=false;unsigned built=builds;job(31);assert(builds==built+1u);
    puts("PASS VMU backups list: kept over a preview and an image listing, dropped by every other job");
    return 0;
}
'''
for name, text in (("RULE", rule), ("LISTING", listing), ("RESTORE", restore), ("IMAGE", image)):
    program = program.replace("\n%s\n" % name, "\n%s\n" % text)
with tempfile.TemporaryDirectory(prefix="kui-vmu-backups-") as work:
    main = Path(work) / "dispatch.c"
    main.write_text(program)
    binary = Path(work) / "dispatch"
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-Wall", "-Wextra", "-Werror",
                    "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                    "-Iinclude", "-I.deps/fatfs/source", str(main), "-o", str(binary)], cwd=ROOT, check=True)
    subprocess.run([str(binary)], check=True, env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))
