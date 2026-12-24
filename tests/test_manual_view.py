#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Replay the manual reader's production loop: what is on screen while a page loads."""
import os
from pathlib import Path
import re
import shlex
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]
viewer = (root / "src/dreamcast/media_view.c").read_text()


def function(name):
    match = re.search(r"^[\w *]+\b" + name + r"\([^;{}]*\)\s*\{", viewer, re.M)
    assert match, name
    depth, end = 1, match.end()
    while depth:
        depth += (viewer[end] == "{") - (viewer[end] == "}")
        end += 1
    return viewer[match.start():end]


prefix = r"""
#include "kui/media_container.h"
#include "kui/shell_font.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
enum { SCREEN_W=640, SCREEN_H=480, VIEW_W=576, VIEW_H=390, VIEW_TOP=22 };
enum { CONT_A=1, CONT_B=2, CONT_X=4, CONT_Y=8, CONT_DPAD_UP=16, CONT_DPAD_DOWN=32,
       CONT_DPAD_LEFT=64, CONT_DPAD_RIGHT=128 };
struct page {uint8_t *rgb;unsigned w,h,channels;};

/* Two display pages, as on the console. Without the canvas the reader
 * paints the hidden one directly and it still holds an older frame. */
static uint16_t pages[2][SCREEN_W*SCREEN_H],*vram_s=pages[0],*shown=pages[1];
static char text[100],shown_text[100];
static uint64_t now;
static unsigned loads,presents,live,loaded[8];
static const unsigned *script;
static unsigned fail_at;
static bool direct;

static void vid_clear(int r,int g,int b) {(void)r;(void)g;(void)b;memset(vram_s,0,sizeof(pages[0]));}
static void present(uint16_t *canvas) {
    assert(!!canvas==!direct && *text);
    if(canvas) memcpy(vram_s,canvas,sizeof(pages[0]));
    shown=vram_s;vram_s=vram_s==pages[0]?pages[1]:pages[0];
    strcpy(shown_text,text);*text=0;
    ++presents;
}
/* One solid cell per letter, so a longer line underneath shows through. */
void kui_shell_font_draw(uint16_t *frame,int x,int y,uint16_t color,const char *s,bool large) {
    assert(x==32 && !large && !*text && y>=VIEW_TOP+VIEW_H && y+(int)KUI_SHELL_FONT_SMALL_HEIGHT<=SCREEN_H);
    strcpy(text,s);
    for(unsigned row=0;row<KUI_SHELL_FONT_SMALL_HEIGHT;++row)
        for(unsigned i=0;i<strlen(s)*8u;++i) frame[((unsigned)y+row)*SCREEN_W+(unsigned)x+i]=color;
}
static uint64_t timer_ms_gettime64(void) {return now;}
static void thd_sleep(unsigned ms) {now+=ms;}
static unsigned step;
static unsigned buttons(void) {return script[step]==1000u?CONT_B:script[step++];}
void kui_cover_image_free(uint8_t *pixels) {if(pixels){assert(live);--live;free(pixels);}}
static uint16_t shade(unsigned number) {return (uint16_t)(0x1111u*(number+1u));}
static void check_line(const uint16_t *frame,const char *s) {
    for(unsigned y=VIEW_TOP+VIEW_H;y<SCREEN_H;++y) for(unsigned x=0;x<SCREEN_W;++x) {
        bool cell=y>=422 && y<422+KUI_SHELL_FONT_SMALL_HEIGHT && x>=32 && x<32+strlen(s)*8u;
        assert(frame[y*SCREEN_W+x]==(cell?0xffff:0));
    }
}
static void check_picture(const uint16_t *frame,uint16_t colour) {
    /* A 390x390 page in the middle, the same fitted and zoomed, black around it. */
    for(unsigned y=0;y<VIEW_TOP+VIEW_H;++y) for(unsigned x=0;x<SCREEN_W;++x)
        assert(frame[y*SCREEN_W+x]==(y>=VIEW_TOP && x>=125 && x<515?colour:0));
}
static const char *load_page(FIL *file,struct kui_media_index *index,unsigned number,struct page *page) {
    assert(file && index && !page->rgb && !live);
    char wanted[40];
    snprintf(wanted,sizeof(wanted),"Loading page %u/%u",number+1u,index->count);
    /* This is where the console spends seconds. The line must be on screen
     * already, and the page being left stays above it where there is a canvas. */
    if(strcmp(shown_text,wanted)) {
        fprintf(stderr,"page %u loads while the screen says: %s\n",number+1u,*shown_text?shown_text:"(menu)");
        abort();
    }
    check_line(shown,wanted);
    check_picture(shown,loads && !direct?shade(loaded[loads-1u]):0);
    loaded[loads++]=number;
    if(fail_at==loads) return "Cannot read manual page";
    page->w=page->h=VIEW_H;page->channels=2;
    page->rgb=malloc(VIEW_H*VIEW_H*2);
    assert(page->rgb);++live;
    for(unsigned i=0;i<VIEW_H*VIEW_H;++i) ((uint16_t *)page->rgb)[i]=shade(number);
    return NULL;
}
"""

checks = r"""
int main(void) {
    static uint16_t canvas[SCREEN_W*SCREEN_H];
    struct kui_media_index index={.count=3};
    FIL file={0};
    /* Next, Y while zoomed, back with X, one more past each end, Back. */
    static const unsigned tour[]={0,0,CONT_DPAD_RIGHT,0,CONT_A,0,CONT_Y,0,CONT_Y,0,CONT_X,0,CONT_X,0,CONT_X,0,1000};
    static const unsigned order[]={0,1,2,1,0};
    for(unsigned run=0;run<4;++run) {
        direct=run&1;
        fail_at=run>=2?2:0;
        script=tour;step=loads=presents=0;now=0;
        *text=0;strcpy(shown_text,"");
        /* The menu is still in the canvas and in both display pages. */
        memset(canvas,0x5a,sizeof(canvas));memset(pages,0x5a,sizeof(pages));
        const char *error=manual_view(&file,&index,direct?NULL:canvas);
        assert(!live && loads==(fail_at?fail_at:5u) && !memcmp(loaded,order,loads*sizeof(*loaded)));
        if(fail_at) {
            assert(error && presents==3);
            continue;
        }
        /* One line and one page for each load, and the zoomed page. */
        assert(!error && presents==11);
        assert(!strcmp(shown_text,"Page 1/3    Left/Right Page    A Zoom    B Back"));
        check_picture(shown,shade(0));
        check_line(shown,shown_text);
    }
    puts("PASS manual reader: the loading line is on screen before a page is read, first page, turns, zoom, both frame paths");
    return 0;
}
"""

parts = [function(n) for n in ("clear_frame", "minimum", "clamp_pan", "page_draw")]
if "page_loading(" in viewer:
    parts.append(function("page_loading"))
parts.append(function("manual_view"))
with tempfile.TemporaryDirectory(prefix="kui-manual-view-") as tmp:
    src, binary = Path(tmp) / "manual.c", Path(tmp) / "manual"
    src.write_text("\n".join([prefix, *parts, checks]))
    subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g", "-Wall", "-Wextra",
                    "-Wpedantic", "-Werror", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                    "-fno-pie", "-no-pie", "-Iinclude", "-I.deps/fatfs/source", str(src), "-o", str(binary)],
                   cwd=root, check=True)
    subprocess.run([str(binary)], env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"), check=True)
