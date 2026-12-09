#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""E/F sizing study, trial 1 (host only, never built into K-UI or a reader): K-UI's launch check with the
second allocator build added.

The build is syMalloc 2.01 of 27 April 2000 (banner build time 11:3x), which 59 group E programs carry.
Its initializer has the reviewed build's cells (sentinel; cursor, begin, bytes and begin copy at +0x20 to
+0x2C; dispatch cell at -4) but is two bytes longer: it calls release through the dispatch table instead of
a tail branch, its default-table helper follows at +0x48, and allocate starts at +0xE4 (reviewed: +0xE2).
Release keeps +0x1B0; its head saves the old interrupt mask in R5 (MOV R0,R5, 0x6503) where the reviewed
build uses R7 (0x6703).

Writes into OUTDIR patched copies of src/core/vmu_native_heap.c, src/core/vmu_native_resolution_cache.c
and docs/evidence/cdda-d1-round/d1_gates.c:
- v2_candidate(): the initializer's sparse instruction words, its literal roles decoded independently
  and cross-checked (dispatch cell named twice, begin cell named twice), the default table from the
  helper, allocate and release read from that table; tried where the reviewed candidate fails;
- metadata(): allocate at +0xE4 also accepted for the dispatch family (a real rule would carry its own
  layout value instead);
- both release-head checks: MOV R0,R5 accepted beside MOV R0,R7.
Nothing else changes: the start-up call proof, exits, record, replay and pool rules are today's.
usage: python3 -I make_v2_trial.py OUTDIR REPOSITORY"""
import os,shutil,sys
out,repo=sys.argv[1:3]
os.makedirs(out,exist_ok=True)
core=os.path.join(repo,'src','core')
for name in ('vmu_native_heap.c','vmu_native_resolution_cache.c','vmu_native_heap_bottom_code.inc'):
    shutil.copy(os.path.join(core,name),out)
shutil.copy(os.path.join(repo,'docs','evidence','cdda-d1-round','d1_gates.c'),os.path.join(out,'d1_gates_v2.c'))
def patch(path,pairs):
    text=open(path).read()
    for old,new in pairs:
        assert text.count(old)==1,(path,old[:60])
        text=text.replace(old,new)
    open(path,'w').write(text)
WORDS='''/* TRIAL (E/F sizing study, host only): syMalloc 2.01 of 27 April 2000, 11:3x. Instruction words of its
 * initializer and helper, and the entries of allocate and release; literal loads are decoded below. */
static const struct heap_word v2_words[]={
    {0,0x2fe6},{2,0x6e53},{6,0x741f},{0xa,0xe5e0},{0xc,0x2459},{0x10,0x2e59},
    {0x12,0x4f22},{0x14,0x2342},{0x16,0x2242},{0x1c,0x21e2},{0x1e,0xe100},
    {0x20,0x6343},{0x22,0x2242},{0x24,0x2432},{0x26,0x1411},{0x28,0xb00e},
    {0x2a,0x6413},{0x2e,0x4e09},{0x32,0x4e09},{0x34,0x4e01},{0x36,0x6422},
    {0x38,0x14e1},{0x3a,0x6132},{0x3c,0x5011},{0x3e,0x400b},{0x40,0x7420},
    {0x42,0x4f26},{0x44,0x000b},{0x46,0x6ef6},
    {0x4a,0x2448},{0x4c,0x8f03},{0x4e,0x6652},{0x52,0xa001},{0x54,0x2522},
    {0x56,0x2542},{0x58,0x000b},
    {0xe4,0x2fe6},{0xe6,0x7ffc},{0xe8,0x0002},
    {0x1b0,0x0002},{0x1b4,0x4009},{0x1b6,0x4009},{0x1b8,0xc90f},{0x1ba,0x6503},
    {0x1c0,0xcbf0},{0x1c2,0x400e},{0x1c4,0x2448}
};
'''
CANDIDATE='''static bool v2_candidate(const uint8_t *p,size_t n,uint32_t base,size_t at,
    struct kui_vmu_native_heap *h) {
    if(n-at<0x1d0u) return false;
    for(unsigned i=0;i<sizeof(v2_words)/sizeof(v2_words[0]);i++)
        if(h16(p+at+v2_words[i].offset)!=v2_words[i].value) return false;
    uint32_t begin2,cell2;
    if(!literal(p,n,base,at+4u,3u,&h->begin_cell) ||
       !literal(p,n,base,at+8u,2u,&h->begin_copy_cell) ||
       !literal(p,n,base,at+0xeu,1u,&h->bytes_cell) ||
       !literal(p,n,base,at+0x18u,4u,&h->sentinel) ||
       !literal(p,n,base,at+0x1au,2u,&h->cursor_cell) ||
       !literal(p,n,base,at+0x2cu,3u,&cell2) ||
       !literal(p,n,base,at+0x30u,2u,&begin2) || begin2!=h->begin_cell ||
       !literal(p,n,base,at+0x48u,5u,&h->dispatch_cell) || cell2!=h->dispatch_cell ||
       !literal(p,n,base,at+0x50u,2u,&h->dispatch_table)) return false;
    size_t table;if(!index(h->dispatch_table,base,n,8u,&table)) return false;
    h->allocate=h32(p+table);h->release=h32(p+table+4u);
    h->version=KUI_VMU_NATIVE_HEAP_VERSION;h->bytes=sizeof(*h);
    h->family=KUI_VMU_NATIVE_HEAP_TAIL32;h->layout=KUI_VMU_NATIVE_HEAP_DISPATCH2;
    h->image_bytes=(uint32_t)n;h->load=base;h->initializer=base+(uint32_t)at;
    return metadata(h) && phys(h->allocate)==phys(h->initializer)+0xe4u;
}
struct heap_image {'''
patch(os.path.join(out,'vmu_native_heap.c'),[
    ('#if KUI_NATIVE_STAGE_FAST_SCAN',WORDS+'#if KUI_NATIVE_STAGE_FAST_SCAN'),
    ('phys(h->allocate)==phys(h->initializer)+shape->allocate &&',
     '(phys(h->allocate)==phys(h->initializer)+shape->allocate || '
     '(!direct && phys(h->allocate)==phys(h->initializer)+0xe4u)) &&'),
    ('struct heap_image {',CANDIDATE),
    ('''            if(!candidate(p,n,base,at,&h)) continue;''',
     '''            if(!candidate(p,n,base,at,&h)) {
                memset(&h,0,sizeof(h));
                if(!v2_candidate(p,n,base,at,&h)) continue;
            }'''),
])
for name in ('vmu_native_resolution_cache.c','d1_gates_v2.c'):
    patch(os.path.join(out,name),[('op[4]!=0xc90fu || op[5]!=0x6703u ||',
        'op[4]!=0xc90fu || (op[5]!=0x6703u && op[5]!=0x6503u) ||')])
print('trial sources written to',out)
