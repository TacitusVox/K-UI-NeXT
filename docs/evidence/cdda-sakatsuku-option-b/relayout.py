# Option B study: the CD music reader's stage BSS laid out again with chosen early-only input
# sections moved above the rest; from the recipe's link map (order, sizes) and each input
# section's alignment (objdump -h of its object). Prints the live end for each choice.
# usage: python3 -I relayout.py STAGE.map OBJDUMP BASE (the directory the link ran in; the map's object paths are relative to it)
import re, subprocess, sys
mapf, objdump, root = sys.argv[1], sys.argv[2], sys.argv[3]
lines = open(mapf).read().split('\n')
start = next(i for i, l in enumerate(lines) if l.startswith('.bss ') and '0x8ce' in l)
secs = []
i = start + 1
pending = None
while i < len(lines):
    l = lines[i]
    if l and not l.startswith(' ') and not l.startswith('.bss'):
        break
    m = re.match(r'^ (\.bss\.\S+|\.bss)\s*(0x[0-9a-f]+)?\s*(0x[0-9a-f]+)?\s*(\S+)?', l)
    if m and m.group(1):
        name = m.group(1)
        if m.group(2):
            secs.append((name, int(m.group(2), 16), int(m.group(3), 16), m.group(4)))
        else:
            pending = name
    elif pending:
        m2 = re.match(r'^\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)\s+(\S+)', l)
        if m2:
            secs.append((pending, int(m2.group(1), 16), int(m2.group(2), 16), m2.group(3)))
        pending = None
    i += 1
secs = [s for s in secs if s[2] > 0]
align_cache = {}
def align_of(obj, name):
    if obj not in align_cache:
        out = subprocess.run([objdump, '-h', obj if obj.startswith('/') else root + '/' + obj], capture_output=True, text=True).stdout
        d = {}
        for ln in out.split('\n'):
            p = ln.split()
            if len(p) >= 7 and p[0].isdigit():
                d[p[1]] = 2 ** int(p[6].split('**')[1])
        align_cache[obj] = d
    return align_cache[obj].get(name, 4)
begin = secs[0][1]
print('BSS begin %08x, %d input sections, current end %08x' % (begin, len(secs), max(s[1] + s[2] for s in secs)))
def layout(moved):
    at = begin
    for name, addr, size, obj in secs:
        if name in moved:
            continue
        a = align_of(obj, name)
        at = (at + a - 1) & ~(a - 1)
        at += size
    live_end = (at + 3) & ~3
    return live_end
for label, moved in [
    ('move 3: persist read cache, scramble index, persist work', {'.bss.native_persist_read_cache', '.bss.scramble_index', '.bss.native_persist_work'}),
    ('move 5: the 3 + raw boot sectors, FAT read cache', {'.bss.native_persist_read_cache', '.bss.scramble_index', '.bss.native_persist_work', '.bss.raw_boot', '.bss.smash_fat_read_cache'}),
]:
    e = layout(moved)
    msize = sum(s[2] for s in secs if s[0] in moved)
    print('%s: moved 0x%x (%d) bytes; live end %08x; room below 8CE80000: 0x%x (%d)' % (label, msize, msize, e, 0x8ce80000 - e, 0x8ce80000 - e))
print('no change: live end = BSS end %08x' % layout(set()))
