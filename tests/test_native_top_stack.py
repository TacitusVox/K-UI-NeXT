#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The top stack window: its rules on the host and in a build.

docs/cdda-unreal-stack.md, section 6, checks 1 to 3. Unreal Tournament moves
its whole stack below 8D000000 before its first heap call. The CD music
reader (TOY_TOP_STACK=1) admits that call in a second window,
0CFF0100-0D000000, as well as in the IP window, 0C008100-0C00F400.

On the host, include/kui/native_top_stack.h is compiled and run for the
installers' check (kui_native_owner_stack_ok): every bound of both windows,
Unreal Tournament's stack and pool, the pool-end rule, the relay stack and
the pool itself, each in the three address aliases of the stack and of the
pool's start. Then for the put-back's window choice, with the put-back's own
rules (include/kui/stage_hook_putback.h) on Monaco's pattern. With
KUI_NATIVE_ZERO_TAIL, the zero tail's reserve (kui_native_top_stack_reserve_ok,
docs/cdda-f1-later-round-1-spec.md 3.7): its bounds (the margin exactly, 4
bytes short), the stack outside the top window, a pool over the stack, the
four programs' stacks and pools; and every installer case today's top window
admits, the reserve admits too. Then each listed mutation of the two headers
must fail a case.

With --build DIR (a TOY_TOP_STACK=1 build) it checks the build:
- the markers: the SCI hook and the stage carry the pair, the legacy hook
  neither;
