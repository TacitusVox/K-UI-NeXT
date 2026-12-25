#!/usr/bin/env python3
"""rows.py CORPUS_DIR US_ARENA J_ARENA > rows.h : the two rows (site: the start-up path's), each SHA-256 and size taken
from the program in place."""
import sys,hashlib,zlib
sys.path.insert(0,sys.argv[1]);import corpus
R={'183':('8c1701ac','8c170224','8c04c1e8',sys.argv[2]),'239':('8c21e0cc','8c21e144','8c06b628',sys.argv[3])}
c=corpus.load();out=[]
for i in c:
    k=c[i]['id'].split('-')[0]
    if k in R:
        b=open(c[i]['path'],'rb').read();h=hashlib.sha256(b).digest();l,s,t,a=R[k]
        print('/* %s: %d bytes, CRC-32 %08X */'%(k,len(b),zlib.crc32(b)),file=sys.stderr)
        out.append('    {%du,{%s},UINT32_C(0x%s),UINT32_C(0x%08x),UINT32_C(0x%s),UINT32_C(0x%s),UINT32_C(0x%s),UINT32_C(0x00047000)},'%(
            len(b),','.join('0x%02x'%x for x in h),l,int(l,16)+2,s,t,a))
print('#define KUI_VMU_NATIVE_HEAP_TEST_ARENA_PLAN \\\n'+' \\\n'.join(out).rstrip(','))
