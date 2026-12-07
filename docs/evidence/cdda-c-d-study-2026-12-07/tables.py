#!/usr/bin/env python3
# C/D study tool: the result tables of this folder, from the harness outputs.
# usage: B2_CORPUS=UNPACKED_DIR python3 -I tables.py DT_JSON D1_JSON D2_JSON D5_JSON ALL_JSON
#   this folder's today.json (run_gates.py, gates built on today's source), why-layout.json and
#   other-gates.json (run_each.py over today's group D), why-tail.json (run_each.py over today's group C)
#   DT_JSON   run_gates.py with gates built on make_direct_tail.py's copy (the short-tail rule for group C)
#   D1..ALL   run_gates.py with gates built on make_layout_proto.py's copy, -DPROTO_D1, D2, D5, all three
# Writes today.txt, group-c.txt, group-d.txt and rules.txt: titles, counts, sizes, addresses and classes.
# Group C's classes read each program's last bytes in place (the guard word, whether the part inside the pool is
# zero); only the class is written, never the bytes.
import sys, os, json, struct, collections
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-b2-study-2026-12-05'))
sys.path.insert(0, HERE)
import corpus, tally
X = corpus.load()
T = json.load(open(os.path.join(HERE, 'today.json')))
WL = json.load(open(os.path.join(HERE, 'why-layout.json')))
OG = json.load(open(os.path.join(HERE, 'other-gates.json')))
WT = json.load(open(os.path.join(HERE, 'why-tail.json')))
DT, D1, D2, D5, ALL = (json.load(open(a)) for a in sys.argv[1:6])
RULES = (('D1', D1), ('D2', D2), ('D5', D5), ('all three', ALL))
LOAD = 0x8c010000
START, AFTER = 7704576, 4730880           # K-UI's memory for a whole program: at start-up, after some use
HEAP = {1: 'TAIL32', 3: 'DIRECT32'}
def grp(rows, i): return tally.today(rows[i]['gates'])
def name(i): r = T[i]; return '%-5s %-3s %-14s %s' % (r['tracks'], r['region'], r['product'][:14], r['title'][:40])
def order(ids): return sorted(ids, key=lambda i: (T[i]['title'], T[i]['region'], T[i]['product']))
def held(b): return 'held' if b <= AFTER else ('held at start-up only' if b <= START else 'too large: refused')
out = {}

# ---- today.txt
L = ['Today\'s CD music launch check on the host, all %d startup programs of the corpus (source 62b006ed).' % len(T),
     'gates.c runs the record path in its own order, then K-UI\'s pool rules (overlap, small, meets the stage).',
     'Group A here is an upper bound: the host does not run the whole-program memory check, the track map or the',
     'other routes K-UI takes before the CD music reader.', '']
today = collections.Counter(grp(T, i) for i in T)
L.append('Today: ' + ', '.join('%s %d' % kv for kv in sorted(today.items())))
L += ['', 'The plan\'s group of 4 December -> today:']
move = collections.Counter((T[i]['plan'], grp(T, i)) for i in T)
for (a, b), n in sorted(move.items()):
    L.append('  %s -> %s %3d' % (a, b, n))
for a, b in sorted(k for k in move if k[0] != k[1]):
    L += ['', 'Plan %s, today %s:' % (a, b)]
    L += ['  ' + name(i) for i in order(i for i in T if T[i]['plan'] == a and grp(T, i) == b)]
for g in 'CD':
    L += ['', 'Today\'s group %s by the first rule that refuses: ' % g + ', '.join(
        '%s %d' % kv for kv in sorted(collections.Counter(tally.why(T[i]['gates']) for i in T if grp(T, i) == g).items()))]
out['today.txt'] = L

# ---- group-c.txt
def c_class(i):
    G = T[i]['gates']
    if G['meets_stage']: return 'stage'
    if G['small']: return 'small'
    p = open(X[i]['path'], 'rb').read()
    pb = G['pool']; ov = LOAD + len(p) - pb
    inside = p[pb - LOAD:]
    if ov <= 8: return 'short tail'
    if struct.unpack_from('<I', p, len(p) - 4)[0] == 0xdeaddead and not any(inside[:-4]): return 'stack'
    if not any(inside): return 'zero block'
    return 'data'
