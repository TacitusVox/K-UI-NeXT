# SPDX-License-Identifier: GPL-3.0-or-later
from pathlib import Path as P
import subprocess as sp,shlex,sys
build,dest=[P(v).resolve() for v in sys.argv[1:3]]
src=P(__file__).resolve().parent
dest.mkdir(exist_ok=True)
commands=sp.check_output(['ninja','-t','commands'],cwd=build,text=True).splitlines()
link,=[shlex.split(x)[2:-2] for x in commands if ' -o flycast_libretro.so ' in x and x.startswith(': && ')]
def substitute(t,a,b):
 assert t.count(a)==1,a
 return t.replace(a,b)
for name,path in [('common','imgread'),('sh4_sched','sh4')]:
 cmd,=[shlex.split(x)for x in commands if x.endswith('/'+path+'/'+name+'.cpp') and ' -c ' in x]
 source=(build/cmd[-1]).resolve()
 text=source.read_text()
 if name=='common':
    text=substitute(text,'Disc* chd_parse(', (src/'io.inc').read_text()+'\nDisc* chd_parse(')
    text=substitute(text,'\t\tdst += fmt;','\t\tqvuSector(FAD,fmt,dst);\n\t\tdst += fmt;')
 else:
    tag='void sh4_sched_tick(int cycles)\n{'
    text=substitute(text,tag,(src/'sample.inc').read_text()+'\n'+tag+'\n\tceMeter();')
 cpp=dest/(name+'.cpp');cpp.write_text(text)
 obj=dest/(name+'.o')
 sp.run(cmd[:cmd.index('-MD')]+['-I'+str(source.parent),'-o',obj,'-c',cpp],cwd=build,check=True)
 orig=cmd[cmd.index('-o')+1]
 assert link.count(orig)==1
 link[link.index(orig)]=str(obj)
link[link.index('-o')+1]=str(dest/'flycast_libretro.so')
sp.run([x for x in link if not x.startswith('-Wl,--dependency-file=')],cwd=build,check=True)
