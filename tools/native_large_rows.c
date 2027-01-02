/* SPDX-License-Identifier: GPL-3.0-only */
/* K-UI's reviewed launch records (docs/cdda-sg2-plasma-study.md 7.3), made
 * again from the original programs. Writes
 * src/apps/games_native_large_rows.inc to stdout; the report to stderr.
 *
 * The list below names every program with a row, in the table's order, with
 * its kind (which readers may take it) and its maker. A new program is one
 * line there, and a maker where none fits. Every listed program must be
 * given: a table is always whole. A program that is not listed is reported
 * as "no row" and gets none. Programs are read in place, never kept.
 *
 * The makers. Each one's record must replay on the unedited program (the call
 * the stage makes on the copy it loads, before its handoff edits) and give
 * itself back.
 * raised_pool (kind M), two production discoveries on the host:
 *   A: K-UI's launch check (src/apps/games_native_cache.inc, through the
 *      fixture tests/test_games_native_cache.c) on the unedited program;
 *   B: the same on a copy with reader M's memory-fit row applied (the edits
 *      the stage makes at handoff). B must be READY with M's module.
 *   A and B may differ only in the image's SHA-256 and the SDK call's pool
 *   (entry_begin, entry_bytes); B's pool must be the start-up arithmetic from
 *   the row's new list word W (W+32, 8D000000-W-32). The record is A with B's
 *   pool.
 * stunt_gp (kind M), docs/cdda-stunt-gp-study.md 4: K-UI's layout rules do not
 *   read this program's controller call, and its send buffer lies in its
 *   receive buffer until the reader moves it. The record comes from a proof
 *   copy that never runs: the copy the reader makes (its memory-fit and
 *   port-split rows, seven halfwords), and one instruction before the
 *   controller call made a no-op. That launch must be READY with M's module.
 *   The driver, the allocator, the start-up call and the exits must be what
 *   the same functions find in the unedited program; only the pool (the
 *   raise) and the send buffer (the move) may differ. The record then gets
 *   the unedited program's SHA-256.
 * whole (kinds RULES and TAIL), docs/cdda-large-programs-study.md 6.3: a
 *   program that needs no edit of the pool. The record is the launch check's
 *   own, with a reader that has the direct tail: of the whole file (RULES),
 *   or of the file less its reviewed last six bytes (TAIL).
 * whole (kind ARENA), docs/cdda-mk-gold-study.md: the same on round B1's
 *   route, with the reader that has the program's place; the record is of the
 *   whole file, and its place is the reader's lease.
 * Built by tools/native_large_rows.sh.
 * usage: native_large_rows [--given] M.kui TAIL.kui ARENA.kui PROGRAM...
 *   --given: only the rows of the programs that are given, for a machine
 *   that does not have them all; the script puts them beside the others. */
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN native_cache_tests
#include "test_games_native_cache.c"
#include "kui/game_memory_fit.h"
#include "kui/game_port_split.h"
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
/* The reader whose module the launches use. */
static void load_module(const char *path) {
    FILE *f=fopen(path,"rb");if(!f)fail("cannot open",path);
    static uint8_t m[1u<<20];size_t n=fread(m,1,sizeof(m),f);fclose(f);
    if(n<=64u)fail("not a module",path);
    real_bytes=n-64u;memcpy(real_before,m+64,real_bytes);
    real_crc=(uint32_t)m[32]|(uint32_t)m[33]<<8|(uint32_t)m[34]<<16|(uint32_t)m[35]<<24;
    memcpy(real_build,m+40,12u);real_build[12]=0;
    if(kui_crc32(0,real_before,real_bytes)!=real_crc)fail("module payload CRC",path);
    fprintf(stderr,"module %s: build %s, payload %zu bytes, CRC %08X, extension bits %08X, rule bits %08X\n",
        path,real_build,real_bytes,(unsigned)real_crc,
        (unsigned)kui_native_extensions_published(real_before,real_bytes,true),(unsigned)LARGE_ROWS_RULE_BITS);
}
/* One program, held whole, and the record its maker finds. */
struct program {const char *path;uint8_t *boot;uint32_t bytes,crc;uint8_t sha[32];};
struct made {uint8_t wire[1024],pin[32];};
/* The record as a row holds it, and the stage's call on the program it loads
 * (its first n bytes, unedited at replay): it must give the record back. */
