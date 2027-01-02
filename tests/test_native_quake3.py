#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/pack-quake3-cdda-spec.md 7.2: the CD music reader for Quake III Arena (US).

usage: test_native_quake3.py [--build DIR] [Q3_USA.BIN IP.BIN]

- make -n of the B1 reader's recipe with and without TOY_QUAKE3=1: every compile and link line is the same but
  for -DKUI_NATIVE_QUAKE3=1, which each object linked into the stage has and nothing else has; the switch is
  recorded, takes 0 or 1 and needs TOY_B1_ARENA=1 and TOY_MEMORY_FIT=1;
- the stage's block that ties the place to the row, compiled from the source as written with the reader's own
  catalog: at the game's place it goes on only with the game's own row, whole; at another place it says nothing;
- the stack the game has at the borrowed call, at the top of memory, is one the installers take for this place;
- with the owner's files (read in place, never committed): the row is found by the disc's header and the game
  program's size and CRC-32 alone, moves the word at the program's end by exactly the lease, and gives the
  program of docs/evidence/pack-quake3-cdda-study/outputs/rows.txt.
With --build (a TOY_QUAKE3=1 build): the stage holds the place's row and the page; the resident parts none."""
import argparse
import os
import re
import subprocess
import sys
import tempfile
from pathlib import Path
sys.dont_write_bytecode = True
sys.path.insert(0, str(Path(__file__).resolve().parent))
import test_native_b1_arena as b1  # noqa: E402

ROOT, require = b1.ROOT, b1.require
FLAG = '-DKUI_NATIVE_QUAKE3=1'
PAGE = 'HEAP START NOT MOVED'
COUNT, EDITED = 4, 0x70180E34   # the row's halfwords, and the CRC-32 of the program with them


def recipe():
    old, new = b1.lines(b1.make('TOY_B1_ARENA=1')), b1.lines(b1.make('TOY_B1_ARENA=1', 'TOY_QUAKE3=1'))
    record = "printf '%s\\n' 'TOY_QUAKE3=1' >> build/b1n/toy-suite-config.tmp"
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
    linked = {x for x in link[0].split() if x.endswith('.o')}
    switched.discard('build/b1n/stage_asm.s.original')
    require(len(link) == 1 and switched == linked, 'the switched objects are not the stage\'s')
    print(f'PASS the recipe: {len(switched)} stage objects with the switch, all that the stage links; every other '
          'line unchanged')
    for extra, text in ((('TOY_B1_ARENA=1', 'TOY_QUAKE3=2'), 'TOY_QUAKE3 must be 0 or 1'),
                        (('TOY_QUAKE3=1',), 'TOY_QUAKE3 is built on the B1 reader'),
                        (('TOY_B1_ARENA=1', 'TOY_QUAKE3=1', 'TOY_MEMORY_FIT=0'), 'TOY_QUAKE3 is built on the B1 reader')):
        run = b1.make(*extra)
        require(run.returncode and text in run.stderr, f'{extra}: {run.stderr[-300:]}')
    print('PASS the recipe refuses another value, a reader without the B1 table and one without the rows')