WHAT = {'short tail': 'the program ends 6 bytes past the pool\'s 32-byte begin (two no-op words); the extent\'s short-tail trim is today for TAIL32 only',
        'stack': 'the start-up stack block: 131,040 zero bytes and a guard word 0xDEADDEAD end the file; the pool begins 131,044 bytes before its end',
        'zero block': 'an 8 KiB zero block ends the file inside the pool',
        'data': 'program data inside the pool',
        'small': 'the pool is smaller than four leases',
        'stage': 'the pool meets the CD music reader\'s stage (Sakatsuku; a reader of its own is designed)'}
C = order(i for i in T if grp(T, i) == 'C')
cls = {i: c_class(i) for i in C}
L = ['Group C today: the record is built, then one of K-UI\'s pool rules refuses (%d programs).' % len(C),
     'class: what lies where the pool and the program meet (read from the program\'s last bytes, in place).',
     'pool: begin and bytes of the SDK pool the record names; program: bytes; inside: program bytes inside the pool.',
     'rule: the group with the short-tail rule (rules.txt); memory: K-UI holds the whole program at start-up',
     '(7,704,576 bytes) and after some use (4,730,880 bytes); a larger program is refused for the CD music reader.', '']
count = collections.Counter(cls.values())
for c in ('short tail', 'stack', 'zero block', 'data', 'small', 'stage'):
    L += ['== %s (%d): %s' % (c, count[c], WHAT[c])]
    for i in (i for i in C if cls[i] == c):
        G = T[i]['gates']; b = G['image_bytes']; ov = max(0, LOAD + b - G['pool'])
        extra = ''
        if c == 'short tail':
            w = WT[i]
            extra = '  rule %s; plain exit check %s; %s' % (grp(DT, i), 'passes' if w['exits_prefix'] else 'fails (needs the data-word proof)', held(b))
        L.append('  %-8s %s  pool %08x %9d  program %9d  inside %7d%s' % (HEAP.get(G['heap_family'], G['heap_family']), name(i), G['pool'], G['pool_bytes'], b, ov, extra))
    L.append('')
music = collections.Counter((cls[i], T[i]['tracks']) for i in C)
L.append('tracks by class: ' + '; '.join('%s: %s' % (c, ', '.join('%s %d' % (t, music[(c, t)]) for t in ('4+', '1-3', 'short') if music[(c, t)])) for c in ('short tail', 'stack', 'zero block', 'data', 'small', 'stage')))
out['group-c.txt'] = L

# ---- group-d.txt
# By reading (rootsig.py and roots.py output in scratch, and the disassembly; the shapes are named in words).
READ = {
 'D1': ("variable form's root with the standard registers and mode zero: the existing zero fallback's shape with R2 and "
        "R3 the other way round (call through R2, count in R3 pushed), straight after a call whose delay slot is a no-op",
        ('183-', '239-', '550-', '1208-', '1209-', '1382-', '1384-', '1385-')),
 'D2': ("uniform root straight after a call whose delay slot stores a register to memory and so writes no register",
        ('1218-', '1219-', '1220-')),
 'D5': ("uniform root straight after a call whose delay slot writes only R4 (an OR into R4), which the root's own "
        "delay slot sets to zero", ('336-', '337-', '340-', '343-', '349-')),
 'D3': ("one uniform root of a reviewed shape, but a raw buffer address is not 4-aligned (the SDK rounds it up to "
        "32 bytes when it runs)", ('699-', '727-', '1195-', '1196-')),
 'D4': ("two uniform roots of a reviewed shape with the same buffers (also not 4-aligned): refused as ambiguous",
        ('425-',)),
 'D6': ("D1's shape with 6 inputs where the variable form takes 12", ('524-', '525-')),
 'D7': ("uniform root after a short prologue (PR alone, or one register and PR)", ('983-', '1474-')),
 'D8': ("uniform root that forwards the mode from R14 instead of zero", ('587-', '1021-', '1022-')),
 'S': ("uniform root straight after a call whose delay slot pushes an argument, then a stack adjust; the pool also "
       "takes 1,292 bytes of program data, so it would be group C", ('1252-',)),
 'W': ("no call of the upper wrapper is loaded through a literal; how the root reaches it is not traced",
       ('714-', '1108-')),
 'none': ("no supported sound driver is found", ('423-', '439-', '480-', '647-', '648-', '649-', '658-', '659-', '731-')),
 'part': ("the sound driver is found incomplete", ('1167-', '1168-', '1169-')),
}
def d_class(i):
    hit = [k for k, (_, ids) in READ.items() if any(i.startswith(p) for p in ids)]
    assert len(hit) == 1, (i, hit)
    return hit[0]
