# studycheck.py STUDY.md : every number in the study's text against table.py, library.tsv, the rows and the console tables
import sys,csv,re,collections;sys.path[:0]=['/tmp/eu','/tmp']
import table,routes,conrecord as CR
t=open(sys.argv[1]).read();T=list(csv.DictReader(open('/tmp/eu/out/library.tsv'),delimiter='\t'));R=table.ROWS
g=lambda k:sum(r[0]==k for r in R)
def has(s):
    ok=re.sub(r'\s+',' ',s) in re.sub(r'\s+',' ',t);print('ok  ' if ok else 'NOT FOUND',s[:110]);return ok
need=[r for r in R if r[0] in 'ABRFU'];pic=[r for r in need if r[3] in 'nk'];both=[r for r in need if r[3] in 'rc'];sp=[r for r in need if r[3] in 'twu']
done=('Giga Wing','Monaco Grand Prix On-line','South Park Rally','Rogue Spear','Speed Devils');wait=[r for r in need if not r[2].startswith(done)]
C=collections.defaultdict(set)
for r in wait:
    for n in r[1].split(): C[routes.read(n)].add(r[2])
own=set().union(*[v for k,v in C.items() if k.startswith('cd:trial')])
inc=open('/tmp/eu/out/rows-for-the-60hz-list.inc').read()
has('All %d regular titles (%d discs)'%(len(R),len(T)))
has('| Right by itself | %d |'%g('S'));has('| Starts at 50 Hz | %d |'%g('A'));has('| Starts at 60 Hz and drops to 50 at its main menu | %d |'%g('B'));has('| Turns a US console away | %d |'%g('R'))
has('| Shows 60 Hz, but at the wrong speed | %d |'%(g('F')+g('U')));has('| Asks 50 or 60 | %d |'%g('Q'));has('later program on the disc | %d |'%g('M'));has('| Disc menus and browsers | %d |'%g('D'))
has('For %d of the %d titles that need something'%(len(pic),len(need)));print('   speed too',len(both),'only speed',len(sp),'together',len(both)+len(sp))
has('and %d titles go to 60 Hz by that alone'%g('S'))
has('| New (`retail-native-standalone`) | yes, two games | %d |'%len(C['new']));has('| CD music (`retail-native-cdda`) | yes, two games | %d |'%len(C['cd:everyday']));has('that New cannot start | no | %d |'%len(C['none']));has('| New, combined (`retail-native-dual`) | no | %d |'%len(C['dual']));has('| CD music readers of single games | yes, two or three games | %d |'%len(own))
print('   answered of the titles that ask',sum(r[0]=='Q' and r[3]!='-' for r in R))
S=[r for r in T if r['group']=='60 by itself'];has('Of the %d discs that are right by themselves, %d hold this player'%(len(S),sum(bool(r['movie rate at 60']) for r in S)));print('   told 50:',[r['title'] for r in S if r['movie rate at 60']=='50.00'])
bh={b['title'] for b in csv.DictReader(open('/tmp/eu/out/by-hand.tsv'),delimiter='\t')};has('That is enough for %d of the waiting titles'%len(bh&{r[2] for r in wait}))
print('   waiting',len(wait),'without a US version',[r[2] for r in wait if not r[6]])
c={r[0]:float(r[5] or r[6]) for r in CR.rows if (r[5] or r[6])};gr={r['entry']:r['group'] for r in T}
print('   console discs',len(c),'at 50',sorted(v for v in c.values() if v<52),'at 60',min(v for v in c.values() if v>52),max(c.values()))
for k in sorted(set(gr[n] for n in c)): v=[c[n] for n in c if gr[n]==k];print('     ',k,len(v),min(v),max(v))
