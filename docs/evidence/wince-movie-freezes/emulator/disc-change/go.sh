# go.sh DISCDIR SRCDIR : DISCDIR from build.py (the plain program), SRCDIR with startup-info.json and BIO2DC.EXE
cd /tmp/real
python3 -I - "$1" "$2" > /tmp/real/args.$$ <<'P'
import json,sys
j=json.load(open(sys.argv[2]+'/startup-info.json'));t={x['number']:x for x in j['tracks']}
print(sys.argv[1]+'/track03.iso',t[3]['start_lba'],t[3]['end_lba'],sys.argv[1]+'/track06.iso',t[6]['start_lba'],t[6]['end_lba'])
P
./stage seed.$$ $(cat args.$$) && ./reader seed.$$ out.$$ && python3 -I - seed.$$ out.$$ "$1" "$2" <<'P'
import sys,struct,json
seed=open(sys.argv[1],'rb').read();out=open(sys.argv[2],'rb').read();j=json.load(open(sys.argv[4]+'/startup-info.json'));t={x['number']:x for x in j['tracks']}
e=[x for x in j['inventory'] if x['path'].strip('/').upper()=='BIO2DC.EXE'][0];exe=bytearray(open(sys.argv[4]+'/BIO2DC.EXE','rb').read());orig=bytes(exe)
n=struct.unpack_from('<I',seed,8)[0];assert n==1
# the changed block, back to the bytes of the file it stands for (raw sectors of track 6, which starts at card block card_at)
size3=((t[3]['end_lba']-t[3]['start_lba'])*2352+511)//512;card6=5000+size3+333
lba,at=struct.unpack_from('<I',seed,20)[0],struct.unpack_from('<H',seed,24)[0]
off=(lba-card6)*512
for k in range(512):
    s,p=divmod(off+k,2352)
    if 16<=p<2064:
        f=(s+t[6]['start_lba']-e['lba'])*2048+p-16
        if 0<=f<len(exe): exe[f]=out[k]
d=[i for i in range(len(exe)) if exe[i]!=orig[i]]
print(' ',j['product'],'BIO2DC.EXE',len(exe),'bytes changed at',[hex(i) for i in d],orig[d[0]&~3:(d[0]&~3)+4].hex(),'->',exe[d[0]&~3:(d[0]&~3)+4].hex())
i=orig.index(bytes.fromhex('48e0926442622e020b4202e50820f78b00e6826442622b520b4200e5'));want=bytearray(orig);want[i+14:i+18]=bytes.fromhex('090001e6')
print('  only the two instructions of that loop:',bytes(want)==bytes(exe))
P
rm -f /tmp/real/*.$$
