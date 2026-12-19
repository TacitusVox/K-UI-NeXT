# SPDX-License-Identifier: GPL-3.0-only
"""Star Gladiator 2 round 1 (docs/cdda-sg2-plasma-study.md 7.5): the production route's source
(make_real_route.py's output) with the console's room. K-UI's whole-program allocation
(KUI_NATIVE_CACHE_BOOT_ALLOC) is refused above BOOT_LIMIT bytes (the environment), as the
console refuses a program larger than the room K-UI has; a larger program is read in pieces.
Each launch also prints its source proof (complete, CRC, SHA-256 prefix) and its "Native" lines
(the "Native reader:" lines and the "Native VMU mapping:" lines, N1's READY line among them).
usage: make_limit_route.py ROUTE.c OUT.c"""
import sys
s = open(sys.argv[1]).read()
def sub(old, new):
    global s
    assert s.count(old) == 1, old
    s = s.replace(old, new)
sub('    printf(",\\"%s\\":{\\"result\\":\\"%s\\"",tag,result_name(r));',
    '    printf(",\\"%s\\":{\\"result\\":\\"%s\\"",tag,result_name(r));\n'
    '    {char ps[65];hex(proof.sha256,32,ps);\n'
    '     printf(",\\"proof\\":{\\"complete\\":%s,\\"crc_known\\":%s,\\"crc\\":\\"%08X\\",\\"sha\\":\\"%.16s\\"}",\n'
    '         proof.complete?"true":"false",proof.crc_known?"true":"false",(unsigned)proof.crc32,ps);}\n'
    '    {printf(",\\"native\\":[");bool nf=true;\n'
    '     for(const char *at=log_text;*at;) {const char *end=strchr(at,\'\\n\');size_t n=end?(size_t)(end-at):strlen(at);\n'
    '         if(!strncmp(at,"Native ",7)) {printf("%s\\"%.*s\\"",nf?"":",",(int)n,at);nf=false;}\n'
    '         at+=n+(end?1u:0u);}\n'
    '     printf("]");}')
s += ('\n/* The console\'s room for the whole program (BOOT_LIMIT bytes). */\n'
      'void *route_limit_alloc(size_t bytes) {\n'
      '    static size_t limit;if(!limit) {const char *l=getenv("BOOT_LIMIT");limit=l?strtoul(l,NULL,10):0u;}\n'
      '    if(!limit) abort();\n'
      '    return bytes>limit?NULL:malloc(bytes);\n'
      '}\n')
open(sys.argv[2], "w").write(s)