STOP_V = {214: 'initializer not the variable form', 280: 'no reviewed root (or count, or RAM)'}
STOP_U = {454: 'no uniform initializer', 508: 'two roots', 534: None}
def stop(w):
    if w['driver'] != 1: return 'driver %d' % w['driver']
    assert w['l'] == 612 and w['v'] in STOP_V and w['u'] in STOP_U, w
    u = STOP_U[w['u']] or ('one root, a buffer not 4-aligned' if w['found_u'] == 1 else 'no reviewed root')
    return 'variable: %s; uniform: %s' % (STOP_V[w['v']], u)
EXITS = {0: 'fail', 1: 'pass', 2: 'pass (rules)', 3: 'pass (proof)'}
D = order(i for i in T if grp(T, i) == 'D')
dcl = {i: d_class(i) for i in D}
L = ['Group D today: the sound driver or its layout is not found (%d programs).' % len(D),
     'stop: where the layout proof stops in each of its two forms (why-layout.json, the traced copy).',
     'other gates: other-gates.json, run without a layout, so its exit check has no patch windows (an approximation).',
     'D1 D2 D5 all: the group with that prototype rule (all: the three together), from the whole record path.',
     'The shapes are named in words; the instruction words stay out of the repository.', '']
for c in READ:
    ids = [i for i in D if dcl[i] == c]
    L.append('== %s (%d): %s' % (c, len(ids), READ[c][0]))
    for i in ids:
        g = OG[i]; w = WL[i]
        L.append('  %s  drv fam %s  %s' % (name(i), w.get('family', '-'), stop(w)))
        L.append('        other gates: exits %s, overlap %d, small %d, meets stage %d   D1 %s  D2 %s  D5 %s  all %s' % (
            EXITS[g['exits']], g['overlap'], g['small'], g['meets_stage'], grp(D1, i), grp(D2, i), grp(D5, i), grp(ALL, i)))
    L.append('')
out['group-d.txt'] = L

# ---- rules.txt
def changed(R):
    return order(i for i in T if R[i]['gates'] != T[i]['gates'])
L = ['The candidate rules over all %d programs, against today (rows whose gate row differs in any field).' % len(T), '']
ch = changed(DT)
L += ['== The short-tail rule (make_direct_tail.py): the program extent\'s ordinary short-tail trim also for',
      '   DIRECT32 with the DIRECT layout, without the trailing IP bootstrap. Rows changed: %d.' % len(ch)]
for i in ch:
    b = T[i]['gates']['image_bytes']
    L.append('  %s  today %s -> %s  program %d bytes: %s' % (name(i), grp(T, i), grp(DT, i), b, held(b)))
for i in (i for i in order(T) if i not in ch and i in cls and cls[i] == 'short tail'):
    L.append('  %s  today %s -> %s  unchanged: the extent\'s plain exit check fails on the program' % (name(i), grp(T, i), grp(DT, i)))
L.append('')
for label, R in RULES:
    ch = changed(R)
    moves = collections.Counter((grp(T, i), grp(R, i)) for i in ch)
    L.append('== Layout rule %s: rows changed %d (%s).' % (label, len(ch), ', '.join('%s->%s %d' % (a, b, n) for (a, b), n in sorted(moves.items()))))
    for i in ch:
        G = R[i]['gates']; b = G.get('image_bytes', G['bytes'])
        note = ''
        if grp(R, i) == 'A': note = '  program %d bytes: %s' % (b, held(b))
        elif grp(R, i) == 'B': note = '  the exit check refuses'
        elif grp(R, i) == grp(T, i): note = '  layout found; still refused earlier (%s)' % (tally.why(G) or '?')
        L.append('  %s  today %s -> %s%s' % (name(i), grp(T, i), grp(R, i), note))
    L.append('')
newA = [i for i in changed(ALL) if grp(ALL, i) == 'A']
L.append('With all three: %d programs to A, %d of them with four or more tracks; every row outside the list above is the same.' % (
    len(newA), sum(T[i]['tracks'] == '4+' for i in newA)))
L.append('The record digests were not compared: gates.c prints the record\'s fields, not its digest.')
out['rules.txt'] = L

for f, lines in out.items():
    open(os.path.join(HERE, f), 'w').write('\n'.join(lines) + '\n')
print('wrote', ', '.join(out))
