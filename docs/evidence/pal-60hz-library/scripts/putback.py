# putback.py EU OTHER [-a] [FUNC or ADDR ..] : the edits that put the partner's number back wherever the European one differs in a 5:6 relation.
# With -a also every other changed number (not only 5:6). Output: address of the use, edit(s), values, how many uses the literal has.
import sys,struct;sys.path.insert(0,'/tmp/eu')
from ratio import *
import skip6
def lits(H,B=0x8c010000):
    """literal address -> list of users"""
    U={}
    for i,h in enumerate(H):
        pc=B+2*i;t=h>>12
        if t==9: U.setdefault(pc+4+2*(h&255),[]).append(pc)
        elif t==0xd: U.setdefault((pc&~3)+4+4*(h&255),[]).append(pc)
    return U
def edit(H,pc,new,B=0x8c010000):
    new&=0xffffffff
    """halfword edits (addr,old,new) that make the constant loaded at pc equal to new, or None"""
    i=(pc-B)//2;h=H[i];t=h>>12
    if t in(0xe,7) or (h&0xff00)==0x8800:
        s=new-(1<<32) if new&0x80000000 else new
        if not -128<=s<=127: return None,'imm8 too small'
        return [(pc,h,(h&0xff00)|(s&255))],'imm'
    if t==9:
        a=pc+4+2*(h&255);s=new-(1<<32) if new&0x80000000 else new
        if not -32768<=s<=32767: return None,'word too small'
        return [(a,H[(a-B)//2],s&0xffff)],'w'
    if t==0xd:
        a=(pc&~3)+4+4*(h&255);j=(a-B)//2;n=new&0xffffffff
        e=[(a,H[j],n&0xffff),(a+2,H[j+1],n>>16)]
        return [x for x in e if x[1]!=x[2]],'l'
    if (h&0xff00)==0xc700:
        a=(pc&~3)+4+4*(h&255);j=(a-B)//2;n=new&0xffffffff
        return [x for x in [(a,H[j],n&0xffff),(a+2,H[j+1],n>>16)] if x[1]!=x[2]],'m'
    return None,'%04x?'%h
if __name__=='__main__':
    args=[x for x in sys.argv[1:] if not x.startswith('-')];al='-a' in sys.argv
    a,b=find(args[0]),find(args[1]);A,Bp=P(a),P(b);only=[int(x,16) for x in args[2:]]
    _,_,H=skip6.load(args[0]);U=lits(H);seen=set()
    for x,y,eq in pairs(A,Bp):
        if eq or x is None or y is None: continue
        u,v=A.T[x],Bp.T[y]
        m=difflib.SequenceMatcher(None,[t[0] for t in u],[t[0] for t in v],autojunk=False)
        for tag,a1,a2,b1,b2 in m.get_opcodes():
            if tag!='equal': continue
            for p,q in zip(u[a1:a2],v[b1:b2]):
                if p[1]==q[1] or p[1] is None or q[1] is None: continue
                r=rel(p[1],q[1])
                if not r and not al: continue
                if only and x not in only and p[2] not in only: continue
                e,k=edit(H,p[2],q[1])
                if e is None: print('%x in %x: %s<-%s %s  NO EDIT (%s)'%(p[2],x,fv(p[1]),fv(q[1]),r,k));continue
                us=''
                if k in 'wl':
                    L=(p[2]+4+2*(H[(p[2]-0x8c010000)//2]&255)) if k=='w' else ((p[2]&~3)+4+4*(H[(p[2]-0x8c010000)//2]&255))
                    us=' literal %x used at %s'%(L,' '.join('%x'%z for z in U[L]))
                print('%x in %x: %s<-%s %s | %s |%s'%(p[2],x,fv(p[1]),fv(q[1]),r,' '.join('%x:%04x:%04x'%z for z in e),us))
