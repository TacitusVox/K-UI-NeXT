import sys,struct
D=open(sys.argv[1],'rb').read();B=0x8c010000
M32=0xffffffff
def f2i(x): return struct.unpack('<I',struct.pack('<f',x))[0]
def i2f(x): return struct.unpack('<f',struct.pack('<I',x&M32))[0]
def s32(x): x&=M32; return x-(1<<32) if x>>31 else x
def s8(x): return x-256 if x&128 else x
END=0xdead0000
class C:
    def __init__(s):
        s.m=bytearray(D)+bytearray(0x8cff0000-B-len(D)); s.r=[0]*16; s.f=[0.0]*16; s.ful=0; s.T=0; s.pr=0; s.macl=0; s.r[15]=0x8cfe0000; s.h={}
    def rd(s,a,n): return int.from_bytes(s.m[a-B:a-B+n],'little')
    def wr(s,a,v,n): s.m[a-B:a-B+n]=(v&((1<<8*n)-1)).to_bytes(n,'little')
    def call(s,pc,*a,fa=()):
        for i,v in enumerate(a): s.r[4+i]=v&M32
        for i,v in enumerate(fa): s.f[4+i]=v
        s.pr=END; n=0
        while pc!=END:
            if pc in s.h: s.h[pc](s); pc=s.pr; continue
            pc=s.step(pc); n+=1
            assert n<200000
        return s.r[0]
    def step(s,pc):
        o=s.rd(pc,2); R=s.r;F=s.f; n=o>>8&15; m=o>>4&15; d=o&15; k=o>>12; nx=pc+2
        def br(t): s.step(pc+2); return t
        if o==9: pass
        elif o==0xb: t=s.pr; return br(t)
        elif k==0xe: R[n]=s8(o&255)&M32
        elif k==0xd: R[n]=s.rd((pc&~3)+4+4*(o&255),4)
        elif k==9: v=s.rd(pc+4+2*(o&255),2); R[n]=(v-0x10000 if v>>15 else v)&M32
        elif k==7: R[n]=(R[n]+s8(o&255))&M32
        elif k in(0xa,0xb):
            x=o&0xfff; x-=0x1000 if x&0x800 else 0; t=pc+4+2*x
            if k==0xb: s.step(pc+2); s.pr=pc+4; return t
            return br(t)
        elif k==8 and n in(9,11,13,15):
            t=pc+4+2*s8(o&255); take=s.T if n in(9,13) else not s.T
            if n>=13: s.step(pc+2); return t if take else pc+4
            return t if take else nx
        elif k==8 and n==8: s.T=int(R[0]==s8(o&255)&M32)
        elif o>>8==0xc7: R[0]=(pc&~3)+4+4*(o&255)
        elif k==6 and d==3: R[n]=R[m]
        elif k==6 and d==2: R[n]=s.rd(R[m],4)
        elif k==6 and d==6: v=s.rd(R[m],4); R[m]=(R[m]+4)&M32; R[n]=v
        elif k==2 and d==2: s.wr(R[n],R[m],4)
        elif k==2 and d==6: v=R[m]; R[n]-=4; s.wr(R[n],v,4)
        elif k==2 and d==8: s.T=int(R[n]&R[m]==0)
        elif k==2 and d==9: R[n]&=R[m]
        elif k==2 and d==11: R[n]|=R[m]
        elif k==1: s.wr(R[n]+4*d,R[m],4)
        elif k==5: R[n]=s.rd(R[m]+4*d,4)
        elif k==0 and d==6: s.wr(R[n]+R[0],R[m],4)
        elif k==0 and d==14: R[n]=s.rd(R[m]+R[0],4)
        elif k==0 and d==7: s.macl=R[n]*R[m]&M32
        elif k==3 and d in(0,2,3,6,7,8,12):
            a,b=R[n],R[m]
            if d==0:s.T=int(a==b)
            elif d==2:s.T=int(a>=b)
            elif d==3:s.T=int(s32(a)>=s32(b))
            elif d==6:s.T=int(a>b)
            elif d==7:s.T=int(s32(a)>s32(b))
            elif d==8:R[n]=(a-b)&M32
            else:R[n]=(a+b)&M32
        elif k==4:
            l=o&255
            if l==0x0b: t=R[n]; s.step(pc+2); s.pr=pc+4; return t
            elif l==0x2b: t=R[n]; return br(t)
            elif l==0x22: R[n]-=4; s.wr(R[n],s.pr,4)
            elif l==0x26: s.pr=s.rd(R[n],4); R[n]+=4
            elif l==0x11: s.T=int(s32(R[n])>=0)
            elif l==0x15: s.T=int(s32(R[n])>0)
            elif l==0x00: s.T=R[n]>>31; R[n]=R[n]<<1&M32
            elif l==0x08: R[n]=R[n]<<2&M32
            elif l==0x5a: s.ful=R[n]
            else: raise Exception(hex(pc)+' '+hex(o))
        elif k==0 and o&255==0x5a: R[n]=s.ful
        elif k==0 and o&255==0x1a: R[n]=s.macl
        elif k==0 and o&255==0x29: R[n]=s.T
        elif k==0xf:
            g=lambda x:i2f(f2i(x))
            if d==0:F[n]=g(F[n]+F[m])
            elif d==1:F[n]=g(F[n]-F[m])
            elif d==2:F[n]=g(F[n]*F[m])
            elif d==3:F[n]=g(F[n]/F[m])
            elif d==4:s.T=int(F[n]==F[m])
            elif d==5:s.T=int(F[n]>F[m])
            elif d==6:F[n]=i2f(s.rd(R[m]+R[0],4))
            elif d==7:s.wr(R[n]+R[0],f2i(F[m]),4)
            elif d==8:F[n]=i2f(s.rd(R[m],4))
            elif d==9:F[n]=i2f(s.rd(R[m],4));R[m]+=4
            elif d==10:s.wr(R[n],f2i(F[m]),4)
            elif d==11:R[n]-=4;s.wr(R[n],f2i(F[m]),4)
            elif d==12:F[n]=F[m]
            elif o&255==0x2d:F[n]=g(float(s32(s.ful)))
            elif o&255==0x3d:s.ful=int(F[n])&M32
            elif o&255==0x8d:F[n]=0.0
            elif o&255==0x9d:F[n]=1.0
            else: raise Exception(hex(pc)+' '+hex(o))
        else: raise Exception('op %x at %x'%(o,pc))
        return nx
