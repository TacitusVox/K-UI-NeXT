# tr.py OUT va:mode:name ...  writes the trace list with the code's first two halfwords
import sys
exec(open('/tmp/fn.py').read().split("if __name__")[0])
with open(sys.argv[1],'w') as f:
    for a in sys.argv[2:]:
        v,m,n=a.split(':');v=int(v,16);f.write('%x %x %x %s %s\n'%(v,h(v),h(v+2),m,n))
