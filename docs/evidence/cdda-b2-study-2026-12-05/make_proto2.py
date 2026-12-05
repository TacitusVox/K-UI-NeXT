# Study tool (B2): scratch copies of the exit record header and of the record code with the six record forms
# the study proposes (exit families 12-17, record kind 6). Nothing here is a build for delivery.
# usage: python3 -I make_proto2.py REPO OUTDIR      (writes OUTDIR/kui/vmu_native_exit.h, OUTDIR/vmu_native_resolution_cache.c)
import sys, pathlib
repo, out = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
def rep(text, old, new, count=1):
    assert text.count(old)==count, (old, text.count(old))
    return text.replace(old, new)
h = (repo/'include/kui/vmu_native_exit.h').read_text()
h = rep(h, '#define KUI_VMU_NATIVE_EXIT_ENTRIES 4u',
'''/* B2 study prototype: one family per candidate rule. */
#define KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY 12u
#define KUI_VMU_NATIVE_EXIT_PVR_PAIR_LOADER 13u
#define KUI_VMU_NATIVE_EXIT_EARLY_LOADER 14u
#define KUI_VMU_NATIVE_EXIT_PVR_COMPACT_FIRMWARE 15u
#define KUI_VMU_NATIVE_EXIT_FAMILY_FILL 16u
#define KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL 17u
#define KUI_VMU_NATIVE_EXIT_ENTRIES 4u''')
h = rep(h, '    enum { THIRD=1u,THUNK=2u,FOURTH=4u,PAIRED=512u,COMPACT=1024u };',
           '    enum { THIRD=1u,THUNK=2u,FOURTH=4u,PAIRED=512u,COMPACT=1024u,\n'
           '        PVRPAIR=2048u,THUNK106=4096u,PAIR48=8192u,THUNK112=16384u };')
h = rep(h, '''        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,THUNK|FOURTH,PAIRED)
    };''',
'''        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,THUNK|FOURTH,PAIRED),
        KUI_EXIT_SHAPE_WORD(2u,THIRD|THUNK|FOURTH,THIRD|THUNK|FOURTH,PVRPAIR), /* 12 PVR pair alone */
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PVRPAIR|THUNK106),    /* 13 PVR pair, ordinary loader */
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PAIRED|THUNK106),     /* 14 early pair, ordinary loader */
        KUI_EXIT_SHAPE_WORD(4u,THIRD|THUNK|FOURTH,0u,PVRPAIR|COMPACT),         /* 15 PVR pair, compact loader, firmware check */
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PAIR48|THUNK106),     /* 16 ordinary pair and loader, ffff fill */
        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PVRPAIR|THUNK112)     /* 17 PVR pair and loader, pool word */
    };''')
h = rep(h, '    return !(shape&COMPACT) || e->exec_thunk==e->entries[2]+76u;',
'''    if((shape&PVRPAIR) && (!e->entries[0] || e->entries[1]!=e->entries[0]+54u)) return false;
    if((shape&PAIR48) && (!e->entries[0] || e->entries[1]!=e->entries[0]+48u)) return false;
    if((shape&THUNK106) && e->exec_thunk!=e->entries[2]+106u) return false;
    if((shape&THUNK112) && e->exec_thunk!=e->entries[2]+112u) return false;
    return !(shape&COMPACT) || e->exec_thunk==e->entries[2]+76u;''')
h = rep(h, '        e->family==KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_LITERAL_POOL) && !i?8u:12u;',
           '        e->family==KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_LITERAL_POOL ||\n'
           '        e->family==KUI_VMU_NATIVE_EXIT_EARLY_LOADER) && !i?8u:12u;')
(out/'kui').mkdir(parents=True, exist_ok=True)
(out/'kui/vmu_native_exit.h').write_text(h)
c = (repo/'src/core/vmu_native_resolution_cache.c').read_text()
c = rep(c, '      KIND_EXTENDED_SDK=5u};', '      KIND_EXTENDED_SDK=5u,KIND_EXIT_RULES=6u};')
c = rep(c, '    if(kui_vmu_native_extended_sdk_proof(r))return KIND_EXTENDED_SDK;',
           '    if(r->exits.family>=KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY)return KIND_EXIT_RULES;\n'
           '    if(kui_vmu_native_extended_sdk_proof(r))return KIND_EXTENDED_SDK;')
c = rep(c, 'get32(p+20u)!=KIND_ARENA_LEASE && get32(p+20u)!=KIND_TAIL_INITIALIZER && get32(p+20u)!=KIND_EXTENDED_SDK)) return false;',
           'get32(p+20u)!=KIND_ARENA_LEASE && get32(p+20u)!=KIND_TAIL_INITIALIZER && get32(p+20u)!=KIND_EXTENDED_SDK &&\n'
           '        get32(p+20u)!=KIND_EXIT_RULES)) return false;')
(out/'vmu_native_resolution_cache.c').write_text(c)
print('written')
