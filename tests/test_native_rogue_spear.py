#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-rogue-spear-study.md 6: reader R, for Rogue Spear (Europe).

usage: test_native_rogue_spear.py [--build DIR]

- make -n of round B1's recipe with the 224-slot track map, with and without TOY_ROGUE_SPEAR=1: every compile and
  link line is the same but for -DKUI_NATIVE_ROGUE_SPEAR=1, which the objects of the stage, of the worker and of its
  read-ahead part have and no low reader has; the switch is recorded, takes 0 or 1, and needs TOY_B1_ARENA=1,
  TOY_LONG_MAP=1 and TOY_MEMORY_FIT=1;
- the stage's put-back of the borrowed call's literal, compiled from the source as written: it follows the coherence
  step and every hook of the program but the controller's; an arena launch gets its own target back, published and read
  back, and stops on page 9 with 5E if RAM does not hold it; another launch is left alone; without the switch nothing;
- the worker's list of the words it checks, the same way: only an arena launch of this reader leaves the literal out.
- the memory row is docs/evidence/cdda-rogue-spear-study/carry.S, assembled here if the SDK's assembler is on the
  path, plus the two words that lead to it and the port counts of the two searches for a looping sound: the routine,
  its list and its spare word fill 8C0106A0 on, at most 160 bytes, and the list names every word the row writes.
- the 60 Hz switch (docs/wince-pal-60hz.md) reaches the stage alone, and the memory row with it names the two places of
  the 60 Hz row as well, in 148 of the 160 bytes.
With --build (a TOY_ROGUE_SPEAR=1 build): the stage holds the program's place; the resident parts do not."""
import argparse
import os
import re
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_b1_arena as b1  # noqa: E402

ROOT, require = b1.ROOT, b1.require
FLAG = '-DKUI_NATIVE_ROGUE_SPEAR=1'
BASE = ('TOY_B1_ARENA=1', 'TOY_LONG_MAP=1')
SHA = bytes.fromhex('d9211e593ed376aa9f655b22069fffde')


def recipe():
    old, new = b1.lines(b1.make(*BASE)), b1.lines(b1.make(*BASE, 'TOY_ROGUE_SPEAR=1'))
    record = "printf '%s\\n' 'TOY_ROGUE_SPEAR=1' >> build/b1n/toy-suite-config.tmp"
    require(record in new and record not in old, 'the switch is not recorded')
    new.remove(record)
    require(len(old) == len(new), f'{len(old)} lines without the switch, {len(new)} with it')
    switched = set()
    for a, b in zip(old, new):
        require(FLAG not in a, a)
        if a != b:
            words = b.split()
            require(words.count(FLAG) == 1, b)
            words.remove(FLAG)
            require(' '.join(words) == a, f'another change: {b}')
            switched.add(re.search(r' -o (\S+)', b).group(1))
    link = [x for x in new if re.search(r' -o build/b1n/stage\.elf\b', x)]
    link += [x for x in new if re.search(r' -o build/b1n/native-(worker|ra-aux)\.elf\b', x)]
    require(len(link) == 3, f'{len(link)} links of the stage, the worker and the read-ahead part')
    linked = {x for one in link for x in one.split() if x.endswith('.o')}
    # stage_asm.o is assembled from this preprocessed text of its own source.
    switched.discard('build/b1n/stage_asm.s.original')
    require(switched == linked, 'the switched objects are others: ' + ' '.join(sorted(switched ^ linked)))
    low = [x for x in new if re.search(r' -o build/b1n/resident-(sci|legacy)\.elf\b', x)]
    require(len(low) == 2 and not any(x in one.split() for x in switched for one in low), 'a low reader has the switch')
    print(f'PASS the recipe: {len(switched)} objects with the switch, all of the stage, the worker and its read-ahead '
          'part; every other line, both low readers among them, unchanged')
    needs = 'TOY_ROGUE_SPEAR is reader R\'s'
    for extra, text in (((*BASE, 'TOY_ROGUE_SPEAR=2'), 'TOY_ROGUE_SPEAR must be 0 or 1'),
                        (('TOY_LONG_MAP=1', 'TOY_ROGUE_SPEAR=1'), needs), (('TOY_B1_ARENA=1', 'TOY_ROGUE_SPEAR=1'), needs),
                        ((*BASE, 'TOY_ROGUE_SPEAR=1', 'TOY_MEMORY_FIT=0'), needs)):
        run = b1.make(*extra)
        require(run.returncode and text in run.stderr, f'{extra}: {run.stderr[-300:]}')
    print('PASS the recipe refuses another value, and a reader without the B1 table, the long map or the memory rows')


