#!/usr/bin/env python3
# Study helper (B2): the AUDIO64 library in each program, and who picks the sound ports.
# For every program: the library functions located through the error texts that name them, the
# clusters they form (the library's code), the functions and outside code that refer to the library's
# voice picker (amVoiceAllocate), to the AM calls that use it, and to acDigiOpen/acMidiOpen.
# Reads each program in place. Stores SDK function names, counts, offsets and hashes only.
# usage: B2_CORPUS=UNPACKED_DIR python3 -I am_census.py OUT_JSON
import sys, os, re, json, hashlib, bisect
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
import corpus as lib
LOAD = 0x8c010000
NAME = re.compile(rb'(?<![A-Za-z0-9_])(_?a[mc](?:Voice|Sound|Stream|Midi|Bank|Heap|File|Init|Util|Dsp|Digi|System|Dma|G2|Int|Cd|CD|Set|Transfer|Error|Cmd|Shutdown|Select)[A-Za-z0-9]*)')
WATCH = ('amVoiceAllocate', 'amVoiceFree', 'amSoundAllocateVoiceChannel', 'amSoundPlay', 'amSoundPlayRaw', 'amSoundFetchSample',
         'amStreamAllocateVoiceChannels', 'amStreamOpen', 'amStreamInit', 'amStreamStart', 'amMidiAllocateSequencePort',
         'amMidiAllocateSoundEffectPort', 'amMidiPlay', 'acDigiOpen', 'acDigiPlay', 'acMidiOpen', 'acMidiPlay', 'amInit', 'acSystemInit')
