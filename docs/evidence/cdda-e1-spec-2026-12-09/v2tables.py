#!/usr/bin/env python3
"""syMalloc 2.01 (27 April 2000) allocator contract: derive canonical word tables from ONE program, verify them
on all 59 E1 programs, and search the other 367 programs for any match. Also search the 59 for the reviewed
tail32 tables of src/core/vmu_native_heap_bottom_code.inc. Prints offsets, opcodes, counts and hashes only.
usage: python3 -I v2tables.py REPO GAMES_DIR SUBSETS_JSON OUTDIR [REFERENCE_ID]"""
import collections,hashlib,json,os,re,struct,sys
repo,games_dir,subsets,outdir=sys.argv[1:5]
ref=sys.argv[5] if len(sys.argv)>5 else '765-T1404N-MS-PAC-MAN-MAZE-MADNESS'
LOAD=0x8c010000
h16=lambda b,a:struct.unpack_from('<H',b,a)[0]
h32=lambda b,a:struct.unpack_from('<I',b,a)[0]
phys=lambda a:a&0x1fffffff
games={g['id']:g for g in json.load(open(os.path.join(repo,'docs','evidence','cd-audio-corpus-2026-11-20','games.json')))}
S=json.load(open(subsets))
E1=sorted(k for k,v in S.items() if v.startswith('E1 '))
assert len(E1)==59 and ref in E1
def prog(k): return open(os.path.join(games_dir,k,games[k]['boot']),'rb').read()

# ---- locate the v2 initializer by its fixed head (the trial's sparse words are a subset of what is derived below)
HEAD=(0x2fe6,0x6e53)
def find_inits(b):
    out=[]
    i=b.find(b'\xe6\x2f\x53\x6e')
    while i!=-1:
        if i%2==0 and len(b)-i>=0x270 and h16(b,i+6)==0x741f and h16(b,i+0xa)==0xe5e0 and h16(b,i+0xc)==0x2459 \
           and h16(b,i+0x1b0)==0x0002 and h16(b,i+0x1ba)==0x6503: out.append(i)
        i=b.find(b'\xe6\x2f\x53\x6e',i+1)
    return out
rb=prog(ref); ri=find_inits(rb); assert len(ri)==1; R0=ri[0]

# ---- region map (offsets from the initializer), from reading the reference program's code
REGIONS=[('initializer',0x000,0x048),('set_table_helper',0x048,0x05c),('empty_function',0x05c,0x060),
         ('statistics_function',0x060,0x0d0),('allocate_thunk_a',0x0d0,0x0da),('allocate_thunk_b',0x0da,0x0e4),
         ('allocate',0x0e4,0x1b0),('release',0x1b0,0x270)]
# varying halfwords: allocate's seven literals; release's pool padding and its two literals
SKIP=set(range(0x128,0x144,2))|{0x266}|set(range(0x268,0x270,2))
ROLES_A=['begin_cell','begin_copy_cell','bytes_cell','sentinel','cursor_cell','dispatch_cell','dispatch_table']
ROLES_R=['dispatch_cell','cursor_cell']
canon={name:[(None if (b0+o) in SKIP else h16(rb,R0+b0+o)) for o in range(0,b1-b0,2)] for name,b0,b1 in REGIONS}
def line(name,b0,words):
    return '%s +0x%03x %d: %s'%(name,b0,len(words),' '.join('----' if w is None else '%04x'%w for w in words))
text=['K-UI syMalloc 2.01 (27 Apr 2000, 11:3x) allocator module, canonical form 1',
      'offsets from the initializer; ---- = per-program halfword, never compared']
for name,b0,b1 in REGIONS: text.append(line(name,b0,canon[name]))
text.append('allocate literals +0x044 (initializer +0x128): '+' '.join(ROLES_A))
text.append('release padding +0x0b6 (initializer +0x266): 0000 or ffff, never read')
text.append('release literals +0x0b8 (initializer +0x268): '+' '.join(ROLES_R))
canon_text='\n'.join(text)+'\n'
open(os.path.join(outdir,'v2-canonical.txt'),'w').write(canon_text)
print('canonical text sha256',hashlib.sha256(canon_text.encode()).hexdigest(),'reference',ref)
# separate per-body hashes (allocate 102 words; release 96 words) in the same form
for name in ('initializer','allocate','release'):
    b0=[r for r in REGIONS if r[0]==name][0][1]
    t=line(name,b0,canon[name])+'\n'
    print('  %-12s line sha256 %s'%(name,hashlib.sha256(t.encode()).hexdigest()))

# ---- literal decoding
def lit32(b,at,base_at):
    op=h16(b,at); a=((LOAD+at+4)&~3)+4*(op&255); o=phys(a)-phys(LOAD)
    return h32(b,o),(o-base_at)
def roles_from_init(b,i):
    r={}
    for name,off,reg in (('begin_cell',4,3),('begin_copy_cell',8,2),('bytes_cell',0xe,1),('sentinel',0x18,4),
                         ('cursor_cell',0x1a,2),('dispatch_cell',0x2c,3),('begin_cell#2',0x30,2),
                         ('dispatch_cell#2',0x48,5),('dispatch_table',0x50,2)):
        op=h16(b,i+off); assert (op&0xff00)==(0xd000|reg<<8),(name,hex(op))
        r[name]=lit32(b,i+off,i)
    return r

