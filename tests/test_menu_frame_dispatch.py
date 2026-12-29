#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run main.c's own job-end and menu-frame rules on the host.

main.c is not compiled on the host, so each rule is cut from its text and
compiled as it stands.
"""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
SOURCE = (ROOT / "src/dreamcast/main.c").read_text()


def block(marker):
    """The text from marker to the end of its brace block."""
    at = SOURCE.index(marker)
    end = SOURCE.index("{", at) + 1
    depth = 1
    while depth:
        depth += (SOURCE[end] == "{") - (SOURCE[end] == "}")
        end += 1
    return SOURCE[at:end]


def run(name, program):
    with tempfile.TemporaryDirectory(prefix="kui-menu-dispatch-") as work:
        test = Path(work) / (name + ".c")
        binary = Path(work) / name
        test.write_text(program)
        subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
                        "-I" + str(ROOT / "include"), "-I" + str(ROOT / ".deps/fatfs/source"),
                        "-I" + str(ROOT / "firmware/kui-wifi/components/kwlink/include"),
                        "-Wall", "-Wextra", "-Werror", "-Wpedantic", "-fsanitize=address,undefined",
                        "-fno-omit-frame-pointer", str(test), "-o", str(binary)], check=True)
        subprocess.run([str(binary)], check=True, env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))


# The worker's closing log line. A page turn is a job of its own: two lines
# for each would push everything older out of the 1,500-line log.
closing = SOURCE.index('kui_log("Operation ended. Diagnostics page: Y saves the log to SD.");')
closing = SOURCE[SOURCE.rindex("if(action!=12", 0, closing):SOURCE.index("\n", closing)]
run("job_end", r'''
#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
bool games_refresh_pending;
static unsigned logged;
static void kui_log(const char *text) {assert(text);++logged;}
static bool ends_with_line(unsigned action) {
    logged=0;
''' + closing + r'''
    return logged==1u;
}
int main(void) {
    for(unsigned refresh=0;refresh<2;refresh++) {
        games_refresh_pending=refresh;
        for(unsigned action=1;action<256u;action++) {
            /* The startup job, a disc's title read, a File Manager listing
             * and a Games page turn. A library refresh reads the card for
             * the owner and still says that it ended. */
            bool quiet=action==12u || action==27u || action==60u || (action==54u && !refresh);
            assert(ends_with_line(action)==!quiet);
        }
    }
    puts("PASS job end line: a Games page turn is quiet, a library refresh and every other job still say so");
    return 0;
}
''')

# The idle check's own checksum of the view. Only the Diagnostics page draws
# the log (tests/test_shell.c renders every page to show it), so a new log
# line must not repaint any other page.
run("log_rows", r'''
#include "kui/shell.h"
#include "kui/ui_rate.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static struct kui_shell shell;
void kui_shell_fingerprint(const struct kui_shell *s,struct kui_ui_fingerprint *f) {
    kui_ui_fingerprint_bytes(f,&s->page,sizeof(s->page));
}
''' + block("static void fingerprint_pixels(") + "\n" + block("static uint64_t shell_view_fingerprint(") + r'''
static uint64_t of(const struct kui_shell_view *v) {return shell_view_fingerprint(v,"",0);}
int main(void) {
    const char *before[]={"Games list: 3 ms, 9/90 rows /Games","second"};
    const char *after[]={"second","Games list: 4 ms, 9/90 rows /Games"};
    static struct kui_shell_view view,changed;
    view=(struct kui_shell_view){.build="0123456789ab",.message="",.log_lines=before,
        .log_count=2,.total_log_lines=1499};
    for(unsigned page=0;page<=KUI_SHELL_SCI2_CHECK;page++) {
        shell.page=(enum kui_shell_page)page;
        bool diagnostics=page==KUI_SHELL_DIAGNOSTICS;
        uint64_t shown=of(&view);
        assert(of(&view)==shown);
        changed=view;changed.log_lines=after;assert((of(&changed)!=shown)==diagnostics);
        changed=view;changed.log_count=1;assert((of(&changed)!=shown)==diagnostics);
        changed=view;++changed.total_log_lines;assert((of(&changed)!=shown)==diagnostics);
        changed=view;changed.log_truncated=true;assert((of(&changed)!=shown)==diagnostics);
        /* Everything else a page shows still counts on every page. */
        changed=view;changed.message="Stopped";assert(of(&changed)!=shown);
        changed=view;changed.music_volume=1;assert(of(&changed)!=shown);
        changed=view;changed.retries=1;assert(of(&changed)!=shown);
    }
    puts("PASS idle checksum: log rows, counts and the truncation mark count on the Diagnostics page only");
    return 0;
}
''')

# The figures of painted frames. The painting half of draw_shell_frame runs
# with a clock that only its own steps move.
begin = SOURCE.index("    unsigned first=0,rows=480;")
painting = SOURCE[begin:SOURCE.index("    shell_frame_ready=frame!=NULL;\n", begin)]
frame = block("static bool draw_shell_frame(bool force) {")
# The line for the Diagnostics page is in the log before its rows are copied.
assert frame.index("mutex_lock(&lock);\n    paint_cost_opened_locked();") < frame.index("view.log_count=log_window_locked(")
export = SOURCE[SOURCE.index("if(action==116) {"):]
assert export.index("report_idle_cost_locked();") < export.index("problem_report_freeze_locked();")
run("paint_cost", r'''
#define KUI_SCI2_RIPPER 1
#include "kui/shell.h"
#include "kui/ui_rate.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
#define LINE_BYTES 77
static struct kui_shell shell;
static char logged[8][160];
static unsigned lines;
static void append_log_locked(const char *text) {
    assert(lines<8 && strlen(text)<LINE_BYTES);strcpy(logged[lines++],text);
}
static uint64_t now_us=5000000;
static uint64_t timer_us_gettime64(void) {return now_us;}
static const struct {unsigned fb_count;} mode={2},*vid_mode=&mode;
static uint16_t vram[640*480],canvas[640*480],*vram_s=vram;
static unsigned draw_step=24000,copied;
static bool panel;
static bool ripper_panel_only(bool eligible,const struct kui_shell_view *v) {(void)v;return eligible;}
void kui_shell_redraw_ripper_panel(uint16_t *f,const struct kui_shell_view *v) {(void)f;(void)v;now_us+=3000;}
void kui_shell_draw_background(uint16_t *f,const struct kui_shell *s,const struct kui_shell_view *v) {
    (void)f;(void)s;(void)v;now_us+=1000;
}
void kui_shell_draw_content(uint16_t *f,const struct kui_shell *s,const struct kui_shell_view *v,
        kui_shell_text_fn text,void *ctx) {(void)f;(void)s;(void)v;(void)text;(void)ctx;now_us+=draw_step;}
static void kui_viewport_inset(uint16_t *f,unsigned w,unsigned h,unsigned inset,uint16_t color) {
    (void)f;(void)w;(void)h;(void)inset;(void)color;now_us+=5;
}
static void sq_cpy(uint16_t *to,const uint16_t *from,size_t bytes) {
    assert(to>=vram && from>=canvas);copied+=(unsigned)bytes;now_us+=8000;
}
static void sq_wait(void) {now_us+=20;}
static struct kui_ui_idle_cost idle_cost[3];
static struct kui_ui_paint_cost paint_total,paint_recent;
''' + block("static void report_paint_cost_locked(") + "\n" + block("static void report_idle_cost_locked(") + "\n" +
    block("static void paint_cost_opened_locked(") + r'''
static void paint(uint16_t *frame) {
    struct kui_shell_view view={0};
    bool panel_candidate=panel;
    unsigned screen_inset=0;uint16_t theme_background=0;
''' + painting + r'''
}
static void expect(const char *text) {
    if(lines!=1 || strcmp(logged[0],text)) {fprintf(stderr,"%u lines, first: %s\n",lines,logged[0]);assert(!text);}
    lines=0;
}
int main(void) {
    /* Nothing painted, nothing to say. */
    shell.page=KUI_SHELL_DIAGNOSTICS;paint_cost_opened_locked();assert(!lines);
    shell.page=KUI_SHELL_HOME;paint_cost_opened_locked();
    paint(canvas);draw_step=30000;paint(canvas);draw_step=24000;
    paint_cost_opened_locked();assert(!lines);
    /* Frames without the RAM picture have no copy to time, and the Ripper's
     * partial panel is not a page: neither counts. */
    unsigned bytes=copied;
    paint(NULL);assert(copied==bytes);
    panel=true;paint(canvas);panel=false;
    assert(paint_recent.frames==2);
    shell.page=KUI_SHELL_DIAGNOSTICS;paint_cost_opened_locked();
    expect("UI paint 2: draw 56010 us max 31005, copy 16040 us max 8020");
    /* Once per visit, then only what was painted since. */
    paint(canvas);paint_cost_opened_locked();assert(!lines);
    shell.page=KUI_SHELL_GAMES;paint_cost_opened_locked();paint(canvas);
    shell.page=KUI_SHELL_DIAGNOSTICS;paint_cost_opened_locked();
    expect("UI paint 2: draw 50010 us max 25005, copy 16040 us max 8020");
    /* The support export has all of them, and does not disturb the visits. */
    paint(canvas);
    report_idle_cost_locked();
    expect("UI total 5: draw 131025 us max 31005, copy 40100 us max 8020");
    report_idle_cost_locked();
    expect("UI total 5: draw 131025 us max 31005, copy 40100 us max 8020");
    assert(paint_recent.frames==1 && paint_total.frames==4);
    /* An hour at 30 frames a second still fits one log row. */
    paint_total=(struct kui_ui_paint_cost){.frames=108000,.draw_us=2700000000u,.copy_us=864000000u,
        .draw_worst_us=130000,.copy_worst_us=9000};
    report_paint_cost_locked("UI total",&paint_total);assert(lines==1);
    puts("PASS painted-frame figures: whole canvas frames only, one line per Diagnostics visit, totals in the support export");
    return 0;
}
''')
