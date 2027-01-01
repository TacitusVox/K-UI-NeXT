# SPDX-License-Identifier: GPL-3.0-only
"""List and disassemble the places where a program loads a word that points
into the BIOS system area and then uses the register (virtual VMU reservation
study, 1 January 2027). Reads private programs in place; prints addresses and
instruction mnemonics only.
Usage: sites.py CORPUS_DIR SWEEP_JSON RANGE [--all] [--entries] [--native]"""
import json, sys, os, subprocess, tempfile, re
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import system_area_sweep as S
corpus, sweep_json, rng = sys.argv[1:4]
show_all = '--all' in sys.argv
entries = '--entries' in sys.argv
native_only = '--native' in sys.argv
lo, hi = {n: (a, b) for n, a, b in S.RANGES}[rng]
OBJDUMP = 'sh-elf-objdump'
def disasm(path, start, stop, base):
    out = subprocess.run([OBJDUMP, '-D', '-b', 'binary', '-m', 'sh4', '-EL', '--adjust-vma=0x%x' % base,
                          '--start-address=0x%x' % (base + start), '--stop-address=0x%x' % (base + stop), path],
                         capture_output=True, text=True).stdout
    rows = []
    for l in out.split('\n'):
        m = re.match(r'\s*([0-9a-f]+):\s+([0-9a-f]{2} [0-9a-f]{2})\s+(.*)$', l)
        if m: rows.append((int(m.group(1), 16), re.sub(r'\s+', ' ', m.group(3).split('!')[0]).strip()))
    return rows
progs = json.load(open(sweep_json))['programs']
index = json.load(open(os.path.join(corpus, 'index.json')))
seen = set()
for p in progs:
    r = p['ranges'][rng]
    vals = {v: d for v, d in r['values'].items() if d['loaded'] and (d['kind'] == 'entry') == entries and (show_all or d['uses'])}
    if native_only and p['windows_ce']: continue
    if not vals or p['sha256'] in seen: continue
    seen.add(p['sha256'])
    d = os.path.join(corpus, p['bundle'] + '__' + p['slug']) if os.path.isdir(os.path.join(corpus, p['bundle'] + '__' + p['slug'])) else None
    path = None
    for root, _, files in os.walk(corpus):
        if os.path.basename(root).endswith(p['slug']):
            for f in files:
                if f.endswith(p['boot'].replace('/', '__')) or f == p['boot']:
                    path = os.path.join(root, f)
            if path: break
    if not path:
        print('?? cannot find', p['slug'], p['boot']); continue
    data = open(path, 'rb').read()
    base = 0x8C010000 if not p['windows_ce'] else 0x8C010000
    n4 = len(data) // 4
    words = np.frombuffer(data[:n4 * 4], dtype='<u4')
    hws = np.frombuffer(data[:(len(data) // 2) * 2], dtype='<u2')
    prog = np.frombuffer(data, dtype=np.uint8)
    idx = np.nonzero((hws >> 12) == 0xD)[0]
    pcs = idx * 2
    tgt = ((pcs + 4) & ~3) + (hws[idx] & 0xFF).astype(np.int64) * 4
    print('== %s | %s | %s%s' % (p['title'], p['product'], p['boot'], ' | Windows CE' if p['windows_ce'] else ''))
    for v in sorted(vals):
        val = int(v, 16)
        offs = (np.nonzero(words == val)[0] * 4).tolist()
        for off in offs:
            for pc in pcs[tgt == off].tolist():
                rn = (int(hws[pc // 2]) >> 8) & 15
                uses = sorted(set(S.classify(prog, pc, rn, len(data))))
                if not uses and not show_all: continue
                rows = disasm(path, max(0, pc - 24), min(len(data), pc + 56), base)
                bad = sum(1 for a, t in rows if t.startswith('.word'))
                txt = ' ; '.join(('>>' if a == base + pc else '') + t for a, t in rows if a >= base + pc - 8 and a < base + pc + 36)
                print('  %s at %08X r%d uses=%s undefined=%d/%d\n      %s' % (v, base + pc, rn, ','.join(uses), bad, len(rows), txt[:420]))
