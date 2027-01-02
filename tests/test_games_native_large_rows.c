/* SPDX-License-Identifier: GPL-3.0-only */
/* N1 (docs/cdda-sg2-plasma-study.md 7.3): the reviewed rows of programs K-UI
 * reads in pieces, and K-UI's launch check with them (the fixture
 * tests/test_games_native_cache.c, built with KUI_NATIVE_LARGE_ROWS).
 * Without programs:
 *  - each row decodes at the current detector epoch, its digest matches, its
 *    size, CRC, SHA-256 and kind are the study's; the record's image is that
 *    program's; it passes the pool rules with the standard lease; sizes are
 *    distinct;
 *  - docs/cdda-large-programs-study.md 6.3: a row of kind TAIL holds the
 *    record of the file less its six bytes, one of kind RULES the launch
 *    check's own; docs/cdda-mk-gold-study.md: one of kind ARENA the place of
 *    its reader, whose lease is exactly that place;
 *  - for a row of kind M whose pool the memory-fit row's padding pair raises:
 *    the pool is the start-up arithmetic from the new list word W;
 *  - a module without what the row's kind asks for, or a size with no row,
 *    never enters N1; a CRC or SHA-256 mismatch logs the line and gives the
 *    witness answer;
 *  - each row's program, held whole and read in pieces, gives READY and the
 *    row's own record in the reader (docs/cdda-stunt-gp-study.md 6.3); held
 *    whole with another CRC, another SHA-256, a reader the row is not for, or
 *    Virtual VMU On, the record is not used. (The program is made up: its
 *    CRC-32 is forced, and the test answers for its SHA-256.)
 * With program paths (read in place): each program with a row has its size,
 * CRC and SHA-256, the row's record replays on it (the stage's call) and not
 * on the edited copy. Steps 2 and 3 (the two discoveries) are
 * tools/native_large_rows.sh --check, run by test_games_native_large_rows.py.
 * usage: test-games-native-large-rows [PROGRAM...] */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "test_games_native_cache.c"
#include "kui/game_memory_fit.h"
#if !defined(KUI_NATIVE_LARGE_ROWS) || !KUI_NATIVE_LARGE_ROWS || !defined(KUI_NATIVE_SG2) || !KUI_NATIVE_SG2
#error "build with KUI_NATIVE_LARGE_ROWS=1 and KUI_NATIVE_SG2=1"
#endif
#if !defined(KUI_NATIVE_PLASMA_E) || !KUI_NATIVE_PLASMA_E
#error "build with KUI_NATIVE_PLASMA_E=1"
#endif
#if !defined(KUI_NATIVE_STUNT_GP) || !KUI_NATIVE_STUNT_GP
#error "build with KUI_NATIVE_STUNT_GP=1"
#endif
#if !defined(KUI_NATIVE_LARGE_FIT) || !KUI_NATIVE_LARGE_FIT || !KUI_NATIVE_DIRECT_TAIL_ALLOWED
#error "build with KUI_NATIVE_LARGE_FIT=1 and KUI_NATIVE_DIRECT_TAIL_ALLOWED=1"
#endif
enum {ROWS=sizeof(native_large_rows)/sizeof(native_large_rows[0])};
/* The study's programs (docs/cdda-sg2-plasma-study.md 1.1 and 7.4), then
 * Plasma Sword (E) (docs/cdda-nine-mb-programs-study.md 7.2),
 * Stunt GP (docs/cdda-stunt-gp-study.md 4), Incoming (E, US) and L.O.L.
 * (docs/cdda-large-programs-study.md 6.3) and Mortal Kombat Gold (US, two
 * versions, and Europe; docs/cdda-mk-gold-study.md). A new row is one more entry. */
