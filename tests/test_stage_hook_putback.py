#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The hook put-back: its rules on the host and its place in a build.

docs/cdda-hook-putback.md ("The build's checks", items 3 and 4). The rules
(include/kui/stage_hook_putback.h) are compiled on the host and run for the
spec's cases: intact; changeable variables changed; one code word changed in
the cached view, in RAM or both; the guard; a control-block word; Monaco's
pattern for each reader's variables' start; the stack window's edges; a
wrong copy checksum; a second entry; the span's first and last words. Then
each listed mutation of the header (or of the window) must fail a case.

With --build DIR (a TOY_HOOK_PUTBACK=1 build) it also checks the linked
stage and both low readers: the copy is the relay's last call, after the
arming, the preclear arm and the CRT prearm, and nothing after it addresses
the low area; the copy and the block are stage BSS below 8CF00000; the slot
is armed with the entry and read back; the preclear arm compares with the
entry; the trampoline's second call loads offset 20, set to the entry; the
entry blocks interrupts before its first store, stores only to the block and
its own stack, restores what it saved and jumps to the block's hook word; no
FPU instruction in the entry, the C part or what they call; the C part's
order; the publish call's arguments; each reader's variables' start.

usage: test_stage_hook_putback.py [--build DIR] [--cc CC] [--tools PREFIX]"""
import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))

BASE, GUARD, END = 0x8C004000, 0x8C007E80, 0x8C007E90
WORDS = (END - BASE) // 4
LOW, HIGH = 0x0C008100, 0x0C00F400
# Linked: resident-sci.elf and resident-legacy.elf (checked again with --build).
READERS = {
    'sdk': {'variables': 0x8C007E00, 'control': 0x8C007E20, 'original': 0x8C007E60},
    'legacy': {'variables': 0x8C007B20, 'control': 0x8C007B40, 'original': 0x8C007B80},
}
CONTROL_BYTES = 56  # sizeof(struct kui_vmu_observe_boot_control)
# The heap original's armed words: its first four. Words 4-7 are Time
# Stalkers' deferred clear, written by the preclear hook before the hook.
ORIGINAL_BYTES = 16

HOST = r'''
#include <stdio.h>
#include <string.h>
#include "kui/stage_hook_putback.h"
#ifndef WIN_LOW
#define WIN_LOW 0x0c008100u
#endif
#ifndef WIN_HIGH
#define WIN_HIGH 0x0c00f400u
#endif
static uint32_t cpu[KUI_PUTBACK_WORDS],ram[KUI_PUTBACK_WORDS],copy[KUI_PUTBACK_WORDS],before[KUI_PUTBACK_WORDS];
static int copy_good,copy_asked;
static struct kui_putback_layout layout;
static bool copy_ok(const volatile uint32_t *c){(void)c;++copy_asked;return copy_good;}
static uint32_t ix(uint32_t at){return (at-KUI_PUTBACK_BASE)/4u;}
static void reset(uint32_t variables,uint32_t control,uint32_t original){
    for(uint32_t i=0;i<KUI_PUTBACK_WORDS;++i)cpu[i]=ram[i]=copy[i]=0x51000000u+i*0x1013u;
    copy_good=1;copy_asked=0;
    layout=(struct kui_putback_layout){variables,control,%(control_bytes)du,original,%(original_bytes)du};
}
static void sdk(void){reset(0x8c007e00u,0x8c007e20u,0x8c007e60u);}
static void legacy(void){reset(0x8c007b20u,0x8c007b40u,0x8c007b80u);}
static void both(uint32_t at,uint32_t v){cpu[ix(at)]=ram[ix(at)]=v;}
/* Prints the outcome, the counts, the words written into the cached view
 * (by address) and what is left after a publish (RAM takes the cached view). */
static void run(const char *name,uint32_t sp,bool again){
    struct kui_putback_result r;
    memcpy(before,cpu,sizeof cpu);
    kui_putback_run(cpu,ram,copy,&layout,sp,WIN_LOW,WIN_HIGH,again,copy_ok,&r);
    printf("%%s %%u %%u %%u %%u %%08x %%08x asked=%%d",name,r.outcome,r.words,r.variables,r.armed,r.first,r.last,copy_asked);
    uint32_t changed=0;
    for(uint32_t i=0;i<KUI_PUTBACK_WORDS;++i)if(cpu[i]!=before[i]){
        if(changed<4u)printf(" w%%08x",KUI_PUTBACK_BASE+i*4u);
        ++changed;
    }
    for(uint32_t i=0;i<KUI_PUTBACK_WORDS;++i)ram[i]=cpu[i];
    printf(" changed=%%u left=%%u\n",changed,kui_putback_left(cpu,ram,copy,&layout,r.armed!=0u));
}
static void monaco(void){
    for(uint32_t at=0x8c0072ecu;at<0x8c0073e0u;at+=4u)both(at,0x8c0e0000u+at);
    for(uint32_t at=0x8c0073e0u;at<KUI_PUTBACK_END;at+=4u)both(at,0xffffffffu);
}
int main(void){
    const uint32_t sp=0x8c00f000u;
    sdk();run("intact",sp,false);
    sdk();both(0x8c007e00u,1u);both(0x8c007e1cu,2u);run("changeable",sp,false);
    sdk();cpu[ix(0x8c005000u)]=7u;run("code-cpu",sp,false);
    sdk();ram[ix(0x8c005000u)]=7u;run("code-ram",sp,false);
    sdk();both(0x8c005000u,7u);run("code-both",sp,false);
    sdk();both(0x8c007e84u,9u);run("guard",sp,false);
    sdk();both(0x8c007e24u,3u);both(0x8c007e04u,4u);run("control",sp,false);
    sdk();cpu[ix(0x8c007e64u)]=3u;both(0x8c007e08u,4u);run("original-cpu",sp,false);
    /* Time Stalkers: the preclear hook's deferred record, heap original +16..+31. */
    sdk();for(uint32_t k=0;k<4u;++k)both(0x8c007e70u+k*4u,0x8c01c6e8u+k);run("preclear-sdk",sp,false);
    legacy();for(uint32_t k=0;k<4u;++k)both(0x8c007b90u+k*4u,0x8c01c6e8u+k);run("preclear-legacy",sp,false);
    legacy();ram[ix(0x8c007b44u)]=3u;both(0x8c007c00u,4u);run("legacy-control-ram",sp,false);
    sdk();monaco();run("monaco-sdk",sp,false);
    legacy();monaco();run("monaco-legacy",sp,false);
    sdk();monaco();run("monaco-sdk-low",0x8c008100u,false);
    sdk();monaco();run("monaco-sdk-high",0x8c00f400u,false);
    sdk();monaco();run("monaco-sdk-p2",0xac00f000u,false);
    sdk();monaco();run("below",0x8c0080fcu,false);
    sdk();monaco();run("above",0x8c00f404u,false);
    sdk();monaco();run("unaligned",0x8c00f002u,false);
    sdk();monaco();copy_good=0;run("checksum",sp,false);
    sdk();monaco();layout.control=0x8c007e7cu;run("layout",sp,false);
    sdk();monaco();run("again",sp,true);
    sdk();both(KUI_PUTBACK_BASE,5u);both(KUI_PUTBACK_END-4u,6u);run("ends",sp,false);
    return 0;
}
''' % {'control_bytes': CONTROL_BYTES, 'original_bytes': ORIGINAL_BYTES}

# outcome words variables armed first last asked=N [written...] changed=N left=N
INTACT, RESTORED, STACK, COPY, AGAIN = 1, 2, 3, 4, 5
MONACO_WORDS = (END - 0x8C0072EC) // 4


def row(outcome, words, variables, armed, first, last, asked, written, changed, left=0):
    text = '%d %d %d %d %08x %08x asked=%d' % (outcome, words, variables, armed, first, last, asked)
    text += ''.join(' w%08x' % w for w in written[:4])
    return text + ' changed=%d left=%d' % (changed, left)


NONE = row(INTACT, 0, 0, 0, 0, 0, 1, [], 0)


def monaco(reader, asked=1):
    variables = (GUARD - READERS[reader]['variables']) // 4
    return row(RESTORED, MONACO_WORDS, variables, 1, 0x8C0072EC, END - 4, asked,
               [0x8C0072EC, 0x8C0072F0, 0x8C0072F4, 0x8C0072F8], MONACO_WORDS)


EXPECT = {
    'intact': NONE,
    'changeable': NONE,
    'code-cpu': row(RESTORED, 1, 0, 0, 0x8C005000, 0x8C005000, 1, [0x8C005000], 1),
    # RAM alone differed: the cached view already held the copy's word, so
    # the write changes no cached word but is still counted and published.
    'code-ram': row(RESTORED, 1, 0, 0, 0x8C005000, 0x8C005000, 1, [], 0),
    'code-both': row(RESTORED, 1, 0, 0, 0x8C005000, 0x8C005000, 1, [0x8C005000], 1),
    'guard': row(RESTORED, 1, 0, 0, 0x8C007E84, 0x8C007E84, 1, [0x8C007E84], 1),
    'control': row(RESTORED, 2, 2, 1, 0x8C007E04, 0x8C007E24, 1, [0x8C007E04, 0x8C007E24], 2),
    'original-cpu': row(RESTORED, 2, 2, 1, 0x8C007E08, 0x8C007E64, 1, [0x8C007E08, 0x8C007E64], 2),
    'preclear-sdk': NONE,
    'preclear-legacy': NONE,
    'legacy-control-ram': row(RESTORED, 2, 2, 1, 0x8C007B44, 0x8C007C00, 1, [0x8C007C00], 1),
    'monaco-sdk': monaco('sdk'),
    'monaco-legacy': monaco('legacy'),
    'monaco-sdk-low': monaco('sdk'),
    'monaco-sdk-high': monaco('sdk'),
    'monaco-sdk-p2': monaco('sdk'),
    'below': row(STACK, 0, 0, 0, 0, 0, 0, [], 0, MONACO_WORDS - 32),
    'above': row(STACK, 0, 0, 0, 0, 0, 0, [], 0, MONACO_WORDS - 32),
    'unaligned': row(STACK, 0, 0, 0, 0, 0, 0, [], 0, MONACO_WORDS - 32),
    'checksum': row(COPY, 0, 0, 0, 0, 0, 1, [], 0, MONACO_WORDS - 32),
    'layout': row(COPY, 0, 0, 0, 0, 0, 0, [], 0, MONACO_WORDS - 32),
    'again': row(AGAIN, 0, 0, 0, 0, 0, 0, [], 0, MONACO_WORDS - 32),
    'ends': row(RESTORED, 2, 0, 0, BASE, END - 4, 1, [BASE, END - 4], 2),
}

RUN_LOOP = 'for(uint32_t i=0;i<KUI_PUTBACK_WORDS;++i) {\n        bool variable'
MUTATIONS = {
    'variables put back without an armed word': [('if(variable && !armed)continue;', '')],
    'guard left out': [(RUN_LOOP, RUN_LOOP.replace('i<KUI_PUTBACK_WORDS', 'i<guard'))],
    'RAM view ignored': [('return r!=want || c!=want;', '(void)r;return c!=want;')],
    'cached view ignored': [('return r!=want || c!=want;', '(void)c;return r!=want;')],
    'window low moved down 4': [('p>=low', 'p>=low-4u')],
    'window low moved up 4': [('p>=low', 'p>=low+4u')],
    'window high moved down 4': [('p<=high', 'p<=high-4u')],
    'window high moved up 4': [('p<=high', 'p<=high+4u')],
}


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def host_rows(cc, header):
    with tempfile.TemporaryDirectory() as tmp:
        (Path(tmp) / 'kui').mkdir()
        (Path(tmp) / 'kui' / 'stage_hook_putback.h').write_text(header)
        src, exe = Path(tmp) / 'putback.c', Path(tmp) / 'putback'
        src.write_text(HOST)
        subprocess.run([cc, '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2', '-I', tmp,
                        str(src), '-o', str(exe)], check=True)
        out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
    return dict(line.split(' ', 1) for line in out.strip().splitlines())


def host(cc):
    header = (ROOT / 'include/kui/stage_hook_putback.h').read_text()
    require(f'KUI_PUTBACK_BASE UINT32_C(0x{BASE:08x})' in header and
            f'KUI_PUTBACK_GUARD UINT32_C(0x{GUARD:08x})' in header and
            f'KUI_PUTBACK_END UINT32_C(0x{END:08x})' in header, 'header span changed')
    rows = host_rows(cc, header)
    for name, want in EXPECT.items():
        require(rows.get(name) == want, f'{name}: {rows.get(name)!r} != {want!r}')
    print(f'PASS put-back rules on the host ({len(EXPECT)} cases, '
          f'Monaco {MONACO_WORDS} words, variables 32 and 216)')
    for name, edits in MUTATIONS.items():
        text = header
        for old, new in edits:
            require(text.count(old) == 1, f'mutation {name}: {old!r} not found once')
            text = text.replace(old, new)
        rows = host_rows(cc, text)
        failed = [case for case, want in EXPECT.items() if rows.get(case) != want]
        require(failed, f'mutation survives: {name}')
        print(f'PASS mutation fails: {name} ({", ".join(failed[:3])})')


# ---- linked ---------------------------------------------------------------

def symbols(nm, elf):
    out = subprocess.run([nm, '-S', str(elf)], check=True, capture_output=True, text=True).stdout
    table = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 4:
            table[parts[3]] = (int(parts[0], 16), int(parts[1], 16), parts[2])
        elif len(parts) == 3:
            table[parts[2]] = (int(parts[0], 16), 0, parts[1])
    return table


INSN = re.compile(r'^\s*([0-9a-f]+):\t(?:[0-9a-f]{2} [0-9a-f]{2})\s*\t(\S+)\s*([^!]*?)\s*(?:!\s*(.*))?$')


def functions(dis):
    """Every function: a list of (address, mnemonic, operands, comment)."""
    table, name = {}, None
    for line in dis.splitlines():
        m = re.match(r'^([0-9a-f]+) <([^>]+)>:$', line)
        if m:
            name = m.group(2)
            table[name] = []
            continue
        m = INSN.match(line)
        if m and name:
            table[name].append((int(m.group(1), 16), m.group(2), m.group(3), m.group(4) or ''))
    return table


def literal(comment):
    """The value (and its symbol) a pc-relative load annotates."""
    m = re.match(r'([0-9a-f]+)(?: <([^>+]+)(?:\+0x[0-9a-f]+)?>)?', comment)
    return (int(m.group(1), 16), m.group(2)) if m else (None, None)


def pool(body):
    """Addresses of a function's literal words (referenced by pc-relative loads)."""
    out = set()
    for at, op, args, comment in body:
        m = re.match(r'([0-9a-f]+) <', args)
        if op in ('mov.l', 'mov.w') and m and args.endswith(tuple(f',r{i}' for i in range(16))):
            target = int(m.group(1), 16)
            out.update((target, target + 2) if op == 'mov.l' else (target,))
    return out


