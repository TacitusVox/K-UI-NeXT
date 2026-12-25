# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec: round 1's stage check (docs/evidence/cdda-f1-later-round-1-spec/stage_check.c)
with one change: it takes the program on its standard input (from catfile.py, python3 -I) in place of a path, so
that it never opens the owner's files. Everything else is as round 1 ran it.
usage: make_stage_check_r2.py stage_check.c OUT.c"""
import sys
s = open(sys.argv[1]).read()
old = '''    FILE *p=fopen(argv[1],"rb");if(!p)return 2;
    fseek(p,0,SEEK_END);long length=ftell(p);fseek(p,0,SEEK_SET);
    unsigned char *boot=malloc((size_t)length);
    if(!boot || fread(boot,1,(size_t)length,p)!=(size_t)length)return 2;
    fclose(p);'''
assert s.count(old) == 1
s = s.replace(old, '''    FILE *p;long length=0;size_t cap=(size_t)1u<<20,got;unsigned char *boot=malloc(cap);
    if(strcmp(argv[1],"-"))return 2;
    while(boot && (got=fread(boot+length,1,cap-(size_t)length,stdin))>0)
        if((size_t)(length+=(long)got)==cap) boot=realloc(boot,cap*=2u);
    if(!boot || !length)return 2;''')
open(sys.argv[2], 'w').write(s)
