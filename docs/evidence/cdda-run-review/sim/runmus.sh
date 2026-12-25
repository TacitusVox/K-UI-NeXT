#!/bin/bash
# runmus.sh MODE FIRST SEEDS SECONDS
cd /tmp/rev-dma/sim2
for K in kb1 kb0; do ./t_music-$K /tmp/rev-dma/$K $2 $3 $4 "$1" > mus-$K-$1.txt 2>&1 & done; wait
for K in kb1 kb0; do echo "== $K mode '$1'"; python3 - mus-$K-$1.txt <<'PY'
import re,sys
t=open(sys.argv[1]).read().splitlines()
sec=rd=ab=0;dry=dms=wrong=runs=short=0;audio=0;wr=0;mb=[];wc=wi=wh=0;badd=badc=0;stops=[]
for l in t:
    if 'STOP' in l: stops.append(l[:300]); continue
    m=re.match(r'seed \d+: ([\d.]+) s, reads (\d+) \((\d+) aborted\) ([\d.]+) MB/s worst read (\d+) ms \| audio ([\d.]+) KB/s, dry (\d+) times \((\d+) ms\), wrong bytes (\d+), heartbeat visits (\d+) worst ([\d.]+) ms \| runs (\d+) short (\d+) blocks (\d+) \| bad dma (\d+) cpu (\d+), call ([\d.]+) irq ([\d.]+)',l)
    if not m: 
        if l.strip() and not l.startswith('fails'): print('  other:',l[:200])
        continue
    g=m.groups(); s=float(g[0]); sec+=s; rd+=int(g[1]); ab+=int(g[2]); mb.append(float(g[3])); wr=max(wr,int(g[4])); audio+=float(g[5])*s; dry+=int(g[6]); dms+=int(g[7]); wrong+=int(g[8]); wh=max(wh,float(g[10])); runs+=int(g[11]); short+=int(g[12]); badd+=int(g[14]); badc+=int(g[15]); wc=max(wc,float(g[16])); wi=max(wi,float(g[17]))
print('  %.0f s, reads %d (%d aborted), %.2f MB/s, worst read %d ms | audio %.1f KB/s dry %.1f ms/s wrong %d | runs %d short %d | bad %d/%d | worst call %.1f irq %.1f heartbeat %.2f ms | stops %d'%(sec,rd,ab,sum(mb)/max(1,len(mb)),wr,audio/max(sec,.001),dms/max(sec,.001),wrong,runs,short,badd,badc,wc,wi,wh,len(stops)))
for x in stops[:4]: print('   ',x)
PY
done
