# SPDX-License-Identifier: GPL-3.0-only
# model_read.py SCRATCH: what model.sh's four runs say. Prints addresses, sizes, step counts and answers only.
import json, struct, sys
W = sys.argv[1]
def out(name): return json.load(open('%s/%s.out' % (W, name)))
def ram(name): return open('%s/%s' % (W, name), 'rb').read()
word = lambda m, a: struct.unpack_from('<I', m, (a & 0xffffff))[0]
j = out('calls')
for h, what in zip(j['hits'], ("the pool's start-up (R4 start, R5 size; the call's delay slot adds 20 to R4)", "the controllers' start-up (R5 = receive buffer)")):
    print('%s: at step %d, R4 %s, R5 %s, stack %s' % (what, h['steps'], h['r4'].upper(), h['r5'].upper(), h['sp'].upper()))
err = [json.loads(l) for l in open(W + '/calls.err') if l.startswith('{"hit"')]
print("  R6 = send buffer: %s" % err[1]['r6'].upper())
lists = {}
for name in ('original', 'row', 'lease'):
    j = out(name); m = ram(name + '.1'); h = j['hits'][-1]; at = int(h['r4'], 16)
    n = [word(m, at + 4 * i) for i in range(12)]; lists[name] = n
    print('%-8s first list at %08X, step %d, end "%s"; unknown operations %d; writes to the reader\'s low area %s' % (
        name, at, h['steps'], j['end'], j['unknown'], 'none' if h['reader_low_writes'] == ['ffffffff', '00000000'] else h['reader_low_writes']))
print('receive addresses in it: %s' % ' '.join('%08X' % lists['row'][i] for i in (1, 4, 7, 10)))
print('the 12 words: %s' % ('the same in all three' if lists['original'] == lists['row'] == lists['lease'] else 'DIFFERENT'))
for l in open(W + '/lease.err'):
    if l.startswith('{"lease_calls"'):
        a = json.loads(l)['lease_calls']; print("the reader's memory: %s (47000 bytes), the borrowed rest %s given back" % (a[1].upper(), a[0].upper()))
# the reader's allocation at the pool's start-up, for stage_proof
j = out('hook'); r0 = [json.loads(l)['r0'] for l in open(W + '/hook.err') if l.startswith('{"call"')]
print('at the pool\'s start-up: stack %s; the two allocations answer %s and %s; unknown operations %d' % (
    j['hits'][0]['sp'].upper(), r0[0].upper(), r0[1].upper(), j['unknown']))
open(W + '/hook.args', 'w').write('%s %s %s\n' % (r0[0], r0[1], j['hits'][0]['sp']))
# the room below the pool: only the send list may have been written
import random
size = 2290668; r = random.Random(1252); junk = bytes(r.randrange(1, 256) for _ in range(0xfe0000 - size))
m = ram('lease.1'); a, z = 0x8c010000 + size, 0x8c245440; got = m[a & 0xffffff:z & 0xffffff]
d = [a + i for i in range(len(got)) if got[i] != junk[i]]
print('from the file\'s end %08X to the pool %08X, bytes changed: %d, all in %08X..%08X' % (a, z, len(d), min(d), max(d)))
