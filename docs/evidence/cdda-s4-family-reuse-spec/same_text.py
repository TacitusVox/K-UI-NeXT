# SPDX-License-Identifier: GPL-3.0-only
# S4 spec (docs/cdda-s4-family-reuse-spec.md 5.1): the image half of kui_native_sdk_sci_route_discover() and
# kui_native_sdk_sci_family_find() as source text, in a tree. Compares, whitespace removed: (1) the vector-prefix
# scan; (2) the full family's checks, from "if(image_bytes-vector_at<96u)" to the end of the helper-window loop.
# Both files include native_sdk_sci_family.inc for early_family() and the fingerprints.
# usage: python3 -I same_text.py <tree>
import re, sys
t = sys.argv[1]
fam = open(t + '/src/core/native_sdk_sci_family.c').read()
rou = open(t + '/src/core/native_sdk_sci_route.c').read()
rou = rou[rou.index('int kui_native_sdk_sci_route_discover'):]
def cut(s, a, b):
    i = s.index(a); j = s.index(b, i) + len(b); return re.sub(r'\s+', '', s[i:j])
scan_a = 'const uint8_t *p=image;size_t vector_at=0u;unsigned vectors=0u;'
scan_b = 'vector_at=at;if(++vectors>1u)return -1;\n    }'
full_a = 'if(image_bytes-vector_at<96u)return -1;'
full_b = 'helper_windows[i].sha256))return -1;'
for name, a, b in (('vector-prefix scan', scan_a, scan_b), ('full family checks', full_a, full_b)):
    x, y = cut(fam, a, b), cut(rou, a, b)
    print('%s: finder %d characters, discovery %d characters, %s' % (name, len(x), len(y), 'SAME' if x == y else 'DIFFERENT'))
ef = 'struct early_family early;int found=early_family(p,image_bytes,load,&early);'
print('early family: both call early_family(p,image_bytes,load,&early): finder %s, discovery %s' % (ef in fam, ef in rou))
print('both include native_sdk_sci_family.inc: %s' % ('#include "native_sdk_sci_family.inc"' in fam and '#include "native_sdk_sci_family.inc"' in open(t + '/src/core/native_sdk_sci_route.c').read()))
