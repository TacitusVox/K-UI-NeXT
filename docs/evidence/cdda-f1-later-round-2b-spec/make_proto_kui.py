# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2b spec: the study's K-UI prototype (sections 3.2, 3.3 and 3.6 of the spec), applied as text
edits to a copy of the tree (each anchor must occur exactly once). Only K-UI's side: the four rows, the relaxed
TAIL32 requirement for the two Cool Boarders Burrrn call rows, Roadsters' routine proof, the record builder's branch
and the launch check with bit 22. All of it under KUI_NATIVE_HEAP_RESTART_DIRECT. No reader code.
usage: python3 -I make_proto_kui.py TREE"""
import os, sys
T = sys.argv[1]
def edit(rel, old, new):
    p = os.path.join(T, rel); s = open(p).read()
    assert s.count(old) == 1, (rel, old[:60]); open(p, 'w').write(s.replace(old, new))
def c(h):
    b = bytes.fromhex(h); return ','.join('0x%02x' % x for x in b[:16]) + ',\n          ' + ','.join('0x%02x' % x for x in b[16:])
CB1 = '092239f949fd0a3133e90b0ac4436d2eab6433a236590a680e3cfe5a4def1a85'
CB2 = 'd6c9862b8d8c65708f4dd69128a9d65673f0293f4ef67fa64cb7bc81642f7d06'
RE = '3ef48a632796a951b68ae3d5b3499b12caa3eae0c1a3a6c114bcfd465222595d'
RU = '6534c7c73abc65718017925d0c0af86c3b6d1c9e09407ee648f51a5fdc46da56'
# 1. The capability bit and its check.
edit('include/kui/native_exit_rule_capability.h', '#define KUI_NATIVE_LATE_ROUTE_BIT 0x02000000\n',
'''#define KUI_NATIVE_LATE_ROUTE_BIT 0x02000000
/* docs/cdda-f1-later-round-2b-spec.md 3.6: bit 22 of the same word says the
 * reader's restart handler replays a DIRECT32 initializer and follows its
 * listed rows. K-UI withdraws it by KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED 0. */
#define KUI_NATIVE_HEAP_RESTART_DIRECT_BIT 0x00400000
#ifndef KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED
#define KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED 0
#endif
''')
edit('include/kui/native_exit_rule_capability.h', '''#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
/* Whether K-UI may admit a listed late program''', '''#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* Whether K-UI may admit a listed DIRECT32 restart row
 * (docs/cdda-f1-later-round-2b-spec.md 3.6): the combined reader only, where
 * it publishes bit 22. Under the switch only. */
static inline bool kui_native_heap_restart_direct_allowed(const void *module,size_t bytes,bool dual) {
    return KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED && dual &&
        (kui_native_exit_rules_published(module,bytes)&(uint32_t)KUI_NATIVE_HEAP_RESTART_DIRECT_BIT)!=0u;
}
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
/* Whether K-UI may admit a listed late program''')
# 2. The header.
edit('include/kui/vmu_native_heap.h', '''bool kui_vmu_native_heap_restart_call_image(const uint8_t sha256[32],uint32_t image_bytes);
#endif
''', '''bool kui_vmu_native_heap_restart_call_image(const uint8_t sha256[32],uint32_t image_bytes);
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* docs/cdda-f1-later-round-2b-spec.md 3.2: whether an image is one of the
 * DIRECT32 restart rows. K-UI's launch check asks the reader's bit 22. */
bool kui_vmu_native_heap_restart_direct_image(const uint8_t sha256[32],uint32_t image_bytes);
/* 3.3: Roadsters' routine rows: one slot, loaded by the start-up call and by
 * the restart routine. The call is the ordinary proof's with the routine's
 * load excused; the routine is proved by its form and its pool. */
bool kui_vmu_native_heap_restart_routine(const void *image,size_t n,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *out);
#endif
''')
# 3. The rows, the relaxed family and the routine proof.
H = 'src/core/vmu_native_heap.c'
edit(H, '''     UINT32_C(0x8c04f2f0),0u,UINT32_C(0x8c04f3f0),0u,0u},
#endif
};''', '''     UINT32_C(0x8c04f2f0),0u,UINT32_C(0x8c04f3f0),0u,0u},
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    /* docs/cdda-f1-later-round-2b-spec.md 3.2: the same call rows on a
     * DIRECT32 initializer. Each is also a DIRECT32 restart row below. */
    /* Cool Boarders Burrrn (J, 6107174) */
    {1232256u,{%s},
     UINT32_C(0x8c063298),0u,UINT32_C(0x8c0633a4),0u,0u},
    /* Cool Boarders Burrrn (J, T36901M) */
    {1360672u,{%s},
     UINT32_C(0x8c07bb58),0u,UINT32_C(0x8c07bc64),0u,0u},
#endif
};''' % (c(CB1), c(CB2)))
edit(H, '''#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
bool kui_vmu_native_heap_restart_call_image(''', '''#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* docs/cdda-f1-later-round-2b-spec.md 3.2 and 3.3: the DIRECT32 restart
 * rows. Cool Boarders Burrrn's are call rows (above): routine 0. Roadsters'
 * name the restart routine and its load of the one slot. */
static const struct direct_restart_row {
    uint32_t bytes;uint8_t sha256[32];uint32_t slot,routine,routine_load;
} direct_restart_rows[4]={
    /* Cool Boarders Burrrn (J, 6107174) */
    {1232256u,{%s},UINT32_C(0x8c063298),0u,0u},
    /* Cool Boarders Burrrn (J, T36901M) */
    {1360672u,{%s},UINT32_C(0x8c07bb58),0u,0u},
    /* Roadsters (PAL, T22901D 50) */
    {840576u,{%s},UINT32_C(0x8c0156b8),UINT32_C(0x8c015670),UINT32_C(0x8c01568a)},
    /* Roadsters (US, T22901N) */
    {815104u,{%s},UINT32_C(0x8c015538),UINT32_C(0x8c0154f0),UINT32_C(0x8c01550a)},
};
static const struct direct_restart_row *direct_restart_row(const uint8_t sha256[32],uint32_t bytes) {
    for(size_t i=0;i<4u;i++)
        if(direct_restart_rows[i].bytes==bytes && !memcmp(direct_restart_rows[i].sha256,sha256,32u))
            return &direct_restart_rows[i];
    return NULL;
}
bool kui_vmu_native_heap_restart_direct_image(const uint8_t sha256[32],uint32_t image_bytes) {
    return sha256 && direct_restart_row(sha256,image_bytes);
}
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
bool kui_vmu_native_heap_restart_call_image(''' % (c(CB1), c(CB2), c(RE), c(RU)))
edit(H, '''    if(count!=1u || found.family!=KUI_VMU_NATIVE_HEAP_TAIL32) return false;''',
'''#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    /* docs/cdda-f1-later-round-2b-spec.md 3.2: a DIRECT32 allocator for a
     * listed DIRECT32 call row only. */
    const struct direct_restart_row *direct=direct_restart_row(sha256,(uint32_t)n);
    if(count!=1u || (found.family!=KUI_VMU_NATIVE_HEAP_TAIL32 &&
       !(found.family==KUI_VMU_NATIVE_HEAP_DIRECT32 && direct && !direct->routine))) return false;
#else
    if(count!=1u || found.family!=KUI_VMU_NATIVE_HEAP_TAIL32) return false;
#endif''')
edit(H, '''#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
/* The zero tail (docs/cdda-f1-later-round-1-spec.md 3.4): a listed file''', '''#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* Roadsters' restart routine (docs/cdda-f1-later-round-2b-spec.md 3.3), 21
 * instructions; a PC-relative load (Dnxx) is compared by opcode and register.
 * It works the pool out from the cell as the start-up call does, loads the
 * slot into R3 (instruction 13) and jumps through it with ADD #4,R15 in the
 * delay slot, so the initializer returns to the routine's caller. */
static const uint16_t direct_routine_ops[21]={
    0x7ffc,0xd200,0xd300,0x6522,0xd200,0x2539,0xd300,0xd100,0x6032,0xe3e0,0x251b,
    0x202b,0x2039,0xd300,0x6403,0x3508,0x7420,0x2f02,0x75e0,0x432b,0x7f04};
bool kui_vmu_native_heap_restart_routine(const void *image,size_t n,const uint8_t sha256[32],
    const struct kui_vmu_native_heap *h,struct kui_vmu_native_heap_call *out) {
    if(!image || !sha256 || !out || !metadata(h) || n>UINT32_MAX || n!=h->image_bytes ||
       overlaps((uintptr_t)image,n,(uintptr_t)out,sizeof(*out))) return false;
    const struct direct_restart_row *row=direct_restart_row(sha256,(uint32_t)n);
    /* 1. A listed routine row, its one DIRECT32 allocator and its slot. */
    if(!row || !row->routine || h->family!=KUI_VMU_NATIVE_HEAP_DIRECT32 ||
       h->initializer_slot!=row->slot || row->routine_load!=row->routine+26u) return false;
    /* 2. The ordinary proof finds no call: the slot has two loads. */
    struct kui_vmu_native_heap_call ordinary;
    if(call_discover(image,n,h,&ordinary,0u)!=0) return false;
    /* 3. The routine's 21 instructions and its literals. */
    const uint8_t *p=image;size_t at;uint32_t lit[21];
    if(!index(row->routine,h->load,n,42u,&at)) return false;
    for(unsigned i=0;i<21u;i++) {
        const uint16_t op=h16(p+at+2u*i),want=direct_routine_ops[i];
        const bool load=(want&0xf000u)==0xd000u;
        if((load?op&0xff00u:op)!=want) return false;
        lit[i]=load?((row->routine+2u*i+4u)&~3u)+4u*(op&255u):0u;
    }
    size_t c1,c2,k1,k2,k3,cell;
    if(lit[13]!=row->slot || !index(lit[1],h->load,n,4u,&c1) || !index(lit[6],h->load,n,4u,&c2) ||
       !index(lit[2],h->load,n,4u,&k1) || !index(lit[4],h->load,n,4u,&k2) || !index(lit[7],h->load,n,4u,&k3) ||
       h32(p+c1)!=h32(p+c2) || h32(p+k1)!=UINT32_C(0xe0000000) || h32(p+k2)!=UINT32_C(0x80000000) ||
       h32(p+k3)!=UINT32_C(0x0d000000) || !index(h32(p+c1),h->load,n,4u,&cell)) return false;
    /* 4. The start-up call: the ordinary proof with the routine's load
     * excused, as UT's data word is. */
    struct kui_vmu_native_heap_call call;
    if(call_discover(image,n,h,&call,row->routine_load)!=1) return false;
    /* 5. The routine's pool, from the cell's word in the file, is the call's. */
    const uint32_t end=h32(p+cell),base=(end|UINT32_C(0x80000000))&~31u;
    if(base+32u!=call.entry_begin ||
       ((end&UINT32_C(0xe0000000))|UINT32_C(0x0d000000))-base-32u!=call.entry_bytes) return false;
    *out=call;return true;
}
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
/* The zero tail (docs/cdda-f1-later-round-1-spec.md 3.4): a listed file''')
# 4. The record builder: Roadsters' rows where the ordinary proof and the start rows find no call.
R = 'src/core/vmu_native_resolution_cache.c'
edit(R, '''            !(row=rows_asked && kui_vmu_native_heap_start_row(image,n,r->driver.image_sha256,&r->heap,&r->call)):''',
'''            !(row=rows_asked && kui_vmu_native_heap_start_row(image,n,r->driver.image_sha256,&r->heap,&r->call))
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
            /* docs/cdda-f1-later-round-2b-spec.md 3.3: Roadsters' routine rows,
             * where the data-word proof may run beside a rule bit; its record
             * counts as one through the proof pass, as a start row's. */
            && !(routine=(rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&
                 (rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&
                 kui_vmu_native_heap_restart_routine(image,n,r->driver.image_sha256,&r->heap,&r->call))
#endif
            :''')
edit(R, '''    bool row=false;
#endif''', '''    bool row=false;
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    bool routine=false;
#endif
#endif''')
edit(R, '''    if((reviewed || row) && proof) *proof=true;''', '''#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    if(routine && proof) *proof=true;
#endif
    if((reviewed || row) && proof) *proof=true;''')
# 5. The launch check.
G = 'src/apps/games_native_cache.inc'
edit(G, '''#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
    /* A listed late program (docs/cdda-f1-later-round-3-spec.md 3.3), fresh''', '''#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    /* A listed DIRECT32 restart row (docs/cdda-f1-later-round-2b-spec.md
     * 3.6), fresh or stored: only for a reader that publishes bit 22. Any
     * other combined reader's stage binds no row for it, so the game would
     * stop at its second start: K-UI refuses before launch. */
    if(dual && kui_vmu_native_heap_restart_direct_image(work->resolution.driver.image_sha256,
        work->resolution.driver.image_bytes)) {
        if(!kui_native_heap_restart_direct_allowed(package->data,package->info.payload_bytes,dual)) {
            if(log)log("Native reader: the game starts its DIRECT32 heap again; this reader does not follow it");
            native_cache_standalone(boot,map,standalone);
            result=NATIVE_CACHE_UNSUPPORTED;
            goto finished;
        }
        if(log)log("Native reader: second heap start, DIRECT32");
    }
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
    /* A listed late program (docs/cdda-f1-later-round-3-spec.md 3.3), fresh''')
# 6. K-UI's build: the switch on the three objects, and the allowed value on games_retail.o.
edit('Makefile.dc', """build/dc/src/apps/games_retail.o: CPPFLAGS += -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1
""", """build/dc/src/apps/games_retail.o: CPPFLAGS += -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1
# The DIRECT32 restart rows (docs/cdda-f1-later-round-2b-spec.md 3.2 to 3.6):
# K-UI's rows, Roadsters' routine proof and the launch check; admitted only
# for a reader that publishes bit 22. K-UI withdraws them by
# KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED 0, with no new reader.
GUI_RESTART_DIRECT_OBJECTS := build/dc/src/core/vmu_native_heap.o \\
    build/dc/src/core/vmu_native_resolution_cache.o build/dc/src/apps/games_retail.o
$(GUI_RESTART_DIRECT_OBJECTS): CPPFLAGS += -DKUI_NATIVE_HEAP_RESTART_DIRECT=1
$(GUI_RESTART_DIRECT_OBJECTS): Makefile.dc
build/dc/src/apps/games_retail.o: CPPFLAGS += -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1
""")
print('applied')
