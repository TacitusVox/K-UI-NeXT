#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""layout_trace.py SOURCE > traced copy: src/core/vmu_native_layout.c with each refusal reporting its own line, and
with the two upper wrappers reported once each pass has proved its own. Every "return false" becomes
"return trace_refusal(__LINE__)", with #line so that the numbers are the source's own. The rest is unchanged. The copy
goes to the build folder, never into the repository."""
import re,sys
s=open(sys.argv[1]).read()
for anchor,name in (('    found=0;uint32_t tx=0,input=0,index=0,count=0;\n','variable'),
                    ('    struct kui_vmu_native_layout r={0};uint32_t rx=0,tx=0;found=0;\n','uniform')):
    if anchor not in s: sys.exit('anchor for the %s pass not found'%name)
    s=s.replace(anchor,anchor[:-1]+'trace_upper("%s",base+(uint32_t)upper_site,base+(uint32_t)wrapper);\n'%name,1)  # the first is uniform_from_bound's or variable_from_bound's
print('#include <stdbool.h>\n#include <stdint.h>\nbool trace_refusal(int line);\nvoid trace_upper(const char *,uint32_t,uint32_t);')
print('#line 1 "vmu_native_layout.c"')
sys.stdout.write(re.sub(r'\breturn false;','return trace_refusal(__LINE__);',s))
