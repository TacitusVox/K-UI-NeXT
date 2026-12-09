#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B/D after E1 study: scratch copies of the production exit check, its header, the patch scanner and the layout
proof with the study's candidate rules. A measuring tool, not production code: every rule sits behind a rule bit
or a compile-time switch, and with neither the copies compile to today's decisions.

Exit rules (K-UI's second pass, bit = 1 << (family - 12), study numbering only):
  g  family 18, bit 0x40:  the ordinary pair beside the compact loader (the seventh rule). PROTO_G_CLOSURE=1 also
                           closes the loader's whole body, as family 8 does.
  h  family 19, bit 0x80:  the ordinary pair alone with one restart routine (the relaxed witness below).
  i  family 20, bit 0x100: the ordinary pair, the firmware check and one restart routine.
  j  family 21, bit 0x200: the ordinary pair, the compact loader and the firmware check (rule d's arrangement with
                           the ordinary pair).
  The relaxed restart witness is today's crt_bootstrap without its three placement conditions (the stack 32-aligned
  and 32 bytes below the end of the cleared range, the cleared range starting at the program's end); the stack must
  still be 4-aligned and direct, the range direct and non-empty, the two calls outside the body and the boot load
  the boot entry. PROTO_RESTART_TIGHT=1 keeps the range's two conditions (it starts at the program's end and is
  longer than 32 bytes) and drops only the stack's two.
Census data words (PROTO_CENSUS_ISLANDS=1): in the data-word proof pass only, a census hit at a position no shape
  owns is skipped when the literal island proof holds it as data. PROTO_ISLAND_FFFF=1 also lets that proof take the
  linker's other fill value, 0xffff, as the island's alignment halfword (for the census question only).
