# SPDX-License-Identifier: GPL-3.0-only
"""A rough SH-4 issue model: in order, two a cycle, by the manual's groups, load-use one stall, loop branch one bubble.
Every load hits the cache. Reads objdump -d lines of one loop body from a file."""
import sys,re
MT={'nop','mov_rr','cmp','tst','clrt','sett','clrmac'}
def cls(m,ops):
    if m in('mov',) and not ops.startswith('#'): return 'MT'
    if m in('nop','tst','clrt','sett') or m.startswith('cmp'): return 'MT'
    if m.startswith('mov.') and '@' in ops or m in('mova','ocbp','ocbi','ocbwb','pref'): return 'LS'
    if m.startswith('b') : return 'BR'
    if m in('mul.l','mulu.w','jsr','rts','ldc','stc','sts','lds'): return 'CO'
    return 'EX'
def regs(m,ops):
    o=re.sub(r'!.*','',ops).strip(); parts=[p for p in re.split(r',(?![^(]*\))',o) if p]
    r=lambda s:set(re.findall(r'r\d+',s))
    if not parts: return set(),set()
    if len(parts)==1:
        if m in('dt','shlr','shll','shlr2','shll2','shlr8','shll8','shlr16','shll16'): return r(parts[0])|{'T'}*0 if False else (r(parts[0]),r(parts[0])|({'T'} if m in('dt','shlr','shll') else set()))
        return r(parts[0])|({'T'} if m in('bf','bt','bf.s','bt.s') else set()),set()
    s,d=parts[0],parts[-1]
    if m.startswith('mov.') and '@' in s: return r(s),r(d)|(r(s) if '+' in s else set())
    if m.startswith('mov.') and '@' in d: return r(s)|r(d),(r(d) if '-' in d else set())
    if m in('mov','extu.b','extu.w','exts.b','exts.w','swap.b','swap.w'): return r(s),r(d)
    if m=='subc': return r(s)|r(d)|{'T'},r(d)|{'T'}
    if m.startswith('cmp') or m=='tst': return r(s)|r(d),{'T'}
    return r(s)|r(d),r(d)
def run(lines,turns=20):
    seq=[]
    for l in lines:
        f=l.split('\t'); m=f[2].strip(); ops=f[3] if len(f)>3 else ''
        if m[:2]in('bf','bt'): ops=''
        if m in('bf','bt','bf.s','bt.s'): seq.append((m,'BR',{'T'},set())); continue
        a,b=regs(m,ops); seq.append((m,cls(m,ops),a,b))
    ready={}; cyc=0; slot=[]; marks=[]
    for t in range(turns):
        for m,c,a,b in seq:
            at=max([cyc]+[ready.get(x,0) for x in a])
            if at==cyc and slot:
                ok=len(slot)<2 and 'CO' not in(c,slot[0][0]) and (c!=slot[0][0] or c=='MT') and not(a&slot[0][1]) and not(b&slot[0][1]) 
                # the manual lets a register move feed its partner in the same cycle
                if not ok and len(slot)==1 and slot[0][2]=='mov' and (c!=slot[0][0]) and not(b&slot[0][1]) and c!='CO': ok=True
                if not ok: at=cyc+1
            if at!=cyc: cyc=at; slot=[]
            slot.append((c,b,m))
            for x in b: ready[x]=cyc+(2 if c=='LS' and 'mov.' in m else 1)
            if c=='BR': cyc+=2; slot=[]
        marks.append(cyc)
    return (marks[-1]-marks[4])/(turns-5),len(seq)
if __name__=='__main__':
    for p in sys.argv[1:]:
        L=[l.rstrip('\n') for l in open(p) if re.match(r'^ *[0-9a-f]+:\t',l)]
        c,n=run(L); print(p,'%d instructions, %.1f cycles a word: %.1f us a block at 200 MHz'%(n,c,c*128/200))
