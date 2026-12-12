# stagecmp.py OFF_DIR NEW_DIR: where the stage images differ, against where each carries the worker's image and fix-up table
import sys
a,b=sys.argv[1:3]
def rd(d,f): return open(f"{d}/{f}","rb").read()
sa,sb=rd(a,"stage.bin"),rd(b,"stage.bin")
print(f"stage.bin {len(sa)} -> {len(sb)} bytes")
for d,s in ((a,sa),(b,sb)):
    w,r=rd(d,"native-worker.bin"),rd(d,"native-worker.reloc")
    wi=s.find(w); ri=s.find(r)
    print(f"  {d}: worker image at 0x{wi:x} ({len(w)} bytes), fix-up table at 0x{ri:x} ({len(r)} bytes), contiguous: {ri==wi+len(w)}")
wa=sa.find(rd(a,"native-worker.bin")); end=wa+len(rd(a,"native-worker.bin"))+len(rd(a,"native-worker.reloc"))
runs=[];i=0;n=min(len(sa),len(sb))
while i<n:
    if sa[i]==sb[i]: i+=1; continue
    j=i
    while j<n and sa[j]!=sb[j]: j+=1
    runs.append((i,j)); i=j
out=[(x,y) for x,y in runs if not (wa<=x and y<=end)]
print(f"  differing runs: {len(runs)}, bytes {sum(y-x for x,y in runs)}; outside the worker image and table: {len(out)} {out[:10]}")
print(f"  outside [0x{wa:x},0x{end:x}) identical: {sa[:wa]==sb[:wa] and sa[end:]==sb[end:]}")
