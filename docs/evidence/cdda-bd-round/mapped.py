# Field-level compare after mapping the prototype's layout_rule numbers to production's (136->3, 140->4, 132->4).
import json,sys
M={136:3,140:4,132:4}
a=json.load(open(sys.argv[1]));b=json.load(open(sys.argv[2]))
def g(r,k,f):
    v=r[k]['gates'].get(f)
    return M.get(v,v) if f in ('layout_rule','rule_layout_rule') else v
d=[(k,f) for k in sorted(a) for f in sorted(set(a[k]['gates'])|set(b[k]['gates'])) if g(a,k,f)!=g(b,k,f)]
print(sys.argv[3], 'identical' if not d else '%d field differences in %d programs: %s'%(len(d),len({k for k,_ in d}),sorted({k for k,_ in d})))