TV60 = '-DKUI_NATIVE_ROGUE_SPEAR_TV60=1'


def picture():
    """docs/wince-pal-60hz.md: TOY_ROGUE_SPEAR_TV60=1 reaches the stage's objects alone."""
    base = (*BASE, 'TOY_ROGUE_SPEAR=1')
    old, new = b1.lines(b1.make(*base)), b1.lines(b1.make(*base, 'TOY_ROGUE_SPEAR_TV60=1'))
    record = "printf '%s\\n' 'TOY_ROGUE_SPEAR_TV60=1' >> build/b1n/toy-suite-config.tmp"
    require(record in new and record not in old, 'the 60 Hz switch is not recorded')
    new.remove(record)
    require(len(old) == len(new), f'{len(old)} lines without the 60 Hz switch, {len(new)} with it')
    switched = set()
    for a, b in zip(old, new):
        require(TV60 not in a, a)
        if a != b:
            words = b.split()
            require(words.count(TV60) == 1, b)
            words.remove(TV60)
            require(' '.join(words) == a, f'another change: {b}')
            switched.add(re.search(r' -o (\S+)', b).group(1))
    switched.discard('build/b1n/stage_asm.s.original')
    link = [x for x in new if re.search(r' -o build/b1n/stage\.elf\b', x)]
    require(len(link) == 1 and switched and switched <= set(link[0].split()), 'an object outside the stage has it')
    for extra, text in (((*base, 'TOY_ROGUE_SPEAR_TV60=2'), 'TOY_ROGUE_SPEAR_TV60 must be 0 or 1'),
                        ((*BASE, 'TOY_ROGUE_SPEAR_TV60=1'), 'needs TOY_ROGUE_SPEAR=1 and TOY_TV60=1'),
                        ((*base, 'TOY_ROGUE_SPEAR_TV60=1', 'TOY_TV60=0'), 'needs TOY_ROGUE_SPEAR=1 and TOY_TV60=1')):
        run = b1.make(*extra)
        require(run.returncode and text in run.stderr, f'{extra}: {run.stderr[-300:]}')
    print(f'PASS the 60 Hz switch reaches {len(switched)} objects, all of the stage; it refuses another value, and a '
          'reader without the place or without the 60 Hz rows')


PUTBACK = r'''
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
static uint32_t word_at;  /* the literal, as the CPU writes it */
static uint32_t ram;      /* what RAM holds once the line is written back */
static bool lost;
static uint32_t published,reported,native_arena;
static struct {uint32_t initializer_slot;} native_heap={UINT32_C(0x8c212bac)};
static struct {uint32_t target;} native_fixed_hook={UINT32_C(0x8c2f90a4)};
static uint32_t *at(uint32_t address) {assert(address==native_heap.initializer_slot);return &word_at;}
static void __attribute__((unused)) native_publish(uint32_t address) {(void)at(address);++published;if(!lost)ram=word_at;}
static uint32_t __attribute__((unused)) native_word(uint32_t address) {
    assert(address==(native_heap.initializer_slot|UINT32_C(0x20000000)));return ram;}
static void __attribute__((unused)) native_report(uint32_t phase,uint32_t code) {assert(phase==9u);reported=code;}
static void run(uint32_t arena,bool lose) {
    word_at=ram=UINT32_C(0x8c006f00);published=reported=0u;native_arena=arena;lost=lose;(void)at;(void)native_fixed_hook;
@BLOCK@
}
int main(void) {
    run(0u,false);assert(word_at==UINT32_C(0x8c006f00) && !published && !reported);
    run(1u,false);
#if KUI_NATIVE_ROGUE_SPEAR
    assert(word_at==UINT32_C(0x8c2f90a4) && ram==word_at && published==1u && !reported);
    run(1u,true);assert(reported==0x5eu);puts("put back");
#else
    assert(word_at==UINT32_C(0x8c006f00) && !published && !reported);puts("left alone");
#endif
    return 0;
}
'''


def compiled(text, on, *flags):
    with tempfile.TemporaryDirectory() as tmp:
        src, exe = Path(tmp) / 'x.c', Path(tmp) / 'x'
        src.write_text(text)
        subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-Wall', '-Wextra', '-Werror',
                        f'-DKUI_NATIVE_ROGUE_SPEAR={on}', *flags, str(src), '-o', str(exe)], check=True)
        return subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout.strip()


