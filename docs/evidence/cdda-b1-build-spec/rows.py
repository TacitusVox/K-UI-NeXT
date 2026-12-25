#!/usr/bin/env python3
"""rows.py CORPUS_DIR > b1_rows.h : the six rows of the spec's table, each SHA-256 and size taken from the program in place."""
import sys,hashlib,zlib
sys.path.insert(0,sys.argv[1]);import corpus
R={'1147':('8c0102e0','8c010384','8c09ec70','8cd59000'),'1322':('8c0102e0','8c010384','8c09f190','8cd59000'),
   '1324':('8c0102e0','8c010384','8c09f130','8cd59000'),'1358':('8c0bd39c','8c0bd448','8c10320c','8cdb9000'),
   '1359':('8c0bc914','8c0bc984','8c0f852c','8cdb9000'),'449':('8c010dc0','8c010e88','8c15d2c8','8c2f9000')}
c=corpus.load();out=[]
for i in c:
    k=c[i]['id'].split('-')[0]
    if k in R:
        b=open(c[i]['path'],'rb').read();h=hashlib.sha256(b).digest();l,s,t,a=R[k]
        print('/* %s: %d bytes, CRC-32 %08X */'%(k,len(b),zlib.crc32(b)),file=sys.stderr)
        out.append('    {%du,{%s},UINT32_C(0x%s),UINT32_C(0x%08x),UINT32_C(0x%s),UINT32_C(0x%s),UINT32_C(0x%s),UINT32_C(0x00047000)},'%(
            len(b),','.join('0x%02x'%x for x in h),l,int(l,16)+2,s,t,a))
print('#define KUI_VMU_NATIVE_HEAP_TEST_ARENA_PLAN \\\n'+' \\\n'.join(out).rstrip(','))
