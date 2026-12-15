# SPDX-License-Identifier: GPL-3.0-only
# Group E round 1, step 0 prototype (docs/cdda-group-e-round-1-spec.md 5): edits a copy of K-UI 24e67e824a4c's
# tree in place. Commit 1: layout rule D9 (K-UI only). Commit 2: Re-Volt's three zero-tail rows.
# Every edit asserts that its anchor occurs exactly once. The rows' fields come from rows14.jsonl
# (rows14.py's output: addresses, sizes and the prefix's SHA-256; no game bytes).
# usage: python3 -I make_round1_proto.py TREE ROWS14.jsonl [rule|rows|both]
import json, sys

tree, rows_path = sys.argv[1], sys.argv[2]
what = sys.argv[3] if len(sys.argv) > 3 else 'both'


def edit(rel, old, new, count=1):
    path = tree + '/' + rel
    s = open(path).read()
    assert s.count(old) == count, (rel, old[:60], s.count(old))
    open(path, 'w').write(s.replace(old, new))


if what in ('rule', 'both'):
    edit('include/kui/vmu_native_layout.h',
         '#define KUI_VMU_NATIVE_LAYOUT_RULE_D4 4u\n',
         '#define KUI_VMU_NATIVE_LAYOUT_RULE_D4 4u\n'
         '/* Group E round 1 (docs/cdda-group-e-round-1-spec.md 3.2): layout rule\n'
         ' * D9, the uniform root as a function\'s whole entry: R14 and PR pushed\n'
         ' * between the three literal loads, mode zero before the call. */\n'
         '#define KUI_VMU_NATIVE_LAYOUT_RULE_D9 5u\n')
    edit('src/core/vmu_native_layout.c',
         '''    return uniform_root_registers(p,n,base,call,upper,rx_slot,rx,tx_slot,tx,0xdu,false,true);
}
#endif
''',
         '''    return uniform_root_registers(p,n,base,call,upper,rx_slot,rx,tx_slot,tx,0xdu,false,true);
}
/* Rule D9 (docs/cdda-group-e-round-1-spec.md 3.2): the root is the whole
 * entry of a function the image names once and calls once (called_once, as
 * the tail and leaf roots). Seven straight-line instructions from its first:
 *   MOV.L R14,@-R15; MOV.L @(d,PC),R5; MOV.L @(d,PC),Rt (the upper wrapper);
 *   STS.L PR,@-R15; MOV.L @(d,PC),R6; MOV #0,R4; JSR @Rt; MOV R15,R14.
 * Rt is R0 to R3. The two pushes and the delay slot write only R15, R14 and
 * memory below the stack, never R4, R5, R6 or Rt, so the call receives
 * exactly the three literals and mode zero. A function entry has no earlier
 * instruction to skip, and called_once leaves no second way in. Only its own
 * final pass in layout_from_bound tries it. */
static bool uniform_entry_root(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    if(call<12u || call>n || n-call<4u || (u16(p+call)&0xf0ffu)!=0x400bu) return false;
    unsigned t=(u16(p+call)>>8)&15u;
    if(t>3u || u16(p+call-12u)!=0x2fe6u || u16(p+call-6u)!=0x4f22u ||
       u16(p+call-2u)!=0xe400u || u16(p+call+2u)!=0x6ef3u ||
       !literal(p,n,base,call-10u,5u,rx) || !target(p,n,base,call-8u,t,upper) ||
       !literal(p,n,base,call-4u,6u,tx) || !called_once(p,n,base,base+(uint32_t)call-12u)) return false;
    *rx_slot=((base+(uint32_t)call-6u)&~3u)+4u*(u16(p+call-10u)&255u);
    *tx_slot=((base+(uint32_t)call)&~3u)+4u*(u16(p+call-4u)&255u);
    return true;
}
#endif
''')
    edit('src/core/vmu_native_layout.c',
         '''        if((u16(p+s)&0xf0ffu)!=0x400bu || !uniform_store_root(p,n,base,s,base+(uint32_t)upper_site,
           &rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;
    }
#endif
''',
         '''        if((u16(p+s)&0xf0ffu)!=0x400bu || !uniform_store_root(p,n,base,s,base+(uint32_t)upper_site,
           &rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;
    }
    /* Rule D9: its own pass only. */
    if(!found && unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D9) for(size_t s=12u;s<n && n-s>=4u;s+=2u) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu || !uniform_entry_root(p,n,base,s,base+(uint32_t)upper_site,
           &rx_at,&raw_rx,&tx_at,&raw_tx)) continue;
        r.input_array=rx_at;rx=raw_rx;r.index_array=tx_at;tx=raw_tx;
        r.initializer_call=base+(uint32_t)s;if(++found>1u) return false;
    }
#endif
''')
    edit('src/core/vmu_native_layout.c',
         '#define RAW_ALIGNMENT (unaligned?1u:4u)\n',
         '#define RAW_ALIGNMENT ((unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D3 || \\\n'
         '    unaligned==KUI_VMU_NATIVE_LAYOUT_RULE_D4)?1u:4u)\n')
    edit('src/core/vmu_native_layout.c',
         '''           KUI_VMU_NATIVE_LAYOUT_RULE_D4)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D4;
#endif
''',
         '''           KUI_VMU_NATIVE_LAYOUT_RULE_D4)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D4;
    /* Layout rule D9 (docs/cdda-group-e-round-1-spec.md 3.2): the uniform
     * root as a function's whole entry, 4-aligned buffers. Last, for every
     * reader the rules run for: K-UI only. */
    if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
       (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,
           KUI_VMU_NATIVE_LAYOUT_RULE_D9)))
        applied=KUI_VMU_NATIVE_LAYOUT_RULE_D9;
#endif
''')
    edit('src/apps/games_native_repeat.inc',
         '''    static const char rule_d3[]="layout rule D3 1",rule_d4[]="layout rule D4 1";
''',
         '''    static const char rule_d3[]="layout rule D3 1",rule_d4[]="layout rule D4 1";
    /* Group E round 1: D9's own text. */
    static const char rule_d9[]="layout rule D9 1";
''')
    edit('src/apps/games_native_repeat.inc',
         '''    else if(layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D4)kui_sha256_update(&hash,rule_d4,sizeof(rule_d4));
''',
         '''    else if(layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D4)kui_sha256_update(&hash,rule_d4,sizeof(rule_d4));
    else if(layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D9)kui_sha256_update(&hash,rule_d9,sizeof(rule_d9));
''')
    edit('src/apps/games_native_cache.inc',
         '''                static const uint32_t row_rules[]={KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D1,
                    KUI_VMU_NATIVE_LAYOUT_RULE_D3,KUI_VMU_NATIVE_LAYOUT_RULE_D4};
                for(unsigned r=0;!hit && r<(layout_unaligned?4u:2u);r++) {''',
         '''                static const uint32_t row_rules[]={KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D1,
                    KUI_VMU_NATIVE_LAYOUT_RULE_D9,KUI_VMU_NATIVE_LAYOUT_RULE_D3,KUI_VMU_NATIVE_LAYOUT_RULE_D4};
                for(unsigned r=0;!hit && r<(layout_unaligned?5u:3u);r++) {''')
    edit('src/apps/games_native_cache.inc',
         '''            static const uint32_t layout_rules[]={KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D1,
                KUI_VMU_NATIVE_LAYOUT_RULE_D3,KUI_VMU_NATIVE_LAYOUT_RULE_D4};
            const unsigned layout_rule_count=layout_unaligned?4u:2u;''',
         '''            static const uint32_t layout_rules[]={KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D1,
                KUI_VMU_NATIVE_LAYOUT_RULE_D9,KUI_VMU_NATIVE_LAYOUT_RULE_D3,KUI_VMU_NATIVE_LAYOUT_RULE_D4};
            const unsigned layout_rule_count=layout_unaligned?5u:3u;''')
    edit('src/apps/games_native_cache.inc',
         '''        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D3?"D3":"D4");''',
         '''        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D3?"D3":
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D9?"D9":"D4");''')

