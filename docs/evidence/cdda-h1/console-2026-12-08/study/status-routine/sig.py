# Look for Heisei's sound-library routines (by their instruction bytes) in other programs.
# Prints only offsets, counts and hashes; no game bytes.
import sys, hashlib
G='/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad/cdaudio-20nov/games/'
heisei=open(G+'550-T2202M-HEISEI-MAJANSOU/1ST_READ.BIN','rb').read()
BASE=0x8c010000
def at(a,n): return heisei[a-BASE:a-BASE+n]
sigs={'g2read_8c1071c4':at(0x8c1071c4,24),'status_8c0e6734':at(0x8c0e6734,24),
      'peek_8c12656c':at(0x8c12656c,20),'sweep_8c0162b4':at(0x8c0162b4,24),'shotnew_8c0e681c':at(0x8c0e681c,20)}
for k,v in sigs.items(): print(k, 'sig sha', hashlib.sha256(v).hexdigest()[:12], 'len', len(v))
for name in sys.argv[1:]:
    data=open(G+name+'/1ST_READ.BIN','rb').read() if not name.endswith('.BIN') else open(name,'rb').read()
    print('==', name, len(data), hashlib.sha256(data).hexdigest()[:12])
    for k,v in sigs.items():
        hits=[]; i=data.find(v)
        while i>=0 and len(hits)<5: hits.append(hex(BASE+i)); i=data.find(v,i+2)
        print('  ',k,hits)