static const struct {const char *product;uint32_t bytes,crc;uint8_t sha256[32];uint32_t kind,pool,pool_bytes;} study[]={
    {"6107181",9513816u,0x780dcabau,
        {0x21,0xd8,0x07,0x72,0x19,0x9f,0x15,0x9d,0x2f,0xfe,0x5d,0x75,0x89,0x09,0x1f,0xb9,
         0x1e,0xad,0x3c,0xd5,0xb3,0x92,0xe6,0xb4,0x7d,0xad,0x1e,0x08,0x8c,0x18,0xbb,0x5f},NATIVE_LARGE_M,
         0x8c922b60u,7197856u},
    {"T1204M",9514072u,0x3235bbf6u,
        {0x7b,0x33,0xbd,0xd5,0xa6,0x6a,0x91,0x9d,0x8b,0x92,0x59,0x4d,0xca,0x8a,0x28,0xa3,
         0xd5,0xb5,0xc4,0x84,0x84,0x34,0x2c,0x58,0x7c,0x0d,0x4d,0x5a,0x63,0x4d,0x60,0x37},NATIVE_LARGE_M,
         0x8c922c60u,7197600u},
    {"T1207N",9514104u,0x0b9bd71cu,
        {0x92,0x56,0x24,0x72,0x0f,0xa1,0x82,0x5f,0x9b,0x10,0x7c,0xbe,0x86,0x0e,0x16,0x8a,
         0xe3,0x91,0xf7,0x80,0x46,0xdf,0x8c,0x35,0x16,0xa1,0xe4,0xa9,0xdc,0x9d,0x49,0x3d},NATIVE_LARGE_M,
         0x8c922c80u,7197568u},
    {"T7005D  50",9518936u,0xf28415d1u,
        {0xec,0xe7,0xc3,0x53,0x2e,0x3e,0x8b,0xf7,0x53,0xbb,0x87,0x0e,0x1b,0x17,0xec,0x97,
         0xc3,0x0c,0x5c,0x64,0x78,0x32,0xcb,0x94,0xcc,0x44,0x11,0xf4,0xdd,0xfb,0xde,0x11},NATIVE_LARGE_M,
         0x8c923f60u,7192736u},
    {"T22904D 50",2290668u,0x350c57b6u,
        {0x41,0xde,0x18,0xab,0x9d,0x08,0x4b,0x65,0xda,0x71,0x4b,0x2e,0x10,0x92,0xfc,0x39,
         0xf4,0x46,0x92,0x5f,0x87,0x8a,0x58,0xfb,0xe2,0x51,0xd8,0xa3,0x8c,0x85,0x5d,0xfc},NATIVE_LARGE_M,
         0x8c245440u,14396352u},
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
    {"T-9701N",6326337u,0x8ffa4f89u,
        {0x05,0x18,0x52,0x48,0x20,0xd8,0xa2,0x4d,0x69,0x78,0xb4,0x94,0xcf,0x71,0xa3,0x19,
         0x63,0x5b,0xbe,0x6f,0x8a,0xd2,0xc8,0x94,0x1c,0xf8,0x5b,0xfa,0x41,0xd1,0xe3,0x7a},NATIVE_LARGE_ARENA,
         0x8cdb9000u,290816u},
    {"T-9701N",6290273u,0x556a02efu,
        {0xe2,0x42,0x1e,0xa4,0xc5,0x02,0xa5,0x93,0x80,0xe0,0xff,0x7b,0x93,0x35,0xaa,0x84,
         0x87,0x81,0x61,0x06,0x14,0x71,0xd8,0x50,0x5b,0x0c,0x81,0xed,0x36,0x2a,0x99,0x8c},NATIVE_LARGE_ARENA,
         0x8cdb9000u,290816u},
    {"T9701D",6327873u,0x5e5e3c93u,
        {0x7a,0x7d,0x07,0xf5,0x6d,0xd5,0xd7,0xa5,0x6e,0xc6,0x0a,0x8f,0x37,0x01,0x68,0xb3,
         0x3e,0xef,0xda,0x74,0xbf,0xfd,0xcc,0x17,0x3f,0x38,0xf2,0x7a,0x97,0xfb,0x34,0x4e},NATIVE_LARGE_ARENA,
         0x8cdb9000u,290816u},
    {"T9709N",11634177u,0xd2146285u,
        {0x00,0xd5,0x48,0x03,0xd7,0x8b,0x18,0xe4,0xd5,0x1b,0x80,0xa0,0x0e,0x25,0xd8,0xcc,
         0x50,0x6d,0xeb,0x80,0x2f,0x2d,0x7b,0x7b,0xe5,0xfd,0xb5,0x88,0x9a,0x8b,0xea,0x3f},NATIVE_LARGE_ARENA,
         0x8cb48600u,290816u},
    {"T9713D",11683073u,0xcc072ddfu,
        {0xd9,0xe0,0x62,0x0c,0x55,0x16,0x6d,0x75,0xe1,0x23,0xab,0x02,0x94,0x78,0x18,0xcc,
         0x2d,0xeb,0x9d,0x0b,0x1c,0x9e,0x95,0xf0,0x52,0x3a,0xfd,0xac,0x90,0x88,0xf7,0x83},NATIVE_LARGE_ARENA,
         0x8cb54500u,290816u},
};
static const struct kui_game_vga_profile *fit_row(uint32_t bytes,uint32_t crc) {
    const struct kui_game_vga_profile *found=NULL;
    for(size_t i=0;i<KUI_GAME_MEMORY_FIT_COUNT;i++)
        if(kui_game_memory_fit_profiles[i].bytes==bytes && kui_game_memory_fit_profiles[i].crc==crc) {
            CHECK(!found);found=&kui_game_memory_fit_profiles[i];
        }
    return found;
}
static void row_tests(void) {
    CHECK(ROWS==sizeof(study)/sizeof(study[0]) && KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH==8u);
    for(unsigned i=0;i<ROWS;i++) {
        const struct native_large_row *row=&native_large_rows[i];
        uint8_t d[32];struct kui_vmu_native_resolution r;
        CHECK(get32(row->wire+16u)==KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH);
        CHECK(kui_vmu_native_resolution_cache_record_digest(row->wire,sizeof(row->wire),d) &&
              !memcmp(d,row->digest,32u));
        CHECK(kui_vmu_native_resolution_cache_inspect_config(row->wire,sizeof(row->wire),&r));
        /* The study's program, in its order. */
        CHECK(row->bytes==study[i].bytes && row->crc==study[i].crc && !memcmp(row->sha256,study[i].sha256,32u));
        CHECK(row->kind==study[i].kind);
        const struct kui_native_direct_tail *tail=kui_native_direct_tail_image(row->bytes,row->sha256);
        CHECK((row->kind==NATIVE_LARGE_TAIL)==(tail!=NULL));
        if(tail)CHECK(kui_native_direct_tail_record(tail,&r));
        else CHECK(r.driver.image_bytes==row->bytes && r.driver.load_address==KUI_RETAIL_EXEC_ADDRESS &&
              !memcmp(r.driver.image_sha256,row->sha256,32u));
        CHECK(r.call.entry_begin==study[i].pool && r.call.entry_bytes==study[i].pool_bytes);
        /* A reader raises the pool of a program of kind M, and of no other. */
        const struct kui_game_vga_profile *fit=fit_row(row->bytes,row->crc);
        CHECK(row->kind==NATIVE_LARGE_ARENA || (row->kind==NATIVE_LARGE_M)==(fit!=NULL));
        if(row->kind==NATIVE_LARGE_M) {
            /* W: the memory-fit row's new list word, edits 2 and 3; the pool
             * the start-up computes from it, to the end of main RAM. */
            CHECK(!strcmp(fit->product,study[i].product) && fit->count==6u &&
                  fit->edits[3].offset==fit->edits[2].offset+2u);
            const uint32_t w=(uint32_t)fit->edits[3].replacement<<16|fit->edits[2].replacement;
            CHECK(r.call.entry_begin==w+32u && r.call.entry_bytes==UINT32_C(0x8d000000)-w-32u);
        }
        /* The pool rules with the standard lease, and an initializer. */
        const uint32_t lease=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES;
        CHECK(!kui_vmu_native_pool_overlaps_program(&r) && !native_cache_pool_small(lease,&r) &&
              !kui_vmu_native_pool_meets_stage(lease,&r));
        CHECK((r.heap.family==KUI_VMU_NATIVE_HEAP_ARENA)==(row->kind==NATIVE_LARGE_ARENA) && r.heap.initializer_slot);
        if(row->kind==NATIVE_LARGE_ARENA)CHECK(r.call.entry_bytes==lease);
        for(unsigned k=0;k<i;k++)CHECK(native_large_rows[k].bytes!=row->bytes);
        printf("row %u: %s %u bytes, CRC %08X, pool %08X+%u, digest %02x%02x%02x%02x...\n",i,study[i].product,
            (unsigned)row->bytes,(unsigned)row->crc,(unsigned)r.call.entry_begin,(unsigned)r.call.entry_bytes,
            row->digest[0],row->digest[1],row->digest[2],row->digest[3]);
    }
}
/* The last four bytes of a buffer, set so that its CRC-32 is crc. */
static void force_crc(uint8_t *p,size_t n,uint32_t crc) {
    static uint32_t table[256];
    for(unsigned i=0;i<256u;i++) {
        uint32_t v=i;for(unsigned b=0;b<8u;b++)v=(v>>1)^(UINT32_C(0xedb88320)&(0u-(v&1u)));table[i]=v;
    }
    uint32_t r=~crc;uint8_t index[4];
    for(int k=3;k>=0;k--) {
        unsigned i=0;while((table[i]>>24)!=(r>>24))++i;
        index[k]=(uint8_t)i;r=(r^table[i])<<8;
    }
    uint32_t state=~kui_crc32(0u,p,n-4u);
    for(unsigned k=0;k<4u;k++) {
        p[n-4u+k]=(uint8_t)((state^index[k])&0xffu);state=(state>>8)^table[index[k]];
    }
    CHECK(kui_crc32(0u,p,n)==crc);
}
static void extension_word(uint32_t bits) {
    const uint8_t entry[16]={'K','U','I','X','R','L','0','2',1,0,0,0,
        (uint8_t)bits,(uint8_t)(bits>>8),(uint8_t)(bits>>16),(uint8_t)(bits>>24)};
    memcpy(module+KUI_NATIVE_EXTENSION_OFFSET,entry,sizeof(entry));
    memcpy(before,module,sizeof(module));package.info.crc32=kui_crc32(0,module,sizeof(module));
}
/* One launch of a program the launcher cannot hold (as large_launch), with
 * the exit-rule word's bits (0: no word) and the extension word's (none: no
 * word). */
