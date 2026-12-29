#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check which worker jobs drop the Games catalogue and covers from RAM, and
which File Manager jobs make the catalogue saved on the card stale."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[1]
source=(ROOT/'src/dreamcast/main.c').read_text()

def function(signature):
    begin=source.index(signature)
    opening=source.index('{',begin)
    depth=1;at=opening+1
    while depth:
        if source[at]=='{':depth+=1
        elif source[at]=='}':depth-=1
        at+=1
    return source[begin:at]

# The kept jobs write no game file and open the card for themselves. If one of
# these handlers gains work, decide again whether it may keep the catalogue.
for handler in (
        'if(action == 3) save_report("manual","see operation log",false);',
        'if(action == 8 || action == 9) {\n'
        '                settings_operation(action == 9,false);\n'
        '                if(!system_loaded) system_operation(false);\n            }',
        'if(action==13 || action==14) system_operation(action==14);',
        'configure_music(next,false,true);\n                system_transfer(true,&next);',
        'if(action==106) vmu_emulation_operation(false);\n'
        '                disc_region_operation(action==107);',
        'active_app=action;kui_sd_set_params(KUI_STORAGE_AUTO,true);\n'
        '                vmu_emulation_operation(action==100);'):
    assert source.count(handler)==1,handler
# Keeping the catalogue must not keep the card: the release comes first.
release=source.index('bool release_failed=action && !games_session_action(action) && !kui_games_storage_release();')
assert release<source.index('if(games_action_invalidates(action)) games_cache_invalidate();')

code='''#include "kui/shell.h"
#include <assert.h>
#include <stdio.h>
'''
for signature in ('static unsigned worker_action(', 'static bool games_action_invalidates(',
                  'static bool games_action_changes_content(', 'static bool games_session_action('):
    code+=function(signature)+'\n'
code+='''int main(void) {
    static const enum kui_shell_action keeps[]={KUI_SHELL_SAVE_LOG,KUI_SHELL_LOAD_SETTINGS,
        KUI_SHELL_SAVE_SETTINGS,KUI_SHELL_SAVE_SYSTEM,KUI_SHELL_MUSIC_CYCLE,
        KUI_SHELL_VMU_EMULATION_SAVE,KUI_SHELL_GD_OPTIONS_LOAD,KUI_SHELL_GD_REGION_SAVE};
    static const unsigned drops[]={2,4,5,6,7,11,17,18,19,22,25,30,33,38,40,42,43,44,45,46,47,48,
        56,57,58,62,64,65,67,68,69,70,71,79,81,82,83,85,86,90,92,95,96,97,98,104,105,118,119,120,126};
    for(unsigned i=0;i<sizeof(keeps)/sizeof(keeps[0]);i++) {
        unsigned action=worker_action(keeps[i]);assert(action);
        if(games_action_invalidates(action)) {
            fprintf(stderr,"job %u drops the Games catalogue\\n",action);return 1;
        }
        assert(!games_action_changes_content(action) && !games_session_action(action));
    }
    /* Every other job is as it was. */
    for(unsigned action=0,next=0;action<256;action++) {
        bool listed=next<sizeof(drops)/sizeof(drops[0]) && drops[next]==action;
        assert(games_action_invalidates(action)==listed);
        if(listed)++next;
        if(games_action_changes_content(action))assert(listed);
    }
    puts("PASS Games cache jobs: settings, volume, VMU and disc options and log saves keep the catalogue; every writer still drops it");
    return 0;
}'''
with tempfile.TemporaryDirectory(prefix='games-cache-jobs-') as temporary:
    folder=Path(temporary);path=folder/'jobs.c';path.write_text(code)
    binary=folder/'jobs'
    subprocess.run([*shlex.split(os.environ.get('CC','cc')),'-std=c11','-O1','-g',
        '-Wall','-Wextra','-Werror','-Wpedantic','-fsanitize=address,undefined',
        '-fno-pie','-no-pie','-Iinclude','-I.deps/fatfs/source',
        '-Ifirmware/kui-wifi/components/kwlink/include',str(path),'-o',str(binary)],cwd=ROOT,check=True)
    subprocess.run([str(binary)],check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})

