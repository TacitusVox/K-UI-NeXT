# SPDX-License-Identifier: GPL-3.0-only
"""Copy a program with the drawing buffer's start raised and its size cut by the same amount. usage: cut.py IN OUT WORD SIZE RAISE"""
import struct,sys
b=bytearray(open(sys.argv[1],'rb').read());w,s,r=(int(x,16) for x in sys.argv[3:6]);L=0x8c010000
assert struct.unpack_from('<I',b,w-L)[0]==0x0cc00000 and struct.unpack_from('<I',b,s-L)[0]==0xe0000
struct.pack_into('<I',b,w-L,0x0cc00000+r);struct.pack_into('<I',b,s-L,0xe0000-r//4)
open(sys.argv[2],'wb').write(b)
