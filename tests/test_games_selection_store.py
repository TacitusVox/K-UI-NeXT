#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the worker's real Games row save against a card that refuses it."""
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

names=source.index('static unsigned games_selection_generation,')
declarations=source[names:source.index(';',names)+1]
# The launch asks for the save itself, whatever happened in the background.
assert source.count('if(action!=104) (void)games_selection_store(true);')==1

code='''#include "kui/games_selection.h"
#include "kui/games_storage.h"
#include "kui/storage.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int lock;
static unsigned held,opens,saves;
static uint64_t now;
static bool refuse_open,refuse_save;
static struct kui_games_selection games_selection_requested,saved;
static uint64_t games_selection_deadline;
static void mutex_lock(int *m){assert(m==&lock && !held);held=1;}
static void mutex_unlock(int *m){assert(m==&lock && held);held=0;}
static uint64_t timer_ms_gettime64(void){return now;}
static bool kui_cd_audio_owns_drive(void){return false;}
static bool games_idle_cancelled(void){return false;}
static void salvage_session_forget(void){}
static void kui_log(const char *format,...){(void)format;}
void kui_sd_set_params(unsigned preference,bool crc){assert(!held && preference==KUI_STORAGE_AUTO && crc);}
enum kui_games_storage_result kui_games_storage_open(kui_log_fn log) {
    assert(!held && log);++opens;return refuse_open?KUI_GAMES_STORAGE_NO_CARD:KUI_GAMES_STORAGE_OK;
}
/* As on the console: a failed job releases the card, which itself succeeds. */
bool kui_games_storage_done(bool keep){(void)keep;assert(!held);return true;}
bool kui_games_selection_save(const struct kui_games_selection *choice,kui_log_fn log) {
    assert(!held && log);++saves;
    if(refuse_save)return false;
    saved=*choice;return true;
}
'''+declarations+'\n'+function('static bool games_selection_store(')+'''
static void choose(const char *name) {
    snprintf(games_selection_requested.root,sizeof(games_selection_requested.root),"/Games");
    snprintf(games_selection_requested.name,sizeof(games_selection_requested.name),"%s",name);
    ++games_selection_request;games_selection_deadline=now+750u;
}
#define CHECK(x) do {if(!(x)) {fprintf(stderr,"FAIL line %d: %s\\n",__LINE__,#x);return 1;}} while(0)
int main(void) {
    games_selection_generation=0;
    /* Nothing chosen: neither an idle pass nor a launch touches the card. */
    CHECK(!games_selection_store(false) && !games_selection_store(true) && !opens);
    /* A normal background save happens once, after the rest. */
    choose("First.gdi");
    CHECK(!games_selection_store(false) && !opens);
    now+=750u;
    CHECK(games_selection_store(false) && opens==1u && saves==1u && !strcmp(saved.name,"First.gdi"));
    CHECK(!games_selection_store(false) && !games_selection_store(true) && opens==1u);
    for(unsigned kind=0;kind<2;kind++) {
        /* A refused background save is tried once, not on every idle pass. */
        const unsigned before=opens;
        choose(kind?"Third.gdi":"Second.gdi");now+=750u;
        refuse_open=!kind;refuse_save=kind!=0;
        CHECK(games_selection_store(false) && opens==before+1u);
        for(unsigned i=0;i<100u;i++) {now+=16u;CHECK(!games_selection_store(false));}
        CHECK(opens==before+1u);
        /* The launch still saves the row, and that settles it. */
        refuse_open=refuse_save=false;
        CHECK(games_selection_store(true) && opens==before+2u);
        CHECK(!strcmp(saved.name,kind?"Third.gdi":"Second.gdi"));
        CHECK(!games_selection_store(false) && !games_selection_store(true) && opens==before+2u);
    }
    /* A card that refuses the launch save too does not start idle retries. */
    choose("Fourth.gdi");refuse_save=true;
    CHECK(games_selection_store(true));
    const unsigned before=opens;now+=5000u;
    CHECK(!games_selection_store(false) && opens==before);
    /* Moving to another row is a new choice and is tried again. */
    choose("Fifth.gdi");now+=750u;refuse_save=false;
    CHECK(games_selection_store(false) && !strcmp(saved.name,"Fifth.gdi"));
    puts("PASS Games row save: a refused background save is not repeated and never cancels the save before a launch");
    return 0;
}'''
with tempfile.TemporaryDirectory(prefix='games-selection-store-') as temporary:
    folder=Path(temporary);path=folder/'store.c';path.write_text(code)
    binary=folder/'store'
    subprocess.run([*shlex.split(os.environ.get('CC','cc')),'-std=c11','-O1','-g',
        '-Wall','-Wextra','-Werror','-Wpedantic','-fsanitize=address,undefined',
        '-fno-pie','-no-pie','-Iinclude','-I.deps/fatfs/source',str(path),'-o',str(binary)],cwd=ROOT,check=True)
    subprocess.run([str(binary)],check=True,env={**os.environ,'ASAN_OPTIONS':'detect_leaks=0'})
