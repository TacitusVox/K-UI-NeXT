import sys
rows=[l.split() for l in open(sys.argv[1]).read().splitlines()[1:]]
want=set(sys.argv[2].split(','))
print('%-12s %-13s %-7s %6s %6s %6s %6s %6s %6s %6s %6s %5s %s'%('product','build','fam','music','wall','rr/s','ov/s','ov/rr','full/s','reb%','dry/m','hb/s','src'))
for r in rows:
    # product may contain a space ("T3002M  50")
    if len(r)>17:
        r=[r[0]+'_'+r[1]]+r[2:]
    prod,build,fam,music,dry,hb,bh,reb,lost,ov,full,guard,drop,win,ck,src=r[:16]
    if prod not in want and not any(w in src for w in want): continue
    try:
        music=float(music); hb=float(hb); lost=int(lost); ov=int(ov); full=int(full)
    except: continue
    if music<20: continue
    wall=music*hb/60.0
    print('%-12s %-13s %-7s %6.0f %6.0f %6.2f %6.1f %6.1f %6.1f %6s %6s %5.1f %s'%(prod,build,fam,music,wall,lost/wall,ov/wall,ov/max(lost,1),full/wall,reb,dry,hb,src[-12:]))