def code(body):
    """Instructions only: literal words, and the padding after them, dropped."""
    words = pool(body)
    return [i for i in body if i[0] not in words and not (i[1] == '.word')]


def calls(body):
    """Each jsr/jmp with the symbol its register was last loaded with, and each bsr/bra
    to another function."""
    loaded, out = {}, []
    for index, (at, op, args, comment) in enumerate(code(body)):
        if op == 'mov.l' and comment:
            value, sym = literal(comment)
            reg = args.rsplit(',', 1)[-1]
            loaded[reg] = sym or ('%08x' % value if value is not None else '?')
        m = re.match(r'@(r\d+)$', args)
        if op in ('jsr', 'jmp') and m:
            out.append((index, op, loaded.get(m.group(1), '?')))
        m = re.match(r'[0-9a-f]+ <([^>+]+)>$', args)
        if op in ('bsr', 'bra') and m:
            out.append((index, op, m.group(1)))
    return out


FPU = re.compile(r'^(f[a-z]|.*fpscr|.*fpul)')


def closure(table, roots):
    """The functions reachable from roots: calls, tail calls, and any function whose
    address is a literal (a pointer that may be called)."""
    seen, todo = set(), list(roots)
    while todo:
        name = todo.pop()
        if name in seen or name not in table:
            continue
        seen.add(name)
        for at, op, args, comment in code(table[name]):
            targets = []
            if comment:
                targets.append(literal(comment)[1])
            m = re.match(r'[0-9a-f]+ <([^>+]+)>$', args)
            if op in ('bsr', 'bra', 'jsr') and m:
                targets.append(m.group(1))
            todo.extend(t for t in targets if t and t in table and t not in seen)
    return seen


