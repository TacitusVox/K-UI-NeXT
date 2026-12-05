# Study tool (B2): which halfwords or words of a program refer into the interior of a patch window, as the
# production scanner (src/core/vmu_native_patch.c) sees them. Prints offsets and kinds only.
# usage: python3 -I interior.py PROGRAM BEGIN_OFFSET BYTES [BEGIN_OFFSET BYTES ...]
import sys, numpy as np
def scan(path, wins, load=0x8c010000):
    d=np.fromfile(path,dtype=np.uint8); n=len(d)&~1
    h=d[:n].view('<u2').astype(np.int64); at=np.arange(len(h),dtype=np.int64)*2
    out=[]
    big=((h&0xf000)==0xa000)|((h&0xf000)==0xb000)
    disp=(h&0xfff); disp=np.where(disp&0x800,disp-0x1000,disp)
    small=((h&0xff00)==0x8900)|((h&0xff00)==0x8b00)|((h&0xff00)==0x8d00)|((h&0xff00)==0x8f00)
    d8=(h&0xff); d8=np.where(d8&0x80,d8-0x100,d8)
    tb=at+4+2*disp; ts=at+4+2*d8
    n4=len(d)&~3
    w=d[:n4].view('<u4').astype(np.int64); wat=np.arange(len(w),dtype=np.int64)*4
    area=w&0xe0000000; phys=w&0x1fffffff
    isram=((area==0)|(area==0x80000000)|(area==0xa0000000))&(phys>=0x0c010000)&(phys<0x0d000000)
    wt=phys-(load&0x1fffffff)
    for (b,s) in wins:
        for i in np.nonzero(big&(tb>b)&(tb<b+s))[0]: out.append((int(at[i]),'branch12',int(h[i]),int(tb[i]),b))
        for i in np.nonzero(small&(ts>b)&(ts<b+s))[0]: out.append((int(at[i]),'branch8',int(h[i]),int(ts[i]),b))
        for i in np.nonzero(isram&(wt>b)&(wt<b+s))[0]: out.append((int(wat[i]),'pointer',int(w[i]),int(wt[i]),b))
    return sorted(out)
if __name__=='__main__':
    a=sys.argv[2:]; wins=[(int(a[i],0),int(a[i+1],0)) for i in range(0,len(a),2)]
    for (pos,kind,val,target,b) in scan(sys.argv[1],wins):
        print('source %d (%s, %s)  target window+%d (window at %d)'%(pos,kind,('op %04x'%val) if kind!='pointer' else 'aligned word',target-b,b))