# The saved catalogue: the production decision and the block that acts on it,
# over the production path functions.
code='''#include "kui/files.h"
#include "kui/games_covers.h"
#include "kui/games_library.h"
#include "kui/games_storage.h"
#include <assert.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#undef KUI_STORAGE_AUTO
#define KUI_STORAGE_AUTO 0
static const char *watched;static bool mounts,opened;
static unsigned opens,invalidations;
static struct kui_files_job files_job_pending;
static bool kui_cancelled(void) {return false;}
static void kui_log(const char *format,...) {(void)format;}
static void kui_sd_set_params(unsigned storage,bool crc) {(void)storage;(void)crc;}
static enum kui_games_storage_result card_open(void) {
    ++opens;opened=mounts;return mounts?KUI_GAMES_STORAGE_OK:KUI_GAMES_STORAGE_NO_CARD;
}
#define kui_games_storage_open(log) card_open()
static bool session_end(bool keep) {opened=opened && keep;return true;}
#define kui_games_storage_done(keep) session_end(keep)
#define kui_games_storage_release() session_end(false)
static const char *watch(void) {assert(opened);return watched;}
#define kui_games_library_watch_root_mounted() watch()
static bool invalidate(const char *root) {assert(!strcmp(root,"/Games"));++invalidations;return true;}
#define kui_games_library_invalidate(root,log) invalidate(root)
'''
block='        if(games_action_changes_content(action) && !kui_cancelled()) {'
assert source.count(block)==1
# Decided before the job runs: its handlers come later in the worker.
for handler in ('kui_files_preview(&files_job_pending,','kui_files_commit(&files_job_pending,'):
    assert source.count(handler)==1 and source.index(block)<source.index(handler),handler
# The folder the decision guards is the one the generation files are kept in.
library=(ROOT/'src/apps/games_library.c').read_text()
assert '#define LIBRARY_FOLDER "0:/KUI/games-library"' in library and 'snprintf(out,80,LIBRARY_FOLDER "/generation-%c.bin"' in library
assert 'static const char saved[]="/KUI/games-library";' in function('static bool files_job_changes_games(')
for signature in ('static bool games_action_changes_content(','static bool files_item_reaches(','static bool files_job_changes_games('):
    code+=function(signature)+'\n'
