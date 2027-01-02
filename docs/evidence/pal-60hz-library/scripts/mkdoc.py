# mkdoc.py OUT.md : writes the full list as a document from table.py, library.tsv and route.json
import sys,csv,re,collections;sys.path[:0]=['/tmp/eu','/tmp']
import table,routes
T={r['entry']:r for r in csv.DictReader(open('/tmp/eu/out/library.tsv'),delimiter='\t')}
RD={'new':'New','dual':'New, combined','none':'Standard','cd:everyday':'CD music','big':'None can'}
def reader(ns):
    c=collections.OrderedDict()
    for n in ns: c.setdefault(RD.get(routes.read(n),'CD music, own reader'),[]).append(n)
    return ' / '.join(c)
def lines(ns):
    s=[]
    for n in ns:
        m=re.search(r'(\d+) lines',T[n]['TV cable, European console, as sold'])
        if m and m[1] not in s: s.append(m[1])
    return ' / '.join(s) or '?'
WHY=table.WHY
FIX={'n':'Picture','r':'Picture and one in six','k':'In K-UI','c':'Picture and clocks','t':'One in six','w':'Its own 50 Hz speed set','u':'Its own 60 Hz set','p':'Every answer gives 60','s':'Page left out','m':'Movie rate','o':'First screens','-':'None needed'}
def esc(s): return s.replace('|','/')
def row(r,cols):
    ns=r[1].split();d=dict(g=esc(r[2])+(' (%d discs)'%len(ns) if len(ns)>1 else ''),f=FIX.get(r[3],''),w=WHY[r[4]],l=lines(ns),k=reader(ns),u='yes' if r[6] else '**no**',n=esc(r[5]),e=r[1].replace(' ',', '))
    if r[2].startswith('Rogue Spear'): d['f']='Built, parked'
    return '| '+' | '.join(d[c] for c in cols)+' |'
