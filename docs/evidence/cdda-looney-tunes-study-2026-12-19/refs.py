# SPDX-License-Identifier: GPL-3.0-only
# usage: python3 -I refs.py FILE LOAD(hex) VALUE(hex)...  -> literal words equal to VALUE and the MOV.L instructions that load them
import sys,struct
f=open(sys.argv[1],'rb').read();load=int(sys.argv[2],16)
for v in sys.argv[3:]:
    v=int(v,16)
    words=[i for i in range(0,len(f)-3,4) if struct.unpack_from('<I',f,i)[0]&0x1fffffff==v&0x1fffffff]
    for w in words:
        users=[]
        for s in range(max(0,w-1024),w,2):
            op=struct.unpack_from('<H',f,s)[0]
            if op&0xf000==0xd000:
                t=((load+s+4)&~3)+4*(op&255)
                if t==load+w: users.append('%08X(r%d)'%(load+s,(op>>8)&15))
        print('%08X: word at %08X loaded by %s'%(v,load+w,' '.join(users) or '-'))
