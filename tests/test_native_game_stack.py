#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The game window: its rule on the host and its place in a build.

docs/cdda-magforce-stack-spec.md, sections 4.2 and 4.3. MagForce Racing
moves its stack into its own cleared data before its first heap call. The
CD music reader's stage (TOY_GAME_STACK=1) admits that call in this launch's
game window: from 0x100 above the loaded file's end up to the pool's start
or the stage's start, whichever is lower. For the one call, the put-back's C
part sets the SCI low hook's two second-window words to it; the pool
installer puts them back.

On the host, include/kui/native_game_stack.h is compiled and run against the
reference model (docs/evidence/cdda-magforce-stack-2026-12-11/window_rule.py):
its 12 cases, the no-window cases, and its sweep with its one property; each
stack pointer in the three aliases, with an unaligned neighbour. Then the
put-back's choice with the put-back's own rules
(include/kui/stage_hook_putback.h). Authored models, not console runs.

With --build DIR (a TOY_GAME_STACK=1 build) it checks the build:
- the markers of the stage and both low readers;
- the pair: the generated header's address is the one the linked SCI reader
  shows, two adjacent hook words holding the top window, each loaded once in
  the whole reader, by the second check;
- the linked SCI hook in the SH model of tools/check_vmu_native_stage_stack.py
  (HeapHook): as linked it refuses MagForce's stack with fault 11; with the
  two words set to MagForce E's window it admits it and refuses outside;
- the stage's linked window functions in the same model, for the reference
  model's cases;
- the set and unset functions by their linked shape and their one caller;
- the installer asks the game question once; the arena installer does not, or once in a TOY_B1_ARENA=1 build
  (docs/cdda-b1-build-spec.md 4, commit 3), whose window functions also run for its six arenas;
- the top-stack test's linked checks (tests/test_native_top_stack.py),
  imported without its mutation cases: markers, the SCI reader's fit, both
  resume offsets, the hook's runs, the stage's two predicates, both
  installers' calls and the put-back's two windows.
