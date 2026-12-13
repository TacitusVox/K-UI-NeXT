#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CART diagnosis: the spec's rule as a host prototype. Writes patched copies of src/core/native_sdk_sci_family.inc
and src/core/native_sdk_sci_route.c to OUT (a scratch folder; the repository's files are not changed). Under
KUI_NATIVE_SCI_EARLY_LOOP, when early_family() found the loop initializer, early_nesting_common() takes syInt
1.05's install routine instead of the reviewed one: the 0x84-byte window 0x15A before the initializer has SHA-256
98e0abcc... (no hole), and its nine MOV.L @(disp,PC) loads name their roles. Each patch names the text it expects
and stops if the source has moved on.
usage: proto.py REPO OUT"""
import os, sys
repo, out = sys.argv[1:3]
os.makedirs(out, exist_ok=True)
fam = open(os.path.join(repo, 'src/core/native_sdk_sci_family.inc')).read()
route = open(os.path.join(repo, 'src/core/native_sdk_sci_route.c')).read()


def sub(s, old, new):
    assert s.count(old) == 1, old[:60]
    return s.replace(old, new)


fp = bytes.fromhex('98e0abcc8479b7de6ab82b014916f25116418568c9ccdb8b2b131be0b84fcfe1')
arr = ',\n    '.join(','.join('0x%02x' % b for b in fp[i:i + 16]) for i in (0, 16))
fam = sub(fam, 'static uint32_t early_nesting_common(const uint8_t *p,size_t n,uint32_t load,size_t init_at,\n'
          '    size_t expevt_at,size_t stub_at,size_t common_at,uint32_t area,uint32_t event) {',
          '#if KUI_NATIVE_SCI_EARLY_LOOP\nstatic const uint8_t early_install_loop[32]={\n    %s};\n#endif\n'
          'static uint32_t early_nesting_common(const uint8_t *p,size_t n,uint32_t load,size_t init_at,\n'
          '    size_t expevt_at,size_t stub_at,size_t common_at,uint32_t area,uint32_t event,bool loop) {' % arr)
fam = sub(fam, '''    size_t install=init_at-EARLY_INSTALL_BEFORE_INIT;
    if(n-install<EARLY_INSTALL_BYTES ||
       !normalized(p+install,EARLY_INSTALL_BYTES,NULL,0u,early_install) ||''',
          '''    size_t install=init_at-EARLY_INSTALL_BEFORE_INIT;
    const uint8_t *install_fp=early_install;
#if KUI_NATIVE_SCI_EARLY_LOOP
    if(loop)install_fp=early_install_loop;
#else
    (void)loop;
#endif
    if(n-install<EARLY_INSTALL_BYTES ||
       !normalized(p+install,EARLY_INSTALL_BYTES,NULL,0u,install_fp) ||''')
fam = sub(fam, '''    for(size_t i=0u;i<sizeof(roles)/sizeof(roles[0]);i++) {
        uint32_t value;
        if(!install_literal(p,n,load,install,roles[i].instruction,roles[i].reg,&value) ||
           value!=roles[i].value)return 0u;
    }
    return nesting;''', '''    const uint32_t intevt_word=((load+(uint32_t)stub_at+0x30u)&UINT32_C(0x1fffffff))|area;
    const uint32_t expevt_word=((load+(uint32_t)expevt_at+0x30u)&UINT32_C(0x1fffffff))|area;
    /* syInt 1.05's routine: the same stores, other registers; all nine loads. */
    const struct {size_t instruction;unsigned reg;uint32_t value;} loop_roles[]={
        {0x1eu,7u,event-4u},{0x2cu,2u,intevt_word},{0x2eu,3u,event+4u},{0x30u,4u,nesting},
        {0x32u,0u,expevt_word},{0x3eu,2u,intevt_word},{0x40u,3u,event+4u},{0x42u,4u,common},
        {0x44u,0u,expevt_word}};
    size_t count=loop?sizeof(loop_roles)/sizeof(loop_roles[0]):sizeof(roles)/sizeof(roles[0]);
    for(size_t i=0u;i<count;i++) {
        size_t instruction=loop?loop_roles[i].instruction:roles[i].instruction;
        unsigned reg=loop?loop_roles[i].reg:roles[i].reg;
        uint32_t want=loop?loop_roles[i].value:roles[i].value,value;
        if(!install_literal(p,n,load,install,instruction,reg,&value) || value!=want)return 0u;
    }
    return nesting;''')
fam = sub(fam, '    unsigned initializers=0u;bool bound=false;uint32_t original=0u;size_t init_at=0u;',
          '    unsigned initializers=0u;bool bound=false,loop=false;uint32_t original=0u;size_t init_at=0u;')
fam = sub(fam, '        original=u32(p+at+0x2eu);init_at=at;', '        original=u32(p+at+0x2eu);init_at=at;loop=true;')
fam = sub(fam, 'early_nesting_common(p,n,load,init_at,expevt_at,stub_at,common_at,area,event);',
          'early_nesting_common(p,n,load,init_at,expevt_at,stub_at,common_at,area,event,loop);')
open(os.path.join(out, 'native_sdk_sci_family.inc'), 'w').write(fam)
open(os.path.join(out, 'native_sdk_sci_route.c'), 'w').write(route)
print('written: %s/native_sdk_sci_family.inc, %s/native_sdk_sci_route.c' % (out, out))
