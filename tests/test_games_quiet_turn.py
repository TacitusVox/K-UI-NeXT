#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run the main loop's own redraw decision against a model of a Games page turn.

The text that queues a job's quiet time, the text that ends it and the whole
tail of the loop (from the clock read to the sleep) are compiled from
src/dreamcast/main.c with the real headers. Only the controller, the worker,
the clock and the painting are modelled: a paint is assumed to take 26 ms and
a sleep to end on a 10 ms tick. These are model times, not console timings.
"""
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
main = (ROOT / "src/dreamcast/main.c").read_text()
loop = main[main.index("for(;;) {", main.index("int main(void)")):]
tail_at = loop.index("uint64_t t = timer_ms_gettime64();\n#ifdef KUI_SD_RUNTIME\n        bool menu_drew=false;")
tail_end = "        thd_sleep(33);\n#endif\n"
tail = loop[tail_at:loop.index(tail_end, tail_at) + len(tail_end)]
# Both are empty before this rule existed; the model then fails, not this file.
ended = re.search(r"if\(!busy\) quiet_job_started=0;", loop)
queued = re.search(r"quiet_job_started=action==54[^;]*;(\s*quiet_job_queued=quiet_job_started!=0;)?", loop)
if queued:
    # The time belongs to the job queued in the same block, under the lock,
    # and nothing else in the loop sets it.
    start = loop.index("pending = action; busy = true;")
    assert start < queued.start() < start + 700
    assert loop.index("mutex_lock(&lock);") < ended.start() < start
    assert len(re.findall(r"quiet_job_started\s*=[^=]", main)) == 3
    # "Queued in this pass" is set there and ended by the tail of every pass.
    assert len(re.findall(r"quiet_job_queued\s*=[^=]", main)) == (3 if queued.group(1) else 0)
if "view_changed" in tail:
    # The view as it was just before the hover clip is updated, and not since.
    assert "bool view_changed=games_ui_changed;\n        if(games_hover_update_locked(" in loop
    assert len(re.findall(r"view_changed\s*=[^=]", main)) == 1

program = r'''
#include "kui/ui_rate.h"
#include "kui/sci_video_quiet.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint64_t clock_ms;
static uint64_t timer_ms_gettime64(void) {return clock_ms;}
static unsigned slept,sleeps;
static void thd_sleep(unsigned ms) {
    slept=ms;++sleeps;
    clock_ms=ms?(clock_ms+ms+9u)/10u*10u:clock_ms+1u;
}
static int lock;
static void mutex_lock(int *m) {assert(!*m);*m=1;}
static void mutex_unlock(int *m) {assert(*m);*m=0;}
static struct kui_sci_video_quiet sci_video_quiet;
static unsigned waits;
static void sq_wait(void) {++waits;}

/* The variables of main() that the text uses. */
static bool busy,was_busy;
static unsigned ui_hz_busy;
static uint64_t last_draw,quiet_job_started;
static bool quiet_job_queued,quiet_changed;
static struct {bool games_turning,games_folder_turn,games_refresh,games_seek,games_flow_edge_pending;} shell;

/* The screen. An idle check that is not forced paints only a changed view. */
static struct frame {uint64_t at;bool forced,busy;unsigned page;} frames[4096];
static unsigned painted,page,offered,offered_forced;
static bool draw_shell_frame(bool force) {
    ++offered;offered_forced+=force;
    const struct frame *old=painted?&frames[painted-1u]:NULL;
    if(!force && old && old->busy==busy && old->page==page && clock_ms-old->at<1000u) return false;
    assert(painted<4096u && kui_sci_video_quiet_draw_begin(&sci_video_quiet));
    frames[painted++]=(struct frame){clock_ms,force,busy,page};
    clock_ms+=26u;
    return true;
}
/* view_changed: as games_ui_changed, without the end of a hover clip. */
static void tail(unsigned pressed,bool view_changed,bool games_ui_changed,bool flow_motion,bool is_busy) {
    unsigned hz=ui_hz_busy;
    (void)view_changed;
    @TAIL@
}
static void queue(unsigned action,uint64_t input_at) {
    busy=true;ui_hz_busy=2;(void)action;(void)input_at;
    @QUEUED@
}
static void head(void) {
    @ENDED@
}

/* One worker job: rows are published at rows_at, busy ends at ends_at. */
static struct {uint64_t rows_at,ends_at;bool rows;} job;
static uint64_t press_at;
static unsigned turns,arrived;static bool clip_shown;
static void reset(void) {
    clock_ms=1000;busy=was_busy=quiet_job_queued=quiet_changed=false;ui_hz_busy=KUI_OPT_UI_FULL;
    last_draw=990;quiet_job_started=0;memset(&shell,0,sizeof(shell));memset(&job,0,sizeof(job));
    memset(&sci_video_quiet,0,sizeof(sci_video_quiet));
    painted=1;page=1;turns=arrived=waits=0;clip_shown=false;frames[0]=(struct frame){990,true,false,1};
}
/* One pass of the loop. turn is a job of that many ms, or 0. */
static void pass(unsigned turn,unsigned closing,bool rows,bool stop,bool motion) {
    uint64_t input_at=clock_ms;
    bool changed=false;
    if(busy && stop) {job.rows=false;job.ends_at=clock_ms;}
    if(busy && clock_ms>=job.ends_at) {busy=false;ui_hz_busy=KUI_OPT_UI_FULL;}
    mutex_lock(&lock);
    head();
    if(job.rows && clock_ms>=job.rows_at) {job.rows=false;++page;++arrived;changed=true;shell.games_turning=false;}
    if(turn && !busy) {
        shell.games_turning=true;++turns;press_at=clock_ms;
        queue(54,input_at);
        job.rows=rows;job.rows_at=clock_ms+turn;job.ends_at=job.rows_at+closing;
    }
    bool is_busy=busy;
    mutex_unlock(&lock);
    /* The press that queues a turn also takes down a clip that is playing. */
    bool clip_ended=turn && clip_shown;
    if(clip_ended) clip_shown=false;
    tail(turn || stop,changed,changed || clip_ended,motion,is_busy);
}
static void until(uint64_t end) {while(clock_ms<end) pass(0,0,false,false,false);}

/* Every state in which no page turn is running decides as it did before. */
static void unchanged(void) {
    static const unsigned rates[]={0,2,8,KUI_OPT_UI_FULL};
    static const unsigned ages[]={0,7,8,16,32,33,100,499,500,2000};
    unsigned cases=0;
    for(unsigned bits=0;bits<32u;bits++) for(unsigned hz=0;hz<4;hz++) for(unsigned age=0;age<10;age++) {
        bool pressed=bits&1u,changed=bits&2u,motion=bits&4u,now=bits&8u,before=bits&16u;
        reset();
        clock_ms=5000;busy=now;was_busy=before;ui_hz_busy=rates[hz];last_draw=5000u-ages[age];
        uint64_t drawn=last_draw;
        bool due=kui_ui_menu_flow_redraw_due(motion,now,before,rates[hz],pressed || changed,5000,drawn);
        bool force=pressed || changed || motion || now!=before;
        frames[0]=(struct frame){4999,true,!now,1}; /* so that every offered frame is painted */
        offered=offered_forced=0;
        tail(pressed,changed,changed,motion,now);
        assert(offered==due && offered_forced==(due && force) && was_busy==now && !quiet_changed);
        assert(slept==kui_ui_menu_wait_ms(now,due));
        ++cases;
    }
    printf("PASS quiet page turn: %u other states of the loop paint and sleep as before\n",cases);
}
static void which_jobs(void) {
    for(unsigned action=1;action<=130u;action++) for(unsigned bits=0;bits<32u;bits++) {
        reset();
        shell.games_turning=bits&1u;shell.games_folder_turn=bits&2u;shell.games_refresh=bits&4u;
        shell.games_seek=bits&8u;shell.games_flow_edge_pending=bits&16u;
        quiet_job_started=777;
        queue(action,1234);
        assert(quiet_job_started==(action==54u && bits==1u?1234u:0u));
        assert(quiet_job_queued==(quiet_job_started!=0));
        busy=true;head();assert(quiet_job_started==(action==54u && bits==1u?1234u:0u));
        busy=false;head();assert(!quiet_job_started);
    }
    puts("PASS quiet page turn: only a plain List, Compact or Gallery page turn is quiet, until it ends");
}
static void short_turns(void) {
    for(unsigned length=1;length<=110u;length++) for(unsigned closing=0;closing<25u && length+closing<=110u;closing+=8u) {
        reset();
        pass(length,closing,true,false,false);
        until(3000);
        /* The one new frame: forced, not busy, with the new page. */
        assert(painted>=2u && frames[1].forced && !frames[1].busy && frames[1].page==2u);
        assert(frames[1].at>=press_at+length+closing && frames[1].at<press_at+length+closing+20u);
        assert(painted==2u || frames[2].at-frames[1].at>=1000u);
        assert(!quiet_changed);
    }
    puts("PASS quiet page turn: one that ends within 110 ms paints the new page once and nothing before it");
}
static void long_turns(void) {
    for(unsigned length=130;length<2000u;length+=37u) for(unsigned closing=0;closing<20u;closing+=9u) {
        reset();
        pass(length,closing,true,false,false);
        until(5000);
        assert(frames[1].forced && frames[1].busy && frames[1].page==1u);
        assert(frames[1].at>=press_at+120u && frames[1].at<press_at+130u);
        unsigned i=2;
        for(;i<painted && frames[i].busy;i++) assert(frames[i].at-frames[i-1u].at>=500u);
        assert(i<painted && frames[i].forced && frames[i].page==2u);
        assert(i+1u==painted || frames[i+1u].at-frames[i].at>=1000u);
    }
    puts("PASS quiet page turn: a longer one shows WORKING from 120 ms, then at most twice a second");
}
static void nothing_new(void) {
    /* Stopped with B, or an answer that changes no row: the page stays. */
    for(unsigned stop=0;stop<2;stop++) {
        reset();
        pass(60,0,false,false,false);
        while(clock_ms<1030u) pass(0,0,false,false,false);
        pass(0,0,false,stop,false);
        until(1900);
        assert(!busy && !quiet_changed);
        for(unsigned i=1;i<painted;i++) assert(!frames[i].busy && frames[i].page==1u);
    }
    /* A frame painted inside the turn for another reason may say WORKING;
     * the first idle check after the turn replaces it. */
    for(unsigned reason=0;reason<2;reason++) {
        reset();
        pass(80,0,false,false,false);
        if(reason) (void)kui_sci_video_quiet_request(&sci_video_quiet);
        pass(0,0,false,false,!reason);
        assert(painted==2u && frames[1].busy);
        assert(!reason || (sci_video_quiet.acknowledged && waits==1u));
        if(reason) kui_sci_video_quiet_withdraw(&sci_video_quiet,sci_video_quiet.generation);
        until(1500);
        assert(!busy && !frames[painted-1u].busy && frames[painted-1u].at<=press_at+80u+45u);
    }
    puts("PASS quiet page turn: a stopped or empty turn leaves no WORKING frame; video and motion frames still paint");
}
static void after_a_shown_job(void) {
    reset();
    pass(300,0,true,false,false);
    while(busy && clock_ms<job.ends_at) pass(0,0,false,false,false);
    assert(was_busy);
    unsigned before=painted;
    /* The next turn starts in the pass that sees this one end. */
    pass(200,0,true,false,false);
    assert(busy && was_busy && slept==33u);
    /* The page that pass took is painted in it, whatever the busy cap. */
    assert(painted==before+1u && frames[before].forced && frames[before].busy && frames[before].page==2u);
    until(3000);
    assert(painted>before && !frames[painted-1u].busy && frames[painted-1u].page==3u);
    puts("PASS quiet page turn: one queued as a shown job ends is shown too");
}
static void held(void) {
    static const struct {unsigned delay,interval;} speeds[]={{250,80},{180,50},{400,120}};
    for(unsigned speed=0;speed<3;speed++) {
        reset();
        unsigned previous=0;uint64_t repeat=0;
        while(clock_ms<9000u) {
            unsigned pressed=kui_ui_navigation_repeat_configured(8,clock_ms==1000u?8:0,&previous,&repeat,clock_ms,
                speeds[speed].delay,speeds[speed].interval);
            pass(pressed?3:0,1,true,false,false);
        }
        until(9500);
        unsigned i=1;
        for(;i<painted && i<=turns;i++) assert(!frames[i].busy && frames[i].page==i+1u);
        assert(turns==arrived && i==turns+1u);
        printf("model: held direction, repeat %u/%u ms, 3 ms job: %u ms a page\n",
            speeds[speed].delay,speeds[speed].interval,8000u/turns);
    }
    puts("PASS quiet page turn: a held direction paints every page once and no WORKING frame");
}
/* The held direction repeats in the very pass that sees a turn end. */
static void queued_as_a_turn_ends(void) {
    for(unsigned length=1;length<=110u;length++) {
        reset();
        pass(length,0,true,false,false);
        while(clock_ms<job.ends_at) pass(0,0,false,false,false);
        assert(painted==1u && !was_busy);
        /* This pass takes the first turn's page and queues the second turn:
         * the page is painted now, as the old page of the running turn. */
        pass(length,0,true,false,false);
        assert(busy && !was_busy && !quiet_changed && slept==KUI_UI_QUIET_JOB_POLL_MS);
        assert(painted==2u && frames[1].forced && frames[1].busy && frames[1].page==2u);
        until(3000);
        assert(painted>=3u && frames[2].forced && !frames[2].busy && frames[2].page==3u);
        assert(painted==3u || frames[3].at-frames[2].at>=1000u);
    }
    puts("PASS quiet page turn: a turn queued in the pass that brings the page before it paints that page at once");
}
/* A held direction, whatever the length of the job: 10 s at each repeat. */
static void held_any_length(void) {
    static const struct {unsigned delay,interval;} speeds[]={{250,80},{180,50},{400,120}};
    unsigned worst=0,fewest=100;
    for(unsigned speed=0;speed<3;speed++) for(unsigned length=1;length<=160u;length++) {
        reset();
        unsigned previous=0;uint64_t repeat=0;
        while(clock_ms<11000u) {
            unsigned pressed=kui_ui_navigation_repeat_configured(8,clock_ms==1000u?8:0,&previous,&repeat,clock_ms,
                speeds[speed].delay,speeds[speed].interval);
            pass(pressed?length:0,1,true,false,false);
        }
        unsigned seen=1,pages=0,gap=0;uint64_t last=1000;
        for(unsigned i=1;i<painted;i++) if(frames[i].page!=seen) {
            assert(frames[i].page>seen);
            seen=frames[i].page;++pages;
            if(frames[i].at-last>gap) gap=(unsigned)(frames[i].at-last);
            last=frames[i].at;
        }
        if(11000u-last>gap) gap=(unsigned)(11000u-last);
        if(gap>worst) worst=gap;
        /* Every page that arrived is painted, quiet turn or shown turn. */
        if(pages*100u/turns<fewest) fewest=pages*100u/turns;
        assert(gap<=450u && pages+1u>=arrived && arrived+1u>=turns);
    }
    printf("model: held direction, 1 to 160 ms jobs: never more than %u ms without a new page; "
        "at least %u%% of the turns painted\n",worst,fewest);
    puts("PASS quiet page turn: a held direction keeps painting new pages whatever the length of the job");
}
/* A turn pressed while a hover clip plays over the page. */
static void over_a_clip(void) {
    for(unsigned length=1;length<=110u;length++) for(unsigned rows=0;rows<2;rows++) {
        reset();clip_shown=true;
        pass(length,1,rows,false,false);
        /* The end of the clip is held with the turn, not painted before it. */
        assert(busy && painted==1u && quiet_changed && !clip_shown);
        until(3000);
        /* One frame when the turn ends, also when no new page came. */
        assert(painted>=2u && frames[1].forced && !frames[1].busy && frames[1].page==1u+rows);
        assert(frames[1].at>=press_at+length+1u && frames[1].at<press_at+length+21u);
        assert(painted==2u || frames[2].at-frames[1].at>=1000u);
    }
    /* A longer turn still shows WORKING from 120 ms. */
    reset();clip_shown=true;
    pass(300,0,true,false,false);
    until(3000);
    assert(frames[1].busy && frames[1].page==1u && frames[1].at>=press_at+120u && frames[1].at<press_at+130u);
    /* A page the turn before it brought is still painted at once. */
    reset();
    pass(50,0,true,false,false);
    while(clock_ms<job.ends_at) pass(0,0,false,false,false);
    clip_shown=true;
    pass(50,0,true,false,false);
    assert(painted==2u && frames[1].busy && frames[1].page==2u && !quiet_changed);
    puts("PASS quiet page turn: one pressed over a hover clip paints the new page once and nothing before it");
}
int main(void) {
    (void)quiet_job_started;(void)quiet_job_queued;(void)quiet_changed;
    unchanged();
    short_turns();
    long_turns();
    nothing_new();
    after_a_shown_job();
    held();
    queued_as_a_turn_ends();
    held_any_length();
    over_a_clip();
    which_jobs();
    return 0;
}
'''
program = (program.replace("@TAIL@", tail).replace("@QUEUED@", queued.group(0) if queued else "")
           .replace("@ENDED@", ended.group(0) if ended else ""))
with tempfile.TemporaryDirectory(prefix="kui-quiet-turn-") as work:
    source = Path(work) / "turn.c"
    source.write_text(program)
    binary = Path(work) / "turn"
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
                    "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-DKUI_SD_RUNTIME=1",
                    "-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-pie", "-no-pie",
                    "-Iinclude", "-I.deps/fatfs/source", str(source), "-o", str(binary)], cwd=ROOT, check=True)
    subprocess.run([str(binary)], check=True, timeout=60,
                   env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))