def census(path):
    b = open(path, 'rb').read()
    n4 = len(b) & ~3
    words = np.frombuffer(b[:n4], dtype='<u4').astype(np.int64)
    h = np.frombuffer(b[:len(b) & ~1], dtype='<u2')
    hv = h.astype(np.int64)
    idx = np.arange(len(h), dtype=np.int64) * 2
    ml = (hv & 0xf000) == 0xd000
    ml_pc = idx[ml]; ml_slot = ((ml_pc + 4) & ~3) + (hv[ml] & 0xff) * 4
    order = np.argsort(ml_slot, kind='stable'); ml_slot_s = ml_slot[order]; ml_pc_s = ml_pc[order]
    def loads_of(slot):
        a = np.searchsorted(ml_slot_s, slot, 'left'); z = np.searchsorted(ml_slot_s, slot, 'right')
        return [int(x) for x in ml_pc_s[a:z]]
    rts = idx[hv == 0x000b]
    def start_of(pc):
        k = np.searchsorted(rts, pc, 'left') - 1
        return int(rts[k]) + 4 if k >= 0 else None
    def end_of(pc):
        k = np.searchsorted(rts, pc, 'left')
        return int(rts[k]) + 4 if k < len(rts) else None
    bs = (hv & 0xf000) == 0xb000
    d = hv & 0xfff; d = np.where(d & 0x800, d - 0x1000, d)
    bsr_from = idx[bs]; bsr_to = (idx + 4 + d * 2)[bs]
    text_at = {}
    for m in re.finditer(rb'[\x20-\x7e]{6,}', b):
        for k in NAME.finditer(m.group()):
            text_at.setdefault(k.group(1).decode(), []).append(m.start() + k.start(1))
    funcs = {}
    for name, ats in text_at.items():
        uses = []
        for at in ats:
            lo = LOAD + max(0, at - 64); hi = LOAD + at
            w, = np.nonzero((words >= lo) & (words <= hi))
            for i in w:
                v = int(words[i])
                if b'\0' in b[v - LOAD:at]: continue
                uses += loads_of(int(i) * 4)
        if uses:
            uses.sort(); s = start_of(uses[0])
            if s is not None and uses[0] - s < 0x600:
                funcs[name] = [s, uses[0], uses[-1]]
    # A function that returns early has an rts before its first text. Such an rts is jumped over by a
    # branch earlier in the same function; an rts that ends another function is not.
    def branch_target(pc):
        v = int(hv[pc >> 1])
        if (v & 0xf000) == 0xa000:
            dd = v & 0xfff; dd = dd - 0x1000 if dd & 0x800 else dd
            return pc + 4 + dd * 2
        if (v & 0xf500) == 0x8900 and (v & 0xff00) in (0x8900, 0x8b00, 0x8d00, 0x8f00):
            dd = v & 0xff; dd = dd - 0x100 if dd & 0x80 else dd
            return pc + 4 + dd * 2
        return None
    for name, v in funcs.items():
        s0, first, last = v
        cur = s0
        for _ in range(6):
            r1 = cur - 4                                   # the rts just before the current guess
            if r1 < 4 or int(hv[r1 >> 1]) != 0x000b: break
            k = np.searchsorted(rts, r1, 'left') - 1
            prev = int(rts[k]) + 4 if k >= 0 else 0        # after the rts before that one
            if r1 - prev > 0x200: break
            over = False
            for pc in range(prev, r1, 2):
                t = branch_target(pc)
                if t is not None and r1 + 2 < t <= last + 0x100: over = True; break
            if not over: break
            cur = prev
        v[0] = cur
        v.append(s0)
    out = dict(bytes=len(b), names=sorted(text_at), located=len(funcs))
    # clusters of located functions: the library's code
    starts = sorted(set(v[0] for v in funcs.values()))
    clusters = []
    for s in starts:
        if clusters and s - clusters[-1][1] < 0x1800: clusters[-1][1] = s; clusters[-1][2] += 1
        else: clusters.append([s, s, 1])
    clusters = [(a, z + 0x800, n) for a, z, n in clusters if n >= 3]
    out['clusters'] = clusters
    by_start = sorted((v[0], k) for k, v in funcs.items())
    keys = [s for s, _ in by_start]
    def where(pc):
        for a, z, n in clusters:
            if a <= pc < z:
                k = bisect.bisect_right(keys, pc) - 1
                return 'lib:' + (by_start[k][1] if k >= 0 else '?')
        return 'game'
    def refs(name):
        if name not in funcs: return None
        s, first, last, guess = funcs[name]
        e = end_of(last) or last + 0x200
        w, = np.nonzero((words >= LOAD + s) & (words <= LOAD + first))
        sites = []
        for i in w:
            o = int(i) * 4
            if s <= o < e + 0x100: continue
            L = loads_of(o)
            for pc in L: sites.append((pc, int(words[i]) - LOAD, 'load'))
            if not L: sites.append((o, int(words[i]) - LOAD, 'word'))
        m = (bsr_to >= s) & (bsr_to <= first) & ((bsr_from < s) | (bsr_from >= e))
        sites += [(int(a), int(t), 'bsr') for a, t in zip(bsr_from[m], bsr_to[m])]
        res = dict(start=s, first_use=first, end=e, sites=[(pc, t, kind, where(pc)) for pc, t, kind in sorted(sites)][:64])
        res['game'] = sum(1 for x in res['sites'] if x[3] == 'game' and x[2] != 'word')
        res['lib'] = sorted(set(x[3][4:] for x in res['sites'] if x[3] != 'game'))
        res['words'] = sum(1 for x in res['sites'] if x[2] == 'word')
        return res
    for f in WATCH: out[f] = refs(f)
    if 'amVoiceAllocate' in funcs:
        s, first, last, guess = funcs['amVoiceAllocate']
        e = end_of(last)
        if e:
            body = np.frombuffer(b[s:e + ((e - s) & 1)], dtype='<u2').astype(np.int64).copy()
            keep = []
            k = 0
            # drop literal-pool long words (RAM pointers on 4-byte boundaries) and mask PC-relative displacements
            while k < len(body):
                at = s + k * 2
                if at % 4 == 0 and k + 1 < len(body):
                    v = int(body[k]) | (int(body[k + 1]) << 16)
                    if 0x8c000000 <= v < 0x8d000000: k += 2; continue
                x = int(body[k])
                if (x & 0xf000) in (0xd000, 0x9000): x &= 0xff00
                keep.append(x); k += 1
            out['picker_shape'] = hashlib.sha256(b''.join(int(x).to_bytes(2, 'little') for x in keep)).hexdigest()[:12]
            out['picker_bytes'] = e - s
    return out
def main():
    g = lib.load(); res = {}
    for i, x in g.items():
        r = census(x['path'])
        r.update(group=x['group'], drv=x['drv'], tracks=x['tracks'], title=x['title'], region=x['region'], product=x['product'])
        res[i] = r
    json.dump(res, open(sys.argv[1], 'w'), indent=1, sort_keys=True)
    print(len(res), 'programs')
if __name__ == '__main__':
    main()
