# mkrows.py OUT.inc : writes every change of chg.txt as rows for K-UI's own 60 Hz list (the format of include/kui/game_tv60_catalog.inc). Offsets are in the program, one edit per halfword, one row per disc release.
import sys,glob,re,subprocess,zlib,collections;sys.path.insert(0,'/tmp/eu')
import mkcf,allchg,table
G={n:r for r in table.ROWS for n in r[1].split()}
NOTE={'num':'picture numbers','row':'in K-UI already','stub':'picture numbers and the one in six routine','refuse':'starts on a US console','fast':'the one in six routine, or its own 50 Hz set','uneven':'read only','page':'answers its 50 or 60 question','page-read':'answers its 50 or 60 question, read only','movie':'movie rate'}
LATER={'514':'408','515':'408'}
def dirof(n): return glob.glob('/tmp/eu/g/%s-*'%n)[0]
def expand(n,ch):
    x=[]
    for t in ch:
        if t.startswith('stub'):
            r=subprocess.run(['python3','/tmp/eu/skip6.py',t.split('=')[0],n]+t.split('=')[1:],capture_output=True,text=True).stdout.split()
            x+=[y for y in r if re.fullmatch('[0-9a-f]{8}:[0-9a-f]{4}:[0-9a-f]{4}',y)]
        else: x.append(t)
    return sorted((int(a,16)-0x8c010000,int(b,16),int(c,16)) for a,b,c in (t.split(':') for t in x))
def ident(n):
    d=dirof(n);ip=open(d+'/IP.BIN','rb').read();b=open(mkcf.progfile(d),'rb').read()
    a=ip[0x30:0x38].decode('latin1')
    return ip[0x40:0x4a].decode('latin1').rstrip(),ip[0x4a:0x50].decode('latin1').rstrip(),'E' if a[2]=='E' else 'U' if a[1]=='U' else a[0],len(b),zlib.crc32(b)&0xffffffff
def esc(s): return s.replace('\\','\\\\').replace('"','\\"')
if __name__=='__main__':
    ch={};cl={}
    for n,c,x in allchg.rows(): ch[n]=x;cl[n]=c
    # every disc in the table with the same program as a listed one takes its row
    bykey=collections.OrderedDict()
    for n in ch: bykey.setdefault(mkcf.key(dirof(n)),n)
    for a in sorted(glob.glob('/tmp/eu/g/*')):
        n=a.split('/')[-1][:3];k=mkcf.key(a)
        if k in bykey and n not in ch and n in G: ch[n]=None;cl[n]=cl[bykey[k]]
    E=collections.OrderedDict();rows=[];seen=set();tot=0
    for n in sorted(ch,key=lambda n:(bykey[mkcf.key(dirof(n))],n)):
        lead=bykey[mkcf.key(dirof(n))]
        if lead not in E:
            E[lead]=expand(lead,ch[lead]);tot+=len(E[lead])
        i=ident(n)
        if i in seen: continue
        seen.add(i);rows.append((lead,n,i))
    o=['/* Every change of the study of the European library as rows for the 60 Hz list (include/kui/game_tv60_catalog.inc).','   Made by mkrows.py from changes.txt. Not built into any reader yet. */']
    for l,e in E.items():
        r=G.get(l) or G[LATER[l]]
        o.append('/* %s: %s */'%(r[2].replace('*/',''),NOTE[cl[l]]))
        o.append('static const struct kui_game_vga_edit kui_tv60_eu_%s[] = {'%l)
        for k in range(0,len(e),4): o.append('    '+' '.join('{0x%06x, 0x%04x, 0x%04x},'%t for t in e[k:k+4]))
        o.append('};')
    o.append('static const struct kui_game_vga_profile kui_game_tv60_profiles[] = {')
    for l,n,i in rows: o.append('    {"%s", "%s", \'%s\', %du, 0x%08xu, kui_tv60_eu_%s, sizeof(kui_tv60_eu_%s) / sizeof(kui_tv60_eu_%s[0]), NULL, 0, NULL, 0},'%(esc(i[0]),esc(i[1]),i[2],i[3],i[4],l,l,l))
    o.append('};')
    open(sys.argv[1],'w').write('\n'.join(o)+'\n')
    print('programs',len(E),'rows',len(rows),'halfwords',tot,'table bytes',8*tot+44*len(rows))
