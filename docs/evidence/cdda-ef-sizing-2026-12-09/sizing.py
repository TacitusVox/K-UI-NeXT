#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""E/F sizing study (docs/cdda-ef-sizing-study.md): the tally. Reads the harness outputs in WORK
(why.json, v2-trial.json, lenient.json, after-call.json, e4-calls.json; see README.md), today's gates
(cdda-d1-round/corpus-on.json), the corpus list and the banners, and the startup programs themselves for
the few byte-level counts. Writes WORK/subsets.json and prints the tally. Prints counts, flags, addresses,
hashes, versions and corpus ids only, never program bytes or disassembly.
usage: python3 -I sizing.py REPOSITORY GAMES_DIR WORK > tally.txt"""
import collections,hashlib,json,os,re,struct,sys
repo,games_dir,work=sys.argv[1:4]
EVD=os.path.join(repo,'docs','evidence')
def load(*p): return json.load(open(os.path.join(*p)))
def sha(path): return hashlib.sha256(open(path,'rb').read()).hexdigest()
on=load(EVD,'cdda-d1-round','corpus-on.json')
ban=load(EVD,'cdda-coverage-plan-2026-12-09','banners.json')
games={g['id']:g for g in load(EVD,'cd-audio-corpus-2026-11-20','games.json')}
why=load(work,'why.json'); v2=load(work,'v2-trial.json'); lenient=load(work,'lenient.json')
after=load(work,'after-call.json'); e4=load(work,'e4-calls.json')
LOAD=0x8c010000
h16=lambda b,a:struct.unpack_from('<H',b,a)[0]
h32=lambda b,a:struct.unpack_from('<I',b,a)[0]
def program(k): return open(os.path.join(games_dir,k,games[k]['boot']),'rb').read()
def tracks(k): return games[k]['hd_audio_tracks']
def four(k): return tracks(k)>=4
# The stops study's sort (cdda-d1-stops-study-2026-12-07/tally.py), as the coverage plan uses it.
def group(g):
    if g.get('record') and not (g['overlap'] or g['small'] or g['meets_stage']): return 'A'
    if g['sci']!=1: return 'F'
    if g['heap']!=1 or not g['call'] or not g['release']: return 'E'
    if g['driver']!=1 or not g['rule_layout']: return 'D'
    if g['record']: return 'C'
    return 'B'
G={k:group(r['gates']) for k,r in on.items()}
def ver(k,lib): return '/'.join(sorted({s.split(' (')[0] for s in ban[k].get(lib,[])})) or '-'
SCI={10202:'F1 early family: stubs or common handler differ',
     10213:'F2 early family: table initializer or default differs',
     76:'F3 full family: table initializer or default differs'}
def subset(k):
    g=on[k]['gates']
    if G[k]=='F':
        if g['sci']==0: return 'F0 no card-interrupt family at all'
        return SCI.get(why[k]['sci_trail'][-1],'F? %s'%why[k]['sci_trail'][-1])
    if G[k]!='E': return None
    if g['heap']==0: return 'E1 second allocator build' if v2[k]['heap']==1 else 'E1x no allocator found'
    if g['heap']==-2: return 'E4 two proved start-up calls'
    if not g['slot']: return 'E2 no word names the initializer'
    return 'E3 start-up call not proved'
sub={k:subset(k) for k in on if subset(k)}
json.dump(sub,open(os.path.join(work,'subsets.json'),'w'),indent=0,sort_keys=True)
P=lambda *a:print(*a)
P('# E/F sizing tally, 9 December 2026 (host only)')
P('inputs:')
for p in (os.path.join(EVD,'cdda-d1-round','corpus-on.json'),os.path.join(EVD,'cdda-coverage-plan-2026-12-09','banners.json'),
          os.path.join(EVD,'cd-audio-corpus-2026-11-20','games.json'))+tuple(os.path.join(work,f) for f in
          ('why.json','v2-trial.json','lenient.json','after-call.json','e4-calls.json')):
    P('  %s %s'%(sha(p),os.path.relpath(p,repo) if p.startswith(repo) else os.path.basename(p)))
# check: why.json gives today's decisions
same=sum(1 for k in on if why[k]['sci']==on[k]['gates']['sci'] and why[k]['heap']==on[k]['gates']['heap'])
P('why.json sci and heap equal to corpus-on.json in %d of %d programs'%(same,len(on)))

P('\n## 1. The 211 by the check that refuses them')
c=collections.Counter(sub.values()); f=collections.Counter(s for k,s in sub.items() if four(k))
for s in sorted(c): P('%3d  4+ tracks %2d  %s'%(c[s],f[s],s))
P('%3d  4+ tracks %2d  total'%(sum(c.values()),sum(f.values())))

P('\n## 2. Trial 1: the second allocator build (make_v2_trial.py)')
changed=[k for k in on if on[k]['gates']!=v2[k]]
P('rows changed: %d; outside E1: %d'%(len(changed),sum(1 for k in changed if sub.get(k)!='E1 second allocator build')))
G2={k:group(v2[k]) for k in on}
E1=sorted(k for k in sub if sub[k]=='E1 second allocator build')
mv=collections.Counter(G2[k] for k in E1); m4=collections.Counter(G2[k] for k in E1 if four(k))
P('E1 by group after the trial: '+', '.join('%s %d (4+ %d)'%(g,mv[g],m4[g]) for g in sorted(mv)))
cc=collections.Counter()
for k in E1:
    g=v2[k]; cc[(G2[k],g['slot'],g['call'],g['release'],g['driver'],g['rule_layout'],g['record'],g.get('small'),g.get('overlap'))]+=1
P('(group, slot, call, release, driver, layout rule, record, small, overlap): count')
for x,n in sorted(cc.items()): P('  %s: %d'%(x,n))
for k in E1:
    g=v2[k]; P('  %s %3d %s%s'%(G2[k],tracks(k),k,' pool %d bytes'%g['pool_bytes'] if g.get('record') else ''))

P('\n## 3. The trial build\'s allocator code against the reviewed contract')
src=open(os.path.join(repo,'src','core','vmu_native_heap_bottom_code.inc')).read()
def arr(name): return [int(x,16) for x in re.findall(r'0x([0-9a-f]+)u',re.search(name+r'\[\d+\]=\{(.*?)\};',src,re.S).group(1))]
A1=arr('heap_bottom_allocate_words'); R1=arr('heap_bottom_release_words')
def masked(op):
    if (op>>12) in (0xd,0x9): return op&0xff00
    if (op>>12) in (0xa,0xb): return op&0xf000
    if (op>>8) in (0x89,0x8b,0x8d,0x8f): return op&0xff00
    return op
inits=collections.Counter(); allocs=collections.Counter(); rels=collections.Counter(); diffa=set(); diffr=set()
for k in E1:
    b=program(k); init=None
    for at in range(0,len(b)-0x1d0,2):
        if h16(b,at)==0x2fe6 and h16(b,at+2)==0x6e53 and h16(b,at+6)==0x741f and h16(b,at+0xa)==0xe5e0 and h16(b,at+0xc)==0x2459:
            init=at; break
    a=init+0xe4; r=init+0x1b0
    inits[hashlib.sha256(bytes(str([masked(h16(b,init+i)) for i in range(0,0x5a,2)]),'ascii')).hexdigest()[:16]]+=1
    al=[h16(b,a+2*i) for i in range(len(A1)) if not (2*i==0x44 or 0x46<=2*i<0x62)]
    rl=[h16(b,r+2*i) for i in range(len(R1))]
    allocs[hashlib.sha256(bytes(str(al),'ascii')).hexdigest()[:16]]+=1
    rels[hashlib.sha256(bytes(str(rl),'ascii')).hexdigest()[:16]]+=1
    diffa.add(sum(1 for i in range(len(A1)) if not (2*i==0x44 or 0x46<=2*i<0x62) and h16(b,a+2*i)!=A1[i]))
    diffr.add(sum(1 for i in range(len(R1)) if h16(b,r+2*i)!=R1[i]))
P('initializer variants (literal operands masked): %s'%dict(inits))
P('allocate variants, contract words outside the pool: %s; words differing from the reviewed contract: %s of %d'%(dict(allocs),sorted(diffa),len(A1)-15))
P('release variants, contract span: %s; words differing from the reviewed contract: %s of %d'%(dict(rels),sorted(diffr),len(R1)))

P('\n## 4. Trial 2: a lenient local model of the start-up call (make_lenient_trial.py; an upper bound)')
ch=[k for k in on if on[k]['gates']!=lenient[k]]
P('rows changed: %d (%s)'%(len(ch),dict(collections.Counter(sub.get(k,G[k]) for k in ch))))
for k in sorted(ch): P('  %s -> %s  %3d %s'%(sub.get(k,G[k])[:2],group(lenient[k]),tracks(k),k))

P('\n## 5. Every gate but the start-up call (after_call.c)')
def ok(k): e=after[k]; return e['release'] and e['driver_layout'] and e['exits']>=1
for s in sorted(c):
    ks=[k for k in sub if sub[k]==s]
    P('%-55s %3d: release %d, driver+layout %d, exits %d; all three %d (4+ %d)'%(s,len(ks),
      sum(after[k]['release'] for k in ks),sum(after[k]['driver_layout'] for k in ks),
      sum(after[k]['exits']>=1 for k in ks),sum(ok(k) for k in ks),sum(ok(k) and four(k) for k in ks)))
left=[k for k in E1 if G2[k]=='E']
P('E1 still in E after trial 1: %d; all three %d (4+ %d)'%(len(left),sum(ok(k) for k in left),sum(ok(k) and four(k) for k in left)))
for s in ('E2 no word names the initializer','E3 start-up call not proved','E4 two proved start-up calls'):
    P('  %s, all three:'%s[:2])
    for k in sorted(k for k in sub if sub[k]==s and ok(k)): P('    %3d %s syMalloc %s Shinobi %s'%(tracks(k),k,ver(k,'syMalloc'),ver(k,'Shinobi')))
P('  E1 left in E, all three:')
for k in left:
    if ok(k): P('    %3d %s'%(tracks(k),k))

P('\n## 6. E4: each proved start-up call (e4_calls.c)')
for k in sorted(k for k in sub if sub[k]=='E4 two proved start-up calls'):
    calls=[x for x in e4[k]['calls'] if x['result']==1]
    pools={(x['begin'],x['bytes']) for x in calls}
    kind='one pool, two calls' if len(pools)==1 else 'two pools'
    P('  %-17s %3d %s: %s'%(kind,tracks(k),k,', '.join('call %08x pool %08x+%x'%(x['call'],x['begin'],x['bytes']) for x in calls)))

P('\n## 7. E3: what the start-up call proof meets (why.json; rough source pass)')
LINES={239:'changes R15 in the window',272:'adds to an unknown register',278:'loads from an address outside the program',
       282:'moves from an unknown register',308:'AND/OR/SUB/ADD with an unknown operand',313:'an instruction it does not model',
       316:'final check: alignment, span or size'}
def rough(b,load,call):
    """Forward pass from the previous rts, jmp, bra or jsr (at most 96 bytes back) to the call: where R4 and
    R5 come from. 'program' = immutable words and constants; 'RAM' = a load from outside the program;
    'stack' = a stack load; 'earlier' = a register set before the boundary."""
    start=max(0,load-96)
    for x in range(load-2,start-2,-2):
        op=h16(b,x)
        if op==0x000b or (op&0xf0ff) in (0x402b,0x400b) or (op>>12)==0xa: start=x+4; break
    V={r:(None,frozenset({'earlier'})) for r in range(16)}
    at=start
    while at<call:
        op=h16(b,at); n=(op>>8)&15; m=(op>>4)&15; hi=op>>12
        if hi==0x5 or ((op&0xf00f) in (0x6002,0x6006) and m==15): V[n]=(None,frozenset({'stack'}))
        elif hi==0xd:
            a=((LOAD+at+4)&~3)+4*(op&255); V[n]=(h32(b,a-LOAD) if 0<=a-LOAD<=len(b)-4 else None,frozenset())
        elif hi in (0x9,0xe): V[n]=(0,frozenset())
        elif hi==0x7: V[n]=V[n]
        elif (op&0xf00f)==0x6002:
            v,s=V[m]
            if v is not None and 0<=(v&0x1fffffff)-(LOAD&0x1fffffff)<=len(b)-4: V[n]=(0,frozenset())
            elif v is not None: V[n]=(None,frozenset({'RAM'}))
            else: V[n]=(None,s)
        elif (op&0xf00f)==0x6003: V[n]=V[m]
        elif (op&0xf00f) in (0x2009,0x200b,0x300c,0x3008,0x200a): V[n]=(V[n][0] if V[m][0] is not None else None,V[n][1]|V[m][1])
        elif (op&0xf0ff) in (0x4009,0x4019,0x4029,0x4008,0x4018,0x4028,0x4001,0x4000,0x4021,0x4020) or \
             (op&0xf00f) in (0x600b,0x600c,0x600d,0x600e,0x600f): V[n]=(V[n][0] if hi==0x4 else V[m][0],V[n][1] if hi==0x4 else V[m][1])
        elif hi in (0x0,0x3,0x4,0x6) and not (hi==0x0 and 4<=(op&15)<=6) and (op&0xf0ff) not in (0x400b,0x402b,0x0009):
            V[n]=(None,V[n][1]|{'other'})
        at+=2
    def cls(v): return 'program' if v[0] is not None and not v[1] else '/'.join(sorted(v[1])) or 'program'
    return cls(V[4]),cls(V[5])
E3C=collections.defaultdict(list)
for k in sorted(k for k in sub if sub[k]=='E3 start-up call not proved'):
    b=program(k); w=why[k]; parts=[]; seen=[]
    for s in w['sites']:
        load=s['load']-LOAD; reg=s['reg']; call=None; kind=None
        for x in range(load+2,load+18,2):
            if h16(b,x)==(0x400b|(reg<<8)): call,kind=x,'jsr'; break
            if h16(b,x)==(0x402b|(reg<<8)): call,kind=x,'jmp (tail jump)'; break
        if call is None: parts.append('R%d: no JSR or JMP within 16 bytes'%reg); seen.append(('none',reg,s,'','')); continue
        why_line=LINES.get(s.get('fail_line'),'') if s.get('expr')==0 else ('register above R3' if reg>3 else ('proved' if s.get('expr')==1 else ''))
        r4,r5=rough(b,load,call)
        parts.append('R%d %s; refused: %s; R4 from %s, R5 from %s'%(reg,kind,why_line or '-',r4,r5))
        seen.append((kind,reg,s,r4,r5))
    P('  %3d %s [%d site%s] %s%s'%(tracks(k),k,len(w['sites']),'' if len(w['sites'])==1 else 's',' | '.join(parts),
      '; lenient model proves it' if lenient[k]['call'] else ''))
    kind,reg,site,r4,r5=seen[0]; note=''
    if lenient[k]['call']: cl='5 the lenient model proves it'
    elif len(seen)>1 and any(x[2].get('expr')==1 for x in seen): cl='2 two slot loads: one call proved, the other not'
    elif kind!='jsr' or reg>3: cl='1 no JSR through R0 to R3 after the load (tail jump, R8 or none near)'
    elif site.get('fail_line')==278 or 'RAM' in (r4,r5): cl='3 an argument loaded from RAM'
    elif site.get('fail_line')==316: cl='6 arguments known, refused by the final check'
    else: cl='4 an argument set before the window, refused at its first unmodelled step'; note=' (%04x)'%site['fail_op']
    E3C[cl].append((k,note))
P('E3 classes (count, 4+ tracks, passing every other gate, of those 4+; class 4 gives the refused opcode):')
for cl in sorted(E3C):
    ks=[k for k,_ in E3C[cl]]
    P('  %2d %2d %2d %2d  %s: %s'%(len(ks),sum(four(k) for k in ks),sum(ok(k) for k in ks),sum(ok(k) and four(k) for k in ks),cl,
      ', '.join(k.split('-',1)[0]+n for k,n in E3C[cl])))
P('\n## 8. E2: who names the initializer, allocate and release')
P('(words: the address in any of its three forms at any byte offset; "beside release": that word lies within 16 bytes')
P(' of a word naming release, as in the default table the initializer installs; branches: BRA/BSR, and BRAF/BSRF')
P(' through a PC-relative literal, each given as its offset from the initializer. "module words": even addresses')
P(' from the initializer+2 to +0x4fe named by a word, as offset x count; a data word can match by chance)')
def named_at(b,t):
    t&=0x1fffffff; out=[]
    for alias in (0,0x80000000,0xa0000000):
        w=struct.pack('<I',t|alias); at=b.find(w)
        while at>=0: out.append(at); at=b.find(w,at+1)
    return sorted(out)
def branches_to(b,t):
    t&=0x1fffffff; out=[]
    for at in range(0,len(b)-1,2):
        op=h16(b,at); pc=LOAD+at
        if (op>>12) in (0xa,0xb):
            if ((pc+4+2*(((op&0xfff)^0x800)-0x800))&0x1fffffff)==t: out.append(at)
        elif (op&0xf0ff) in (0x0003,0x0023):
            r=(op>>8)&15
            for back in range(2,34,2):
                q=at-back
                if q<0: break
                p=h16(b,q)
                if (p>>12) in (0x9,0xd) and ((p>>8)&15)==r:
                    if p>>12==0xd: lit=((pc-back+4)&~3)+4*(p&0xff); v=h32(b,lit-LOAD) if 0<=lit-LOAD<=len(b)-4 else None
                    else: lit=pc-back+4+2*(p&0xff); v=struct.unpack_from('<h',b,lit-LOAD)[0] if 0<=lit-LOAD<=len(b)-2 else None
                    if v is not None and ((pc+4+v)&0x1fffffff)==t: out.append(at)
                    break
    return out
for k in sorted(k for k in sub if sub[k]=='E2 no word names the initializer'):
    b=program(k); w=why[k]; init=w['init']&0x1fffffff
    rel_words=named_at(b,w['release'])
    parts=[]
    for name in ('init','alloc','release'):
        at=named_at(b,w[name]); br=branches_to(b,w[name])
        beside=sum(1 for x in at if any(abs(x-y)<=16 for y in (rel_words if name!='release' else named_at(b,w['alloc']))))
        parts.append('%s words %d (beside %s %d), branches %s'%({'init':'initializer','alloc':'allocate','release':'release'}[name],
                     len(at),'allocate' if name=='release' else 'release',beside,
                     '['+', '.join('%+#x'%(LOAD+x-(init|0x80000000)) for x in br)+']'))
    mod=collections.Counter()
    for at in range(0,len(b)-3):
        v=h32(b,at)
        if (v>>29) in (0,4,5) and not v&1 and 2<=(v&0x1fffffff)-init<0x500: mod[(v&0x1fffffff)-init]+=1
    P('  %3d %s syMalloc %s, allocate at +%#x: %s'%(tracks(k),k,ver(k,'syMalloc'),(w['alloc']&0x1fffffff)-init,'; '.join(parts)))
    P('      module words: %s'%(' '.join('+%#x x%d'%(o,n) for o,n in sorted(mod.items())) or '-'))

P('\n## 9. F: the early SDK, the full-family variant and the rest')
EARLY_DEFAULT=bytes.fromhex('1fdf9ed9981bc3cbcd9e6f7eba893600'+'4e854db0b0e686f5aa0198216578caec')
FAMILY_INIT=bytes.fromhex('6c5b89764fba51b37c25a3bfa66c83e6'+'0116fa56e0c177a2009cc067f5a49f87')
def nh(b,at,n,holes):
    o=bytearray(b[at:at+n])
    for x in holes: o[x:x+4]=b'\0\0\0\0'
    return hashlib.sha256(bytes(o)).digest()
fc=collections.Counter()
for k in sorted(k for k in sub if sub[k][:2] in ('F1','F2','F3')):
    b=program(k)
    inits=[at for at in range(0,len(b)-0x30,2) if h16(b,at)==0x9511 and h16(b,at+2)==0x9411]
    reviewed=sum(1 for at in inits if nh(b,at,0x2e,[0x2a])==FAMILY_INIT)
    default=sum(1 for at in range(0,len(b)-0xc4,4) if nh(b,at,0xc4,[0xb8,0xbc,0xc0])==EARLY_DEFAULT) if sub[k][:2]!='F3' else '-'
    fc[(sub[k][:2],'syInt '+ver(k,'syInt'),'pd '+ver(k,'pd'),'initializers %d (reviewed %d)'%(len(inits),reviewed),
        'early default %s'%default,'driver %d'%on[k]['gates']['driver'],'heap %d'%on[k]['gates']['heap'],'call %s'%on[k]['gates']['call'])]+=1
for x,n in sorted(fc.items()): P('  %2d %s'%(n,', '.join(x)))
P('  F3 records today: '+'; '.join('%s overlap %s small %s'%(k,on[k]['gates'].get('overlap'),on[k]['gates'].get('small'))
                                  for k in sorted(k for k in sub if sub[k][:2]=='F3')))
pdv=collections.Counter(('F' if G[k]=='F' else 'A-E',ver(k,'pd'),on[k]['gates']['driver']) for k in on)
P('  controller library (pd) version and driver result over the 426: '+', '.join('%s pd %s driver %d: %d'%(a,b,d,n) for (a,b,d),n in sorted(pdv.items())))
for k in sorted(k for k in sub if sub[k][:2]=='F0'): P('  F0 %3d %s Shinobi %s'%(tracks(k),k,ver(k,'Shinobi')))

P('\n## 10. Every E and F program by subset')
for s in sorted(c):
    P('### %s (%d)'%(s,c[s]))
    for k in sorted(k for k in sub if sub[k]==s): P('  %3d %s'%(tracks(k),k))