static enum native_cache_result rows_launch(const uint8_t *boot,size_t bytes,uint32_t rules,bool word,uint32_t bits,
    struct native_cache_source_proof *proof) {
    /* A combined module with its seed off the word's place (rule_module). */
    rule_module(boot,bytes,rules!=0u,rules);
    if(word)extension_word(bits);
    io.allocation_at=1u;log_used=0u;log_text[0]=0;
    bool standalone=true;*proof=(struct native_cache_source_proof){0};
    enum native_cache_result result=native_cache_prepare(&game,&map,true,KUI_RETAIL_READER_ASYNC,false,
        &package,"/Games/Large",false,logger,cancelled,proof,&standalone);
    CHECK(!standalone && !memcmp(module,before,sizeof(module)) && io.opens==io.closed);
    CHECK(!io.writes && !io.renames && !io.builds && !io.replays && !io.extent_calls && !io.source_sha_calls);
    return result;
}
/* Which readers a row's kind takes: the exit rules a CD music reader
 * publishes, with the direct tail's bit, and the extension word's bit 2; for
 * an arena the exit rules on round B1's route. */
static bool takes(uint32_t kind,uint32_t rules,bool word,uint32_t bits) {
    const bool cd=(rules&~(uint32_t)KUI_NATIVE_DIRECT_TAIL_BIT)!=0u;
    if(kind==NATIVE_LARGE_ARENA)return cd && native_cache_b1_route;
    return kind==NATIVE_LARGE_RULES?cd:kind==NATIVE_LARGE_TAIL?cd && (rules&(uint32_t)KUI_NATIVE_DIRECT_TAIL_BIT):
        word && (bits&KUI_NATIVE_LARGE_ROWS_BIT);
}
/* The six modules that differ in what a kind asks for: none (the ordinary
 * Background New reader publishes nothing), the everyday CD music reader, one
 * with the direct tail, M alone, and the two CD music readers with bit 2. */
