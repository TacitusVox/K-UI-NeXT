import glob,os,sys
f=sorted(glob.glob('/tmp/re2sim/runs/%s/out-*.ppm'%sys.argv[1]));k=int(sys.argv[2]);keep=set(f[::max(1,len(f)//k)])|set(f[-2:])
for x in f:
    if x not in keep: os.remove(x)
