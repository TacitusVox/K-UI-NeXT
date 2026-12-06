#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The low-area check: its comparison on the host and its place in a build.

docs/cdda-kanon-monaco-diagnosis.md ("Monaco: the start-up stack reaches
the low reader"). The comparison (include/kui/stage_low_check.h) is
compiled on the host and run for: nothing changed; one word; Monaco's
predicted pattern with an unwritten word inside (one run); two areas 32
or more bytes apart (two runs); more than four runs (all counted, four
kept); a change in the first and the last word.

With --build DIR (a TOY_LOW_CHECK=1 build) it also checks the linked
stage: the copy is 16,000 bytes of stage memory between 8CE00000 and the
stage's memory end; both low readers fit it in whole words; the copy into
it is the last thing before the call to bootstrap 2; at the heap hook the
comparison comes before any call but the control block, the refusal page
and the stop. With TOY_LOW_REPAIR=1 the put-back is published (written back
and the instruction cache reset) and compared again right after.

usage: test_stage_low_check.py [--build DIR] [--cc CC]"""
import argparse
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

HOST = r'''
#include <stdio.h>
#include <string.h>
#include "kui/stage_low_check.h"
#define BASE 0x8c004000u
#define WORDS 3962u
static uint32_t before[WORDS],now[WORDS];
static void reset(void){for(uint32_t i=0;i<WORDS;++i)before[i]=now[i]=0x9000u+i*7u;}
static void put(uint32_t at,uint32_t v){now[(at-BASE)/4u]=v;}
static void show(const char *name){
    struct kui_stage_low_result r;
    kui_stage_low_compare(now,before,WORDS,BASE,&r);
    printf("%s %u %u %08x %08x",name,r.changed,r.runs,r.first,r.last);
    for(uint32_t i=0;i<KUI_STAGE_LOW_RUNS;++i)printf(" %08x-%08x",r.run_begin[i],r.run_end[i]);
    printf("\n");
}
int main(void){
    reset();show("none");
    reset();put(0x8c005000u,1u);show("one");
    reset();
    for(uint32_t at=0x8c0072f0u;at<0x8c0073e0u;at+=4u)put(at,0x8c000000u+at);
    put(0x8c0073d4u,before[(0x8c0073d4u-BASE)/4u]);
    put(0x8c007300u,before[(0x8c007300u-BASE)/4u]);
    show("monaco");
    reset();put(0x8c004100u,1u);put(0x8c004104u,1u);put(0x8c004124u,2u);show("gap28");
    reset();put(0x8c004100u,1u);put(0x8c004128u,2u);show("gap36");
    reset();for(uint32_t k=0;k<6u;++k)put(0x8c004100u+k*0x100u,k+1u);show("six");
    reset();put(BASE,5u);put(BASE+(WORDS-1u)*4u,6u);show("ends");
    return 0;
}
'''

EXPECT = {
    'none': '0 0 00000000 00000000' + ' 00000000-00000000' * 4,
    'one': '1 1 8c005000 8c005000 8c005000-8c005000' + ' 00000000-00000000' * 3,
    'monaco': '58 1 8c0072f0 8c0073dc 8c0072f0-8c0073dc' + ' 00000000-00000000' * 3,
    'gap28': '3 1 8c004100 8c004124 8c004100-8c004124' + ' 00000000-00000000' * 3,
    'gap36': '2 2 8c004100 8c004128 8c004100-8c004100 8c004128-8c004128'
             + ' 00000000-00000000' * 2,
    'six': '6 6 8c004100 8c004600 8c004100-8c004100 8c004200-8c004200 '
           '8c004300-8c004300 8c004400-8c004400',
    'ends': '2 2 8c004000 8c007de4 8c004000-8c004000 8c007de4-8c007de4'
            + ' 00000000-00000000' * 2,
}


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def host(cc):
    with tempfile.TemporaryDirectory() as tmp:
        src = Path(tmp) / 'low.c'
        exe = Path(tmp) / 'low'
        src.write_text(HOST)
        subprocess.run([cc, '-std=c11', '-Wall', '-Wextra', '-Werror', '-O2',
                        '-I', str(ROOT / 'include'), str(src), '-o', str(exe)], check=True)
        out = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout
    rows = dict(line.split(' ', 1) for line in out.strip().splitlines())
    for name, want in EXPECT.items():
        require(rows.get(name) == want, f'{name}: {rows.get(name)!r} != {want!r}')
    print(f'PASS low-area comparison on the host ({len(EXPECT)} cases)')


def symbols(nm, elf):
    out = subprocess.run([nm, '-S', str(elf)], check=True, capture_output=True, text=True).stdout
    table = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 4:
            table[parts[3]] = (int(parts[0], 16), int(parts[1], 16))
        elif len(parts) == 3:
            table[parts[2]] = (int(parts[0], 16), 0)
    return table


def function(dis, name):
    lines, inside = [], False
    for line in dis.splitlines():
        if re.match(r'^[0-9a-f]+ <%s>:$' % re.escape(name), line):
            inside = True
            continue
        if inside:
            if re.match(r'^[0-9a-f]+ <.*>:$', line):
                break
            lines.append(line)
    require(lines, f'{name} not found')
    return lines


def calls(lines):
    """Each jsr with the symbol its register was last loaded with."""
    loaded, out = {}, []
    for i, line in enumerate(lines):
        m = re.search(r'mov\.l\s+[^!]*,(r\d+)\s+! [0-9a-f]+ <([^>+]+)', line)
        if m:
            loaded[m.group(1)] = m.group(2)
        m = re.search(r'\bjsr\s+@(r\d+)', line)
        if m:
            out.append((i, loaded.get(m.group(1), '?')))
    return out


def linked(build, tools):
    nm, objdump = tools + 'nm', tools + 'objdump'
    elf = build / 'stage.elf'
    table = symbols(nm, elf)
    copy, size = table['_low_check_copy']
    end = table['__retail_stage_bss_end'][0]
    require(size == 16000, f'copy is {size} bytes')
    require(0x8ce00000 <= copy and copy + size <= end <= 0x8cfe0000, 'copy outside stage memory')
    for name in ('resident-sci.bin', 'resident-legacy.bin'):
        n = (build / name).stat().st_size
        require(0 < n <= size and n % 4 == 0, f'{name} is {n} bytes')
    dis = subprocess.run([objdump, '-d', str(elf)], check=True, capture_output=True,
                         text=True).stdout
    main = function(dis, '_kui_retail_stage_main')
    enter = [i for i, t in calls(main) if t == '_kui_retail_bootstrap_enter']
    require(len(enter) == 1, 'one call to bootstrap 2')
    first_copy = max(i for i, line in enumerate(main[:enter[0]]) if '<_low_check_copy>' in line)
    between = [t for i, t in calls(main) if first_copy < i < enter[0]]
    require(not between, f'calls between the copy and bootstrap 2: {between}')
    require(any('<_low_check_bytes>' in line for line in main[first_copy:enter[0]]),
            'copy length not recorded before bootstrap 2')
    install = function(dis, '_kui_vmu_observe_stage_install')
    seen = []
    for i, target in calls(install):
        seen.append(target)
        if 'compare' in target and 'low' in target:
            break
    require(seen and 'compare' in seen[-1] and 'low' in seen[-1], 'no comparison at the hook')
    require(set(seen[:-1]) <= {'_control', '_native_report', '_stopped'},
            f'calls before the comparison: {seen[:-1]}')
    # RAM (P2) is compared before the CPU's view (P1): the P1 pass would
    # write the game's dirty lines back first (shared operand-cache slots).
    for name in ('_low_check_compare', '_kui_vmu_observe_stage_install'):
        try:
            body = function(dis, name)
        except AssertionError:
            continue
        p2 = [i for i, line in enumerate(body) if re.search(r'! ac004000$', line)]
        p1 = [i for i, line in enumerate(body) if re.search(r'! 8c004000$', line)]
        if p2 and p1:
            require(min(p2) < min(p1), f'{name}: P1 compared before P2')
            print(f'PASS {name}: RAM compared before the cached view')
            break
    else:
        raise AssertionError('compare views not found')
    if 'TOY_LOW_REPAIR=1' in (build / 'toy-suite-config').read_text().split():
        targets = [t for i, t in calls(install)]
        first = next(i for i, t in enumerate(targets) if 'compare' in t and 'low' in t)
        rest = targets[first + 1:]
        require('_kui_native_passive_publish' in rest, 'repair does not publish')
        after = rest[rest.index('_kui_native_passive_publish') + 1:]
        require(after and 'compare' in after[0] and 'low' in after[0],
                'no second comparison right after the repair')
        print('PASS linked repair: put back, published, compared again')
    print('PASS linked stage: the copy last before bootstrap 2, the comparison first at the hook')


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
