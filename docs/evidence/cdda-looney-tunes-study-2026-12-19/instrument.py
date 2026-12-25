# SPDX-License-Identifier: GPL-3.0-only
# Copies one K-UI source file with every `return false;` replaced by a call that counts the line and function first.
# Line numbers stay the source's. usage: python3 -I instrument.py SRC.c OUT.c
import sys,re
src=open(sys.argv[1]).read()
out=re.sub(r'\breturn false;',r'{lt_hit(__LINE__,__func__);return false;}',src)
hdr='#include <stdbool.h>\nvoid lt_hit(int,const char*);\n'
# keep line numbers: put the declaration on the first line
lines=out.split('\n',1)
open(sys.argv[2],'w').write(hdr.replace('\n',' ')+lines[0]+'\n'+lines[1])
