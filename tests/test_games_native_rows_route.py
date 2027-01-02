#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""K-UI's routes to the shared reader file of nine discs (docs/evidence/cdda-rows-build/README.md): Jet Coaster Dream 2
(J), Freestyle Scooter (E), Speed Devils (US, E, J), Stunt GP (E), Incoming (E, US) and Expendable (J).

usage: test_games_native_rows_route.py [--module retail-native-cdda-rows.kui] [PROGRAM ...]
  PROGRAM: a disc's 1ST_READ.BIN with its IP.BIN beside it, the owner's files, read in place and never committed

- the discs that take trial_rows are exactly the programs whose lists the reader's switches turn on (the switches of
  docs/evidence/cdda-rows-build/recipes/rows): the memory-fit and low-area lists by product, version, area, size and
  CRC-32, the six-byte rows by size and SHA-256. No other route has one of these programs, and L.O.L. has none;
- a program that needs a reviewed launch record has one, of a kind this reader may take;
- with --module, trial_rows' build, payload size and CRC-32 are that file's, and it publishes the two words that the
  records ask for;
- each PROGRAM is one of the nine, in all six values."""
import argparse
import hashlib
import re
import struct
import subprocess
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PATH = '0:/KUI/apps/games/retail-native-cdda-rows.kui'
# The nine as their pages name them, with their programs' SHA-256.
DISCS = {
    ('T41201M', 'V1.003', 'J'): '461e34e7ce83593ce85c9fb050b23f5ea5572b5aa6c35cf0ff3a499ea9b322ad',
    ('T40214D 50', 'V1.000', 'E'): 'b93aa97ddd23016fa8b9b9d59e14792e10f38ffa36747e86b381abac4aabec9c',
    ('T17702N', 'V1.004', 'U'): '622b44d86fec45d0855f427e4de68337d0f986997c466f5d997acaa7822371bd',
    ('T17702D 50', 'V1.004', 'E'): '4604500e26b36421eb152d0cabd6415a761c4c7a99f9b695de32db75c63cbe3a',
    ('T17702M', 'V1.005', 'J'): 'ddd8015f89b68d2008353aadcfaec2691be85c61fa7cd67959f94969d1f2aaf7',
    ('T22904D 50', 'V1.001', 'E'): '41de18ab9d084b65da714b2e1092fc39f446925f878a58fbe251d8a38c855dfc',
    ('T40701D-50', 'V1.002', 'E'): 'b94931032736d7c280bcb15a97d0c0a825e64a5aed9f58859a86d30ba108abfe',
    ('T12503N', 'V1.000', 'U'): 'fec4d04c300664f0ab4d2e1932af126e32daa39eabc07da00d7f015ca1e0fe93',
    ('T15003M', 'V1.001', 'J'): 'a8a0f37353f2f4e38eded816cff7bcc651aa70c3481fca3646029dfd42abbde2'}
RAZOR_US = ('T40219N', 'V1.000', 'U')
LOL = '2e8586ea3d5a97ba9157d4104c943a25a42cab41a85744074365b58374d6645d'
# The recipe's switches and the macro each gives the reader's start-up part.
SWITCHES = {'TOY_COASTER2_FIT': 'KUI_NATIVE_COASTER2_FIT', 'TOY_LOW_KEEP_VBLANK': 'KUI_LOW_KEEP_VBLANK',
            'TOY_SPEED_DEVILS_FIT': 'KUI_NATIVE_SPEED_DEVILS_FIT', 'TOY_STUNT_GP': 'KUI_NATIVE_STUNT_GP',
            'TOY_LARGE_FIT': 'KUI_NATIVE_LARGE_FIT', 'TOY_DIRECT_TAIL': 'KUI_NATIVE_DIRECT_TAIL',
            'TOY_MEMORY_FIT_OWN_SIZE': 'KUI_GAME_MEMORY_FIT_OWN_SIZE'}
SOURCE = r'''
#define KUI_NATIVE_EXIT_RULES 1
#define KUI_NATIVE_EXIT_RULE_FORMS 1
#include "kui/game_memory_fit.h"
#include "kui/game_low_keep.h"
#include "kui/native_direct_tail.h"
#include <stdio.h>
static void list(const struct kui_game_vga_profile *p,size_t n) {
    for(size_t i=0;i<n;i++) {
        printf("list|%s|%s|%c|%u|%08x|",p[i].product,p[i].version,p[i].area,(unsigned)p[i].bytes,(unsigned)p[i].crc);
        for(size_t e=0;e<p[i].count;e++)
            printf("%x:%x:%x,",(unsigned)p[i].edits[e].offset,p[i].edits[e].expected,p[i].edits[e].replacement);
        printf("\n");
    }
}
int main(void) {
    list(kui_game_memory_fit_profiles,sizeof(kui_game_memory_fit_profiles)/sizeof(kui_game_memory_fit_profiles[0]));
    list(kui_game_low_keep_profiles,sizeof(kui_game_low_keep_profiles)/sizeof(kui_game_low_keep_profiles[0]));
    for(uint32_t n=4u;n<0x1000000u;n+=2u) {
        const struct kui_native_direct_tail *r=kui_native_direct_tail_size(n);
        if(r) {printf("tail|%u|",(unsigned)n);for(int i=0;i<32;i++)printf("%02x",r->whole[i]);printf("\n");}
    }
}
'''


def require(condition, message):
    if not condition:
        raise AssertionError(message)


def sha(text):
    return ''.join(re.findall(r'0x([0-9a-f]{2})\b', text))


def lists(macros):
    """What a reader with these macros holds: identities of the edit lists with their edits, and the six-byte rows."""
    with tempfile.TemporaryDirectory() as tmp:
        subprocess.run(['cc', '-std=c11', '-O1', '-w', *[f'-D{m}=1' for m in macros], '-Iinclude', '-x', 'c', '-',
                        'src/core/hash.c', 'src/core/data.c', '-o', f'{tmp}/lists'], input=SOURCE, text=True, cwd=ROOT,
                       check=True)
        out = subprocess.run([f'{tmp}/lists'], capture_output=True, text=True, check=True).stdout
    found = {line.rpartition('|')[0]: line.rpartition('|')[2] for line in out.splitlines()}
    require(len(found) == len(out.splitlines()), 'a program with two lists')
    return found


def main():
    p = argparse.ArgumentParser()
    p.add_argument('--module')
    p.add_argument('programs', nargs='*')
    a = p.parse_args()
    trials = (ROOT / 'src/apps/games_cdda_trials.inc').read_text()
    routes = [(m[1], m[2], m[3], int(m[4]), m[5], sha(m[6]), m[7]) for m in re.finditer(
        r'\{"([^"]+)","([^"]+)","([A-Z]+)",(\d+)u,0x([0-9a-f]{8})u,\s*\{([^}]*)\},&trial_(\w+)\}', trials)]
    require(len(routes) == trials.count('},&trial_'), 'a route this test does not read')
    ours = [r[:6] for r in routes if r[6] == 'rows']
    require(len(ours) == 9 and {r[:3]: r[5] for r in ours} == DISCS,
            f'the {len(ours)} rows of trial_rows are not the nine discs')
    # Razor Freestyle Scooter (US) is Freestyle Scooter (E)'s program, byte for
    # byte, and has its own reader; K-UI finds a route by the disc.
    twin = [r for r in routes if r[:3] == RAZOR_US]
    require(len(twin) == 1 and twin[0][6] == 'us' and (twin[0][3], twin[0][5]) in {(r[3], r[5]) for r in ours},
            "Razor Freestyle Scooter (US)'s route")
    others = {(r[3], r[5]) for r in routes if r[6] != 'rows' and r[:3] != RAZOR_US}
    require(not others & {(r[3], r[5]) for r in ours} and LOL not in [r[5] for r in routes],
            'another route of these programs')
    # K-UI tells two programs with the same names apart by their size; only Ready 2 Rumble's two US pressings need it.
    require(len({r[:4] for r in routes}) == len(routes), 'a product, version, area and size with two routes')
    names = [r[:3] for r in routes]
    require({n for n in names if names.count(n) > 1} == {('T9704N', 'V1.000', 'U')}, 'two routes with the same names')

    recipe = dict(w.split('=') for w in (ROOT / 'docs/evidence/cdda-rows-build/recipes/rows').read_text().split())
    everyday = dict(w.split('=') for w in (ROOT / 'docs/evidence/cdda-run-fix/recipes/standard').read_text().split())
    require({k: v for k, v in recipe.items() if k not in everyday} == {k: '1' for k in SWITCHES} and
            all(recipe.get(k) == v for k, v in everyday.items()),
            'the recipe is not the everyday one and seven switches')
    before, after = lists([]), lists(SWITCHES.values())
    turned_on = {k for k, v in after.items() if before.get(k) != v}
    want = {'|'.join(('list', *r[:3], str(r[3]), r[4])) for r in ours if f'tail|{r[3]}' not in turned_on}
    want |= {f'tail|{r[3]}' for r in ours if f'tail|{r[3]}' in turned_on}
    require(turned_on == want and len(want) == 9, f'the lists are {sorted(turned_on)}, the routes {sorted(want)}')
    for r in ours:
        require(f'tail|{r[3]}' not in after or after[f'tail|{r[3]}'] == r[5], f'{r[0]}: the six-byte row')

    records = {(int(m[1]), m[2], sha(m[4])): m[3] for m in re.finditer(
        r'\{(\d+)u,0x([0-9a-f]{8})u,NATIVE_LARGE_(\w+),\s*\{([^}]*)\}',
        (ROOT / 'src/apps/games_native_large_rows.inc').read_text())}
    have = {r[0]: records[r[3:6]] for r in ours if r[3:6] in records}
    require(have == {'T22904D 50': 'M', 'T40701D-50': 'TAIL', 'T12503N': 'TAIL'}, f'the reviewed records: {have}')

    reader = re.search(r'trial_rows=\{\s*"([^"]+)","([0-9a-f]{12})",(\d+)u,0x([0-9a-f]{8})u\}', trials)
    require(reader and reader[1] == PATH and trials.count(PATH) == 1, 'trial_rows')
    if a.module:
        data = Path(a.module).read_bytes()
        crc = struct.unpack_from('<I', data, 32)[0]
        require((data[40:52].decode(), len(data) - 64, crc) == (reader[2], int(reader[3]), int(reader[4], 16)) and
                zlib.crc32(data[64:]) == crc, 'trial_rows is not this module')
        # The words K-UI reads: KUIXRL01 bit 19 (the six bytes), KUIXRL02 bit 2 (the raised pools).
        require(data[64 + 0x150:64 + 0x15c] == b'KUIXRL01\1\0\0\0' and data[64 + 0x15c + 2] & 8 and
                data[64 + 0xf0:64 + 0x100] == b'KUIXRL02\1\0\0\0\4\0\0\0', 'the words that the records ask for')
    for path in a.programs:
        data, ip = Path(path).read_bytes(), (Path(path).parent / 'IP.BIN').read_bytes()
        row = tuple(ip[x:y].decode().strip() for x, y in ((64, 74), (74, 80), (48, 56)))
        row += (len(data), '%08x' % zlib.crc32(data), hashlib.sha256(data).hexdigest())
        require(row in ours, f'{path}: no row')
    print(f'PASS trial_rows {reader[2]}: nine rows, the programs of the reader\'s lists'
          + ('; it is this module' if a.module else '') + (f'; {len(a.programs)} programs match' if a.programs else ''))


if __name__ == '__main__':
    main()