# ---- verify on all 59
mism=collections.Counter(); rows=[]
for k in E1:
    b=prog(k); found=find_inits(b)
    assert len(found)==1,(k,found)
    i=found[0]; bad=[]
    for name,b0,b1 in REGIONS:
        for j,w in enumerate(canon[name]):
            if w is not None and h16(b,i+b0+2*j)!=w: bad.append(b0+2*j)
    if bad: mism[k]=len(bad)
    r=roles_from_init(b,i)
    al=[h32(b,i+0x128+4*j) for j in range(7)]
    rl=[h32(b,i+0x268),h32(b,i+0x26c)]
    S0=r['sentinel'][0]
    ok=(al==[r['begin_cell'][0],r['begin_copy_cell'][0],r['bytes_cell'][0],S0,r['cursor_cell'][0],r['dispatch_cell'][0],r['dispatch_table'][0]]
        and rl==[r['dispatch_cell'][0],r['cursor_cell'][0]] and r['begin_cell#2'][0]==r['begin_cell'][0]
        and r['dispatch_cell#2'][0]==r['dispatch_cell'][0]
        and r['cursor_cell'][0]==S0+0x20 and r['begin_cell'][0]==S0+0x24 and r['bytes_cell'][0]==S0+0x28
        and r['begin_copy_cell'][0]==S0+0x2c and r['dispatch_cell'][0]==S0-4)
    # every initializer literal load reads allocate's pool (offsets from the initializer)
    pool_offsets=sorted({v[1] for v in r.values()})
    t=phys(r['dispatch_table'][0])-phys(LOAD)
    table=[h32(b,t+4*j) for j in range(8)]
    rows.append(dict(id=k,init=LOAD+i,allocate=LOAD+i+0xe4,release=LOAD+i+0x1b0,sentinel=S0,
        roles_ok=ok,pool_offsets=pool_offsets,table=table,pad=h16(b,i+0x266),
        table01=(table[0]==LOAD+i+0xe4 and table[1]==LOAD+i+0x1b0)))
print('programs checked',len(E1),'with any fixed-word mismatch:',dict(mism) or 0)
print('literal roles consistent (pool = initializer loads; cells at S+0x20..+0x2c, dispatch S-4):',sum(r['roles_ok'] for r in rows),'of',len(rows))
print('initializer literal reads land at (init-relative):',sorted({o for r in rows for o in r['pool_offsets']}))
print('dispatch table [0]=allocate and [1]=release:',sum(r['table01'] for r in rows),'of',len(rows))
# shape of the default table's other entries: offsets from the initializer
sh=collections.Counter()
for r in rows:
    sh[tuple(('+0x%x'%(phys(x)-phys(r['init'])) if 0<=phys(x)-phys(r['init'])<0x2000 else 'far') for x in r['table'])]+=1
print('default table entries 0..7 as initializer offsets:',dict(sh))
json.dump(rows,open(os.path.join(outdir,'v2-rows.json'),'w'),indent=1)

# ---- search tables everywhere
src=open(os.path.join(repo,'src','core','vmu_native_heap_bottom_code.inc')).read()
def arr(name): return [int(x,16) for x in re.findall(r'0x([0-9a-f]+)u',re.search(name+r'\[\d+\]=\{(.*?)\};',src,re.S).group(1))]
A1=arr('heap_bottom_allocate_words'); R1=arr('heap_bottom_release_words')
assert len(A1)==103 and len(R1)==77
REV_A=[(None if (2*j==0x44 or 0x46<=2*j<0x62) else w) for j,w in enumerate(A1)]
REV_R=list(R1)
V2_A=canon['allocate']; V2_R=canon['release']
V2_I=canon['initializer']+canon['set_table_helper']+canon['empty_function']+canon['statistics_function']+canon['allocate_thunk_a']+canon['allocate_thunk_b']
def matches(b,table):
    anchor=b''.join(struct.pack('<H',w) for w in table[:10]); assert None not in table[:10]
    hits=[]; i=b.find(anchor)
    while i!=-1:
        if i%2==0 and len(b)-i>=2*len(table) and all(w is None or h16(b,i+2*j)==w for j,w in enumerate(table)): hits.append(i)
        i=b.find(anchor,i+1)
    return hits
others=sorted(k for k in games if k not in set(E1))
assert len(others)==367
cnt=collections.Counter()
for k in games:
    b=prog(k); e1=k in E1
    for name,t in (('v2_allocate',V2_A),('v2_release',V2_R),('v2_initializer_to_allocate',V2_I),('reviewed_allocate',REV_A),('reviewed_release',REV_R)):
        n=len(matches(b,t))
        cnt[(name,'E1' if e1 else 'other',n)]+=1
for key in sorted(cnt): print('  %-28s %-5s matches=%d : %d programs'%(key[0],key[1],key[2],cnt[key]))
