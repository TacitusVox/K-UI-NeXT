# byhand.py [OUT.tsv] : which changes fit K-UI's own "RAM patches" page (two aligned 32-bit words a game, Standard reader), and the values to type.
# Checks every pair with K-UI's own game_ram_patches.c against the program changed the long way.
import sys,os,glob,struct,subprocess,csv;sys.path[:0]=['/tmp/eu','/tmp']
import mkcf
B=0x8c010000;D='/tmp/eu/byhand'
# games whose change was rewritten to fit two words (each tried in the emulator as written here)
TWO={'123':'8c02869c:ed1a:ed09 8c02869e:2312:710a 8c0286a0:d144:2312 8c0286a2:410b:0009',
# the part of a longer change that matters most (the rest needs the list)
 '174':'8c0464a4:410b:0009 8c0464c0:e10c:e100','251':'8c03095e:e43a:e438 8c02cc16:8b02:0009',
 '201':'8c0103fe:e43a:e438 8c01b9a6:e13a:e138','202':'8c0103fe:e43a:e438 8c01b9a6:e13a:e138','203':'8c0103fe:e43a:e438 8c01b9a6:e13a:e138',
 '224':'8c011204:007a:0038 8c011206:0002:0000 8c0111ea:8b19:0009','109':'8c09b064:e002:e000'}
# what the player still has to do with those two values
ASK={'123':'It still asks 50 or 60. 60 is marked: press A','201':'It still asks 50 or 60: choose 60','202':'It still asks 50 or 60: choose 60','203':'It still asks 50 or 60: choose 60','109':'Leave its TEST item alone','015':'It still asks for the language'}
def main(out):
    exe=D+'/apply'
    subprocess.run(['gcc','-O1','-Wall','-I',D+'/inc','-o',exe,D+'/t.c',D+'/game_ram_patches.c'],check=True)
    T={r['entry']:r for r in csv.DictReader(open('/tmp/eu/out/library.tsv'),delimiter='\t')}
    done=set();rows=[];no=[]
    by={}
    for e in T: by.setdefault(mkcf.key(glob.glob('/tmp/eu/g/%s-*'%e)[0]),[]).append(e)
    for l in open('/tmp/eu/chg.txt'):
        if l.startswith('#') or not l.strip(): continue
        n,c,ch=[x.strip() for x in l.split('|')]
        if c=='row' or 'stub' in ch or n not in T: continue
        k=mkcf.key(glob.glob('/tmp/eu/g/%s-*'%n)[0])
        if k in done: continue
        done.add(k)
        b=open(mkcf.progfile(glob.glob('/tmp/eu/g/%s-*'%n)[0]),'rb').read();w=bytearray(b);words={}
        for t in TWO.get(n,ch).split():
            a,o,v=t.split(':');at=int(a,16)-B
            for i in range(0,len(o)//2,2):
                # halfwords of a longer value are in memory order, low half first
                oo=int(o,16)>>(8*i)&0xffff;vv=int(v,16)>>(8*i)&0xffff
                assert struct.unpack_from('<H',b,at+i)[0]==oo,(n,t)
                struct.pack_into('<H',w,at+i,vv);words[(at+i)&~3]=1
        name=T[n]['title']
        if len(b)>12<<20: no.append((name,'over 12 MB'));continue
        if len(words)>2: no.append((name,len(words)));continue
        p=[(B+a,struct.unpack_from('<I',w,a)[0]) for a in sorted(words)]
        f='/dev/shm/bh_%s'%n;open(f,'wb').write(b)
        r=subprocess.run([exe,f]+['%08x'%x for q in p for x in q],capture_output=True);os.remove(f)
        assert r.returncode==0 and r.stdout==bytes(w),(n,r.returncode,r.stderr)
        rows.append([T[n]['group'],' '.join(by[k]),name,' / '.join('%s %s'%(T[e]['product'],T[e]['version']) for e in by[k]),c]+(['%08X'%x for q in p for x in q]+['']*4)[:4]+[ASK.get(n,'')])
    with open(out,'w') as f:
        f.write('group\tentries\ttitle\tproduct, version\tclass\taddress 1\tvalue 1\taddress 2\tvalue 2\tstill to do\n')
        for r in rows: f.write('\t'.join(r)+'\n')
    print(len(rows),'programs fit,',len(set(r[2] for r in rows)),'titles;',len(no),'programs do not:',sorted(set(no),key=str))
main(sys.argv[1] if len(sys.argv)>1 else '/tmp/eu/out/by-hand.tsv')
