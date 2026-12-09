#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""E/F sizing study, trial 2 (host only, an upper bound, NOT a sound proof): how far a richer local model of
the start-up call's argument window would get.

K-UI's call_expression() refuses at the first instruction it cannot evaluate. This patched copy of
src/core/vmu_native_heap.c lets unknown values flow instead: an add, AND, OR or subtract with an unknown
operand, a move from an unknown register and a load from a non-image address make the destination
unknown; any other unmodelled instruction makes its destination unknown, and stores, FPU instructions
and FPSCR loads are skipped. Control flow, R15 changes and the target register stay refused, as do the
final checks (R4 and R5 known, 32-byte aligned, in RAM, at least 64 bytes). Skipping a store can hide
an alias with a word read later, which is why this bounds the reach of any local model from above.
usage: python3 -I make_lenient_trial.py OUTDIR REPOSITORY"""
import os,shutil,sys
out,repo=sys.argv[1:3]
os.makedirs(out,exist_ok=True)
core=os.path.join(repo,'src','core')
for name in ('vmu_native_heap.c','vmu_native_heap_bottom_code.inc'):
    shutil.copy(os.path.join(core,name),out)
path=os.path.join(out,'vmu_native_heap.c')
text=open(path).read()
def rep(old,new):
    global text
    assert text.count(old)==1,old[:60]
    text=text.replace(old,new)
rep('''            if(!(known&bit)) return false;
            value[r]+=(uint32_t)(int32_t)(int8_t)op;''','''            if(!(known&bit)) continue;
            value[r]+=(uint32_t)(int32_t)(int8_t)op;''')
rep('''            size_t slot;
            if((target_loaded && m==target) || !(known&other) ||
               phys(value[m])==phys(h->initializer_slot) ||
               !index(value[m],h->load,n,4u,&slot)) return false;
            value[r]=h32(p+slot);known|=bit;''','''            size_t slot;
            if(target_loaded && m==target) return false;
            if(!(known&other) || phys(value[m])==phys(h->initializer_slot) ||
               !index(value[m],h->load,n,4u,&slot)) {known&=~bit;continue;}
            value[r]=h32(p+slot);known|=bit;''')
rep('''            if(target_loaded && m==target) return false;
            if(!(known&other)) return false;
            value[r]=value[m];known|=bit;''','''            if(target_loaded && m==target) return false;
            if(!(known&other)) {known&=~bit;continue;}
            value[r]=value[m];known|=bit;''')
rep('''            if(target_loaded && (r==target || m==target)) return false;
            if((known&(bit|other))!=(bit|other)) return false;
            if((op&0xf00fu)==0x2009u) value[r]&=value[m];''','''            if(target_loaded && (r==target || m==target)) return false;
            if((known&(bit|other))!=(bit|other)) {known&=~bit;continue;}
            if((op&0xf00fu)==0x2009u) value[r]&=value[m];''')
rep('''        } else return false;
    }
    if((known&0x30u)!=0x30u''','''        } else {
            /* TRIAL: unmodelled. Control flow and R15 stay refused; stores, FPU and FPSCR loads are
             * skipped (a pre-decrement store makes its base unknown); otherwise Rn becomes unknown. */
            unsigned hi=op>>12;
            bool flow=hi==0x8u||hi==0xau||hi==0xbu||(op&0xf0ffu)==0x400bu||(op&0xf0ffu)==0x402bu||
                op==0x000bu||(op&0xf0ffu)==0x0023u||(op&0xf0ffu)==0x0003u||op==0x002bu;
            bool store=hi==0x1u||(hi==0x2u&&(op&15u)<=6u)||(hi==0x0u&&((op&15u)>=4u&&(op&15u)<=6u))||
                (op&0xff00u)==0xc000u||(op&0xff00u)==0xc100u||(op&0xff00u)==0xc200u;
            bool fpu=hi==0xfu||(op&0xf0ffu)==0x406au||(op&0xf0ffu)==0x405au||(op&0xf0ffu)==0x4066u||(op&0xf0ffu)==0x4056u;
            if(flow) return false;
            if(target_loaded && (r==target || m==target)) return false;
            if(store) {if(r==15u && hi!=0x1u && (op&15u)!=2u) return false;
                if(hi==0x2u && (op&15u)>=4u) known&=~bit;
                continue;}
            if(fpu) continue;
            if(r==15u) return false;
            known&=~bit;
        }
    }
    if((known&0x30u)!=0x30u''')
open(path,'w').write(text)
print('trial source written to',out)
