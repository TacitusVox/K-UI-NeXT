#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/startup-fixes-every-reader.md: K-UI's admission of the actual files.

B1 RAM-map round copy (docs/cdda-b1-map-round.md): tests/test_startup_fixes_admission.py
with one change, games_card_emulation_mode_lease taken before games_card_emulation_mode.
From K-UI 0bc8f83d42a4 on, games_card_emulation_mode calls it; without it the
harness does not link. For K-UI 0bc8f83d42a4 and later only.

usage: test_startup_fixes_admission.py OUTPUT [--gui COMMIT] [--cc CC]

OUTPUT is a tools/build_startup_fixes.py output. The admission functions are
taken verbatim from the installed K-UI's commit (default f178e0bc09d5):
layout_codec, native_background_map_slots and games_card_emulation_mode,
with the header-inline capability finders and the linked session and
profile finders of that commit. Each new reader and Main's VGA build of the
same file (its parent, resources/distribution at HEAD) are run through every
check; the new one must be admitted on its route and give the parent's
answer to every check. Host only: no FatFs, no card and no launch."""
import argparse
import json
from pathlib import Path
import re
import subprocess
import sys
import tempfile

ROOT = Path(__file__).resolve().parents[3]  # the repository (tests/ has parents[1])
sys.path.insert(0, str(ROOT / 'tools'))
from runtime_package import verify  # noqa: E402

FUNCTIONS = (('src/apps/games_retail.c', ('static uint32_t le32(', 'static bool layout_codec(',
                                          'static unsigned native_background_map_slots(')),
             ('src/apps/games_vmu_card.inc', ('static uint32_t games_card_mode_u32(',
                                              'static bool games_card_emulation_mode_lease(',
                                              'static bool games_card_emulation_mode(')),
             ('src/core/vmu_game_card.c', ('size_t kui_vmu_game_card_profile_slot(',)))
LINKED = ('src/core/native_session.c', 'src/core/vmu_persist_profile.c', 'src/core/hash.c', 'src/core/data.c',
          'src/core/retail_image.c')
ROUTES = {'retail-physical': 'physical', 'retail-native-dual': 'dual', 'retail-native-dual-a1': 'dual',
          'retail-native-standalone': 'standalone', 'zso-boot': 'zso', 'lzo-boot': 'lzo'}

HARNESS = r'''
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "kui/runtime.h"
#include "kui/retail_loader_layout.h"
#include "kui/retail_image.h"
#include "kui/mdk2_cdda_map.h"
#include "kui/zso.h"
#include "kui/native_map_capacity.h"
#include "kui/native_session.h"
#include "kui/native_dual_reader.h"
#include "kui/native_background_route.h"
#include "kui/native_standard_route.h"
#include "kui/native_standalone_foreground.h"
#include "kui/native_standalone_capability.h"
#include "kui/vmu_native_toggle.h"
#include "kui/vmu_native_mode.h"
#include "kui/vmu_persist_profile.h"
#include "kui/vmu_game_card.h"
@FUNCTIONS@
static uint8_t *copy(const uint8_t *data,size_t bytes) {
    uint8_t *p=malloc(bytes);if(!p)exit(3);memcpy(p,data,bytes);return p;
}
int main(int argc,char **argv) {
    if(argc!=3)return 2;
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    static uint8_t file[0x200000];size_t n=fread(file,1,sizeof(file),f);fclose(f);
    uint32_t memory=(uint32_t)strtoul(argv[2],NULL,0);
    if(n<=64u||n==sizeof(file))return 2;
    struct kui_runtime_image image={0};
    image.info.payload_bytes=(uint32_t)(n-64u);image.info.memory_bytes=memory;
    image.data=copy(file+64,n-64u);
    const uint8_t *d=image.data;size_t b=image.info.payload_bytes;
    size_t at=SIZE_MAX;const char *problem="";
    printf("layout %d\n",layout_codec(&image,false,false,KUI_ZSO_LZ4));
    printf("layout_zso %d\n",layout_codec(&image,false,true,KUI_ZSO_LZ4));
    printf("layout_lzo %d\n",layout_codec(&image,false,true,KUI_ZSO_LZO1X));
    printf("standard %d\n",(int)kui_native_standard_module_find(d,b));
    printf("foreground %d\n",kui_native_foreground_descriptor_find(d,b,NULL));
    printf("dual %d\n",kui_native_dual_descriptor_find(d,b,NULL));
    printf("session %d\n",kui_native_session_descriptor_find(d,b,NULL));
    printf("standalone %d\n",kui_native_standalone_descriptor_find(d,b,NULL));
    printf("map_slots %u\n",native_background_map_slots(&image));
    printf("matches_async %d\n",kui_native_background_module_matches(KUI_RETAIL_READER_ASYNC,d,b));
    printf("matches_eager %d\n",kui_native_background_module_matches(KUI_RETAIL_READER_ASYNC_EAGER,d,b));
    printf("toggle %d\n",kui_vmu_native_toggle_find(d,b,&at));
    printf("profile_slot %d\n",kui_vmu_game_card_profile_slot(d,b)!=SIZE_MAX);
    for(int on=0;on<2;on++) {
        struct kui_runtime_image work=image;work.data=copy(d,b);problem="";
        bool ok=games_card_emulation_mode(&work,on,&problem);
        printf("emulation_%s %d %s\n",on?"on":"off",ok,ok?"-":problem);
        free(work.data);
    }
    return 0;
}
'''


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def function(text, head):
    start = text.index('\n' + head) + 1
    end = text.index('\n}\n', start) + 3
    require(text.count('\n' + head) == 1, head + ' is not defined once')
    return text[start:end]


def build(gui, cc, tmp):
    tree = Path(tmp) / 'gui'
    archive = subprocess.run(['git', '-C', str(ROOT), 'archive', gui, 'include', 'src/core', 'src/apps'],
                             check=True, capture_output=True).stdout
    tree.mkdir()
    subprocess.run(['tar', '-x', '-C', str(tree)], input=archive, check=True)
    bodies = []
    for name, heads in FUNCTIONS:
        text = (tree / name).read_text()
        bodies += [function(text, head) for head in heads]
    source = Path(tmp) / 'admission.c'
    # K-UI's own includes, so every constant is the installed K-UI's.
    includes = [line for name, _ in FUNCTIONS for line in (tree / name).read_text().splitlines()
                if re.match(r'#include "kui/', line)]
    source.write_text(HARNESS.replace('@FUNCTIONS@', '\n'.join(dict.fromkeys(includes)) + '\n' + '\n'.join(bodies)))
    program = Path(tmp) / 'admission'
    built = subprocess.run([cc, '-std=gnu11', '-O1', '-Wall', '-Wno-unused-function', '-I', str(tree / 'include'), '-I', str(ROOT / '.deps/fatfs/source'),
                            str(source), *[str(tree / s) for s in LINKED], '-o', str(program)],
                           capture_output=True, text=True)
    require(built.returncode == 0, built.stderr[-4000:])
    return program


def answers(program, path):
    blob = path.read_bytes()
    info = verify(blob)
    ran = subprocess.run([str(program), str(path), str(info['memory_bytes'])],
                         check=True, capture_output=True, text=True).stdout
    return info, dict(line.split(' ', 1) for line in ran.strip().splitlines())


def admitted(route, a):
    if route == 'physical':
        return a['layout'] == '1' and a['standard'] != '0'
    if route == 'dual':
        return (a['layout'] == '1' and a['dual'] == '1' and a['map_slots'] != '0' and a['matches_async'] == '1'
                and a['emulation_on'].startswith('1') and a['emulation_off'].startswith('1')
                and a['profile_slot'] == '1')
    if route == 'standalone':
        return a['layout'] == '1' and a['standalone'] == '1' and a['map_slots'] != '0'
    return a['layout_' + route] == '1'


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('output', type=Path)
    parser.add_argument('--gui', default='f178e0bc09d5')
    parser.add_argument('--cc', default='cc')
    args = parser.parse_args()
    readers = json.loads((args.output / 'qualification.json').read_text())['readers']
    require(set(readers) == set(ROUTES), 'expected the six round 1 readers')
    with tempfile.TemporaryDirectory(prefix='kui-admission-') as tmp:
        program = build(args.gui, args.cc, tmp)
        for name in sorted(readers):
            new_info, new = answers(program, args.output / 'release' / (name + '.kui'))
            old_info, old = answers(program, ROOT / 'resources/distribution/apps/games' / (name + '.kui'))
            require(admitted(ROUTES[name], old), name + ': Main\'s VGA build is not admitted: %r' % old)
            require(admitted(ROUTES[name], new), name + ': not admitted: %r' % new)
            require(new == old, name + ': answers differ from Main\'s VGA build: %r / %r' % (new, old))
            print('PASS %s (build %s, CRC32 %s): admitted on the %s route as Main\'s %s; %s' % (
                name, new_info['build'], new_info['crc32'], ROUTES[name], old_info['build'],
                ' '.join('%s=%s' % (k, v.split(' ')[0]) for k, v in sorted(new.items()))))


if __name__ == '__main__':
    main()
