# SPDX-License-Identifier: GPL-3.0-only
"""The proposed changes to two repository tests, made in the scratch copy that make_trial_tree.py changed. Without them
the tests stop on the new rows. Every replacement must match exactly once.
  tests/test_game_memory_fit.c             Expendable (J)'s row, under KUI_NATIVE_LARGE_FIT, and its case in check_entry
  tests/test_games_native_large_rows.c     the three new rows, and which reader may take a row of each kind
  tests/test_games_native_large_rows.py    the switches, the kinds in the row check, and the second reader for --check
usage: python3 -I make_trial_tests.py COPY"""
import os, sys
out = sys.argv[1]
def edit(path, pairs):
    p = os.path.join(out, path); s = open(p).read()
    for a, b in pairs:
        assert s.count(a) == 1, (path, s.count(a), a[:90])
        s = s.replace(a, b)
    open(p, 'w').write(s)

edit('tests/test_game_memory_fit.c', [
("static const struct spec_entry spec[] = {\n", """#if defined(KUI_NATIVE_LARGE_FIT) && KUI_NATIVE_LARGE_FIT
static const struct spec_edit spec_expendable_jp[] = {{0x004266, 0x0089, 0x0084}, {0x034006, 0x0089, 0x0084}};
#endif
static const struct spec_entry spec[] = {
"""),
("""};
#define SPEC_COUNT""", """#if defined(KUI_NATIVE_LARGE_FIT) && KUI_NATIVE_LARGE_FIT
    /* docs/cdda-large-programs-study.md: words is the load check's size
     * literal, literal the request's. */
    {"T15003M   ", "V1.001", 'J', 4932582u, 0xd1f8f4f2u,
        "a8a0f37353f2f4e38eded816cff7bcc651aa70c3481fca3646029dfd42abbde2",
        spec_expendable_jp, 2, 0x004264, 0x00895440u, 0x00845440u, 0, 0, 0, 0x034004},
#endif
};
#define SPEC_COUNT"""),
("    } else if (real && e->literal && e->channel0) {\n", """    } else if (real && e->literal && e->channel0 == 0x00895440u) {
        /* Expendable (J): the world block, 9,000,000 -> 8,672,320 bytes, in
         * the request and in the load check; one byte in each. */
        uint32_t changed = 0;
        for (uint32_t at = 0; at < n; ++at) changed += x[at] != original[at];
        assert(changed == 2u && e->channel0 - e->channel1 == 327680u);
        assert(long_word(original + e->literal) == e->channel0 && long_word(x + e->literal) == e->channel1);
        assert(long_word(original + e->words) == e->channel0 && long_word(x + e->words) == e->channel1);
    } else if (real && e->literal && e->channel0) {
"""),
])

