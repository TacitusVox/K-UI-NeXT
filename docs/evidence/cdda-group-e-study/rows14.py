# SPDX-License-Identifier: GPL-3.0-only
# Group E study: the F-1 row each program would need, from the start-up model's first call (model-base.jsonl) and
# ge_gates' heap (gates JSONL): the slot words that hold the initializer, every PC-relative load of a slot, the
# load that feeds the model's call (JSR @Rn at PR-4), the call's form (plain: the load 2 to 16 bytes before it),
# whether the pool begins inside the file (a zero tail: the bytes from the pool's start to the file's end are zero
# but for the last word), and the row's fields: size and SHA-256 of the executable (the prefix for a zero tail),
# load, call, pool. Addresses, counts and digests only; no program bytes.
# usage: B2_CORPUS=... python3 -I run: rows14.py GATES.jsonl OUT.jsonl ID...
import hashlib, json, os, struct, sys
H = os.path.dirname(os.path.abspath(__file__)); EV = os.path.dirname(H)
sys.path.insert(0, os.path.join(EV, 'cdda-b2-study-2026-12-05')); import corpus
LOAD = 0x8c010000
def phys(a): return a & 0x1fffffff
gates = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
model = {}
for l in open(os.path.join(EV, 'cdda-f1-study-2026-12-11', 'model-base.jsonl')):
    r = json.loads(l)
    if r.get('hits'): model[r['id']] = r['hits'][0]
c = corpus.load(); want = sys.argv[3:]
with open(sys.argv[2], 'w') as f:
    for i in sorted(c):
        if i.split('-')[0] not in want: continue
        g = gates[i]; m = model.get(i); p = open(c[i]['path'], 'rb').read(); n = len(p)
        row = dict(id=i, file_bytes=n, model=m is not None)
        init = int(g['initializer'], 16) if 'initializer' in g else None
        if init is None or m is None:
            row['note'] = 'no single initializer' if init is None else 'the model did not reach the call'
            f.write(json.dumps(row, sort_keys=True) + '\n'); continue
        slots = [LOAD + a for a in range(0, n - 3, 4) if phys(struct.unpack_from('<I', p, a)[0]) == phys(init)]
        loads = []
        for a in range(0, n - 1, 2):
            op = struct.unpack_from('<H', p, a)[0]
            if (op & 0xf000) != 0xd000: continue
            lit = ((LOAD + a + 4) & ~3) + 4 * (op & 255)
            if lit in slots: loads.append((LOAD + a, (op >> 8) & 15))
        pr = int(m['pr'], 16); call = pr - 4; at = call - LOAD
        jsr = struct.unpack_from('<H', p, at)[0] if 0 <= at < n - 1 else None
        reg = (jsr >> 8) & 15 if jsr is not None and (jsr & 0xf0ff) == 0x400b else None
        feed = [l for l, r in loads if r == reg and 2 <= call - l <= 16]
        begin, size = int(m['r4'], 16), int(m['r5'], 16)
        prefix = phys(begin) - phys(LOAD)
        tail = 0 < prefix < n
        zero = tail and not any(p[prefix:n - 4])
        exe = prefix if tail else n
        row.update(initializer='%08x' % init, slots=['%08x' % s for s in slots], slot_loads=['%08x' % l for l, _ in loads],
                   call='%08x' % call, call_is_jsr=reg is not None, call_reg=reg,
                   load='%08x' % feed[0] if len(feed) == 1 else None, plain=len(feed) == 1,
                   begin='%08x' % begin, pool_bytes='%08x' % size, pool_end='%08x' % (begin + size), sp=m['sp'],
                   pool_in_file=tail, zero_tail=zero, tail_bytes=(n - prefix) if tail else 0,
                   row_bytes=exe, row_sha256=hashlib.sha256(p[:exe]).hexdigest(), whole=n if tail else 0)
        f.write(json.dumps(row, sort_keys=True) + '\n')
