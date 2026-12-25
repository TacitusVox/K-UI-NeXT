import sys, subprocess
sys.path.insert(0, 'tests'); sys.path.insert(0, 'tools')
from test_stage_hook_putback import symbols, functions, code, pool, literal
from test_stage_tv60 import loads
build = sys.argv[1]
elf = build + '/stage.elf'
dis = subprocess.run(['sh-elf-objdump', '-d', elf], check=True, capture_output=True, text=True).stdout
funcs = functions(dis)
body = funcs['_kui_retail_stage_main']
table = {}
for line in subprocess.run(['sh-elf-nm', elf], check=True, capture_output=True, text=True).stdout.splitlines():
    p = line.split(); table[p[-1]] = int(p[0], 16)
tv = table['_native_tv60_profile']
words = pool(body)
for at, op, args, comment in body:
    if comment and literal(comment)[0] == tv:
        dropped = at in words
        who = [ (a, o, ar) for a, o, ar, c in body if o in ('mov.l','mov.w') and ar.startswith('%08x <' % at) or (o=='mov.l' and ar.startswith('%08x <' % (at-2)))]
        print('%08x %s %s  ->tv  %s %s' % (at, op, args, 'DROPPED by' if dropped else 'kept', who if dropped else ''))