static void pin_record(const struct program *x,uint32_t n,const struct kui_vmu_native_resolution *r,struct made *out) {
    struct kui_vmu_native_resolution back;uint8_t check[1024];
    if(!kui_vmu_native_resolution_cache_encode(r,out->wire,sizeof(out->wire)) ||
       !kui_vmu_native_resolution_cache_record_digest(out->wire,sizeof(out->wire),out->pin))
        fail("the record does not encode",x->path);
    if(!kui_vmu_native_resolution_cache_replay(x->boot,n,KUI_RETAIL_EXEC_ADDRESS,out->wire,sizeof(out->wire),out->pin,&back))
        fail("the replay on the unedited program fails",x->path);
    if(!kui_vmu_native_resolution_cache_encode(&back,check,sizeof(check)) || memcmp(check,out->wire,1024u))
        fail("the replay does not give the record back",x->path);
}
/* Nor may it replay on a copy the reader edits: its hash differs. */
static void not_on(const struct program *x,const uint8_t *copy,const struct made *m) {
    struct kui_vmu_native_resolution back;
    if(kui_vmu_native_resolution_cache_replay(copy,x->bytes,KUI_RETAIL_EXEC_ADDRESS,m->wire,sizeof(m->wire),m->pin,&back))
        fail("the record replays on an edited copy",x->path);
}
/* One launch whose record is wanted. */
static enum native_cache_result discover_on(const struct program *x,const uint8_t *boot,const char *name,
    struct kui_vmu_native_resolution *r,uint8_t wire[1024],bool *seeded,uint8_t seed[1024]) {
    uint8_t check[1024];
    const enum native_cache_result result=launch(boot,x->bytes,seeded,seed);
    fprintf(stderr,"  %s: %s, %u capture(s)\n",name,result_name(result),captures);
    if(captures!=1u)fail("the launch built no record before the pool rules",x->path);
    *r=captured;memcpy(wire,captured_wire,1024u);
    if(!kui_vmu_native_resolution_cache_encode(r,check,sizeof(check)) || memcmp(check,wire,1024u))
        fail("the captured wire is not its record",x->path);
    if(result==NATIVE_CACHE_READY && (!*seeded || memcmp(seed,wire,1024u)))
        fail("the reader's seed is not the record",x->path);
    return result;
}
static const struct kui_game_vga_profile *memory_fit(const struct program *x) {
    for(size_t i=0;i<KUI_GAME_MEMORY_FIT_COUNT;i++)
        if(kui_game_memory_fit_profiles[i].bytes==x->bytes && kui_game_memory_fit_profiles[i].crc==x->crc)
            return &kui_game_memory_fit_profiles[i];
    fail("no memory-fit row",x->path);return NULL;
}
static uint8_t *copy_of(const struct program *x,const uint8_t *from) {
    uint8_t *p=malloc(x->bytes);if(!p)fail("no memory",x->path);
    memcpy(p,from,x->bytes);return p;
}
static void raised_pool(const struct program *x,struct made *out) {
    const struct kui_game_vga_profile *row=memory_fit(x);
    /* The new list word W: the padding pair (expected 0900 0900). */
    const struct kui_game_vga_edit *e=row->edits;
    if(row->count!=6u || e[3].offset!=e[2].offset+2u || e[2].expected!=0x0900u || e[3].expected!=0x0900u)
        fail("the row's padding pair is not at edits 2 and 3",x->path);
    const uint32_t w=(uint32_t)e[3].replacement<<16|e[2].replacement;
    fprintf(stderr,"  memory-fit row %s %s %c: W %08X, so the pool %08X+%u\n",
        row->product,row->version,row->area,(unsigned)w,(unsigned)(w+32u),(unsigned)(UINT32_C(0x8d000000)-w-32u));
    struct kui_vmu_native_resolution a,b,c;uint8_t wire_a[1024],wire_b[1024],seed[1024],check[1024],sha_b[32];bool seeded;
    discover_on(x,x->boot,"A (unedited)",&a,wire_a,&seeded,seed);
    uint8_t *edited=copy_of(x,x->boot);
    if(!kui_game_memory_fit_apply(row,edited,x->bytes,x->crc))fail("the memory-fit row does not apply",x->path);
    if(discover_on(x,edited,"B (edited copy)",&b,wire_b,&seeded,seed)!=NATIVE_CACHE_READY)
        fail("B is not READY with M's module",x->path);
    if(a.driver.image_bytes!=x->bytes || a.driver.load_address!=KUI_RETAIL_EXEC_ADDRESS ||
       memcmp(a.driver.image_sha256,x->sha,32u))
        fail("A's image is not the whole unedited program",x->path);
    digest(edited,x->bytes,sha_b);
    if(b.driver.image_bytes!=x->bytes || memcmp(b.driver.image_sha256,sha_b,32u))
        fail("B's image is not the whole edited copy",x->path);
    /* A and B differ only in the three fields: A with B's three is B. */
    c=a;memcpy(c.driver.image_sha256,b.driver.image_sha256,32u);
    c.call.entry_begin=b.call.entry_begin;c.call.entry_bytes=b.call.entry_bytes;
    if(!kui_vmu_native_resolution_cache_encode(&c,check,sizeof(check)) || memcmp(check,wire_b,1024u)) {
        unsigned diff=0u;for(unsigned i=0;i<1024u;i++)diff+=check[i]!=wire_b[i];
        fprintf(stderr,"  A and B differ beyond the image hash and the pool: %u wire byte(s)\n",diff);
        fail("the design's premise fails",x->path);
    }
    fprintf(stderr,"  A and B differ only in the image hash and the pool: A %08X+%u, B %08X+%u\n",
        (unsigned)a.call.entry_begin,(unsigned)a.call.entry_bytes,(unsigned)b.call.entry_begin,(unsigned)b.call.entry_bytes);
    if(b.call.entry_begin!=w+32u || b.call.entry_bytes!=UINT32_C(0x8d000000)-w-32u)
        fail("B's pool is not the start-up arithmetic from W",x->path);
    if(a.call.entry_begin==b.call.entry_begin && a.call.entry_bytes==b.call.entry_bytes)
        fail("the row does not move the pool",x->path);
    c=a;c.call.entry_begin=b.call.entry_begin;c.call.entry_bytes=b.call.entry_bytes;
    pin_record(x,x->bytes,&c,out);not_on(x,edited,out);free(edited);
}
static void stunt_gp(const struct program *x,struct made *out) {
    enum {CALL_BEFORE=0x02ea56};
    const struct kui_game_vga_profile *fit=memory_fit(x),*port=NULL;
    for(size_t i=0;i<KUI_GAME_PORT_SPLIT_COUNT;i++)
        if(kui_game_port_split_profiles[i].bytes==x->bytes && kui_game_port_split_profiles[i].crc==x->crc)
            port=&kui_game_port_split_profiles[i];
    if(!port)fail("no port-split row",x->path);
    struct kui_vmu_native_resolution r;uint8_t wire[1024],seed[1024];bool seeded;
    /* The unedited program gives no record: this maker is needed. */
    if(launch(x->boot,x->bytes,&seeded,seed)==NATIVE_CACHE_READY || captures)
        fail("the launch check makes a record of the unedited program itself",x->path);
    uint8_t *edited=copy_of(x,x->boot);
    if(fit->count!=6u || !kui_game_memory_fit_apply(fit,edited,x->bytes,x->crc) ||
       port->count!=1u || !kui_game_port_split_apply(port,edited,x->bytes,x->crc))
        fail("the reader's rows do not apply",x->path);
    fprintf(stderr,"  the copy the reader makes: %u halfwords, CRC %08X\n",(unsigned)(fit->count+port->count),
        (unsigned)kui_crc32(0u,edited,x->bytes));
    uint8_t *proof=copy_of(x,edited);
    if(proof[CALL_BEFORE]!=0x04u || proof[CALL_BEFORE+1]!=0x7fu)fail("the proof copy's halfword is not there",x->path);
    proof[CALL_BEFORE]=0x09u;proof[CALL_BEFORE+1]=0x00u;
    if(discover_on(x,proof,"proof copy",&r,wire,&seeded,seed)!=NATIVE_CACHE_READY)
        fail("the proof copy is not READY with M's module",x->path);
    /* What the unedited program holds, by the same functions. */
    struct kui_vmu_native_discovery d,same=r.driver;struct kui_vmu_native_heap heap;
    struct kui_vmu_native_heap_call call;struct kui_vmu_native_exit e;
    memset(&d,0,sizeof(d));memset(&heap,0,sizeof(heap));memset(&call,0,sizeof(call));memset(&e,0,sizeof(e));
    if(kui_vmu_native_discover(x->boot,x->bytes,KUI_RETAIL_EXEC_ADDRESS,&d)!=1)fail("the unedited driver is not found",x->path);
    memcpy(same.image_sha256,d.image_sha256,32u);
    if(memcmp(&same,&d,sizeof(d)))fail("the driver is not the unedited program's",x->path);
    if(kui_vmu_native_heap_discover(x->boot,x->bytes,KUI_RETAIL_EXEC_ADDRESS,&heap)!=KUI_VMU_NATIVE_HEAP_FOUND ||
       memcmp(&heap,&r.heap,sizeof(heap)))
        fail("the allocator is not the unedited program's",x->path);
    if(!kui_vmu_native_heap_call_discover(x->boot,x->bytes,&heap,&call) || call.load!=r.call.load ||
       call.call!=r.call.call || call.return_pr!=r.call.return_pr)
        fail("the start-up call is not the unedited program's",x->path);
    const struct kui_vmu_native_patch_window windows[3]={{d.submit,12u},{heap.initializer,12u},{heap.release,20u}};
    if(!kui_vmu_native_exit_discover_guarded(x->boot,x->bytes,KUI_RETAIL_EXEC_ADDRESS,windows,3u,&e) ||
       memcmp(&e,&r.exits,sizeof(e)))
        fail("the exits are not the unedited program's",x->path);
    /* The pool: the start-up's arithmetic from the row's new end word (edits
     * 2 and 3); the send buffer: the row's address (edits 4 and 5), past the
     * file and below the pool's first word. */
    const struct kui_game_vga_edit *q=fit->edits;
    const uint32_t w=(uint32_t)q[3].replacement<<16|q[2].replacement,tx=(uint32_t)q[5].replacement<<16|q[4].replacement;
    if(r.call.entry_begin!=w+32u || r.call.entry_bytes!=UINT32_C(0x8d000000)-w-32u || r.call.entry_begin==call.entry_begin)
        fail("the pool is not the start-up arithmetic from the row's end word",x->path);
    if((r.layout.tx_base^tx)&UINT32_C(0x1fffffff) || tx<KUI_RETAIL_EXEC_ADDRESS+x->bytes || tx+0x6000u>w)
        fail("the send buffer is not the row's, between the file and the pool",x->path);
    fprintf(stderr,"  the record is the unedited program's but for the pool (%08X+%u, there %08X+%u) and the send buffer %08X\n",
        (unsigned)r.call.entry_begin,(unsigned)r.call.entry_bytes,(unsigned)call.entry_begin,(unsigned)call.entry_bytes,
        (unsigned)r.layout.tx_base);
    memcpy(r.driver.image_sha256,x->sha,32u);
    pin_record(x,x->bytes,&r,out);not_on(x,edited,out);not_on(x,proof,out);
    free(edited);free(proof);
}
static bool arena_route; /* round B1's route, for a program of kind ARENA */
static void whole(const struct program *x,struct made *out) {
    struct kui_vmu_native_resolution r;uint8_t wire[1024],seed[1024];bool seeded;
    native_cache_b1_route=arena_route;
    const enum native_cache_result result=discover_on(x,x->boot,"held whole",&r,wire,&seeded,seed);
    native_cache_b1_route=false;
    if((r.heap.family==KUI_VMU_NATIVE_HEAP_ARENA)!=arena_route)
        fail("an arena record off its route, or none on it",x->path);
    if(result!=NATIVE_CACHE_READY)
        fail("the launch held whole is not READY",x->path);
    const uint32_t n=r.driver.image_bytes;
    if(n!=x->bytes && !kui_native_direct_tail_record(kui_native_direct_tail_image(x->bytes,x->sha),&r))
        fail("the record is not of the file nor of the file less its reviewed six bytes",x->path);
    pin_record(x,n,&r,out);
    if(memcmp(out->wire,wire,1024u))fail("the record is not the launch's",x->path);
}
/* The table: one line for each row, in its order. module: the reader the
 * maker's launches use, 1 for M.kui, 2 for TAIL.kui, 3 for ARENA.kui. */
