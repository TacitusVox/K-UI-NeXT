#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Use with SURF, PYTHONPATH and LIBCHDR as for check.py, plus optional path to Surfer 3 scan.S."""
import os,subprocess as sp,sys,hashlib,tempfile,struct
from pathlib import Path as P
from chd_reader import Disc
from scan_quartz import inventory
assert __debug__
here=P(__file__).resolve().parent
with tempfile.TemporaryDirectory() as d, Disc(P(os.environ['SURF'])) as disc:
    def run(*args):sp.run(args,cwd=d,check=True)
    files={};inventory(disc.read,files)
    exe=disc.read(*files['/SURF.EXE'])
    assert hashlib.sha256(exe).hexdigest()=='763d1734ad15a798458c62a4d99e41850c0dde2551b34ec72944891b2c5ec1cc'
    assert not any(struct.pack('<I',a) in exe for a in range(0xa6dba,0xa6dfc,2))
    (P(d)/'game').write_bytes(exe)
    for stem,path in [('word',here/'word.S'),('scan',P(sys.argv[1]).resolve() if len(sys.argv)>1 else here.parent/'profile/scan.S')]:
        run('sh-elf-as','-little','-isa=sh4',path,'-o','o')
        run('sh-elf-objcopy','-O','binary','o',stem)
    run('cc','-O3',here/'word_test.c','-o','test')
    for name in ['MATTEL','KROME_LOGO','INTRO']:
        print(name,flush=True)
        base,n=files['/'+name+'.SFD']
        # Sample 1 MiB from the start of each clip.
        b=disc.read(base,min(n,1<<20))
        out=sp.run(['ffmpeg','-loglevel','fatal','-f','mpeg','-i','pipe:0','-map','0:v','-c:v','copy','-f','mpeg1video','pipe:1'],input=b,stdout=sp.PIPE,check=True).stdout
        assert len(out)>4096
        (P(d)/'video').write_bytes(out)
        run('./test','game','word','scan','video')
    run('./test','game','word')
