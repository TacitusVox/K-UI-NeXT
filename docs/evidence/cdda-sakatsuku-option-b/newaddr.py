# Option B study (docs/cdda-sakatsuku-option-b.md): the move-5 layout object by object. For each BSS
# input section of b3fd7835b486's stage: its address now and after the five early-only buffers move
# above the rest (same order otherwise, each section's own alignment). Objects that late code
# (late-set.txt) or the put-back/early-clear code (pre-set.txt) names carry relay state into the
# game's heap set-up; for those it lists where they land and which of their new bytes held only
# early-only data before (addresses a game write before its heap set-up could reach today without
# harm, and would then corrupt).
# usage: python3 -I newaddr.py STAGE.map OBJDUMP BASE LATE-SET PRE-SET (BASE as for relayout.py)
import re, sys, os, io, contextlib
mapf, objdump, root, late_f, pre_f = sys.argv[1:6]
here = os.path.dirname(os.path.abspath(__file__))
sys.argv = ['relayout.py', mapf, objdump, root]
g = {'__name__': 'relayout'}
with contextlib.redirect_stdout(io.StringIO()):
    exec(compile(open(os.path.join(here, 'relayout.py')).read(), 'relayout.py', 'exec'), g)
secs, align_of, begin = g['secs'], g['align_of'], g['begin']
MOVED = {'.bss.native_persist_read_cache', '.bss.scramble_index', '.bss.native_persist_work', '.bss.raw_boot', '.bss.smash_fat_read_cache'}
def named(path):
    s = set()
    for line in open(path):
        m = re.match(r'^  ([0-9a-f]{8})\s+[0-9a-f]+ (\S+)', line)
        if m and line.find('NOT named') < 0:
            s.add(m.group(2))
        if line.startswith('BSS objects NOT named'):
            break
    return s
carry = {n.lstrip('_') for n in named(late_f) | named(pre_f)}
at, new = begin, {}
for name, addr, size, obj in secs:
    if name in MOVED:
        continue
    a = align_of(obj, name)
    at = (at + a - 1) & ~(a - 1)
    new[(name, addr)] = at
    at += size
live_end = (at + 3) & ~3
for name, addr, size, obj in secs:
    if name in MOVED:
        a = align_of(obj, name)
        at = (at + a - 1) & ~(a - 1)
        new[(name, addr)] = at
        at += size
bss_end = (at + 3) & ~3
old_live = []
for name, addr, size, obj in secs:
    if name.replace('.bss.', '', 1) in carry:
        old_live.append((addr, addr + size))
def fresh_bytes(lo, hi):
    n = 0
    for x in range(lo, hi):
        if not any(a <= x < b for a, b in old_live):
            n += 1
    return n
old_end = (max(s[1] + s[2] for s in secs) + 3) & ~3
print('live end %08x; BSS end %08x (now %08x; the difference is alignment padding before the moved buffers)' % (live_end, bss_end, old_end))
print('sections that keep their address: every one before %08x' % min(s[1] for s in secs if s[0] in MOVED))
print('%-40s %8s %8s %6s %s' % ('section', 'now', 'moved', 'bytes', 'carries relay state / new bytes over old dead data'))
tot_fresh = 0
for name, addr, size, obj in secs:
    c = name.replace('.bss.', '', 1) in carry
    n_ = new[(name, addr)]
    f = fresh_bytes(n_, n_ + size) if c and n_ != addr else 0
    tot_fresh += f
    if n_ != addr or name in MOVED:
        print('%-40s %08x %08x %6x %s' % (name, addr, n_, size, ('yes, %d new' % f) if c else ('moved up, early-only' if name in MOVED else 'no (early-only)')))
print('relay-state bytes that land on addresses holding only early-only data before: %d' % tot_fresh)
