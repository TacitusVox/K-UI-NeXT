import struct,sys
a=open(sys.argv[1],'rb').read()[64:]; b=open(sys.argv[2],'rb').read()[64:]
end=int(sys.argv[3],16)  # compare [0,end)
def isaddr(v): return 0x8c000000<=v<0x8d000000
cov=bytearray(end)
for o in range(0,end-3,2):
    x=struct.unpack_from('<I',a,o)[0]; y=struct.unpack_from('<I',b,o)[0]
    if x!=y and isaddr(x) and isaddr(y):
        for k in range(4): cov[o+k]=1
un=[o for o in range(end) if a[o]!=b[o] and not cov[o]]
print('bytes differing:',sum(1 for o in range(end) if a[o]!=b[o]),'not explained by addresses:',len(un))
if un: print([hex(0x8c010000+o) for o in un[:20]])
