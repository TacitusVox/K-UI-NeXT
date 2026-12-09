#!/usr/bin/env python3
"""Host check (not a console result): run the reviewed tail32 allocator (from one reviewed program) and the
syMalloc 2.01 allocator (from one E1 program) instruction by instruction in a minimal SH-4 interpreter, on the same
pool and the same random workload; compare every result. Also: register effects (inputs, outputs, clobbers, IMASK),
the reader's release-hook replay entering at release+20 with the mask in R7 (today) or in R5 and R7 (a shared stub),
the heap-restart handler's replay entering the initializer at +12, and the PR the release sees from the initializer.
Prints counts, offsets, register names and pass/fail only. usage: python3 -I sh4equiv.py GAMES_DIR REPO OUT.json"""
import json,os,random,struct,sys
games_dir,repo,outp=sys.argv[1:4]
LOAD=0x8c010000; MAGIC=0x8c00fff0; STACK=0x8cf00000
phys=lambda a:a&0x1fffffff
def sx8(v): return v-256 if v&0x80 else v
def sx12(v): return v-4096 if v&0x800 else v
def sx16(v): return v-65536 if v&0x8000 else v
M32=0xffffffff
class Mem:
    def __init__(s): s.w={}; s.reads=[]; s.writes=[]
    def load(s,base,data):
        data=data+b'\0'*((-len(data))%4)
        for i in range(0,len(data),4): s.w[phys(base)+i]=struct.unpack_from('<I',data,i)[0]
    def r32(s,a):
        assert a%4==0,hex(a); return s.w.get(phys(a),0)
    def w32(s,a,v):
        assert a%4==0,hex(a); s.w[phys(a)]=v&M32; s.writes.append(phys(a))
    def r16(s,a):
        assert a%2==0; return (s.r32(a&~3)>>((a&2)*8))&0xffff
    def w16(s,a,v):
        w=s.r32(a&~3); sh=(a&2)*8; w=(w&~(0xffff<<sh))|((v&0xffff)<<sh); s.w32(a&~3,w)
class CPU:
    def __init__(s): s.r=[0]*16; s.sr=0x400000f0; s.pr=0; s.pc=0
    @property
    def t(s): return s.sr&1
    def st(s,v): s.sr=(s.sr&~1)|(1 if v else 0)
