#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""S5 spec (prototype): execute the two linked heap-call scopes with the standalone SDK scope's model
(tests/test_native_stage_discovery_scope.py Scope, as tests/test_native_standalone_sdk_cache.py uses it),
changed only where S5 changes the scope: admitted CCR 0 (not 0x100), restore 0x808 (not 0x908), the
discovery's 44-byte object. The model also tracks cache contents: a leaf run with OCE or ICE set leaves
lines; only a CCR write with OCI (0x008) / ICI (0x800) clears them; at the end no line may survive, because the
game's own later enable (0x105) carries no invalidate. Mutations, including every wrong exit CCR, must fail.
usage: python3 scope_model.py REPO STAGE_ELF"""
import struct, sys
from pathlib import Path
R = Path(sys.argv[1]); sys.path[:0] = [str(R / 'tools'), str(R / 'tests')]
import test_native_stage_discovery_scope as model
from check_vmu_native_worker_gateway import read_elf, symbol_bytes, MASK
RAM, END, LOAD, CCR = model.RAM, model.END, model.LOAD, model.CCR
ON, OFF = 0x909, 0x808

class S5Scope(model.Scope):
    entry = leaf = None; out = 16
    def __init__(self, stage, **kw):
        prev = model.WRAPPER, model.LEAF, model.private_outputs
        model.WRAPPER, model.LEAF, model.private_outputs = self.entry, self.leaf, lambda _: {}
        try: super().__init__(stage, **kw)
        finally: model.WRAPPER, model.LEAF, model.private_outputs = prev
        md, mask, ccr, mmu = kw.get('md', True), kw.get('mask', 15), kw.get('ccr', 0x100), kw.get('mmu', 0)
        source, size, load = kw.get('source', LOAD), kw.get('size', 1848288), kw.get('load', LOAD)
        output, stack = kw.get('output', 0x8cfe0000), kw.get('stack', model.STACK)
        o = self.out
        self.cached = (md and mask == 15 and ccr == 0 and not mmu & 1 and source == load == LOAD and
                       0 < size <= END - source and RAM <= output <= END - o and not output & 3 and
                       (output + o <= source or output >= source + size) and
                       RAM + 65548 <= stack <= END and not stack & 3)
        self.oc_lines = self.ic_lines = False; self.raw = []
    def write(self, address, value):
        if address == CCR:
            assert self.base + 0x20000000 <= self.pc < self.base + 0x20000000 + len(self.blob), 'CCR written outside P2'
            assert self.cached and not self.wait and len(self.ccr_writes) < 2
            self.raw.append(value)
            if value & 8: self.oc_lines = False
            if value & 0x800: self.ic_lines = False
            assert value == (OFF if self.ccr_writes else ON), 'unexpected cache profile %x' % value
            if self.ccr_writes: assert self.purged and not self.dirty, 'cache disabled before publication'
            self.ccr_writes.append(value); self.events.append(('ccr', value))
            self.ccr, self.wait = value & ~0x808, 8
            return
        assert not address & 3 and self.start_sp - 12 <= address < self.start_sp
        self.mem[address] = value & MASK
        if self.ccr & 1: self.dirty.add(address)
    def api(self, target):
        assert target in self.targets and not self.wait and not self.calls and self.r[4:8] == self.args
        assert self.r[15] == self.start_sp - 12
        assert self.ccr == (0x101 if self.cached else self.owner_ccr)
        assert self.ccr_writes == ([ON] if self.cached else [])
        # Lines the scope's own enable lets the leaf leave (an unadmitted profile is the game's own state).
        if self.ccr_writes and self.ccr & 1: self.oc_lines = True
        if self.ccr_writes and self.ccr & 0x100: self.ic_lines = True
        self.calls.append('discovery'); self.events.append(('discovery', self.result))
        ret = self.pr
        for index in (*range(1, 33), 16384):
            a = (self.r[15] - 4 * index) & MASK; self.mem[a] = (0x13579bdf + 7 * index) & MASK
            if self.ccr & 1: self.dirty.add(a)
        if not self.args[3] & 3:
            for off in range(0, self.out, 4):
                if self.result != 1 and off & 4: continue
                self.leaf_write(self.args[3] + off, 0x92345678 + off + self.detail)
        for i in range(8): self.r[i] = (0x913579bd + i * 0x13579bd) & MASK
        self.r[0] = self.result; self.mach, self.macl = 0xbad0c0de, 0xc001d00d
        self.sr ^= 1; self.pr ^= 0x2468ace0; self.pc = ret
    def check(self):
        registers, pr, sr, fpscr, fr, gbr = self.before
        assert self.r[8:] == registers[8:] and self.pr == pr and self.r[0] == self.result
        assert self.sr & ~1 == sr & ~1 and self.gbr == gbr and (self.fpscr, self.fr) == (fpscr, fr)
        assert self.calls == ['discovery'] and self.ccr == self.owner_ccr and not self.wait
        assert self.ccr_writes == ([ON, OFF] if self.cached else [])
        assert self.purged == self.cached
        assert not self.oc_lines and not self.ic_lines, 'a cache line survives into the game'
        assert all(self.read(a) == v for a, v in self.expected_output.items())
        assert self.events == ([('ccr', ON), ('discovery', self.result), ('publish', 524288), ('ccr', OFF)]
                               if self.cached else [('discovery', self.result)])

def configs():
    out = []
    for c in model.configurations():
        if 'ccr' not in c: c = dict(c, ccr=0)
        out.append(c)
    out += [dict(ccr=v) for v in (0x100, 0x105, 0x121, 0x125, 0x929, 0x800, 0x808, 0x008, 0x001, 0x101)]
    return out

stage = read_elf(sys.argv[2])
for entry, leaf, out in (('_kui_native_heap_cached_route_discover', '_kui_native_heap_route_discover_leaf', 44),
                         ('_kui_native_heap_cached_sdk_family', '_kui_native_sdk_sci_family_find', 16)):
    K = type('K', (S5Scope,), dict(entry=entry, leaf=leaf, out=out))
    cfgs = configs(); cfgs += [dict(ccr=0, output=p) for p in (LOAD - out, LOAD - out + 4, END - out, END - out + 4)]
    cases = cached = 0
    for seed in (0, 7, 97):
        for c in cfgs:
            for result in (0, 1, MASK):
                s = K(stage, seed=seed, result=result, **c); s.run(); s.check(); cases += 1; cached += s.cached
    _, body, _ = symbol_bytes(stage, entry, 2)
    muts = {}
    for at in (8, 16, 24, 34, 40, 84, 104, 116, 140, 182, 194):
        b = bytearray(body); struct.pack_into('<H', b, at, 9); muts['nop@%d' % at] = bytes(b)
    lit = lambda v: body.index(struct.pack('<I', v), 224)
    for name, needle, value in (('exit CCR 0x000', OFF, 0), ('exit CCR 0x800 (no OCI)', OFF, 0x800),
                                ('exit CCR 0x008 (no ICI)', OFF, 0x008), ('exit CCR 0x908 (IC left on)', OFF, 0x908),
                                ('exit CCR 0x105 (game profile)', OFF, 0x105), ('enable 0x009 (operand only)', ON, 0x009),
                                ('enable 0x901 (no OCI)', ON, 0x901), ('leaf in P2', stage[4][leaf][0], stage[4][leaf][0] + 0x20000000)):
        b = bytearray(body); struct.pack_into('<I', b, lit(needle), value); muts[name] = bytes(b)
    b = bytearray(body); at = body.index(struct.pack('<I', 0), 224 + 12); struct.pack_into('<I', b, at, 0x100); muts['admit 0x100'] = bytes(b)
    at = body.index(model.PURGE_OPS); b = bytearray(body); b[at:at + 2] = struct.pack('<H', 9); muts['purge removed'] = bytes(b)
    rejected = []
    for name, changed in muts.items():
        try:
            for c in cfgs:
                s = K(stage, body=changed, **c); s.run(); s.check()
        except (AssertionError, KeyError, struct.error):
            rejected.append(name); continue
        print('  MUTATION ACCEPTED (unsafe):', name)
    print('%s: %d model cases (%d engaged the cache: CCR 0 and every other guard held), %d of %d mutations rejected: %s'
          % (entry, cases, cached, len(rejected), len(muts), ', '.join(rejected)))
