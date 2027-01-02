# conrecord.py OUT : the record of the owner's console for every European disc that ran there, beside how the study sorts it
import sys,csv,re;sys.path.insert(0,'/tmp/eu')
import conhz
T={r['entry']:r for r in csv.DictReader(open('/tmp/eu/out/library.tsv'),delimiter='\t')}
SAY={'132':'picture sits low','193':"picture about a third low as sold; whole with K-UI's change",'192':'picture sits low','038':'picture a third low','295':'picture a third low','287':'picture a third low; once "too distorted to play"',
'180':'shifting picture','179':'plays; picture offset','258':"menu a third low as sold; plays with K-UI's change",'119':'the picture trouble common on European discs','275':'the picture trouble common on European discs',
'253':"shows its refusal page; plays with K-UI's change",'219':"plays; K-UI's CD music reader changes it by itself",'190':'the console restarted; the game was never seen','098':'the menu only',
'303':'plays; stray lines at the top and bottom of its menus, as the US disc has at the top','184':'plays, nothing said about the picture','224':'plays, nothing said about the picture','251':'plays, nothing said about the picture'}
extra={'197':('plays','evidence/cdda-c-l/ReVolt-E1b/README.md (branch codex/cdda-c-l)'),'014':('plays','cdda-class-launch-result.md:34'),'410':('plays','stragglers-for-3.0-build.md:114 (branch claude/project-thread-0yp3i2)'),'412':('plays','stragglers-for-3.0-build.md:114 (branch claude/project-thread-0yp3i2)')}
S={}
for l in open('/tmp/eu/console-src.txt'):
    n,k,s=l.strip().split('|');S[n]=(k,s)
S.update(extra)
also={'157':'BDDED551','401':'3AD7C449','259':'50B0DEFC','287':'CDA7D79C'}   # the game program behind the disc's first program
ownrow={'193':('a33a7ad36e7e','f44a296bc308'),'253':(None,'d94198d6b3f1'),'258':(None,'1d2c1d1df3ee')}
def reps(n):
    c=also.get(n) or T[n]['crc32'].upper().replace('0X','').zfill(8)
    v=[]
    for k,x in conhz.rows.items():
        y=x[0]
        if k[0]==c and y['rate'] and y['sec']>=5: v.append((y['dry'] or 0,-y['sec'],y,k[1],conhz.where(k,y)))
    own=[q for q in v if norm(q[2]['product'])[:7]==norm(T[n]['product'])[:7]]   # a US disc can hold the same program
    v=own or v
    v.sort(key=lambda q:q[:2]);return v
norm=lambda s:re.sub(r'[\s\-]','',s.upper())
rows=[];n50=n60=0;S50=[];S60=[]
for n in sorted(S):
    r=T[n];k,s=S[n];v=reps(n);a=b=src='' 
    def show(z): return '%.1f'%z[2]['rate'],'%.0f'%z[2]['sec'],z[4]
    if n in ownrow:
        o,c=ownrow[n]
        f=[z for z in v if z[3]==o] if o else []
        g=[z for z in v if z[3]==c]
        sold=show(f[0]) if f else ('','','')
        new=show(g[0]) if g else ('','','')
    else:
        sold=show(v[0]) if v else ('','','');new=('','','')
    w=sold[0] or new[0]
    if w:
        (S50 if float(w)<52 else S60).append(n)
    rows.append([n,r['title'],r['product'],r['group'],r['change'],sold[0],new[0],sold[1] or new[1],'; '.join(x for x in (sold[2],new[2]) if x),SAY.get(n,'plays'),s])
if __name__=='__main__':
    with open(sys.argv[1],'w') as f:
        f.write('\t'.join(['entry','title','product','sorted as','change on the list','pictures a second on the console, as sold',"the same with K-UI's own change",'seconds of music counted','report','the record says','where'])+'\n')
        for r in rows: f.write('\t'.join(r)+'\n')
    print('discs with a console record',len(rows),'| with a measured picture rate',len(S50)+len(S60),'| at 50:',len(S50),S50,'| at 60:',len(S60))
    import collections
    print(collections.Counter(T[n]['group'] for n in S60));print(collections.Counter(T[n]['group'] for n in S50))
    print('no rate',[ (n,T[n]['title']) for n in S if n not in S50+S60])
    lo=[float(r[5] or r[6]) for r in rows if (r[5] or r[6])]
    print('50s from',min(x for x in lo if x<52),'to',max(x for x in lo if x<52),'| 60s from',min(x for x in lo if x>=52),'to',max(x for x in lo if x>=52))
