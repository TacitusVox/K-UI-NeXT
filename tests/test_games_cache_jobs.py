#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Check which worker jobs drop the Games catalogue and covers from RAM."""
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