def putback():
    text = (ROOT / 'src/loader/vmu_native_passive_stage.inc').read_text()
    blocks = re.findall(r'#if KUI_NATIVE_ROGUE_SPEAR\n(?:(?!#if|#endif).*\n)*#endif\n', text)
    require(len(blocks) == 1 and '0x5eu' in blocks[0], f'{len(blocks)} blocks of reader R in the installer')
    order = [text.index('uint32_t *)(uintptr_t)slot=original;'), text.rindex('native_sdk_coherence_install(e,dest,bytes)'),
             text.index('readonly_patch_entry(native_exits.entries[i],NATIVE_LOW_RETURN_HOOK);'),
             text.index('native_restart_install();'), text.index(blocks[0]),
             text.index('memcpy((void *)(uintptr_t)native_driver.submit,patch,sizeof(patch));')]
    require(order == sorted(order), 'the put-back is not between the hooks and the controller\'s')
    block = blocks[0].replace('*(volatile uint32_t *)(uintptr_t)native_heap.initializer_slot=',
                              '*at(native_heap.initializer_slot)=')
    require(block != blocks[0], 'the write')
    got = [compiled(PUTBACK.replace('@BLOCK@\n', block), on) for on in (0, 1)]
    require(got == ['left alone', 'put back'], str(got))
    print('PASS the stage gives the borrowed call its own target back in an arena launch, or stops on 5E; without the '
          'switch, or in another launch, it writes nothing')


WITNESS = r'''
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#define LITERAL UINT32_C(0x8c212bac)
#define LOW_HOOK UINT32_C(0x8c006f00)
static struct {struct {struct {uint32_t initializer_slot;} owner;} lease;uint32_t low_heap_hook;} config={{{LITERAL}},LOW_HOOK};
static struct {uint32_t slot;} kui_native_heap_restart_block;
static unsigned seen;
static bool hook_word(uint32_t address,uint32_t value,uint32_t mask) {
    seen+=address==LITERAL && value==LOW_HOOK && mask==UINT32_MAX;return true;}
static bool passes(bool allocator) {(void)allocator;
    if(
@CHECK@
       false) return false;
    return true;
}
int main(void) {
    for(unsigned restart=0;restart<2u;restart++) for(unsigned allocator=0;allocator<2u;allocator++) {
        kui_native_heap_restart_block.slot=restart?LITERAL:0u;seen=0u;
        if(!passes(allocator!=0u)) return 1;
        printf("%u",seen);
    }
    return 0;
}
'''


def witness():
    text = (ROOT / 'src/loader/vmu_native_passive.c').read_text()
    body = text[text.index('static bool prepare_installed_hooks(void) {'):]
    body = body[:body.index('static bool installed_hooks_valid(void) {')]
    end = '       !hook_word(config.driver.completion_slot,kui_vmu_native_worker_exports.complete_hook,UINT32_MAX)) return false;'
    begin = '#if KUI_NATIVE_HEAP_RESTART_START\n'
    require(body.count(begin) == 1 and body.count(end) == 1, 'the check of the literal')
    check = body[body.index(begin):body.index(end)]
    # Per build: no restart slot with an arena, with a pool; the restart handler in the literal with an arena, a pool.
    want = {(0, 0): '1111', (0, 1): '1100', (1, 0): '0101', (1, 1): '0100'}
    for (on, start), answer in want.items():
        got = compiled(WITNESS.replace('@CHECK@\n', check), on, f'-DKUI_NATIVE_HEAP_RESTART_START={start}')
        require(got == answer, f'switch {on}, start rows {start}: {got}')
    print('PASS the worker checks the literal in every launch as before, but not in an arena launch of this reader')