TIE = r'''
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_memory_fit.h"
#undef KUI_RETAIL_EXEC_ADDRESS
static uint8_t *image;
#define KUI_RETAIL_EXEC_ADDRESS image
static struct {uint32_t entry_begin;} native_call;
static const struct kui_game_vga_profile *native_memory_fit_profile;
static uint32_t exec_bytes;static unsigned stops;
static void relay_stopped(const char *text,uint32_t value) {assert(!strcmp(text,"HEAP START NOT MOVED") && value==exec_bytes);++stops;}
static bool stopped(uint32_t place) {
    native_call.entry_begin=place;stops=0u;
@BLOCK@
    return stops!=0u;
}
static const struct kui_game_vga_profile *row(const char *product) {
    for(size_t i=0;i<KUI_GAME_MEMORY_FIT_COUNT;i++)
        if(!strcmp(kui_game_memory_fit_profiles[i].product,product))return &kui_game_memory_fit_profiles[i];
    assert(0);return NULL;
}
int main(void) {
    const struct kui_game_vga_profile *p=row("MK-51061"),*other=row("T17702N");
    const uint32_t place=UINT32_C(0x8c54b460);unsigned cases=0u;
    exec_bytes=p->bytes;image=calloc(exec_bytes,1u);assert(image && p->count==@COUNT@u);
    for(size_t k=0;k<p->count;k++) {
        image[p->edits[k].offset]=(uint8_t)p->edits[k].expected;
        image[p->edits[k].offset+1u]=(uint8_t)(p->edits[k].expected>>8);}
    native_memory_fit_profile=p;assert(!stopped(place) && !stopped(place&0x1fffffffu));
    native_memory_fit_profile=NULL;assert(stopped(place) && stopped(place&0x1fffffffu) && !stopped(0x8cd59000u));
    native_memory_fit_profile=other;assert(stopped(place) && !stopped(0x8cd59000u));
    native_memory_fit_profile=p;
    for(size_t k=0;k<p->count;k++) for(unsigned half=0;half<2u;half++) {
        image[p->edits[k].offset+half]^=1u;assert(stopped(place));image[p->edits[k].offset+half]^=1u;++cases;}
    exec_bytes-=4u;assert(stopped(place));exec_bytes+=4u;
    assert(!stopped(place));free(image);cases+=9u;
    printf("%u cases\n",cases);return 0;
}
'''


def tie():
    text = b1.STAGE.read_text()
    blocks = [b for b in re.findall(r'#if defined\(KUI_NATIVE_QUAKE3\) && KUI_NATIVE_QUAKE3\n(?:(?!#if|#endif).*\n)*#endif\n',
                                    text) if PAGE in b]
    require(len(blocks) == 1, f'{len(blocks)} blocks hold the page')
    before = text.index('relay_stopped("B1 READER WITHOUT ITS RECORD",exec_bytes);\n#endif\n')
    after = text.index('if(mapping_cached) retail_display_line("USING VERIFIED NATIVE MAPPING CACHE");')
    require(before < text.index(blocks[0]) < after, 'the block does not follow the B1 record check')
    with tempfile.TemporaryDirectory() as tmp:
        src, exe = Path(tmp) / 'tie.c', Path(tmp) / 'tie'
        src.write_text(TIE.replace('@BLOCK@\n', blocks[0]).replace('@COUNT@', str(COUNT)))
        subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-Wall', '-Wextra', '-Werror', FLAG, '-I',
                        str(ROOT / 'include'), str(src), '-o', str(exe)], check=True)
        got = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout.strip()
    print(f'PASS the stage goes on at the place only with the game\'s own row, whole ({got})')


STACK = r'''
#include <assert.h>
#include "kui/native_top_stack.h"
int main(void) {
    const uint32_t begin=UINT32_C(0x8c54b460),bytes=UINT32_C(0x47000);
    assert(kui_native_owner_stack_ok(UINT32_C(0x8cffffd4),begin,bytes) && kui_native_owner_stack_ok(UINT32_C(0x8cff0100),begin,bytes));
    assert(!kui_native_owner_stack_ok(UINT32_C(0x8cff00fc),begin,bytes) && !kui_native_owner_stack_ok(UINT32_C(0x8cffffd6),begin,bytes));
    assert(!kui_native_owner_stack_ok(UINT32_C(0x8cffffd4),begin,UINT32_C(0xaa4ba4)));   /* an end above 8CFF0000 */
    struct kui_native_stack_window back=kui_native_putback_window(UINT32_C(0x8cffffd4));
    assert(back.low==KUI_VMU_NATIVE_TOP_STACK_LOW && back.high==KUI_VMU_NATIVE_TOP_STACK_HIGH);
    return 0;
}
'''


def stack():
    with tempfile.TemporaryDirectory() as tmp:
        src, exe = Path(tmp) / 'stack.c', Path(tmp) / 'stack'
        src.write_text(STACK)
        subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-Wall', '-Wextra', '-Werror', '-DKUI_NATIVE_TOP_STACK=1',
                        '-I', str(ROOT / 'include'), str(src), '-o', str(exe)], check=True)
        subprocess.run([str(exe)], check=True)
    print('PASS the game\'s stack at the borrowed call, 8CFFFFD4, is one the installers take for this place')


