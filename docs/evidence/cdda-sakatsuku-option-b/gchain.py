# Option B study (docs/cdda-sakatsuku-option-b.md): Sakatsuku's start-up up to its heap call, the
# part gdescent.py takes as given. For each function on the path (crt0's body at 8C017120, the main
# loop at 8C159C94, the set-up at 8C15FFCC, the step at 8C159DA0) it lists the calls made from its
# start up to the next function on the path, each with the target loaded for it; and crt0's two
# section tables (their words are addresses). Prints addresses only, never the game's code.
# usage: python3 -I gchain.py GAME.dis GAME.bin
import re, struct, sys
dis, prog = sys.argv[1], open(sys.argv[2], 'rb').read()
insn = {}
rx = re.compile(r'^\s*([0-9a-f]{8}):\s+(?:[0-9a-f]{2} )+\s*\t(\S+)\s*([^!]*?)\s*(?:!\s*(\S+).*)?$')
for line in open(dis):
    m = rx.match(line)
    if m:
        insn[int(m.group(1), 16)] = (m.group(2), m.group(3).strip(), m.group(4))
def calls(lo, until, limit=0x200):
    out, a = [], lo
    while a < lo + limit:
        mn, ops, com = insn.get(a, ('', '', None))
        tgt = None
        if mn == 'bsr':
            tgt = ops.split()[0]
        elif mn in ('jsr', 'jmp'):
            reg, b = ops.lstrip('@'), a - 2
            for _ in range(60):
                m2, o2, c2 = insn.get(b, ('', '', None))
                if o2.endswith(',' + reg):
                    tgt = c2 if m2 == 'mov.l' and c2 else 'set by %s at %08x' % (m2, b)
                    break
                b -= 2
        if tgt is not None:
            out.append('%s at %08x -> %s' % (mn, a, tgt))
            if tgt.lstrip('0x').lower() == ('%08x' % until).lstrip('0'):
                break
        if mn == 'rts':
            out.append('rts at %08x' % a)
            break
        a += 2
    return out
word = lambda a: struct.unpack_from('<I', prog, a - 0x8c010000)[0]
print('crt0 entry 8C010000:', '; '.join(calls(0x8c010000, 0x8c017120, 0x40)))
print('crt0 body 8C017120:', '; '.join(calls(0x8c017120, 0x8c01b5fa, 0x30)))
print('crt0 stub 8C017150:', '; '.join(calls(0x8c017150, 0x8c01b5a2, 0x8)))
for at, nxt in ((0x8c159c94, 0x8c15ffcc), (0x8c15ffcc, 0x8c159da0), (0x8c159da0, 0x8c01e944)):
    print('%08X up to %08X:' % (at, nxt), '; '.join(calls(at, nxt)))
for lo, hi in ((0x8c016b68, 0x8c016b90), (0x8c10dbec, 0x8c10dc14)):
    print('crt0 table %08X:' % lo, ' '.join('%08x' % word(a) for a in range(lo, hi, 4)))
