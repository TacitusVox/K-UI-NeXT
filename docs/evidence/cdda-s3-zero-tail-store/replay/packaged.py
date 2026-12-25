# SPDX-License-Identifier: GPL-3.0-only
"""Second host check, same fixture but with the complete S5 module payload."""
from pathlib import Path
import sys
p=Path(sys.argv[1])
src=p.read_text()
def change(old,new):
    global src
    assert src.count(old)==1,old
    src=src.replace(old,new)
change('static bool vmu_route;', '''static bool vmu_route;
static uint8_t initial_reader[1u<<20],working[1u<<20];
static size_t reader_seed;
''')
change('memcpy(module,before,sizeof(module));', '''memcpy(working,initial_reader,package.info.payload_bytes);
    package.data=working;''')
change('kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,', 'kui_vmu_native_cache_seed_read(working+reader_seed,')
change('const uint32_t published=', '''if(n<64 || n-64!=get32(m+16) || get32(m+32)!=kui_crc32(0,m+64,n-64)
       || memcmp(m+40,"713ffc33dbcf",12u))return 4;
    memcpy(initial_reader,m+64,n-64);
    reader_seed=kui_vmu_native_cache_seed_find(initial_reader,n-64);
    if(reader_seed==SIZE_MAX)return 4;
    const uint32_t published=''')
change('rule_module(boot,(size_t)length,true,published);','''rule_module(boot,(size_t)length,true,published);
        package.info.payload_bytes=get32(m+16);
        package.info.memory_bytes=get32(m+28);
        package.info.crc32=get32(m+32);
        memcpy(package.info.build,m+40,13u);''')
p.write_text(src)