code+='static void before_job(unsigned action) {\n'+function(block)+'\n}\n'
code+='''static unsigned failures;
static void expect(enum kui_files_op op,const char *source,const char *target,const char *name,const char *root,bool changes) {
    memset(&files_job_pending,0,sizeof(files_job_pending));files_job_pending.op=op;
    strcpy(files_job_pending.source,source);strcpy(files_job_pending.target,target);strcpy(files_job_pending.name,name);
    bool said=files_job_changes_games(&files_job_pending,root);
    watched=root;mounts=true;opens=invalidations=0;before_job(62);
    if(said!=changes || opens!=1u || invalidations!=changes || opened) {
        printf("FAIL op %u source \\"%s\\" target \\"%s\\" name \\"%s\\" root \\"%s\\": said %d, invalidated %u\\n",
            (unsigned)op,source,target,name,root,said,invalidations);++failures;
    }
}
int main(void) {
    static const enum kui_files_op DETAILS=KUI_FILES_OP_DETAILS,COPY=KUI_FILES_OP_COPY,MOVE=KUI_FILES_OP_MOVE,RENAME=KUI_FILES_OP_RENAME,
          MKDIR=KUI_FILES_OP_MKDIR,DELETE=KUI_FILES_OP_DELETE;
    static const char g[]="/Games";
    /* The item lies in the watched folder, is it, or holds it. */
    expect(DELETE,"/Games/Old","","",g,true);expect(DELETE,"/Games","","",g,true);expect(DELETE,"/games/x","","",g,true);
    expect(DELETE,"/GAMES","","",g,true);expect(COPY,"/Games/A","/Backup","A",g,true);expect(MOVE,"/Games/A","/Backup","A",g,true);
    expect(RENAME,"/Games/A","","B",g,true);expect(RENAME,"/Games","","Old games",g,true);expect(MKDIR,"/Games","","New",g,true);
    expect(MKDIR,"/Games/Shelf","","New",g,true);expect(DELETE,"/Card/Games","","","/Card/Games/Set",true);
    /* Nothing of it is there, nor will be. */
    expect(DELETE,"/Backup/A","","",g,false);expect(COPY,"/Backup/A","/Music","A",g,false);expect(MOVE,"/Backup/A","/","A",g,false);
    expect(RENAME,"/Backup/A","","Games",g,false);expect(MKDIR,"/Backup","","Games",g,false);
    expect(DELETE,"/Games2/x","","",g,false);expect(DELETE,"/Gamesx","","",g,false);expect(DETAILS,"/Backup/A","","",g,false);
    expect(DELETE,"/KUI/covers/x.kcv","","",g,false);
    /* A new folder beside the watched one, made in a folder that holds it. */
    expect(MKDIR,"/","","Backup",g,false);expect(MKDIR,"/","","Games2",g,false);expect(MKDIR,"/","","Game",g,false);
    expect(MKDIR,"/Card","","Music","/Card/Games/Set",false);expect(MKDIR,"/Card/Games","","Other","/Card/Games/Set",false);
    expect(MKDIR,"/Card/Games","","set","/Card/Games/Set",true);expect(MKDIR,"/","","GAMES",g,true);expect(MKDIR,"/","","games",g,true);
    expect(MKDIR,"/","","Backup","/",true);expect(DELETE,"/","","",g,true);expect(RENAME,"/Card","","Old","/Card/Games/Set",true);
    /* The saved lists and their generation files: the item is one, holds them, or lands there. */
    static const char lists[]="/KUI/games-library";
    expect(DELETE,"/KUI/games-library/generation-a.bin","","",g,true);expect(DELETE,"/KUI/games-library/generation-b.bin","","",g,true);
    expect(DELETE,"/kui/GAMES-LIBRARY/1a2b3c4d-a.bin","","",g,true);expect(DELETE,lists,"","",g,true);expect(DELETE,"/KUI","","",g,true);
    expect(RENAME,"/KUI/games-library/generation-b.bin","","old.bin",g,true);expect(RENAME,lists,"","old",g,true);
    expect(MOVE,"/KUI/games-library/generation-a.bin","/Backup","generation-a.bin",g,true);expect(COPY,"/KUI/games-library/generation-a.bin","/Backup","generation-a.bin",g,true);
    expect(COPY,"/Backup/generation-a.bin",lists,"generation-a.bin",g,true);expect(MOVE,"/Backup/games-library","/KUI","games-library",g,true);
    expect(COPY,"/Backup/KUI","/","KUI",g,true);expect(RENAME,"/KUI/old","","Games-Library",g,true);expect(MKDIR,lists,"","New",g,true);
    expect(MKDIR,"/KUI","","games-library",g,true);
    /* Beside them, or a new empty folder above them. */
    expect(DELETE,"/KUI/games-library2/generation-a.bin","","",g,false);expect(DELETE,"/KUI/settings.bin","","",g,false);
    expect(COPY,"/Backup/A","/KUI/covers","A",g,false);expect(RENAME,"/KUI/covers","","art",g,false);expect(MKDIR,"/KUI","","New",g,false);
    expect(MKDIR,"/","","Backup",g,false);
    /* The place or the name it gets is. */
    expect(COPY,"/Backup/A","/Games","A",g,true);expect(MOVE,"/Backup/A","/games/Shelf","A",g,true);
    expect(RENAME,"/Games2","","Games",g,true);expect(RENAME,"/Games2","","GAMES",g,true);expect(MKDIR,"/","","Games",g,true);
    expect(MOVE,"/Backup/Games","/","Games",g,true);expect(COPY,"/Backup/Games","/","games",g,true);
    /* Games lists the whole card. */
    expect(DELETE,"/Backup/A","","","/",true);expect(MKDIR,"/Backup","","New","/",true);expect(DETAILS,"/Backup/A","","","/",true);
    /* Anything unclear is a change. */
    expect(RENAME,"/Backup/A","","",g,true);expect(MKDIR,"/Backup","","bad/name",g,true);expect(DELETE,"Backup","","",g,true);
    expect(DELETE,"","","",g,true);expect(COPY,"/Backup/A","Music","A",g,true);expect(MOVE,"/Backup/A","","A",g,true);
    expect(DELETE,"/Backup/A","","","Games",true);expect((enum kui_files_op)99,"/Backup/A","","",g,true);
    assert(files_job_changes_games(&files_job_pending,NULL));
    struct kui_files_job open_ended={.op=KUI_FILES_OP_DELETE};
    strcpy(open_ended.source,"/Backup/A");assert(!files_job_changes_games(&open_ended,g));
    memset(open_ended.target,'x',sizeof(open_ended.target));assert(files_job_changes_games(&open_ended,g));
    memset(open_ended.target,0,sizeof(open_ended.target));memset(open_ended.name,'x',sizeof(open_ended.name));assert(files_job_changes_games(&open_ended,g));
    memset(open_ended.source,'x',sizeof(open_ended.source));assert(files_job_changes_games(&open_ended,g));
    /* A card that cannot be mounted, and every rip, still make it stale. */
    expect(DELETE,"/Backup/A","","",g,false);mounts=false;opens=invalidations=0;before_job(62);assert(opens==1u && invalidations==1u);
    static const unsigned rips[]={4,5,22};mounts=true;
    for(unsigned i=0;i<3u;i++) {opens=invalidations=0;before_job(rips[i]);assert(!opens && invalidations==1u);}
    opens=invalidations=0;before_job(3);assert(!opens && !invalidations);
    if(failures)return 1;
    puts("PASS Games saved catalogue: a File Manager job outside the watched folder keeps it; every other job and doubt still marks it");
    return 0;
}'''
with tempfile.TemporaryDirectory(prefix='games-saved-jobs-') as temporary:
    folder=Path(temporary);path=folder/'saved.c';path.write_text(code)
    binary=folder/'saved'
    subprocess.run([*shlex.split(os.environ.get('CC','cc')),'-std=c11','-O1','-g',
        '-Wall','-Wextra','-Werror','-Wpedantic','-fsanitize=address,undefined',
        '-fno-pie','-no-pie','-Iinclude','-I.deps/fatfs/source','src/core/files_path.c','src/core/destination.c','src/core/hash.c','src/core/data.c',
        str(path),'-o',str(binary)],cwd=ROOT,check=True)
    subprocess.run([str(binary)],check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})
