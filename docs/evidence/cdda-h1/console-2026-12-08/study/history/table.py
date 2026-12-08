import re,sys,glob
files=sorted(glob.glob('docs/evidence/*/console-*/reports*.txt'))+[sys.argv[1]]
seen=set()
print("%-12s %-12s %-8s %5s %7s %6s %6s %5s %6s %6s %6s %5s %5s %5s %6s"%("product","build","family","music","dry/min","hb/s","B/hb","rebl%","lostB","ovrun","norm","guard","drop","win","ckfail"))
for f in files:
    txt=open(f).read()
    for slot in txt.split("==============================================================================")[1:]:
        m=re.search(r"SURVEY \d+ BUILD (\w+)\nPRODUCT (.+)",slot)
        if not m or "-- read:" not in slot: continue
        g=lambda p:(re.search(p,slot).groups() if re.search(p,slot) else None)
        fam=g(r"family ([A-Z0-9 .]+?);")
        music=g(r"\(([\d.]+) s of music\)")
        dry=g(r"rings run dry (\d+) in")
        hb=g(r"and ([\d.]+) heartbeats a second of music")
        bh=g(r"so (\d+) bytes of audio a heartbeat")
        rb=g(r"rebuilt from their CRC, ([\d.]+)%")
        lw=g(r"lost bytes the CRC16 does not mend (\d+); overruns inside a run (\d+), runs not started again for want of room (\d+)")
        gd=g(r"rings lost to a guard (\d+)")
        kd=g(r"keys dropped in the play (\d+)")
        w=g(r"read-ahead windows \(Test 105[^)]*\): (\d+) opened.*?; (\d+) sectors failed")
        key=(m.group(1),m.group(2),slot[:400])
        if key in seen: continue
        seen.add(key)
        mus=float(music[0]) if music else 0
        dm=(int(dry[0])*60/mus) if (dry and mus) else 0
        print("%-12s %-12s %-8s %5.0f %7.2f %6s %6s %5s %6s %6s %6s %5s %5s %5s %6s %s"%(m.group(2)[:12],m.group(1),(fam[0] if fam else '-')[:8],mus,dm,hb[0] if hb else '-',bh[0] if bh else '-',rb[0] if rb else '-',lw[0] if lw else '-',lw[1] if lw else '-',lw[2] if lw else '-',gd[0] if gd else '-',kd[0] if kd else '-',w[0] if w else '-',w[1] if w else '-',f.split('/')[2][:28]))
