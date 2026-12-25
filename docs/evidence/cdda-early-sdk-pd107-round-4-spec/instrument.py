# SPDX-License-Identifier: GPL-3.0-only
"""instrument.py: trace points for the pd 1.07 round 4 spec's 3.1 (which check refuses each program).

usage: python3 -I instrument.py TREE

TREE is a scratch copy of the accepted source (98e7183e, e.g. `git archive 98e7183e`); never the repository.
Adds stderr lines ("TRACE ...") to K-UI's record builder (discover()), the pd 1.07 layout's root search
(pd107_from_bound()) and the start-up call proof (call_discover()). They name addresses, counts and the
refusing check only; no program bytes. With -DSCRATCH_PD107_D2 (trace.sh's EXTRA_DEF) the pd 1.07 layout
also tries layout rule D2's store-slot root where the first form finds none: the what-if of spec 3.1.
"""
import sys, re
T = sys.argv[1]
def patch(path, pairs, anchor=None):
    whole = open(path).read()
    if anchor:
        i = whole.index(anchor); head, s = whole[:i], whole[i:]
    else:
        head, s = '', whole
    for old, new in pairs:
        if anchor and s.count(old) > 1:
            j = s.index(old); s = s[:j] + new + s[j+len(old):]; continue
        assert s.count(old) == 1, (path, old[:80], s.count(old))
        s = s.replace(old, new)
    open(path, 'w').write(head + s)

rc = T + '/src/core/vmu_native_resolution_cache.c'
patch(rc, [
 ('#if KUI_NATIVE_PD107_DISCOVERY\n       /* Only where both find nothing, and only when asked: the pd 1.07\n',
  '#if KUI_NATIVE_PD107_DISCOVERY\n       && (fprintf(stderr,"TRACE discover: rules/pd109 layout none\\n"),1)\n       /* Only where both find nothing, and only when asked: the pd 1.07\n'),
 ('       && !(pd107 && kui_vmu_native_discover_layout_pd107(image,n,load,&r->driver,&r->layout,source))\n#endif\n       )\n        return false;',
  '       && !(pd107 && kui_vmu_native_discover_layout_pd107(image,n,load,&r->driver,&r->layout,source))\n#endif\n       ) {fprintf(stderr,"TRACE discover: REFUSED at layout (no layout form)\\n");\n        return false;}\n    fprintf(stderr,"TRACE discover: layout ok family %u call %08x rx %08x tx %08x rule %u\\n",(unsigned)r->driver.family,(unsigned)r->layout.initializer_call,(unsigned)r->layout.input_values[0],(unsigned)r->layout.indices[0],layout_rule?(unsigned)*layout_rule:0u);'),
 ('    if(heap==KUI_VMU_NATIVE_HEAP_NONE) {\n        /* No SDK allocator',
  '    fprintf(stderr,"TRACE discover: heap result %d family %u init %08x slot %08x target %08x\\n",(int)heap,(unsigned)r->heap.family,(unsigned)r->heap.initializer,(unsigned)r->heap.initializer_slot,(unsigned)r->heap.initializer_target);\n    if(heap==KUI_VMU_NATIVE_HEAP_NONE) {\n        /* No SDK allocator'),
 ('    if(r->driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 &&\n       !kui_vmu_native_early_p2_calls_valid(image,n,&r->driver,r->call.call,r->layout.initializer_call)) return false;\n    const struct kui_vmu_native_patch_window windows[]',
  '    fprintf(stderr,"TRACE discover: heap call ok load %08x call %08x pr %08x pool %08x bytes %08x row %d\\n",(unsigned)r->call.load,(unsigned)r->call.call,(unsigned)r->call.return_pr,(unsigned)r->call.entry_begin,(unsigned)r->call.entry_bytes,(int)row);\n    if(r->driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 &&\n       !kui_vmu_native_early_p2_calls_valid(image,n,&r->driver,r->call.call,r->layout.initializer_call)) return false;\n    const struct kui_vmu_native_patch_window windows[]'),
])
# Mark the heap-call failure explicitly: wrap the big condition's return false.
s = open(rc).read()
old = ('                         KUI_VMU_NATIVE_HEAP_IS_V101(r->heap.family)?0x6503u:0x6703u))) return false;\n#else')
assert s.count(old) == 1
s = s.replace(old, '                         KUI_VMU_NATIVE_HEAP_IS_V101(r->heap.family)?0x6503u:0x6703u))) {fprintf(stderr,"TRACE discover: REFUSED at heap (heap %d, call load %08x call %08x; or release window)\\n",(int)heap,(unsigned)r->call.load,(unsigned)r->call.call);return false;}\n#else')
open(rc, 'w').write(s)