H=dict(g='Game',f='Change',w='Why the speed is right',l='Lines in Europe',k='K-UI reader today',u='US version in the library',n='Notes',e='Entry')
def tab(rows,cols): return ['| '+' | '.join(H[c] for c in cols)+' |','|'+'---|'*len(cols)]+[row(r,cols) for r in rows]
R=table.ROWS;by=lambda g:[r for r in R if r[0]==g]
n=lambda rows:sum(len(r[1].split()) for r in rows)
o=[]
A,B,RF,F,U,Q,S,M,D=[by(g) for g in 'ABRFUQSMD']
us=[r for r in S if r[4]=='none'];S2=[r for r in S if r[4]!='none']
o+=['# Every European game on a US console: 60 Hz, speed and picture','',
'2 January 2027. This is the full list behind the [study](pal-60hz-automatic-study.md). It covers the %d regular startups'%len(T),
'(%d titles, 272 different programs) in the owner\'s European folder. The 37 Windows CE startups are in'%len(R),
'[their own document](wince-pal-60hz.md) and in short at the end.','',
'Every program was read, and run on an emulated US console and an emulated European one, both with a TV cable.',
'Notes that say "on the console" come from the owner\'s own runs. So do the picture rates in the next section.','',
'| Group | Titles | Discs |','|---|---:|---:|']
for t,g in (('Starts at 50 Hz and needs a change',A),('Starts at 60 Hz and drops to 50 at its main menu',B),('Turns a US console away',RF),('Shows 60 Hz but runs a fifth too fast',F),('Shows 60 Hz but moves unevenly',U),('Asks 50 or 60 on a US console too',Q),('Right by itself',S),('Not judged: the game is in a later program',M),('Disc menus and browsers',D)): o.append('| %s | %d | %d |'%(t,len(g),n(g)))
o+=['','How to read the tables:','',
'- **Picture** means that the game is told to show its 60 Hz TV picture. After the change every game shows 480 lines',
'  (or 240, where it does so in Europe) in the same place as a US game.',
'- **One in six** means that the game is told about only five of every six pictures. It keeps its own 50 steps a second',
'  while the TV shows 60. One picture in six is then shown twice.',
'- **Lines in Europe** is what the disc shows on a European console: 480, 496, 512, 528, 544 or 560 lines.',
'- **K-UI reader** is the reader that starts the disc today: New (`retail-native-standalone`), New, combined',
'  (`retail-native-dual`), Standard (`retail-physical`, Background loading Off) or a CD music reader. Found with',
'  K-UI\'s own launch checks at e253e01639cb.',
'- Products, versions, sizes, checksums and the exact halfwords are in',
'  [the evidence folder](evidence/pal-60hz-library/README.md).','']
import conrecord as CR
nm=lambda l:', '.join(collections.OrderedDict.fromkeys({'410':'Sega Worldwide Soccer 2000','412':'its Euro Edition','287':'Rogue Spear','219':'Rush 2049'}.get(x,T[x]['title']) for x in l))
c50=CR.S50;c60=CR.S60;G=lambda *g:[x for x in c60 if T[x]['group'] in g]
kui=[r for r in CR.rows if r[6]]
own=G('60 by itself');fast=G('60, a fifth too fast');ask=[x for x in c60 if T[x]['group'] in('starts at 50','asks 50 or 60')];late=G('60, main program not seen')
assert len(own)+len(fast)+len(ask)+len(late)+len([x for x in c60 if x in('253','258')])==len(c60)
o+=['## Measured on the owner\'s console','',
'The reports of K-UI\'s CD music readers show how many pictures a second a game really ran at',
'([how](evidence/pal-60hz-library/README.md#the-picture-rate-on-the-console)). %d European discs have such a report.'%(len(c50)+len(c60)),
'**Every one ran as this list says:**','',
'- **50 as sold (%d discs):** %s. All are on the list.'%(len(c50),nm(c50)),
'- **60 with K-UI\'s change (%d):** %s.'%(len(kui),nm(r[0] for r in kui)),
'- **60 as sold, right by themselves (%d discs):** %s.'%(len(own),nm(own)),
'- **60 as sold, and a fifth too fast (%d discs):** %s.'%(len(fast),nm(fast)),
'- **60 after their own 50/60 page (%d):** %s.'%(len(ask),nm(ask)),
'- **60, game program not read (%d):** %s.'%(len(late),nm(late)),'']
o+=['## Games that start at 50 Hz','']+tab(A,'gfwlkun')+['']
o+=['## Games that drop to 50 Hz at their main menu','','They start at 60 Hz. Then the main menu uses an answer that is stored in the program, and that is 50.','']+tab(B,'gfwlkun')+['']
o+=['## Games that turn a US console away','']+tab(RF,'gfwlkun')+['']
o+=['## Games that show 60 Hz at the wrong speed','','They look fine on a US console, but all or part of the game runs a fifth too fast. UEFA Dream Soccer and the Euro Edition of','Sega Worldwide Soccer do so on a European console too, with their own 60 Hz option.','']+tab(F+U,'gfwlkun')+['']
SP=[('PenPen','48.0','57.3','47.8'),('AeroWings','50','59.8','50.0'),('AeroWings 2','50','59.8','49.8'),('Deadly Skies','50','59.8','49.8'),('Buggy Heat','46','57.4','47.0'),('Skies of Arcadia','43','51.8','43.2'),('Snow Surfers','50','59.8','49.8'),('Spider-Man','50','59.8','49.8'),('Sega Worldwide Soccer 2000 Euro Edition','44','53.0','44.0'),('UEFA Dream Soccer','45','54.0','45.0')]
o+=['### The correction, measured','','How often a second the game\'s own functions run in the emulator. The first column is the speed the game was made for.','',
'| Game | As sold in Europe | 60 Hz picture alone | With one in six |','|---|---:|---:|---:|']+['| %s | %s | %s | %s |'%x for x in SP]
o+=['','Sydney 2000 was checked by its loading time only: 9 seconds as in Europe, 8 with the picture alone. Charge \'N Blast stops',
'after 4 seconds without its data files, so its correction was seen working only that far. European Super League and',
'Chicken Run were read, not run.','']
o+=['## Games that ask 50 or 60','','On a US console too. As sold, choose 60. With the list, two of them start at 60 Hz without asking. In the others every','answer gives 60 Hz. Each change was tried in the emulator. Where the page waits for a data file that was not collected,','that wait was left out for the test.','']+tab(Q,'gfwlkun')+['']
o+=['## Games that are right by themselves','','Nothing to do. They see a US console and show 60 Hz, and their speed is right for this reason:','']
for w in ('same J','same U','own','maker','real','sixty'):
    l=[r for r in S2 if r[4]==w]
    o.append('- **%s (%d):** %s.'%(WHY[w],len(l),', '.join(esc(r[2]) for r in l)))
