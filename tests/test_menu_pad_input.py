#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Run main.c's own controller lines against a held direction and the stick.

main.c is not compiled on the host, so controller_buttons() and the lines
between the screenshot chord and the menu input are taken from its text and
compiled with the real helpers of include/kui/ui_rate.h. The model polls every 10 ms, as an idle menu does.
"""
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
main = (ROOT / "src/dreamcast/main.c").read_text()
loop = main[main.index("for(;;) {", main.index("int main(void)")):]


def between(source, before, after):
    """The text between two lines which each occur exactly once."""
    assert source.count(before) == 1 and source.count(after) == 1
    start = source.index(before) + len(before)
    return source[start:source.index(after, start)]


# New presses are taken from this poll's controller state, and the reducer gets
# what the lines under test leave in `pressed`.
assert "unsigned buttons = controller_buttons();\n        unsigned pressed = buttons & ~previous;" in loop
assert "kui_shell_input(&shell,shell_buttons(pressed),busy);" in loop
pad_lines = between(loop,
    "if(splash_active || vmu_virtual_refresh!=KUI_SHELL_NONE)screenshot.pending=0;\n",
    "        if(splash_active) {if(pressed&CONT_B)")
assert "kui_ui_navigation_repeat_configured(held,pressed,&held_navigation,&repeat_at,input_at," in pad_lines

name_at = main.index("static unsigned controller_buttons(void) {")
controller = main[name_at:main.index("\n}\n", name_at) + 3]

program = r'''
#include "kui/ui_rate.h"
#include <assert.h>
#include <stdio.h>
/* The values of KallistiOS's dc/maple/controller.h. */
enum { CONT_B=1u<<1, CONT_A=1u<<2, CONT_START=1u<<3, CONT_DPAD_UP=1u<<4, CONT_DPAD_DOWN=1u<<5,
       CONT_DPAD_LEFT=1u<<6, CONT_DPAD_RIGHT=1u<<7, CONT_Y=1u<<9, CONT_X=1u<<10 };
static struct {int system_saved;} shell;
static unsigned kui_system_repeat_delay_ms(const int *saved) {(void)saved;return 250u;}
static unsigned kui_system_repeat_interval_ms(const int *saved) {(void)saved;return 80u;}
#ifdef KUI_SD_RUNTIME
static unsigned kui_system_stick_deadzone_value(const int *saved) {(void)saved;return 48u;}
#endif
#define KUI_BUTTON_BENCH (1u<<29)
#define KUI_BUTTON_BOOT_LEFT (1u<<30)
#define KUI_BUTTON_MSTATS (1u<<30)
#define MAPLE_FUNC_CONTROLLER 1
typedef struct {int unused;} maple_device_t;
typedef struct {uint32_t buttons;int ltrig,rtrig,joyx,joyy;} cont_state_t;
static cont_state_t controller_state;
static bool controller_present;
static maple_device_t *maple_enum_type(int n,int function) {
    static maple_device_t device;
    assert(!n && function==MAPLE_FUNC_CONTROLLER);
    return controller_present?&device:NULL;
}
static void *maple_dev_status(maple_device_t *device) {assert(device);return &controller_state;}
/* ---- main.c ---- */
''' + controller + r'''
/* ---- main.c ---- */
static struct {unsigned previous,held_navigation;uint64_t repeat_at;} pad;
static unsigned poll(unsigned buttons,uint64_t input_at) {
    const unsigned navigation=CONT_DPAD_UP|CONT_DPAD_DOWN|CONT_DPAD_LEFT|CONT_DPAD_RIGHT;
    unsigned pressed=buttons&~pad.previous,held=buttons&navigation;
    unsigned held_navigation=pad.held_navigation;uint64_t repeat_at=pad.repeat_at;
    pad.previous=buttons;
    /* ---- main.c ---- */
''' + pad_lines + r'''
    /* ---- main.c ---- */
    pad.held_navigation=held_navigation;pad.repeat_at=repeat_at;
    return pressed;
}
static void restart(void) {pad.previous=pad.held_navigation=0;pad.repeat_at=0;}
/* Polls that sent `wanted` while `held` is down from 0 and `tapped` is down
 * for the given time. */
static unsigned sent(unsigned wanted,unsigned held,unsigned tapped,unsigned from,unsigned to) {
    unsigned count=0;
    restart();
    for(unsigned t=0;t<3000;t+=10) {
        unsigned buttons=held|(t>=from && t<to?tapped:0u);
        if(poll(buttons,1000u+t)&wanted) ++count;
    }
    return count;
}
static void one_back(void) {
    /* One tap of B, or one long press, is one Back, wherever it falls in the
     * repeat of a held direction. */
    unsigned most=0;
    for(unsigned phase=0;phase<80;phase+=10)
        for(unsigned tap=10;tap<=1000;tap+=10) {
            unsigned backs=sent(CONT_B,CONT_DPAD_DOWN,CONT_B,1000+phase,1000+phase+tap);
            if(backs>most) most=backs;
            assert(backs);
        }
    printf("most Back steps for one B press while a direction repeats: %u\n",most);fflush(stdout);
    assert(most==1u);
    assert(sent(CONT_B,0,CONT_B,1000,2000)==1u);
    /* A new press with B already held still carries B, so Stop wins. */
    restart();
    assert(poll(CONT_B,1000)==CONT_B);
    assert(!poll(CONT_B,1010));
    assert(poll(CONT_B|CONT_A,1020)==(CONT_A|CONT_B));
    assert(!poll(CONT_B|CONT_A,1030));
    assert(poll(CONT_B|CONT_DPAD_DOWN,1040)==(CONT_DPAD_DOWN|CONT_B));
    /* The held direction keeps repeating on its own. */
    assert(!poll(CONT_B|CONT_DPAD_DOWN,1280));
    assert(poll(CONT_B|CONT_DPAD_DOWN,1290)==CONT_DPAD_DOWN);
}
static void action_on_shown_row(void) {
    /* The reducer moves the row before it tests an action. An action pressed
     * in the poll of a repeat step must act on the row on the screen. */
    static const unsigned actions[]={CONT_A,CONT_X,CONT_Y,CONT_START,CONT_B};
    unsigned moved=0,cases=0;
    for(unsigned i=0;i<sizeof(actions)/sizeof(actions[0]);i++)
        for(unsigned at=300;at<620;at+=10,++cases) {
            unsigned steps=0;
            restart();
            for(unsigned t=0;t<1000;t+=10) {
                unsigned pressed=poll(CONT_DPAD_DOWN|(t>=at && t<at+100?actions[i]:0u),1000u+t);
                if(t==at) {
                    assert(pressed&actions[i]);
                    if(pressed&CONT_DPAD_DOWN) ++moved;
                } else assert(!(pressed&actions[i]));
                if(pressed&CONT_DPAD_DOWN) ++steps;
            }
            /* The dropped step is one step late, never a stopped or a faster
             * list: 250 ms, then one each 80 ms, is 11 steps in a second. */
            assert(steps==10u || steps==11u);
        }
    printf("actions that also moved the row: %u of %u\n",moved,cases);fflush(stdout);
    assert(!moved);
    /* A direction really pressed together with the action stays. */
    restart();
    assert(poll(CONT_DPAD_DOWN|CONT_A,1000)==(CONT_DPAD_DOWN|CONT_A));
    restart();
    assert(poll(CONT_DPAD_DOWN,1000)==CONT_DPAD_DOWN);
    assert(poll(CONT_DPAD_RIGHT|CONT_A,1250)==(CONT_DPAD_RIGHT|CONT_A));
}
static unsigned stick(int x,int y) {
    controller_state=(cont_state_t){.joyx=x,.joyy=y};
    return controller_buttons();
}
static void stick_scroll(void) {
    /* The stick is pushed down for two seconds and leans right and left
     * across the dead zone, as a thumb does. Only DOWN may come out. */
    static const int lean[]={0,20,40,50,60,50,46,52,30,-10,-47,-49,-60,-49,-47,-20};
    unsigned sideways=0,down=0;
    controller_present=true;
    restart();(void)stick(0,0);
    for(unsigned t=0;t<2000;t+=10) {
        unsigned pressed=poll(stick(lean[t/10u%(sizeof(lean)/sizeof(lean[0]))],110),1000u+t);
        if(pressed&(CONT_DPAD_LEFT|CONT_DPAD_RIGHT)) ++sideways;
        if(pressed&CONT_DPAD_DOWN) ++down;
    }
    printf("sideways presses while the stick scrolls down for 2 s: %u, steps down: %u\n",sideways,down);
    fflush(stdout);
    assert(!sideways && down==23u); /* at 0, 250 and each 80 ms after */
    /* A thumb resting on the diagonal is one press and its repeats. */
    restart();(void)stick(0,0);down=sideways=0;
    for(unsigned t=0;t<2000;t+=10) {
        unsigned pressed=poll(stick(80+(int)(t/10u%5u)*2-4,80+(int)(t/10u%3u)*2-2),1000u+t);
        if(pressed&(CONT_DPAD_LEFT|CONT_DPAD_RIGHT)) ++sideways;
        if(pressed&CONT_DPAD_DOWN) ++down;
    }
    assert(!sideways && down==23u);
    /* Everything else about the controller is as it was. */
    assert(!stick(0,0) && !stick(48,-48) && !stick(-48,48));
    assert(stick(49,0)==CONT_DPAD_RIGHT && !stick(0,0) && stick(-49,0)==CONT_DPAD_LEFT);
    assert(!stick(0,0) && stick(0,49)==CONT_DPAD_DOWN && !stick(0,0) && stick(0,-49)==CONT_DPAD_UP);
    assert(!stick(0,0));
    controller_state=(cont_state_t){.buttons=CONT_DPAD_DOWN|CONT_DPAD_RIGHT|CONT_A};
    assert(controller_buttons()==(CONT_DPAD_DOWN|CONT_DPAD_RIGHT|CONT_A));
    controller_state=(cont_state_t){.buttons=CONT_DPAD_LEFT,.joyy=-100,.ltrig=129,.rtrig=129};
    assert(controller_buttons()==(CONT_DPAD_LEFT|CONT_DPAD_UP|(1u<<30)|(1u<<29)));
    controller_state.ltrig=controller_state.rtrig=128;
    assert(controller_buttons()==(CONT_DPAD_LEFT|CONT_DPAD_UP));
    controller_present=false;assert(!controller_buttons());
}
int main(void) {
    one_back();
    action_on_shown_row();
    stick_scroll();
    puts("PASS menu pad input: main.c's own lines, one Back per B press, an action never moves the row by a repeat step, one stick direction at a time");
    return 0;
}
'''
with tempfile.TemporaryDirectory(prefix="kui-menu-pad-") as work:
    test = Path(work) / "pad.c"
    test.write_text(program)
    binary = Path(work) / "pad"
    # The SD menu and the CD boot menu read the controller with one function.
    for runtime in (["-DKUI_SD_RUNTIME"], []):
        subprocess.run([*shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g",
                        "-Wall", "-Wextra", "-Werror", "-Wpedantic", *runtime,
                        "-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-pie", "-no-pie",
                        "-Iinclude", "-I.deps/fatfs/source", str(test), "-o", str(binary)], cwd=ROOT, check=True)
        subprocess.run([str(binary)], check=True, timeout=30,
                       env=dict(os.environ, ASAN_OPTIONS="detect_leaks=0"))
