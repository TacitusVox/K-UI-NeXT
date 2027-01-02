# mkbyhand.py OUT.md : the values for K-UI's RAM patches page as a page to type from (from by-hand.tsv). Goes to the owner's project files, not to the repository.
import csv,sys
R=list(csv.DictReader(open('/tmp/eu/out/by-hand.tsv'),delimiter='\t'))
T={r['entry']:r for r in csv.DictReader(open('/tmp/eu/out/library.tsv'),delimiter='\t')}
SKIP=('DreamKey','NBA 2K2','Gunbird 2','Rogue Spear') # a browser; only the first of two programs; loading screens only; restarts itself
def tab(rows):
    o=['| Game | Product | Boot file bytes | Patch 1 address | Patch 1 value | Patch 2 address | Patch 2 value | Note |','|---|---|---|---|---|---|---|---|']
    for r in rows:
        n=r['entries'].split()[0];t={'191':'Qui veut gagner des millions','320':'Who Wants to Be a Millionaire'}.get(n,r['title'])
        pr=' or '.join(sorted({' '.join(x.rsplit(' ',1)[0].split()) for x in r['product, version'].split(' / ')}))
        o.append('| %s | %s | %s | %s | %s | %s | %s | %s |'%(t,pr,T[n]['bytes'],r['address 1'],r['value 1'],r['address 2'] or 'off',r['value 2'] or 'off',r['still to do']))
    return o
R=[r for r in R if not r['title'].startswith(SKIP)]
P=[r for r in R if r['group'] in('starts at 50','60, drops to 50 at its main menu')];P.sort(key=lambda r:r['title'].lower())
S=[r for r in R if r['title'].startswith('European Super')]
Q=[r for r in R if r['group']=='asks 50 or 60'];V=[r for r in R if r['class']=='movie']
first=['POD 2','Fighting Vipers 2','F1 Racing Championship','Suzuki Alstare Extreme Racing','TrickStyle']
o=['# European games at 60 Hz by hand, with K-UI as it is','',
'2 January 2027. K-UI can change two numbers in a game just before it starts. For these games that is enough. Nothing has to be built or copied.','',
'1. Pick the game and open **Options**.','2. Set **CD music** to Off and **Background loading** to Off. (The RAM patches work with the Standard reader only.)',
'3. Open **Advanced**, then **Image information**. Product and boot file size must be the ones in the table. On another version the numbers would change something else.','4. Open **Advanced**, then **RAM patches**. Enter address and value of patch 1, and of patch 2 if there is one. Turn each one On.','5. Start the game. K-UI remembers the patches for this disc.','',
'To go back: turn the patches Off, and Background loading and CD music On again.','',
'- All of them showed a 60 Hz picture in the emulator, typed exactly like this, as far as they get there without their data files. None has been tried on a console.',
'- This is a test, not the final way. The final list needs no typing and keeps Background loading and CD music.','',
'## Good ones to begin with','']+tab([r for t in first for r in P if r['title']==t]+S)+['',
'Fighting Vipers 2, F1 Racing Championship and European Super League have no US version in the library. POD 2, F1 Racing Championship, Suzuki Alstare and TrickStyle have shown a low or shifted picture on the console. Their CD music is silent in this test.','',
'European Super League shows 60 Hz already, but by reading it runs a fifth too fast. With the patches it should run at its normal speed.','',
'## The other games that start at 50 Hz','']+tab([r for r in P if r['title'] not in first])+['',
'## Games that ask 50 or 60','','Optional. With the patch, every answer gives 60 Hz. Coaster Works and Heavy Metal: Geomatrix no longer ask.','']+tab(Q)+['',
'## Movie speed','','Optional. The movies of these two games are told 50 Hz on a US console.','']+tab(V)+['']
open(sys.argv[1],'w').write('\n'.join(o)+'\n');print(len(P)+len(S),len(Q),len(V))
