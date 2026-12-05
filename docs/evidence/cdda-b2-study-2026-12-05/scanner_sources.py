# Study tool (B2): for the windows the interior scanner refuses, what refers into each window and whether that
# source is itself a literal that a PC-relative load reads (a data word, not an instruction).
# Prints offsets and kinds only. usage: python3 -I scanner_sources.py PROGRAM BEGIN BYTES [BEGIN BYTES ...]
import sys, struct
sys.path.insert(0, __import__('os').path.dirname(__import__('os').path.abspath(__file__)))
import interior
def loads_of(d, pos):
    """PC-relative loads (mov.l, mov.w, mova) whose literal address covers file offset pos."""
    out=[]
    for a in range(max(0,pos-1024)&~1, pos, 2):
        op=struct.unpack_from('<H',d,a)[0]
        if (op&0xf000)==0xd000 or (op&0xff00)==0xc700:
            lit=((a+4)&~3)+4*(op&255)
            if lit<=pos<lit+4: out.append((a,'mov.l' if (op&0xf000)==0xd000 else 'mova'))
        elif (op&0xf000)==0x9000:
            lit=a+4+2*(op&255)
            if lit<=pos<lit+2: out.append((a,'mov.w'))
    return out
if __name__=='__main__':
    path=sys.argv[1]; a=sys.argv[2:]; d=open(path,'rb').read()
    wins=[(int(a[i],0),int(a[i+1],0)) for i in range(0,len(a),2)]
    for (pos,kind,val,target,b) in interior.scan(path,wins):
        L=loads_of(d,pos)
        print('window %d: source %d (%s) lands at window+%d; read as a literal by %s'%(b,pos,kind,target-b,
            ', '.join('%s at %d'%(k,x) for x,k in L) if L else 'no load found'))
