#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""layout_rules.py VMU_NATIVE_LAYOUT_C OUT.c: a copy of K-UI's layout proof with this study's trial rules, for the
harness only (nothing in src/ changes). They run last, only where every existing pass finds nothing, under the D12 bit.
  D14 (Fisheyes Wild, Reel Fishing Wild): rule D13 with another instruction order: the whole function entry is
      STS.L PR,@-R15; Rt = the upper wrapper; R5 = raw RX; R6 = raw TX; JSR @Rt; R4 = 0 (delay slot); D13's own
      entered_at_entry() on it. Rt is R0 to R3.
  D15 (Mortal Kombat Gold x3): rule D10's shape without its one pinned image: an earlier JSR whose delay slot only sets one
      of R8 to R14 to a small number, then Rt, R5 and R6 from literals, JSR @Rt, R4 = 0 (delay slot); and no word names,
      and no branch reaches, any instruction after the Rt load.
  D16 (South Park Rally x2): a per-image row. The game allocates both buffers from its own heap just before the call; the
      heap starts at a fixed address and the start-up asks for the same blocks each time, so the row holds the two
      addresses (spr_layout_model.py) and the two cells the game keeps them in, which the reader's live check compares."""
import sys
s = open(sys.argv[1]).read()
def once(old, new):
    global s
    assert s.count(old) == 1, (s.count(old), old[:70])
    s = s.replace(old, new)
