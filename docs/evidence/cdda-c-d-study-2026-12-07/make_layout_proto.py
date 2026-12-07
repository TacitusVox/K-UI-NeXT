# C/D study: a scratch copy of the production layout proof with three candidate
# root rules behind compile-time flags (none is production code):
#   PROTO_D1  the variable "zero" root with the standard registers: JSR @R2, mode 0
#             in its delay slot, count in R3 pushed, after a JSR/NOP pair
#   PROTO_D2  the uniform root after a JSR whose delay slot stores a register to
#             memory (mov.l Rm,@Rn) and so writes no register
#   PROTO_D5  the uniform root after a JSR whose delay slot writes only R4 (or Rm,R4)
# Usage: python3 -I make_layout_proto.py REPO OUT.c
import sys
repo,out=sys.argv[1],sys.argv[2]
src=open(repo+'/src/core/vmu_native_layout.c').read()
old="""    bool after_call=call>=10u && (u16(p+call-10u)&0xf0ffu)==0x400bu &&
        ((u16(p+call-8u)&0xfff0u)==0x54f0u ||
         (after_r5 && (u16(p+call-8u)&0xff00u)==0xe500u));"""
new="""    bool after_call=call>=10u && (u16(p+call-10u)&0xf0ffu)==0x400bu &&
        ((u16(p+call-8u)&0xfff0u)==0x54f0u ||
         (after_r5 && (u16(p+call-8u)&0xff00u)==0xe500u)
#if PROTO_D2
         || (u16(p+call-8u)&0xf00fu)==0x2002u
#endif
#if PROTO_D5
         || (u16(p+call-8u)&0xff0fu)==0x240bu
#endif
        );"""
assert src.count(old)==1; src=src.replace(old,new)
old2="""    /* This runtime family uses two 0x3000 TX banks; the variable initializer"""
new2="""#if PROTO_D1
    if(zero && !found) for(size_t s=16u;s<n && n-s>=4u;s+=2u) {
        uint32_t a,b,c;
        if(u16(p+s)!=0x420bu || u16(p+s+2u)!=0xe400u || u16(p+s-2u)!=0x2f36u ||
           (u16(p+s-10u)&0xff00u)!=0xe300u || (u16(p+s-16u)&0xf0ffu)!=0x400bu ||
           u16(p+s-14u)!=0x0009u || !target(p,n,base,s-6u,2u,base+(uint32_t)upper_site) ||
           !literal(p,n,base,s-12u,6u,&a) || !literal(p,n,base,s-8u,5u,&b) ||
           !literal(p,n,base,s-4u,7u,&c)) continue;
        input=a;index=b;tx=c;count=u16(p+s-10u)&255u;r.initializer_call=base+(uint32_t)s;++found;
    }
#endif
    /* This runtime family uses two 0x3000 TX banks; the variable initializer"""
assert src.count(old2)==1; src=src.replace(old2,new2)
open(out,'w').write(src)
