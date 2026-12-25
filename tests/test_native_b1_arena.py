#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-b1-build-spec.md 4 (commit 2) and 5 (check 3): the B1 reader takes only its own six programs.

usage: test_native_b1_arena.py [--build DIR]

- make -n of the standard CD music reader's recipe with and without TOY_B1_ARENA=1: every compile and link
  line is the same but for -DKUI_NATIVE_B1_ARENA=1, which each object linked into the stage has and no worker,
  low reader or auxiliary object has; the switch is recorded, needs TOY_GAME_STACK=1 and takes 0 or 1 only;
- the stage's block after the record's replay, compiled from the source as written: no record, or a record
  that is not an arena, stops on its page with the program's size; an arena record goes on;
- the plan that native_arena_plan_bind() asks is the B1 table's only with the switch.
With --build (a TOY_B1_ARENA=1 build): the stage has the B1 table's function and page, and neither the old
table's function nor The House of the Dead 2's row; the worker and the low readers have none of them."""
import argparse
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
STAGE = ROOT / 'src/loader/vmu_native_heap_probe_stage.c'
FLAG = '-DKUI_NATIVE_B1_ARENA=1'
PAGE = 'B1 READER WITHOUT ITS RECORD'
BASE = ('TOY_WIRE_SHUT=1 TOY_EXIT_RULE_FORMS=1 TOY_EXIT_STACK=1 TOY_LEFTOVER_CLEAR=1 TOY_HOOK_PUTBACK=1 TOY_TV60=1 '
        'TOY_TOP_STACK=1 TOY_HEAP_RESTART=1 TOY_DRIVER_RESTART=1 TOY_MEMORY_FIT=1 TOY_HEAP_ROUTINE=1 TOY_HEAP_START=1 '
        'TOY_HEAP_V201=1 TOY_LOW_KEEP=1 TOY_ROUTE_REBIND=1 TOY_CDDA_WAIT_ALL=1 TOY_TMU2_RESET=1').split()


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def make(*extra, recipe='standard'):
    e = ROOT / 'docs/evidence'
    line = ['make', '-n', '-B', '-f', 'Makefile.vmu-native-toy-suite-sci3-test',
            *(e / 'cdda-edc-study-2026-12-05/switches.txt').read_text().split(), *BASE, 'TOY_GAME_STACK=1',
            *(e / 'cdda-run-fix/recipes' / recipe).read_text().split(), 'BUILD_ID=000000000000', 'BUILD=build/b1n',
            'KUI_SCI3=1', 'KUI_CDDA_RUN=1', *extra, 'build/b1n/retail-toy-test-105.kui']
    env = {k: v for k, v in os.environ.items() if k not in ('MAKEFLAGS', 'MFLAGS', 'MAKEOVERRIDES')}
    return subprocess.run(line, cwd=ROOT, capture_output=True, text=True, env=env)


def lines(run):
    require(run.returncode == 0, run.stderr[-2000:])
    return [' '.join(x.split()) for x in run.stdout.replace('\\\n', ' ').split('\n') if x.strip()]


def recipe():
    old, new = lines(make()), lines(make('TOY_B1_ARENA=1'))
    record = "printf '%s\\n' 'TOY_B1_ARENA=1' >> build/b1n/toy-suite-config.tmp"
    require(record in new and record not in old, 'the switch is not recorded')
    new.remove(record)
    require(len(old) == len(new), f'{len(old)} lines without the switch, {len(new)} with it')
    switched = set()
    for a, b in zip(old, new):
        require(FLAG not in a, a)
        if a == b:
            continue
        words = b.split()
        require(words.count(FLAG) == 1, b)
        words.remove(FLAG)
        require(' '.join(words) == a, f'another change: {b}')
        switched.add(re.search(r' -o (\S+)', b).group(1))
    link = [x for x in new if re.search(r' -o build/b1n/stage\.elf\b', x)]
    require(len(link) == 1, f'{len(link)} links of the stage')
    linked = {x for x in link[0].split() if x.endswith('.o')}
    # stage_asm.o is assembled from this preprocessed text of its own source.
    switched.discard('build/b1n/stage_asm.s.original')
    compiled = {re.search(r' -o (\S+)', x).group(1): x for x in new if ' -c ' in x and re.search(r' -o (\S+\.o)', x)}
    missing = sorted(linked - switched)
    require(not missing, 'stage objects without the switch: ' + ' '.join(missing))
    require(switched <= linked, 'objects outside the stage with the switch: ' + ' '.join(sorted(switched - linked)))
    require(linked <= set(compiled), 'stage objects without a compile line')
    sources = {re.search(r' -c (\S+)', compiled[x]).group(1) for x in switched}
    require({'src/core/vmu_native_heap.c', 'src/loader/vmu_native_heap_probe_stage.c',
             'src/core/vmu_native_resolution_cache.c'} <= sources, f'sources {sorted(sources)}')
    others = [x for x in compiled if x not in linked]
    print(f'PASS the recipe: {len(switched)} stage objects with the switch, all that the stage links; {len(others)} '
          'other objects and every other line unchanged')
    # The CART recipe, whose other switches do not ask for the game window themselves.
    for extra, text in ((('TOY_B1_ARENA=2',), 'TOY_B1_ARENA must be 0 or 1'),
                        (('TOY_B1_ARENA=1', 'TOY_GAME_STACK=0'), 'TOY_B1_ARENA is built on the game-window reader')):
        run = make(*extra, recipe='cart')
        require(run.returncode and text in run.stderr, f'{extra}: {run.stderr[-300:]}')
    print('PASS the recipe refuses another value and a reader without the game window')


GATE = r'''
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
static uint32_t native_arena,exec_bytes;
static void __attribute__((unused)) relay_stopped(const char *text,uint32_t value) {printf("%s %u\n",text,(unsigned)value);exit(0);}
int main(int argc,char **argv) {
    (void)argc;bool mapping_cached=atoi(argv[1])!=0;native_arena=(uint32_t)atoi(argv[2]);
    exec_bytes=(uint32_t)strtoul(argv[3],NULL,0);
%s
    (void)mapping_cached;puts("GOES ON");return 0;
}
'''


def gate():
    text = STAGE.read_text()
    blocks = [b for b in re.findall(r'#if defined\(KUI_NATIVE_B1_ARENA\) && KUI_NATIVE_B1_ARENA\n(?:(?!#if|#endif).*\n)*#endif\n',
                                    text) if PAGE in b]
    require(len(blocks) == 1, f'{len(blocks)} blocks hold the page')
    replay = text.index('bool mapping_cached=native_resolution_replay();\n#endif\n')
    scan = text.index('retail_display_line("NO MATCHING NATIVE CACHE - SCANNING");')
    require(replay < text.index(blocks[0]) < scan, 'the block is not between the replay and the scan')
    with tempfile.TemporaryDirectory() as tmp:
        for on in (0, 1):
            src, exe = Path(tmp) / 'gate.c', Path(tmp) / f'gate{on}'
            src.write_text(GATE.replace('%s\n    (void)', blocks[0] + '    (void)'))
            subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-Wall', '-Wextra', '-Werror',
                            f'-DKUI_NATIVE_B1_ARENA={on}', str(src), '-o', str(exe)], check=True)
            for cached, arena in ((0, 0), (0, 1), (1, 0), (1, 1)):
                got = subprocess.run([str(exe), str(cached), str(arena), '1066880'], check=True, capture_output=True,
                                     text=True).stdout.strip()
                want = 'GOES ON' if not on or (cached and arena) else PAGE + ' 1066880'
                require(got == want, f'switch {on}, replayed {cached}, arena {arena}: {got}')
    print('PASS the stage goes on only with a replayed arena record; any other launch stops on its page')
    names = re.search(r'#define native_reviewed_arena_plan (\w+)\n#else\n#define native_reviewed_arena_plan (\w+)\n', text)
    require(names and names.groups() == ('kui_vmu_native_heap_b1_arena_plan', 'kui_vmu_native_heap_arena_plan') and
            text.count('native_reviewed_arena_plan(') == 1 and text.count('kui_vmu_native_heap_arena_plan') == 1,
            'the stage asks another plan')
    print('PASS native_arena_plan_bind() asks the B1 table with the switch and the old one without')


def linked(build):
    sys.path.insert(0, str(ROOT / 'tools'))
    import check_vmu_native_worker_gateway as gw
    require('TOY_B1_ARENA=1' in (build / 'toy-suite-config').read_text().split(), 'not a TOY_B1_ARENA=1 build')
    b1, old = '_kui_vmu_native_heap_b1_arena_plan', '_kui_vmu_native_heap_arena_plan'
    row = bytes((0xa1, 0x86, 0xd8, 0x2f, 0xad, 0x79, 0x35, 0x14))
    hotd2 = bytes((0x37, 0x81, 0x79, 0x67, 0xc2, 0x94, 0x9d, 0xe6))
    stage = gw.read_elf(build / 'stage.elf')
    body = (build / 'stage.elf').read_bytes()
    require(b1 in stage[4] and old not in stage[4] and body.count(row) == 1 and hotd2 not in body and
            body.count(PAGE.encode() + b'\0') == 1, 'the linked stage has not exactly the B1 table and its page')
    for name in ('native-worker.elf', 'native-ra-aux.elf', 'resident-sci.elf', 'resident-legacy.elf'):
        other = (build / name).read_bytes()
        require(row not in other and b'b1_arena' not in other and PAGE.encode() not in other, f'{name} has part of B1')
    print('PASS the linked stage has the B1 table and page and not the old table; the resident parts have none of it')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path)
    args = parser.parse_args()
    recipe()
    gate()
    if args.build:
        linked(args.build)


if __name__ == '__main__':
    main()