once("static unsigned uniform_hook_roots(", """#define TRIAL_D14 14u
#define TRIAL_D15 15u
#define TRIAL_D16 16u
static bool trial_d14(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    if(call<8u || call>n || n-call<4u || (u16(p+call)&0xf0ffu)!=0x400bu) return false;
    unsigned t=(u16(p+call)>>8)&15u;
    if(t>3u || u16(p+call-8u)!=0x4f22u || u16(p+call+2u)!=0xe400u ||
       !target(p,n,base,call-6u,t,upper) || !literal(p,n,base,call-4u,5u,rx) ||
       !literal(p,n,base,call-2u,6u,tx) || !entered_at_entry(p,n,base,call-8u,call+4u)) return false;
    *rx_slot=((base+(uint32_t)call)&~3u)+4u*(u16(p+call-4u)&255u);
    *tx_slot=((base+(uint32_t)call+2u)&~3u)+4u*(u16(p+call-2u)&255u);
    return true;
}
static bool trial_not_entered(const uint8_t *p,size_t n,uint32_t base,size_t entry,size_t end) {
    uint32_t first=phys(base+(uint32_t)entry),last=phys(base+(uint32_t)end);
    for(size_t s=0;s+2u<=n;s+=2u) {
        uint16_t op=u16(p+s);int32_t d=0;bool branch=false;
        if((op&0xe000u)==0xa000u) {d=(int32_t)((op&4095u)^2048u)-2048;branch=true;}
        else if((op&0xf900u)==0x8900u) {d=(int32_t)((op&255u)^128u)-128;branch=true;}
        if(branch) {uint32_t t=phys(base+(uint32_t)s+4u+(uint32_t)(2*d));if(t>first && t<last) return false;}
        if(!((base+(uint32_t)s)&3u) && s+4u<=n) {
            uint32_t v=u32(p+s),t=phys(v),area=v&0xe0000000u;
            if((area==0x80000000u || area==0xa0000000u) && t>first && t<last) return false;
        }
    }
    return true;
}
static bool trial_d15(const uint8_t *p,size_t n,uint32_t base,size_t call,
    uint32_t upper,uint32_t *rx_slot,uint32_t *rx,uint32_t *tx_slot,uint32_t *tx) {
    if(call<10u || call>n || n-call<4u || (u16(p+call)&0xf0ffu)!=0x400bu) return false;
    unsigned t=(u16(p+call)>>8)&15u,kept=(u16(p+call-8u)>>8)&15u;
    if(t>3u || u16(p+call+2u)!=0xe400u || (u16(p+call-10u)&0xf0ffu)!=0x400bu ||
       (u16(p+call-8u)&0xf000u)!=0xe000u || kept<8u || kept>14u ||
       !target(p,n,base,call-6u,t,upper) || !literal(p,n,base,call-4u,5u,rx) ||
       !literal(p,n,base,call-2u,6u,tx) || !trial_not_entered(p,n,base,call-6u,call+4u)) return false;
    *rx_slot=((base+(uint32_t)call)&~3u)+4u*(u16(p+call-4u)&255u);
    *tx_slot=((base+(uint32_t)call+2u)&~3u)+4u*(u16(p+call-2u)&255u);
    return true;
}
static unsigned trial_roots(const uint8_t *p,size_t n,uint32_t base,uint32_t upper,
    struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx,uint32_t rule) {
    unsigned found=0;
    for(size_t s=10u;s<n && n-s>=4u;s+=2u) {
        uint32_t rx_at=0,raw_rx=0,tx_at=0,raw_tx=0;
        if((u16(p+s)&0xf0ffu)!=0x400bu || !(rule==TRIAL_D14?trial_d14(p,n,base,s,upper,&rx_at,&raw_rx,&tx_at,&raw_tx):
            trial_d15(p,n,base,s,upper,&rx_at,&raw_rx,&tx_at,&raw_tx))) continue;
        r->input_array=rx_at;*rx=raw_rx;r->index_array=tx_at;*tx=raw_tx;
        r->initializer_call=base+(uint32_t)s;if(++found>1u) return found;
    }
    return found;
}
static unsigned uniform_hook_roots(""")
once("static unsigned trial_roots(", """static bool trial_d16(const uint8_t *p,size_t n,uint32_t base,uint32_t upper,
    struct kui_vmu_native_layout *r,uint32_t *rx,uint32_t *tx) {
    /* image bytes, the RX cell's load, the call; the cells are literals of the routine's own two loads (R11 and R8) */
    static const struct {uint32_t bytes,cells,call,cell,rx,tx;} rows[]={
        {1184772u,0x8c0ac3d6u,0x8c0ac416u,0x8c0de4acu,0x8c19df00u,0x8c1a9f40u},
        {1182628u,0x8c0abc56u,0x8c0abc96u,0x8c0ddcacu,0x8c19d6c0u,0x8c1a9700u}};
    for(unsigned i=0;i<2u;i++) if(rows[i].bytes==n && base==0x8c010000u) {
        const size_t s=rows[i].cells-base,c=rows[i].call-base;
        /* RX is stored through R11 (its cell), TX through R8 (its cell); the call reads R5 from R11's cell and R6 is TX. */
        if(!target(p,n,base,s,11u,rows[i].cell) || u16(p+s+4u)!=0x2b02u || !target(p,n,base,s+16u,8u,rows[i].cell+4u) ||
           u16(p+s+18u)!=0x6303u || u16(p+s+22u)!=0x2832u || !target(p,n,base,c-8u,1u,upper) ||
           u16(p+c-6u)!=0x65b2u || u16(p+c-4u)!=0xe400u || u16(p+c-2u)!=0x6633u || u16(p+c)!=0x410bu ||
           u16(p+c+2u)!=0x0009u) return false;
        r->input_array=rows[i].cell;r->index_array=rows[i].cell+4u;r->initializer_call=rows[i].call;
        *rx=rows[i].rx;*tx=rows[i].tx;return true;
    }
    return false;
}
static unsigned trial_roots(""")
a = "       (found=uniform_hook_roots(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx))>1u) return false;\n"
once(a, a + """    if(!found && (unaligned==TRIAL_D14 || unaligned==TRIAL_D15) &&
       (found=trial_roots(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx,unaligned))>1u) return false;
    if(!found && unaligned==TRIAL_D16) found=trial_d16(p,n,base,base+(uint32_t)upper_site,&r,&rx,&tx)?1u:0u;
""")
once("    if(variable_found==uniform_found) return false;\n    struct kui_vmu_native_layout chosen=variable_found?variable_layout:uniform_layout;bool infile;\n    if(d->family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1", """    for(uint32_t trial=TRIAL_D14;trial<=TRIAL_D16;trial++)
        if((rules&KUI_VMU_NATIVE_LAYOUT_RULES_D12) && !variable_found && !uniform_found &&
           (uniform_found=uniform_from_bound(image,n,d,&uniform_layout,false,false,false,false,trial))) applied=trial;
    if(variable_found==uniform_found) return false;
    struct kui_vmu_native_layout chosen=variable_found?variable_layout:uniform_layout;bool infile;
    if(d->family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1""")
open(sys.argv[2], "w").write(s)
