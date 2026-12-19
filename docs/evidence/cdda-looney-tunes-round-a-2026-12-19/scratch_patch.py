# SPDX-License-Identifier: GPL-3.0-only
# Step 0 of docs/cdda-looney-tunes-round-a-spec.md: applies the two proposed K-UI rules to a SCRATCH copy of the
# K-UI tree (never committed): layout rule D13 (the uniform root as a hook function's whole entry, under
# KUI_NATIVE_HOOK_ENTRY_ROOT) and exit widening E2 (rule h's BSS clear may begin inside the image when every byte
# from there to the image end is zero, under KUI_NATIVE_CRT_ZERO_BSS). Each switch defaults to 0 here; the run
# passes both through a copy of the K-UI make log (make_log.py). usage: python3 -I scratch_patch.py TREE
import sys
T = sys.argv[1]

def edit(path, pairs):
    f = T + '/' + path
    s = open(f).read()
    for old, new in pairs:
        assert s.count(old) == 1, (path, old[:60])
        s = s.replace(old, new)
    open(f, 'w').write(s)

# 1. The rule's number (after D10's 8u).
edit('include/kui/vmu_native_layout.h', [(
"#define KUI_VMU_NATIVE_LAYOUT_RULE_D9 5u\n",
"#define KUI_VMU_NATIVE_LAYOUT_RULE_D9 5u\n"
"#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT\n"
"#define KUI_VMU_NATIVE_LAYOUT_RULE_D13 9u\n"
"#endif\n")])

# 2. The root, its "entered only at its first instruction" proof, and its own last pass.
edit('src/core/vmu_native_layout.c', [(
"/* Rule D9's pass: every entry root from offset 12,",
"#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT\n"
"/* Rule D13: no aligned image word names an address inside [entry+2,end),\n"
" * no PC-relative branch targets one, and at least one word names the entry. */\n"
"static bool entered_at_entry(const uint8_t *p,size_t n,uint32_t base,size_t entry,size_t end) {\n"
"    uint32_t first=phys(base+(uint32_t)entry),last=phys(base+(uint32_t)end);unsigned named=0;\n"
"    for(size_t s=0;s+2u<=n;s+=2u) {\n"
"        uint16_t op=u16(p+s);int32_t d=0;bool branch=false;\n"
"        if((op&0xe000u)==0xa000u) {d=(int32_t)((op&4095u)^2048u)-2048;branch=true;}\n"
"        else if((op&0xff00u)==0x8900u || (op&0xff00u)==0x8b00u || (op&0xff00u)==0x8d00u ||\n"
"                (op&0xff00u)==0x8f00u) {d=(int32_t)((op&255u)^128u)-128;branch=true;}\n"
"        if(branch) {uint32_t t=phys(base+(uint32_t)s+4u+(uint32_t)(2*d));if(t>first && t<last) return false;}\n"
"        if(!((base+(uint32_t)s)&3u) && s+4u<=n) {\n"
"            uint32_t v=u32(p+s),t=phys(v),area=v&0xe0000000u;\n"
"            if(area!=0x80000000u && area!=0xa0000000u) continue;\n"
"            if(t==first) ++named; else if(t>first && t<last) return false;\n"
"        }\n"
"    }\n"
"    return named!=0u;\n"
"}\n"
"/* Rule D13: MOV.L @(d,PC),R6; MOV.L @(d,PC),R5; STS.L PR,@-R15;\n"
" * MOV.L @(d,PC),Rt (the upper wrapper); JSR @Rt; MOV #0,R4. Rt is R0 to R3. */\n"
"static bool uniform_hook_root(const uint8_t *p,size_t n,uint32_t base,size_t call,\n"
"    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {\n"
"    if(call<8u || call>n || n-call<4u || (u16(p+call)&0xf0ffu)!=0x400bu) return false;\n"
"    unsigned t=(u16(p+call)>>8)&15u;\n"
"    if(t>3u || u16(p+call-4u)!=0x4f22u || u16(p+call+2u)!=0xe400u ||\n"
"       !literal(p,n,base,call-8u,6u,tx) || !literal(p,n,base,call-6u,5u,rx) ||\n"
"       !target(p,n,base,call-2u,t,upper) || !entered_at_entry(p,n,base,call-8u,call+4u)) return false;\n"
"    *tx_slot=((base+(uint32_t)call-4u)&~3u)+4u*(u16(p+call-8u)&255u);\n"
"    *rx_slot=((base+(uint32_t)call-2u)&~3u)+4u*(u16(p+call-6u)&255u);\n"
"    return true;\n"
"}\n"
"static unsigned uniform_hook_roots(const uint8_t *p,size_t n,uint32_t base,uint32_t upper,\n"
"    struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {\n"
"    unsigned found=0;\n"
"    KUI_SCAN_FOR(size_t,s,8u,s<n && n-s>=4u,2u,KUI_SCAN_JSR,p,n,(u16(p+s)&0xf0ffu)==0x400bu) {\n"
"        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;\n"
"        if((u16(p+s)&0xf0ffu)!=0x400bu || !uniform_hook_root(p,n,base,s,upper,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;\n"
"        r->input_array=rx_at;*rx=raw_rx;r->index_array=tx_at;*tx=raw_tx;\n"
"        r->initializer_call=base+(uint32_t)s;if(++found>1u) return found;\n"
"    }\n"
"    return found;\n"
"}\n"
"#endif\n"
"/* Rule D9's pass: every entry root from offset 12,"), (
"       (found=uniform_entry_roots(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx))>1u) return false;\n",
"       (found=uniform_entry_roots(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx))>1u) return false;\n"
"#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT\n"
"    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D13 &&\n"
"       (found=uniform_hook_roots(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx))>1u) return false;\n"
"#endif\n"), (
"           KUI_VMU_NATIVE_LAYOUT_RULE_D9)))\n        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D9;\n",
"           KUI_VMU_NATIVE_LAYOUT_RULE_D9)))\n        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D9;\n"
"#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT\n"
"    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&\n"
"       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,\n"
"           KUI_VMU_NATIVE_LAYOUT_RULE_D13)))\n"
"        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D13;\n"
"#endif\n")])

