# SPDX-License-Identifier: GPL-3.0-only
"""The proposed source changes, made in a scratch copy of the tree so that the host checks can run on them. The tree
itself is not changed. Every replacement must match exactly once.
  include/kui/native_direct_tail.h            Incoming (E) and (US), under KUI_NATIVE_LARGE_FIT
  include/kui/game_memory_fit_catalog.inc     Expendable (J), under KUI_NATIVE_LARGE_FIT
  src/loader/native_game_vga_stage.inc        the memory-fit row is applied with the size it was matched on, under
                                              KUI_GAME_MEMORY_FIT_OWN_SIZE: the text and the switch of commit 1 in
                                              ../cdda-sound-memory-games-study/reader-switches.patch
  src/apps/games_native_cache.inc             a row's kind says which reader may take it; the check in pieces takes
                                              a record of the file less its six bytes
  tools/native_large_rows.c, .sh              rows for programs without a six-edit memory-fit row, with the reader
                                              they are for
usage: B2_CORPUS=... python3 -I make_trial_tree.py COPY   (COPY: a copy of the tree, which it edits)"""
import hashlib, os, sys
root = os.environ['B2_CORPUS'] + '/games'; out = sys.argv[1]
KINDS = '''/* Which reader may take a row: one for which K-UI may run the data-word
 * proof (the CD music readers, which publish the exit rules); trial reader
 * M, whose stage raises the pool (KUIXRL02 bit 2); a CD music reader that
 * cuts the reviewed six-byte suffix (KUIXRL01 bit 19). */
enum {NATIVE_LARGE_RULES,NATIVE_LARGE_M,NATIVE_LARGE_TAIL};
'''
def edit(path, pairs):
    p = os.path.join(out, path); s = open(p).read()
    for old, new in pairs:
        assert s.count(old) == 1, (path, s.count(old), old[:80])
        s = s.replace(old, new)
    open(p, 'w').write(s)
def program(n):
    d = [x for x in os.listdir(root) if x.split('-')[0] == str(n)][0]
    ip = open('%s/%s/IP.BIN' % (root, d), 'rb').read()
    return open('%s/%s/%s' % (root, d, ip[0x60:0x70].decode('latin1').strip()), 'rb').read()
def c32(b):
    r = ''
    for i in range(0, 32, 16):
        r += ('        {' if not i else '         ') + ','.join('0x%02x' % x for x in b[i:i + 16]) + (',\n' if not i else '}')
    return r
rows = ''
for name, n, init, slot, load in (('Incoming (E)', 581, 0x8c096da0, 0x8c050318, 0x8c050220),
                                  ('Incoming (U)', 582, 0x8c096ea0, 0x8c050414, 0x8c05031c)):
    b = program(n); whole = hashlib.sha256(b).digest(); prefix = hashlib.sha256(b[:-6]).digest()
    rows += ('    /* %s */\n    {%du,0x%08xu,0x%08xu,0x%08xu,10u,\n%s,\n#if KUI_NATIVE_EXIT_RULES\n        false,\n%s,\n'
             '#endif\n    },\n' % (name, len(b), init, slot, load, c32(prefix), c32(whole)))
edit('include/kui/native_direct_tail.h', [(
    '    };\n    for(size_t i=0;i<sizeof(rows)/sizeof(rows[0]);i++)',
    '#if defined(KUI_NATIVE_LARGE_FIT) && KUI_NATIVE_LARGE_FIT\n' + rows + '#endif\n'
    '    };\n    for(size_t i=0;i<sizeof(rows)/sizeof(rows[0]);i++)')])
