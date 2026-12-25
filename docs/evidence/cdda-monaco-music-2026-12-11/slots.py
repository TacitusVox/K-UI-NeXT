#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Monaco music study: one line per slot of a decoded console report.
Raw CD rows are hexadecimal; this prints them in decimal beside the
decoded sentences the study uses (dry rings, re-reads, programmed reads,
the Test 104 timer line).
usage: python3 -I slots.py report-decoded.txt"""
import sys,re
text=open(sys.argv[1],encoding='utf-8',errors='replace').read()
parts=re.split(r'^==== SLOT (\d+) PART \d+ .*$',text,flags=re.M)
def row(body,head):
    m=re.search(r'^'+re.escape(head)+r'\n([0-9A-Fa-f ]+)$',body,re.M)
    return [int(x,16) for x in m.group(1).split()] if m else None
def grab(body,pat):
    m=re.search(pat,body); return m.groups() if m else None
for i in range(1,len(parts),2):
    slot,body=parts[i],parts[i+1]
    prod=grab(body,r'(?m)^PRODUCT (\S+)') or ('?',); build=grab(body,r'(?m)^BUILD (\S+)') or ('?',)
    title=grab(body,r'(?m)^TITLE (.*)$') or ('?',)
    hd=row(body,'CD C HD HO HX REF DCL ERR')
    if not hd: 
        print('slot %s %s: no CD report'%(slot,prod[0] if prod else '?')); continue
    blk=row(body,'CD C BLK RB RR PIO WAIT YLD'); vis=row(body,'CD C VIS TICK HB LONG RND SEEK')
    t=row(body,'CD T ON OFF ST LS COR CNT'); tf=re.search(r'^CD TF A B\n(\S+) (\S+)$',body,re.M)
    ok=row(body,'CD O KEY RST UND CLK DRP TK'); w=row(body,'CD W BL AH CU')
    print('slot %s %s %s build %s'%(slot,prod[0],title[0].strip(),build[0]))
    print('  CD C: DCL %d ERR %d HB %d PIO %d WAIT %d BLK %d; CD O KEY %d; CD W %s'%(
        hd[4],hd[5],vis[2],blk[3],blk[4],blk[0],ok[0],w))
    print('  CD T ON %d OFF %d ST %d; CD TF A %s B %s'%(t[0],t[1],t[2],tf.group(1),tf.group(2)))
    for pat in (r'rings run dry [^\n]*',r'\d+ read again, \d+ by programmed transfers',
                r'programmed reads [0-9.]+ ms',r'the longest heartbeat [0-9.]+ ms',
                r'the reader\'s timer \(Test 104\): [^\n]*'):
        m=re.search(pat,body)
        if m: print('  '+m.group(0))
