# SPDX-License-Identifier: GPL-3.0-only
import sys,glob; sys.path.insert(0,__import__('os').environ['KUI_REPO']+'/tools')
import wce_measure as w, wce_probe_data as wd
from collections import Counter
B=__import__('os').environ['KUI_SESSIONS']+'/'
src=open(__import__('os').environ['KUI_ANALYSIS']+'/lib.py').read().split('S=wd.read')[0]
exec([l for l in open(__import__('os').environ['KUI_ANALYSIS']+'/lib.py') if l.startswith('U=')][0]); US=set(U)
exec([l for l in open(__import__('os').environ['KUI_ANALYSIS']+'/lib.py') if l.startswith('def loop')][0])
def load(d):
    out=[]
    for s in wd.read(B+d+'/WCEDATA.BIN',None,B+d+'/dumps')['sessions']:
        if s.get('state')!='complete': continue
        im=open(s['dump_file'],'rb').read(); r=w.decode(im,s['terminal']['seed']['reserved'])
        out.append((s['stage']['ip']['title'],r,w.Places(im,int(s['terminal']['registers']['TTB'],16),int(s['stage']['rom_header'],16))))
    return out
def weight(r):
    b=r['samples']; return sum(loop(s['pc']) for s in b)/sum(s['pc'] in US for s in b)
if __name__=='__main__':
    old,new=load('meas-in'),load('meas2')
    for tag,g in(('old',old),('new',new)):
        W=weight(g[-1][1]); 
        for t,r,p in g:
            h=r['head']; a=w.analyse(r,p); n=len(r['samples'])
            print(tag,t,'%.0fs'%h['seconds'],w.clean_blocks(r),'losses',h['losses'],'slow',h['slow_all'],'blocks',h['irq_blocks'],h['call_blocks'],'irq us/blk %.1f'%(h['irq_s']*1e6/h['irq_blocks']),'pct',a['reader_pct'],'pic/s',a['pictures_s'],'W %.2f'%W,a['warnings'])
