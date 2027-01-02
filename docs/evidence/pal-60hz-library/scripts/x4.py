import re,sys,pickle,json
sys.path.insert(0,'/tmp/eu')
rows=pickle.load(open('/tmp/eu/outrows.pkl','rb'))
t=open('/tmp/new_works.inc').read()
W={(a,int(v),int(b)) for a,v,b in re.findall(r'\{"([^"]+)",(\d+)u,(\d+)u\}',t)}
T=open('/tmp/new_trials.inc').read()
tr=re.findall(r'\{"([^"]+)","([^"]+)","[^"]*",(\d+)u.*?&(trial_\w+)\}',T,re.S)
D={(a,v):d for a,v,b,d in tr}
S=json.load(open('/home/user/K-UI-NeXT/docs/evidence/world-cd-audio-survey-2026-11-11.json'))
def find(x):
    if isinstance(x,list) and x and isinstance(x[0],dict) and 'product' in x[0]: return x
    if isinstance(x,dict):
        for v in x.values():
            r=find(v)
            if r: return r
A={x['product']:x for x in find(S)}
R={}
for n,r,i,mv,rate,N,P in rows:
    v=int(re.sub(r'\D','',i['version']) or 0)
    on=(i['product'],v,i['bytes']) in W;a=A.get(i['product']);d=D.get((i['product'],i['version']))
    R[n]=(on,a and a['hd_audio_tracks'],a and a.get('longest_s'),d)
if __name__=='__main__':
    print(len(W))
    for n,r,i,mv,rate,N,P in rows:
        if r[0] in 'ARFUQ' or n in('137','258','257','263'):
            on,tk,lg,d=R[n]
            if on or d or (tk or 0)>3: print(n,r[0],r[2][:36],'| tracks',tk,'longest',lg,'| CD music on by default' if on else '| -','|',d or ('everyday CD music reader' if on else '-'))
