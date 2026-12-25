# SPDX-License-Identifier: GPL-3.0-only
"""make_r4_proto.py: the pd 1.07 round 4 spec's two K-UI changes as patches on a copy of the tree (a host
prototype, docs/cdda-early-sdk-pd107-round-4-spec.md).

usage: python3 -I make_r4_proto.py TREE [godzilla] [monaco]

TREE is a scratch copy of the accepted source (98e7183e); never the repository. With "godzilla", the
wrapper form for syMalloc 1.01's start-up call (spec 3.3). With "monaco", layout rule D2 as the pd 1.07
layout's last pass and Monaco's start-up row (spec 3.5, 3.6). Both by default. K-UI's log line and store
rule for the wrapper form (spec 3.7) are not in it, so its launch check stores Godzilla's record where the
build will not. The prototype is the reference for the spec's rules, not the build: the build writes its
own code, guards, tests and comments. It prints nothing but "patched" and the parts applied.
"""
import sys

tree = sys.argv[1]
parts = set(sys.argv[2:]) or {"godzilla", "monaco"}


def patch(path, pairs, anchor=None):
    whole = open(path).read()
    head, s = (whole[:whole.index(anchor)], whole[whole.index(anchor):]) if anchor else ("", whole)
    for old, new in pairs:
        assert s.count(old) == 1, (path, old[:60])
        s = s.replace(old, new)
    open(path, "w").write(head + s)


heap = tree + "/src/core/vmu_native_heap.c"
layout = tree + "/src/core/vmu_native_layout.c"
header = tree + "/include/kui/vmu_native_layout.h"
cache = tree + "/src/core/vmu_native_resolution_cache.c"

