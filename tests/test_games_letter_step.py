#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the production Games query index, letter navigation and row restoration.

Use the real catalogue filtering and run boundaries over synthetic records.
Compare every origin in a full 1,024-row display with the original semantics
and assert that even misses build no intermediate pages.
"""
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
LIBRARY = (ROOT / "src/apps/games_library.c").read_text()
WORKER = (ROOT / "src/dreamcast/main.c").read_text()


def function(name, source=LIBRARY):
    """Return the definition (not a forward declaration) of a C function."""
    match = re.search(r"^(?:static )?(?:bool|void) " + re.escape(name) + r"\([^;{}]*\)\s*\{", source, re.M)
    assert match, name
    at = match.start()
    brace = source.index("{", match.end() - 1)
    depth, end = 1, brace + 1
    while depth:
        depth += (source[end] == "{") - (source[end] == "}")
        end += 1
    return source[at:end]


ROW = re.search(r"struct query_row \{[^{}]+\};", LIBRARY)[0]
INDEX = "\n".join(function(name) for name in (
    "query_same", "query_member", "build_query", "kui_games_library_jump_query",
    "kui_games_library_step_query",
))

PROGRAM = r'''
#include "kui/games_library.h"
#include "kui/games_covers.h"
#include <assert.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static void kui_log(const char *format,...) {(void)format;}
''' + ROW + r'''
static const char *rows[1024];
static unsigned row_count,queries,decodes;
static bool cancel_now;
static const struct kui_games_query *expected_query;
struct library {
    struct query_row *query_display;
    unsigned count,query_count,display_count,display[1024],group_display[2];
    unsigned filtered[2][1024],filtered_count[2];
    struct {unsigned first,count;} groups[1];
    struct {unsigned disc;} members[1024];
    struct kui_games_query query;
    char query_group[33];
    bool query_ready;
};
static struct library saved;
static bool stopped(kui_cancel_fn cancel) {return cancel && cancel();}
static bool cancelled(void) {return cancel_now;}
static void activity_lists(void) {}
static unsigned active_group(const struct library *lib,unsigned index) {
    return lib->groups[0].count && index<2u;
}
static const char *group_title(const struct library *lib,unsigned group) {
    assert(lib==&saved && group==1u);
    return "Xanadu";
}
static bool decode_record(const struct library *lib,unsigned index,struct kui_games_entry *e) {
    assert(lib==&saved && index<row_count);
    ++decodes;
    memset(e,0,sizeof(*e));
    strcpy(e->region,"U");
    if(rows[index][0]=='=') {
        strcpy(e->title,rows[index]+1);
        snprintf(e->name,sizeof(e->name),"zz folder %u",index);
        e->custom_title=true;
    } else strcpy(e->name,rows[index]);
    return true;
}
static bool build_query(const char *,unsigned,const struct kui_games_query *,kui_cancel_fn);
static bool prepare_query(const char *root,const char *group,const struct kui_games_query *q,
        kui_log_fn log,kui_cancel_fn cancel) {
    (void)log;
    assert(!strcmp(root,"/Games") && q==expected_query);
    return !stopped(cancel) && build_query(group,group[0]?1:0,q,cancel);
}
bool kui_games_library_rows_query(const char *root,const char *group,unsigned offset,unsigned view,
        const struct kui_games_query *query,struct kui_games_page *out,kui_log_fn log,kui_cancel_fn cancel) {
    (void)log;(void)cancel;
    assert(!strcmp(root,"/Games") && !group[0] && view==KUI_GAMES_VIEW_SAVED && query==expected_query);
    assert(offset%KUI_GAMES_ROWS==0);
    ++queries;

    memset(out,0x5a,sizeof(*out));
    out->activity_notice=false;out->total=row_count;out->count=0;
    for(unsigned i=0;i<KUI_GAMES_ROWS && offset+i<row_count;i++) {
        struct kui_games_entry *e=&out->entries[i];
        assert(decode_record(&saved,offset+i,e));
        ++out->count;
    }
    out->has_more=offset+KUI_GAMES_ROWS<row_count;
    return true;
}
static bool never(void) {return false;}
''' + INDEX + r'''
static struct kui_games_query query,games_query_pending;
static unsigned games_view_pending=KUI_GAMES_VIEW_SAVED;
static int games_jump_step_pending;
static char games_jump_pending,games_path_pending[]="/Games",games_group_pending[]="";
static const char *games_seek_pending;
bool kui_games_library_find_query(const char *root,const char *group,const char *name,
        const struct kui_games_query *q,unsigned *offset,kui_log_fn log,kui_cancel_fn cancel) {
    (void)root;(void)group;(void)log;(void)cancel;
    assert(q==expected_query);
    for(unsigned i=0;i<row_count;++i)if(!strcmp(rows[i],name)) {*offset=i;return true;}
    return false;
}
''' + function("games_failed_rows", WORKER) + "\n" + function("games_seek_rows", WORKER) + r'''
static void check_seek(unsigned from,const char *name,char letter,unsigned want,bool missing) {
    games_seek_pending=name;games_jump_pending=letter;
    unsigned offset=UINT_MAX,selected=UINT_MAX;
    struct kui_games_page result;
    assert(games_seek_rows(letter!=0,from,&offset,&selected,&result,never));
    assert(offset%KUI_GAMES_ROWS==0 && offset+selected==want && selected<KUI_GAMES_ROWS);
    assert(result.activity_notice==missing);
    if(missing) assert(strstr(result.message,"No Z titles"));
    if(row_count) assert(selected<result.count && !strcmp(result.entries[selected].name,rows[want]));
}
static void catalogue(const char *const *names,unsigned count) {
    assert(count<=1024);
    free(saved.query_display);
    memset(&saved,0,sizeof(saved));
    for(unsigned i=0;i<count;i++) {rows[i]=names[i];saved.display[i]=i;}
    row_count=saved.count=saved.display_count=count;
}
static int step(unsigned from,bool forward) {
    unsigned out=UINT_MAX;queries=0;
    bool found=kui_games_library_step_query("/Games","",&query,from,forward,&out,kui_log,cancelled);
    assert(!queries);
    assert(found==(out!=UINT_MAX));
    return found?(int)out:-1;
}
int main(void) {
    expected_query=&query;
    /* Groups: '#'(0-1) A(2-4) B(5) D(6-9) | page two: D(8-9 cont.) G(10-12) M(13) S(14-17) */
    static const char *const names[]={
        "007 Racing","4 Wheel Thunder","Aero Wings","alien front","Armada","Bangai-O",
        "Dead or Alive 2","dino crisis","Draconus","Dynamite Cop","Giant Gram","Grandia II","  gunbird 2",
        "MDK2","San Francisco Rush","Shenmue","Skies of Arcadia","Soul Calibur"};
    catalogue(names,sizeof(names)/sizeof(names[0]));
    /* Forward: next group start from anywhere in a group, across pages. */
    assert(step(0,true)==2 && step(1,true)==2 && step(2,true)==5 && step(4,true)==5);
    assert(step(5,true)==6 && step(6,true)==10 && step(7,true)==10 && step(9,true)==10);
    assert(step(10,true)==13 && step(13,true)==14);
    /* Leading spaces are skipped exactly as in the letter picker ("  gunbird 2" is G). */
    assert(step(12,true)==13);
    /* The last group has no next group. */
    assert(step(14,true)==-1 && step(17,true)==-1);
    /* Backward: start of this group, or the previous group's start. */
    assert(step(17,false)==14 && step(14,false)==13 && step(13,false)==10);
    assert(step(12,false)==10 && step(10,false)==6 && step(9,false)==6 && step(8,false)==6);
    assert(step(6,false)==5 && step(5,false)==2 && step(3,false)==2 && step(2,false)==0);
    assert(step(1,false)==0 && step(0,false)==-1);
    assert(step(3,false)==2 && step(9,true)==10 && step(13,true)==14 && step(7,true)==10);
    assert(decodes==18u); /* All steps shared the single initial build. */
    /* A row outside the catalogue never steps. */
    assert(step(18,true)==-1 && step(40,false)==-1);
    cancel_now=true;assert(step(6,true)==-1 && step(12,false)==-1);cancel_now=false;
    /* Edited titles group by the shown title, and a group recurring later is
     * still another run: steps follow list order, never wrap. */
    static const char *const mixed[]={"Alpha","=Beta edit","Bravo","Charlie","=Avalon","Bonus"};
    catalogue(mixed,sizeof(mixed)/sizeof(mixed[0]));
    assert(step(0,true)==1 && step(1,true)==3 && step(3,true)==4 && step(4,true)==5 && step(5,true)==-1);
    assert(step(5,false)==4 && step(4,false)==3 && step(3,false)==1 && step(2,false)==1 && step(1,false)==0);
    /* A single group has no step either way. */
    static const char *const one[]={"Alpha","Armada","Avalon"};
    catalogue(one,3);
    assert(step(0,true)==-1 && step(2,true)==-1 && step(0,false)==-1 && step(2,false)==0);
    /* Compare the two directions at every origin with a direct scan of
     * displayed letters, including later recurrences of the same initial. */
    const char *full[1024];char letter[1024];
    for(unsigned i=0;i<1024;i++) {
        full[i]=names[(i/9u)%18u];letter[i]=kui_games_query_letter("",full[i]);
    }
    catalogue(full,1024);decodes=queries=0;
    for(unsigned i=0;i<1024;i++) {
        unsigned next=i+1;
        while(next<1024 && letter[next]==letter[i])++next;
        int prev=(int)i-1;
        while(prev>0 && letter[prev-1]==letter[prev])--prev;
        assert(step(i,true)==(next==1024?-1:(int)next) && step(i,false)==prev);
    }
    unsigned at=101u;
    assert(!kui_games_library_jump_query("/Games","",'Z',&query,&at,kui_log,never) && at==101u);
    assert(kui_games_library_jump_query("/Games","",'#',&query,&at,kui_log,never) && !at);
    assert(kui_games_library_jump_query("/Games","",'A',&query,&at,kui_log,never) && at==18u);
    assert(decodes==1024 && !queries);
    /* Different filters, display order and disc sets rebuild the index. */
    catalogue(names,18);
    strcpy(query.text,"Armada");
    assert(kui_games_library_jump_query("/Games","",'A',&query,&at,kui_log,never) && !at);
    assert(!kui_games_library_jump_query("/Games","",'B',&query,&at,kui_log,never));
    query.text[0]=0;query.activity=KUI_GAMES_FILTER_RECENT;
    saved.filtered_count[1]=3;
    saved.filtered[1][0]=5;saved.filtered[1][1]=2;saved.filtered[1][2]=6;
    assert(kui_games_library_jump_query("/Games","",'A',&query,&at,kui_log,never) && at==1u);
    assert(step(2,false)==1 && step(0,true)==1);
    query.activity=KUI_GAMES_FILTER_ALL;
    saved.groups[0].count=2;saved.group_display[1]=1;
    assert(kui_games_library_jump_query("/Games","",'X',&query,&at,kui_log,never) && !at);
    assert(!kui_games_library_jump_query("/Games","set",'X',&query,&at,kui_log,never));
    assert(kui_games_library_jump_query("/Games","set",'D',&query,&at,kui_log,never) && !at);
    expected_query=&games_query_pending;
    catalogue(names,18);
    check_seek(11,names[11],'Z',11,true);
    check_seek(11,names[11],'A',2,false);
    check_seek(16,names[16],'Z',16,true);
    games_query_pending.region=KUI_GAMES_REGION_USA;
    catalogue(names+4,14);
    check_seek(11,names[11],'Z',7,true);
    check_seek(17,"missing",'Z',13,true);
    catalogue(names,17);
    check_seek(11,"removed",0,11,false);
    check_seek(17,"removed",0,16,false);
    catalogue(names,16);
    check_seek(16,"removed",0,15,false);
    catalogue(names,0);
    check_seek(8,"removed",0,0,false);
    puts("PASS Games stable row after a favorite removal, narrowed query, empty letter or disappearing page");
    struct kui_games_page partial={.root="/Games",.count=3,.total=17,.has_more=true};
    games_failed_rows(&partial,KUI_GAMES_VIEW_FLOW,true);
    assert(!partial.count && !partial.total && !partial.has_more && partial.activity_notice);
    assert(!strcmp(partial.root,"/Games") && partial.view==KUI_GAMES_VIEW_FLOW && strstr(partial.message,"stopped"));
    strcpy(partial.message,"Storage error");
    games_failed_rows(&partial,KUI_GAMES_VIEW_LIST,false);
    assert(!strcmp(partial.message,"Storage error") && partial.view==KUI_GAMES_VIEW_LIST);
    free(saved.query_display);
    puts("PASS Games letter navigation: 2,048 steps, one query build, zero intermediate pages, filters, edits and disc sets");
    return 0;
}
'''

with tempfile.TemporaryDirectory(prefix="kui-games-letter-") as work:
    source = Path(work) / "letters.c"
    source.write_text(PROGRAM)
    binary = Path(work) / "letters"
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
                    "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-fsanitize=address,undefined",
                    "-fno-omit-frame-pointer",
                    "-I" + str(ROOT / "include"), "-I" + str(ROOT / ".deps/fatfs/source"),
                    "-I" + str(ROOT / "firmware/kui-wifi/components/kwlink/include"),
                    str(source), str(ROOT / "src/core/games_query.c"), "-o", str(binary)], check=True)
    subprocess.run([str(binary)], check=True,
                   env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0", UBSAN_OPTIONS="halt_on_error=1"))
