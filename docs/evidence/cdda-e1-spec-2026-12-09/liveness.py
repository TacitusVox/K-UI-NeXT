#!/usr/bin/env python3
"""Static, path-sensitive read-before-write analysis of the allocator bodies (both builds), from chosen entry
points to their RTS/JMP. Prints register names and offsets only.
usage: python3 -I liveness.py GAMES_DIR REPO"""
import json,os,struct,sys
games_dir,repo=sys.argv[1:3]
LOAD=0x8c010000
games={g['id']:g for g in json.load(open(os.path.join(repo,'docs','evidence','cd-audio-corpus-2026-11-20','games.json')))}
def prog(k): return open(os.path.join(games_dir,k,games[k]['boot']),'rb').read()
h16=lambda b,a:struct.unpack_from('<H',b,a)[0]
def sx8(v): return v-256 if v&0x80 else v
def sx12(v): return v-4096 if v&0x800 else v
def ru(op):
    """(reads, writes, kind, target_rel) for one op; registers 'r0'..'r15','pr','sr','t'."""
    n=(op>>8)&15; m=(op>>4)&15; d4=op&15; top=op>>12; R=lambda i:'r%d'%i
    if op==0x0009: return set(),set(),'next',None
    if op==0x000b: return {'pr'},set(),'rts',None
    if top==0 and (op&0xff)==2: return {'sr'},{R(n)},'next',None
    if top==1: return {R(m),R(n)},{'mem'},'next',None
    if top==2:
        if d4 in (1,2): return {R(m),R(n)},{'mem'},'next',None
        if d4==6: return {R(m),R(n)},{R(n),'mem'},'next',None
        if d4==8: return {R(m),R(n)},{'t'},'next',None
        if d4 in (9,0xb): return {R(m),R(n)},{R(n)},'next',None
    if top==3:
        if d4 in (0,2,6): return {R(m),R(n)},{'t'},'next',None
        if d4 in (8,0xc): return {R(m),R(n)},{R(n)},'next',None
    if top==4:
        lo=op&0xff
        if lo in (0,1): return {R(n)},{R(n),'t'},'next',None
        if lo in (8,9): return {R(n)},{R(n)},'next',None
        if lo==0x0b: return {R(n)},{'pr'},'jsr',None
        if lo==0x0e: return {R(n)},{'sr','t'},'next',None
        if lo==0x22: return {'pr',R(n)},{R(n),'mem'},'next',None
        if lo==0x26: return {R(n)},{'pr',R(n)},'next',None
        if lo==0x2b: return {R(n)},set(),'jmp',None
    if top==5: return {R(m)},{R(n)},'next',None
    if top==6:
        if d4 in (1,2,3,0xd): return {R(m)},{R(n)},'next',None
        if d4==6: return {R(m)},{R(n),R(m)},'next',None
    if top==7: return {R(n)},{R(n)},'next',None
    if top==8 and n in (9,0xb,0xd,0xf): return {'t'},set(),{9:'bt',0xb:'bf',0xd:'bt/s',0xf:'bf/s'}[n],4+2*sx8(op&255)
    if top==9: return set(),{R(n)},'next',None
    if top==0xa: return set(),set(),'bra',4+2*sx12(op&0xfff)
    if top==0xb: return set(),{'pr'},'bsr',4+2*sx12(op&0xfff)
    if top==0xc and n in (9,0xb): return {'r0'},{'r0'},'next',None
    if top==0xd: return set(),{R(n)},'next',None
    if top==0xe: return set(),{R(n)},'next',None
    raise ValueError('%04x'%op)
def live_in(b,base,start,stop_at=None,calls_ok=False):
    """registers read before written on some path from base+start; per register, the first offsets where read."""
    found={}; seen=set()
    stack=[(start,frozenset())]
    while stack:
        pc,written=stack.pop()
        key=(pc,written)
        if key in seen: continue
        seen.add(key)
        if stop_at is not None and pc in stop_at: continue
        op=h16(b,base+pc); rd,wr,kind,tgt=ru(op)
        def note(regs,at,w):
            for r in regs:
                if r not in w and r!='mem': found.setdefault(r,set()).add(at)
        note(rd,pc,written); w2=written|wr
        if kind=='next': stack.append((pc+2,w2)); continue
        if kind in ('bt','bf'):
            stack.append((pc+2,w2)); stack.append((pc+tgt,w2)); continue
        # delayed: execute the slot
        dop=h16(b,base+pc+2); drd,dwr,dk,_=ru(dop); assert dk=='next'
        if kind in ('bt/s','bf/s'):
            # taken: slot then target; not taken: slot then pc+4
            note(drd,pc+2,w2); w3=w2|dwr
            stack.append((pc+tgt,w3)); stack.append((pc+4,w3)); continue
        note(drd,pc+2,w2); w3=w2|dwr
        if kind=='bra': stack.append((pc+tgt,w3)); continue
        if kind=='bsr': stack.append((pc+tgt,w3)) if calls_ok else None; continue
        # rts/jmp/jsr: path leaves the body
        if kind=='jsr' and calls_ok: continue
    return {r:sorted('+0x%02x'%a for a in v) for r,v in sorted(found.items())}
def written_any(b,base,start,end):
    w=set()
    for o in range(start,end,2):
        try: _,wr,_,_=ru(h16(b,base+o))
        except ValueError: continue
        w|=wr
    return sorted(x for x in w if x!='mem')
def find(b,kind):
    for at in range(0,len(b)-0x270,4):
        if h16(b,at)!=0x2fe6 or h16(b,at+2)!=0x6e53: continue
        if kind=='v2' and h16(b,at+6)==0x741f and h16(b,at+0x1ba)==0x6503: return at
        if kind=='rev' and h16(b,at+4)==0x741f and h16(b,at+0x1ba)==0x6703 and h16(b,at+0xe2)==0x2fe6: return at
rb=prog('063-T38702M-BAKURETSUMUTEKI-BANGAIOH'); ri=find(rb,'rev')
vb=prog('765-T1404N-MS-PAC-MAN-MAZE-MADNESS'); vi=find(vb,'v2')
for name,b,i,alloc in (('reviewed',rb,ri,0xe2),('v2',vb,vi,0xe4)):
    rel=i+0x1b0; al=i+alloc
    print('==',name)
    print(' release from +0x00, read before written:',live_in(b,rel,0))
    print(' release from +0x14 (+20), read before written:',live_in(b,rel,0x14))
    print(' allocate from +0x00, read before written:',live_in(b,al,0))
    print(' initializer from +0x00 (helper and release calls not followed), read before written:',live_in(b,i,0))
    print(' initializer from +0x0c, read before written:',live_in(b,i,0xc))
    print(' registers any allocate word writes:',written_any(b,al,0,0x42 if name=='v2' else 0x42)+written_any(b,al,0x60 if name=='v2' else 0x62,0xb8 if name=='v2' else 0xba))
    print(' registers any release word writes:',written_any(b,rel,0,0xb4 if name=='v2' else 0x9a))
# the failure tail: from the reviewed +0x94 and the v2 +0x92
print('failure tail reviewed +0x94 read-before-write:',live_in(rb,ri+0xe2,0x94))
print('failure tail v2 +0x92 read-before-write:',live_in(vb,vi+0xe4,0x92))