ly = T + '/src/core/vmu_native_layout.c'
patch(ly, anchor='static bool pd107_from_bound(', pairs=[
 ('    if(!kui_vmu_native_pd107(d->family) || !pd107_entry(p,n,base,d)) return false;\n',
  '    if(!kui_vmu_native_pd107(d->family) || !pd107_entry(p,n,base,d)) {fprintf(stderr,"TRACE pd107: entry/constructor fails\\n");return false;}\n'),
 ('        wrapper=s;if(++found>1u) return false;\n    }\n    if(found!=1u) return false;\n    /* The API: where its R5',
  '        wrapper=s;if(++found>1u) return false;\n    }\n    fprintf(stderr,"TRACE pd107: wrappers %u at %08x (%c)\\n",found,(unsigned)(base+wrapper),found&&u16(p+wrapper+4u)==0x9357u?\'B\':\'A\');\n    if(found!=1u) return false;\n    /* The API: where its R5'),
 ('        api_site=s;if(++found>1u) return false;\n    }\n    if(found!=1u) return false;\n    /* Today\'s first root form only',
  '        api_site=s;if(++found>1u) return false;\n    }\n    fprintf(stderr,"TRACE pd107: api %u at %08x\\n",found,(unsigned)(base+api_site));\n    if(found!=1u) return false;\n    {unsigned c[5]={0};for(size_t s=8u;s<n && n-s>=4u;s+=2u){uint32_t a,b,e,f;\n      if((u16(p+s)&0xf0ffu)!=0x400bu) continue;\n      if(uniform_root(p,n,base,s,base+(uint32_t)api_site,&a,&b,&e,&f)){c[0]++;fprintf(stderr,"TRACE pd107: first-form root %08x rx %08x tx %08x\\n",(unsigned)(base+s),(unsigned)b,(unsigned)f);}\n      if(uniform_r1_root(p,n,base,s,base+(uint32_t)api_site,&a,&b,&e,&f)){c[1]++;fprintf(stderr,"TRACE pd107: r1 root %08x\\n",(unsigned)(base+s));}\n      if(uniform_r5_root(p,n,base,s,base+(uint32_t)api_site,&a,&b,&e,&f)){c[2]++;fprintf(stderr,"TRACE pd107: r5-form root %08x\\n",(unsigned)(base+s));}\n      if(uniform_store_root(p,n,base,s,base+(uint32_t)api_site,&a,&b,&e,&f)){c[3]++;fprintf(stderr,"TRACE pd107: D2 store root %08x rx %08x tx %08x (%s)\\n",(unsigned)(base+s),(unsigned)b,(unsigned)f,(u16(p+s-8u)&0xf00fu)==0x2002u?"after a call whose delay slot stores a register":(u16(p+s-8u)&0xfff0u)==0x54f0u?"after a call whose delay slot reloads R4 from the stack":"after the entry prologue");}\n    }\n    for(size_t s=6u;s<n && n-s>=4u;s+=2u){uint32_t a,b,e,f;if(uniform_tail_root(p,n,base,s,base+(uint32_t)api_site,&a,&b,&e,&f)){c[4]++;fprintf(stderr,"TRACE pd107: tail root %08x\\n",(unsigned)(base+s));}}\n    fprintf(stderr,"TRACE pd107: roots first %u r1 %u r5 %u D2 %u tail %u\\n",c[0],c[1],c[2],c[3],c[4]);\n    {unsigned j=0;for(size_t s=0;s+4u<=n;s+=2u){uint32_t w=(uint32_t)p[s]|(uint32_t)p[s+1]<<8|(uint32_t)p[s+2]<<16|(uint32_t)p[s+3]<<24;if((s&3u)==0 && (w&0x1fffffffu)==((base+(uint32_t)api_site)&0x1fffffffu)){fprintf(stderr,"TRACE pd107: api word at %08x\\n",(unsigned)(base+s));j++;}}fprintf(stderr,"TRACE pd107: api words %u\\n",j);}}\n    /* Today\'s first root form only'),
 ('        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;\n    }\n    if(found!=1u || !ram(rx,0xc020u,4u)',
  '        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;\n    }\n#ifdef SCRATCH_PD107_D2\n    if(!found) for(size_t s=8u;s<n && n-s>=4u;s+=2u) {\n        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;\n        if((u16(p+s)&0xf0ffu)!=0x400bu ||\n           !uniform_store_root(p,n,base,s,base+(uint32_t)api_site,&rx_at,&raw_rx,&tx_at,&raw_tx)) continue;\n        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;\n        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;\n        fprintf(stderr,"TRACE pd107: SCRATCH D2 root taken %08x\\n",(unsigned)(base+s));\n    }\n#endif\n    if(found!=1u || !ram(rx,0xc020u,4u)'),
 ('    if(found!=1u || !ram(rx,0xc020u,4u) || !ram(tx,0x6020u,4u) || tx-rx!=0xc020u) return false;\n    r.version=1u;r.bytes=sizeof(r);r.initializer=d->initializer;r.initializer_wrapper=base+(uint32_t)wrapper;\n    r.rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48;r.inputs=1u;r.input_values[0]=rx;r.indices[0]=tx;\n    r.rx_base=((rx+31u)&~31u)|0xa0000000u;r.tx_base=((tx+31u)&~31u)|0xa0000000u;\n    for(unsigned i=0;i<48u;i++) r.rx_slots[i]=r.rx_base+1024u*i;\n    /* No light-gun flag: gun_flag stays 0. */\n    if(!pd107_timers(p,n,base,&r.timer1_callback,&r.timer2_callback)) return false;\n    bool infile;\n    if(!source_buffers(p,n,d,&r,&infile)) return false;',
  '    if(found!=1u || !ram(rx,0xc020u,4u) || !ram(tx,0x6020u,4u) || tx-rx!=0xc020u) {fprintf(stderr,"TRACE pd107: REFUSED at root (first-form roots %u)\\n",found);return false;}\n    r.version=1u;r.bytes=sizeof(r);r.initializer=d->initializer;r.initializer_wrapper=base+(uint32_t)wrapper;\n    r.rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48;r.inputs=1u;r.input_values[0]=rx;r.indices[0]=tx;\n    r.rx_base=((rx+31u)&~31u)|0xa0000000u;r.tx_base=((tx+31u)&~31u)|0xa0000000u;\n    for(unsigned i=0;i<48u;i++) r.rx_slots[i]=r.rx_base+1024u*i;\n    /* No light-gun flag: gun_flag stays 0. */\n    if(!pd107_timers(p,n,base,&r.timer1_callback,&r.timer2_callback)) {fprintf(stderr,"TRACE pd107: REFUSED at timers\\n");return false;}\n    fprintf(stderr,"TRACE pd107: timers %08x %08x\\n",(unsigned)r.timer1_callback,(unsigned)r.timer2_callback);\n    bool infile;\n    if(!source_buffers(p,n,d,&r,&infile)) {fprintf(stderr,"TRACE pd107: REFUSED at source buffers\\n");return false;}'),
])