# The edits stand before the table, the row last in it, as the rows before them do.
p = os.path.join(out, 'include/kui/game_memory_fit_catalog.inc'); s = open(p).read()
TABLE = 'static const struct kui_game_vga_profile kui_game_memory_fit_profiles[] = {\n'
assert s.count(TABLE) == 1
a, b = s.split(TABLE)
assert b.count('\n};') == 1
b = b.replace('\n};', '''
#if defined(KUI_NATIVE_LARGE_FIT) && KUI_NATIVE_LARGE_FIT
    {"T15003M", "V1.001", 'J', 4932582u, 0xd1f8f4f2u,
        kui_memory_fit_expendable_jp,
        sizeof(kui_memory_fit_expendable_jp) / sizeof(kui_memory_fit_expendable_jp[0]),
        NULL, 0, NULL, 0},
#endif
};''')
a += '''#if defined(KUI_NATIVE_LARGE_FIT) && KUI_NATIVE_LARGE_FIT
/* Expendable (Japan) with CD music On: docs/cdda-large-programs-study.md.
 * Two halfwords, one size: the block that holds the game's world, 9,000,000
 * bytes (0x00895440), asks 327,680 bytes less (0x00845440) and fits beside
 * the reader's lease. The literal at 8C044004 is the request; the one at
 * 8C014264 is the bound the load routine checks. The largest level set of
 * the disc and the staff roll stay below the new size. */
static const struct kui_game_vga_edit kui_memory_fit_expendable_jp[] = {
    {0x004266, 0x0089, 0x0084},
    {0x034006, 0x0089, 0x0084},
};
#endif

'''
open(p, 'w').write(a + TABLE + b)
edit('src/loader/native_game_vga_stage.inc', [
    ("""#define KUI_GAME_MEMORY_FIT 0
#endif
""", """#define KUI_GAME_MEMORY_FIT 0
#endif
#ifndef KUI_GAME_MEMORY_FIT_OWN_SIZE
#define KUI_GAME_MEMORY_FIT_OWN_SIZE 0
#endif
"""),
    ("""        kui_game_memory_fit_apply(native_memory_fit_profile, (uint8_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
            exec_bytes, boot_crc);
""", """        kui_game_memory_fit_apply(native_memory_fit_profile, (uint8_t *)(uintptr_t)KUI_RETAIL_EXEC_ADDRESS,
#if KUI_GAME_MEMORY_FIT_OWN_SIZE
            /* The whole file was identified above. For a program with a zero or
             * reviewed tail exec_bytes has since become the shorter size K-UI's
             * record names, and the apply would refuse it without a word. */
            native_memory_fit_profile->bytes, boot_crc);
#else
            exec_bytes, boot_crc);
#endif
"""),
])
edit('src/apps/games_native_cache.inc', [
    ('''    if(!package || !package->data ||
       !(kui_native_extensions_published(package->data,package->info.payload_bytes,dual)&KUI_NATIVE_LARGE_ROWS_BIT))
        return NULL;
    for(size_t i=0;i<sizeof(native_large_rows)/sizeof(native_large_rows[0]);i++)
        if(native_large_rows[i].bytes==bytes)return &native_large_rows[i];
    return NULL;''',
     '''    if(!package || !package->data || !dual)return NULL;
    /* As native_cache_prepare_repeat's own conditions for the data-word
     * proof and the direct tail: the ordinary Background readers publish no
     * exit rules, and their stages could not prove these records again. */
    const bool rules=KUI_NATIVE_DATA_WORD_PROOF &&
        kui_native_exit_rules_allowed(package->data,package->info.payload_bytes,dual);
    const bool m=kui_native_extensions_published(package->data,package->info.payload_bytes,dual)&KUI_NATIVE_LARGE_ROWS_BIT;
#if defined(KUI_NATIVE_DIRECT_TAIL) && KUI_NATIVE_DIRECT_TAIL
    const bool tail=rules && kui_native_direct_tail_allowed(package->data,package->info.payload_bytes,dual);
#else
    const bool tail=false;
#endif
    for(size_t i=0;i<sizeof(native_large_rows)/sizeof(native_large_rows[0]);i++) {
        const struct native_large_row *row=&native_large_rows[i];
        if(row->bytes==bytes && (row->kind==NATIVE_LARGE_RULES?rules:row->kind==NATIVE_LARGE_M?m:tail))return row;
    }
    return NULL;'''),
    ('''       r.driver.image_bytes!=map->boot_bytes || r.driver.load_address!=KUI_RETAIL_EXEC_ADDRESS ||
       memcmp(r.driver.image_sha256,row->sha256,32u)) {''',
     '''       r.driver.load_address!=KUI_RETAIL_EXEC_ADDRESS || !native_cache_large_extent(row,map,package,&r)) {'''),
    ('''/* The reviewed record of a program whose size, CRC-32 and SHA-256 equal''',
     '''/* The record's program: the whole file, or the file less the reviewed
 * six-byte DIRECT32 suffix where the reader publishes it. The caller has
 * hashed the whole file; the row's table binds that hash to the prefix's. */
static bool native_cache_large_extent(const struct native_large_row *row,const struct kui_retail_manifest *map,
    const struct kui_runtime_image *package,const struct kui_vmu_native_resolution *r) {
#if defined(KUI_NATIVE_DIRECT_TAIL) && KUI_NATIVE_DIRECT_TAIL
    if(r->driver.image_bytes!=map->boot_bytes)
        return kui_native_direct_tail_allowed(package->data,package->info.payload_bytes,true) &&
            kui_native_direct_tail_record(kui_native_direct_tail_image(map->boot_bytes,row->sha256),r);
#else
    (void)package;
#endif
    return r->driver.image_bytes==map->boot_bytes && !memcmp(r->driver.image_sha256,row->sha256,32u);
}
/* The reviewed record of a program whose size, CRC-32 and SHA-256 equal'''),
])
# The rows' generator: the field "kind", and rows whose record is the READY launch's own.
edit('tools/native_large_rows.c', [
    ('int main(int argc,char **argv) {\n    if(argc<3) {fprintf(stderr,"usage: native_large_rows MODULE.kui PROGRAM...\\n");return 2;}\n'
     '    FILE *f=fopen(argv[1],"rb");if(!f)return 2;\n',
     '/* The reader a row is for: M for a six-edit memory-fit row, the direct-tail reader for any other. */\n'
     'static void load_module(const char *path) {\n    FILE *f=fopen(path,"rb");if(!f)exit(2);\n'),
    ('    if(n<=64u)return 2;\n', '    if(n<=64u)exit(2);\n'),
    ('    if(kui_crc32(0,real_before,real_bytes)!=real_crc)fail("module payload CRC","module");\n',
     '    if(kui_crc32(0,real_before,real_bytes)!=real_crc)fail("module payload CRC","module");\n}\n'
     'int main(int argc,char **argv) {\n'
     '    if(argc<4) {fprintf(stderr,"usage: native_large_rows M.kui DIRECT_TAIL.kui PROGRAM...\\n");return 2;}\n'
     '    load_module(argv[1]);\n'),
    ('    for(int a=2;a<argc;a++) {\n', '    for(int a=3;a<argc;a++) {\n'),
    ('        fprintf(stderr,"%s: %u bytes, CRC %08X, SHA-256 %s\\n",path,(unsigned)bytes,(unsigned)crc,sh);\n',
     '        fprintf(stderr,"%s: %u bytes, CRC %08X, SHA-256 %s\\n",path,(unsigned)bytes,(unsigned)crc,sh);\n'
     '        load_module(row && row->count==6u?argv[1]:argv[2]);\n'),
    ('struct native_large_row {uint32_t bytes,crc; uint8_t', KINDS.replace('\n', '\\n') + 'struct native_large_row {uint32_t bytes,crc,kind; uint8_t'),
    ('''        if(!row || row->count!=6u) {fprintf(stderr,"  no row\\n");free(boot);free(edited);continue;}''',
     '''        if(!row || row->count!=6u) {
            /* No pool edit: the record is the launch's own, held whole. */
            bool seeded;uint8_t seed[1024],pin[32],check[1024];char ph[65];
            const enum native_cache_result r=launch(boot,bytes,&seeded,seed);
            fprintf(stderr,"  whole: %s, %u capture(s)\\n",result_name(r),captures);
            if(r!=NATIVE_CACHE_READY || !seeded || captures!=1u || memcmp(seed,captured_wire,1024u))
                fail("the launch held whole is not READY",path);
            const uint32_t n=captured.driver.image_bytes;
            if(n!=bytes && n!=bytes-6u)fail("the record is not of the file nor of the file less six bytes",path);
            struct kui_vmu_native_resolution out;
            if(!kui_vmu_native_resolution_cache_record_digest(seed,sizeof(seed),pin) ||
               !kui_vmu_native_resolution_cache_replay(boot,n,KUI_RETAIL_EXEC_ADDRESS,seed,sizeof(seed),pin,&out) ||
               !kui_vmu_native_resolution_cache_encode(&out,check,sizeof(check)) || memcmp(check,seed,1024u))
                fail("the replay does not give the record back",path);
            hex32(pin,ph);
            fprintf(stderr,"  record of %u bytes: digest %s; replay: pass; driver family %u, heap family %u, exit family %u, "
                "pool %08X+%u\\n",(unsigned)n,ph,(unsigned)captured.driver.family,(unsigned)captured.heap.family,
                (unsigned)captured.exits.family,(unsigned)captured.call.entry_begin,(unsigned)captured.call.entry_bytes);
            printf("    /* %u bytes, no pool edit */\\n    {%uu,0x%08xu,%s,\\n     {\\n",(unsigned)bytes,(unsigned)bytes,
                (unsigned)crc,n==bytes?"NATIVE_LARGE_RULES":"NATIVE_LARGE_TAIL");
            c_bytes(sha,32u,"      ");printf("},\\n     {\\n");
            c_bytes(pin,32u,"      ");printf("},\\n     {\\n");
            c_bytes(seed,1024u,"      ");printf("}},\\n");
            ++rows;free(boot);free(edited);continue;
        }'''),
    ('''    {%uu,0x%08xu,\\n     {\\n",row->product''', '''    {%uu,0x%08xu,NATIVE_LARGE_M,\\n     {\\n",row->product'''),
])
edit('tools/native_large_rows.sh', [
    ('test $# -ge 3 || { echo "usage: $0 [--check] MAKELOG MODULE.kui PROGRAM..." >&2; exit 2; }',
     'test $# -ge 4 || { echo "usage: $0 [--check] MAKELOG M.kui DIRECT_TAIL.kui PROGRAM..." >&2; exit 2; }'),
    ('MODULE=$(readlink -f "$2"); shift 2', 'MODULE=$(readlink -f "$2"); TAIL=$(readlink -f "$3"); shift 3'),
    ('"$W/native_large_rows" "$MODULE" "$@" > "$W/rows.inc"', '"$W/native_large_rows" "$MODULE" "$TAIL" "$@" > "$W/rows.inc"'),
    ('  ASAN_OPTIONS=detect_leaks=0 "$W/native_large_rows" "$MODULE" "$@"\nfi', '  ASAN_OPTIONS=detect_leaks=0 "$W/native_large_rows" "$MODULE" "$TAIL" "$@"\nfi'),
])
# The three rows of today get the new field.
p = os.path.join(out, 'src/apps/games_native_large_rows.inc'); s = open(p).read()
s = s.replace('struct native_large_row {uint32_t bytes,crc; uint8_t', KINDS + 'struct native_large_row {uint32_t bytes,crc,kind; uint8_t')
import re
s, k = re.subn(r'(    \{\d+u,0x[0-9a-f]{8}u,)\n', r'\1NATIVE_LARGE_M,\n', s); assert k == 3
open(p, 'w').write(s)
print('trial tree ready')