def low_address(value):
    return value is not None and (value & 0x1FFFFFFF) in range(0x0C004000, 0x0C008000)


def linked(build, tools):
    nm, objdump = tools + 'nm', tools + 'objdump'
    config = (build / 'toy-suite-config').read_text().split()
    require('TOY_HOOK_PUTBACK=1' in config, 'not a TOY_HOOK_PUTBACK=1 build')
    elf = build / 'stage.elf'
    table = symbols(nm, elf)
    end = table['__retail_stage_bss_end'][0]
    require(end < 0x8CF00000, f'stage memory ends at {end:08x}, at or above Crazy Taxi 2\'s arena')
    copy, block = table['_hook_putback_copy'], table['_hook_putback']
    require(copy[1] == WORDS * 4, f'copy is {copy[1]} bytes')
    require(block[1] == 76, f'block is {block[1]} bytes')
    for name, (at, size, kind) in (('copy', copy), ('block', block)):
        require(kind in 'bB' and 0x8CE00000 <= at and at + size <= end and at % 32 == 0,
                f'{name} at {at:08x} is not aligned stage BSS')
    print(f'PASS copy {copy[1]} bytes and block {block[1]} bytes in stage BSS; memory ends {end:08x}')

    dis = subprocess.run([objdump, '-d', str(elf)], check=True, capture_output=True, text=True).stdout
    fn = functions(dis)

    # The copy is the relay's last call: in straight-line code after the arming
    # call (fixed or heap), the preclear arm and the CRT prearm, then only the
    # epilogue and rts.
    relay_code = code(fn['_kui_retail_stage_relay'])
    relay = calls(fn['_kui_retail_stage_relay'])
    takes = [k for k, (i, op, t) in enumerate(relay) if t == '_hook_putback_take']
    require(len(takes) == 1, 'the copy is not taken exactly once')
    k = takes[0]
    index, op, _ = relay[k]
    require(op == 'jsr', 'the copy is not called')
    rest = [o for a, o, r, c in relay_code[index + 1:]]
    require('rts' in rest, 'no return after the copy')
    tail = rest[:rest.index('rts') + 2]
    require(not any(o in ('jsr', 'jmp', 'bsr', 'bra', 'bt', 'bf', 'bt.s', 'bf.s') for o in tail),
            f'a call or branch after the copy: {tail}')
    before = [t for i, op, t in relay[k - 3:k]]
    require(before[0] in ('_native_arm_heap_hook', '_native_arm_fixed_call') and
            before[1:] == ['_native_preclear_arm', '_native_crt_bootstrap_prearm'],
            f'calls before the copy: {before}')
    arm_at = relay[k - 3][0]
    arm_lits = {literal(c)[1] for a, o, r, c in relay_code[max(0, arm_at - 6):arm_at] if c}
    require({'_native_arm_heap_hook', '_native_arm_fixed_call'} <= arm_lits,
            'the arming call does not choose between the fixed and heap arming')
    # After the relay only the VGA handoff runs before the game; nothing it
    # reaches addresses the low area.
    after = closure(fn, ['_kui_native_vga_handoff'])
    for name in sorted(after):
        for at, op, args, comment in code(fn[name]):
            value = literal(comment)[0] if comment else None
            require(not low_address(value), f'{name} addresses the low area at {at:08x}')
    print(f'PASS the copy is the relay\'s last call; the {len(after)} functions after it '
          'never address 8C004000-8C007FFF')

    # Arming.
    entry = '_kui_native_hook_putback'
    for name in ('_native_arm_heap_hook', '_native_arm_fixed_call', '_native_preclear_arm'):
        lits = [literal(c)[1] for a, o, r, c in code(fn[name]) if c]
        require(entry in lits, f'{name} does not use the entry')
        if name != '_native_preclear_arm':
            require('_hook_putback_arm' in [t for i, op, t in calls(fn[name])],
                    f'{name} does not set the block')
    # The slot: the entry stored through P1, written back, read through P2 and compared.
    body = [(o, r, c) for a, o, r, c in code(fn['_native_arm_heap_hook'])]
    load = next(i for i, (o, r, c) in enumerate(body)
                if o == 'mov.l' and c and literal(c)[1] == entry)
    reg = body[load][1].rsplit(',', 1)[-1]
    store = next(i for i in range(load, len(body)) if re.match(r'%s,@r\d+$' % reg, body[i][1]))
    back = next(i for i in range(store, len(body)) if body[i][0] == 'ocbp')
    p2 = next(i for i in range(back, len(body)) if body[i][2].startswith('20000000'))
    cmp = next(i for i in range(p2, len(body)) if body[i][0] == 'cmp/eq' and reg in body[i][1].split(','))
    require(load < store < back < p2 < cmp, 'the slot is not read back against the entry')
    tramp = [(o + ' ' + r).strip() for a, o, r, c in code(fn['_kui_native_fixed_call_hook'])]
    loads = [t for t in tramp if t.startswith('mov.l @r0,r1') or t.startswith('mov.l @(20,r0),r1')]
    require(loads == ['mov.l @r0,r1', 'mov.l @(20,r0),r1'],
            f'trampoline target loads: {loads}')
    fixed_call = table['_native_fixed_call']
    require(fixed_call[1] == 24, f'native_fixed_call is {fixed_call[1]} bytes')
    print('PASS the slot armed with the entry and read back; the preclear arm compares the '
          'entry; the trampoline\'s second call loads offset 20')

    # The entry.
    body = code(fn[entry])
    ops = [(o + ' ' + r).strip() for a, o, r, c in body]
    sr = ops.index('ldc r2,sr')
    stores = [i for i, t in enumerate(ops) if re.match(r'(mov\.l r\d+,@|sts\.l .*,@|stc\.l .*,@)', t)]
    require(stores and min(stores) > sr, 'a store before BL is set')
    lit = {literal(c)[0] for a, o, r, c in body if c}
    require(lit == {block[0] + 0x20000000, 0x100000F0, table['_kui_native_hook_putback_run'][0]},
            'entry literals: ' + ' '.join('%08x' % v for v in sorted(lit)))
    require(ops[0] == 'stc sr,r1' and ops[1].startswith('mov.l ') and ops[1].endswith(',r2') and
            ops[2:4] == ['or r1,r2', 'ldc r2,sr'], f'entry start {ops[:4]}')
    for i in stores:
        target = ops[i].split(' ', 1)[1].split(',', 1)[1]
        require(target in ('@r0', '@(4,r0)', '@-r15'), f'entry stores to {target}')
        if target == '@-r15':
            require(i > ops.index('mov.l @(8,r0),r15'), 'a push before the stack switch')
    saved = ['r4', 'r5', 'r6', 'r7', 'r8', 'r9', 'r10', 'r11', 'r12', 'r13', 'r14',
             'pr', 'gbr', 'mach', 'macl']
    pushes = [re.sub(r'^(mov\.l|sts\.l|stc\.l) (\w+),@-r15$', r'\2', t)
              for t in ops if t.endswith(',@-r15')]
    pops = [re.sub(r'^(mov\.l|lds\.l|ldc\.l) @r15\+,(\w+)$', r'\2', t)
            for t in ops if t.startswith(('mov.l @r15+,', 'lds.l @r15+,', 'ldc.l @r15+,'))]
    require(pushes == saved and pops == saved[::-1], f'pushes {pushes} pops {pops}')
    jmp = ops.index('jmp @r2')
    tail = ops[jmp - 4:jmp + 2]
    require(tail == ['mov.l @r0,r15', 'mov.l @(12,r0),r2', 'mov.l @(4,r0),r1', 'ldc r1,sr',
                     'jmp @r2', 'nop'], f'entry ends {tail}')
    print('PASS the entry: BL first, stores only to the block and its stack, restores '
          'r4-r14 PR GBR MACH MACL SR, jumps to the block\'s hook word')

    # No FPU.
    reach = closure(fn, [entry, '_kui_native_hook_putback_run'])
    for name in sorted(reach):
        for at, op, args, comment in code(fn[name]):
            require(not FPU.match(op) and 'fpscr' not in args and 'fpul' not in args,
                    f'FPU instruction in {name} at {at:08x}: {op} {args}')
    print(f'PASS no FPU instruction in the entry, the C part or the {len(reach) - 2} '
          'functions they reach')

    # The C part's order.
    run = code(fn['_kui_native_hook_putback_run'])
    flat = [(o + ' ' + r, c) for a, o, r, c in run]

    def first(pred, what):
        for index, (t, c) in enumerate(flat):
            if pred(t, c):
                return index
        raise AssertionError(f'C part: no {what}')
    # A TOY_TOP_STACK=1 build (docs/cdda-unreal-stack.md) first chooses the
    # window that holds the caller's stack; the window test, mask included, is
    # then kui_native_stack_in (include/kui/native_top_stack.h).
    if 'TOY_TOP_STACK=1' in config:
        window = first(lambda t, c: '<_kui_native_stack_in>' in c, 'window choice')
    else:
        window = first(lambda t, c: c.startswith('1fffffff'), 'window mask')
    order = [
        ('second entry', first(lambda t, c: t.startswith('mov.l @(28,'), 'outcome read')),
        ('slot', first(lambda t, c: t.startswith('ocbp'), 'slot write-back')),
        ('window', window),
        ('checksum', first(lambda t, c: '<_kui_stage_crc32>' in c, 'checksum')),
        ('compare and put back', first(lambda t, c: '<_kui_putback_range_differs' in c,
                                       'armed compare')),
        ('publish', first(lambda t, c: '<_kui_native_passive_publish>' in c, 'publish')),
        ('compare again', first(lambda t, c: c.startswith('ac004000'), 'second compare')),
        ('refusal', first(lambda t, c: '<_stopped>' in c, 'refusal')),
    ]
    positions = [p for n, p in order]
    require(positions == sorted(positions), f'C part order: {order}')
    publish = first(lambda t, c: '<_kui_native_passive_publish>' in c, 'publish')
    jsr = next(i for i in range(publish, len(flat)) if flat[i][0].startswith('jsr'))
    args = {}
    for t, c in flat[max(0, publish - 4):jsr + 2]:
        m = re.match(r'mov\.l [0-9a-f]+ <[^>]+>,(r[45])$', t)
        if m:
            args[m.group(1)] = literal(c)[0]
    require(args == {'r4': BASE, 'r5': END}, f'publish arguments {args}')
    print('PASS the C part: second entry, slot, window, checksum, compare and put back, '
          'publish 8C004000-8C007E90, compare again')

    # Per reader.
    from hook_putback_symbols import reader
    header = (build / 'hook_putback_symbols.h').read_text()
    for name, key in (('resident-sci.elf', 'SDK'), ('resident-legacy.elf', 'LEGACY')):
        begin = reader(build / name)
        require(f'KUI_PUTBACK_{key}_VARIABLES 0x{begin:08x}u' in header,
                f'{name}: header does not carry {begin:08x}')
        want = READERS['sdk' if key == 'SDK' else 'legacy']['variables']
        require(begin == want, f'{name}: variables at {begin:08x}, the host cases use {want:08x}')
        rt = symbols(nm, build / name)
        # The rule covers the first ORIGINAL_BYTES of the 32-byte heap original.
        require(rt['_kui_vmu_observe_boot_control'][:2] ==
                (READERS['sdk' if key == 'SDK' else 'legacy']['control'], CONTROL_BYTES) and
                rt['_kui_vmu_native_heap_original'][:2] ==
                (READERS['sdk' if key == 'SDK' else 'legacy']['original'], 32),
                f'{name}: control or heap original differs from the host cases')
    take = code(fn['_hook_putback_take'])
    require(any(o == 'mov' and r.startswith('#%d,' % CONTROL_BYTES) for a, o, r, c in take),
            'the copy does not record the control block\'s size')
    require(any(o == 'mov' and r.startswith('#%d,' % ORIGINAL_BYTES) for a, o, r, c in take) and
            not any(o == 'mov' and r.startswith('#32,') for a, o, r, c in take),
            'the copy does not record the heap original\'s first four words only')
    values = {literal(c)[0] for a, o, r, c in take if c}
    require({READERS['sdk']['variables'], READERS['legacy']['variables']} <= values,
            'the copy does not select between the two readers\' starts')
    print('PASS both readers: variables 8C007E00 and 8C007B20 from their ELFs, control and '
          'heap original inside, nothing at or above 8C007E80')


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
