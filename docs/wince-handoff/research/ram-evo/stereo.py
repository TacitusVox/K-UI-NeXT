# SPDX-License-Identifier: GPL-3.0-only
"""Confirm continuous CD audio in a private stock run by correlating the stereo side signal."""
import numpy as np
import os,json,csv
from pathlib import Path
from chd_reader import Disc,UNIT
def channel(buf):
    v=buf.reshape((-1,2)).astype('f')
    return v[:,0]-v[:,1]
def ncc(a,b):
    w=1<<(len(a)+len(b)-2).bit_length()
    cv=np.fft.irfft(np.fft.rfft(a[::-1],w)*np.fft.rfft(b,w),w)[len(a)-1:len(b)]
    p=np.cumsum(np.append(0.,b*b))
    rms=p[len(a):]-p[:-len(a)]
    return cv/np.sqrt(np.maximum(1,rms*float(np.sum(a*a))))
frames={int(x['iteration']):int(x['stereo_pairs']) for x in csv.DictReader(open('telemetry.csv'))if x.get('stereo_pairs')}
last=min(6000,max(frames)//60*60)
f=frames[5100]
buf=channel(np.fromfile('sound.raw','<i2'))
expected=[]
with Disc(Path(os.environ['EVO'])) as d:
    for n,(a,b,store,kind) in enumerate(d.tracks,1):
        if kind!='AUDIO' or a<45000:continue
        blocks=[]
        for j in range(1500):
            at,pos=divmod((store+j)*UNIT,d.hunk)
            if d.cached!=at:
                d.verify(d.lib.chd_read(d.fd,at,d.buf)); d.cached=at
            blocks.append(d.buf[pos:pos+2352])
        y=channel(np.frombuffer(b''.join(blocks),'>i2'))
        u=ncc(buf[f:frames[last]:4],y[::4])
        i=np.argmax(abs(u))
        s=4*int(i)
        detail=[]
        for frame in range(5100,last,60):
            start=frames[frame]; end=frames[frame+60]
            p=s+start-f
            q=ncc(buf[start:end],y[max(0,p-24):p+(end-start)+24])
            j=int(np.argmax(abs(q)))
            detail.append([frame,round(float(q[j]),5),max(0,p-24)+j-(start-f)])
        expected.append(dict(track=n,downsampled=round(float(u[i]),5),refined_lag_by_60_steps=detail))
print(json.dumps(dict(start=5100,end=last,pair0=f,pair1=frames[last],correlations=expected),indent=1))
