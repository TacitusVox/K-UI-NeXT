# SPDX-License-Identifier: GPL-3.0-only
import sys,glob; sys.path.insert(0,__import__('os').environ['KUI_REPO']+'/tools')
import wce_measure as w, wce_probe_data as wd
from collections import Counter
D=__import__('os').environ['KUI_SESSIONS']+'/meas-in/'
F=sorted(glob.glob(D+'dumps/*.ram')); N=['MaxPool A','MaxPool B','SnoCross','BAM4']
S=wd.read(D+'WCEDATA.BIN',None,D+'dumps')['sessions']
R=[];P=[]
for f,s in zip(F,S):
    im=open(f,'rb').read(); R.append(w.decode(im,0x8cf90000))
    P.append(w.Places(im,int(s['terminal']['registers']['TTB'],16),int(s['stage']['rom_header'],16)))
U=[0x8c01239a,0x8c0123a4,0x8c012450,0x8c01734c,0x8c017358,0x8c017362,0x8c017366,0x8c01737a,0x8c01738a,0x8c017390,0x8c017420,0x8c017426,0x8c01742a,0x8c017528,0x8c01752e,0x8c017544,0x8c01754c,0x8c017552,0x8c017560,0x8c0175be,0x8c0175c4,0x8c0175ce,0x8c0175d6,0x8c017606,0x8c01761c,0x8c017622,0x8c01762a,0x8c01764c,0x8c0176b4,0x8c0176c2,0x8c0176c8,0x8c0176ce,0x8c02cc56,0x8c02cc5e]
US=set(U)
def loop(pc): return 0x8c012394<=pc<=0x8c0123a6 or 0x8c01244e<=pc<=0x8c012460 or 0x8c017340<=pc<0x8c0176d2 or 0x8c02cc40<=pc<0x8c02cc6e
b=R[3]['samples']; W=sum(loop(s['pc']) for s in b)/sum(s['pc'] in US for s in b)
