/* SPDX-License-Identifier: GPL-3.0-only */
/* N1's reviewed records (docs/cdda-sg2-plasma-study.md 7.3): for each program
 * too large for K-UI to hold whole on the console, two production discoveries
 * on the host, where it is held whole.
 *   A: K-UI's launch check (src/apps/games_native_cache.inc, through the
 *      fixture tests/test_games_native_cache.c) on the unedited program;
 *   B: the same on a copy with reader M's memory-fit row applied (the edits
 *      the stage makes at handoff). B must be READY with M's module.
 * A and B may differ only in the image's SHA-256 and the SDK call's pool
 * (entry_begin, entry_bytes); B's pool must be the start-up arithmetic from
 * the row's new list word W (W+32, 8D000000-W-32). The row's record is A with
 * B's pool. Its replay on the unedited program (the call the stage makes on
 * the copy it loads, before its handoff edits) must succeed and give it back.
 * Writes src/apps/games_native_large_rows.inc to stdout; the report to stderr.
 * A program with no memory-fit row is reported as "no row" and gets none.
 * Built by tools/native_large_rows.sh. Programs are read in place, never kept.
 * usage: native_large_rows MODULE.kui PROGRAM... */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "test_games_native_cache.c"
#include "kui/game_memory_fit.h"
#ifndef LARGE_ROWS_RULE_BITS
#error "LARGE_ROWS_RULE_BITS: K-UI's exit rule bits, from tools/native_large_rows.sh"
#endif
static uint8_t captured_wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
static struct kui_vmu_native_resolution captured;
static unsigned captures;
void large_rows_capture(const uint8_t *wire,const struct kui_vmu_native_resolution *record) {
    memcpy(captured_wire,wire,sizeof(captured_wire));captured=*record;++captures;
}
static uint8_t real_payload[1u<<20],real_before[1u<<20];static size_t real_bytes;
static uint32_t real_crc;static char real_build[13];
static const char *result_name(enum native_cache_result r) {
    static const char *names[]={"SKIPPED","READY","CANCELLED","POOL_OVERLAP","READER_TOO_OLD","POOL_SMALL",
        "UNSUPPORTED","UNCHECKED","POOL_STAGE"};
    return (unsigned)r<sizeof(names)/sizeof(names[0])?names[r]:"?";
}
static void fail(const char *what,const char *program) {
    fprintf(stderr,"STOP: %s: %s\n",program,what);exit(1);
}
/* One launch, as K-UI makes it with M's module: the real payload as
 * package->data, Virtual VMU Off, an empty card. Returns the result; the
 * record built just before the pool rules is in captured/captured_wire. */
