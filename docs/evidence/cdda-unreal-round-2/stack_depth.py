import sys,functools,subprocess,re
from pathlib import Path
sys.path.insert(0,'tools')
import check_retail_stack as g
d=Path(sys.argv[1])
frames,calls=g.load(sorted(d.glob('native/**/*.ci')))
syms=set()
for line in subprocess.run(['sh-elf-nm',str(d/'native-worker.elf')],capture_output=True,text=True).stdout.split('\n'):
    p=line.split()
    if len(p)==3 and p[1] in 'tTwW': syms.add(p[2].lstrip('_').split('.',1)[0])
linked={f for f in frames if g.base(f) in syms}
# callbacks: linked functions never called directly by anyone (address-taken or entry)
called={t for f in calls for t,_ in calls[f]}
roots=sorted(f for f in linked if f not in called)
@functools.lru_cache(None)
def deep(f,ind):
    if f not in frames: return g.LIBRARY.get(f,0),(f,)
    best=(0,())
    for t,_ in calls.get(f,[]):
        if t=='__indirect_call':
            if ind is None: continue
            v,p=ind; p=('*'+p[0],)+p[1:]
        else: v,p=deep(t,ind)
        if v>best[0]: best=(v,p)
    return frames[f]+best[0],(f,)+best[1]
cb=[(deep(f,None),f) for f in roots]
cb.sort(reverse=True)
print('uncalled linked functions (entries/callbacks), deepest first:')
for (v,p),f in cb[:40]: print(' ',v,' > '.join(p))
# conservative: every indirect call may reach the deepest uncalled function that is not a known entry
ENTRIES=set(sys.argv[2].split(',')) if len(sys.argv)>2 else set()
worst_cb=max(((v,p) for (v,p),f in cb if g.base(f) not in ENTRIES),default=(0,()))
print('worst callback (non-entry):',worst_cb[0],' > '.join(worst_cb[1]))
for e in sorted(ENTRIES):
    m=[f for f in linked if g.base(f)==e]
    for f in m:
        v,p=deep(f,worst_cb); print('ENTRY',v,' > '.join(p))