static const struct listed {uint32_t bytes,crc;const char *name,*kind;
    int module;void (*maker)(const struct program *,struct made *);} listed[]={
    {9513816u,0x780dcabau,"6107181 V1.000 J","NATIVE_LARGE_M",1,raised_pool},
    {9514072u,0x3235bbf6u,"T1204M V1.002 J","NATIVE_LARGE_M",1,raised_pool},
    {9514104u,0x0b9bd71cu,"T1207N V1.001 U","NATIVE_LARGE_M",1,raised_pool},
    {9518936u,0xf28415d1u,"T7005D  50 V1.001 E","NATIVE_LARGE_M",1,raised_pool},
    {2290668u,0x350c57b6u,"T22904D 50 V1.001 E","NATIVE_LARGE_M",1,stunt_gp},
    {11448614u,0x03bab3efu,"T40701D-50 V1.002 E","NATIVE_LARGE_TAIL",2,whole},
    {11454022u,0x2bdd1f10u,"T12503N V1.000 U","NATIVE_LARGE_TAIL",2,whole},
    {5502328u,0xb71e6d11u,"T2106M V1.001 J","NATIVE_LARGE_RULES",2,whole},
    {6326337u,0x8ffa4f89u,"T-9701N V1.006 U","NATIVE_LARGE_ARENA",3,whole},
    {6290273u,0x556a02efu,"T-9701N V1.001 U","NATIVE_LARGE_ARENA",3,whole},
    {6327873u,0x5e5e3c93u,"T9701D V1.006 E","NATIVE_LARGE_ARENA",3,whole},
    {11634177u,0xd2146285u,"T9709N V2.000 U","NATIVE_LARGE_ARENA",3,whole},
    {11683073u,0xcc072ddfu,"T9713D V1.000 E","NATIVE_LARGE_ARENA",3,whole},
};
enum {LISTED=sizeof(listed)/sizeof(listed[0])};
int main(int argc,char **argv) {
    enum {MODULES=3};
    const bool only=argc>1 && !strcmp(argv[1],"--given");
    if(only) {argv[1]=argv[0];++argv;--argc;}
    if(argc<2+MODULES) {fprintf(stderr,"usage: native_large_rows M.kui TAIL.kui ARENA.kui PROGRAM...\n");return 2;}
    test_kui_exit_rule_bits=LARGE_ROWS_RULE_BITS;test_kui_pd107_allowed=true;test_kui_pd107_ram_end_allowed=true;
    test_kui_data_word_proof=true;test_kui_start_rows=true;test_kui_heap_v201_allowed=true;
    test_kui_layout_unaligned_allowed=true;test_kui_early_sdk_allowed=true;
    load_module(argv[2]);
    if(!(kui_native_exit_rules_published(real_before,real_bytes)&(uint32_t)KUI_NATIVE_DIRECT_TAIL_BIT))
        fail("the module does not publish the direct tail",argv[2]);
    load_module(argv[1]);
    if(!(kui_native_extensions_published(real_before,real_bytes,true)&KUI_NATIVE_LARGE_ROWS_BIT))
        fail("the module does not publish extension bit 2",argv[1]);
    static struct program given[LISTED];
    for(int a=1+MODULES;a<argc;a++) {
        struct program x={.path=argv[a]};
        FILE *p=fopen(x.path,"rb");if(!p)fail("cannot open",x.path);
        fseek(p,0,SEEK_END);x.bytes=(uint32_t)ftell(p);rewind(p);
        x.boot=malloc(x.bytes);
        if(!x.boot || fread(x.boot,1,x.bytes,p)!=x.bytes)fail("cannot read",x.path);
        fclose(p);
        x.crc=kui_crc32(0u,x.boot,x.bytes);digest(x.boot,x.bytes,x.sha);
        unsigned i=0u;while(i<LISTED && (listed[i].bytes!=x.bytes || listed[i].crc!=x.crc))++i;
        if(i==LISTED) {
            fprintf(stderr,"%s: %u bytes, CRC %08X: no row\n",x.path,(unsigned)x.bytes,(unsigned)x.crc);
            free(x.boot);continue;
        }
        if(given[i].path)fail("given twice",x.path);
        given[i]=x;
    }
    unsigned rows=0u;
    for(unsigned i=0;i<LISTED;i++) {
        if(!given[i].path && !only)fail("a program with a row is not given",listed[i].name);
        rows+=given[i].path!=NULL;
    }
    if(!rows)fail("no program with a row is given",argv[0]);
    printf("/* SPDX-License-Identifier: GPL-3.0-only */\n"
        "/* Generated by tools/native_large_rows.sh; do not edit. Each row: a program\n"
        " * by size, CRC-32 and SHA-256, which readers may take it (kind), and its\n"
        " * reviewed record (detector epoch %u) with the record's digest. How each is\n"
        " * made: tools/native_large_rows.c. */\n"
        "/* Kind: a reader for which K-UI may run the data-word proof (the CD music\n"
        " * readers, which publish the exit rules); a reader whose stage raises the\n"
        " * program's pool (trial reader M, KUIXRL02 bit 2); a CD music reader that\n"
        " * cuts the reviewed six-byte suffix (KUIXRL01 bit 19); a CD music reader\n"
        " * with the program's own place, on round B1's route. */\n"
        "enum {NATIVE_LARGE_RULES,NATIVE_LARGE_M,NATIVE_LARGE_TAIL,NATIVE_LARGE_ARENA};\n"
        "struct native_large_row {uint32_t bytes,crc,kind; uint8_t sha256[32],digest[32],wire[%u];};\n"
        "static const struct native_large_row native_large_rows[]={\n",
        (unsigned)KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH,(unsigned)KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES);
    for(unsigned i=0;i<LISTED;i++) {
        if(!given[i].path)continue;
        const struct program *x=&given[i];struct made m;char sh[65],ph[65];struct kui_vmu_native_resolution r;
        hex32(x->sha,sh);
        fprintf(stderr,"%s (%s): %u bytes, CRC %08X, SHA-256 %s\n",x->path,listed[i].name,(unsigned)x->bytes,(unsigned)x->crc,sh);
        load_module(argv[listed[i].module]);
        arena_route=!strcmp(listed[i].kind,"NATIVE_LARGE_ARENA");
        listed[i].maker(x,&m);
        hex32(m.pin,ph);
        if(!kui_vmu_native_resolution_cache_inspect_config(m.wire,sizeof(m.wire),&r))fail("the record does not decode",x->path);
        if((r.driver.image_bytes!=x->bytes)!=!strcmp(listed[i].kind,"NATIVE_LARGE_TAIL"))
            fail("the record's size is not the listed kind's",x->path);
        fprintf(stderr,"  %s, record of %u bytes: digest %s; replay on the unedited program: pass; pool %08X+%u, "
            "driver family %u, heap family %u, exit family %u, initializer slot %08X\n",listed[i].kind,
            (unsigned)r.driver.image_bytes,ph,(unsigned)r.call.entry_begin,(unsigned)r.call.entry_bytes,
            (unsigned)r.driver.family,(unsigned)r.heap.family,(unsigned)r.exits.family,(unsigned)r.heap.initializer_slot);
        printf("    /* %s */\n    {%uu,0x%08xu,%s,\n     {\n",listed[i].name,(unsigned)x->bytes,(unsigned)x->crc,listed[i].kind);
        c_bytes(x->sha,32u,"      ");printf("},\n     {\n");
        c_bytes(m.pin,32u,"      ");printf("},\n     {\n");
        c_bytes(m.wire,1024u,"      ");printf("}},\n");
        free(x->boot);
    }
    printf("};\n");
    fprintf(stderr,"%u row(s) of %u\n",rows,(unsigned)LISTED);
    return 0;
}
