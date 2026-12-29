#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CD music study of cause 2 (4 Wheel Thunder): commits 2 and 3 of the page's build spec as a trial. Writes changed copies of
five K-UI source files and one new header into OUT, a scratch copy of TREE's src and include (symlinks do). TREE is only read. Every change
stands behind one switch, KUI_NATIVE_POOL_BUFFERS, and holds addresses, sizes and hashes only.
  native_pool_buffers.h  the two programs (size and SHA-256 of the program that the short start hands over) and what each row
                         states: the controller's call, its two cells and the two buffers; the heap start's inner jumps
  vmu_native_heap.c      two start-up rows; their JSR reaches the initializer through two tail jumps, checked as Marionette
                         Handler 2's row is: outer load and JSR, every inner load, and nothing else that loads either slot
  vmu_native_layout.h,.c layout rule D16 (number 10), a last pass: only a listed program, only when nothing else found a
                         layout; the call, its registers and the loads of both cells' addresses are checked in the program
  games_native_repeat.inc, games_native_cache.inc   the rule's own key text, its lookup, its guard and its name in the log
usage: trial_rows.py TREE OUT"""
import sys
from pathlib import Path
TREE, OUT = Path(sys.argv[1]), Path(sys.argv[2])
PAL = 'fdde6198901e5ad7a01969d4705bb09d42e2f86bfe2bb051bd8ad4ec9e90509d'
US = '0f5136a1634def8045b2e28b6f6273d7d05e351ed1273aaf1371bddfa6bfb25f'
sha = lambda h: '{' + ','.join('0x' + h[i:i + 2] for i in range(0, 64, 2)) + '}'
ON = '#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS\n'


def put(name, text):
    p = OUT / name
    p.unlink(missing_ok=True)
    p.parent.mkdir(parents=True, exist_ok=True)
    p.write_text(text)


def edit(name, *pairs):
    s = (TREE / name).read_text()
    for old, new in pairs:
        assert s.count(old) == 1, (name, s.count(old), old[:90])
        s = s.replace(old, new)
    put(name, s)


put('include/kui/native_pool_buffers.h', f'''/* SPDX-License-Identifier: GPL-3.0-only */
#ifndef KUI_NATIVE_POOL_BUFFERS_H
#define KUI_NATIVE_POOL_BUFFERS_H
#include <stddef.h>
#include <stdint.h>
#include <string.h>
/* 4 Wheel Thunder. The controller's two buffers come from the game's own heap. Its start-up asks for the same blocks in
 * the same order at every start, from a pool with fixed ends, so the addresses never change. The reader's live check
 * compares them with the game's two cells, and with the driver's own records, before it hooks anything. */
#define KUI_POOL_BUFFERS_PAL_SHA {sha(PAL)}
#define KUI_POOL_BUFFERS_US_SHA {sha(US)}
struct kui_native_pool_buffers {{
    uint32_t bytes;uint8_t sha256[32];
    uint32_t call,cell,rx,tx;                              /* the controller's JSR; cell holds RX, cell+4 TX */
    uint32_t relay,relay_load,routine,slot_load,slot;      /* the heap start behind the start-up row's JSR */
}};
static inline const struct kui_native_pool_buffers *kui_native_pool_buffers_image(size_t bytes,const uint8_t sha256[32]) {{
    static const struct kui_native_pool_buffers rows[]={{
        {{3629280u,KUI_POOL_BUFFERS_PAL_SHA,0x8c01b1b4u,0x8c186108u,0x8ce486a0u,0x8ce3c680u,
            0x8c015eb8u,0x8c015ebeu,0x8c01a9e0u,0x8c01a9eeu,0x8c01aa58u}},
        {{3629088u,KUI_POOL_BUFFERS_US_SHA,0x8c01b19cu,0x8c186048u,0x8ce486a0u,0x8ce3c680u,
            0x8c015eb8u,0x8c015ebeu,0x8c01a9c8u,0x8c01a9d6u,0x8c01aa40u}}}};
    for(size_t i=0;i<sizeof(rows)/sizeof(rows[0]);i++)
        if(rows[i].bytes==bytes && sha256 && !memcmp(rows[i].sha256,sha256,32u)) return &rows[i];
    return NULL;
}}
#endif
''')

edit('include/kui/vmu_native_layout.h', (
    "/* The passes `rules` asks for: D2 and D1;", ON +
    '/* Two cells that the program fills from its own heap, for the listed programs only (native_pool_buffers.h). */\n'
    '#define KUI_VMU_NATIVE_LAYOUT_RULE_D16 10u\n#endif\n' "/* The passes `rules` asks for: D2 and D1;"))

ROOT = ON + '''/* Rule D16. The JSR through the register that the literal of the upper wrapper filled at most 16 bytes before it, with R4
 * zero in its delay slot; in the same 16 bytes the code loads the address of each cell; both cells inside the program. */
static unsigned uniform_pool_root(const uint8_t *p,size_t n,uint32_t base,const struct kui_vmu_native_discovery *d,
    uint32_t upper,struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    const struct kui_native_pool_buffers *row=base==0x8c010000u && d->image_bytes==n?
        kui_native_pool_buffers_image(n,d->image_sha256):NULL;
    if(!row) return 0u;
    const size_t call=row->call-base;
    if(call<16u || call>n-4u || (u16(p+call)&0xf0ffu)!=0x400bu || u16(p+call+2u)!=0xe400u) return 0u;
    const unsigned reg=(u16(p+call)>>8)&15u;bool loaded=false,receive=false,send=false;
    for(size_t back=2u;back<=16u;back+=2u) {
        if(target(p,n,base,call-back,reg,upper)) loaded=true;
        for(unsigned at=0;at<15u;at++) {
            if(exact_literal(p,n,base,call-back,at,row->cell)) receive=true;
            if(exact_literal(p,n,base,call-back,at,row->cell+4u)) send=true;
        }
    }
    if(!loaded || !receive || !send || phys(row->cell)<phys(base) || phys(row->cell)-phys(base)>n-8u) return 0u;
    r->input_array=row->cell;r->index_array=row->cell+4u;r->initializer_call=row->call;
    *rx=row->rx;*tx=row->tx;return 1u;
}
#endif
'''
PASS = "    if(variable_found==uniform_found) return false;\n    struct kui_vmu_native_layout chosen="
HOOK = "    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D13 &&\n       (found=uniform_hook_roots(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx))>1u) return false;\n#endif\n"
edit('src/core/vmu_native_layout.c',
     ('#include "kui/vmu_native_layout.h"\n', '#include "kui/vmu_native_layout.h"\n' + ON + '#include "kui/native_pool_buffers.h"\n#endif\n'),
     ("static bool uniform_from_bound(const void *image,size_t n,\n", ROOT + "static bool uniform_from_bound(const void *image,size_t n,\n"),
     (HOOK, HOOK + ON + "    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D16)\n"
      "        found=uniform_pool_root(p,n,base,d,base+(uint32_t)upper_site,&r,&rx,&tx);\n#endif\n"),
     ("#endif\n" + PASS, ON +
      "    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&\n"
      "       d->family==KUI_VMU_NATIVE_FAMILY_UNIFORM_V1 && kui_native_pool_buffers_image(n,d->image_sha256) &&\n"
      "       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,\n"
      "           KUI_VMU_NATIVE_LAYOUT_RULE_D16)))\n        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D16;\n#endif\n#endif\n" + PASS))

ROWS = ON + '''    /* 4 Wheel Thunder (PAL and US), as the short start hands them over: the JSR reaches the initializer through two
     * tail jumps (native_pool_buffers.h). */
    {3629280u,KUI_POOL_BUFFERS_PAL_SHA,0x8c015d80u,0x8c015d82u,0x8c3a6100u,0x00c41860u START_ROW_WHOLE(0u)},
    {3629088u,KUI_POOL_BUFFERS_US_SHA,0x8c015d80u,0x8c015d82u,0x8c3a6040u,0x00c41920u START_ROW_WHOLE(0u)},
#endif
'''
FORM = ON + '''    /* The JSR's target loads the routine's address and jumps; the routine works the pool out in R4 and R5, loads the slot
     * and jumps. Both keep the caller's PR. The inner slot, the one that is hooked, is proved here; the outer load and
     * call below, on a heap whose slot is the outer literal. */
    struct kui_vmu_native_heap wrapped;
    const struct kui_native_pool_buffers *inner=kui_native_pool_buffers_image(n,row->sha256);
    if(inner) {
        uint32_t seen;
        const size_t relay=inner->relay-h->load,jump=inner->relay_load-h->load,
            routine=inner->routine-h->load,load=inner->slot_load-h->load;
        if(h->load!=UINT32_C(0x8c010000) || h->family!=KUI_VMU_NATIVE_HEAP_TAIL32 || h->initializer_slot!=inner->slot ||
           h->initializer_target!=h->initializer || !literal(p,n,h->load,at,1u,&seen) || seen!=inner->relay ||
           !literal(p,n,h->load,jump,1u,&seen) || seen!=inner->routine || jump-relay>8u || h16(p+jump+4u)!=0x412bu ||
           !literal(p,n,h->load,load,3u,&seen) || seen!=h->initializer || load-routine>16u || h16(p+load+8u)!=0x432bu ||
           !row_slot_exclusive(p,n,h,load ROW_LITERAL(ROW_NO_LITERAL))) return false;
        wrapped=*h;wrapped.initializer_target=inner->relay;
        wrapped.initializer_slot=((row->load+4u)&~3u)+4u*(h16(p+at)&255u);h=&wrapped;
    }
#endif
'''
edit('src/core/vmu_native_heap.c',
     ('#include "kui/vmu_native_heap.h"\n', '#include "kui/vmu_native_heap.h"\n' + ON + '#include "kui/native_pool_buffers.h"\n#endif\n'),
     ("#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13\n    /* Lake Masters Pro Dreamcast Plus (C-L kit C).",
      ROWS + "#if defined(KUI_NATIVE_LAKE13) && KUI_NATIVE_LAKE13\n    /* Lake Masters Pro Dreamcast Plus (C-L kit C)."),
     ("    const uint16_t op=h16(p+at);const unsigned reg=(op>>8)&15u;uint32_t target;\n",
      FORM + "    const uint16_t op=h16(p+at);const unsigned reg=(op>>8)&15u;uint32_t target;\n"))

edit('src/apps/games_native_repeat.inc', (
    "    else if(layout_rule)kui_sha256_update(&hash,rule_d1,sizeof(rule_d1));\n", ON +
    "    else if(layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D16)\n"
    "        kui_sha256_update(&hash,\"layout rule D16 1\",sizeof(\"layout rule D16 1\"));\n#endif\n"
    "    else if(layout_rule)kui_sha256_update(&hash,rule_d1,sizeof(rule_d1));\n"))

s = (TREE / 'src/apps/games_native_cache.inc').read_text()
start = "#if KUI_NATIVE_MH2_LAYOUT && KUI_NATIVE_MH2_WRAPPER\n            if(row_image && kui_vmu_native_heap_mh2_image("
end = "            } else\n#endif\n"
assert s.count(start) == 1
i = s.index(start); j = s.index(end, i) + len(end)
branch = s[i:j]
mine = branch.replace("#if KUI_NATIVE_MH2_LAYOUT && KUI_NATIVE_MH2_WRAPPER\n", ON).replace(
    "kui_vmu_native_heap_mh2_image(image_hash,map->boot_bytes)", "kui_native_pool_buffers_image(map->boot_bytes,image_hash)").replace(
    "KUI_VMU_NATIVE_LAYOUT_RULE_D11", "KUI_VMU_NATIVE_LAYOUT_RULE_D16")
assert mine.count("D16") == 2 and mine.count("pool_buffers_image") == 1
s = s[:j] + mine + s[j:]
for old, new in (
        ("#if KUI_NATIVE_ISLAND_PAIR && KUI_NATIVE_EXIT_RULES\n       (kui_vmu_native_exit_pair_image(", ON +
         "       (kui_native_pool_buffers_image(map->boot_bytes,work->resolution.driver.image_sha256) &&\n"
         "        (!dual || !rows_allowed || !proof || layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D16)) ||\n#endif\n"
         "#if KUI_NATIVE_ISLAND_PAIR && KUI_NATIVE_EXIT_RULES\n       (kui_vmu_native_exit_pair_image("),
        ("        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D2?\"D2\":", ON +
         "        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D16?\"D16\":\n#endif\n        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D2?\"D2\":")):
    assert s.count(old) == 1, old[:80]
    s = s.replace(old, new)
s = s[:s.index('#include')] + ON + '#include "kui/native_pool_buffers.h"\n#endif\n' + s[s.index('#include'):]
put('src/apps/games_native_cache.inc', s)
