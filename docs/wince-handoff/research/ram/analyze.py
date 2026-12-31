from pathlib import Path as P
import json,sys,csv,os
tools=P(__file__).resolve().parents[1]/'rampages'
sys.path.insert(0,str(tools))
import pages
D=P('ram')
cached=D/'page-data'
cached.mkdir(exist_ok=True)
folders={'evo-stock':P('ram-evo'),'taxi-stock':P('ram-taxi/first'),'evo-512-plain':P('ram-evo/noq')}
folders.update({p.name:p for p in sorted((D/'runs').iterdir()) if p.is_dir()})
def read(n,d):
    telem=(d/'telemetry.csv').read_text().strip().splitlines()
    h=list(csv.DictReader(telem))
    end=max(int(a['iteration']) for a in h)
    ts={int(a['iteration']):int(a['ce_msec']) for a in h if a.get('ce_msec')}
    k=n.split('-')[0];base={'evo':3602,'taxi':3582}[k]
    amt=json.loads((d/'media.json').read_text())['kib'] if (d/'media.json').is_file() else 0
    total=(base-amt//4)
    result=dict(name=n,game=k,amt=amt,total=total,end=end,ms=ts[end],shots=[],done='runs=' in (d/'log').read_text())
    for p in sorted(d.glob('*.ram')):
        if p.stat().st_size!=16777216:continue
        it=int(p.stem.rsplit('-',1)[-1]) if '-' in p.stem else end
        if it not in ts or ts[it]<1000:continue
        pc=cached/(n+'-'+p.stem+'.json')
        if not pc.exists() or pc.stat().st_mtime<max(p.stat().st_mtime,(tools/'pages.py').stat().st_mtime):
            x=pages.count(p.read_bytes());assert x['total_pages']==total and int(x['ram_end'],16)==0x8cfd0000-amt*1024
            pc.write_text(json.dumps(x))
        else:x=json.loads(pc.read_text())
        assert not x.get('game_mapped_unref')
        if h[it-1].get('avail'):assert x['free_pages']==int(h[it-1]['avail'])
        result['shots'].append(dict(it=it,tick=ts[it],**x))
    result['shots'].sort(key=lambda a:a['it'])
    if (d/'meter.csv').exists():
        m=[(int(r[1]),int(r[3]),int(r[9]),int(r[11]),int(r[12])) for r in csv.reader((d/'meter.csv').read_text().splitlines()[1:]) if len(r)==13 and r[12].isnumeric()]
        au=[r for r in m if r[2]==1]
        result['audio']=({ 'from':au[0][0],'to':au[-1][0],'min':min(a[1] for a in au),'max':max(a[1]for a in au),'start':au[0][3],'end':au[0][4]}if au else None)
        vals={}
        for t,v,_,_,_ in m: vals[t]=min(v,vals.get(t,v))
        result['method']='scheduler'
        result['curve']=sorted(vals.items())
    elif n=='taxi-stock':
        result['method']='video steps'
        result['curve']=[(int(a['ce_msec']),int(a['avail']))for a in h if a.get('psize')=='4096' and int(a.get('pages'))==total]
    else:
        result['method']='snapshots'
        result['curve']=[(s['tick'],s['free_pages'])for s in result['shots']]
    result['min']=min(result['curve'],key=lambda a:a[1])
    return result
if __name__=='__main__':
    results={}
    for n,d in folders.items():
        if sys.argv[1:] and n not in sys.argv[1:]:continue
        try:r=read(n,d)
        except Exception as exc:
            print(n,repr(exc));continue
        results[n]=r
        states={a.get('ddhal_buffer','absent')for a in r['shots'] if a['it']>=1200}
        print(n,r['end'],r['done'],r['min'],states,r.get('audio') or '',[(a['it'],a['free_pages'],a.get('game_mapped_pages','-'))for a in r['shots'][-2:]],flush=True)
    (D/'derived.json').write_text(json.dumps(results))
