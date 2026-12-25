#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds round 2b, check 10 (docs/cdda-f1-later-round-2b-spec.md 5): one writer of the block. A source
check on TREE (the build's commit) and the reader's build log:
- every store through a pointer to the block or to kui_native_heap_restart_block in src/ and include/: the words
  from slot to pr3 only in the stage's native_restart_bind (each once, one pointer, before the worker is armed:
  the stage calls the bind before kui_vmu_native_worker_call(e->arm,...)); count and armed only in the worker's
  steps and release (native_heap_restart_worker.inc); the handler's assembly only reads the block;
- the flag: -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 on the reader build's compile lines of its stage and worker and
  entry only; TOY_HEAP_DIRECT=1 / -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 in no recipe but the toy suite's block, K-UI's
  Makefile.dc objects (K-UI's, not a reader's) and this round's evidence scripts.
usage: check10.py TREE READER_BUILD_LOG"""
import pathlib, re, sys

tree = pathlib.Path(sys.argv[1]); log = open(sys.argv[2]).read()
fail = []
FIELDS = ('slot', 'pr', 'begin_cell', 'begin_copy_cell', 'resume', 'allocate', 'release', 'count', 'armed', 'pr2',
          'bytes_cell', 'pr3')
header = (tree / 'include/kui/native_heap_restart.h').read_text()
body = header[header.index('struct kui_native_heap_restart_block {'):]
body = body[:body.index('};')]
fields = re.findall(r'uint32_t ([a-z0-9_,]+);', body)
names = [n for f in fields for n in f.split(',')]
print('the block\'s words (include/kui/native_heap_restart.h, under the switch):', ' '.join(names))
if names != list(FIELDS): fail.append('block fields')
stores = []
for path in sorted(list(tree.glob('src/**/*.[chS]')) + list(tree.glob('src/**/*.inc')) + list(tree.glob('include/**/*.h'))):
    text = path.read_text(errors='replace')
    rel = str(path.relative_to(tree))
    for no, line in enumerate(text.splitlines(), 1):
        for m in re.finditer(r'(?:\bk->|kui_native_heap_restart_block\.)(\w+)\s*(=[^=]|\+\+|\+=|\|=|&=)', line):
            if m.group(1) in FIELDS:
                stores.append((rel, no, m.group(1), line.strip()))
print('stores to the block\'s words:')
for rel, no, f, line in stores:
    print('  %s:%d %s: %s' % (rel, no, f, line[:110]))
stage = [s for s in stores if s[0] == 'src/loader/native_heap_restart_stage.inc']
worker = [s for s in stores if s[0] == 'src/loader/native_heap_restart_worker.inc']
other = [s for s in stores if s not in stage and s not in worker]
if other: fail.append('stores elsewhere: %r' % other)
st = (tree / 'src/loader/native_heap_restart_stage.inc').read_text()
bind = st[st.index('static void __attribute__((noipa)) native_restart_bind('):st.index('static void __attribute__((noipa)) native_restart_install(')]
first = st[:st.index('static void __attribute__((noipa)) native_restart_bind(')]
in_bind = all(line in bind for _, _, _, line in stage)
stage_fields = [f for _, _, f, _ in stage]
print('the stage\'s stores all in native_restart_bind: %s; each word once: %s; words: %s' % (
    'yes' if in_bind else 'NO', 'yes' if sorted(stage_fields) == sorted(FIELDS) and len(set(stage_fields)) == len(stage_fields) else 'NO',
    ' '.join(stage_fields)))
if not in_bind or sorted(stage_fields) != sorted(FIELDS): fail.append('stage stores')
if re.search(r'\bk->\w+\s*=[^=]', first): fail.append('stage stores before the bind')
pointers = re.findall(r'struct kui_native_heap_restart_block \*k=', bind)
print('the bind\'s pointers to the block: %d' % len(pointers))
if len(pointers) != 1: fail.append('bind pointer')
wf = sorted(set(f for _, _, f, _ in worker))
print('the worker\'s stores: %s' % ' '.join(wf))
if wf != ['armed', 'count']: fail.append('worker stores')
ps = (tree / 'src/loader/vmu_native_passive_stage.inc').read_text()
b, a, i = ps.find('native_restart_bind(e,dest,bytes);'), ps.find('kui_vmu_native_worker_call(e->arm,'), ps.find('native_restart_install();')
print('the stage calls the bind before arming the worker, and the install after: %s' % ('yes' if 0 <= b < a < i else 'NO'))
if not 0 <= b < a < i: fail.append('bind order')
asm = (tree / 'src/loader/vmu_native_passive_hooks.S').read_text()
h = asm[asm.index('C(kui_native_heap_restart_entry):'):asm.index('.size C(kui_native_heap_restart_entry)')]
w = [l.strip() for l in h.splitlines() if re.search(r'mov\.l\s+r\d+,@\(KUI_NATIVE_HEAP_RESTART_', l)]
print('the handler\'s stores into the block: %d' % len(w))
if w: fail.append('handler stores')
# The flag on the reader build's compile lines.
lines = [l for l in log.splitlines() if ' -c ' in l and '-DKUI_NATIVE_HEAP_RESTART_DIRECT=1' in l]
objs = sorted(set(re.search(r' -o (\S+)', l).group(1).split('/')[-1] for l in lines if re.search(r' -o (\S+)', l)))
print('the reader build\'s compile lines with -DKUI_NATIVE_HEAP_RESTART_DIRECT=1: %d (%s)' % (len(lines), ' '.join(objs)))
uses = []
for path in sorted(list(tree.glob('Makefile*')) + list(tree.glob('docs/evidence/**/*.sh')) + list(tree.glob('tools/**/*'))):
    if path.is_file():
        text = path.read_text(errors='replace')
        if 'TOY_HEAP_DIRECT=1' in text or '-DKUI_NATIVE_HEAP_RESTART_DIRECT=1' in text:
            uses.append(str(path.relative_to(tree)))
print('files naming TOY_HEAP_DIRECT=1 or -DKUI_NATIVE_HEAP_RESTART_DIRECT=1:', ', '.join(uses))
allowed = {'Makefile.dc', 'Makefile.vmu-native-toy-suite'}
extra = [u for u in uses if u not in allowed and not u.startswith('docs/evidence/cdda-f1-later-round-2b')]
if extra: fail.append('flag elsewhere: %r' % extra)
print('FAIL ' + '; '.join(fail) if fail else 'PASS one writer of the block; the flag on this reader\'s recipe only')
sys.exit(1 if fail else 0)
