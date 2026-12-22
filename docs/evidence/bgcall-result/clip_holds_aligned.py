# SPDX-License-Identifier: GPL-3.0-only
"""clip_holds.py with each frame shifted onto the one before it (phase correlation) first, for a hand-held clip.

    python3 clip_holds_aligned.py CLIP.mp4 START_S END_S   (run from the repository root)
"""
import sys, numpy as np
sys.path.insert(0,'docs/evidence/bgcall-result')
from clip_holds import frames
path,lo,hi=sys.argv[1],float(sys.argv[2]),float(sys.argv[3])
t,img=frames(path)
sel=np.nonzero((t>=lo)&(t<=hi))[0]
win=np.hanning(180)[:,None]*np.hanning(320)[None,:]
out=[]
for i in sel:
    a=img[i-1].astype(np.float32); b=img[i].astype(np.float32)
    A=np.fft.fft2((a-a.mean())*win); B=np.fft.fft2((b-b.mean())*win)
    R=A*np.conj(B); R/=np.abs(R)+1e-9; c=np.fft.ifft2(R).real
    dy,dx=np.unravel_index(np.argmax(c),c.shape)
    if dy>90: dy-=180
    if dx>160: dx-=320
    bs=np.roll(b,(dy,dx),(0,1))
    m=8+max(abs(dy),abs(dx))
    d=np.abs(a[m:-m,m:-m]-bs[m:-m,m:-m]).mean()
    out.append((t[i],dx,dy,d))
d=np.array([o[3] for o in out]); held=d<0.7
runs=[];k=0
while k<len(held):
    if held[k]:
        j=k
        while j+1<len(held) and held[j+1]: j+=1
        runs.append((out[k][0],j-k+1)); k=j+1
    else: k+=1
print(path, 'frames',len(d),'held',held.sum(),'runs>=3',[(round(s,2),n) for s,n in runs if n>=3])
print(' max shift', max(abs(o[1])+abs(o[2]) for o in out), 'hist', np.histogram(d,[0,.2,.4,.6,.7,.8,1,1.5,2,3,5,100])[0].tolist())
