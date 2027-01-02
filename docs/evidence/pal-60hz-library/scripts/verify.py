# verify.py : counts again every number that the study gives, from table.py, library.tsv, the reader lists and the rows
import sys,csv,re,collections;sys.path[:0]=['/tmp/eu','/tmp']
import table,routes
T={r['entry']:r for r in csv.DictReader(open('/tmp/eu/out/library.tsv'),delimiter='\t')}
R=table.ROWS
print('titles',len(R),'discs',len(T),'programs',len({(r['bytes'],r['crc32']) for r in T.values()}))
for g in 'ABRFUQSMD':
    rs=[r for r in R if r[0]==g];print(g,len(rs),'titles',sum(len(r[1].split()) for r in rs),'discs')
need=[r for r in R if r[0] in 'ABRFU'];print('need something',len(need))
pic=[r for r in need if r[3] in 'nk'];print('only the picture',len(pic),'| also or only speed',len(need)-len(pic),[r[2][:24] for r in need if r[3] not in 'nk'])
done=('Giga Wing','Monaco Grand Prix On-line','South Park Rally','Rogue Spear','Speed Devils')
wait=[r for r in need if not r[2].startswith(done)];print('waiting',len(wait))
C=collections.defaultdict(set)
for r in wait:
    for n in r[1].split(): C[routes.read(n)].add(r[2])
own=set()
for k in C:
    if k.startswith('cd:trial'): own|=C[k]
for k,v in sorted(C.items()): print(k,len(v),sorted(v) if len(v)<12 else '')
print('own CD music readers',len(own),sorted(own))
nous=[r[2] for r in need if not r[6]];print('need something and no US version in the library',nous)
print('Q',len([r for r in R if r[0]=='Q']))
h=collections.Counter()
for r in T.values(): h[r['TV cable, US console, as sold']]+=1
print(h)
bh=list(csv.DictReader(open('/tmp/eu/out/by-hand.tsv'),delimiter='\t'))
w={r[2] for r in wait};print('by hand: titles',len({b['title'] for b in bh}),'waiting',len({b['title'] for b in bh if b['title'] in w}),sorted({b['title'] for b in bh if b['title'] in w}))
print('   others',sorted({b['title'] for b in bh if b['title'] not in w}))
i=open('/tmp/eu/out/rows-for-the-60hz-list.inc').read()
print('rows file bytes',len(i))
