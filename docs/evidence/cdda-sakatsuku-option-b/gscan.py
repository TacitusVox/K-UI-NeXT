# Option B study (docs/cdda-sakatsuku-option-b.md): every PC-relative literal the whole game program
# loads whose value names main RAM 8CD00000..8D000000 (any of the U0/P1/P2 aliases), with the
# addresses of the loads. Linear decode (objdump -D of the raw program): a literal pool word decoded
# as an instruction can add a false site, never hide a real one. Prints addresses only.
# usage: python3 -I gscan.py GAME.dis
import re, sys, collections
rx = re.compile(r'^\s*([0-9a-f]{8}):\s+(?:[0-9a-f]{2} )+\s*\tmov\.l\s+(0x[0-9a-f]+|[0-9a-f]{8})\b[^!]*!\s*(\S+)')
sites = collections.defaultdict(list)
for line in open(sys.argv[1]):
    m = rx.match(line)
    if not m:
        continue
    try:
        v = int(m.group(3), 16)
    except ValueError:
        continue
    if (v >> 29) in (0, 4, 5) and 0x0cd00000 <= (v & 0x1fffffff) < 0x0d000000:
        sites[v].append(int(m.group(1), 16))
print('literals naming 8CD00000..8D000000: %d values, %d loads' % (len(sites), sum(len(s) for s in sites.values())))
for v in sorted(sites, key=lambda x: x & 0x1fffffff):
    s = sorted(sites[v])
    print('  %08x  %3d loads  %s%s' % (v, len(s), ' '.join('%08x' % a for a in s[:8]), ' ...' if len(s) > 8 else ''))