def execute(c,m,op,pc,delay):
    n=(op>>8)&15; mm=(op>>4)&15; d4=op&15; d8=op&255; top=op>>12; R=c.r
    if op==0x0009: return ('next',None)
    if op==0x000b: return ('delayed',c.pr)
    if top==0 and (op&0xff)==0x02: R[n]=c.sr; return ('next',None)
    if top==1: m.w32((R[n]+4*d4)&M32,R[mm]); return ('next',None)
    if top==2:
        if d4==1: m.w16(R[n],R[mm]); return ('next',None)
        if d4==2: m.w32(R[n],R[mm]); return ('next',None)
        if d4==6: v=R[mm]; R[n]=(R[n]-4)&M32; m.w32(R[n],v); return ('next',None)
        if d4==8: c.st((R[n]&R[mm])==0); return ('next',None)
        if d4==9: R[n]&=R[mm]; return ('next',None)
        if d4==0xb: R[n]|=R[mm]; return ('next',None)
    if top==3:
        if d4==0: c.st(R[n]==R[mm]); return ('next',None)
        if d4==2: c.st(R[n]>=R[mm]); return ('next',None)
        if d4==6: c.st(R[n]>R[mm]); return ('next',None)
        if d4==8: R[n]=(R[n]-R[mm])&M32; return ('next',None)
        if d4==0xc: R[n]=(R[n]+R[mm])&M32; return ('next',None)
    if top==4:
        lo=op&0xff
        if lo==0x00: c.st(R[n]>>31); R[n]=(R[n]<<1)&M32; return ('next',None)
        if lo==0x01: c.st(R[n]&1); R[n]>>=1; return ('next',None)
        if lo==0x08: R[n]=(R[n]<<2)&M32; return ('next',None)
        if lo==0x09: R[n]>>=2; return ('next',None)
        if lo==0x0b: assert not delay; tgt=R[n]; c.pr=(pc+4)&M32; return ('delayed',tgt)
        if lo==0x0e: c.sr=R[n]&0x700083f3; return ('next',None)
        if lo==0x22: R[n]=(R[n]-4)&M32; m.w32(R[n],c.pr); return ('next',None)
        if lo==0x26: c.pr=m.r32(R[n]); R[n]=(R[n]+4)&M32; return ('next',None)
        if lo==0x2b: assert not delay; return ('delayed',R[n])
    if top==5: R[n]=m.r32((R[mm]+4*d4)&M32); return ('next',None)
    if top==6:
        if d4==1: R[n]=sx16(m.r16(R[mm]))&M32; return ('next',None)
        if d4==2: R[n]=m.r32(R[mm]); return ('next',None)
        if d4==3: R[n]=R[mm]; return ('next',None)
        if d4==6:
            v=m.r32(R[mm])
            if n!=mm: R[mm]=(R[mm]+4)&M32
            R[n]=v; return ('next',None)
        if d4==0xd: R[n]=R[mm]&0xffff; return ('next',None)
    if top==7: R[n]=(R[n]+sx8(d8))&M32; return ('next',None)
    if top==8 and n in (9,0xb,0xd,0xf):
        assert not delay
        tgt=(pc+4+2*sx8(d8))&M32
        take=(c.t==1) if n in (9,0xd) else (c.t==0)
        if n in (9,0xb): return ('jump',tgt) if take else ('next',None)
        return ('delayed',tgt) if take else ('delayslot',None)
    if top==9: assert not delay; R[n]=sx16(m.r16(pc+4+2*d8))&M32; return ('next',None)
    if top==0xa: assert not delay; return ('delayed',(pc+4+2*sx12(op&0xfff))&M32)
    if top==0xb: assert not delay; c.pr=(pc+4)&M32; return ('delayed',(pc+4+2*sx12(op&0xfff))&M32)
    if top==0xc and n==9: R[0]&=d8; return ('next',None)
    if top==0xc and n==0xb: R[0]|=d8; return ('next',None)
    if top==0xd: assert not delay; R[n]=m.r32(((pc&~3)+4+4*d8)&M32); return ('next',None)
    if top==0xe: R[n]=sx8(d8)&M32; return ('next',None)
    raise ValueError('unmodelled op %04x at %08x'%(op,pc))
def run(c,m,entry,watch=None,limit=2000000):
    c.pc=entry; steps=0
    while c.pc!=MAGIC:
        steps+=1
        if steps>limit: raise RuntimeError('runaway')
        pc=c.pc
        if watch: watch(c,pc)
        k,t=execute(c,m,m.r16(pc),pc,False)
        if k=='next': c.pc=pc+2
        elif k=='jump': c.pc=t
        else:
            k2,_=execute(c,m,m.r16(pc+2),pc+2,True); assert k2=='next'
            c.pc=t if k=='delayed' else pc+4
    return steps

games={g['id']:g for g in json.load(open(os.path.join(repo,'docs','evidence','cd-audio-corpus-2026-11-20','games.json')))}
def prog(k): return open(os.path.join(games_dir,k,games[k]['boot']),'rb').read()
h32=lambda b,a:struct.unpack_from('<I',b,a)[0]; h16=lambda b,a:struct.unpack_from('<H',b,a)[0]
def lit(b,at):  # mov.l @(disp,pc) target value
    op=h16(b,at); return h32(b,phys(((LOAD+at+4)&~3)+4*(op&255))-phys(LOAD))