def carried(tv60):
    text = (ROOT / 'include/kui/game_memory_fit_catalog.inc').read_text()
    body = text[text.index('kui_memory_fit_rogue_spear_eu[] = {'):]
    body = body[:body.index('\n};')]
    # The row's end is written twice: with the 60 Hz list and without it.
    parts = re.fullmatch(r'(.*)\n#if defined\(KUI_NATIVE_ROGUE_SPEAR_TV60\)[^\n]*\n(.*)\n#else\n(.*)\n#endif', body, re.S)
    require(parts, 'the row has not its two ends')
    body = parts.group(1) + parts.group(2 if tv60 else 3)
    edits = [tuple(int(v, 16) for v in e) for e in re.findall(r'\{0x(\w+), 0x(\w+), 0x(\w+)\}', body)]
    new = {at: value for at, _, value in edits}
    require(len(new) == len(edits) == (80 if tv60 else 72) and [e[0] for e in edits] == sorted(new), f'{len(edits)} edits')
    word = lambda at: new[at] | new[at + 2] << 16
    require(word(0x69C) == 0x8C0106A0, 'the call does not lead to the routine')
    if not shutil.which('sh-elf-as'):
        print('SKIP the routine: no sh-elf-as on the path')
        return
    with tempfile.TemporaryDirectory() as tmp:
        obj, elf, out = (Path(tmp) / x for x in ('carry.o', 'carry.elf', 'carry.bin'))
        source = ROOT / 'docs/evidence/cdda-rogue-spear-study/carry.S'
        for command in (['sh-elf-as', '-little', '--isa=sh4', '--defsym', 'PORT62=1',
                         *(['--defsym', 'TV60=1'] if tv60 else []), str(source), '-o', str(obj)],
                        ['sh-elf-ld', '-EL', '-Ttext=0x8c0106a0', '-e', '_carry', str(obj), '-o', str(elf)],
                        ['sh-elf-objcopy', '-O', 'binary', '-j', '.text', str(elf), str(out)]):
            subprocess.run(command, check=True)
        code = out.read_bytes()
        names = {n: int(a, 16) for a, _, n in (x.split() for x in subprocess.run(
            ['sh-elf-nm', str(elf)], check=True, capture_output=True, text=True).stdout.splitlines())}
    require(len(code) <= 160 and not len(code) % 4 and names['_tail'] == 0x8C0106A0 + len(code), 'the routine\'s size')
    for i, value in enumerate(struct.unpack(f'<{len(code) // 2}H', code)):
        at = 0x6A0 + 2 * i
        # A halfword the program already holds is not in the row.
        require(new.get(at, value) == value, f'{at:06X}: {new.get(at, 0):04X}, the routine has {value:04X}')
    inside = [at for at in new if 0x6A0 <= at < 0x6A0 + len(code)]
    rest = sorted(set(new) - set(inside))
    require(rest == [0x69C, 0x69E, 0x121F02, 0x122392, 0x202BB0, 0x202BB2],
            'edits elsewhere: ' + ' '.join('%06X' % x for x in rest))
    require(all(e[1:] == (0xE314, 0xE313) for e in edits if e[0] in (0x121F02, 0x122392)), 'not 19 ports for 20')
    require(word(0x202BB0) == names['_spare'] and
            struct.unpack_from('<I', code, names['_spare'] - 0x8C0106A0)[0] == 0x8C4204E0, 'the spare word')
    listed, at = set(), names['_list'] - 0x8C0106A0
    while struct.unpack_from('<I', code, at)[0]:
        start, words = struct.unpack_from('<II', code, at)
        listed |= set(range(start - 0x8C010000, start - 0x8C010000 + 4 * words, 2))
        at += 8
    require(set(new) <= listed, 'the list leaves out a word of the row')
    picture = {int(at, 16) for at in re.findall(r'\{0x(\w+), 0x\w+, 0x\w+\}', re.search(
        r'kui_tv60_rogue_spear_pal\[\] = \{(.*?)\n\};', (ROOT / 'include/kui/game_tv60_catalog.inc').read_text(),
        re.S).group(1))}
    require(picture == {0x202380, 0x2023BE}, 'the 60 Hz row has other places')
    require((picture <= listed) if tv60 else not (picture & listed), 'the list and the 60 Hz row do not belong together')
    print(f'PASS the memory row: {len(edits)} halfwords, the assembled routine with its list and spare word '
          f'({len(code)} of 160 bytes, {len(inside)} of its {len(code) // 2} halfwords new), its call, the word the '
          'heap starts from and the two port counts; the list names them all' +
          (', and the two words of the 60 Hz row' if tv60 else ''))


def linked(build):
    require({'TOY_B1_ARENA=1', 'TOY_LONG_MAP=1', 'TOY_ROGUE_SPEAR=1'} <=
            set((build / 'toy-suite-config').read_text().split()), 'not a TOY_ROGUE_SPEAR=1 build')
    require((build / 'stage.elf').read_bytes().count(SHA) == 1, 'the linked stage has not exactly one row for the program')
    tv60 = 'TOY_ROGUE_SPEAR_TV60=1' in (build / 'toy-suite-config').read_text().split()
    row = struct.pack('<IHHIHH', 0x202380, 0xE072, 0xE030, 0x2023BE, 0xE472, 0xE430)
    require((build / 'stage.elf').read_bytes().count(row) == tv60, 'the 60 Hz row and the switch do not agree')
    for name in ('native-worker.elf', 'native-ra-aux.elf', 'resident-sci.elf', 'resident-legacy.elf'):
        require(SHA not in (build / name).read_bytes(), f'{name} has the row')
    print('PASS the linked stage has the program\'s place; the resident parts have none of it')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path)
    args = parser.parse_args()
    recipe()
    putback()
    witness()
    picture()
    carried(False)
    carried(True)
    if args.build:
        linked(args.build)


if __name__ == '__main__':
    main()