ROWS = r'''
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/game_memory_fit.h"
#include "kui/hash.h"
static uint8_t *load(const char *path,size_t *n) {
    FILE *f=fopen(path,"rb");assert(f);fseek(f,0,SEEK_END);*n=(size_t)ftell(f);rewind(f);
    uint8_t *b=malloc(*n);assert(b && fread(b,1,*n,f)==*n);fclose(f);return b;
}
static uint32_t word(const uint8_t *b,uint32_t at) {return b[at]|b[at+1u]<<8|b[at+2u]<<16|(uint32_t)b[at+3u]<<24;}
int main(int argc,char **argv) {
    assert(argc==4);size_t n,m;uint8_t *b=load(argv[1],&n),*ip=load(argv[2],&m);
    const uint32_t crc=kui_crc32(0u,b,n),edited=(uint32_t)strtoul(argv[3],NULL,16),at=0x13da94u;
    const struct kui_game_vga_profile *p=kui_game_memory_fit_candidate(ip,(uint32_t)n,crc);
    assert(p && !strcmp(p->product,"MK-51061") && kui_game_memory_fit_expected(p,b,(uint32_t)n));
    assert(!kui_game_memory_fit_candidate(ip,(uint32_t)n,crc^1u) && !kui_game_memory_fit_candidate(ip,(uint32_t)n-4u,crc));
    for(unsigned i=0;i<3u;i++) {   /* the product, the version and the area letter */
        const uint32_t k=(const uint32_t[3]){0x47u,0x4fu,0x31u}[i];
        ip[k]^=1u;assert(!kui_game_memory_fit_candidate(ip,(uint32_t)n,crc));ip[k]^=1u;}
    const uint32_t was=word(b,at);
    assert(kui_game_memory_fit_apply(p,b,(uint32_t)n,crc) && word(b,at)==was+0x47000u);
    assert(kui_crc32(0u,b,n)==edited);
    printf("%s: the pool's start %08X becomes %08X; %u halfwords, the program then %08X\n",p->product,(unsigned)was,
        (unsigned)(was+0x47000u),(unsigned)p->count,(unsigned)edited);
    return 0;
}
'''


def rows(paths):
    with tempfile.TemporaryDirectory() as tmp:
        src, exe = Path(tmp) / 'rows.c', Path(tmp) / 'rows'
        src.write_text(ROWS)
        subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-w', FLAG, '-I', str(ROOT / 'include'), str(src),
                        str(ROOT / 'src/core/hash.c'), str(ROOT / 'src/core/data.c'), '-o', str(exe)], check=True)
        got = subprocess.run([str(exe), *paths, f'{EDITED:08X}'], check=True, capture_output=True, text=True).stdout
    sys.stdout.write(got)
    print('PASS the row on its own program, and on no other')


def linked(build):
    require({'TOY_B1_ARENA=1', 'TOY_QUAKE3=1'} <= set((build / 'toy-suite-config').read_text().split()), 'not a TOY_QUAKE3=1 build')
    sha = bytes((0x42, 0xb4, 0x0b, 0x4f, 0x2e, 0x94, 0xb5, 0x6f))
    body = (build / 'stage.elf').read_bytes()
    require(body.count(sha) == 1 and body.count(b'MK-51061\0') == 1 and body.count(PAGE.encode() + b'\0') == 1, 'the linked stage')
    for name in ('native-worker.elf', 'native-ra-aux.elf', 'resident-sci.elf', 'resident-legacy.elf'):
        other = (build / name).read_bytes()
        require(sha not in other and b'MK-51061' not in other and PAGE.encode() not in other, f'{name} has part of it')
    print('PASS the linked stage has the place, the row and the page; the resident parts have none of it')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path)
    parser.add_argument('files', nargs='*')
    args = parser.parse_args()
    if len(args.files) not in (0, 2):
        parser.error('the two files or none')
    recipe()
    tie()
    stack()
    if args.files:
        rows(args.files)
    if args.build:
        linked(args.build)


if __name__ == '__main__':
    main()