hp = T + '/src/core/vmu_native_heap.c'
patch(hp, [
 ('        for(size_t call=at+2u;call<=at+16u && call<n && n-call>=4u;call+=2u) {\n            if(h16(p+call)!=(0x400bu|(reg<<8))) continue;',
  '        fprintf(stderr,"TRACE call: slot load at %08x into R%u\\n",(unsigned)(h->load+at),reg);\n        {unsigned jsr=0,jmp=0;for(size_t c=at+2u;c<=at+16u && c<n && n-c>=4u;c+=2u){if(h16(p+c)==(0x400bu|(reg<<8))){jsr++;fprintf(stderr,"TRACE call:  JSR @R%u at %08x\\n",reg,(unsigned)(h->load+c));} if(h16(p+c)==(0x402bu|(reg<<8))){jmp++;fprintf(stderr,"TRACE call:  JMP @R%u at %08x, delay slot %s\\n",reg,(unsigned)(h->load+c),h16(p+c+2u)==0x6ef6u?"pops R14":"other");}}\n         if(!jsr) fprintf(stderr,"TRACE call:  no JSR @R%u within 16 bytes (JMP %u)\\n",reg,jmp);}\n        for(size_t call=at+2u;call<=at+16u && call<n && n-call>=4u;call+=2u) {\n            if(h16(p+call)!=(0x400bu|(reg<<8))) continue;'),
 ('            if(!resolved) continue;\n            if(++found>1u) return -1;',
  '            fprintf(stderr,"TRACE call:  JSR at %08x expression %s\\n",(unsigned)(h->load+call),resolved?"resolved":"NOT resolved from any start within 48 bytes");\n            if(!resolved) continue;\n            if(++found>1u) return -1;'),
 ('    if(!found) return false;\n    /* Patching a shared pool word',
  '    if(!found) {fprintf(stderr,"TRACE call: REFUSED no proved call\\n");return false;}\n    /* Patching a shared pool word'),
])
for f in (rc, ly, hp):
    s = open(f).read()
    if '#include <stdio.h>' not in s:
        s = '#include <stdio.h>\n' + s
        open(f, 'w').write(s)
print('instrumented')
