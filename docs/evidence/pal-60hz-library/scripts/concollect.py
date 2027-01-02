# concollect.py OUT REPO .. [-u UPLOADS] : every saved report of the CD music readers, from every branch of the repositories and from a folder of the owner's uploads, each content once
import sys,subprocess,os,glob,hashlib,json
a=sys.argv[1:];up=a.pop(a.index('-u')+1) if '-u' in a else None;out=a[0];repos=[x for x in a[1:] if x!='-u']
import gzip
git=lambda repo,*a:subprocess.run(['git','-C',repo,*a],capture_output=True).stdout
os.makedirs(out+'/all',exist_ok=True);refs={}
def keep(data,name):
    if b'CD O HB' not in data: return
    h=hashlib.sha256(data.replace(b'\r',b'')).hexdigest()[:12]
    if h in refs: return
    refs[h]=name;open(out+'/all/'+h+'.txt','wb').write(data)
for repo in repos:
    seen={}
    for ref in git(repo,'for-each-ref','--format=%(refname)').decode().split():
        for l in git(repo,'ls-tree','-r',ref,'docs').decode(errors='replace').splitlines():
            m,f=l.split('\t',1);b=m.split()[2]
            if b not in seen and f.lower().endswith(('.txt','.md','.txt.gz')): seen[b]=f
    p=subprocess.run(['git','-C',repo,'cat-file','--batch'],input=('\n'.join(seen)+'\n').encode(),capture_output=True).stdout;i=0
    for b in seen:
        j=p.index(b'\n',i);n=int(p[i:j].split()[2]);d=p[j+1:j+1+n];i=j+1+n+1
        keep(gzip.decompress(d) if seen[b].endswith('.gz') else d,seen[b])
n=len(refs)
if up:
    for f in sorted(glob.glob(up+'/*')):
        if os.path.isfile(f) and os.path.getsize(f)<4<<20: keep(open(f,'rb').read(),'upload '+os.path.basename(f)[:8])
json.dump(refs,open(out+'/refs.json','w'))
print('reports with different contents:',len(refs),'from the repository',n,'from uploads',len(refs)-n)
