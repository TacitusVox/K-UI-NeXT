# Find UT's stack-move routine (8C058800 in PAL UT) in every corpus program.
import sys, pathlib, struct
pal = pathlib.Path(sys.argv[1]).read_bytes()
off = 0x8C058800 - 0x8C010000
sig = pal[off:off+0x22]          # code up to and including the delay-slot pop
assert sig[:2] == bytes.fromhex('e62f'), sig[:2].hex()
# The routine's shape without its PC-relative literal index (byte 2) and the
# instruction words that hold it: compare with the literal load masked.
def matches(blob):
    hits = []
    start = 0
    while True:
        i = blob.find(sig[:2], start)
        if i < 0: return hits
        cand = blob[i:i+len(sig)]
        if len(cand) == len(sig) and cand[3:] == sig[3:] and cand[2] != None:
            hits.append(i)
        start = i + 2
root = pathlib.Path(sys.argv[2])
total = 0
for game in sorted(root.iterdir()):
    for f in sorted(game.rglob('*')):
        if f.is_file() and f.suffix.upper() in ('.BIN',) :
            b = f.read_bytes()
            h = [x for x in matches(b) if x % 2 == 0]
            total += 1
            if h:
                print(game.name, f.name, [hex(0x8C010000 + x) for x in h])
print('files scanned', total)