if "godzilla" in parts:
    # The wrapper form, tried where a slot load into R3 is followed by JMP @R3.
    wrapper = r'''#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
/* Round 4 prototype: syMalloc 1.01's start-up call through a leaf wrapper
 * that records the pool in five words, clears a table of 0x1000 eight-byte
 * entries after them, and tail-jumps to the initializer with a delay-slot
 * pop. The caller's own window supplies R4 and R5, read as call_expression
 * reads a direct call, with the wrapper's entry as the sampled target. */
static bool v101_wrapper(const uint8_t *p,size_t n,const struct kui_vmu_native_heap *h,
    size_t target_load,struct kui_vmu_native_heap_call *out) {
    static const uint16_t code[]={
        0xe600,0x2fe6,0xd300,0x6e63,0x2342,0xd200,0x2252,0xd100,0x2162,0xd300,0x2352,0xd200,0x2262,
        0x9100,0xd700,0x7e01,0x6063,0x63ef,0x2762,0x3313,0x8172,0x8173,0x8ff7,0x7708,0xd300,0x432b,0x6ef6};
    if(!KUI_VMU_NATIVE_HEAP_IS_V101(h->family) || target_load<0x34u || n-target_load<6u) return false;
    const size_t start=target_load-0x30u;
    for(size_t i=0;i<sizeof(code)/sizeof(code[0]);i++) {
        uint16_t op=h16(p+start+2u*i);
        if((code[i]>>12)==0xdu || (code[i]>>12)==9u) op&=0xff00u;
        if(op!=code[i]) return false;
    }
    /* Nothing runs into the entry: zero padding, or an RTS and its slot. */
    if(!((h16(p+start-4u)==0u && h16(p+start-2u)==0u) || h16(p+start-4u)==0x000bu)) return false;
    /* The five words, consecutive; the table after them; the count 0x1000. */
    static const unsigned at_[5]={4u,10u,14u,18u,22u},reg_[5]={3u,2u,1u,3u,2u};
    uint32_t g[5],table;
    for(unsigned i=0;i<5u;i++)
        if(!literal(p,n,h->load,start+at_[i],reg_[i],&g[i]) || g[i]!=g[0]+4u*i) return false;
    if(!literal(p,n,h->load,start+28u,7u,&table) || table!=g[0]+20u) return false;
    {
        const uint32_t pool=h->load+(uint32_t)start+26u+4u+2u*(h16(p+start+26u)&255u);size_t slot;
        if(!index(pool&~3u,h->load,n,4u,&slot) || h16(p+slot+(pool&2u))!=0x1000u) return false;
    }
    const uint32_t end=table+8u*0x1000u;
    if(!span(g[0],end-g[0]) || phys(g[0])<phys(h->load)+n) return false;
    /* One word names the entry; one PC-relative load of it into R0..R3; a
     * JSR through that register within 16 bytes. No branch into the body
     * but the loop's own. */
    const uint32_t entry=h->load+(uint32_t)start,body_end=h->load+(uint32_t)target_load+6u;
    size_t word=0;unsigned words=0;
    for(size_t i=0;i+4u<=n;i+=4u) if(span(h32(p+i),2u) && phys(h32(p+i))==phys(entry)) {word=i;++words;}
    if(words!=1u) return false;
    size_t load=0;unsigned loads=0,reg=0;
    for(size_t i=0;i+2u<=n;i+=2u) {
        const uint16_t op=h16(p+i);
        if((op&0xf000u)!=0xd000u) continue;
        if(phys(((h->load+(uint32_t)i+4u)&~3u)+4u*(op&255u))==phys(h->load+(uint32_t)word)) {
            load=i;reg=(op>>8)&15u;++loads;
        }
    }
    if(loads!=1u || reg>3u) return false;
    size_t call=0;
    for(size_t c=load+2u;c<=load+16u && c+4u<=n;c+=2u) if(h16(p+c)==(0x400bu|(reg<<8))) {call=c;break;}
    if(!call) return false;
    for(size_t i=0;i+2u<=n;i+=2u) {
        const uint16_t op=h16(p+i);int32_t disp;
        if((op>>12)==10u || (op>>12)==11u) disp=(int32_t)((op&4095u)^2048u)-2048;
        else if((op>>8)==0x89u || (op>>8)==0x8bu || (op>>8)==0x8du || (op>>8)==0x8fu) disp=(int8_t)op;
        else continue;
        const uint32_t dest=h->load+(uint32_t)i+4u+2u*(uint32_t)disp;
        if(dest>=entry && dest<body_end && i!=start+0x2cu) return false;
    }
    struct kui_vmu_native_heap via=*h;via.initializer_slot=h->load+(uint32_t)word;via.initializer_target=entry;
    bool resolved=false;uint32_t first=0,bytes=0;
    for(size_t s=call<48u?0u:call-48u;s<=load;s+=2u) {
        uint32_t f,b;
        if(!call_expression(p,n,&via,s,load,call,reg,&f,&b)) continue;
        if(resolved && (f!=first || b!=bytes)) return false;
        first=f;bytes=b;resolved=true;
    }
    /* The window reads neither slot; the wrapper's stores lie below the pool. */
    if(!resolved || phys(end)>phys(first)) return false;
    for(size_t s=call<48u?0u:call-48u;s<=call;s+=2u) {
        const uint16_t op=h16(p+s);
        if((op&0xf000u)==0xd000u && phys(((h->load+(uint32_t)s+4u)&~3u)+4u*(op&255u))==phys(h->initializer_slot))
            return false;
    }
    *out=(struct kui_vmu_native_heap_call){h->load+(uint32_t)target_load,h->load+(uint32_t)call,
        h->load+(uint32_t)call+4u,first,bytes};
    return true;
}
#endif
static int call_discover(const void *image,size_t n,'''
    patch(heap, [
        ("static int call_discover(const void *image,size_t n,", wrapper),
        ("            chosen=tail;continue;\n        }\n#endif\n",
         "            chosen=tail;continue;\n        }\n#endif\n"
         "#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY\n"
         "        struct kui_vmu_native_heap_call wrapped;\n"
         "        if(reg==3u && v101_wrapper(p,n,h,at,&wrapped)) {\n"
         "            if(++found>1u)return -1;\n"
         "            chosen=wrapped;continue;\n"
         "        }\n#endif\n"),
    ])

