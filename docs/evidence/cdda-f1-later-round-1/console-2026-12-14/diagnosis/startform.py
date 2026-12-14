# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1, console result of 14 December 2026 (Vigilante 8's stop): for each program with a lock
# normalizer (normscan.py's output on standard input), where its normalizer stands:
#   - "v8_startup": the store is 0x22 bytes into a routine that saves R8 to R14 and PR (in that order) and then
#     calls through R1 with ADD #32,R4 in the delay slot within 0x100 bytes: Vigilante 8's start-up form. The
#     heap call's offset into the routine is printed;
#   - "reviewed_startup": the store is 0x26 bytes into a routine that saves R14 to R9 and PR, the form
#     K-UI's driver family 3 (early P2) start-up proof takes (vmu_native_discovery.c, startup_p2);
#   - "other": neither.
# Reads the programs in place; prints ids, forms and offsets only.
# usage: python3 -I startform.py PATHS426 < normalizers.jsonl  (PATHS426: one 1ST_READ.BIN path a line)
import sys, json, struct
LOAD = 0x8C010000
paths = {p.rstrip('\n').split('/')[-2]: p.rstrip('\n') for p in open(sys.argv[1])}
V8_PROLOGUE = [0x2f86, 0x2f96, 0x2fa6, 0x2fb6, 0x2fc6, 0x2fd6, 0x2fe6, 0x4f22]
REVIEWED_PROLOGUE = [0x2fe6, 0x2fd6, 0x2fc6, 0x2fb6, 0x2fa6, 0x2f96, 0x4f22]
def words(data, off, count):
    if off < 0 or off + 2 * count > len(data):
        return None
    return list(struct.unpack_from('<%dH' % count, data, off))
for line in sys.stdin:
    r = json.loads(line)
    stores = r.get('normalizer_stores') or []
    if not stores or r.get('family') not in (2, 3):
        continue
    data = open(paths[r['id']], 'rb').read()
    forms = []
    for s in stores:
        o = int(s, 16) - LOAD
        form = {'store': s, 'form': 'other'}
        if words(data, o - 0x22, 8) == V8_PROLOGUE:
            p = o - 0x22
            heap = None
            for k in range(p, min(p + 0x100, len(data) - 4), 2):
                if words(data, k, 2) == [0x410b, 0x7420]:
                    heap = k - p
                    break
            form = {'store': s, 'form': 'v8_startup', 'routine': '%08X' % (LOAD + p),
                    'heap_jsr_offset': None if heap is None else '0x%X' % heap}
        elif words(data, o - 0x26, 7) == REVIEWED_PROLOGUE:
            form = {'store': s, 'form': 'reviewed_startup', 'routine': '%08X' % (LOAD + o - 0x26)}
        forms.append(form)
    print(json.dumps({'id': r['id'], 'family': r['family'], 'forms': forms}))
