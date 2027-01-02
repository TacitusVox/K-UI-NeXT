#!/usr/bin/env python3
"""Identity rows for the straggler study: names, sizes, CRC-32 and SHA-256 only, never program bytes.
usage: python3 -I rows.py ARCHIVE-ROOT > rows.tsv  (folders <set>/<NNN-product-title>/ with 1ST_READ.BIN and IP.BIN)"""
import glob,hashlib,struct,sys,zlib
root=sys.argv[1]
H=lambda p,o: struct.unpack_from('<H',p,o)[0]
def disc(pat):
    c=glob.glob(f'{root}/{pat}'); assert len(c)==1,(pat,c)
    ip=open(c[0]+'/IP.BIN','rb').read(); p=open(c[0]+'/1ST_READ.BIN','rb').read()
    f=lambda a,b: ip[a:b].decode('latin1').strip()
    return f(0x40,0x4a),f(0x4a,0x50),f(0x30,0x38).replace(' ',''),f(0x60,0x70),zlib.crc32(ip),p
def show(kind,pat,edits,short=0):
    prod,ver,reg,boot,ipc,p=disc(pat)
    q=p[:len(p)-short] if short else p
    assert not any(p[len(q):])
    for o,a,b in edits: assert H(p,o)==a,(pat,hex(o),hex(H(p,o)))
    print('\t'.join([kind,prod,ver,reg,boot,'%08X'%ipc,str(len(p)),'%08X'%zlib.crc32(p),hashlib.sha256(p).hexdigest(),
        str(len(q)) if short else '-','%08X'%zlib.crc32(q) if short else '-',hashlib.sha256(q).hexdigest() if short else '-',
        ' '.join('%06x:%04x>%04x'%e for e in edits) or '-']))
print('\t'.join(['game','product','version','region','boot file','IP.BIN CRC-32','file bytes','file CRC-32','file SHA-256','short bytes','short CRC-32','short SHA-256','changed halfwords (file offset:from>to)']))
for pat,o in [('P1/041-*',0x50984),('P2/198-*',0x50984),('P1/042-*',0x3bc44),('P1/043-*',0x4f0e4),('P1/044-*',0x4f3a4),('JP/399-*',0x52424)]:
    show('Ready 2 Rumble Boxing',pat,[(o,0x2422,0x0009)],8224)
for pat in ['P1/066-*','P1/065-*','P2/277-*','P2/278-*','P2/279-*','P2/280-*','P2/281-*','JP/552-*']: show('Sydney 2000',pat,[])
for pat in ['P1/026-*','P1/025-*']: show('NBA Hoopz',pat,[(0x488c0,0,0x7000),(0x488c2,2,6)])
show('Sega Worldwide Soccer 2000','P1/049-*',[(0x108a64,0x7600,0xe600),(0x108a66,0x8c19,0x8c1d)])
show('Sega Worldwide Soccer 2000','P1/050-*',[(0x108aa4,0x7640,0xe640),(0x108aa6,0x8c19,0x8c1d)])
show('Sega Worldwide Soccer 2000 Euro Edition','P1/051-*',[(0x1452d0,0xd840,0x4840),(0x1452d2,0x8c1f,0x8c24)])
