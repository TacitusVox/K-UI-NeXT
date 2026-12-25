#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds round 3, check 10 (docs/cdda-f1-later-round-3-spec.md 5): one writer of the record. A source check
on TREE (the build's commit):
- every reference in src/ and include/ to the region's first eight words (the region's field vector100) and to the
  late record's words, listed with whether it stores;
- the stores: the stage's waiting route (kui_native_sdk_sci_late_wait, the record once, before the cookie) and the
  front page's state word (late_state); retail_async.c's vector100 stores only under !KUI_NATIVE_SDK_SCI_ROUTE (the
  CD music reader's low reader is built with the route: its build log names -DKUI_NATIVE_SDK_SCI_ROUTE=1 for it; the
  legacy low reader in the same file is built without it, and the dual stage loads it only for a reader without the
  SDK, for which it binds no route, so its stores never meet the waiting record in one launch); the
  standalone reader's reads only, and the stage's #error refuses it beside the flag;
- the flag: TOY_LATE_ROUTE=1 / -DKUI_NATIVE_LATE_ROUTE=1 in no other recipe than this round's build.sh and the
  toy suite's TOY_LATE_ROUTE block (K-UI's Makefile.dc objects are K-UI's, not a reader's).
usage: check10.py TREE READER_BUILD_LOG"""
import pathlib, re, sys

tree = pathlib.Path(sys.argv[1]); log = open(sys.argv[2]).read()
fail = []
print('references to the region\'s first eight words (vector100) and the late record\'s words:')
for path in sorted(list(tree.glob('src/**/*.[chS]')) + list(tree.glob('src/**/*.inc')) + list(tree.glob('include/**/*.h'))):
    for no, line in enumerate(path.read_text(errors='replace').splitlines(), 1):
        if 'vector100' in line or re.search(r'late_state|late\[KUI_NATIVE_SDK_SCI_LATE_|record\[KUI_NATIVE_SDK_SCI_LATE_', line):
            store = bool(re.search(r'(vector100|late_state|late\[[A-Z_]+\]|record\[[A-Z_]+\])\s*(\[[^]]*\])?\s*(\||&)?=[^=]', line)
                         or re.search(r'copy_words\(R\.vector100', line) or re.search(r'memcpy\([^,]*vector100', line))
            print('  %s:%d %s %s' % (path.relative_to(tree), no, 'STORE' if store else 'read ', line.strip()[:110]))
            if store:
                rel = str(path.relative_to(tree))
                ok = (rel == 'include/kui/native_sdk_sci_late.h' and 'record[' in line) or \
                     (rel == 'src/loader/toy_wire_stream.c' and 'late_state' in line) or \
                     rel == 'src/loader/retail_async.c' or rel == 'src/loader/toy_pilot_sci.c'
                if not ok: fail.append('%s:%d' % (rel, no))
# retail_async.c's stores sit under #if !KUI_NATIVE_SDK_SCI_ROUTE; toy_pilot_sci.c's vector100 is its own struct.
ra = (tree / 'src/loader/retail_async.c').read_text()
i = ra.index('copy_words(R.vector100')
guard = ra.rfind('#if', 0, i)
print('retail_async.c: the vector100 stores sit under', ra[guard:ra.index('\n', guard)])
if ra[guard:ra.index('\n', guard)] != '#if !KUI_NATIVE_SDK_SCI_ROUTE': fail.append('retail_async.c guard')
pilot = (tree / 'src/loader/toy_pilot_sci.c').read_text()
if 'kui_toy_pilot_sci_vectors.vector100' not in pilot: fail.append('toy_pilot_sci.c')
print('toy_pilot_sci.c: its vector100 is its own vector table (kui_toy_pilot_sci_vectors), not the region')
lines = [l for l in log.splitlines() if re.search(r' -c src/loader/retail_async\.c ', l)]
print('the reader build\'s compile lines for retail_async.c:', len(lines), 'with -DKUI_NATIVE_SDK_SCI_ROUTE=1:',
      sum('-DKUI_NATIVE_SDK_SCI_ROUTE=1' in l for l in lines), 'with -DKUI_NATIVE_LATE_ROUTE=1:',
      sum('-DKUI_NATIVE_LATE_ROUTE=1' in l for l in lines))
# The reader file also carries the legacy low reader (resident-legacy, -DKUI_RETAIL_NATIVE_HYBRID=0), built without
# the route: its init writes the forwarding words into vector100. The dual stage loads it only for a reader that does
# not use the SDK, and for that reader it binds no route (native_dual_reader_bind returns first), so the waiting route
# and the front page's bind never run in the same launch as the legacy low reader's stores.
other = [l for l in lines if '-DKUI_NATIVE_SDK_SCI_ROUTE=1' not in l]
legacy = [l for l in other if '-DKUI_RETAIL_NATIVE_HYBRID=0' in l and re.search(r' -o \S*/legacy/src/loader/retail_async\.o', l)]
print('  without the route: %d, each the legacy low reader (-DKUI_RETAIL_NATIVE_HYBRID=0, legacy/retail_async.o): %s'
      % (len(other), 'yes' if len(legacy) == len(other) else 'NO'))
if not lines or len(lines) - len(other) < 1 or len(legacy) != len(other): fail.append('retail_async.c route switch')
st = (tree / 'src/loader/retail_stage.c').read_text()
sel = re.search(r'if\(kui_native_reader_uses_sdk\(manifest\.reader\)\) \{\s*resident_blob=__retail_resident_sci_blob_start;'
                r'[^}]*\} else \{\s*resident_blob=__retail_resident_legacy_blob_start;', st)
ps = (tree / 'src/loader/vmu_native_passive_stage.inc').read_text()
bind = re.search(r'native_dual_reader_bind\([^{]*\{\s*if\(!kui_native_reader_uses_sdk\(manifest\.reader\)\)return;'
                 r'\s*native_loader_timeline_bind\([^;]*;\s*native_sdk_sci_route_bind\(payload\);', ps)
dual = [l for l in log.splitlines() if re.search(r' -o \S*stage_asm\.s\.original', l)]
print('the dual stage loads the legacy low reader only for a reader that does not use the SDK: %s; for that reader '
      'native_dual_reader_bind returns before the route bind (and so the wait and the front page): %s; the stage '
      'built with -DKUI_NATIVE_DUAL_READERS=1: %s' % ('yes' if sel else 'NO', 'yes' if bind else 'NO',
      'yes' if dual and all('-DKUI_NATIVE_DUAL_READERS=1' in l for l in dual) else 'NO'))
if not sel or not bind or not dual or not all('-DKUI_NATIVE_DUAL_READERS=1' in l for l in dual):
    fail.append('the legacy low reader apart from the route')
stage = (tree / 'src/loader/vmu_native_sdk_sci_route_stage.inc').read_text()
if 'The waiting route\'s record and the standalone reader\'s source record share the region\'s first words' not in stage:
    fail.append('the standalone #error')
print('the stage refuses the standalone reader beside the flag (#error): yes')
# The flag in recipes.
uses = []
for path in sorted(list(tree.glob('Makefile*')) + list(tree.glob('docs/evidence/**/*.sh'))):
    text = path.read_text(errors='replace')
    if 'TOY_LATE_ROUTE=1' in text or '-DKUI_NATIVE_LATE_ROUTE=1' in text:
        uses.append(str(path.relative_to(tree)))
print('files naming TOY_LATE_ROUTE=1 or -DKUI_NATIVE_LATE_ROUTE=1:', ', '.join(uses))
allowed = {'Makefile.dc', 'Makefile.vmu-native-toy-suite', 'docs/evidence/cdda-f1-later-round-3/build.sh',
           'docs/evidence/cdda-f1-later-round-3/step0/run.sh', 'docs/evidence/cdda-f1-later-round-3/step0/lock_425.sh'}
extra = [u for u in uses if u not in allowed and not u.startswith('docs/evidence/cdda-f1-later-round-3')]
if extra: fail.append('the flag in ' + ', '.join(extra))
print('FAIL ' + '; '.join(fail) if fail else
      'PASS one writer of the record: the stage\'s waiting route (the record, once) and the front page\'s state word; '
      'no other reader recipe sets the flag')
sys.exit(1 if fail else 0)