C = 'tests/test_games_native_large_rows.c'
edit(C, [
(""" *  - a module without bit 2, or a size with no row, never enters N1; a CRC or
 *    SHA-256 mismatch logs the line and gives the witness answer.
""", """ *  - docs/cdda-large-programs-study.md: a row of the direct tail holds the
 *    record of the file less its six bytes, a row of the exit rules the
 *    READY launch's own record; each needs its own published word;
 *  - a module without a row's word, or a size with no row, never enters N1; a
 *    CRC or SHA-256 mismatch logs the line and gives the witness answer.
"""),
("""#error "build with KUI_NATIVE_LARGE_ROWS=1 and KUI_NATIVE_SG2=1"
#endif
""", """#error "build with KUI_NATIVE_LARGE_ROWS=1 and KUI_NATIVE_SG2=1"
#endif
#if !defined(KUI_NATIVE_LARGE_FIT) || !KUI_NATIVE_LARGE_FIT || !KUI_NATIVE_DIRECT_TAIL_ALLOWED
#error "build with KUI_NATIVE_LARGE_FIT=1 and KUI_NATIVE_DIRECT_TAIL_ALLOWED=1"
#endif
"""),
("static const struct {const char *product;uint32_t bytes,crc;uint8_t sha256[32];} study[]={\n",
 "static const struct {const char *product;uint32_t bytes,crc;uint8_t sha256[32];uint32_t kind,pool,pool_bytes;} study[]={\n"),
("0xb3,0x92,0xe6,0xb4,0x7d,0xad,0x1e,0x08,0x8c,0x18,0xbb,0x5f}},\n",
 "0xb3,0x92,0xe6,0xb4,0x7d,0xad,0x1e,0x08,0x8c,0x18,0xbb,0x5f},NATIVE_LARGE_M,0u,0u},\n"),
("0x84,0x34,0x2c,0x58,0x7c,0x0d,0x4d,0x5a,0x63,0x4d,0x60,0x37}},\n",
 "0x84,0x34,0x2c,0x58,0x7c,0x0d,0x4d,0x5a,0x63,0x4d,0x60,0x37},NATIVE_LARGE_M,0u,0u},\n"),
("0x46,0xdf,0x8c,0x35,0x16,0xa1,0xe4,0xa9,0xdc,0x9d,0x49,0x3d}},\n",
 """0x46,0xdf,0x8c,0x35,0x16,0xa1,0xe4,0xa9,0xdc,0x9d,0x49,0x3d},NATIVE_LARGE_M,0u,0u},
    /* docs/cdda-large-programs-study.md: Incoming (E) and (US), L.O.L. (J). */
    {"T40701D-50",11448614u,0x03bab3efu,
        {0xb9,0x49,0x31,0x03,0x27,0x36,0xd7,0xc2,0x80,0xbc,0xb1,0x5a,0x97,0xd0,0xc0,0xa8,
         0x25,0xe6,0x4a,0x5a,0xed,0x9f,0x58,0x85,0x9a,0x86,0xd3,0x0b,0xa1,0x08,0xab,0xfe},NATIVE_LARGE_TAIL,
         0x8cafb120u,5263072u},
    {"T12503N",11454022u,0x2bdd1f10u,
        {0xfe,0xc4,0xd0,0x4c,0x30,0x06,0x64,0xf0,0xab,0x4d,0x2e,0x19,0x32,0xaf,0x12,0x6e,
         0x32,0xda,0xa3,0x9e,0xab,0xc0,0x7d,0xa0,0x0d,0x7f,0x01,0x5c,0xa1,0xe0,0xfe,0x93},NATIVE_LARGE_TAIL,
         0x8cafc640u,5257664u},
    {"T2106M",5502328u,0xb71e6d11u,
        {0x2e,0x85,0x86,0xea,0x3d,0x5a,0x97,0xba,0x91,0x57,0xd4,0x10,0x4c,0x94,0x3a,0x25,
         0xa4,0x2c,0xab,0x41,0xa8,0x57,0x44,0x07,0x43,0x65,0xb5,0x83,0x74,0xd6,0x64,0x5d},NATIVE_LARGE_RULES,
         0x8c54f580u,2296448u},
"""),
("    CHECK(ROWS==3u && ", "    CHECK(ROWS==sizeof(study)/sizeof(study[0]) && "),
("""        CHECK(row->bytes==study[i].bytes && row->crc==study[i].crc && !memcmp(row->sha256,study[i].sha256,32u));
        const struct kui_game_vga_profile *fit=fit_row(row->bytes,row->crc);
        CHECK(fit && !strcmp(fit->product,study[i].product) && fit->count==6u);
        CHECK(r.driver.image_bytes==row->bytes && r.driver.load_address==KUI_RETAIL_EXEC_ADDRESS &&
              !memcmp(r.driver.image_sha256,row->sha256,32u));
""", """        CHECK(row->bytes==study[i].bytes && row->crc==study[i].crc && !memcmp(row->sha256,study[i].sha256,32u));
        CHECK(row->kind==study[i].kind);
        const struct kui_game_vga_profile *fit=fit_row(row->bytes,row->crc);
        const struct kui_native_direct_tail *tail=kui_native_direct_tail_image(row->bytes,row->sha256);
        CHECK((row->kind==NATIVE_LARGE_M)==(fit!=NULL) && (row->kind==NATIVE_LARGE_TAIL)==(tail!=NULL));
        if(tail)CHECK(kui_native_direct_tail_record(tail,&r));
        else CHECK(r.driver.image_bytes==row->bytes && r.driver.load_address==KUI_RETAIL_EXEC_ADDRESS &&
              !memcmp(r.driver.image_sha256,row->sha256,32u));
        if(fit) {
        CHECK(!strcmp(fit->product,study[i].product) && fit->count==6u);
"""),
("""        CHECK(r.call.entry_begin==w+32u && r.call.entry_bytes==UINT32_C(0x8d000000)-w-32u);
""", """        CHECK(r.call.entry_begin==w+32u && r.call.entry_bytes==UINT32_C(0x8d000000)-w-32u);
        } else CHECK(r.call.entry_begin==study[i].pool && r.call.entry_bytes==study[i].pool_bytes);
"""),
('digest %02x%02x%02x%02x...\\n",i,fit->product,\n', 'digest %02x%02x%02x%02x...\\n",i,study[i].product,\n'),
("""/* One launch of a program the launcher cannot hold (as large_launch), with
 * the extension word's bits (none: no word). */
static enum native_cache_result rows_launch(const uint8_t *boot,size_t bytes,bool word,uint32_t bits,
""", """/* One launch of a program the launcher cannot hold (as large_launch), with
 * the exit-rule word's bits (0: no word) and the extension word's (none: no
 * word). */
static enum native_cache_result rows_launch(const uint8_t *boot,size_t bytes,uint32_t rules,bool word,uint32_t bits,
"""),
("    rule_module(boot,bytes,false,0u);\n    if(word) {", "    rule_module(boot,bytes,rules!=0u,rules);\n    if(word) {"),
("static void entry_tests(void) {\n    const struct native_large_row *row=&native_large_rows[0];\n", """static void entry_tests(const struct native_large_row *row) {
    /* What the three readers publish that this check asks for: the everyday
     * CD music reader, one with the direct tail, and M. */
    const uint32_t cd=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_RULE_FIRST),tail=cd|(uint32_t)KUI_NATIVE_DIRECT_TAIL_BIT;
    test_kui_exit_rule_bits=cd;
    const bool m=row->kind==NATIVE_LARGE_M,t=row->kind==NATIVE_LARGE_TAIL,r=row->kind==NATIVE_LARGE_RULES;
"""),
("""    /* The row's size, another CRC: bit 2 logs the line and gives the
     * witness answer; no word, or a word without bit 2, never enters N1. */
    const struct {bool word;uint32_t bits;bool entered;} modules[]={
        {true,KUI_NATIVE_LARGE_ROWS_BIT,true},{true,KUI_NATIVE_LARGE_ROWS_BIT|KUI_NATIVE_AIRFORCE_BIT,true},
        {false,0u,false},{true,KUI_NATIVE_AIRFORCE_BIT,false},{true,0u,false}};
    for(unsigned k=0;k<sizeof(modules)/sizeof(modules[0]);k++) {
        CHECK(rows_launch(boot,row->bytes,modules[k].word,modules[k].bits,&proof)==NATIVE_CACHE_UNSUPPORTED);
""", """    /* The row's size, another CRC: a reader the row is for logs the line
     * and gives the witness answer; any other never enters N1. The third
     * module is the ordinary Background New reader: it publishes nothing. */
    const struct {uint32_t rules;bool word;uint32_t bits;bool entered;} modules[]={
        {0u,true,KUI_NATIVE_LARGE_ROWS_BIT,m},{0u,true,KUI_NATIVE_LARGE_ROWS_BIT|KUI_NATIVE_AIRFORCE_BIT,m},
        {0u,false,0u,false},{0u,true,KUI_NATIVE_AIRFORCE_BIT,false},{0u,true,0u,false},
        {cd,true,KUI_NATIVE_LARGE_ROWS_BIT,m || r},{cd,false,0u,r},{tail,false,0u,t || r},
        {(uint32_t)KUI_NATIVE_DIRECT_TAIL_BIT,false,0u,false}};
    for(unsigned k=0;k<sizeof(modules)/sizeof(modules[0]);k++) {
        CHECK(rows_launch(boot,row->bytes,modules[k].rules,modules[k].word,modules[k].bits,&proof)==NATIVE_CACHE_UNSUPPORTED);
"""),
("""    /* A size with no row: never entered. */
    CHECK(rows_launch(boot,row->bytes+2u,true,""", """    /* K-UI without the data-word proof: only M's rows are left. */
    test_kui_data_word_proof=false;
    CHECK(rows_launch(boot,row->bytes,tail,true,KUI_NATIVE_LARGE_ROWS_BIT,&proof)==NATIVE_CACHE_UNSUPPORTED && logged(line)==m);
    test_kui_data_word_proof=true;
    /* A size with no row: never entered. */
    CHECK(rows_launch(boot,row->bytes+2u,tail,true,"""),
])
s = open(os.path.join(out, C)).read()
a = "    CHECK(rows_launch(boot,row->bytes,true,KUI_NATIVE_LARGE_ROWS_BIT,&proof)=="
assert s.count(a) == 2
s = s.replace(a, "    CHECK(rows_launch(boot,row->bytes,tail,true,KUI_NATIVE_LARGE_ROWS_BIT,&proof)==")
for a, b in [
("""        struct kui_vmu_native_resolution out;
        CHECK(kui_vmu_native_resolution_cache_replay(boot,(size_t)n,""", """        struct kui_vmu_native_resolution out;
        if(row->kind==NATIVE_LARGE_TAIL)n-=KUI_DIRECT_TAIL_BYTES; /* the stage replays it on the file less six bytes */
        CHECK(kui_vmu_native_resolution_cache_replay(boot,(size_t)n,"""),
("""        memcpy(edited,boot,(size_t)n);
        CHECK(kui_game_memory_fit_apply(""", """        memcpy(edited,boot,(size_t)n);
        if(row->kind!=NATIVE_LARGE_M) {
            edited[n/2]^=1u;
            CHECK(!kui_vmu_native_resolution_cache_replay(edited,(size_t)n,KUI_RETAIL_EXEC_ADDRESS,row->wire,
                sizeof(row->wire),row->digest,&out));
            printf("%s: size, CRC and SHA-256 match; the record replays on it, not on a copy with one bit changed\\n",paths[a]);
            ++matched;free(boot);free(edited);continue;
        }
        CHECK(kui_game_memory_fit_apply("""),
("    row_tests();entry_tests();program_tests(argc-1,argv+1);\n", """    row_tests();
    /* One row of each kind. */
    uint32_t seen=0u;
    for(unsigned i=0;i<ROWS;i++)
        if(!(seen&(1u<<native_large_rows[i].kind))) {seen|=1u<<native_large_rows[i].kind;entry_tests(&native_large_rows[i]);}
    CHECK(seen==7u);
    program_tests(argc-1,argv+1);
"""),
('    printf("N1 entry: bit 2 and the size only; a CRC or SHA-256 mismatch gives the witness answer\\n");\n',
 '    printf("N1 entry, kind %u: its own reader and the size only; a CRC or SHA-256 mismatch gives the witness answer\\n",\n'
 '        (unsigned)row->kind);\n'),
]:
    assert s.count(a) == 1, (s.count(a), a[:80]); s = s.replace(a, b)