if what in ('rows', 'both'):
    names = {'962': 'Re-Volt (PAL, T8107D-50)', '963': 'Re-Volt (J, T-8101M)', '964': 'Re-Volt (US, T-8109N)'}
    rows = {}
    for line in open(rows_path):
        r = json.loads(line)
        k = r['id'].split('-')[0]
        if k in names:
            rows[k] = r
    assert sorted(rows) == ['962', '963', '964']
    text = ''
    for k in ('962', '963', '964'):
        r = rows[k]
        assert r['plain'] and r['zero_tail'] and r['slot_loads'] == [r['load']] and len(r['slots']) == 1
        assert int(r['begin'], 16) - 0x8c010000 == r['row_bytes'] and r['whole'] == r['file_bytes']
        b = bytes.fromhex(r['row_sha256'])
        h1 = ','.join('0x%02x' % x for x in b[:16]); h2 = ','.join('0x%02x' % x for x in b[16:])
        text += ('    /* %s: a zero-tail row (docs/cdda-group-e-round-1-spec.md 3.3) */\n'
                 '    {%du,{%s,\n               %s},\n'
                 '     UINT32_C(0x%s),UINT32_C(0x%s),UINT32_C(0x%s),UINT32_C(0x%s),%du},\n'
                 % (names[k], r['row_bytes'], h1, h2, r['load'], r['call'], r['begin'], r['pool_bytes'], r['whole']))
    edit('src/core/vmu_native_heap.c',
         '''     UINT32_C(0x8c0c0c2a),UINT32_C(0x8c0c0c2c),UINT32_C(0x8c392f80),UINT32_C(0x00c69080),3813220u},
#endif
''',
         '''     UINT32_C(0x8c0c0c2a),UINT32_C(0x8c0c0c2c),UINT32_C(0x8c392f80),UINT32_C(0x00c69080),3813220u},
''' + text + '''#endif
''')
print('edited', tree, what)