static enum native_cache_result launch(const uint8_t *boot,size_t bytes,bool *seeded,uint8_t seed[1024]) {
    rule_module(boot,bytes,true,kui_native_exit_rules_published(real_before,real_bytes));
    io.authored_resolution=false;
    memcpy(real_payload,real_before,real_bytes);
    package=(struct kui_runtime_image){.data=real_payload,.info={.payload_bytes=(uint32_t)real_bytes}};
    package.info.crc32=real_crc;memcpy(package.info.build,real_build,13u);
    log_used=0u;log_text[0]=0;captures=0u;
    struct native_repeat_record *pending=NULL;bool standalone=false;struct native_cache_source_proof proof={0};
    enum native_cache_result r=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Rows",false,logger,cancelled,&proof,&standalone,&pending);
    free(pending);
    *seeded=false;
    const size_t slot=kui_vmu_native_cache_seed_find(real_payload,real_bytes);
    const uint8_t *wire=NULL,*pin=NULL;
    if(r==NATIVE_CACHE_READY && slot!=SIZE_MAX &&
       kui_vmu_native_cache_seed_read(real_payload+slot,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin)) {
        memcpy(seed,wire,1024u);*seeded=true;
    }
    return r;
}
static void hex32(const uint8_t *p,char out[65]) {for(unsigned i=0;i<32u;i++)sprintf(out+2*i,"%02x",p[i]);}
static void c_bytes(const uint8_t *p,size_t n,const char *indent) {
    for(size_t i=0;i<n;i++)printf("%s0x%02x%s",i%16u?"":indent,p[i],i+1u==n?"":(i%16u==15u?",\n":","));
}
int main(int argc,char **argv) {
    if(argc<3) {fprintf(stderr,"usage: native_large_rows MODULE.kui PROGRAM...\n");return 2;}
    FILE *f=fopen(argv[1],"rb");if(!f)return 2;
    static uint8_t m[1u<<20];size_t n=fread(m,1,sizeof(m),f);fclose(f);
    if(n<=64u)return 2;
    real_bytes=n-64u;memcpy(real_before,m+64,real_bytes);
    real_crc=(uint32_t)m[32]|(uint32_t)m[33]<<8|(uint32_t)m[34]<<16|(uint32_t)m[35]<<24;
    memcpy(real_build,m+40,12u);real_build[12]=0;
    if(kui_crc32(0,real_before,real_bytes)!=real_crc)fail("module payload CRC","module");
    if(!(kui_native_extensions_published(real_before,real_bytes,true)&KUI_NATIVE_LARGE_ROWS_BIT))
        fail("the module does not publish extension bit 2","module");
    test_kui_exit_rule_bits=LARGE_ROWS_RULE_BITS;test_kui_pd107_allowed=true;test_kui_pd107_ram_end_allowed=true;
    test_kui_data_word_proof=true;test_kui_start_rows=true;test_kui_heap_v201_allowed=true;
    test_kui_layout_unaligned_allowed=true;test_kui_early_sdk_allowed=true;
    fprintf(stderr,"module %s: build %s, payload %zu bytes, CRC %08X, extension bits %08X, rule bits %08X\n",
        argv[1],real_build,real_bytes,(unsigned)real_crc,
        (unsigned)kui_native_extensions_published(real_before,real_bytes,true),(unsigned)LARGE_ROWS_RULE_BITS);
    printf("/* SPDX-License-Identifier: GPL-3.0-only */\n"
        "/* Generated by tools/native_large_rows.sh (docs/cdda-sg2-plasma-study.md 7.3)\n"
        " * with reader M (build %s); do not edit. Each row: a program K-UI reads\n"
        " * in pieces, by size, CRC-32 and SHA-256, and its reviewed record (detector\n"
        " * epoch %u): discovery on the unedited program, with the SDK pool that\n"
        " * reader M's memory-fit row gives it. */\n"
        "struct native_large_row {uint32_t bytes,crc; uint8_t sha256[32],digest[32],wire[%u];};\n"
        "static const struct native_large_row native_large_rows[]={\n",
        real_build,(unsigned)KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH,(unsigned)KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES);
    unsigned rows=0u;
    for(int a=2;a<argc;a++) {
        const char *path=argv[a];
        FILE *p=fopen(path,"rb");if(!p)fail("cannot open",path);
        fseek(p,0,SEEK_END);long length=ftell(p);rewind(p);
        uint8_t *boot=malloc((size_t)length),*edited=malloc((size_t)length);
        if(!boot || !edited || fread(boot,1,(size_t)length,p)!=(size_t)length)fail("cannot read",path);
        fclose(p);
        const uint32_t bytes=(uint32_t)length,crc=kui_crc32(0u,boot,bytes);
        uint8_t sha[32];digest(boot,bytes,sha);char sh[65];hex32(sha,sh);
        const struct kui_game_vga_profile *row=NULL;
        for(size_t i=0;i<KUI_GAME_MEMORY_FIT_COUNT;i++)
            if(kui_game_memory_fit_profiles[i].bytes==bytes && kui_game_memory_fit_profiles[i].crc==crc)
                row=&kui_game_memory_fit_profiles[i];
        fprintf(stderr,"%s: %u bytes, CRC %08X, SHA-256 %s\n",path,(unsigned)bytes,(unsigned)crc,sh);
        if(!row || row->count!=6u) {fprintf(stderr,"  no row\n");free(boot);free(edited);continue;}
        /* The new list word W: the padding pair (expected 0900 0900). */
        const struct kui_game_vga_edit *e=row->edits;
        if(e[3].offset!=e[2].offset+2u || e[2].expected!=0x0900u || e[3].expected!=0x0900u)
            fail("the row's padding pair is not at edits 2 and 3",path);
        const uint32_t w=(uint32_t)e[3].replacement<<16|e[2].replacement;
        const uint32_t want_begin=w+32u,want_bytes=UINT32_C(0x8d000000)-w-32u;
        fprintf(stderr,"  memory-fit row %s %s %c: W %08X, so the pool %08X+%u\n",
            row->product,row->version,row->area,(unsigned)w,(unsigned)want_begin,(unsigned)want_bytes);
        bool seeded;uint8_t seed[1024];
        /* A: the unedited program. */
        const enum native_cache_result ra=launch(boot,bytes,&seeded,seed);
        fprintf(stderr,"  A (unedited): %s, %u capture(s)\n",result_name(ra),captures);
        if(captures!=1u)fail("A built no record before the pool rules",path);
        const struct kui_vmu_native_resolution rec_a=captured;uint8_t wire_a[1024];memcpy(wire_a,captured_wire,1024u);
        /* B: a copy with M's row applied. */
        memcpy(edited,boot,bytes);
        if(!kui_game_memory_fit_apply(row,edited,bytes,crc))fail("the memory-fit row does not apply",path);
        const enum native_cache_result rb=launch(edited,bytes,&seeded,seed);
        fprintf(stderr,"  B (edited copy): %s, %u capture(s)\n",result_name(rb),captures);
        if(captures!=1u)fail("B built no record before the pool rules",path);
        if(rb!=NATIVE_CACHE_READY || !seeded)fail("B is not READY with M's module",path);
        const struct kui_vmu_native_resolution rec_b=captured;uint8_t wire_b[1024];memcpy(wire_b,captured_wire,1024u);
        if(memcmp(seed,wire_b,1024u))fail("B's seed is not B's record",path);
        /* Each captured wire is its record's encoding. */
        uint8_t check[1024];
        if(!kui_vmu_native_resolution_cache_encode(&rec_a,check,sizeof(check)) || memcmp(check,wire_a,1024u))
            fail("A's wire is not its record",path);
        if(!kui_vmu_native_resolution_cache_encode(&rec_b,check,sizeof(check)) || memcmp(check,wire_b,1024u))
            fail("B's wire is not its record",path);
        if(rec_a.driver.image_bytes!=bytes || rec_a.driver.load_address!=KUI_RETAIL_EXEC_ADDRESS ||
           memcmp(rec_a.driver.image_sha256,sha,32u))
            fail("A's image is not the whole unedited program",path);
        uint8_t sha_b[32];digest(edited,bytes,sha_b);
        if(rec_b.driver.image_bytes!=bytes || memcmp(rec_b.driver.image_sha256,sha_b,32u))
            fail("B's image is not the whole edited copy",path);
        /* A and B differ only in the three fields: A with B's three is B. */
        struct kui_vmu_native_resolution c=rec_a;
        memcpy(c.driver.image_sha256,rec_b.driver.image_sha256,32u);
        c.call.entry_begin=rec_b.call.entry_begin;c.call.entry_bytes=rec_b.call.entry_bytes;
        if(!kui_vmu_native_resolution_cache_encode(&c,check,sizeof(check)) || memcmp(check,wire_b,1024u)) {
            unsigned diff=0u;for(unsigned i=0;i<1024u;i++)diff+=check[i]!=wire_b[i];
            fprintf(stderr,"  A and B differ beyond the image hash and the pool: %u wire byte(s)\n",diff);
            fail("the design's premise fails",path);
        }
        fprintf(stderr,"  A and B differ only in the image hash and the pool: A %08X+%u, B %08X+%u\n",
            (unsigned)rec_a.call.entry_begin,(unsigned)rec_a.call.entry_bytes,
            (unsigned)rec_b.call.entry_begin,(unsigned)rec_b.call.entry_bytes);
        if(rec_b.call.entry_begin!=want_begin || rec_b.call.entry_bytes!=want_bytes)
            fail("B's pool is not the start-up arithmetic from W",path);
        if(rec_a.call.entry_begin==rec_b.call.entry_begin && rec_a.call.entry_bytes==rec_b.call.entry_bytes)
            fail("the row does not move the pool",path);
        /* Compose: A with B's pool. */
        struct kui_vmu_native_resolution composed=rec_a;
        composed.call.entry_begin=rec_b.call.entry_begin;composed.call.entry_bytes=rec_b.call.entry_bytes;
        uint8_t wire[1024],pin[32];
        if(!kui_vmu_native_resolution_cache_encode(&composed,wire,sizeof(wire)) ||
           !kui_vmu_native_resolution_cache_record_digest(wire,sizeof(wire),pin))
            fail("the composed record does not encode",path);
        /* The stage's call on the copy it loads (unedited at replay). */
        struct kui_vmu_native_resolution out;
        if(!kui_vmu_native_resolution_cache_replay(boot,bytes,KUI_RETAIL_EXEC_ADDRESS,wire,sizeof(wire),pin,&out))
            fail("the replay on the unedited program fails",path);
        if(!kui_vmu_native_resolution_cache_encode(&out,check,sizeof(check)) || memcmp(check,wire,1024u))
            fail("the replay does not give the composed record",path);
        /* Nor does it replay on the edited copy (its hash differs). */
        if(kui_vmu_native_resolution_cache_replay(edited,bytes,KUI_RETAIL_EXEC_ADDRESS,wire,sizeof(wire),pin,&out))
            fail("the record replays on the edited copy",path);
        char ph[65];hex32(pin,ph);
        fprintf(stderr,"  composed record: digest %s; replay on the unedited program: pass; "
            "driver family %u, heap family %u, exit family %u, initializer slot %08X\n",ph,
            (unsigned)composed.driver.family,(unsigned)composed.heap.family,(unsigned)composed.exits.family,
            (unsigned)composed.heap.initializer_slot);
        printf("    /* %s %s %c */\n    {%uu,0x%08xu,\n     {\n",row->product,row->version,row->area,(unsigned)bytes,(unsigned)crc);
        c_bytes(sha,32u,"      ");printf("},\n     {\n");
        c_bytes(pin,32u,"      ");printf("},\n     {\n");
        c_bytes(wire,1024u,"      ");printf("}},\n");
        ++rows;free(boot);free(edited);
    }
    printf("};\n");
    fprintf(stderr,"%u row(s)\n",rows);
    return rows?0:1;
}
