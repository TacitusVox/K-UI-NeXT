#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""K-UI's choice of a game's own CD music reader (cdda_trial_find, src/apps/games_cdda_trials.inc), row by row.

- every row of the table is found for its product, version and area, with its own program size;
- with another size, or none, the disc still finds its first row, so the launcher can refuse the copy for its size;
- one changed letter in the product, version or area finds nothing;
- the same names stand twice only for the pairs of pressings listed here, each with two sizes."""
import re
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ROW = re.compile(r'\{"([^"]+)","([^"]+)","([A-Z]+)",(\d+)u,0x([0-9a-f]{8})u,\s*\{[^}]*\},&(trial_\w+)\}')
# Product, version and area that two rows share: the program's size tells them apart.
PAIRS = [("T9704N", "V1.000", "U")]                         # Ready 2 Rumble Boxing (US)
SOURCE = r'''
#include "kui/game_metadata.h"
#include "kui/runtime.h"
#include <assert.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "src/apps/games_cdda_trials.inc"
static const struct {const char *product,*version,*region;uint32_t bytes,crc,first;const struct cdda_trial_reader *reader;} rows[]={
%s};
static const struct cdda_trial *find(const char *product,const char *version,const char *region,uint32_t bytes) {
    static struct kui_game_metadata m;memset(&m,0,sizeof(m));
    snprintf(m.product,sizeof(m.product),"%%s",product);snprintf(m.version,sizeof(m.version),"%%s",version);
    snprintf(m.region,sizeof(m.region),"%%s",region);m.boot_bytes=bytes;return cdda_trial_find(&m);
}
int main(void) {
    for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);++i) {
        const struct cdda_trial *t=find(rows[i].product,rows[i].version,rows[i].region,rows[i].bytes);
        assert(t && t->bytes==rows[i].bytes && t->crc==rows[i].crc && t->reader==rows[i].reader);
        const uint32_t others[]={0u,rows[i].bytes-1u,rows[i].bytes+1u};
        for(unsigned j=0;j<3u;++j) {
            t=find(rows[i].product,rows[i].version,rows[i].region,others[j]);
            assert(t && t->bytes==rows[i].first && t->bytes!=others[j]);
        }
        char name[3][12];
        for(unsigned field=0;field<3u;++field) {
            snprintf(name[0],sizeof(name[0]),"%%s",rows[i].product);snprintf(name[1],sizeof(name[1]),"%%s",rows[i].version);
            snprintf(name[2],sizeof(name[2]),"%%s",rows[i].region);name[field][0]='x';
            assert(!find(name[0],name[1],name[2],rows[i].bytes));
        }
    }
    (void)cdda_trial_problem;(void)cdda_trial_runs_build;return 0;
}
'''


def main():
    trials = (ROOT / 'src/apps/games_cdda_trials.inc').read_text()
    rows = ROW.findall(trials)
    assert len(rows) == trials.count('},&trial_') >= 74, len(rows)
    names = [r[:3] for r in rows]
    twice = sorted({n for n in names if names.count(n) > 1})
    assert twice == sorted(PAIRS), twice
    assert all(len({r[3] for r in rows if r[:3] == n}) == names.count(n) for n in twice), 'two pressings of one size'
    switches = sorted(set(re.findall(r'#if (?:!\()?defined\((KUI_NATIVE_\w+)\)', trials)))
    table = ''.join(f'    {{"{p}","{v}","{a}",{b}u,0x{c}u,{rows[names.index((p, v, a))][3]}u,&{t}}},\n' for p, v, a, b, c, t in rows)
    with tempfile.TemporaryDirectory(prefix='kui-trial-lookup-') as folder:
        binary = Path(folder) / 'lookup'
        subprocess.run(['cc', '-std=c11', '-Wall', '-Wextra', '-Werror', '-fsanitize=address,undefined', '-I.', '-Iinclude',
                        '-I.deps/fatfs/source', *[f'-D{switch}=1' for switch in switches], '-x', 'c', '-', '-o', binary],
                       input=SOURCE % table, text=True, cwd=ROOT, check=True)
        subprocess.run([binary], check=True)
    print(f'PASS {len(rows)} rows, {len(twice)} pairs with the same names: each found by its names, and a pair by the size too')


if __name__ == '__main__':
    main()