- resident-sci's fit below its variables, and both low readers' resume
  offset (0xA4, which Time Stalkers' preclear needs in both);
- the linked SCI hook, run in the SH model of
  tools/check_vmu_native_stage_stack.py (HeapHook), at the same bounds in the
  three aliases; the legacy hook still refusing the top window; mutations of
  the hook's two new literals must fail a case;
- the stage's linked predicate, run in the same SH model for every host case
  and alias, and mutations of its literals and of its alignment test;
- both installers' calls: the control block's entry SP, pool start and pool
  size as arguments, and native_report(5) when it refuses;
- the put-back's run function carrying both windows.
With --control DIR (the same recipe without the switch) the old SCI hook must
refuse Unreal Tournament's stack with fault 11, as the console showed, and the
old stage must not carry the predicate.

usage: test_native_top_stack.py [--build DIR] [--control DIR] [--cc CC]"""
import argparse
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
sys.path.insert(0, str(ROOT / 'tests'))

IP = (0x0C008100, 0x0C00F400)
TOP = (0x0CFF0100, 0x0D000000)
POOL_END = 0x0CFF0000  # the relay stack's top
UT_SP = 0x0CFFFE6C
UT_POOL = (0x8C313760, 0x00CC98A0)  # ends 8CFDD000
ALIASES = (0x00000000, 0x80000000, 0xA0000000)
RESTORED, STACK = 2, 3

# name, physical stack, pool start, pool bytes, admitted
OWNER = [
    ('IP low end', IP[0], *UT_POOL, True),
    ('IP high end', IP[1], *UT_POOL, True),
    ('IP, Rayman', 0x0C00B3A4, *UT_POOL, True),
    ('IP, 4 below', IP[0] - 4, *UT_POOL, False),
    ('IP, 4 above', IP[1] + 4, *UT_POOL, False),
    ('IP, unaligned', 0x0C00ED02, *UT_POOL, False),
    ('IP, a pool to the end of RAM', 0x0C00ED00, 0x8C010000, 0x00FF0000, True),
    ('IP, a wrapping pool', 0x0C00ED00, 0x8C010000, 0xFFFFFFF0, True),
    ('UT', UT_SP, *UT_POOL, True),
    ('top low end', TOP[0], *UT_POOL, True),
    ('top high end', TOP[1], *UT_POOL, True),
    ('top, 4 below', TOP[0] - 4, *UT_POOL, False),
    ('top, 4 above', TOP[1] + 4, *UT_POOL, False),
    ('top, unaligned', UT_SP + 2, *UT_POOL, False),
    ('top, odd', UT_SP + 1, *UT_POOL, False),
    ('relay stack top', POOL_END, *UT_POOL, False),
    ('relay stack', 0x0CFE8000, *UT_POOL, False),
    ('inside the pool', 0x0C400000, *UT_POOL, False),
    ('between the windows', 0x0C800000, *UT_POOL, False),
    ('pool ends at the relay top', UT_SP, 0x8C010000, POOL_END - 0x0C010000, True),
    ('pool ends 32 past it', UT_SP, 0x8C010000, POOL_END - 0x0C010000 + 32, False),
    ('pool to the end of RAM', UT_SP, 0x8C010000, 0x00FF0000, False),
    ('empty pool at the relay top', UT_SP, 0x8CFF0000, 0, True),
    ('pool starts above the relay top', UT_SP, 0x8CFF0004, 0, False),
    ('pool in the top window', UT_SP, 0x8CFFF000, 0x100, False),
    ('wrapping pool', UT_SP, 0x8C010000, 0xFFFFFFF0, False),
]

# The zero tail's reserve (docs/cdda-f1-later-round-1-spec.md 3.7):
# name, physical stack, pool start, pool bytes, admitted
MARGIN = 0x100
RESERVE = [
    ('V8 (PAL)', 0x0CFFFF8C, 0x8C34E1C0, 0x00CADE40, True),
    ('V8 (US)', 0x0CFFFF90, 0x8C34DEA0, 0x00CAE160, True),
    ('Star Wars (PAL)', 0x0CFFFF78, 0x8C392BC0, 0x00C69440, True),
    ('Star Wars (US)', 0x0CFFFF78, 0x8C392F80, 0x00C69080, True),
    ('the margin exactly', 0x0CFFFF78, 0x8C392BC0, 0x0CFFFF78 - MARGIN - 0x0C392BC0, True),
    ('4 bytes short of the margin', 0x0CFFFF78, 0x8C392BC0, 0x0CFFFF78 - MARGIN - 0x0C392BC0 + 4, False),
    ('the margin at the window low end', TOP[0], 0x8C010000, TOP[0] - MARGIN - 0x0C010000, True),
    ('the margin at the window high end', TOP[1], 0x8C010000, TOP[1] - MARGIN - 0x0C010000, True),
    ('stack 4 below the top window', TOP[0] - 4, 0x8C010000, 0x100000, False),
    ('stack 4 above the top window', TOP[1] + 4, 0x8C010000, 0x100000, False),
    ('stack in the IP window', 0x0C00ED00, 0x8C010000, 0x100000, False),
    ('stack unaligned', 0x0CFFFF7A, 0x8C392BC0, 0x00C69440, False),
    ('a pool over the stack', 0x0CFFFF78, 0x8C392BC0, 0x0CFFFF80 - 0x0C392BC0, False),
    ('a pool to the end of RAM', 0x0CFFFF78, 0x8C392BC0, 0x0D000000 - 0x0C392BC0, False),
    ('a pool above the stack', 0x0CFFF000, 0x8CFFF800, 0x100, False),
    ('a wrapping pool', 0x0CFFFF78, 0x8C392BC0, 0xFFFFFFF0, False),
]

# name, physical stack, window, put-back outcome (Monaco's pattern)
PUTBACK = [
    ('IP', 0x0C00F000, IP, RESTORED),
    ('IP low end', IP[0], IP, RESTORED),
    ('IP high end', IP[1], IP, RESTORED),
    ('UT', UT_SP, TOP, RESTORED),
    ('top low end', TOP[0], TOP, RESTORED),
    ('top high end', TOP[1], TOP, RESTORED),
    ('top, 4 below', TOP[0] - 4, IP, STACK),
    ('top, 4 above', TOP[1] + 4, IP, STACK),
    ('top, unaligned', UT_SP + 2, IP, STACK),
    ('relay stack', 0x0CFE8000, IP, STACK),
    ('inside the pool', 0x0C400000, IP, STACK),
    ('IP, 4 below', IP[0] - 4, IP, STACK),
    ('IP, 4 above', IP[1] + 4, IP, STACK),
]

HOST = r'''
#include <stdio.h>
#include "kui/native_top_stack.h"
#include "kui/stage_hook_putback.h"
static uint32_t cpu[KUI_PUTBACK_WORDS],ram[KUI_PUTBACK_WORDS],copy[KUI_PUTBACK_WORDS];
static bool copy_ok(const volatile uint32_t *c){(void)c;return true;}
/* Monaco's pattern (tests/test_stage_hook_putback.py): the low area's top
 * overwritten in the cached view and RAM, the copy intact. */
static void monaco(void){
    for(uint32_t i=0;i<KUI_PUTBACK_WORDS;++i)cpu[i]=ram[i]=copy[i]=0x51000000u+i*0x1013u;
    for(uint32_t at=0x8c0072ecu;at<KUI_PUTBACK_END;at+=4u)
        cpu[(at-KUI_PUTBACK_BASE)/4u]=ram[(at-KUI_PUTBACK_BASE)/4u]=at<0x8c0073e0u?0x8c0e0000u+at:0xffffffffu;
}
int main(void){
    char kind;
    unsigned int sp,begin,bytes;
    while(scanf(" %c %x %x %x",&kind,&sp,&begin,&bytes)==4){
        if(kind=='o'){
            printf("%d\n",(int)kui_native_owner_stack_ok((uint32_t)sp,(uint32_t)begin,(uint32_t)bytes));
            continue;
        }
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
        if(kind=='r'){
            printf("%d\n",(int)kui_native_top_stack_reserve_ok((uint32_t)sp,(uint32_t)begin,(uint32_t)bytes));
            continue;
        }
#endif
        struct kui_native_stack_window w=kui_native_putback_window((uint32_t)sp);
        struct kui_putback_layout layout={0x8c007e00u,0x8c007e20u,56u,0x8c007e60u,16u};
        struct kui_putback_result r;
        monaco();
        kui_putback_run(cpu,ram,copy,&layout,(uint32_t)sp,w.low,w.high,false,copy_ok,&r);
        printf("%08x %08x %u\n",(unsigned int)w.low,(unsigned int)w.high,(unsigned int)r.outcome);
    }
    return 0;
}
'''

STACK_H, TOP_H = 'vmu_native_startup_stack.h', 'native_top_stack.h'
STACK_IN = 'return !(sp&3u) && p>=low && p<=high;'
IP_FIRST = ('    if(kui_native_stack_in(sp,KUI_VMU_NATIVE_OWNER_STACK_LOW,KUI_VMU_NATIVE_OWNER_STACK_HIGH))\n'
            '        return true;\n')
TOP_CHOICE = ('    if(kui_native_stack_in(sp,KUI_VMU_NATIVE_TOP_STACK_LOW,KUI_VMU_NATIVE_TOP_STACK_HIGH))\n'
              '        return (struct kui_native_stack_window){KUI_VMU_NATIVE_TOP_STACK_LOW,'
              'KUI_VMU_NATIVE_TOP_STACK_HIGH};\n')
IP_CHOICE = ('    return (struct kui_native_stack_window){KUI_VMU_NATIVE_OWNER_STACK_LOW,'
             'KUI_VMU_NATIVE_OWNER_STACK_HIGH};')
POOL_RULE = 'b<=KUI_NATIVE_TOP_STACK_POOL_END && bytes<=KUI_NATIVE_TOP_STACK_POOL_END-b'
RESERVE_WINDOW = ('    return kui_native_stack_in(sp,KUI_VMU_NATIVE_TOP_STACK_LOW,KUI_VMU_NATIVE_TOP_STACK_HIGH) &&\n'
                  '        b<=p-KUI_NATIVE_TOP_STACK_RESERVE_MARGIN')
MUTATIONS = {
    'top window low end 4 lower': [(STACK_H, '(KUI_RETAIL_STAGE_STACK & 0x1fffffff) + 0x100)',
                                    '(KUI_RETAIL_STAGE_STACK & 0x1fffffff) + 0xfc)')],
    'top window low end 4 higher': [(STACK_H, '(KUI_RETAIL_STAGE_STACK & 0x1fffffff) + 0x100)',
                                     '(KUI_RETAIL_STAGE_STACK & 0x1fffffff) + 0x104)')],
    'top window high end 4 lower': [(STACK_H, 'HIGH (KUI_RETAIL_RAM_END & 0x1fffffff)',
                                      'HIGH ((KUI_RETAIL_RAM_END & 0x1fffffff) - 4)')],
    'top window high end 4 higher': [(STACK_H, 'HIGH (KUI_RETAIL_RAM_END & 0x1fffffff)',
                                       'HIGH ((KUI_RETAIL_RAM_END & 0x1fffffff) + 4)')],
    'pool end 32 higher': [(TOP_H, 'POOL_END (KUI_RETAIL_STAGE_STACK & 0x1fffffffu)',
                            'POOL_END ((KUI_RETAIL_STAGE_STACK & 0x1fffffffu) + 32u)')],
    'pool-end rule dropped': [(TOP_H, POOL_RULE, '(b|bytes|1u)')],
    'pool start bound dropped': [(TOP_H, POOL_RULE, POOL_RULE.split(' && ', 1)[1])],
    'pool start alias kept': [(TOP_H, 'uint32_t b=begin&UINT32_C(0x1fffffff);', 'uint32_t b=begin;')],
    'stack alias kept': [(TOP_H, 'uint32_t p=sp&UINT32_C(0x1fffffff);', 'uint32_t p=sp;')],
    'alignment dropped': [(TOP_H, STACK_IN, 'return p>=low && p<=high;')],
    'IP window dropped from the installers': [(TOP_H, IP_FIRST, '')],
    'top window dropped from the put-back': [(TOP_H, TOP_CHOICE, '    (void)sp;\n')],
    'put-back always takes the top window': [
        (TOP_H, IP_CHOICE, IP_CHOICE.replace('OWNER_STACK', 'TOP_STACK'))],
    'reserve margin 4 lower': [(TOP_H, 'RESERVE_MARGIN UINT32_C(0x100)', 'RESERVE_MARGIN UINT32_C(0xfc)')],
    'reserve stack window dropped': [(TOP_H, RESERVE_WINDOW, '    return b<=p-KUI_NATIVE_TOP_STACK_RESERVE_MARGIN')],
    'reserve pool start bound dropped': [
        (TOP_H, 'b<=p-KUI_NATIVE_TOP_STACK_RESERVE_MARGIN && bytes', 'bytes')],
    'reserve stack alias kept': [
        (TOP_H, 'uint32_t b=begin&UINT32_C(0x1fffffff),p=sp&UINT32_C(0x1fffffff);',
         'uint32_t b=begin&UINT32_C(0x1fffffff),p=sp;')],
}


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def cases(zero_tail=True):
    """Every host case in every alias: (kind, sp, begin, bytes, label, want).
    The reserve's cases ('r') only where the header is compiled with
    KUI_NATIVE_ZERO_TAIL."""
    out = []
    for name, sp, begin, size, admitted in OWNER:
        for sp_alias in ALIASES:
            for begin_alias in ALIASES:
                out.append(('o', sp_alias | sp, begin_alias | begin & 0x1FFFFFFF, size,
                            f'{name} {sp_alias | sp:08x} {begin_alias | begin & 0x1FFFFFFF:08x}',
                            str(int(admitted))))
    for name, sp, begin, size, admitted in RESERVE if zero_tail else ():
        for sp_alias in ALIASES:
            for begin_alias in ALIASES:
                out.append(('r', sp_alias | sp, begin_alias | begin & 0x1FFFFFFF, size,
                            f'reserve {name} {sp_alias | sp:08x} {begin_alias | begin & 0x1FFFFFFF:08x}',
                            str(int(admitted))))
    # Every installer case today's top window admits, the reserve admits.
    for name, sp, begin, size, admitted in OWNER if zero_tail else ():
        if admitted and TOP[0] <= sp <= TOP[1]:
            for sp_alias in ALIASES:
                out.append(('r', sp_alias | sp, begin, size,
                            f'reserve takes today\'s {name} {sp_alias | sp:08x}', '1'))
    for name, sp, window, outcome in PUTBACK:
        for alias in ALIASES:
            out.append(('p', alias | sp, 0, 0, f'put-back {name} {alias | sp:08x}',
                        f'{window[0]:08x} {window[1]:08x} {outcome}'))
    return out


def host_rows(cc, headers, *, strict, zero_tail=True):
    with tempfile.TemporaryDirectory() as tmp:
        (Path(tmp) / 'kui').mkdir()
        for name, text in headers.items():
            (Path(tmp) / 'kui' / name).write_text(text)
        src, exe = Path(tmp) / 'top.c', Path(tmp) / 'top'
        src.write_text(HOST)
        flags = ['-Wall', '-Wextra'] + (['-DKUI_NATIVE_ZERO_TAIL=1'] if zero_tail else []) + \
            (['-Werror'] if strict else [])
        subprocess.run([cc, '-std=c11', *flags, '-O2', '-I', tmp, '-I', str(ROOT / 'include'),
                        str(src), '-o', str(exe)], check=True)
        stdin = ''.join(f'{k} {sp:x} {begin:x} {size:x}\n' for k, sp, begin, size, _, _ in cases(zero_tail))
        out = subprocess.run([str(exe)], input=stdin, check=True, capture_output=True,
                             text=True).stdout
    return out.strip().splitlines()


def failures(rows, zero_tail=True):
    table = cases(zero_tail)
    require(len(rows) == len(table), f'{len(rows)} rows for {len(table)} cases')
    return [label for (_, _, _, _, label, want), got in zip(table, rows) if got != want]


def host(cc):
    headers = {name: (ROOT / 'include/kui' / name).read_text() for name in (STACK_H, TOP_H)}
    bad = failures(host_rows(cc, headers, strict=True))
    require(not bad, 'host cases fail: ' + '; '.join(bad[:6]))
    bad = failures(host_rows(cc, headers, strict=True, zero_tail=False), zero_tail=False)
    require(not bad, 'host cases fail without KUI_NATIVE_ZERO_TAIL: ' + '; '.join(bad[:6]))
    print(f'PASS the top window on the host ({len(OWNER)} installer cases, {len(RESERVE)} reserve '
          f'cases and {len(PUTBACK)} put-back cases, {len(cases())} with the aliases)')
    for name, edits in MUTATIONS.items():
        changed = dict(headers)
        for header, old, new in edits:
            require(changed[header].count(old) == 1, f'mutation {name}: {old!r} not found once')
            changed[header] = changed[header].replace(old, new)
        # Without KUI_NATIVE_ZERO_TAIL as before, for the mutations of
        # today's rules; with it, the reserve's mutations. With the switch,
        # the reserve's static assertion refuses a top window or pool end
        # that the margin no longer covers.
        zero_tail = name.startswith('reserve')
        try:
            rows = host_rows(cc, changed, strict=False, zero_tail=zero_tail)
        except subprocess.CalledProcessError:
            require(False, f'mutation {name} does not compile')
        bad = failures(rows, zero_tail)
        require(bad, f'mutation survives: {name}')
        print(f'PASS mutation fails: {name} ({len(bad)} cases, first: {bad[0]})')
        if not zero_tail:
            try:
                bad = failures(host_rows(cc, changed, strict=False))
            except subprocess.CalledProcessError:
                print(f'     and with KUI_NATIVE_ZERO_TAIL the static assertion refuses it')
                continue
            require(bad, f'mutation survives with KUI_NATIVE_ZERO_TAIL: {name}')


# ---- linked ---------------------------------------------------------------

HOOK, OWNER_OK, STACK_IN_FN = ('_kui_vmu_observe_heap_hook', '_kui_native_owner_stack_ok',
                               '_kui_native_stack_in')
INSTALLERS = ('_native_arena_install', '_kui_vmu_observe_stage_install')
ABS_ONE = (1, 0, 0, 0xFFF1)
LOW_BASE, GUARD = 0x8C004000, 0x8C007E80
SCI = {'variables': 0x8C007E00, 'control': (0x8C007E20, 56), 'original': (0x8C007E60, 32)}
RESUME = 0xA4
HOOK_ADMIT = (IP[0], IP[1], 0x0C00ED00, 0x0C00B3A4, TOP[0], UT_SP, TOP[1])
HOOK_REFUSE = (IP[0] - 4, IP[1] + 4, 0x0C007D00, TOP[0] - 4, TOP[1] + 4, POOL_END, 0x0CFE8000,
               0x0C400000, 0x0C800000)


def stage_stack_model():
    """tools/check_vmu_native_stage_stack.py, widened in two places for the
    top window only: its alias map also covers 0D000000 (the window's top;
    the hook's stores are below it) and just above it, and the low image is
    read up to the put-back's guard (resident-sci's BSS ends 8C007E80)."""
    import check_vmu_native_stage_stack as css
    from check_loader_layout import inspect_elf

    def canonical(address):
        physical = address & 0x1FFFFFFF
        if address & 0xE0000000 in (0, 0x80000000, 0xA0000000) and \
                0x0C000000 <= physical < 0x0E000000:
            return physical | 0x80000000
        return address
    css.canonical = canonical
    css.inspect_resident = lambda resident, limit: inspect_elf(resident[0], LOW_BASE, GUARD)
    return css


def hook_runs(css, resident, stage, stack, sp, refused, *, body=None, seeds=range(2),
              masks=(0, 7, 15)):
    runs = 0
    for seed in seeds:
        for mask in masks:
            for alias in ALIASES:
                css.HeapHook(resident, stage, stack, seed, mask, alias=alias, owner_sp=sp, body=body,
                             expect_refusal=refused).run().check()
                runs += 1
    return runs


def hook_refuses(css, resident, stage, stack, sp, body):
    try:
        hook_runs(css, resident, stage, stack, sp, True, body=body, seeds=(0,), masks=(15,))
    except AssertionError:
        return False
    return True


def predicate_model(css):
    class Predicate(css.Machine):
        """The stage's linked kui_native_owner_stack_ok and the
        kui_native_stack_in it calls, on the installer's own stack."""
        def __init__(self, stage, bodies, stack_top, sp, begin, size, seed):
            super().__init__(stage, OWNER_OK, seed, 15, stack_top)
            self.bodies, self.inner = bodies, stage[4][STACK_IN_FN][0]
            self.r[4:7] = [sp, begin, size]
            self.before = self.r.copy(), self.pr

        def code(self, address, size):
            for base, blob in self.bodies.items():
                if base <= address and address + size <= base + len(blob):
                    return blob[address - base:address - base + size]
            raise AssertionError(f'the predicate leaves its two functions at {address:08x}')

        def call(self, target):
            # Calls the inner test; returns into either function or the caller.
            require(target in (self.inner, self.stop_pc) or
                    any(base <= target < base + len(blob) for base, blob in self.bodies.items()),
                    f'the predicate branches to {target:08x}')
            return False

        def result(self):
            self.run()
            registers, pr = self.before
            require(self.r[8:] == registers[8:] and self.pr == pr,
                    'the predicate does not keep r8-r15 and PR')
            require(self.r[0] in (0, 1), f'the predicate returns {self.r[0]:08x}')
            return self.r[0]
    return Predicate


def predicate_failures(Predicate, stage, bodies, stack_top, seeds=range(2)):
    bad = []
    for kind, sp, begin, size, label, want in cases():
        if kind != 'o':
            continue
        for seed in seeds:
            got = Predicate(stage, bodies, stack_top, sp, begin, size, seed).result()
            if str(got) != want:
                bad.append(label)
                break
    return bad


def literal_once(body, value, what):
    packed = struct.pack('<I', value)
    require(body.count(packed) == 1, f'{what}: {value:08x} is not one literal')
    return packed


def installer_call(stage, name, target, report):
    """The installer loads the predicate, passes the control block's entry SP
    (28), pool start (20) and pool size (24) from the register its original
    PR (36) is read through, and reports 5 with the entry SP when it refuses."""
    from check_vmu_native_worker_gateway import symbol_bytes
    base, body, _ = symbol_bytes(stage, name, 2)

    def half(at):
        return struct.unpack_from('<H', body, at - base)[0]

    def pc_word(at):
        w = half(at)
        return struct.unpack_from('<I', body, (at & ~3) + 4 + 4 * (w & 255) - base)[0]
    loads = [at for at in range(base, base + len(body) - 1, 2)
             if half(at) >> 12 == 0xD and
             (at & ~3) + 8 + 4 * (half(at) & 255) <= base + len(body) and pc_word(at) == target]
    require(len(loads) == 1, f'{name}: {len(loads)} loads of the predicate')
    at, reg = loads[0], half(loads[0]) >> 8 & 15
    window = [half(a) for a in range(at + 2, at + 10, 2)]
    args = {w >> 8 & 15: (w >> 4 & 15, (w & 15) * 4) for w in window if w >> 12 == 5}
    bases = {b for b, _ in args.values()}
    require(len(bases) == 1 and {r: d for r, (b, d) in args.items()} == {4: 28, 5: 20, 6: 24},
            f'{name}: predicate arguments {args}')
    control = bases.pop()
    require(any(half(a) >> 12 == 5 and half(a) >> 4 & 15 == control and half(a) & 15 == 36 // 4
                for a in range(base, base + len(body) - 1, 2)),
            f'{name}: no original PR read through r{control}')
    jsr = next(a for a in range(at + 2, at + 12, 2) if half(a) == 0x400B | reg << 8)
    require(half(jsr + 2) == 0x0009 and half(jsr + 4) == 0x2008, f'{name}: no tst r0,r0 after the call')
    branch = half(jsr + 6)
    require(branch >> 8 in (0x89, 0x8B, 0x8D, 0x8F), f'{name}: no branch on the result')
    disp = branch & 255
    disp -= 256 if disp & 128 else 0
    taken = jsr + 6 + 4 + 2 * disp
    # T set means the predicate returned 0: the refusal is the bt target or
    # the bf fall-through (after the delay slot for bf.s).
    refusal = taken if branch >> 8 in (0x89, 0x8D) else jsr + 6 + (4 if branch >> 8 == 0x8F else 2)
    block = [half(a) for a in range(refusal, refusal + 6, 2)]
    require((0x5507 | control << 4) in block and 0xE405 in block, f'{name}: refusal {block}')
    bra = next(w for w in block if w >> 12 == 0xA)
    disp = bra & 4095
    disp -= 4096 if disp & 2048 else 0
    join = refusal + 2 * block.index(bra) + 4 + 2 * disp
    load = half(join)
    require(load >> 12 == 0xD and pc_word(join) == report and
            half(join + 2) == 0x400B | (load >> 8 & 15) << 8,
            f'{name}: the refusal does not call native_report')


def linked(build, control):
    from check_vmu_native_worker_gateway import read_elf, symbol_bytes
    from check_loader_layout import inspect_elf
    from check_vmu_native_heap_probe import heap_resume_offset
    from hook_putback_symbols import reader
    css = stage_stack_model()
    config = (build / 'toy-suite-config').read_text().split()
    require('TOY_TOP_STACK=1' in config and 'TOY_HOOK_PUTBACK=1' in config,
            'not a TOY_TOP_STACK=1 build')
    stage, sci, legacy = (read_elf(build / n) for n in
                          ('stage.elf', 'resident-sci.elf', 'resident-legacy.elf'))

    # Markers.
    require(stage[4].get('__kui_native_owner_stack_top_stage') == ABS_ONE and
            sci[4].get('__kui_native_owner_stack_top_hook') == ABS_ONE,
            'the stage or the SCI hook lacks its top-window marker')
    require(stage[4].get('__kui_native_owner_stack_ip_stage') == ABS_ONE and
            sci[4].get('__kui_native_owner_stack_ip_hook') == ABS_ONE and
            legacy[4].get('__kui_native_owner_stack_ip_hook') == ABS_ONE,
            'an IP-window marker is missing')
    require(not any('owner_stack_top' in n for n in legacy[4]), 'the legacy hook carries a top marker')
    print('PASS markers: the stage and the SCI hook carry the top window, the legacy hook does not')

    # resident-sci's fit and both resume offsets.
    loads = [p for p in sci[2] if p[0] == 1]
    binary_end, memory_end = max(p[2] + p[4] for p in loads), max(p[2] + p[5] for p in loads)
    variables = reader(build / 'resident-sci.elf')
    require(variables == SCI['variables'] and binary_end <= variables and memory_end <= GUARD,
            f'resident-sci: binary ends {binary_end:08x}, variables {variables:08x}, '
            f'memory ends {memory_end:08x}')
    require(sci[4]['_kui_vmu_observe_boot_control'][:2] == SCI['control'] and
            sci[4]['_kui_vmu_native_heap_original'][:2] == SCI['original'],
            'resident-sci: the control block or the heap original moved')
    offsets = {}
    for name, res in (('resident-sci', sci), ('resident-legacy', legacy)):
        base, body, _ = symbol_bytes(res, HOOK, 2)
        offsets[name] = heap_resume_offset(res[0], inspect_elf(res[0], LOW_BASE, GUARD), base, body)
    require(set(offsets.values()) == {RESUME}, f'resume offsets {offsets}')
    print(f'PASS resident-sci ends {binary_end:08x}, {variables - binary_end} bytes before its '
          f'variables; control and heap original unchanged; both resume offsets {RESUME:#x}')

    # The linked hooks in the SH model.
    stack = css.typed_stack(stage)
    _, sci_hook, _ = symbol_bytes(sci, HOOK, 2)
    _, legacy_hook, _ = symbol_bytes(legacy, HOOK, 2)
    for value in TOP:
        literal_once(sci_hook, value, 'SCI hook')
        require(struct.pack('<I', value) not in legacy_hook, 'the legacy hook carries the top window')
    runs = 0
    for sp in HOOK_ADMIT:
        runs += hook_runs(css, sci, stage, stack, sp, False)
    for sp in HOOK_REFUSE:
        runs += hook_runs(css, sci, stage, stack, sp, True)
    for sp in (TOP[0], UT_SP, TOP[1]):
        runs += hook_runs(css, legacy, stage, stack, sp, True)
    for sp in (IP[0], IP[1]):
        runs += hook_runs(css, legacy, stage, stack, sp, False)
    print(f'PASS the SCI hook admits the IP window\'s ends, UT\'s {UT_SP:08x}, {TOP[0]:08x} and '
          f'{TOP[1]:08x}, and refuses with fault 11 outside both windows, in the relay stack and '
          f'in the pool; the legacy hook refuses the top window ({runs} runs, three aliases)')
    for name, old, new in (('low end 4 lower', TOP[0], TOP[0] - 4),
                           ('high end 4 higher', TOP[1], TOP[1] + 4)):
        changed = sci_hook.replace(struct.pack('<I', old), struct.pack('<I', new))
        require(not hook_refuses(css, sci, stage, stack, new, changed),
                f'hook mutation survives: top window {name}')
        print(f'PASS hook mutation fails: top window {name} ({new:08x} admitted)')

    # The stage's predicate in the SH model.
    Predicate = predicate_model(css)
    ok_base, ok_body, _ = symbol_bytes(stage, OWNER_OK, 2)
    in_base, in_body, _ = symbol_bytes(stage, STACK_IN_FN, 2)
    bodies = {ok_base: ok_body, in_base: in_body}
    bad = predicate_failures(Predicate, stage, bodies, stack[2])
    require(not bad, 'linked predicate cases fail: ' + '; '.join(bad[:6]))
    print(f'PASS the stage\'s linked predicate gives every installer case ({len(OWNER) * 9} with '
          'the aliases, two register seeds)')
    alignment = struct.pack('<H', 0xC803)
    require(in_body.count(alignment) == 1, 'kui_native_stack_in lacks its one alignment test')
    for name, which, old, new in (
            ('pool end 32 higher', ok_base, POOL_END, POOL_END + 32),
            ('top window low end 4 lower', ok_base, TOP[0], TOP[0] - 4),
            ('top window high end 4 higher', ok_base, TOP[1], TOP[1] + 4),
            ('IP window low end 4 lower', ok_base, IP[0], IP[0] - 4),
            ('alignment dropped', in_base, None, None)):
        changed = dict(bodies)
        if old is None:
            changed[which] = in_body.replace(alignment, struct.pack('<H', 0xC800))
        else:
            changed[which] = ok_body.replace(literal_once(ok_body, old, 'predicate'),
                                             struct.pack('<I', new))
        bad = predicate_failures(Predicate, stage, changed, stack[2], seeds=(0,))
        require(bad, f'predicate mutation survives: {name}')
        print(f'PASS predicate mutation fails: {name} ({len(bad)} cases, first: {bad[0]})')

    # Both installers and the put-back.
    report = stage[4]['_native_report'][0]
    for name in INSTALLERS:
        installer_call(stage, name, ok_base, report)
    print('PASS both installers pass the entry SP, pool start and pool size to the predicate and '
          'report 5 when it refuses')
    _, run_body, _ = symbol_bytes(stage, '_kui_native_hook_putback_run', 2)
    for value in (*TOP, *IP, in_base):
        require(struct.pack('<I', value) in run_body, f'the put-back run lacks {value:08x}')
    print('PASS the put-back run carries both windows and calls kui_native_stack_in '
          '(its choice is the host cases; its order, tests/test_stage_hook_putback.py --build)')

    if control is None:
        return
    config = (control / 'toy-suite-config').read_text().split()
    require('TOY_HOOK_PUTBACK=1' in config and 'TOY_TOP_STACK=1' not in config,
            'the control is not the same recipe without the switch')
    old_stage, old_sci = read_elf(control / 'stage.elf'), read_elf(control / 'resident-sci.elf')
    require(OWNER_OK not in old_stage[4] and
            not any('owner_stack_top' in n for n in (*old_stage[4], *old_sci[4])),
            'the control carries the top window')
    old_stack = css.typed_stack(old_stage)
    runs = 0
    for sp in (UT_SP, TOP[0], TOP[1]):
        runs += hook_runs(css, old_sci, old_stage, old_stack, sp, True)
    for sp in (IP[0], IP[1]):
        runs += hook_runs(css, old_sci, old_stage, old_stack, sp, False)
    print(f'PASS the control\'s SCI hook refuses UT\'s {UT_SP:08x} with fault 11, as on the '
          f'console, and admits the IP window ({runs} runs)')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path)
    parser.add_argument('--control', type=Path)
    parser.add_argument('--cc', default='cc')
    args = parser.parse_args()
    host(args.cc)
    if args.build:
        linked(args.build, args.control)
    elif args.control:
        parser.error('--control needs --build')


if __name__ == '__main__':
    main()