if "monaco" in parts:
    # The row's program: 1ST_READ.BIN of 753 (games.json), size and SHA-256 as the corpus records them.
    sha = bytes.fromhex("b1d45e4b00d25bc8d037fe8f0a712aa94c23261cbc793af0a87c81facc647815")
    ROW_SHA = [",".join("0x%02x" % b for b in sha[:16]), ",".join("0x%02x" % b for b in sha[16:])]
    # The start-up row for Monaco Grand Prix Racing Simulation 2 (J), and syMalloc 1.01 in line 2.
    patch(heap, [
        ("    /* NFL Blitz 2001 (US, T9712N) */\n",
         "    /* Monaco Grand Prix Racing Simulation 2 (J, T17701M) */\n"
         "    {1678946u,{" + ROW_SHA[0] + ",\n"
         "               " + ROW_SHA[1] + "},\n"
         "     UINT32_C(0x8c0f4814),UINT32_C(0x8c0f481c),UINT32_C(0x8c4a2860),UINT32_C(0x00b5d7a0)},\n"
         "    /* NFL Blitz 2001 (US, T9712N) */\n"),
        ("    if(h->family!=KUI_VMU_NATIVE_HEAP_TAIL32 && h->family!=KUI_VMU_NATIVE_HEAP_DIRECT32) return false;",
         "    if(h->family!=KUI_VMU_NATIVE_HEAP_TAIL32 && h->family!=KUI_VMU_NATIVE_HEAP_DIRECT32\n"
         "#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY\n"
         "       && !KUI_VMU_NATIVE_HEAP_IS_V101(h->family)\n#endif\n"
         "       ) return false;"),
    ])
    # Layout rule D2 as the pd 1.07 layout's last pass, only when asked; the rule reported.
    patch(layout, [
        ("static bool pd107_from_bound(const void *image,size_t n,\n"
         "    const struct kui_vmu_native_discovery *d,struct kui_vmu_native_layout *out) {",
         "static bool pd107_from_bound(const void *image,size_t n,\n"
         "    const struct kui_vmu_native_discovery *d,struct kui_vmu_native_layout *out,bool store,uint32_t *rule) {\n"
         "    uint32_t applied=0u;"),
        ("        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;\n    }\n"
         "    if(found!=1u || !ram(rx,0xc020u,4u) || !ram(tx,0x6020u,4u) || tx-rx!=0xc020u) return false;",
         "        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;\n    }\n"
         "    if(!found && store) for(size_t s=8u;s<n && n-s>=4u;s+=2u) {\n"
         "        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;\n"
         "        if((u16(p+s)&0xf0ffu)!=0x400bu ||\n"
         "           !uniform_store_root(p,n,base,s,base+(uint32_t)api_site,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;\n"
         "        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;\n"
         "        r.initializer_call=base+(uint32_t)s;applied=KUI_VMU_NATIVE_LAYOUT_RULE_D2;if(++found>1u) return false;\n"
         "    }\n"
         "    if(found!=1u || !ram(rx,0xc020u,4u) || !ram(tx,0x6020u,4u) || tx-rx!=0xc020u) return false;"),
        ("    r.version=infile?KUI_VMU_NATIVE_LAYOUT_INFILE_VERSION:KUI_VMU_NATIVE_LAYOUT_VERSION;\n"
         "    *out=r;return true;\n}\n#endif",
         "    r.version=infile?KUI_VMU_NATIVE_LAYOUT_INFILE_VERSION:KUI_VMU_NATIVE_LAYOUT_VERSION;\n"
         "    if(rule) *rule=applied;\n    *out=r;return true;\n}\n#endif"),
        ("    const struct kui_sha256_prefix *source) {\n"
         "    if(!layout_arguments(image,n,driver,out) || object_overlap(image,n,driver,sizeof(*driver))) return false;\n"
         "    struct kui_vmu_native_discovery fresh;\n    struct kui_vmu_native_layout layout;\n"
         "    if(kui_vmu_native_discover_pd107(image,n,load,&fresh,source)!=KUI_VMU_NATIVE_RESOLVED ||\n"
         "       !pd107_from_bound(image,n,&fresh,&layout)) return false;",
         "    const struct kui_sha256_prefix *source,uint32_t rules,uint32_t *rule) {\n"
         "    if(!layout_arguments(image,n,driver,out) || object_overlap(image,n,driver,sizeof(*driver))) return false;\n"
         "    struct kui_vmu_native_discovery fresh;\n    struct kui_vmu_native_layout layout;uint32_t applied=0u;\n"
         "    if(kui_vmu_native_discover_pd107(image,n,load,&fresh,source)!=KUI_VMU_NATIVE_RESOLVED ||\n"
         "       !pd107_from_bound(image,n,&fresh,&layout,(rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12)!=0u,&applied)) return false;\n"
         "    if(rule) *rule=applied;"),
    ], anchor="static bool pd107_timers(")
    patch(header, [
        ("bool kui_vmu_native_discover_layout_pd107(const void *image,size_t bytes,uint32_t load,\n"
         "    struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *,\n"
         "    const struct kui_sha256_prefix *source);",
         "bool kui_vmu_native_discover_layout_pd107(const void *image,size_t bytes,uint32_t load,\n"
         "    struct kui_vmu_native_discovery *,struct kui_vmu_native_layout *,\n"
         "    const struct kui_sha256_prefix *source,uint32_t rules,uint32_t *rule);"),
    ])
    patch(cache, [
        ("       && !(pd107 && kui_vmu_native_discover_layout_pd107(image,n,load,&r->driver,&r->layout,source))",
         "       && !(pd107 && kui_vmu_native_discover_layout_pd107(image,n,load,&r->driver,&r->layout,source,\n"
         "            layout_rules?KUI_VMU_NATIVE_LAYOUT_RULES_D12:0u,layout_rule))"),
    ])
print("patched", " ".join(sorted(parts)))