static void kind_tests(void) {
    const uint32_t cd=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_RULE_FIRST),tail=cd|(uint32_t)KUI_NATIVE_DIRECT_TAIL_BIT;
    const struct {uint32_t rules;bool word;uint32_t bits;} modules[]={{0u,false,0u},{cd,false,0u},{tail,false,0u},
        {0u,true,KUI_NATIVE_LARGE_ROWS_BIT},{cd,true,KUI_NATIVE_LARGE_ROWS_BIT},{tail,true,KUI_NATIVE_LARGE_ROWS_BIT},
        {tail,true,KUI_NATIVE_AIRFORCE_BIT},{(uint32_t)KUI_NATIVE_DIRECT_TAIL_BIT,false,0u}};
    static const uint8_t none[4]={0};
    test_kui_exit_rule_bits=cd;
    for(unsigned k=0;k<2u*sizeof(modules)/sizeof(modules[0]);k++) {
        native_cache_b1_route=k&1u;
        rule_module(none,sizeof(none),modules[k/2u].rules!=0u,modules[k/2u].rules);
        if(modules[k/2u].word)extension_word(modules[k/2u].bits);
        for(unsigned i=0;i<ROWS;i++) {
            const struct native_large_row *row=&native_large_rows[i];
            const bool want=takes(row->kind,modules[k/2u].rules,modules[k/2u].word,modules[k/2u].bits);
            CHECK(native_large_row_find(&package,true,row->bytes)==(want?row:NULL));
            CHECK(!native_large_row_find(&package,false,row->bytes) && !native_large_row_find(&package,true,row->bytes+2u));
            /* K-UI without the data-word proof: only M's rows are left. */
            test_kui_data_word_proof=false;
            CHECK(native_large_row_find(&package,true,row->bytes)==(want && row->kind==NATIVE_LARGE_M?row:NULL));
            test_kui_data_word_proof=true;
        }
    }
    native_cache_b1_route=false;
    printf("N1 rows: each kind only for its own readers\n");
}
static void entry_tests(const struct native_large_row *row) {
    native_cache_b1_route=row->kind==NATIVE_LARGE_ARENA;
    const uint32_t cd=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_RULE_FIRST),tail=cd|(uint32_t)KUI_NATIVE_DIRECT_TAIL_BIT;
    test_kui_exit_rule_bits=cd;
    uint8_t *boot=malloc(row->bytes+2u);CHECK(boot);
    for(size_t i=0;i<row->bytes+2u;i++)boot[i]=(uint8_t)(i*37u+(i>>9)+5u);
    CHECK(!witness_anywhere(boot,row->bytes+2u));
    char line[96];
    snprintf(line,sizeof(line),"Native reader: this %u-byte program is not the reviewed one",(unsigned)row->bytes);
    struct native_cache_source_proof proof;
    /* The row's size, another CRC: a reader the row is for logs the line
     * and gives the witness answer; any other never enters N1. */
    const struct {uint32_t rules;bool word;uint32_t bits;} modules[]={
        {0u,true,KUI_NATIVE_LARGE_ROWS_BIT},{0u,true,KUI_NATIVE_LARGE_ROWS_BIT|KUI_NATIVE_AIRFORCE_BIT},
        {0u,false,0u},{0u,true,KUI_NATIVE_AIRFORCE_BIT},{0u,true,0u},{cd,true,KUI_NATIVE_LARGE_ROWS_BIT},
        {cd,false,0u},{tail,false,0u}};
    for(unsigned k=0;k<sizeof(modules)/sizeof(modules[0]);k++) {
        CHECK(rows_launch(boot,row->bytes,modules[k].rules,modules[k].word,modules[k].bits,&proof)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(proof.crc_known && !proof.complete && proof.crc32==kui_crc32(0u,boot,row->bytes));
        CHECK(io.reads==(row->bytes+16u*2048u-1u)/(16u*2048u));
        CHECK(logged(line)==takes(row->kind,modules[k].rules,modules[k].word,modules[k].bits));
        CHECK(!strstr(log_text,"reviewed record"));
    }
    /* A size with no row: never entered. */
    CHECK(rows_launch(boot,row->bytes+2u,tail,true,KUI_NATIVE_LARGE_ROWS_BIT,&proof)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(proof.crc_known && !proof.complete && !strstr(log_text,"reviewed"));
    /* The row's size and CRC, another SHA-256: the line, the witness answer. */
    force_crc(boot,row->bytes,row->crc);
    CHECK(rows_launch(boot,row->bytes,tail,true,KUI_NATIVE_LARGE_ROWS_BIT,&proof)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(proof.crc_known && !proof.complete && proof.crc32==row->crc && logged(line));
    /* And with the Maple witness in it: the witness answer is UNCHECKED. */
    witness_plant(boot,0x53cu);force_crc(boot,row->bytes,row->crc);
    CHECK(rows_launch(boot,row->bytes,tail,true,KUI_NATIVE_LARGE_ROWS_BIT,&proof)==NATIVE_CACHE_UNCHECKED);
    CHECK(proof.crc32==row->crc && !proof.complete && logged(line));
    free(boot);native_cache_b1_route=false;
    printf("N1 entry, kind %u: its own readers and the size only; a CRC or SHA-256 mismatch gives the witness answer\n",
        (unsigned)row->kind);
}
/* The SHA-256 of a made-up program, answered for one that has the row's. */
static const struct native_large_row *sha_for;
void __real_kui_sha256_digest(const struct kui_sha256 *,uint8_t [32]);
void __wrap_kui_sha256_digest(const struct kui_sha256 *sha,uint8_t out[32]) {
    if(sha_for && sha->bytes==sha_for->bytes)memcpy(out,sha_for->sha256,32u);
    else __real_kui_sha256_digest(sha,out);
}
/* The other lease a combined reader can have, in the reader's descriptor. */
static bool lease_change;
static void other_lease(void) {
    const uint32_t v=KUI_NATIVE_DUAL_GENERAL_LEASE_BYTES;
    const uint8_t b[4]={(uint8_t)v,(uint8_t)(v>>8),(uint8_t)(v>>16),(uint8_t)(v>>24)};
    memcpy(module+3072u+24u,b,4u);
    memcpy(before,module,sizeof(module));package.info.crc32=kui_crc32(0,module,sizeof(module));
}
/* One launch with a reader the size of the real ones' word, held whole or
 * (no room for the program) read in pieces. */
static enum native_cache_result held_launch(const uint8_t *boot,size_t bytes,uint32_t rules,bool word,bool whole,bool vmu_on,
    struct native_cache_source_proof *proof) {
    rule_module(boot,bytes,rules!=0u,rules);
    if(word)extension_word(KUI_NATIVE_LARGE_ROWS_BIT);
    if(lease_change)other_lease();
    if(!whole)io.allocation_at=1u;
    log_used=0u;log_text[0]=0;
    bool standalone=false;*proof=(struct native_cache_source_proof){0};
    return native_cache_prepare(&game,&map,true,KUI_RETAIL_READER_ASYNC,false,&package,"/Games/Large",vmu_on,
        logger,cancelled,proof,&standalone);
}
static bool seeded_with(const struct native_large_row *row) {
    const uint8_t *wire=NULL,*pin=NULL;
    return kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin) &&
        !memcmp(wire,row->wire,sizeof(row->wire)) && !memcmp(pin,row->digest,32u);
}
static void held_tests(void) {
    /* A CD music reader with every rule bit, the direct tail and bit 2; the
     * row's own word taken away gives a reader the row is not for. */
    const uint32_t all=UINT32_C(0xfffc07ff)|(uint32_t)KUI_NATIVE_DIRECT_TAIL_BIT;
    test_kui_exit_rule_bits=UINT32_C(0x37ff);
    for(unsigned i=0;i<ROWS;i++) {
        const struct native_large_row *row=&native_large_rows[i];
        const bool arena=row->kind==NATIVE_LARGE_ARENA;
        native_cache_b1_route=arena;
        const uint32_t other=row->kind==NATIVE_LARGE_RULES || arena?0u:row->kind==NATIVE_LARGE_TAIL?
            all&~(uint32_t)KUI_NATIVE_DIRECT_TAIL_BIT:all;
        const bool other_word=row->kind!=NATIVE_LARGE_M;
        uint8_t *boot=malloc(row->bytes);CHECK(boot);
        for(size_t k=0;k<row->bytes;k++)boot[k]=(uint8_t)(k*37u+(k>>9)+5u);
        force_crc(boot,row->bytes,row->crc);
        struct native_cache_source_proof proof;
        sha_for=row;
        for(unsigned whole=0u;whole<2u;whole++) {
            CHECK(held_launch(boot,row->bytes,all,true,whole,false,&proof)==NATIVE_CACHE_READY);
            CHECK(seeded_with(row) && logged("Native VMU mapping: reviewed record; the stage checks the image"));
            CHECK(proof.complete && proof.crc32==row->crc && !memcmp(proof.sha256,row->sha256,32u));
            CHECK(held_launch(boot,row->bytes,other,other_word,whole,false,&proof)!=NATIVE_CACHE_READY);
            CHECK(!memcmp(module,before,sizeof(module)) && !strstr(log_text,"reviewed"));
            if(!arena)continue;
            /* Its own reader off the route, and one with another lease on it. */
            native_cache_b1_route=false;
            CHECK(held_launch(boot,row->bytes,all,true,whole,false,&proof)!=NATIVE_CACHE_READY);
            CHECK(!memcmp(module,before,sizeof(module)) && !strstr(log_text,"reviewed"));
            native_cache_b1_route=true;lease_change=true;
            CHECK(held_launch(boot,row->bytes,all,true,whole,false,&proof)==NATIVE_CACHE_UNSUPPORTED);
            CHECK(!memcmp(module,before,sizeof(module)) &&
                logged("Native reader: the reviewed record's place is not this reader's"));
            lease_change=false;
        }
        CHECK(held_launch(boot,row->bytes,all,true,true,true,&proof)!=NATIVE_CACHE_READY && !strstr(log_text,"reviewed"));
        sha_for=NULL;
        CHECK(held_launch(boot,row->bytes,all,true,true,false,&proof)!=NATIVE_CACHE_READY && !strstr(log_text,"reviewed"));
        sha_for=row;boot[row->bytes-1u]^=1u;
        CHECK(held_launch(boot,row->bytes,all,true,true,false,&proof)!=NATIVE_CACHE_READY && !strstr(log_text,"reviewed"));
        CHECK(!memcmp(module,before,sizeof(module)));
        sha_for=NULL;free(boot);native_cache_b1_route=false;
        printf("row %u: its program gives its record, held whole and in pieces; not with another CRC or SHA-256, "
            "another reader, or Virtual VMU On\n",i);
    }
}
static void program_tests(int count,char **paths) {
    unsigned matched=0u;
    for(int a=0;a<count;a++) {
        FILE *f=fopen(paths[a],"rb");CHECK(f);
        fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);
        uint8_t *boot=malloc((size_t)n),*edited=malloc((size_t)n);
        CHECK(boot && edited && fread(boot,1,(size_t)n,f)==(size_t)n);fclose(f);
        const struct native_large_row *row=NULL;
        for(unsigned i=0;i<ROWS;i++)if(native_large_rows[i].bytes==(uint32_t)n)row=&native_large_rows[i];
        if(!row) {printf("%s: no row\n",paths[a]);free(boot);free(edited);continue;}
        uint8_t sha[32];digest(boot,(size_t)n,sha);
        CHECK(kui_crc32(0u,boot,(size_t)n)==row->crc && !memcmp(sha,row->sha256,32u));
        struct kui_vmu_native_resolution out;
        if(row->kind==NATIVE_LARGE_TAIL)n-=KUI_DIRECT_TAIL_BYTES; /* the stage replays it on the file less six bytes */
        CHECK(kui_vmu_native_resolution_cache_replay(boot,(size_t)n,KUI_RETAIL_EXEC_ADDRESS,row->wire,
            sizeof(row->wire),row->digest,&out));
        uint8_t wire[1024];CHECK(kui_vmu_native_resolution_cache_encode(&out,wire,sizeof(wire)) &&
            !memcmp(wire,row->wire,sizeof(wire)));
        memcpy(edited,boot,(size_t)n);
        const struct kui_game_vga_profile *fit=fit_row(row->bytes,row->crc);
        if(fit)CHECK(kui_game_memory_fit_apply(fit,edited,(uint32_t)n,row->crc));
        else edited[n/2]^=1u;
        CHECK(!kui_vmu_native_resolution_cache_replay(edited,(size_t)n,KUI_RETAIL_EXEC_ADDRESS,row->wire,
            sizeof(row->wire),row->digest,&out));
        printf("%s: size, CRC and SHA-256 match; the record replays on it, not on the edited copy\n",paths[a]);
        ++matched;free(boot);free(edited);
    }
    if(count)printf("%u program(s) with a row\n",matched);
}
int main(int argc,char **argv) {
    row_tests();kind_tests();
    /* One row of each kind through the launch check. */
    uint32_t seen=0u;
    for(unsigned i=0;i<ROWS;i++)
        if(!(seen&(1u<<native_large_rows[i].kind))) {seen|=1u<<native_large_rows[i].kind;entry_tests(&native_large_rows[i]);}
    CHECK(seen==(1u<<NATIVE_LARGE_RULES|1u<<NATIVE_LARGE_M|1u<<NATIVE_LARGE_TAIL|1u<<NATIVE_LARGE_ARENA));
    held_tests();
    program_tests(argc-1,argv+1);
    printf("test_games_native_large_rows: pass\n");
    return 0;
}
