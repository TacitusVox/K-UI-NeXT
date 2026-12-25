# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec: round 1's 426 harness (route426zt.c, written by
docs/evidence/cdda-f1-later-round-1-spec/make_route426zt.py from pd 1.07 round 3's route426.c) with one change: it
takes the programs on its standard input, each as a 4-byte little-endian length and then its bytes, in place of
paths, so that only feed426.py (python3 -I) opens the owner's files. Everything else is as round 1 ran it.
usage: make_route426r2.py route426zt.c OUT.c"""
import sys
s = open(sys.argv[1]).read()
old = '''    if(argc<3) return 2;'''
assert s.count(old) == 1
s = s.replace(old, '''    if(argc!=2) return 2;''')
old = '''    for(int a=2;a<argc;a++) {
        FILE *p=fopen(argv[a],"rb");if(!p)return 2;
        fseek(p,0,SEEK_END);long length=ftell(p);rewind(p);
        uint8_t *boot=malloc((size_t)length);
        if(!boot || fread(boot,1,(size_t)length,p)!=(size_t)length) return 2;
        fclose(p);'''
assert s.count(old) == 1
s = s.replace(old, '''    for(;;) {
        uint8_t head[4];size_t got=fread(head,1,4u,stdin);
        if(!got) break;
        if(got!=4u) return 2;
        long length=(long)((uint32_t)head[0]|(uint32_t)head[1]<<8|(uint32_t)head[2]<<16|(uint32_t)head[3]<<24);
        uint8_t *boot=malloc((size_t)length);
        if(!boot || fread(boot,1,(size_t)length,stdin)!=(size_t)length) return 2;''')
open(sys.argv[2], 'w').write(s)
