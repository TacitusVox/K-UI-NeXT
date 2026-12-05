# Study tool (B2): what refers from outside into a loader body [exec, exec+span), as the closure rule sees it.
# Prints offsets and kinds only. usage: python3 -I closure.py PROGRAM EXEC_OFFSET SPAN THUNK_OFFSET
import sys, numpy as np
def scan(path, exec_, span, thunk, load=0x8c010000):
    d=np.fromfile(path,dtype=np.uint8); n=len(d)&~1
    h=d[:n].view('<u2').astype(np.int64); at=np.arange(len(h),dtype=np.int64)*2
    outside=(at<exec_)|(at>=exec_+span)
    out=[]
    big=((h&0xf000)==0xa000)|((h&0xf000)==0xb000)
    disp=(h&0xfff); disp=np.where(disp&0x800,disp-0x1000,disp)
    small=((h&0xff00)==0x8900)|((h&0xff00)==0x8b00)|((h&0xff00)==0x8d00)|((h&0xff00)==0x8f00)
    d8=(h&0xff); d8=np.where(d8&0x80,d8-0x100,d8)
    tb=at+4+2*disp; ts=at+4+2*d8
    for i in np.nonzero(outside&big&(tb>exec_)&(tb<exec_+span)&(tb!=exec_+thunk))[0]: out.append((int(at[i]),'branch12',int(tb[i])-exec_))
    for i in np.nonzero(outside&small&(ts>exec_)&(ts<exec_+span)&(ts!=exec_+thunk))[0]: out.append((int(at[i]),'branch8',int(ts[i])-exec_))
    n4=len(d)&~3
    w=d[:n4].view('<u4').astype(np.int64); wat=np.arange(len(w),dtype=np.int64)*4
    area=w&0xe0000000; phys=w&0x1fffffff
    isdirect=((area==0)|(area==0x80000000)|(area==0xa0000000))&(phys>=0x0c000000)&(phys<0x0d000000)
    wt=phys-(load&0x1fffffff); wout=(wat<exec_)|(wat>=exec_+span)
    for i in np.nonzero(wout&isdirect&(wt>exec_)&(wt<exec_+span)&(wt!=exec_+thunk))[0]: out.append((int(wat[i]),'pointer',int(wt[i])-exec_))
    movl=((h&0xf000)==0xd000)|((h&0xff00)==0xc700)
    tl=((at+4)&~3)+4*(h&0xff)
    for i in np.nonzero(outside&movl&(tl>=exec_)&(tl<exec_+span))[0]: out.append((int(at[i]),'pc-relative long/address',int(tl[i])-exec_))
    movw=((h&0xf000)==0x9000)
    tw=at+4+2*(h&0xff)
    for i in np.nonzero(outside&movw&(tw>=exec_)&(tw<exec_+span))[0]: out.append((int(at[i]),'pc-relative word',int(tw[i])-exec_))
    return sorted(out)
if __name__=='__main__':
    for (pos,kind,rel) in scan(sys.argv[1],int(sys.argv[2],0),int(sys.argv[3],0),int(sys.argv[4],0)):
        print('source %d (%s) -> body+%d'%(pos,kind,rel))