No mutation cases (the owner's word of 8 December).

usage: test_native_game_stack.py [--build DIR] [--cc CC] [--tools PREFIX]"""
import argparse
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

sys.dont_write_bytecode = True
ROOT = Path(__file__).resolve().parents[1]
MODEL = ROOT / 'docs/evidence/cdda-magforce-stack-2026-12-11'
for extra in (ROOT / 'tools', ROOT / 'tests', MODEL):
    sys.path.insert(0, str(extra))
import window_rule as w  # noqa: E402
import test_native_top_stack as t  # noqa: E402

ALIASES = (0x00000000, 0x80000000, 0xA0000000)
INTACT, RESTORED, STACK = 1, 2, 3
PAIR_WORD = 0x8C0074E4  # a code word of the SCI reader to damage (the pair, in the accepted build)
MAGFORCE_E = (0x0C093320, 0x8C600000, 0x00A00000)
MAGFORCE_U = (0x0C092D48, 0x8C600000, 0x00A00000)
E_SP, E_SP_LOW, U_SP = 0x0C15BD48, 0x0C15A99C, 0x0C15B768
STAGE = 0x8CE00000
# Round B1 (docs/cdda-b1-build-spec.md 2, 3): the loaded file's end, the arena, and the stack at the borrowed
# call: TrickStyle's own block (its two ends), or the boot stack.
B1_BYTES, BOOT_SP = 0x00047000, (0x0C00F400, 0x0C00F3AC)
TOP_SP = (0x0CFFFFD4, 0x0CFFFF80)   # Quake III's stack at its borrowed call, and lower in the same window
B1_ARENAS = [
    ('TrickStyle E', 0x0C11CA1C, 0x8CDB9000, (0x0C235FA0, 0x0C23DFA0)),
    ('TrickStyle U', 0x0C11BADC, 0x8CDB9000, (0x0C235040, 0x0C23D040)),
    ('Shutokou Battle', 0x0C1158A0, 0x8CD59000, BOOT_SP),
    ('Tokyo Highway Challenge', 0x0C1147E0, 0x8CD59000, BOOT_SP),
    ('Tokyo Xtreme Racer', 0x0C114780, 0x8CD59000, BOOT_SP),
    ('Fire Pro Wrestling D', 0x0C1A3A00, 0x8C2F9000, BOOT_SP),
    # docs/cdda-rogue-spear-study.md 3.1, 6.2: reader R, the same stage form.
    ('Rogue Spear E', 0x0C3210A4, 0x8C3D9500, BOOT_SP),
    # docs/cdda-v-rally-study.md: the same reader form, places at the start of the game's own heap.
    ('Test Drive V-Rally U', 0x0C25A324, 0x8C35FA80, BOOT_SP),
    ('V-Rally 2 E', 0x0C259CE4, 0x8C35F360, BOOT_SP),
    # docs/cdda-b2-build.md: the same reader form; three places above the start-up window, where the window ends.
    ('Reel Fishing Wild U', 0x0C1CC384, 0x8CF99000, BOOT_SP),
    ('Fisheyes Wild', 0x0C1CB944, 0x8CF99000, BOOT_SP),  # docs/cdda-fisheyes-wild-build.md
    ('South Park Rally U', 0x0C130BA4, 0x8CF99000, BOOT_SP),
    ('South Park Rally E', 0x0C131404, 0x8CF99000, BOOT_SP),
    ('Virtual-On J', 0x0C24CC2C, 0x8CF77000, BOOT_SP),
    ('Virtual-On U', 0x0C19ED4C, 0x8C1D9000, BOOT_SP),
    # docs/cdda-mk-gold-study.md: the same reader form.
    ('Mortal Kombat Gold U V1.006', 0x0C618841, 0x8CDB9000, BOOT_SP),
    ('Mortal Kombat Gold U V1.001', 0x0C60FB61, 0x8CDB9000, BOOT_SP),
    ('Mortal Kombat Gold E', 0x0C618E41, 0x8CDB9000, BOOT_SP),
    # docs/cdda-deep-fighter-build.md: the same reader form; like TrickStyle, the game's stack is its first heap block.
    ('Deep Fighter E', 0x0C1D517C, 0x8CF99000, (0x0C4236E0, 0x0C42B6E0)),
    ('Deep Fighter U', 0x0C1D537C, 0x8CF99000, (0x0C423900, 0x0C42B900)),
    ('Deep Fighter G', 0x0C1D517C, 0x8CF99000, (0x0C4236E0, 0x0C42B6E0)),
    ('Deep Fighter F', 0x0C1D54BC, 0x8CF99000, (0x0C423A40, 0x0C42BA40)),
    # docs/cdda-unknown-sound-driver-study.md 4.1: the same reader form, above the start-up window.
    ('Guilty Gear X', 0x0C1797C0, 0x8CF72000, BOOT_SP),
    ('Guilty Gear X, sample disc', 0x0C16A880, 0x8CF78000, BOOT_SP),
    # docs/pack-quake3-cdda-spec.md 3.1: a place at the start of the game's own pool; the game has its stack below
    # 8D000000 by then, as Unreal Tournament does.
    ('Quake III Arena U', 0x0C151544, 0x8C54B460, TOP_SP)]

HOST = r'''
#include <stdio.h>
#include "kui/native_game_stack.h"
#include "kui/stage_hook_putback.h"
static uint32_t cpu[KUI_PUTBACK_WORDS],ram[KUI_PUTBACK_WORDS],copy[KUI_PUTBACK_WORDS];
static bool copy_ok(const volatile uint32_t *c){(void)c;return true;}
static struct kui_native_stack_window window_of(uint32_t c,uint32_t e,uint32_t b,uint32_t n,bool sci,bool plan){
    return kui_native_game_stack_window(kui_native_game_stack_low(c,e),kui_native_game_stack_high(e,b,n),sci,plan);
}
/* The low area as armed; damage: one code word changed in RAM and the cached view. */
static void area(uint32_t damage){
    for(uint32_t i=0;i<KUI_PUTBACK_WORDS;++i)cpu[i]=ram[i]=copy[i]=0x51000000u+i*0x1013u;
    if(damage)cpu[(damage-KUI_PUTBACK_BASE)/4u]=ram[(damage-KUI_PUTBACK_BASE)/4u]=0xdeadbeefu;
}
static unsigned run(uint32_t sp,struct kui_native_stack_window v,uint32_t damage,unsigned *back){
    struct kui_putback_layout layout={0x8c007e00u,0x8c007e20u,56u,0x8c007e60u,16u};
    struct kui_putback_result r;
    area(damage);
    kui_putback_run(cpu,ram,copy,&layout,sp,v.low,v.high,false,copy_ok,&r);
    *back=damage?cpu[(damage-KUI_PUTBACK_BASE)/4u]==copy[(damage-KUI_PUTBACK_BASE)/4u]:1u;
    return (unsigned)r.outcome;
}
int main(void){
    char kind;
    while(scanf(" %c",&kind)==1){
        unsigned int a[8];
        if(kind=='w'){
            if(scanf("%x %x %x %x %x %x",&a[0],&a[1],&a[2],&a[3],&a[4],&a[5])!=6)return 2;
            struct kui_native_stack_window v=window_of(a[0],a[1],a[2],a[3],a[4]!=0,a[5]!=0);
            printf("%08x %08x %08x %08x\n",(unsigned int)kui_native_game_stack_low(a[0],a[1]),
                (unsigned int)kui_native_game_stack_high(a[1],a[2],a[3]),(unsigned int)v.low,(unsigned int)v.high);
        } else if(kind=='s'){
            if(scanf("%x %x %x",&a[0],&a[1],&a[2])!=3)return 2;
            printf("%d\n",(int)kui_native_stack_in(a[0],a[1],a[2]));
        } else if(kind=='p'){
            if(scanf("%x %x %x %x %x %x %x %x",&a[0],&a[1],&a[2],&a[3],&a[4],&a[5],&a[6],&a[7])!=8)return 2;
            struct kui_native_stack_window game=window_of(a[1],a[2],a[3],a[4],a[5]!=0,a[6]!=0);
            struct kui_native_stack_window was=kui_native_putback_window(a[0]);
            struct kui_native_stack_window now=kui_native_game_putback_window(a[0],game);
            unsigned b1,b2,o1=run(a[0],was,a[7],&b1),o2=run(a[0],now,a[7],&b2);
            printf("%08x %08x %u %u %08x %08x %u %u\n",(unsigned int)was.low,(unsigned int)was.high,o1,b1,
                (unsigned int)now.low,(unsigned int)now.high,o2,b2);
        } else return 2;
    }
    return 0;
}
'''


def require(condition, message):
    if not condition:
        raise AssertionError(message)


class Host:
    def __init__(self, cc):
        self.tmp = tempfile.TemporaryDirectory()
        src, self.exe = Path(self.tmp.name) / 'game.c', Path(self.tmp.name) / 'game'
        src.write_text(HOST)
        subprocess.run([cc, '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2', '-I', str(ROOT / 'include'),
                        str(src), '-o', str(self.exe)], check=True)

    def ask(self, lines):
        out = subprocess.run([str(self.exe)], input=''.join(lines), check=True, capture_output=True,
                             text=True).stdout.split('\n')[:-1]
        require(len(out) == len(lines), f'{len(out)} answers for {len(lines)} questions')
        return out


def window_cases():
    """(name, clear begin, clear end, pool, bytes, sci, plan): the reference model's 12 cases at the stage's
    start, its two no-window clears, the other low reader and a reviewed plan."""
    out = [(name, e, w.STAGE, b, n, True, False) for name, e, b, n in w.CASES]
    out += [('the leftover clear did not run', 0, 0, *MAGFORCE_E[1:], True, False),
            ('the leftover clear did not end at the stage', MAGFORCE_E[0], 0x0CD00000, *MAGFORCE_E[1:], True, False),
            ('the clear starts at the load address', w.EXEC, w.STAGE, *MAGFORCE_E[1:], True, False),
            ('MagForce E on the other low reader', MAGFORCE_E[0], w.STAGE, *MAGFORCE_E[1:], False, False),
            ('MagForce E bound to a reviewed plan', MAGFORCE_E[0], w.STAGE, *MAGFORCE_E[1:], True, True)]
    return out


def reference(c, e, b, n, sci, plan):
    return w.game_window(c, e, b, n) if sci and not plan else w.NONE


def host_rule(host):
    rows = []
    for name, c, e, b, n, sci, plan in window_cases():
        for ca in ALIASES:
            for ba in ALIASES:
                rows.append((name, c & w.P | ca if c else 0, e & w.P | ca if e else 0, b & w.P | ba, n, sci, plan))
    out = host.ask([f'w {c:x} {e:x} {b:x} {n:x} {int(sci)} {int(plan)}\n' for _, c, e, b, n, sci, plan in rows])
    for (name, c, e, b, n, sci, plan), line in zip(rows, out):
        low, high, wl, wh = (int(x, 16) for x in line.split())
        want = reference(c, e, b, n, sci, plan)
        require((wl, wh) == want, f'{name} ({c:08x} {e:08x} {b:08x}): {wl:08x} {wh:08x}, the model {want}')
        if want != w.NONE:
            require((low, high) == want, f'{name}: ends {low:08x} {high:08x}')
    print(f'PASS the window on the host: {len(window_cases())} cases ({len(w.CASES)} of the reference model, '
          f'two clears, the load address, the other low reader, a reviewed plan), {len(rows)} with the '
          'aliases of the clear and of the pool')
    # The edge points of MagForce E, each in three aliases with an unaligned neighbour.
    e_window = w.game_window(MAGFORCE_E[0], w.STAGE, *MAGFORCE_E[1:])
    points = (E_SP, E_SP_LOW, e_window[0], e_window[0] - 4, e_window[1], e_window[1] + 4, w.IP[1],
              0x0CFFFE6C, 0x0CE10000, 0x0C600040, 0x0C080000)
    asked = [(p & w.P | a) + d for p in points for a in ALIASES for d in (0, 2)]
    out = host.ask([f's {sp:x} {e_window[0]:x} {e_window[1]:x}\n' for sp in asked])
    for sp, got in zip(asked, out):
        require(got == str(int(w.stack_in(sp, e_window))), f'stack {sp:08x}: {got}')
    print(f'PASS kui_native_stack_in in MagForce E\'s window {e_window[0]:08X}..{e_window[1]:08X} at '
          f'{len(points)} places, {len(asked)} with the aliases and an unaligned neighbour')


def designed(sp, window, in_game, b, n):
    """The reference's designed reader with the host's window and in-window answer."""
    second = window if in_game else w.TOP
    p = sp & w.P
    hook = w.IP[0] <= p <= w.IP[1] or second[0] <= p <= second[1]
    installer = in_game or w.stack_in(sp, w.IP) or (w.stack_in(sp, w.TOP) and w.top_pool_rule(b, n))
    return w.outcome(hook, installer)


def host_sweep(host):
    """The reference model's sweep: every 4 bytes within 64 of each edge and every 0x400 across RAM, with an
    unaligned neighbour, in the three aliases. The designed outcome with the host's window must be the
    reference's, and it may differ from today's only inside the window, from the stop at the hook."""
    windows = dict(zip(w.CASES, host.ask([f'w {e:x} {w.STAGE:x} {b:x} {n:x} 1 0\n' for _, e, b, n in w.CASES])))
    total = changed_total = 0
    for case in w.CASES:
        name, e, b, n = case
        window = tuple(int(x, 16) for x in windows[case].split()[2:])
        require(window == w.game_window(e, w.STAGE, b, n), f'{name}: window {window}')
        edges = {*w.IP, *w.TOP, w.POOL_END, w.STAGE, e, b & w.P, (b + n) & w.P, w.RAM, w.RAM_END}
        if window != w.NONE:
            edges |= set(window)
        points = set(range(w.RAM - 0x1000, w.RAM_END + 0x1000, 0x400))
        for edge in edges:
            points |= set(range(edge - 64, edge + 68, 4))
        points |= {p + 2 for p in list(points)}
        sps = []
        for p in sorted(points):
            for alias in ALIASES:
                sps.append((p & w.P) | alias if w.RAM <= p < 0x10000000 else p & 0xFFFFFFFF)
        answers = host.ask([f's {sp:x} {window[0]:x} {window[1]:x}\n' for sp in sps])
        changed = 0
        for sp, got in zip(sps, answers):
            in_game = got == '1'
            require(in_game == w.stack_in(sp, window), f'{name}: {sp:08x} in the window: {got}')
            was, now = w.today(sp, b, n), designed(sp, window, in_game, b, n)
            require(now == w.designed(sp, e, w.STAGE, b, n), f'{name}: {sp:08x}: {now}')
            if was != now:
                changed += 1
                require(in_game and was == w.BUILD and now == w.RUNS, f'{name}: {sp:08x}: {was} -> {now}')
            else:
                require(not in_game, f'{name}: {sp:08x} in the window, unchanged: {was}')
        total += len(sps)
        changed_total += changed
        print(f'  {name}: {len(sps):,} tried, {changed:,} differ, 0 outside the rule')
    print(f'PASS the sweep on the host: {total:,} stack pointers over {len(w.CASES)} cases, {changed_total:,} '
          'differ from today, each inside the window, from the stop at the hook to going on')


# name, stack pointer, (file end, pool, bytes), sci, plan, damage, (window, outcome)
def putback_cases():
    e_window = w.game_window(MAGFORCE_E[0], w.STAGE, *MAGFORCE_E[1:])
    return [
        ('MagForce E, intact', E_SP, MAGFORCE_E, True, False, 0, (e_window, INTACT)),
        ('MagForce E, a code word damaged', E_SP, MAGFORCE_E, True, False, PAIR_WORD, (e_window, RESTORED)),
        ('MagForce E, lowest entry stack, damaged', E_SP_LOW, MAGFORCE_E, True, False, PAIR_WORD,
         (e_window, RESTORED)),
        ('MagForce U, intact', U_SP, MAGFORCE_U, True, False, 0,
         (w.game_window(MAGFORCE_U[0], w.STAGE, *MAGFORCE_U[1:]), INTACT)),
        ('MagForce E, other low reader (no window)', E_SP, MAGFORCE_E, False, False, PAIR_WORD, (w.IP, STACK)),
        ('MagForce E, a reviewed plan (no window)', E_SP, MAGFORCE_E, True, True, PAIR_WORD, (w.IP, STACK)),
        ('MagForce E, pool 0xFC above the file (no window)', E_SP, (0x0C100000, 0x8C1000FC, 0x00EFFF04),
         True, False, PAIR_WORD, (w.IP, STACK)),
        ('MagForce E, 4 below the window', e_window[0] - 4, MAGFORCE_E, True, False, PAIR_WORD, (w.IP, STACK)),
        ('IP window, damaged', 0x0C00F000, MAGFORCE_E, True, False, PAIR_WORD, (w.IP, RESTORED)),
        ('IP window, intact', w.IP[1], MAGFORCE_E, True, False, 0, (w.IP, INTACT)),
        ('top window (UT), damaged', t.UT_SP, MAGFORCE_E, True, False, PAIR_WORD, (w.TOP, RESTORED)),
        ('top window, intact', w.TOP[0], MAGFORCE_E, True, False, 0, (w.TOP, INTACT)),
    ]


def host_putback(host):
    rows = []
    for name, sp, (e, b, n), sci, plan, damage, want in putback_cases():
        for alias in ALIASES:
            for d in (0, 2):
                rows.append((f'{name} {(sp | alias) + d:08x}', (sp | alias) + d, e, b, n, sci, plan, damage,
                             want if not d else None))
    out = host.ask([f'p {sp:x} {e:x} {w.STAGE:x} {b:x} {n:x} {int(sci)} {int(plan)} {damage:x}\n'
                    for _, sp, e, b, n, sci, plan, damage, _ in rows])
    for (label, sp, e, b, n, sci, plan, damage, want), line in zip(rows, out):
        v = [int(x, 16) for x in line.split()]
        was, was_outcome, was_back, now, now_outcome, now_back = (v[0], v[1]), v[2], v[3], (v[4], v[5]), v[6], v[7]
        if want is None:  # the unaligned neighbour: no window admits it
            require(now_outcome == STACK and was_outcome == STACK, f'{label}: {line}')
            continue
        window, outcome = want
        require(now == window and now_outcome == outcome, f'{label}: {line}')
        if outcome == RESTORED:
            require(now_back == 1, f'{label}: the damaged word is not back')
        in_game = w.stack_in(sp, reference(e | 0x80000000, w.STAGE, b, n, sci, plan))
        if in_game:
            require(was_outcome == STACK, f'{label}: today\'s outcome {was_outcome}')
        else:
            require((was, was_outcome, was_back) == (now, now_outcome, now_back), f'{label}: not as today: {line}')
    print(f'PASS the put-back\'s choice on the host ({len(putback_cases())} cases, {len(rows)} with the aliases '
          'and an unaligned neighbour): a game-window stack is put back in its window (INTACT, or RESTORED '
          'with the word back) where today\'s gives STACK; no window, IP and top window as today')


def host_b1(host):
    """An arena launch of the B1 reader asks for the window as an ordinary one (its plan argument is false)."""
    count = 0
    for name, e, begin, sps in B1_ARENAS:
        window = w.game_window(e, w.STAGE, begin, B1_BYTES)
        require(window == (((e + 0x100 + 3) & ~3), min(begin, STAGE) & w.P), f'{name}: window {window}')
        line = host.ask([f'w {e | 0x80000000:x} {STAGE:x} {begin:x} {B1_BYTES:x} 1 {plan}\n' for plan in (0, 1)])
        got = [tuple(int(x, 16) for x in one.split()[2:]) for one in line]
        require(got == [window, w.NONE], f'{name}: {got}')
        top = all(w.stack_in(sp, w.TOP) for sp in sps)
        require(not top or w.top_pool_rule(begin, B1_BYTES), f'{name}: the arena does not end below the top window')
        moved = sps != BOOT_SP and not top
        # The stack at the call; the boot stack; below the start-up window the arena's own start is the window's
        # end, 4 above it is out.
        want = [(sp, moved) for sp in sps] + [(sp, False) for sp in BOOT_SP]
        want += [(begin + 4, False), (begin + B1_BYTES // 2, False), (begin + B1_BYTES - 4, False), (e, False),
                 (e + 0x80, False), (window[0], True), (window[0] - 4, False)]
        asked = [((sp & w.P) | alias, inside) for sp, inside in want for alias in ALIASES]
        out = host.ask([f's {sp:x} {window[0]:x} {window[1]:x}\n' for sp, _ in asked])
        for (sp, inside), answer in zip(asked, out):
            require(answer == str(int(inside)), f'{name}: stack {sp:08x}: {answer}')
        # The put-back: a moved stack in the game window (today: STACK), the boot stack in the IP window.
        for sp in sps:
            out = host.ask([f'p {(sp | 0x80000000):x} {e:x} {w.STAGE:x} {begin:x} {B1_BYTES:x} 1 0 {d:x}\n'
                            for d in (0, PAIR_WORD)])
            for line, outcome in zip(out, (INTACT, RESTORED)):
                v = [int(x, 16) for x in line.split()]
                home = window if moved else w.TOP if top else w.IP
                require((v[4], v[5]) == home and v[6] == outcome and v[7] == 1 and
                        v[2] == (STACK if moved else outcome), f'{name}: {sp:08x}: {line}')
        count += len(asked)
    print(f'PASS round B1 on the host: {len(B1_ARENAS)} arena launches, the window from the file\'s end + 0x100 to '
          f'the arena or the start-up window; both TrickStyle stacks in it, the boot stack, Quake III\'s at the top of '
          f'memory and the arena out of it ({count} stack '
          'pointers); a fixed plan\'s launch still has no window')


def host(cc):
    h = Host(cc)
    try:
        host_rule(h)
        host_sweep(h)
        host_putback(h)
        host_b1(h)
    finally:
        h.tmp.cleanup()


# ---- linked ---------------------------------------------------------------

HOOK = '_kui_vmu_observe_heap_hook'
LOW_BASE = 0x8C004000
GAME_MARKER = '__kui_native_owner_stack_game_stage'
WINDOW_FNS = ('_native_game_stack_low', '_native_game_stack_high')


def window_model(css):
    class Window(css.Machine):
        """The stage's linked native_game_window and the two functions it calls, on the installer's own stack,
        with the stage's variables it reads given in memory."""
        def __init__(self, stage, bodies, symbol, stack_top, args, memory, seed):
            super().__init__(stage, symbol, seed, 15, stack_top)
            self.bodies, self.memory = bodies, memory
            self.r[4:4 + len(args)] = list(args)
            self.before = self.r.copy(), self.pr

        def code(self, address, size):
            for base, blob in self.bodies.items():
                if base <= address and address + size <= base + len(blob):
                    return blob[address - base:address - base + size]
            raise AssertionError(f'the window leaves its functions at {address:08x}')

        def read(self, address):
            if address in self.memory:
                return self.memory[address]
            return super().read(address)

        def plain(self, word, pc):
            if word & 0xF00F == 0x600A:  # negc Rm,Rn
                n, m = word >> 8 & 15, word >> 4 & 15
                value = -self.r[m] - (self.sr & 1)
                self.r[n] = value & 0xFFFFFFFF
                self.t(value < 0)
                return
            super().plain(word, pc)

        def call(self, target):
            require(target == self.stop_pc or any(base <= target < base + len(blob)
                                                 for base, blob in self.bodies.items()),
                    f'the window branches to {target:08x}')
            return False

        def result(self):
            self.run()
            registers, pr = self.before
            require(self.r[8:] == registers[8:] and self.pr == pr, 'the window does not keep r8-r15 and PR')
            return self.r[0], self.r[1]
    return Window


def stage_windows(css, stage, stack_top, b1):
    """The linked bodies of the two ends and of native_game_window, for every window case; on a B1 build
    (b1) also for its six arenas, whose launches set native_fixed and native_arena."""
    from check_vmu_native_worker_gateway import symbol_bytes
    Window = window_model(css)
    bodies = {}
    for name in (*WINDOW_FNS, '_native_game_window'):
        base, body, _ = symbol_bytes(stage, name, 2)
        bodies[base] = body
    s = stage[4]
    begin, end, call, fixed = (s[n][0] for n in ('_leftover_clear_begin', '_leftover_clear_end', '_native_call',
                                                 '_native_fixed'))
    manifest = s['_manifest'][0]
    runs = 0
    cases = [(*case, None) for case in window_cases()]
    if b1:
        arena_word = s['_native_arena'][0]
        cases = [(*case[:-1], arena_word) for case in cases]
        cases += [(name, e, w.STAGE, a, B1_BYTES, True, 'arena', arena_word) for name, e, a, _ in B1_ARENAS]
        cases += [('an arena on the other low reader', *B1_ARENAS[0][1:2], w.STAGE, B1_ARENAS[0][2], B1_BYTES, False,
                   'arena', arena_word)]
    for name, c, e, b, n, sci, plan, arena_word in cases:
        arena, plan = plan == 'arena', plan is True
        for seed in range(2):
            want = reference(c, e, b, n, sci, plan)
            c1, e1 = c | 0x80000000 if c else 0, e | 0x80000000 if e else 0
            low = Window(stage, bodies, WINDOW_FNS[0], stack_top, (c1, e1), {}, seed).result()[0]
            high = Window(stage, bodies, WINDOW_FNS[1], stack_top, (e1, b, n), {}, seed).result()[0]
            ends = w.game_window(c, e, b, n)  # the two ends know nothing of the route or a plan
            window = (low, high) if low <= high else w.NONE
            require(window == ends, f'{name}: linked ends {low:08x} {high:08x}, the model {ends}')
            # struct kui_vmu_native_heap_call: entry_begin at 12, entry_bytes at 16; struct
            # kui_retail_manifest: reader at 48 (1 the SCI reader, 2 the other low reader).
            memory = {begin: c1, end: e1, call + 12: b, call + 16: n, fixed: int(plan or arena),
                      manifest + 48: 1 if sci else 2}
            if arena_word is not None:
                memory[arena_word] = int(arena)
            got = Window(stage, bodies, '_native_game_window', stack_top, (), memory, seed).result()
            require(got == want, f'{name}: linked native_game_window {got[0]:08x} {got[1]:08x}, the model {want}')
            runs += 3
    return runs


def pair_scenarios(name, low, high):
    """(scenario, register arguments, None for a clean run or the detail of its refusal). A leading word
    names what the model's memory gets wrong: the RAM word, the CPU's view, or RAM not taking the write."""
    if name == '_native_game_stack_set':
        return [('INTACT', (INTACT, low, high), None), ('RESTORED', (RESTORED, low, high), None),
                ('STACK', (STACK, low, high), 0x47530003), ('COPY', (4, low, high), 0x47530004),
                ('AGAIN', (5, low, high), 0x47530005), ('words not linked', ('ram0', INTACT, low, high), 0x47530010),
                ('the CPU\'s view not linked', ('cpu1', INTACT, low, high), 0x47530010),
                ('RAM does not take the write', ('stuck', INTACT, low, high), 0x47530011)]
    return [('window', (low, high), None), ('words not the window', ('ram0', low, high), 0x47530012),
            ('the CPU\'s view not the window', ('cpu1', low, high), 0x47530012),
            ('RAM does not take the write', ('stuck', low, high), 0x47530013)]


def PairRun(css, stage, name, stack_top, pair, args, scenario):
    """The linked set or unset function in the SH model, with the pair in RAM and in a write-back operand
    cache: a store through P1 reaches RAM only by ocbp of its line. native_report ends the run."""
    report_at = stage[4]['_native_report'][0]
    setting = name == '_native_game_stack_set'
    fault = args[0] if isinstance(args[0], str) else None
    args = args[1:] if fault else args
    holds = w.TOP if setting else args[-2:]

    class Run(css.Machine):
        def __init__(self, seed):
            super().__init__(stage, name, seed, 15, stack_top)
            self.r[4:4 + len(args)] = list(args)
            self.ram = {pair: holds[0], pair + 4: holds[1]}
            self.cache = {}
            if fault == 'ram0':
                self.ram[pair] ^= 4
            if fault == 'cpu1':
                self.cache[pair + 4] = holds[1] ^ 4
            self.events, self.report = [], None

        def where(self, address):
            p = address & 0x1FFFFFFF | 0x80000000
            if p in (pair, pair + 4):
                return p, address >> 29 == 5
            return None, False

        def read(self, address):
            at, uncached = self.where(address)
            if at is None:
                return super().read(address)
            self.events.append(('read', at, 'ram' if uncached else 'cpu'))
            return self.ram[at] if uncached else self.cache.get(at, self.ram[at])

        def write(self, address, value):
            at, uncached = self.where(address)
            if at is None:
                return super().write(address, value)
            require(not uncached, f'{name}: a store through P2 at {address:08x}')
            self.events.append(('store', at, value))
            self.cache[at] = value

        def plain(self, word, pc):
            if word & 0xF0FF == 0x00A3:
                line = self.r[word >> 8 & 15] & ~31
                self.events.append(('ocbp', line))
                for at in [a for a in self.cache if a & ~31 == line]:
                    if fault != 'stuck':
                        self.ram[at] = self.cache[at]
                    del self.cache[at]
                return
            if word & 0xF00F == 0x3000:
                self.events.append(('cmp',))
            super().plain(word, pc)

        def call(self, target):
            if target == report_at:
                self.report = (self.r[4], self.r[5])
                self.pc = self.stop_pc
                return True
            require(target == self.stop_pc or self.base <= target < self.base + len(self.blob),
                    f'{name} calls {target:08x}')
            return False

        def result(self):
            self.run()
            memory = {'ram': (self.ram[pair], self.ram[pair + 4]),
                      'cpu': (self.cache.get(pair, self.ram[pair]), self.cache.get(pair + 4, self.ram[pair + 4]))}
            return self.events, self.report, memory
    return Run(0)


def linked(build, tools):
    import check_vmu_native_worker_gateway as gw
    import test_stage_hook_putback as hp
    from check_loader_layout import inspect_elf
    from check_vmu_native_heap_probe import heap_resume_offset
    from hook_putback_symbols import reader
    import game_stack_symbols as gs
    css = t.stage_stack_model()
    config = (build / 'toy-suite-config').read_text().split()
    require({'TOY_GAME_STACK=1', 'TOY_TOP_STACK=1', 'TOY_HOOK_PUTBACK=1'} <= set(config),
            'not a TOY_GAME_STACK=1 build')
    stage, sci, legacy = (gw.read_elf(build / n) for n in ('stage.elf', 'resident-sci.elf', 'resident-legacy.elf'))

    # Markers.
    require(stage[4].get(GAME_MARKER) == t.ABS_ONE, 'the stage lacks its game-window marker')
    require(not any('owner_stack_game' in n for n in (*sci[4], *legacy[4])), 'a low reader carries a game marker')
    require(stage[4].get('__kui_native_owner_stack_top_stage') == t.ABS_ONE and
            sci[4].get('__kui_native_owner_stack_top_hook') == t.ABS_ONE,
            'the stage or the SCI hook lacks its top-window marker')
    require(stage[4].get('__kui_native_owner_stack_ip_stage') == t.ABS_ONE and
            sci[4].get('__kui_native_owner_stack_ip_hook') == t.ABS_ONE and
            legacy[4].get('__kui_native_owner_stack_ip_hook') == t.ABS_ONE,
            'an IP-window marker is missing')
    require(not any('owner_stack_top' in n for n in legacy[4]), 'the legacy hook carries a top marker')
    print('PASS markers: the stage carries the game window, the top window and the IP window; the SCI hook '
          'the top and IP windows; the legacy hook the IP window only')

    # The pair.
    hook_base, hook, _ = gw.symbol_bytes(sci, HOOK, 2)
    pair_bytes = struct.pack('<II', *w.TOP)
    require(hook.count(pair_bytes) == 1, 'the hook does not hold the top window once as two adjacent words')
    pair = hook_base + hook.index(pair_bytes)
    require(not pair & 3, f'the pair at {pair:08x} is not aligned')
    header = (build / 'game_stack_symbols.h').read_text()
    for text in (f'KUI_NATIVE_GAME_STACK_PAIR 0x{pair:08x}u', f'KUI_NATIVE_GAME_STACK_PAIR_LOW 0x{w.TOP[0]:08x}u',
                 f'KUI_NATIVE_GAME_STACK_PAIR_HIGH 0x{w.TOP[1]:08x}u'):
        require(text in header, f'the generated header lacks {text}')
    require(gs.pair(build / 'resident-sci.elf') == (pair, *w.TOP), 'the generator does not prove the same pair')
    blob = (build / 'resident-sci.bin').read_bytes()
    require(blob[hook_base - LOW_BASE:hook_base - LOW_BASE + len(hook)] == hook, 'the .bin does not hold the hook')
    halves = [(LOW_BASE + 2 * i, op) for i, op in enumerate(struct.unpack('<%dH' % (len(blob) // 2), blob))]
    loads = {at: [a for a, op in halves if op >> 12 == 0xD and ((a + 4) & ~3) + 4 * (op & 0xFF) == at]
             for at in (pair, pair + 4)}
    require(all(len(v) == 1 for v in loads.values()), f'loads of the pair in the whole reader: {loads}')
    low_load, high_load = loads[pair][0], loads[pair + 4][0]
    ops = [struct.unpack_from('<H', blob, low_load - LOW_BASE + 2 * i)[0] for i in range(6)]
    require(high_load == low_load + 6 and ops[1] & 0xF00F == 0x3002 and ops[2] >> 8 == 0x8B and
            ops[4] & 0xF00F == 0x3006 and ops[5] >> 8 == 0x8B and hook_base <= low_load < hook_base + len(hook),
            'the pair is not loaded by the hook\'s second check')
    print(f'PASS the pair: {pair:08X} and {pair + 4:08X} in the SCI hook hold {w.TOP[0]:08X} {w.TOP[1]:08X}, '
          f'loaded once each in the whole reader, at {low_load:08X} and {high_load:08X} (the second check); '
          'the generated header names them; the generator proves the same pair')

    # The hook in the SH model.
    stack = css.typed_stack(stage)
    e_window = w.game_window(MAGFORCE_E[0], w.STAGE, *MAGFORCE_E[1:])
    at = pair - hook_base
    set_hook = hook[:at] + struct.pack('<II', *e_window) + hook[at + 8:]
    runs = 0
    for sp in (E_SP, E_SP_LOW):
        runs += t.hook_runs(css, sci, stage, stack, sp, True)
    for sp in w.IP:
        runs += t.hook_runs(css, sci, stage, stack, sp, False)
        runs += t.hook_runs(css, sci, stage, stack, sp, False, body=set_hook)
    for sp in (E_SP, E_SP_LOW, *e_window):
        runs += t.hook_runs(css, sci, stage, stack, sp, False, body=set_hook)
    outside = (e_window[0] - 4, e_window[1] + 4, 0x0C600040, 0x0CE10000, 0x0C080000, 0x0CFFFE6C)
    for sp in outside:
        runs += t.hook_runs(css, sci, stage, stack, sp, True, body=set_hook)
    print(f'PASS the SCI hook as linked refuses MagForce E\'s {E_SP:08X} and {E_SP_LOW:08X} with fault 11; '
          f'with the two words holding its window {e_window[0]:08X} {e_window[1]:08X} it admits them and both '
          'ends, and refuses 4 outside either end, the lease, the stage, the loaded file and the top of RAM; '
          f'the IP window\'s ends admitted in both states ({runs} runs, three aliases)')

    # The stage's window functions.
    b1 = 'TOY_B1_ARENA=1' in config
    runs = stage_windows(css, stage, stack[2], b1)
    print(f'PASS the stage\'s linked native_game_stack_low, native_game_stack_high and native_game_window give '
          f'the reference model\'s window for its {len(window_cases())} cases'
          + (f' and for {len(B1_ARENAS)} arena launches' if b1 else '') + f' ({runs} model runs, two seeds)')

    # The set and unset functions, by their linked shape and their one caller.
    dis = subprocess.run([tools + 'objdump', '-d', str(build / 'stage.elf')], check=True, capture_output=True,
                         text=True).stdout
    fn = hp.functions(dis)
    p1, p2 = pair, pair | 0x20000000
    arena = ['_native_arena_install'] if b1 else []
    for name, callers in (('_native_game_stack_set', ['_kui_native_hook_putback_run']),
                          ('_native_game_stack_unset', ['_kui_vmu_observe_stage_install', *arena])):
        body = hp.code(fn[name])
        values = {hp.literal(c)[0] for a, o, r, c in body if c}
        require({p1, p2, *w.TOP} <= values, f'{name}: literals ' + ' '.join(f'{v:08x}' for v in sorted(values)))
        for scenario, args, want in pair_scenarios(name, *e_window):
            events, report, memory = PairRun(css, stage, name, stack[2], p1, args, scenario).result()
            kinds = [k for k, *_ in events]
            stores = [e for e in events if e[0] == 'store']
            if want is None:
                value = tuple(args[-2:]) if name == '_native_game_stack_set' else w.TOP
                require(report is None, f'{name} {scenario}: reported {report}')
                require([(a, v) for _, a, v in stores] == [(p1, value[0]), (p1 + 4, value[1])],
                        f'{name} {scenario}: stores {stores}')
                first = kinds.index('store')
                require('cmp' in kinds[:first] and kinds[first + 1] == 'store' and
                        kinds[first + 2:first + 3] == ['ocbp'] and 'cmp' in kinds[first + 3:] and
                        'store' not in kinds[first + 2:], f'{name} {scenario}: order {kinds}')
                require({e[1] for e in events if e[0] == 'ocbp'} == {p1 & ~31, (p1 + 4) & ~31} and
                        memory == {'ram': value, 'cpu': value},
                        f'{name} {scenario}: published {events}, memory {memory}')
            else:
                require(report == (2, want), f'{name} {scenario}: report {report}, want {want:08x}')
                if want in (0x47530010, 0x47530012) or want < 0x47530010:
                    require(not stores, f'{name} {scenario}: stores before its refusal {stores}')
        users = sorted(n for n, b in fn.items() if n != name and
                       any((c and hp.literal(c)[1] == name) or
                           (o in ('bsr', 'bra', 'jsr', 'jmp') and f'<{name}>' in r) for a, o, r, c in hp.code(b)))
        require(users == callers, f'{name}: called from {users}')
    print(f'PASS set and unset: each holds {p1:08X} and {p2:08X} and the top window\'s two values; run in the '
          'SH model on every path: compare, two stores to the pair only, ocbp, compare; each refusal on '
          'the stage\'s page 2 with its detail (4753000n, 10, 11; 12, 13), before any store where it '
          'precedes them; set is called only from kui_native_hook_putback_run, unset only from '
          'kui_vmu_observe_stage_install' + (' and native_arena_install' if b1 else ''))

    # The installer's question.
    asks = {n: sum(1 for a, o, r, c in hp.code(b) if c and hp.literal(c)[1] == '_native_game_window')
            for n, b in fn.items()}
    asks = {n: k for n, k in asks.items() if k}
    require(asks == {'_kui_vmu_observe_stage_install': 1, '_kui_native_hook_putback_run': 1, **dict.fromkeys(arena, 1)},
            f'native_game_window is asked by {asks}')
    print('PASS the pool installer asks the game question once (and the put-back once); native_arena_install '
          + ('asks it once (a B1 build)' if b1 else 'does not ask it'))

    # The top-stack test's linked checks, without its mutation cases.
    loads = [p for p in sci[2] if p[0] == 1]
    binary_end, memory_end = max(p[2] + p[4] for p in loads), max(p[2] + p[5] for p in loads)
    variables = reader(build / 'resident-sci.elf')
    require(variables == t.SCI['variables'] and binary_end <= variables and memory_end <= t.GUARD,
            f'resident-sci: binary ends {binary_end:08x}, variables {variables:08x}, memory ends {memory_end:08x}')
    require(sci[4]['_kui_vmu_observe_boot_control'][:2] == t.SCI['control'] and
            sci[4]['_kui_vmu_native_heap_original'][:2] == t.SCI['original'],
            'resident-sci: the control block or the heap original moved')
    offsets = {}
    for name, res in (('resident-sci', sci), ('resident-legacy', legacy)):
        base, body, _ = gw.symbol_bytes(res, HOOK, 2)
        offsets[name] = heap_resume_offset(res[0], inspect_elf(res[0], t.LOW_BASE, t.GUARD), base, body)
    require(set(offsets.values()) == {t.RESUME}, f'resume offsets {offsets}')
    print(f'PASS (top-stack) resident-sci ends {binary_end:08x}, {variables - binary_end} bytes before its '
          f'variables; control and heap original unchanged; both resume offsets {t.RESUME:#x}')
    _, legacy_hook, _ = gw.symbol_bytes(legacy, HOOK, 2)
    for value in w.TOP:
        t.literal_once(hook, value, 'SCI hook')
        require(struct.pack('<I', value) not in legacy_hook, 'the legacy hook carries the top window')
    runs = 0
    for sp in t.HOOK_ADMIT:
        runs += t.hook_runs(css, sci, stage, stack, sp, False)
    for sp in t.HOOK_REFUSE:
        runs += t.hook_runs(css, sci, stage, stack, sp, True)
    for sp in (w.TOP[0], t.UT_SP, w.TOP[1]):
        runs += t.hook_runs(css, legacy, stage, stack, sp, True)
    for sp in w.IP:
        runs += t.hook_runs(css, legacy, stage, stack, sp, False)
    print(f'PASS (top-stack) the SCI hook admits the IP window\'s ends, UT\'s {t.UT_SP:08x}, {w.TOP[0]:08x} and '
          f'{w.TOP[1]:08x}, and refuses with fault 11 outside both windows, in the relay stack and in the pool; '
          f'the legacy hook refuses the top window ({runs} runs, three aliases)')
    Predicate = t.predicate_model(css)
    ok_base, ok_body, _ = gw.symbol_bytes(stage, t.OWNER_OK, 2)
    in_base, in_body, _ = gw.symbol_bytes(stage, t.STACK_IN_FN, 2)
    bad = t.predicate_failures(Predicate, stage, {ok_base: ok_body, in_base: in_body}, stack[2])
    require(not bad, 'linked predicate cases fail: ' + '; '.join(bad[:6]))
    require(in_body.count(struct.pack('<H', 0xC803)) == 1, 'kui_native_stack_in lacks its one alignment test')
    print(f'PASS (top-stack) the stage\'s linked predicate gives every installer case ({len(t.OWNER) * 9} with '
          'the aliases, two register seeds)')
    report = stage[4]['_native_report'][0]
    for name in t.INSTALLERS:
        t.installer_call(stage, name, ok_base, report)
    print('PASS (top-stack) both installers pass the entry SP, pool start and pool size to the predicate and '
          'report 5 when it refuses')
    _, run_body, _ = gw.symbol_bytes(stage, '_kui_native_hook_putback_run', 2)
    for value in (*w.TOP, *w.IP, in_base):
        require(struct.pack('<I', value) in run_body, f'the put-back run lacks {value:08x}')
    print('PASS (top-stack) the put-back run carries both windows and calls kui_native_stack_in')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path)
    parser.add_argument('--cc', default='cc')
    parser.add_argument('--tools', default='sh-elf-')
    args = parser.parse_args()
    host(args.cc)
    if args.build:
        linked(args.build, args.tools)


if __name__ == '__main__':
    main()