class Build:
    def __init__(s,key,init_off,kind):
        s.key=key; s.kind=kind; s.b=prog(key); s.init=LOAD+init_off
        if kind=='v2':
            s.alloc=s.init+0xe4; s.rel=s.init+0x1b0
            s.sent=lit(s.b,init_off+0x18); s.cur=lit(s.b,init_off+0x1a); s.beg=lit(s.b,init_off+4)
            s.bcopy=lit(s.b,init_off+8); s.bytes=lit(s.b,init_off+0xe); s.dcell=lit(s.b,init_off+0x48); s.dtab=lit(s.b,init_off+0x50)
        else:
            s.alloc=s.init+0xe2; s.rel=s.init+0x1b0
            s.sent=lit(s.b,init_off+0x1a); s.cur=lit(s.b,init_off+0x1c); s.beg=lit(s.b,init_off+8)
            s.bcopy=lit(s.b,init_off+6); s.bytes=lit(s.b,init_off+0xe); s.dcell=lit(s.b,init_off+0x46); s.dtab=lit(s.b,init_off+0x4e)
        s.reset()
    def reset(s):
        if not hasattr(s,'base'):
            m=Mem(); io=s.init-LOAD; m.load(s.init,s.b[io:io+0x400])
            to=phys(s.dtab)-phys(LOAD); m.load(s.dtab,s.b[to:to+32])
            for a in (s.sent,s.sent+4,s.cur,s.beg,s.bytes,s.bcopy,s.dcell): m.w[phys(a)]=0x5a5a5a5a  # stale BSS
            s.base=dict(m.w)
        s.m=Mem(); s.m.w=dict(s.base); s.c=CPU()
    def call(s,entry,args,rng,imask,watch=None):
        c=s.c; before=[rng.getrandbits(32) for _ in range(16)]
        before[15]=STACK
        for i,v in enumerate(args): before[4+i]=v&M32
        c.r=list(before); c.pr=MAGIC; c.sr=0x40000000|(imask<<4)|rng.getrandbits(1)
        sr0=c.sr; run(c,s.m,entry,watch)
        changed=[i for i in range(16) if c.r[i]!=before[i]]
        return c.r[0],changed,((c.sr>>4)&15)==imask,c.r[15]==STACK,(c.sr&~0xf1)==(sr0&~0xf1),before
    def state(s,B):
        m=s.m; S=s.sent
        rel=lambda a:'S' if a==S else ('%+#x'%(a-B))
        fl=[]; node=m.r32(S); k=0
        while node!=S and k<5000: fl.append((rel(node),m.r32(node+4))); node=m.r32(node); k+=1
        return dict(free=fl,cursor=rel(m.r32(s.cur)),sent_units=m.r32(S+4),begin=rel(m.r32(s.beg)),
                    bcopy=rel(m.r32(s.bcopy)),bytes=m.r32(s.bytes),table=(m.r32(s.dcell)==s.dtab),
                    t01=(m.r32(s.dtab)==s.alloc and m.r32(s.dtab+4)==s.rel))

def find(b,kind):
    out=[]
    for at in range(0,len(b)-0x270,4):
        if h16(b,at)!=0x2fe6 or h16(b,at+2)!=0x6e53: continue
        if kind=='v2' and h16(b,at+6)==0x741f and h16(b,at+0x1ba)==0x6503: out.append(at)
        if kind=='rev' and h16(b,at+4)==0x741f and h16(b,at+0x1ba)==0x6703 and h16(b,at+0xe2)==0x2fe6: out.append(at)
    assert len(out)==1,out; return out[0]
REV_KEY='063-T38702M-BAKURETSUMUTEKI-BANGAIOH'; V2_KEY='765-T1404N-MS-PAC-MAN-MAZE-MADNESS'
rev=Build(REV_KEY,find(prog(REV_KEY),'rev'),'rev'); v2=Build(V2_KEY,find(prog(V2_KEY),'v2'),'v2')
report={}

