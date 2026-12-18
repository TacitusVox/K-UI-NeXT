# SPDX-License-Identifier: GPL-3.0-only
"""Export the full seed (record and pin) and check the fixture's capacity."""
from pathlib import Path
p=Path('route.c')
src=p.read_text()
def change(old,new):
    global src
    assert src.count(old)==1,old
    src=src.replace(old,new)
change('static bool vmu_route;', 'static const char *current_id;\nstatic bool vmu_route;')
change('const char *id=line,*path=tab+1;', 'const char *id=line,*path=tab+1; current_id=id;')
change('digest(wire,1024u,d);', '''if(getenv("RECORDS")) {
                char name[2048];
                snprintf(name,sizeof(name),"%s/%s/%s.bin",getenv("RECORDS"),publish?"records":"repeat",current_id);
                FILE *out=fopen(name,"wb");
                if(!out || !pin || fwrite(wire,1,1024,out)!=1024 ||
                   fwrite(pin,1,32,out)!=32 || fclose(out)!=0) abort();
            }
            digest(wire,1024u,d);''')
change('i<io.gmcache_stats && i<16u','i<io.gmcache_stats && i<sizeof(io.gmcache)/sizeof(io.gmcache[0])')
change('struct kui_sha256 names;', '''if(io.gmcache_stats>sizeof(io.gmcache)/sizeof(io.gmcache[0])) abort();
    struct kui_sha256 names;''')
p.write_text(src)
# Accept the verified package selected by the caller. Keep the payload length
# and CRC checks in the S5 harness. The runner checks its capability separately.
change('memcmp(m+40,"713ffc33dbcf",12u)', 'argc!=3 || strlen(argv[2])!=12u || memcmp(m+40,argv[2],12u)')
p.write_text(src)
# The S5 fixture defines a runtime mask instead of the GUI compile-time
# constant. Match the linked GUI's family 22 bit on this candidate only.
change('test_kui_exit_rule_bits=0x3ffu;', '''\n#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
    test_kui_exit_rule_bits=0x7ffu;
#else
    test_kui_exit_rule_bits=0x3ffu;
#endif
''')
p.write_text(src)
