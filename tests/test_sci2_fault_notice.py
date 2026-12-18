#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the halted GUI's first-failure snapshot and real 640x480 font."""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
source = (root / "src/dreamcast/main.c").read_text()
gate = (root / "src/dreamcast/sci2_gate.c").read_text()
evidence = gate[gate.index("static char failure["):gate.index("static void block_storage(")]
start = source.index("static char report_notice[")
notice = source[start:source.index("\n#endif\n#ifdef KUI_SD_RUNTIME", start)]
frame = source[source.index("static bool draw_shell_frame(bool force) {"):]
assert frame.index("if(storage_halted) draw_storage_halt(") < frame.index("kui_viewport_inset(")

program = r"""
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "sci2_gate.h"
#include "sci2_fault.h"
#include "sci2_session.h"
#include "kui/shell_font.h"

static bool halted,lock;
static unsigned lines,logs;
static const char *expected[3];
static uint16_t pixels[640*480];
bool kui_sci2_storage_faulted(void) { return halted; }
bool kui_sci2_storage_blocked(void) { return true; } /* held volume, then fault */
static void mutex_lock(bool *p) {assert(!*p);*p=true;}
static void mutex_unlock(bool *p) {assert(*p);*p=false;}
static void kui_log(const char *format,const char *reason) {
    assert(!lock && halted && strstr(format,"Power") && reason);
    ++logs;
}
static void draw(uint16_t *frame,int x,int y,uint16_t color,const char *text,bool large) {
    assert(!lock && lines<3 && expected[lines] && !strcmp(text,expected[lines]));
    assert(!large && x>=36 && x+(int)kui_shell_font_width(text,large)<=608);
    assert(y>=18 && y+(int)KUI_SHELL_FONT_SMALL_HEIGHT<=96);
    kui_shell_font_draw(frame,x,y,color,text,large);
    ++lines;
}
#define kui_shell_font_draw draw
""" + evidence + notice + r"""
int main(int argc,char **argv) {
    assert(argc==3);
    report_unavailable();
    assert(!lock && !report_blocked && !logs && strstr(report_notice,"busy"));
    expected[0]="Storage halted. No SD log. Power off.";
    expected[1]=*argv[1]?argv[1]:"SCI halted";
    if(!strcmp(argv[2],"write")) {
        kui_sci2_note_request(true,UINT32_MAX,UINT32_MAX);
        expected[2]="Write LBA 4294967295  blocks 4294967295";
    } else if(!strcmp(argv[2],"read")) {
        kui_sci2_note_request(false,0,256);
        expected[2]="Read LBA 0  blocks 256";
    }
    kui_sci2_note_failure(argv[1]);
    halted=true;
    kui_sci2_reset_failure();
    report_unavailable();
    assert(!lock && report_blocked && logs==1);
    /* Neither cleanup nor a subsequent request to save may displace the
     * first diagnosis, including a halt with no physical request. */
    kui_sci2_note_request(false,99,1);
    kui_sci2_note_failure("Cleanup failed");
    report_unavailable();
    draw_storage_halt(pixels);
    assert(lines==(expected[2]?3u:2u));
    for(unsigned y=0;y<480;y++) for(unsigned x=0;x<640;x++)
        if(y<18 || y>=96 || x<32 || x>=608) assert(!pixels[y*640+x]);
    return 0;
}
"""
with tempfile.TemporaryDirectory() as temp:
    src = Path(temp) / "fault.c"
    exe = Path(temp) / "fault"
    src.write_text(program)
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-Wall",
                    "-Wextra", "-Werror", "-Wpedantic", "-Iinclude", "-Isrc/dreamcast",
                    "-DKUI_SCI2_SPECIAL_GUI=1", str(src), "src/dreamcast/shell_font.c",
                    "src/core/japanese_text.c", "-o", str(exe)], cwd=root, check=True)
    for reason, operation in [
        ("SCI2 write TX DMA end mismatch w=4294967295", "write"),
        ("TX poll timeout w=3361 2025ms", "write"),
        ("TX H CH1.set=00001811 w=1859", "write"),
        ("SCI2 read / timeout", "read"),
        ("SCI2 sync / timeout", "none"),
        ("", "none"),
    ]:
        subprocess.run([str(exe), reason, operation], check=True)
print("PASS SCI2 GUI fault notice, physical range, first-fault latch and 640x480 bounds")
