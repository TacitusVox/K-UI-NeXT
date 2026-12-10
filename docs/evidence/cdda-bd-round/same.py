import json,sys
a=json.load(open(sys.argv[1]));b=json.load(open(sys.argv[2]))
d=[(k,f) for k in sorted(a) for f in sorted(set(a[k]['gates'])|set(b[k]['gates'])) if a[k]['gates'].get(f)!=b[k]['gates'].get(f)]
print(sys.argv[3], 'identical' if not d else '%d field differences in %d programs: %s'%(len(d),len({k for k,_ in d}),d[:12]))
