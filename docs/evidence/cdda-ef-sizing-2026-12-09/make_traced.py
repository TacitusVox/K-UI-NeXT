#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""E/F sizing study (docs/cdda-ef-sizing-study.md): traced copies of K-UI's heap and SCI family finders.
Every failing return records its source line (lines of native_sdk_sci_family.inc are numbered +10000);
call_expression also records how far its argument window got. Decisions are unchanged: why_ef built
from these copies gives the same heap, call and sci results as cdda-d1-round/corpus-on.json.
usage: python3 -I make_traced.py OUTDIR REPOSITORY"""
import re,sys,os
out,repo=sys.argv[1:3]
os.makedirs(out,exist_ok=True)
R=os.path.join(repo,'src','core')+'/'
heap=open(R+'vmu_native_heap.c').read().split('\n')
pre=['#include <stddef.h>','#include <stdint.h>','extern int trace_line; extern size_t trace_at; extern int trace_lines[64]; extern unsigned trace_n;',
     'static inline int trace_fail(int line){trace_line=line; trace_lines[trace_n++&63u]=line; return 0;}']
res=[]
infn=None
for i,l in enumerate(heap,1):
    m=re.match(r'^(static |)(bool|int|enum kui_vmu_native_heap_result) ?\*?(\w+)\(',l)
    if m: infn=m.group(3)
    l2=l
    if infn in ('call_expression','call_discover','kui_vmu_native_heap_discover','tail_initializer','kui_vmu_native_heap_fixed_plan'):
        l2=re.sub(r'return false;','return (trace_fail(%d),false);'%i,l2)
        l2=re.sub(r'return -1;','return (trace_fail(%d),-1);'%i,l2)
        l2=re.sub(r'return KUI_VMU_NATIVE_HEAP_AMBIGUOUS;','return (trace_fail(%d),KUI_VMU_NATIVE_HEAP_AMBIGUOUS);'%i,l2)
        l2=re.sub(r'return KUI_VMU_NATIVE_HEAP_NONE;','return (trace_fail(%d),KUI_VMU_NATIVE_HEAP_NONE);'%i,l2)
        l2=re.sub(r'return false\)','return (trace_fail(%d),false))'%i,l2)
        l2=re.sub(r'return\s*false;','return (trace_fail(%d),false);'%i,l2)
        l2=re.sub(r'\)return false;',')return (trace_fail(%d),false);'%i,l2)
        l2=re.sub(r'\)return -1;',')return (trace_fail(%d),-1);'%i,l2)
    if infn=='call_expression' and 'for(size_t at=begin;at<=call+2u;at+=2u) {' in l:
        l2=l+' if(at>trace_at) trace_at=at;'
    res.append(l2)
open(os.path.join(out,'heap_traced.c'),'w').write('\n'.join(pre+['#line 1 "vmu_native_heap.c"']+res))
for name in ('native_sdk_sci_family.c','native_sdk_sci_family.inc'):
    src=open(R+name).read().split('\n'); res=[]
    for i,l in enumerate(src,1):
        l2=re.sub(r'return ?-1;','return (trace_fail(%d),-1);'%(i+(10000 if name.endswith('inc') else 0)),l)
        l2=l2.replace('#include "native_sdk_sci_family.inc"','#include "sci_traced.inc"')
        res.append(l2)
    tgt='sci_traced.c' if name.endswith('.c') else 'sci_traced.inc'
    hdr=pre if name.endswith('.c') else []
    open(os.path.join(out,tgt),'w').write('\n'.join(hdr+res))
print('ok')
