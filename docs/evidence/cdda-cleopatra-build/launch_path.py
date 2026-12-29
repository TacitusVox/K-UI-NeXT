#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Writes check 3's two generated sources (docs/cdda-cleopatra-study.md 4.5) for launch_path.sh.
- coherence_host.inc: the stage's own look at the lock gate, up to native_sdk_coherence_after_image_proof, with its
  reads of the game's RAM through host_map(): ../cdda-f1-study-2026-12-11/proto/make_coherence_host.py for this source.
- stage_check.c: ../cdda-f1-later-round-1-step0/stage_check.c with the pd 2.02 submit window the stage compares.
usage: launch_path.py REPO OUTDIR"""
import re
import sys
from pathlib import Path
repo, out = map(Path, sys.argv[1:3])
lines = (repo / 'src/loader/vmu_native_sdk_coherence_stage.inc').read_text().split('\n')
end = next(i for i, line in enumerate(lines) if 'native_sdk_coherence_cached_admit' in line)
while not lines[end - 1].startswith('}'):
    end -= 1
text = '\n'.join(lines[:end]) + '\n'
text, reads = re.subn(r'\(uintptr_t\)(?=[(\w])', '(uintptr_t)host_map', text)
text = re.sub(r'host_map(\w+)', r'host_map(\1)', text)
assert reads == text.count('(uintptr_t)') and 'native_sdk_coherence_after_image_proof' in text and '#if' in text
(out / 'coherence_host.inc').write_text(text)
print(f'{reads} reads of the game go through the file')
source = (repo / 'docs/evidence/cdda-f1-later-round-1-step0/stage_check.c').read_text()
stage = (repo / 'src/loader/vmu_native_passive_stage.inc').read_text()
window = re.search(r'pd202\[6\]=\{([^}]*)\}', stage)[1]
assert 'w[0x76u/2u]!=0x10f4u' in stage and 'native_driver.submit+0x8eu)!=native_driver.manager_cell' in stage
old = '            bool submit;\n            if('
assert source.count(old) == 1
source = source.replace(old, f'''            bool submit;
            if(kui_vmu_native_pd202(r->driver.family)) {{
                static const uint16_t pd202[6]={{{window}}};
                const uint8_t *w=LIVE(r->driver.submit);uint32_t cell;memcpy(&cell,w+0x8eu,4u);
                submit=!memcmp(w,pd202,sizeof(pd202)) && h16(w+0x76u)==0x10f4u && cell==r->driver.manager_cell;
            }} else if(''')
(out / 'stage_check.c').write_text(source)