# ---- 1. same workload on both builds
def workload(seed,trials=200):
    rng=random.Random(seed); fails=[]; ops=0; regs={'rev':{},'v2':{}}; flags=set()
    for t in range(trials):
        B=0x8c800000+rng.randrange(0,0x1000); N=rng.choice([0x2000,0x10000,0x40000,0x123456,0x3fff00])+rng.randrange(0,64)
        st={}
        for bd in (rev,v2):
            bd.reset(); r0,ch,im,sp,oth,_=bd.call(bd.init,[B,N],random.Random(seed*7+t),rng.randrange(16))
            regs[bd.kind].setdefault('init',set()).update(ch); flags.add(('init',bd.kind,im,sp,oth))
            st[bd.kind]=bd.state(B)
        if st['rev']!=st['v2']: fails.append(('init',t,st)); continue
        live={'rev':[],'v2':[]}
        for i in range(60):
            ops+=1; choice=rng.random(); imask=rng.randrange(16); sub=random.Random(rng.getrandbits(32))
            if choice<0.55 or not live['rev']:
                n=rng.choice([0,1,31,32,33,rng.randrange(1,5000),rng.randrange(1,N+64),N*2])
                res={}
                for bd in (rev,v2):
                    r0,ch,im,sp,oth,_=bd.call(bd.alloc,[n],random.Random(sub.getrandbits(32)),imask)
                    regs[bd.kind].setdefault('alloc',set()).update(ch); flags.add(('alloc',bd.kind,im,sp,oth))
                    res[bd.kind]=r0
                ra=res['rev']-B if res['rev'] else 0; va=res['v2']-B if res['v2'] else 0
                if ra!=va: fails.append(('alloc',t,i,n,ra,va))
                if res['rev']: live['rev'].append(res['rev']); live['v2'].append(res['v2'])
            else:
                if rng.random()<0.1: p={'rev':0,'v2':0}
                else:
                    j=rng.randrange(len(live['rev'])); p={'rev':live['rev'].pop(j),'v2':live['v2'].pop(j)}
                for bd in (rev,v2):
                    r0,ch,im,sp,oth,_=bd.call(bd.rel,[p[bd.kind]],random.Random(sub.getrandbits(32)),imask)
                    regs[bd.kind].setdefault('release',set()).update(ch); flags.add(('release',bd.kind,im,sp,oth))
            a=rev.state(B); b=v2.state(B)
            if a!=b: fails.append(('state',t,i)); break
    return dict(trials=trials,operations=ops,mismatches=len(fails),first=fails[:3],
                regs={k:{f:sorted('r%d'%x for x in v) for f,v in d.items()} for k,d in regs.items()},
                imask_restored_sp_restored_other_sr_bits_kept=sorted(set((f[0],f[1],f[2],f[3],f[4]) for f in flags)))
report['workload']=workload(20261209)
print('workload:',report['workload']['operations'],'operations,',report['workload']['mismatches'],'mismatches')
print('  registers changed (union):',report['workload']['regs'])
print('  (call, build, IMASK restored, SP restored, other SR bits kept):',report['workload']['imask_restored_sp_restored_other_sr_bits_kept'])

# ---- 2. the release hook's replay: enter release+20 with the state the stub leaves
def replay(bd,mode,rng,imask,ptr):
    """mode 'entry': call release normally. 'r7': today's stub (mask in R7, R5 = caller's).
    'r5r7': a shared stub (mask in R5 and R7). R3=0xffffff0f, R0=SR after IMASK15, as the original +0..+18."""
    c=bd.c; before=[rng.getrandbits(32) for _ in range(16)]; before[15]=STACK; before[4]=ptr
    c.r=list(before); c.pr=MAGIC; c.sr=0x40000000|(imask<<4)
    if mode=='entry': run(c,bd.m,bd.rel)
    else:
        sr=c.sr; c.r[7]=(sr>>4)&15
        if mode=='r5r7': c.r[5]=(sr>>4)&15
        c.r[3]=0xffffff0f; c.r[0]=(sr&0xffffff0f)|0xf0; c.sr=c.r[0]
        run(c,bd.m,bd.rel+20)
    return ((c.sr>>4)&15)
def hook_test(seed,count=300):
    rng=random.Random(seed); out={}
    for bd in (rev,v2):
        for mode in ('entry','r7','r5r7'):
            ok=0; heap_same=0; tot=0
            for t in range(count):
                B=0x8c800000; N=0x40000
                bd.reset(); bd.call(bd.init,[B,N],random.Random(t),15)
                ptrs=[bd.call(bd.alloc,[rng.randrange(1,4000)],random.Random(t+1),15)[0] for _ in range(6)]
                ptrs.append(0)
                p=rng.choice(ptrs); imask=rng.randrange(16)
                snap=dict(bd.m.w)
                got=replay(bd,mode,random.Random(t*3),imask,p); after=bd.state(B)
                bd.m.w=snap; replay(bd,'entry',random.Random(t*5),imask,p); ref=bd.state(B)
                tot+=1; ok+=(got==imask); heap_same+=(after==ref)
            out['%s %s'%(bd.kind,mode)]=dict(calls=tot,imask_restored=ok,heap_as_original_entry=heap_same)
    return out
