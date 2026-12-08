import sys,glob,re
files=sorted(glob.glob('/home/user/K-UI-NeXT/docs/evidence/**/reports.txt',recursive=True))
files.append('/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad/h1r/reports.txt')
for f in files:
    lines=open(f,errors='replace').read().split('\n')
    prod=None;ver=None;st=None;build=None
    for i,l in enumerate(lines):
        if l.startswith('==== SLOT'):prod=ver=st=None
        if l.startswith('PRODUCT '):prod=l.split(None,1)[1].strip()
        if l.startswith('SURVEY '):build=l.split()[-1]
        if l.startswith('CD O ST V ID RT N') and i+1<len(lines):
            p=lines[i+1].split(); st=p[0] if p else None; ver=p[1] if len(p)>1 else None
        if l.startswith('CD O MX') and i+1<len(lines):
            mx=lines[i+1].split()[0] if lines[i+1].split() else '?'
            if ver and (ver.endswith('5A01') or ver.endswith('5001')):
                tag=f.split('docs/evidence/')[-1].split('/reports.txt')[0] if 'docs/evidence' in f else 'H1 (this run)'
                print('%-12s %-8s ST=%-7s MX=%-9s %s %s'%(prod,ver,st,mx,build,tag))
