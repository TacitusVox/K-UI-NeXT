# SPDX-License-Identifier: GPL-3.0-only
# Cleopatra Fortune study: writes prototype copies of two of K-UI's source files into a scratch folder. Each
# change acts only while the harness's switch cleo_on is set, so one binary gives the answers before and after.
# usage: python3 -I prototype.py TREE OUT
import os, sys
tree, out = sys.argv[1:3]


def firmware():
    """The firmware question, private to the exit file, for the new pair's shape: written beside the prototype."""
    s = open(os.path.join(tree, 'src/core/vmu_native_firmware_exit.inc')).read()
    for old, new in [
        ('    if(early?!exit_early_pair(p,bytes,load,pair,&cleanup):\n',
         '    const bool gp=cleo_on && !early && pvr && cleo_exit_pair(p,bytes,pair,&cleanup);\n'
         '    if(gp?false:early?!exit_early_pair(p,bytes,load,pair,&cleanup):\n'),
        ('    if(!early && (pair_shape->second!=(pvr?54u:48u) ||', '    if(!gp && !early && (pair_shape->second!=(pvr?54u:48u) ||'),
        ('    int closed=extra==2u?', '    if(gp) return -1; /* a firmware check beside this pair is not admitted */\n    int closed=extra==2u?')]:
        assert s.count(old) == 1, old
        s = s.replace(old, new)
    open(os.path.join(out, 'vmu_native_firmware_exit.inc'), 'w').write(s)


firmware()


def edit(name, pairs):
    s = open(os.path.join(tree, 'src/core', name)).read()
    for old, new in pairs:
        assert s.count(old) == 1, (name, old, s.count(old))
        s = s.replace(old, new)
    open(os.path.join(out, name), 'w').write('#include "proto.h"\n' + s)


# 1. The start-up call: NEG Rm,Rn admitted for every allocator family, not for syMalloc 1.01 alone.
edit('vmu_native_heap.c', [(
    '} else if(KUI_VMU_NATIVE_HEAP_IS_V101(h->family) && (op&0xf00fu)==0x600bu) {',
    '} else if((KUI_VMU_NATIVE_HEAP_IS_V101(h->family) || cleo_on) && '
    '(op&0xf00fu)==0x600bu) {')])
# 2. The exit pair of this SDK: the PVR pair whose routines also load the global pointer.
edit('vmu_native_exit.c', [
    ('} else if(op==UINT16_C(0xd206) && next==UINT16_C(0x6322) &&',
     '} else if(cleo_on && (op&UINT16_C(0xff00))==UINT16_C(0xd300) && cleo_exit_pair(p,bytes,at,&target)) {\n'
     '            pair=at;cleanup=target;pvr=true;cleo_gp=true;\n'
     '            pair_shape=(struct exit_shape){58u,0x6cu,30u,{42u,50u,68u}};\n'
     '            if(++count>1u) return false;\n'
     '        } else if(op==UINT16_C(0xd206) && next==UINT16_C(0x6322) &&'),
    ('bool pvr=false,early=false;', 'bool cleo_gp=false;bool pvr=false,early=false;'),
    ('    if(rule_family) {\n        out->family=rule_family;\n        if(!kui_vmu_native_exit_shape_valid(out)) {',
     '    if(rule_family) {\n        out->family=rule_family;\n'
     '        /* the record\'s shape table needs a row for this pair: 58 bytes between the two entries */\n'
     '        if(cleo_gp) return true;\n        if(!kui_vmu_native_exit_shape_valid(out)) {'),
])
