# SPDX-License-Identifier: GPL-3.0-only
# Kit L diagnosis: which finder the delivered reader's stage carries.
# usage: python3 -I reader_finder.py FAMILY_INC READER.kui FIND_TEXT.bin
#   FAMILY_INC  src/core/native_sdk_sci_family.inc at the reader's commit
#   FIND_TEXT   .text.kui_native_sdk_sci_family_find of the stage's own object, built by its recipe line
import re, sys
src = open(sys.argv[1]).read(); blob = open(sys.argv[2], 'rb').read(); t = open(sys.argv[3], 'rb').read()
print('reader bytes', len(blob))
for m in re.finditer(r'static const uint8_t (\w+)\[32\]=\{([^}]*)\}', src):
    v = bytes(int(x, 16) for x in re.findall(r'0x[0-9a-fA-F]+', m.group(2)))
    if len(v) == 32:
        print('  %-22s copies %d at %s' % (m.group(1), blob.count(v), ','.join(hex(x.start()) for x in re.finditer(re.escape(v), blob))))
hits = [i for i in range(len(blob) - 64) if blob[i:i + 64] == t[:64]]
print('stage finder object .text: %d bytes; its first 64 bytes found at %s' % (len(t), [hex(h) for h in hits]))
for h in hits:
    r = blob[h:h + len(t)]
    words = sorted(set(i & ~3 for i in range(len(t)) if t[i] != r[i]))
    print('  at %s: %d differing words, all relocation slots (zero in the object): %s' % (
        hex(h), len(words), all(t[x:x + 4] == b'\0\0\0\0' for x in words)))