o+=['- **US discs in the same folder (%d):** %s.'%(len(us),', '.join(esc(r[2]).replace(', US discs','').replace(', US disc','') for r in us)),'']
op=[r for r in S2 if r[5].startswith('Options item')]
o+=['Notes on some of them:','',
'- **A 50/60 item in the options** (they start at 60; leave it alone): %s.'%', '.join(esc(r[2]) for r in op),
'- **Mortal Kombat Gold** and **Silent Scope** have such an item too. Leave it alone, or go through it to the end, or the',
'  picture stays at 50.',
'- **At 50 for a moment:** Jet Set Radio until its own 60 Hz program is loaded, and Gunbird 2 on its first loading screens',
'  (one number would make those 60 too).',
'- **Spec Ops II** and **Star Wars Episode I: Jedi Power Battles** tell their movie player 50. One number each corrects that.',
'  Their movies carry sound, which the player follows, so the effect should be small.',
'- **240 lines:** JoJo\'s Bizarre Adventure and Street Fighter Alpha 3. **Lower on the screen** by their own choice: F355',
'  Challenge by 8 lines, Daytona USA 2001 by one.',
'- **Wacky Races:** a memory card that a European console saved at 50 would put it at 50.',
'- **60 on a European console too:** Floigan Bros., Street Fighter III: Double Impact and the start of Grandia II.',
'- **US or worldwide discs in the same folder:** Alone in the Dark (two), Crazy Taxi, Donald Duck, Floigan Bros., NBA 2K2,',
'  Ready 2 Rumble Boxing, Skies of Arcadia (two), Spider-Man and Virtua Tennis.','']
o+=['## Games that could not be judged','','Their first program shows 60 Hz on a US console. The game itself is a later program on the disc, which the collector did','not take.','','| Game | Notes |','|---|---|']+['| %s | %s |'%(esc(r[2])+(' (%d discs)'%len(r[1].split()) if len(r[1].split())>1 else ''),esc(r[5])) for r in M]+['']
o+=['Some games in the lists above also keep parts in later programs: Carrier, Grandia II, NBA 2K2, Rez, Sonic Adventure (its','movies), Sonic Shuffle and Time Stalkers. Their first programs were read, those parts were not.','']
o+=['## Windows CE games','','37 startups. Six stop on a US console, and a change for each was built or tried:','KISS Psycho Circus, Super Runabout, The Next Tetris, Railroad Tycoon II, Championship Surfer and Urban Chaos.','Seventeen titles need nothing, six of them seen running on the console. For five more the run does not prove it. Details:','[Windows CE games](wince-pal-60hz.md).','']
o+=['## Disc menus and browsers','','| Disc | Notes |','|---|---|']+['| %s (%d) | %s |'%(esc(r[2]),len(r[1].split()),esc(r[5])) for r in D]+['']
o+=['## What is not in this list','','- 82 discs in CD format in the same folder: unlicensed games, cheat discs and music CDs. They were not read.',
'- Five startups that the [library table](library-compat-world.md) has and the ten parts do not: Walt Disney World Quest',
'  Magical Racing Tour, Fighting Force 2 in German, a second Ultimate Fighting Championship, and two demo discs (Fur',
'  Fighters, Super Magnetic Neo).','- Six duplicates.','']
open(sys.argv[1],'w').write('\n'.join(o)+'\n')
print(len(o),'lines')
