# SPDX-License-Identifier: GPL-3.0-only
# Step 0: a copy of the K-UI make log with the round's two K-UI switches added to the objects Makefile.dc would
# give them (the spec's commits 2 and 3): KUI_NATIVE_HOOK_ENTRY_ROOT on GUI_ENTRY_ROOT_OBJECTS, KUI_NATIVE_CRT_ZERO_BSS
# on GUI_EXIT_RULE_OBJECTS. Only lines that compile those files change. usage: python3 -I make_log.py IN OUT [d13] [e2]
import re, sys
src, out, want = sys.argv[1], sys.argv[2], set(sys.argv[3:]) or {'d13', 'e2'}
entry = ['src/core/vmu_native_layout.c', 'src/core/vmu_native_resolution_cache.c', 'src/apps/games_retail.c',
         'src/core/vmu_native_heap.c']
exits = ['src/core/vmu_native_exit.c', 'src/core/vmu_native_resolution_cache.c', 'src/apps/games_retail.c',
         'src/core/vmu_native_patch.c', 'src/core/vmu_native_heap.c']
lines, changed = [], 0
for line in open(src):
    add = []
    for name, files, flag in (('d13', entry, '-DKUI_NATIVE_HOOK_ENTRY_ROOT=1'), ('e2', exits, '-DKUI_NATIVE_CRT_ZERO_BSS=1')):
        if name in want and any(re.search(' ' + re.escape(f) + '( |$)', line) for f in files):
            add.append(flag)
    if add:
        line = line.rstrip('\n') + ' ' + ' '.join(add) + '\n'; changed += 1
    lines.append(line)
open(out, 'w').write(''.join(lines))
print('lines changed', changed)