class Game:
    def __init__(g,log=True):
        c=g.c=C(); g.t=1000; g.st=0; g.trk=0; g.end=0; g.rep=0; g.vol=0; g.log=log; g.ev=[]; g.plays=0
        LEN={5:158,13:22,14:234,12:7,4:94,16:159,17:164}
        def ret(v): 
            def h(c): c.r[0]=v&M32
            return h
        def tm(c): c.r[0]=g.t
        def play(c):
            g.st=1;g.trk=c.r[4];g.rep=c.r[6];g.end=g.t+1000*LEN.get(g.trk,100);g.plays+=1;g.say('DRIVE: PLAY track %d repeat %d'%(g.trk,g.rep));c.r[0]=0
        def stop(c):
            if g.st==1:g.say('DRIVE: stop')
            g.st=0;c.r[0]=0
        def pause(c): 
            g.say('DRIVE: pause (state %d)'%g.st); g.st=2 if g.st==1 else g.st;c.r[0]=0
        def rel(c): g.say('DRIVE: release'); g.st=1 if g.st==2 else g.st;c.r[0]=0
        def stat(c): c.r[0]=3 if g.st==1 else 1
        def vol(c): g.vol=c.r[4];c.r[0]=1
        def ms(c):
            for i in range(c.r[6]): c.m[c.r[4]-B+i]=c.r[5]&255
        seed=[12345]
        def rnd(c): seed[0]=seed[0]*1103515245+12345&0x7fffffff; c.r[0]=seed[0]>>8
        c.h={0x8c03f63a:tm,0x8c03f8c0:lambda c:g.say('GAME ERROR %s'%D[c.r[4]-B:c.r[4]-B+60].split(b'\0')[0].decode()),0x8c03f8c4:ret(0),0x8c182de4:play,0x8c182e14:stop,0x8c182e2c:pause,0x8c182e4e:rel,0x8c182db4:stat,0x8c129d1c:vol,0x8c129de4:ret(1),0x8c128480:ms,0x8c150fdc:rnd}
        c.wr(0x8c175710,1,4)
        c.call(0x8c0ebf06); c.call(0x8c0ec05c,75); g.dead=0; g.setv=75
    def say(g,x):
        g.ev.append((g.t,x))
        if g.log: print('  %7.2f s  %s'%(g.t/1000,x))
    def L(g,a): return g.c.rd(a,4)
    def S(g): return 'manager state %d, remembered %d, track %d, driver state %d'%(g.L(0x8c1765dc),g.L(0x8c1765e0),g.L(0x8c1765f0),g.L(0x8c175624))
    def run(g,sec):
        for _ in range(int(sec*60)):
            g.t+=17
            if g.st==1 and g.t>=g.end and g.rep==0: g.st=0; g.say('DRIVE: track ended')
            if g.dead and g.t>=g.dead:            # 8C09B774..8C09B80A
                g.c.call(0x8c0ec0d2)
                if g.c.call(0x8c05165a)==0: g.c.call(0x8c0ec090,24)
                else: g.c.call(0x8c05134e,0,0)
                g.dead=0
            g.c.call(0x8c0ec140)
    def slider(g,v): g.say('YOU: move the music slider to %d'%v); g.dead=g.t+1000; g.c.call(0x8c0ec05c,v)
    def leave(g):                                 # 8C09C302..8C09C38C
        g.say('YOU: leave the audio menu')
        if g.c.call(0x8c05165a)==24: g.c.call(0x8c0ec09e)
        else: g.c.call(0x8c05134e,45,60); g.c.call(0x8c0ec0a8)
        g.dead=0
    def pause(g): g.say('YOU: open the pause menu'); g.c.call(0x8c0ec0a8)
    def resume(g): g.say('YOU: close the pause menu'); g.c.call(0x8c0ec0d2)
    def mission(g,t,loop=1): g.say('GAME: mission music, track number %d'%t); g.c.call(0x8c0ec020); g.c.call(0x8c0ebf6a,t,loop); g.c.call(0x8c0ebfaa)
    def over(g): g.say('GAME: game over tune'); g.c.call(0x8c0ebf6a,23,0); g.c.call(0x8c0ebfaa)
    def allstop(g): g.say('GAME: stop all music (new level or title)'); g.c.call(0x8c0ec020)
