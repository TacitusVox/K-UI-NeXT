#!/usr/bin/env python3
# C/D study tool: a scratch copy of the production layout proof (src/core/vmu_native_layout.c) that records, for
# one program, the furthest refusal line reached in each of its three paths (variable_from_bound -> kui_dbg_v,
# uniform_from_bound -> kui_dbg_u, layout_from_bound -> kui_dbg_l) and the uniform path's upper wrapper, wrapper,
# root count and two buffers. The proof's decisions are unchanged: every refusal still returns false where it did.
# Not production code. usage: python3 -I make_traced_layout.py REPO OUT.c
import sys, re
repo, out = sys.argv[1], sys.argv[2]
src = open(repo + '/src/core/vmu_native_layout.c').read()
def once(old, new):
    global src
    assert src.count(old) == 1, old
    src = src.replace(old, new)
once('struct witness {uint16_t at,word;};\n',
     'struct witness {uint16_t at,word;};\n'
     'int kui_dbg_v,kui_dbg_u,kui_dbg_l;unsigned kui_dbg_found_u,kui_dbg_rx,kui_dbg_tx,kui_dbg_upper_u,kui_dbg_upper_v,'
     'kui_dbg_wrap_u,kui_dbg_wrap_v;\n')
once('target(p,n,base,s+76u,3u,r.initializer_wrapper)) {upper_site=s;++found;}\n    if(found!=1u) return false;\n',
     'target(p,n,base,s+76u,3u,r.initializer_wrapper)) {upper_site=s;++found;}\n    if(found!=1u) return false;\n'
     '    kui_dbg_upper_v=base+(uint32_t)upper_site;kui_dbg_wrap_v=r.initializer_wrapper;\n')
once('        upper_site=s;if(++found>1u) return false;\n    }\n    if(found!=1u) return false;\n',
     '        upper_site=s;if(++found>1u) return false;\n    }\n    if(found!=1u) return false;\n'
     '    kui_dbg_upper_u=base+(uint32_t)upper_site;kui_dbg_wrap_u=base+(uint32_t)wrapper;\n')
once('    if(found!=1u || !ram(rx,0xc020u,4u) || !ram(tx,0x6020u,4u)) return false;\n',
     '    kui_dbg_found_u=found;kui_dbg_rx=rx;kui_dbg_tx=tx;\n'
     '    if(found!=1u || !ram(rx,0xc020u,4u) || !ram(tx,0x6020u,4u)) return false;\n')
lines = src.split('\n')
for name, var in (('variable_from_bound', 'kui_dbg_v'), ('uniform_from_bound', 'kui_dbg_u'), ('layout_from_bound', 'kui_dbg_l')):
    start = [i for i, l in enumerate(lines) if l.startswith('static bool %s(' % name)]
    assert len(start) == 1, name
    i = start[0]
    while lines[i] != '}':
        lines[i] = lines[i].replace(') return false;', ') {if(__LINE__>%s)%s=__LINE__;return false;}' % (var, var))
        i += 1
open(out, 'w').write('\n'.join(lines))