open(os.path.join(out, C), 'w').write(s)

edit('tests/test_games_native_large_rows.py', [
('           "-DKUI_NATIVE_GMCACHE_LIST=1").split()\n',
 '           "-DKUI_NATIVE_GMCACHE_LIST=1 "\n'
 '           "-DKUI_NATIVE_DIRECT_TAIL=1 -DKUI_NATIVE_DIRECT_TAIL_ALLOWED=1 -DKUI_NATIVE_LARGE_FIT=1").split()\n'),
('    for m in re.finditer(r"\\{(\\d+)u,0x([0-9a-f]{8})u,\\s*\\{([^}]*)\\}", rows_text):\n        sha = hexes(m.group(3))\n        assert len(sha) == 32\n',
 '    for m in re.finditer(r"\\{(\\d+)u,0x([0-9a-f]{8})u,(NATIVE_LARGE_\\w+),\\s*\\{([^}]*)\\}", rows_text):\n        sha = hexes(m.group(4))\n        assert len(sha) == 32\n        if m.group(3) != "NATIVE_LARGE_M":\n            continue\n'),
('    p.add_argument("--module")\n', '    p.add_argument("--module")\n    p.add_argument("--tail-module", help="the reader with the direct tail, for its rows")\n'),
('    if a.makelog and not (a.module and a.programs):\n        sys.exit("--makelog needs --module and the programs")\n',
 '    if a.makelog and not (a.module and a.tail_module and a.programs):\n        sys.exit("--makelog needs --module, --tail-module and the programs")\n'),
('"--check", a.makelog, a.module] + a.programs,', '"--check", a.makelog, a.module, a.tail_module] + a.programs,'),
])
print('trial tests ready')