Any alignment halfword (PROTO_ALIGN_ANY=1): every island proof, the windows' and the census's, takes an unread
  alignment halfword of any value (Virtual-On US's question; it does not settle it).
Layout (PROTO_D3=1, PROTO_D4=1): a final pass of the uniform proof, asked for only with the layout rules: D3 takes
  raw buffers of any alignment (the SDK rounds both up to 32 bytes), D4 counts a second root with the same two raw
  buffers as the first, not as a second root. The reader's binding takes D3's records only with PROTO_D3 as well.
usage: python3 -I make_bd_proto.py REPO OUT_DIR   (writes OUT_DIR/{vmu_native_exit.c,vmu_native_firmware_exit.inc,
       vmu_native_patch.c,vmu_native_layout.c,include/kui/vmu_native_exit.h})"""
import os, sys
repo, out = sys.argv[1], sys.argv[2]
os.makedirs(os.path.join(out, 'include', 'kui'), exist_ok=True)
def edit(src, dst, pairs):
    text = open(os.path.join(repo, src)).read()
    for old, new in pairs:
        assert text.count(old) == 1, (src, old[:80])
        text = text.replace(old, new)
    open(os.path.join(out, dst), 'w').write(text)

# ---- the header: four study families and their rows
edit('include/kui/vmu_native_exit.h', 'include/kui/vmu_native_exit.h', [
 ('#define KUI_VMU_NATIVE_EXIT_RULE_FIRST KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY\n'
  '#define KUI_VMU_NATIVE_EXIT_RULE_LAST KUI_VMU_NATIVE_EXIT_PVR_CLEAR_POOL\n',
  '/* Study families (docs/cdda-groups-b-d-after-e1-study.md): a measuring prototype, not production numbering. */\n'
  '#define KUI_VMU_NATIVE_EXIT_PAIR_COMPACT 18u\n'
  '#define KUI_VMU_NATIVE_EXIT_PAIR_RESTART 19u\n'
  '#define KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART 20u\n'
  '#define KUI_VMU_NATIVE_EXIT_PAIR_COMPACT_FIRMWARE 21u\n'
  '#define KUI_VMU_NATIVE_EXIT_RULE_FIRST KUI_VMU_NATIVE_EXIT_PVR_PAIR_ONLY\n'
  '#define KUI_VMU_NATIVE_EXIT_RULE_LAST KUI_VMU_NATIVE_EXIT_PAIR_COMPACT_FIRMWARE\n'),
 ('        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PVRPAIR|THUNK112)     /* 17 */\n',
  '        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PVRPAIR|THUNK112),    /* 17 */\n'
  '        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,FOURTH,PAIR48|COMPACT),      /* 18 g */\n'
  '        KUI_EXIT_SHAPE_WORD(3u,THIRD|THUNK|FOURTH,THUNK|FOURTH,PAIR48),        /* 19 h */\n'
  '        KUI_EXIT_SHAPE_WORD(4u,THIRD|THUNK|FOURTH,THUNK,PAIR48),               /* 20 i */\n'
  '        KUI_EXIT_SHAPE_WORD(4u,THIRD|THUNK|FOURTH,0u,PAIR48|COMPACT)           /* 21 j */\n'),
])

# ---- the patch scanner: the island proof asked about one halfword, for the census
edit('src/core/vmu_native_patch.c', 'vmu_native_patch.c', [
 ('static bool island_shape(const uint8_t *p,uint32_t bytes,uint32_t load,uint32_t at,struct island *s) {\n',
  '#ifndef PROTO_ALIGN_ANY\n#define PROTO_ALIGN_ANY 0\n#endif\n'
  'static int proto_ffff;\n'
  'static bool island_shape(const uint8_t *p,uint32_t bytes,uint32_t load,uint32_t at,struct island *s) {\n'),
 ('               (halfword(p+pos)==0x0009u || !halfword(p+pos)) && !island_read(s,pos)) pos+=2u;\n',
  '               (halfword(p+pos)==0x0009u || !halfword(p+pos) || (proto_ffff && halfword(p+pos)==0xffffu) ||\n'
  '                PROTO_ALIGN_ANY) &&\n'
  '               !island_read(s,pos)) pos+=2u;\n'),
 ('bool kui_vmu_native_patch_no_interior(const void *image,size_t bytes,uint32_t load,\n',
  '#if KUI_VMU_NATIVE_PATCH_ISLANDS\n'
  'bool kui_proto_island_word(const void *image,size_t bytes,uint32_t load,uint32_t at,int ffff) {\n'
  '    uint32_t first,last;proto_ffff=ffff;\n'
  '    bool data=island_proof(image,(uint32_t)bytes,load,at,NULL,NULL,0u,&first,&last);\n'
  '    proto_ffff=0;return data;\n'
  '}\n'
  '#endif\n'
  'bool kui_vmu_native_patch_no_interior(const void *image,size_t bytes,uint32_t load,\n'),
])

# ---- the firmware include: census hits proved data are skipped
edit('src/core/vmu_native_firmware_exit.inc', 'vmu_native_firmware_exit.inc', [
 ('                if(selected==SIZE_MAX || (at!=selected+16u && at!=selected+24u)) return -1;\n',
  '                if(selected==SIZE_MAX || (at!=selected+16u && at!=selected+24u)) {\n'
  '                    if(proto_census_data(p,bytes,load,at)) continue;\n'
  '                    return -1;\n'
  '                }\n'),
 ('                at!=pair+pair_shape->boot)) return -1;\n',
  '                at!=pair+pair_shape->boot)) {if(proto_census_data(p,bytes,load,at)) continue;return -1;}\n'),
])

# ---- the exit check
EXIT = [
 # census data words, shared by every census
 ('struct exit_shape {uint32_t second,vector,boot,vector_loads[3];};\n',
  'struct exit_shape {uint32_t second,vector,boot,vector_loads[3];};\n'
  '#ifndef PROTO_CENSUS_ISLANDS\n#define PROTO_CENSUS_ISLANDS 0\n#endif\n'
  '#ifndef PROTO_ISLAND_FFFF\n#define PROTO_ISLAND_FFFF 0\n#endif\n'
  '#ifndef PROTO_G_CLOSURE\n#define PROTO_G_CLOSURE 0\n#endif\n'
  '#ifndef PROTO_RESTART_TIGHT\n#define PROTO_RESTART_TIGHT 0\n#endif\n'
  'bool kui_proto_island_word(const void *,size_t,uint32_t,uint32_t,int);\n'
  'static bool proto_islands;unsigned kui_proto_data_words;\n'
  'static bool proto_census_data(const uint8_t *p,size_t bytes,uint32_t load,size_t at) {\n'
  '#if PROTO_CENSUS_ISLANDS && KUI_NATIVE_EXIT_RULES\n'
  '    if(proto_islands && kui_proto_island_word(p,bytes,load,(uint32_t)at,PROTO_ISLAND_FFFF)) {\n'
  '        ++kui_proto_data_words;return true;\n'
  '    }\n'
  '#endif\n'
  '    (void)p;(void)bytes;(void)load;(void)at;return false;\n'
  '}\n'),
 ('            if(at!=pair && at!=pair+16u) return false;\n',
  '            if(at!=pair && at!=pair+16u) {if(proto_census_data(p,bytes,load,at)) continue;return false;}\n'),
 ('            if(exec==SIZE_MAX || at!=exec+EXIT_RULES_PICK(boot,78u)) return false;\n',
  '            if(exec==SIZE_MAX || at!=exec+EXIT_RULES_PICK(boot,78u)) {if(proto_census_data(p,bytes,load,at)) continue;return false;}\n'),
 ('               at!=pair+pair_shape->vector_loads[2]) return false;\n',
  '               at!=pair+pair_shape->vector_loads[2]) {if(proto_census_data(p,bytes,load,at)) continue;return false;}\n'),
 ('               (crt==SIZE_MAX || at!=crt+36u)) return false;\n',
  '               (crt==SIZE_MAX || at!=crt+36u)) {if(proto_census_data(p,bytes,load,at)) continue;return false;}\n'),
 # the relaxed restart witness, after the present one
 ('/* Entry interception covers every execution of this restart body, not just\n',
  '/* Study: the present witness without its placement conditions. */\n'
  'static bool crt_restart_relaxed(const uint8_t *p,size_t bytes,uint32_t load,size_t at) {\n'
  '    static const struct witness w[]={\n'
  '        {0,0x006a},{2,0xc906},{4,0x406a},{8,0x6f02},\n'
  '        {14,0xe000},{16,0x6303},{18,0xa002},{20,0x3548},\n'
  '        {22,0x0434},{24,0x7001},{26,0x3507},{28,0x89fb},\n'
  '        {32,0x400b},{34,0x0009},{38,0x400b},{40,0x0009},\n'
  '        {44,0x400b},{46,0x0009},{48,0xaffe},{50,0x0009}\n'
  '    };\n'
  '    if(bytes-at<0x4cu || !WORDS(p,at,w) || (u16(p+at+6u)&0xff00u)!=0xc700u) return false;\n'
  '    uint32_t stack_slot=((load+(uint32_t)at+10u)&~3u)+4u*(u16(p+at+6u)&255u);\n'
  '    if(stack_slot!=load+(uint32_t)at+0x40u) return false;\n'
  '    uint32_t stack=u32(p+at+0x40u),slot,begin,end,initialize,cleanup;\n'
  '    if(!literal(p,bytes,load,at+10u,5u,&slot,&end) || slot!=load+(uint32_t)at+0x48u ||\n'
  '       !literal(p,bytes,load,at+12u,4u,&slot,&begin) || slot!=load+(uint32_t)at+0x44u ||\n'
  '       !direct(begin) || !direct(end) || !direct(stack) || (stack&3u) ||\n'
  '       (begin&UINT32_C(0xe0000000))!=(end&UINT32_C(0xe0000000)) || physical(end)<=physical(begin) ||\n'
  '       (PROTO_RESTART_TIGHT && (physical(begin)!=physical(load)+(uint32_t)bytes ||\n'
  '                                physical(end)<=physical(begin)+32u)) ||\n'
  '       !code_at(p,bytes,load,at+30u,0u,at+0x3cu,&initialize) ||\n'
  '       !value_at(p,bytes,load,at+36u,0u,at+0x34u,UINT32_C(0x8c008300)) ||\n'
  '       !code_at(p,bytes,load,at+42u,0u,at+0x38u,&cleanup)) return false;\n'
  '    uint32_t first=physical(load)+(uint32_t)at,last=first+0x4cu;\n'
  '    return !(physical(initialize)>=first && physical(initialize)<last) &&\n'
  '        !(physical(cleanup)>=first && physical(cleanup)<last);\n'
  '}\n'
  '/* Entry interception covers every execution of this restart body, not just\n'),
 ('    const bool islands=(rules&EXIT_RULES_ISLANDS)!=0u;\n',
  '    const bool islands=(rules&EXIT_RULES_ISLANDS)!=0u;\n'
  '    proto_islands=islands;\n'
  '    bool ordinary_compact=false,proto_census=false,proto_no_thunk=false;\n'),
 # g and j: the compact loader beside the ordinary pair
 ('        if(matched) {exec=at;exec_shape=shape;if(++count>1u) return false;}\n',
  '        bool proto_compact=false;\n'
  '        if(!matched && !pvr && (rules&(EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT)|\n'
  '               EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT_FIRMWARE))) &&\n'
  '           u16(p+at+2u)==UINT16_C(0x4f22) && u16(p+at+4u)==UINT16_C(0x7ff4) &&\n'
  '           exec_compact(p,bytes,load,at,&shape) &&\n'
  '           (!PROTO_G_CLOSURE || exec_compact_no_external_interiors(p,bytes,load,at))) matched=proto_compact=true;\n'
  '        if(matched) {exec=at;exec_shape=shape;ordinary_compact=proto_compact;if(++count>1u) return false;}\n'),
 ('        fourth=firmware_entry;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PVR_COMPACT_FIRMWARE);\n    }\n#endif\n',
  '        fourth=firmware_entry;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PVR_COMPACT_FIRMWARE);\n    }\n'
  '    if(count==1u && ordinary_compact) {\n'
  '        size_t firmware_entry=SIZE_MAX;int answer=0;\n'
  '        if(rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT_FIRMWARE))\n'
  '            answer=firmware_exit_extra(p,bytes,load,pair,false,false,&pair_shape,&firmware_entry,\n'
  '                exec+exec_shape.boot,islands);\n'
  '        if(answer>0) {\n'
  '            if(!firmware_exit_no_crt(p,bytes)) return false;\n'
  '            fourth=firmware_entry;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT_FIRMWARE);\n'
  '        } else if(rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT)) used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_COMPACT);\n'
  '        else return false;\n'
  '    }\n'
  '#endif\n'),
 # h and i: one restart routine beside the ordinary pair with no loader
 ('    if(!count && !loader_prologue) {\n        size_t firmware_entry=SIZE_MAX;\n'
  '        int capability=firmware_exit_extra(p,bytes,load,pair,false,pvr,&pair_shape,&firmware_entry\n'
  '            EXIT_RULES_VALUE(SIZE_MAX) EXIT_RULES_VALUE(islands));\n'
  '        if(capability<0) return false;\n'
  '        if(capability) {\n'
  '            if(!firmware_exit_no_crt(p,bytes)) return false;\n',
  '    if(!count && !loader_prologue) {\n        size_t firmware_entry=SIZE_MAX;\n'
  '        size_t proto_crt=SIZE_MAX;\n'
  '#if KUI_NATIVE_EXIT_RULES\n'
  '        if(!pvr && (rules&(EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_RESTART)|\n'
  '               EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART)))) {\n'
  '            unsigned m=0u;\n'
  '            for(size_t at=0;at+0x4cu<=bytes;at+=4u) if(crt_prologue(p,bytes,at)) {if(++m>1u) return false;proto_crt=at;}\n'
  '            if(m && (!crt_restart_relaxed(p,bytes,load,proto_crt) ||\n'
  '                     !crt_no_external_interiors(p,bytes,load,proto_crt))) return false;\n'
  '        }\n'
  '#endif\n'
  '        int capability=firmware_exit_extra(p,bytes,load,pair,false,pvr,&pair_shape,&firmware_entry\n'
  '            EXIT_RULES_VALUE(proto_crt==SIZE_MAX?SIZE_MAX:proto_crt+36u) EXIT_RULES_VALUE(islands));\n'
  '        if(capability<0) return false;\n'
  '        if(capability && proto_crt!=SIZE_MAX) {\n'
  '            if(!(rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART))) return false;\n'
  '            used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART);fourth=proto_crt;\n'
  '            exec=firmware_entry;firmware=true;\n'
  '            exec_shape=(struct exec_shape){KUI_VMU_NATIVE_EXIT_FIRMWARE_CHECK,0u,0u};\n'
  '        } else if(!capability && proto_crt!=SIZE_MAX) {\n'
  '            if(!(rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_RESTART))) return false;\n'
  '            used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_PAIR_RESTART);proto_census=proto_no_thunk=true;\n'
  '            exec=proto_crt;exec_shape=(struct exec_shape){KUI_VMU_NATIVE_EXIT_PAIR_RESTART,0u,0u};\n'
  '        } else if(capability) {\n'
  '            if(!firmware_exit_no_crt(p,bytes)) return false;\n'),
 ('    bool ordinary_consumers=firmware || EXIT_RULES_PICK(fourth!=SIZE_MAX ||,)\n',
  '    bool ordinary_consumers=firmware || proto_census || EXIT_RULES_PICK(fourth!=SIZE_MAX ||,)\n'),
 ('        .exec_thunk=terminal_table||firmware?0u:\n',
  '        .exec_thunk=terminal_table||firmware||proto_no_thunk?0u:\n'),
]
edit('src/core/vmu_native_exit.c', 'vmu_native_exit.c', EXIT)

# ---- the layout proof: D3 and D4 in a final pass of their own
edit('src/core/vmu_native_layout.c', 'vmu_native_layout.c', [
 ('static bool uniform_from_bound(const void *image,size_t n,\n',
  '#ifndef PROTO_D3\n#define PROTO_D3 0\n#endif\n#ifndef PROTO_D4\n#define PROTO_D4 0\n#endif\n'
  'static bool proto_pass;unsigned kui_proto_layout_rule;\n'
  'static bool uniform_from_bound(const void *image,size_t n,\n'),
 ('        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;\n'
  '        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;\n    }\n'
  '    /* Existing complete roots keep their exact metadata. Only an image\n',
  '        if(PROTO_D4 && proto_pass && found==1u && raw_rx==rx && raw_tx==tx) {kui_proto_layout_rule|=4u;continue;}\n'
  '        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;\n'
  '        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;\n    }\n'
  '    /* Existing complete roots keep their exact metadata. Only an image\n'),
 ('    if(found!=1u || !ram(rx,0xc020u,4u) || !ram(tx,0x6020u,4u)) return false;\n',
  '    const uint32_t proto_align=PROTO_D3 && proto_pass?1u:4u;\n'
  '    if(found==1u && proto_align==1u && (!ram(rx,0xc020u,4u) || !ram(tx,0x6020u,4u))) kui_proto_layout_rule|=8u;\n'
  '    if(found!=1u || !ram(rx,0xc020u,proto_align) || !ram(tx,0x6020u,proto_align)) return false;\n'),
 ('    if(variable_found==uniform_found) return false;\n',
  '    if(rules && (PROTO_D3 || PROTO_D4) && !variable_found && !uniform_found) {\n'
  '        proto_pass=true;kui_proto_layout_rule=0u;\n'
  '        uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false);\n'
  '        proto_pass=false;\n'
  '        if(uniform_found) applied=0x80u|kui_proto_layout_rule;\n'
  '    }\n'
  '    if(variable_found==uniform_found) return false;\n'),
 ('    if(uniform) {SPAN(l->index_array,4u,4u);SPAN(l->input_values[0],0xc020u,4u);SPAN(l->indices[0],0x6020u,4u);}\n',
  '    if(uniform) {SPAN(l->index_array,4u,4u);SPAN(l->input_values[0],0xc020u,PROTO_D3?1u:4u);\n'
  '        SPAN(l->indices[0],0x6020u,PROTO_D3?1u:4u);}\n'),
])
print('wrote', out)
