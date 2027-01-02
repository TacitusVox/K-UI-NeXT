# conhz.py : the picture rate of each European disc on the owner's console, from the CD music readers' own reports.
# The reader looks at its music once for every controller transfer that ends, and a game starts one for every picture.
# So (looks that read music from the card) / (seconds of music taken) is the picture rate while music played: near 60 or near 50.
# Rows used: CD O HB .. KB (music taken, KiB) and CD C VIS TICK HB (looks that read the card). Older reports lack the second: there all looks count.
# Every saved report of every branch and upload is read; the same launch in two files counts once.
import csv,re,glob,json,collections,os,sys
L=collections.defaultdict(list)
for r in csv.DictReader(open('/tmp/eu/out/library.tsv'),delimiter='\t'): L[r['crc32'].upper().replace('0X','').zfill(8)].append(r)
refs=json.load(open('/tmp/eu/con/refs.json'))
def row(seg,name):
    m=re.search(r'(?m)^'+re.escape(name)+r'\s*\n([0-9A-F ]+)$',seg)
    return [int(x,16) for x in m.group(1).split()] if m else None
rows={}
for f in sorted(glob.glob('/tmp/eu/con/all/*.txt')):
    k=os.path.basename(f)[:-4];t=open(f,errors='replace').read().replace('\r','')
    t='\n'.join(l.rstrip() for l in t.split('\n'))
    ms=list(re.finditer(r'(?m)^=+ SLOT (\d+) PART (\d+) =+.*$',t))
    for i,m in enumerate(ms):
        seg=t[m.start():ms[i+1].start() if i+1<len(ms) else len(t)]
        g=lambda p:(re.search(p,seg) or [None,''])[1].strip()
        c=g(r'BOOTCRC (\w+)')
        if not c: continue
        o=row(seg,'CD O HB KB SKIP') or row(seg,'CD O HB LONG TICK KB SKIP') or row(seg,'CD O HB LONG TICK KB SKIP LV')
        v=row(seg,'CD C VIS TICK HB LONG RND SEEK')
        ot=row(seg,'CD O KEY RST UND CLK DRP TK')
        p=row(seg,'CD P P2 PA RE END LAP') or row(seg,'CD P P2 PA RE END')
        hb=kb=None
        if o: hb,kb=(o[0],o[1]) if len(o)==3 else (o[0],o[3])
        sec=kb*1024/176400. if kb else 0
        rate=(v[2] if v else hb)/sec if sec and hb else None
        key=(c,g(r'SURVEY \d+ BUILD (\w+)'),hb,kb,m.group(2) if not o else '')
        rows.setdefault(key,[]).append(dict(f=refs[k],slot=m.group(1),product=g(r'PRODUCT ([^\n]*)'),title=g(r'TITLE ([^\n]*)'),region=g(r'REGION (\w+)'),rate=rate,sec=sec,looks=(v[2] if v else hb) if kb else None,kb=kb,card=bool(v),dry=ot[2] if ot and len(ot)>2 else None,again=ot[1] if ot else None,plays=p[0] if p else None))
def where(key,x):       # the file to name for a report: a copy in the repository if there is one
    for y in rows[key]:
        if y['f'].startswith('docs/'): return y['f'][5:]+' slot '+y['slot']
    day=' of 2 January 2027' if any('cc89d235' in y['f'] for y in rows[key]) else ''
    return "the owner's STREAM.TXT%s, not in the repository, slot %s"%(day,x['slot'])
if __name__=='__main__':
    by=collections.defaultdict(list)
    for key,v in rows.items():
        x=v[0];x['where']=where(key,x)
        if x['rate'] and x['sec']>=5: by[key[0],x['product']].append(x)
    print('reports with 5 s of music or more',sum(len(v) for v in by.values()),'discs',len(by))
    out=[]
    for (crc,_),v in by.items():
        e=L.get(crc) if 'E' in v[0]['region'] else None;v.sort(key=lambda q:(q['dry'] or 0,-q['sec']))
        out.append((0 if e else 1,e[0]['entry'] if e else v[0]['region'],v[0]['title'][:26],crc,e[0]['group'] if e else '',v))
    for z in sorted(out,key=lambda q:q[:3]):
        if z[0] and '-a' not in sys.argv and 'E' not in z[1]: continue
        print('%-5s %-27s %s %-32s %s'%(z[1],z[2],z[3],z[4][:32],' ; '.join('%.1f in %.0f s%s%s'%(a['rate'],a['sec'],' dry %d'%a['dry'] if a['dry'] else '','' if a['card'] else ' (all looks)') for a in z[5][:5])))
    if '-t' in sys.argv:    # one line for each disc, its best report: the fewest looks that found no music ready, then the longest
        with open(sys.argv[sys.argv.index('-t')+1],'w') as f:
            f.write('\t'.join(['region','title','product','crc32','entry','sorted as','pictures a second','looks that read the card','KiB of music','seconds of music','times the music ran dry','report'])+'\n')
            for z in sorted(out,key=lambda q:(q[5][0]['region'],q[2],q[3])):
                a=z[5][0];e=L.get(z[3])
                f.write('\t'.join([a['region'],z[2],a['product'],z[3],e[0]['entry'] if e else '',z[4],'%.1f'%a['rate'],str(a['looks']),str(a['kb']),'%.0f'%a['sec'],str(a['dry'] or 0),a['where']])+'\n')

