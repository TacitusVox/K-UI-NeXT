# SPDX-License-Identifier: GPL-3.0-only
# Group E exit study (docs/cdda-group-e-exit-study.md): makes host-only instrumented copies of a K-UI tree's
# src/core/vmu_native_exit.c and vmu_native_patch.c, so a harness can say where the exit check refuses: the line of
# exit_discover's refusal (kx_line, the original file's line number), the census refusal's position and value
# (kx_census_at, kx_census_val), the interior scan's refusing site and target (kx_int_*), and the island proof's
# refusing line (kx_isl). No behaviour changes; only side effects on these globals. With --proto it also adds the
# study's prototype: rule c's flow takes the ordinary loader with rule e's 0xffff fill (kx_proto). Scratch use only.
# usage: python3 -I instrument.py KUI_TREE OUTDIR [--proto]
import os, shutil, sys
tree, out = sys.argv[1], sys.argv[2]; proto = '--proto' in sys.argv[3:]
core = os.path.join(tree, 'src', 'core'); dst = os.path.join(out, 'src', 'core'); os.makedirs(dst, exist_ok=True)
for f in os.listdir(core):
    if f.endswith('.inc'): shutil.copy(os.path.join(core, f), dst)
def once(t, a, b):
    assert t.count(a) == 1, a[:60]
    return t.replace(a, b)
# exit.c: number every refusal inside exit_discover by its original line
src = open(os.path.join(core, 'vmu_native_exit.c')).read().split('\n')
s = next(i for i, l in enumerate(src) if l.startswith('static bool exit_discover('))
e = next(i for i, l in enumerate(src) if i > s + 20 and l.startswith('bool kui_vmu_native_exit_discover_guarded('))
for i in range(s, e): src[i] = src[i].replace('return false;', 'return (kx_line=%d,false);' % (i + 1))
t = '\n'.join(src)
t = once(t, '#define EXIT_CENSUS_REFUSE(at,refusal) {if(exit_census_data(p,bytes,load,(at),islands)) continue;return refusal;}',
         '#define EXIT_CENSUS_REFUSE(at,refusal) {if(exit_census_data(p,bytes,load,(at),islands)) continue;kx_census_at=(int)(at);kx_census_val=value;return refusal;}')
if proto:
    a = '''               exec_loader(p,bytes,load,at,load+(uint32_t)pair,false,&shape,false)) {
                selected=at;ordinary=true;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_EARLY_LOADER);'''
    i = t.index(a); j = t.index('}', i + len(a))
    t = t[:j + 1] + '''
            /* PROTOTYPE (exit study, host only): rule c with rule e's fill. */
            else if((rules&EXIT_RULE(KUI_VMU_NATIVE_EXIT_EARLY_LOADER)) &&
               exec_loader(p,bytes,load,at,load+(uint32_t)pair,false,&shape,true)) {
                selected=at;ordinary=true;used|=EXIT_RULE(KUI_VMU_NATIVE_EXIT_EARLY_LOADER);kx_proto=1;
                if(++loaders>1u) return false;
            }''' + t[j + 1:]
t = '#include <stdint.h>\nextern int kx_line,kx_census_at,kx_proto;extern unsigned kx_census_val;\n' + t
open(os.path.join(dst, 'vmu_native_exit.c'), 'w').write(t)
# patch.c: the interior scan's refusals and the island proof's refusing line
src = open(os.path.join(core, 'vmu_native_patch.c')).read().split('\n')
s = next(i for i, l in enumerate(src) if l.startswith('static bool island_shape('))
e = next(i for i, l in enumerate(src) if l.startswith('static bool pool_or_island('))
for i in range(s, e): src[i] = src[i].replace('return false;', 'return (kx_isl=%d,false);' % (i + 1))
p = '\n'.join(src)
p = once(p, '''                       !pool_or_island(data,(uint32_t)bytes,load,at,&pools,&pool_begin,&pool_end,islands)) return false;''',
         '''                       !pool_or_island(data,(uint32_t)bytes,load,at,&pools,&pool_begin,&pool_end,islands)) {kx_int_site=at;kx_int_target=target;kx_int_kind=1;return false;}''')
p = once(p, '''                        if(physical(load)+pool_begin<ends[j] &&
                           begins[j]<physical(load)+pool_end) return false;''',
         '''                        if(physical(load)+pool_begin<ends[j] &&
                           begins[j]<physical(load)+pool_end) {kx_int_site=at;kx_int_target=target;kx_int_kind=2;return false;}''')
p = once(p, '''                for(size_t i=0;i<count;i++) if(target>begins[i] && target<ends[i]) return false;
        }
    }
    return true;''', '''                for(size_t i=0;i<count;i++) if(target>begins[i] && target<ends[i]) {kx_int_site=at;kx_int_target=target;kx_int_kind=3;return false;}
        }
    }
    return true;''')
p = '#include <stdint.h>\nextern int kx_isl;extern unsigned kx_int_site,kx_int_target,kx_int_kind;\n' + p
open(os.path.join(dst, 'vmu_native_patch.c'), 'w').write(p)
print('instrumented', tree, '->', out, 'proto' if proto else '')
