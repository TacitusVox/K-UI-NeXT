#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-v-rally-study.md: the reader for Test Drive V-Rally (US) and V-Rally 2 Expert Edition (E).

usage: test_native_vrally.py [--build DIR] [US_1ST_READ US_IP E_1ST_READ E_IP]

- make -n of the B1 reader's recipe with and without TOY_VRALLY=1: every compile and link line is the same but
  for -DKUI_NATIVE_VRALLY=1, which each object linked into the stage has and nothing else has; the switch is
  recorded, takes 0 or 1 and needs TOY_B1_ARENA=1 and TOY_MEMORY_FIT=1;
- the stage's block that ties the place to the row, compiled from the source as written with the reader's own
  catalog: at either program's place it goes on only with that program's row, whole; at another place it says
  nothing;
- with the owner's files (read in place, never committed): each row is found by its own disc's header, size and
  CRC-32 alone, and moves the word at the program's end by exactly the lease.
With --build (a TOY_VRALLY=1 build): the stage holds both places' rows and the page; the resident parts none."""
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
FLAG = '-DKUI_NATIVE_VRALLY=1'
PAGE = 'HEAP START NOT MOVED'


def recipe():
    old, new = b1.lines(b1.make('TOY_B1_ARENA=1')), b1.lines(b1.make('TOY_B1_ARENA=1', 'TOY_VRALLY=1'))
    record = "printf '%s\\n' 'TOY_VRALLY=1' >> build/b1n/toy-suite-config.tmp"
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
    for extra, text in ((('TOY_B1_ARENA=1', 'TOY_VRALLY=2'), 'TOY_VRALLY must be 0 or 1'),
                        (('TOY_VRALLY=1',), 'TOY_VRALLY is built on the B1 reader'),
                        (('TOY_B1_ARENA=1', 'TOY_VRALLY=1', 'TOY_MEMORY_FIT=0'), 'TOY_VRALLY is built on the B1 reader')):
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
    const struct kui_game_vga_profile *us=row("T15110N"),*eu=row("T15105D 50"),*other=row("T17702N");
    const struct {const struct kui_game_vga_profile *own,*wrong;uint32_t place;} at[2]={
        {us,eu,UINT32_C(0x8c35fa80)},{eu,us,UINT32_C(0x8c35f360)}};
    unsigned cases=0u;
    for(unsigned i=0;i<2u;i++) {
        const struct kui_game_vga_profile *p=at[i].own;
        exec_bytes=p->bytes;image=calloc(exec_bytes,1u);assert(image && p->count==5u);
        for(size_t k=0;k<p->count;k++) {
            image[p->edits[k].offset]=(uint8_t)p->edits[k].expected;
            image[p->edits[k].offset+1u]=(uint8_t)(p->edits[k].expected>>8);}
        native_memory_fit_profile=p;assert(!stopped(at[i].place) && !stopped(at[i].place&0x1fffffffu));
        native_memory_fit_profile=NULL;assert(stopped(at[i].place) && !stopped(0x8cd59000u));
        native_memory_fit_profile=at[i].wrong;assert(stopped(at[i].place));
        native_memory_fit_profile=other;assert(stopped(at[i].place));
        native_memory_fit_profile=p;
        for(size_t k=0;k<p->count;k++) {
            image[p->edits[k].offset]^=1u;assert(stopped(at[i].place));image[p->edits[k].offset]^=1u;++cases;}
        exec_bytes-=32u;assert(stopped(at[i].place));exec_bytes+=32u;
        assert(!stopped(at[i].place));free(image);cases+=8u;
    }
    printf("%u cases\n",cases);return 0;
}
'''


def tie():
    text = b1.STAGE.read_text()
    blocks = [b for b in re.findall(r'#if defined\(KUI_NATIVE_VRALLY\) && KUI_NATIVE_VRALLY\n(?:(?!#if|#endif).*\n)*#endif\n',
                                    text) if PAGE in b]
    require(len(blocks) == 1, f'{len(blocks)} blocks hold the page')
    before = text.index('relay_stopped("B1 READER WITHOUT ITS RECORD",exec_bytes);\n#endif\n')
    after = text.index('if(mapping_cached) retail_display_line("USING VERIFIED NATIVE MAPPING CACHE");')
    require(before < text.index(blocks[0]) < after, 'the block does not follow the B1 record check')
    with tempfile.TemporaryDirectory() as tmp:
        src, exe = Path(tmp) / 'tie.c', Path(tmp) / 'tie'
        src.write_text(TIE.replace('@BLOCK@\n', blocks[0]))
        subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-Wall', '-Wextra', '-Werror', FLAG, '-I',
                        str(ROOT / 'include'), str(src), '-o', str(exe)], check=True)
        got = subprocess.run([str(exe)], check=True, capture_output=True, text=True).stdout.strip()
    print(f'PASS the stage goes on at either place only with that program\'s own row, whole ({got})')


ROWS = r'''
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "kui/game_memory_fit.h"
#include "kui/hash.h"
static uint8_t *load(const char *path,size_t *n) {
    FILE *f=fopen(path,"rb");assert(f);fseek(f,0,SEEK_END);*n=(size_t)ftell(f);rewind(f);
    uint8_t *b=malloc(*n);assert(b && fread(b,1,*n,f)==*n);fclose(f);return b;
}
static uint32_t word(const uint8_t *b,uint32_t at) {return b[at]|b[at+1u]<<8|b[at+2u]<<16|(uint32_t)b[at+3u]<<24;}
int main(int argc,char **argv) {
    assert(argc==5);uint8_t *b[2],*ip[2];size_t n[2],m;uint32_t crc[2];
    for(unsigned i=0;i<2u;i++) {b[i]=load(argv[1+2*i],&n[i]);ip[i]=load(argv[2+2*i],&m);crc[i]=kui_crc32(0u,b[i],n[i]);}
    for(unsigned i=0;i<2u;i++) {
        const struct kui_game_vga_profile *p=kui_game_memory_fit_candidate(ip[i],(uint32_t)n[i],crc[i]);
        assert(p && kui_game_memory_fit_expected(p,b[i],(uint32_t)n[i]));
        assert(!kui_game_memory_fit_candidate(ip[1u-i],(uint32_t)n[i],crc[i]) &&
            !kui_game_memory_fit_candidate(ip[i],(uint32_t)n[1u-i],crc[1u-i]) &&
            !kui_game_memory_fit_candidate(ip[i],(uint32_t)n[i],crc[i]^1u));
        const uint32_t at=p->edits[3].offset,was=word(b[i],at);
        assert(kui_game_memory_fit_apply(p,b[i],(uint32_t)n[i],crc[i]) && word(b[i],at)==was+0x47000u);
        printf("%s: the heap's start %08X becomes %08X\n",p->product,(unsigned)was,(unsigned)(was+0x47000u));
    }
    return 0;
}
'''


def rows(paths):
    with tempfile.TemporaryDirectory() as tmp:
        src, exe = Path(tmp) / 'rows.c', Path(tmp) / 'rows'
        src.write_text(ROWS)
        subprocess.run([os.environ.get('CC', 'cc'), '-std=c11', '-O1', '-w', FLAG, '-I', str(ROOT / 'include'), str(src),
                        str(ROOT / 'src/core/hash.c'), str(ROOT / 'src/core/data.c'), '-o', str(exe)], check=True)
        got = subprocess.run([str(exe), *paths], check=True, capture_output=True, text=True).stdout
    sys.stdout.write(got)
    print('PASS each row on its own program, and on no other')


def linked(build):
    require({'TOY_B1_ARENA=1', 'TOY_VRALLY=1'} <= set((build / 'toy-suite-config').read_text().split()), 'not a TOY_VRALLY=1 build')
    us, eu = bytes((0x7b, 0x65, 0xeb, 0x90, 0x67, 0x04, 0x6e, 0x2e)), bytes((0x49, 0x3d, 0x1e, 0x75, 0x21, 0xab, 0x33, 0xe5))
    body = (build / 'stage.elf').read_bytes()
    require(body.count(us) == 1 and body.count(eu) == 1 and body.count(PAGE.encode() + b'\0') == 1, 'the linked stage')
    for name in ('native-worker.elf', 'native-ra-aux.elf', 'resident-sci.elf', 'resident-legacy.elf'):
        other = (build / name).read_bytes()
        require(us not in other and eu not in other and PAGE.encode() not in other, f'{name} has part of it')
    print('PASS the linked stage has both places and the page; the resident parts have none of it')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--build', type=Path)
    parser.add_argument('files', nargs='*')
    args = parser.parse_args()
    if len(args.files) not in (0, 4):
        parser.error('the four files or none')
    recipe()
    tie()
    if args.files:
        rows(args.files)
    if args.build:
        linked(args.build)


if __name__ == '__main__':
    main()