# 3. Records whose layout came from D13, or whose exit came through E2, are never stored for a repeat launch
#    (as a record with both an allocator and a layout rule today), so the rule-key lists and every other
#    program's asked keys stay as they are, and a K-UI with either switch at 0 never finds such a record.
edit('src/apps/games_native_cache.inc', [(
"        if(repeat && !hit && !allow_persistent_cache && !(allocator && layout_rule) &&\n",
"        if(repeat && !hit && !allow_persistent_cache && !(allocator && layout_rule) &&\n"
"#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT\n"
"           layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D13 &&\n"
"#endif\n"
"#if defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS\n"
"           !kui_vmu_native_exit_crt_zero_bss(boot,program_bytes,&work->resolution.exits) &&\n"
"#endif\n"), (
"        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D9?\"D9\":\"D4\");\n",
"#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT\n"
"        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D13?\"D13\":\n"
"#endif\n"
"        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D9?\"D9\":\"D4\");\n")])
edit('include/kui/vmu_native_exit.h', [(
"bool kui_vmu_native_exit_discover(const void *image,size_t bytes,uint32_t load,\n",
"#if defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS\n"
"/* E2: whether a family 19 or 20 record's restart routine clears from inside the image. */\n"
"bool kui_vmu_native_exit_crt_zero_bss(const void *image,size_t bytes,const struct kui_vmu_native_exit *);\n"
"#endif\n"
"bool kui_vmu_native_exit_discover(const void *image,size_t bytes,uint32_t load,\n")])

# 4. E2: rule h's (and i's) relaxed check only; the reader's build (no KUI_NATIVE_EXIT_RULES) is untouched.
edit('src/core/vmu_native_exit.c', [(
"static bool crt_bootstrap(const uint8_t *p,size_t bytes,uint32_t load,size_t at\n",
"#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS\n"
"/* E2: the clear begins inside the image and every byte from there to the end is zero. */\n"
"static bool crt_zero_bss(const uint8_t *p,size_t bytes,uint32_t load,uint32_t begin) {\n"
"    if(physical(begin)<=physical(load) || physical(begin)>=physical(load)+(uint32_t)bytes) return false;\n"
"    for(size_t i=physical(begin)-physical(load);i<bytes;i++) if(p[i]) return false;\n"
"    return true;\n"
"}\n"
"bool kui_vmu_native_exit_crt_zero_bss(const void *image,size_t bytes,const struct kui_vmu_native_exit *e) {\n"
"    if(!image || !e || (e->family!=KUI_VMU_NATIVE_EXIT_PAIR_RESTART && e->family!=KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART))\n"
"        return false;\n"
"    uint32_t entry=e->entries[e->family==KUI_VMU_NATIVE_EXIT_PAIR_RESTART?2u:3u];\n"
"    if(physical(entry)<physical(e->load) || physical(entry)-physical(e->load)>bytes || bytes-(physical(entry)-physical(e->load))<0x48u)\n"
"        return false;\n"
"    return physical(u32((const uint8_t *)image+(physical(entry)-physical(e->load))+0x44u))!=physical(e->load)+(uint32_t)bytes;\n"
"}\n"
"#endif\n"
"static bool crt_bootstrap(const uint8_t *p,size_t bytes,uint32_t load,size_t at\n"), (
"       physical(begin)!=physical(load)+(uint32_t)bytes ||\n",
"#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS\n"
"       (physical(begin)!=physical(load)+(uint32_t)bytes && !(relaxed && crt_zero_bss(p,bytes,load,begin))) ||\n"
"#else\n"
"       physical(begin)!=physical(load)+(uint32_t)bytes ||\n"
"#endif\n")])
print('patched')
