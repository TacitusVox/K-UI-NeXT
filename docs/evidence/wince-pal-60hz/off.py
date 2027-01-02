import sys;sys.path.insert(0,'/root/w/t')
from pe import Pe
p=Pe(sys.argv[1]);print(' '.join('%s@%x:%s'%(sys.argv[2],p.off(int(a.split(':')[0],16)),a.split(':')[1]) for a in sys.argv[3:]))