report['release_hook']=hook_test(7)
for k,v in report['release_hook'].items(): print('release hook',k,v)

# ---- 3. what the release sees as PR and SP when the initializer frees the pool; the restart replay at +12
def init_release_pr(bd):
    seen={}
    def w(c,pc):
        if pc==bd.rel and 'pr' not in seen: seen['pr']=c.pr; seen['sp']=c.r[15]
    bd.reset(); bd.call(bd.init,[0x8c800010,0x10000],random.Random(1),15,watch=w)
    return ('caller' if seen['pr']==MAGIC else 'initializer%+#x'%(seen['pr']-bd.init)),STACK-seen['sp']
for bd in (rev,v2):
    pr,depth=init_release_pr(bd); report['init_release_pr_'+bd.kind]=dict(pr=pr,stack_depth_bytes=depth)
    print('initializer -> release: build',bd.kind,'release PR =',pr,'; game stack depth at release entry',depth,'bytes')
def restart_replay(bd,B,N):
    """The heap-restart handler: push R14, R14=R5, R4+=31, R2=begin_copy_cell, R3=begin_cell, R5=-32, JSR init+12."""
    bd.reset(); c=bd.c; c.r=[0x11111111*i&M32 for i in range(16)]; c.r[15]=STACK
    c.r[15]-=4; bd.m.w32(c.r[15],c.r[14]); c.r[14]=N; c.r[4]=(B+31)&M32; c.r[2]=bd.bcopy; c.r[3]=bd.beg; c.r[5]=0xffffffe0
    c.pr=MAGIC; c.sr=0x400000f0; seen={}
    def w(c_,pc):
        if pc==bd.rel and 'pr' not in seen: seen['pr']=c_.pr
    run(c,bd.m,bd.init+12,w); s1=bd.state(B)
    bd.reset(); bd.call(bd.init,[B,N],random.Random(2),15); s2=bd.state(B)
    return s1==s2,('caller' if seen['pr']==MAGIC else 'initializer%+#x'%(seen['pr']-bd.init)),c.r[15]==STACK
for bd in (rev,v2):
    same,pr,sp=restart_replay(bd,0x8c800010,0x10000)
    report['restart_replay_'+bd.kind]=dict(heap_as_normal_call=same,release_pr=pr,sp_balanced=sp)
    print('restart replay at +12: build',bd.kind,'heap as a normal call:',same,'; release PR:',pr,'; SP balanced:',sp)
# ---- 4. the six first instructions: register state at +12 equal between a normal entry and the replay
def state_at_12(bd,B,N):
    bd.reset(); c=bd.c; c.r=[0x01010101*i&M32 for i in range(16)]; c.r[15]=STACK; c.r[4]=B; c.r[5]=N; c.pr=MAGIC
    got={}
    def w(c_,pc):
        if pc==bd.init+12 and not got: got.update(r=list(c_.r),top=bd.m.r32(c_.r[15]))
    run(c,bd.m,bd.init,w)
    return got
for bd in (rev,v2):
    g=state_at_12(bd,0x8c800010,0x10000); r=g['r']
    want={2:bd.bcopy,3:bd.beg,4:(0x8c800010+31)&M32,5:0xffffffe0,14:0x10000,15:STACK-4}
    ok={('r%d'%k):(r[k]==v) for k,v in want.items()}; ok['pushed_r14']=(g['top']==0x01010101*14&M32)
    report['state_at_12_'+bd.kind]=ok; print('state at initializer+12, build',bd.kind,ok)
json.dump(report,open(outp,'w'),indent=1,default=str)
