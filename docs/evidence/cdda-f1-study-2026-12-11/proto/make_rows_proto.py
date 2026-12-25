#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study (host only): the prototype of the reviewed start-up pool rows. Writes patched copies of
K-UI's heap scanner and record builder (and their two headers) to OUT. Nothing in the repository is
changed. Each patch names the text it expects and stops if the source has moved on.
usage: make_rows_proto.py REPO ROWS_JSON OUT [number ...]   (rows: the given programs; default the round-1 rows)"""
import json,os,sys
repo,rowsfile,out=sys.argv[1:4]
allrows=json.load(open(rowsfile))
want=sys.argv[4:] or [r['id'].split('-')[0] for r in allrows if r['kind']=='round-1']
rows=[r for r in allrows if r['id'].split('-')[0] in want]
assert len(rows)==len(want),(len(rows),want)
os.makedirs(os.path.join(out,'include/kui'),exist_ok=True)
def rd(p): return open(os.path.join(repo,p)).read()
def once(s,old,new):
    assert s.count(old)==1,(old[:60],s.count(old)); return s.replace(old,new)
# 1. the heap header: two declarations beside the reviewed second heap start
h=rd('include/kui/vmu_native_heap.h')
h=once(h,"bool kui_vmu_native_heap_reviewed_image(const uint8_t sha256[32],uint32_t image_bytes);\n",
"bool kui_vmu_native_heap_reviewed_image(const uint8_t sha256[32],uint32_t image_bytes);\n"
"/* F-1 prototype: a reviewed start-up pool for exactly the listed images. */\n"
"bool kui_vmu_native_heap_start_row(const void *,size_t,const uint8_t sha256[32],\n"
"    const struct kui_vmu_native_heap *,struct kui_vmu_native_heap_call *);\n"
"bool kui_vmu_native_heap_start_row_image(const uint8_t sha256[32],uint32_t image_bytes);\n")
open(os.path.join(out,'include/kui/vmu_native_heap.h'),'w').write(h)
# 2. the record header: the builder's flag
c=rd('include/kui/vmu_native_resolution_cache.h')
c=once(c,"#define KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED UINT32_C(0x20000000)\n",
"#define KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED UINT32_C(0x20000000)\n"
"/* F-1 prototype: with this bit beside the data-word proof's and a rule bit, the reviewed start-up pool rows. Not a rule bit. */\n"
"#define KUI_VMU_NATIVE_RESOLUTION_START_ROWS UINT32_C(0x10000000)\n")
open(os.path.join(out,'include/kui/vmu_native_resolution_cache.h'),'w').write(c)
# 3. the heap scanner: the table and its two functions, inside the reviewed block
def row(r):
    b=bytes.fromhex(r['sha256']); s=','.join('0x%02x'%x for x in b)
    return "    {%du,{%s},\n     UINT32_C(0x%s),UINT32_C(0x%s),UINT32_C(0x%s),UINT32_C(0x%s)}, /* %s */\n"%(
        r['extent'],s,r['load'],r['call'],r['begin'],r['pool_bytes'],r['id'].split('-')[0])
table="".join(row(r) for r in rows)
add=r'''
/* F-1 prototype: reviewed start-up pools (host study only). */
static const struct start_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t load,call,begin,pool_bytes;
} start_rows[]={
'''+table+r'''};
static const struct start_row *start_row_for(const uint8_t sha256[32],uint32_t bytes) {
    for(size_t i=0;i<sizeof(start_rows)/sizeof(start_rows[0]);i++)
        if(start_rows[i].bytes==bytes && !memcmp(start_rows[i].sha256,sha256,32u)) return &start_rows[i];
    return NULL;
}
bool kui_vmu_native_heap_start_row_image(const uint8_t sha256[32],uint32_t image_bytes) {
    return sha256 && start_row_for(sha256,image_bytes);
}
bool kui_vmu_native_heap_start_row(const void *image,size_t n,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *out) {
    if(!image || !sha256 || !out || !metadata(h) || !h->initializer_slot || n!=h->image_bytes || n>UINT32_MAX ||
       (h->family!=KUI_VMU_NATIVE_HEAP_TAIL32 && h->family!=KUI_VMU_NATIVE_HEAP_DIRECT32) ||
       overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out))) return false;
    const struct start_row *row=start_row_for(sha256,(uint32_t)n);
    struct kui_vmu_native_heap_call ordinary;
    /* Only where the ordinary proof finds no call: its two-answer refusal (-1) stays a refusal. */
    if(!row || call_discover(image,n,h,&ordinary REVIEWED_SKIP(0u))!=0) return false;
    const uint8_t *p=image;
    if(row->load<h->load || row->call<h->load) return false;
    size_t at=row->load-h->load,call=row->call-h->load;
    if((at&1u) || at>=n || n-at<6u || call<at+2u || call>at+16u || call>=n || n-call<4u) return false;
    uint16_t op=h16(p+at);unsigned reg=(op>>8)&15u;uint32_t target;
    if((op&0xf000u)!=0xd000u || reg>3u ||
       phys(((h->load+(uint32_t)at+4u)&~3u)+4u*(op&255u))!=phys(h->initializer_slot) ||
       !literal(p,n,h->load,at,reg,&target) || target!=h->initializer_target ||
       h16(p+call)!=(0x400bu|(reg<<8))) return false;
    /* The slot's one PC-relative consumer and no word naming the slot, as the ordinary proof requires. */
    unsigned consumers=0u;
    for(size_t i=0;i<n && n-i>=2u;i+=2u) {
        if(!(i&3u) && n-i>=4u && span(h32(p+i),4u) && phys(h32(p+i))==phys(h->initializer_slot)) return false;
        uint16_t o=h16(p+i);
        if((o&0xf000u)!=0xd000u ||
           phys(((h->load+(uint32_t)i+4u)&~3u)+4u*(o&255u))!=phys(h->initializer_slot)) continue;
        if(i!=at || ++consumers>1u) return false;
    }
    if(consumers!=1u) return false;
    if(!span(row->begin,32u) || row->pool_bytes<64u || ((row->begin|row->pool_bytes)&31u) ||
       !span(row->begin,row->pool_bytes)) return false;
    *out=(struct kui_vmu_native_heap_call){row->load,row->call,row->call+4u,row->begin,row->pool_bytes};
    return true;
}
'''
s=rd('src/core/vmu_native_heap.c')
tail="    *out=first;*call=a;return true;\n}\n#endif\n"
assert s.endswith(tail),repr(s[-80:])
s=s[:-len("#endif\n")]+add+"#endif\n"
open(os.path.join(out,'vmu_native_heap.c'),'w').write(s)
# 4. the record builder: the row where the ordinary call proof finds none
b=rd('src/core/vmu_native_resolution_cache.c')
b=once(b,"    rules&=~KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED;\n",
"    rules&=~KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED;\n"
"    const bool start_rows=(rules&KUI_VMU_NATIVE_RESOLUTION_START_ROWS)!=0u;\n"
"    rules&=~KUI_VMU_NATIVE_RESOLUTION_START_ROWS;\n")
b=once(b,"    if(reviewed) heap=KUI_VMU_NATIVE_HEAP_FOUND;\n#endif\n",
"    if(reviewed) heap=KUI_VMU_NATIVE_HEAP_FOUND;\n"
"    /* F-1 prototype: a reviewed start-up pool, only where the data-word proof may run beside a rule bit,\n"
"     * only when asked, and only where the ordinary call proof finds no call. */\n"
"    bool row=false;\n"
"#endif\n")
b=once(b,"       (r->heap.initializer_slot?!kui_vmu_native_heap_call_discover(image,n,&r->heap,&r->call):\n",
"       (r->heap.initializer_slot?!kui_vmu_native_heap_call_discover(image,n,&r->heap,&r->call) &&\n"
"            !(row=start_rows && (rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&\n"
"              (rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&\n"
"              kui_vmu_native_heap_start_row(image,n,r->driver.image_sha256,&r->heap,&r->call)):\n")
b=once(b,"    if(reviewed && proof) *proof=true;\n","    if((reviewed || row) && proof) *proof=true;\n")
open(os.path.join(out,'vmu_native_resolution_cache.c'),'w').write(b)
print('rows',len(rows))
