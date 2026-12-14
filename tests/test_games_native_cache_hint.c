/* SPDX-License-Identifier: GPL-3.0-only */
/* Actual hint include and canonical cache/seed/replay APIs. Fake directory
 * I/O exercises conservative selection without any executable read adapter. */
#include <stdint.h>
/* K-UI's exit rule bits are this test's to set: the alias publisher's own
 * refusal of a rule record is then the only thing between it and a file. */
static uint32_t test_kui_exit_rule_bits;
#define KUI_NATIVE_EXIT_RULE_KUI_BITS test_kui_exit_rule_bits
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
/* K-UI's withdraw value for the second start-up form's records
 * (docs/cdda-f1-later-round-1b-spec.md 3.5), this test's to set. */
#include <stdbool.h>
#ifdef KUI_NATIVE_EARLY_P2_FORM2_ALLOWED
static bool test_kui_early_p2_form2_allowed=KUI_NATIVE_EARLY_P2_FORM2_ALLOWED;
#undef KUI_NATIVE_EARLY_P2_FORM2_ALLOWED
#else
static bool test_kui_early_p2_form2_allowed=true;
#endif
#define KUI_NATIVE_EARLY_P2_FORM2_ALLOWED test_kui_early_p2_form2_allowed
#endif
#define main resolution_cache_codec_main
#include "test_vmu_native_resolution_cache.c"
#undef main
#define KUI_PROBE_H
typedef void (*kui_log_fn)(const char *,...);
typedef bool (*kui_cancel_fn)(void);
#include "kui/runtime.h"
#include "kui/retail_image.h"
#include "kui/retail_loader_layout.h"
#include "kui/vmu_native_cache_seed.h"
#include "kui/native_dual_reader.h"
typedef unsigned FRESULT;
enum {FR_OK,FR_NO_PATH,FR_DISK_ERR,FR_EXIST,FR_INVALID_NAME,AM_DIR=16u};
typedef struct {unsigned at;} DIR;
typedef struct {size_t fsize;unsigned fattrib;char fname[256];} FILINFO;
enum native_cache_result {NATIVE_CACHE_SKIPPED,NATIVE_CACHE_READY,NATIVE_CACHE_CANCELLED};
struct hint_node {char name[256];uint8_t wire[1024];size_t size;unsigned attributes;};
static struct hint_node nodes[8];static unsigned count;
static struct {
    unsigned opens,reads,closes,allocations,logs,cancel_checks,cancel_at;
    unsigned directory_padding;
    bool fail_open,fail_read_directory,fail_close,fail_read_file,fail_malloc;
    unsigned alias_reads,canonical_reads,publishes;
    bool alias_present,fail_alias_read,fail_publish,fail_directories;
    bool pool_small;unsigned pool_checks;
    char alias_path[128];uint8_t alias_wire[1024];
} io;
static uint8_t module[4096],before[4096];
static struct kui_retail_manifest map;
static uint8_t image[1024];
static bool last_indexed;
static bool cancelled(void) {return ++io.cancel_checks==io.cancel_at;}
static bool native_cache_cancelled(kui_cancel_fn cancel) {return cancel && cancel();}
static bool native_cache_source_conflict(const char *root) {
    /* The launcher owns full alias/subtree admission; exercise its result. */
    return !root || !strncmp(root,"/KUI/VMU",8u);
}
static uint32_t native_cache_dual_lease(const struct kui_runtime_image *runtime) {
    size_t at=0u;
    return kui_native_dual_descriptor_find(runtime->data,runtime->info.payload_bytes,&at)==1?
        kui_native_dual_u32((const uint8_t *)runtime->data+at+24u):0u;
}
static struct kui_runtime_image package;
/* The launcher owns the size rule (test_games_native_cache.c); exercise its
 * result for the selected module and the candidate record. */
static bool native_cache_pool_small(uint32_t lease,const struct kui_vmu_native_resolution *r) {
    CHECK(lease==native_cache_dual_lease(&package) && lease && r);++io.pool_checks;return io.pool_small;
}
static FRESULT f_opendir(DIR *dir,const char *path) {
    CHECK(!strcmp(path,"0:/KUI/VMU/native-cache/v8"));++io.opens;
    dir->at=0u;return io.fail_open?FR_NO_PATH:FR_OK;
}
static FRESULT f_readdir(DIR *dir,FILINFO *entry) {
    ++io.reads;if(io.fail_read_directory)return FR_DISK_ERR;
    memset(entry,0,sizeof(*entry));
    if(dir->at>=count) {
        if(dir->at-count<io.directory_padding) {++dir->at;strcpy(entry->fname,"notes.txt");}
        return FR_OK;
    }
    const struct hint_node *node=&nodes[dir->at++];
    entry->fsize=node->size;entry->fattrib=node->attributes;
    strcpy(entry->fname,node->name);return FR_OK;
}
static FRESULT f_closedir(DIR *dir) {(void)dir;++io.closes;return io.fail_close?FR_DISK_ERR:FR_OK;}
static bool native_cache_file_read(const char *path,uint8_t wire[1024]) {
    if(strstr(path,"/hints/")) {
        ++io.alias_reads;
        if(!io.alias_present || io.fail_alias_read || strcmp(path,io.alias_path))return false;
        memcpy(wire,io.alias_wire,1024u);return true;
    }
    if(io.fail_read_file)return false;
    ++io.canonical_reads;
    const char *name=strrchr(path,'/');CHECK(name);++name;
    for(unsigned i=0u;i<count;i++)if(!strcmp(name,nodes[i].name)) {
        CHECK(nodes[i].size==1024u && !(nodes[i].attributes&AM_DIR));
        memcpy(wire,nodes[i].wire,1024u);return true;
    }
    CHECK(false);return false;
}
static void logger(const char *format,...) {CHECK(format);++io.logs;}
static bool native_cache_directories(void) {return !io.fail_directories;}
static FRESULT f_mkdir(const char *path) {
    CHECK(!strcmp(path,"0:/KUI/VMU/native-cache/v8/hints"));return FR_OK;
}
static FRESULT f_stat(const char *path,FILINFO *entry) {
    CHECK(!strcmp(path,"0:/KUI/VMU/native-cache/v8/hints"));
    memset(entry,0,sizeof(*entry));entry->fattrib=AM_DIR;return FR_OK;
}
/* The complete temporary/sync/readback/rename publisher has separate actual
 * I/O fault coverage in test_games_native_cache.c. Keep this seam focused on
 * advisory selection, unchanged bytes and the no-write fast path. */
static bool native_cache_file_publish(const char *path,const uint8_t wire[1024],
    uint8_t compare[1024],kui_cancel_fn cancel) {
    CHECK(strstr(path,"/hints/") && strlen(path)<sizeof(io.alias_path));++io.publishes;
    if(io.fail_publish || (cancel && cancel()))return false;
    strcpy(io.alias_path,path);memcpy(io.alias_wire,wire,1024u);memcpy(compare,wire,1024u);
    io.alias_present=true;return true;
}
static void *hint_malloc(size_t bytes) {++io.allocations;return io.fail_malloc?NULL:malloc(bytes);}
#define malloc hint_malloc
#include "../src/apps/games_native_cache_hint.inc"
#undef malloc
static void setup(void) {
    memset(&io,0,sizeof(io));memset(nodes,0,sizeof(nodes));count=0u;
    for(unsigned i=0u;i<sizeof(image);i++)image[i]=(uint8_t)(i*17u+1u);
    memset(module,0x59,sizeof(module));kui_vmu_native_cache_seed_template(module+128u);
    memcpy(before,module,sizeof(module));
    package=(struct kui_runtime_image){.data=module,.info={.payload_bytes=sizeof(module)}};
    map=(struct kui_retail_manifest){.storage_transport=KUI_STORAGE_SCI,
        .reader=KUI_RETAIL_READER_STANDARD,.boot_bytes=sizeof(image)};
}
static unsigned add(const struct kui_vmu_native_resolution *record,char character) {
    CHECK(count<sizeof(nodes)/sizeof(nodes[0]));unsigned at=count++;
    memset(nodes[at].name,character,64u);strcpy(nodes[at].name+64u,".nvr");nodes[at].size=1024u;
    CHECK(kui_vmu_native_resolution_cache_encode(record,nodes[at].wire,1024u));return at;
}
static unsigned add_regular(char character) {
    struct kui_vmu_native_resolution record;mock(image,sizeof(image),&record);return add(&record,character);
}
static void dual_module(uint32_t lease) {
    struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,1u,
        sizeof(cap),KUI_RETAIL_READER_ASYNC,KUI_RETAIL_READER_ASYNC_EAGER,lease,0u};
    memcpy(module+2048u,&cap,sizeof(cap));memcpy(before,module,sizeof(module));map.reader=KUI_RETAIL_READER_ASYNC;
}
static enum native_cache_result prepare(bool dual) {
    bool indexed=false;
    enum native_cache_result result=native_cache_hint_prepare(&map,dual,&package,"/Games/Test",
        "/Games/Test/Test.gdi",&indexed,logger,cancelled);
    last_indexed=indexed;
    if(indexed)CHECK(result==NATIVE_CACHE_READY && io.alias_present && !io.opens && !io.publishes);
    CHECK(io.closes==(io.opens && !io.fail_open?1u:0u));
    if(result!=NATIVE_CACHE_READY)CHECK(!memcmp(module,before,sizeof(module)));
    else CHECK(!memcmp(module,before,128u) && !memcmp(module+1248u,before+1248u,sizeof(module)-1248u));
    return result;
}
static void tail_reader_capability(void) {
    const uint8_t cap[16]={'K','U','I','H','A','P','0','1',1,0,0,0,1,0,0,0};
    struct kui_vmu_native_resolution r;
    setup();dual_module(0x47000u);mock(image,sizeof(image),&r);
    r.call.load=r.heap.load+128u;
    r.call.call=r.call.load-32u;
    r.call.return_pr=r.call.call+4u;
    CHECK(kui_vmu_native_heap_call_is_tail(&r.heap,&r.call));
    CHECK(!native_cache_hint_admitted(&map,true,&package,&r));
    memcpy(module+KUI_NATIVE_HEAP_CAP_OFFSET,cap,sizeof(cap));
    CHECK(native_cache_hint_admitted(&map,true,&package,&r));
    CHECK(!native_cache_hint_admitted(&map,false,&package,&r));
    for(unsigned i=0;i<sizeof(cap);i++) {
        module[KUI_NATIVE_HEAP_CAP_OFFSET+i]^=2u;
        CHECK(!native_cache_hint_admitted(&map,true,&package,&r));
        module[KUI_NATIVE_HEAP_CAP_OFFSET+i]^=2u;
    }
    CHECK(!kui_native_heap_tail_supported(module,KUI_NATIVE_HEAP_CAP_OFFSET+sizeof(cap)-1u));
}
static void extended_reader_capability(void) {
    static const uint8_t cap[16]={'K','U','I','S','D','P','0','1',1,0,0,0,1,0,0,0};
    struct kui_vmu_native_resolution r;
    setup();dual_module(KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES);mock(image,sizeof(image),&r);
    CHECK(native_cache_hint_admitted(&map,true,&package,&r));
    r.exits.family=KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_LITERAL_POOL;
    CHECK(!native_cache_hint_admitted(&map,true,&package,&r));
    memcpy(module+KUI_NATIVE_SDK_PROOF_OFFSET,cap,sizeof(cap));
    CHECK(native_cache_hint_admitted(&map,true,&package,&r));
    CHECK(!native_cache_hint_admitted(&map,false,&package,&r));
    CHECK(!kui_native_reader_admits_sdk_proof(module,KUI_NATIVE_SDK_PROOF_OFFSET+15u,true,&r));
    for(unsigned i=0;i<sizeof(cap);i++) {
        module[KUI_NATIVE_SDK_PROOF_OFFSET+i]^=1u;
        CHECK(!native_cache_hint_admitted(&map,true,&package,&r));
        module[KUI_NATIVE_SDK_PROOF_OFFSET+i]^=1u;
    }
    r.exits.family=KUI_VMU_NATIVE_EXIT_EARLY_FIRMWARE_CHECK;
    r.driver.family=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1;
    r.call.call=load+128u;
    r.layout.initializer_call=r.call.call+44u;
    CHECK(kui_vmu_native_extended_sdk_proof(&r));
    CHECK(native_cache_hint_admitted(&map,true,&package,&r));
    module[KUI_NATIVE_SDK_PROOF_OFFSET]=0u;
    CHECK(!native_cache_hint_admitted(&map,true,&package,&r));
    r.layout.initializer_call=r.call.call+26u;
    CHECK(!kui_vmu_native_extended_sdk_proof(&r));
    CHECK(native_cache_hint_admitted(&map,true,&package,&r));
}
static void overlapping_hint(void) {
    setup();dual_module(KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES);
    struct kui_vmu_native_resolution r;mock(image,sizeof(image),&r);
    r.call.entry_begin=0xac010000u+sizeof(image)-32u;r.call.entry_bytes=0x100000u;
    add(&r,'a');CHECK(prepare(true)==NATIVE_CACHE_SKIPPED);
    CHECK(!io.publishes && !memcmp(module,before,sizeof(module)));
}
/* The launcher's fresh check of an image seeds the module with that image's
 * record and publishes it under the image's own alias. */
static const char *const selected_image="/Games/Test/Test.gdi";
static bool own_alias(unsigned node) {
    CHECK(kui_vmu_native_cache_seed_fill(module+128u,KUI_VMU_NATIVE_CACHE_SEED_BYTES,nodes[node].wire,1024u));
    bool published=native_cache_alias_publish(selected_image,&map,true,&package,"/Games/Test",cancelled);
    memcpy(module,before,sizeof(module));
    io.opens=io.reads=io.closes=io.publishes=io.alias_reads=io.canonical_reads=io.pool_checks=0u;
    return published;
}
/* The combined module's alias name before it was this image's own record:
 * the earlier domain, kept here as written then. */
static void earlier_alias_path(char out[128],uint32_t lease) {
    char normalized[KUI_GAME_LAUNCH_SETTINGS_PATH_CAP];
    CHECK(kui_game_launch_settings_normalize(normalized,selected_image));
    const uint32_t words[]={KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH,map.boot_lba,map.boot_bytes,
        KUI_RETAIL_EXEC_ADDRESS,map.storage_transport,map.reader,1u,lease,map.gdi_crc32};
    struct kui_sha256 hash;kui_sha256_init(&hash);
    static const char domain[]="K-UI native mapping advisory alias v1";
    kui_sha256_update(&hash,domain,sizeof(domain));
    kui_sha256_update(&hash,normalized,strlen(normalized)+1u);
    for(unsigned i=0u;i<sizeof(words)/sizeof(words[0]);i++) {
        uint8_t word[4];for(unsigned k=0u;k<4u;k++)word[k]=(uint8_t)(words[i]>>(8u*k));
        kui_sha256_update(&hash,word,sizeof(word));
    }
    uint8_t value[32];char hex[65];kui_sha256_digest(&hash,value);
    for(unsigned i=0u;i<32u;i++)snprintf(hex+2u*i,3u,"%02x",value[i]);
    CHECK(snprintf(out,128,"0:/KUI/VMU/native-cache/v%u/hints/%s.nvr",KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH,hex)<128);
}
/* A combined module is seeded only with this image's own indexed record. A
 * record found by scanning can be another game's: the stage would reject it
 * and rediscover, but the launcher's own answer for this game would never be
 * asked. The own record is no hint either where its pool cannot spare the
 * lease. The Standard module keeps the scan and is not asked about a pool. */
static void combined_hint_tests(void) {
    /* One scanned record: the Standard module's hint, not the combined one's. */
    setup();dual_module(KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES);add_regular('a');
    CHECK(prepare(true)==NATIVE_CACHE_SKIPPED && io.alias_reads==1u);
    CHECK(!io.opens && !io.reads && !io.canonical_reads && !io.publishes && !io.pool_checks);
    setup();add_regular('a');
    CHECK(prepare(false)==NATIVE_CACHE_READY && !last_indexed && io.opens==1u && !io.pool_checks);
    for(unsigned small=0u;small<2u;++small) {
        setup();dual_module(KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES);add_regular('a');io.pool_small=small;
        /* No alias is written for a pool the lease would starve. */
        CHECK(kui_vmu_native_cache_seed_fill(module+128u,KUI_VMU_NATIVE_CACHE_SEED_BYTES,nodes[0].wire,1024u));
        CHECK(native_cache_alias_publish(selected_image,&map,true,&package,"/Games/Test",cancelled)==!small);
        CHECK(io.alias_present==!small && io.publishes==(small?0u:1u) && io.pool_checks==1u);
        memcpy(module,before,sizeof(module));
        if(small) {
            /* The image's own alias from before the rule is not taken. */
            CHECK(native_cache_alias_path(io.alias_path,selected_image,&map,true,&package));
            memcpy(io.alias_wire,nodes[0].wire,1024u);io.alias_present=true;
        }
        io.opens=io.reads=io.closes=io.publishes=io.alias_reads=io.canonical_reads=io.pool_checks=0u;
        CHECK(prepare(true)==(small?NATIVE_CACHE_SKIPPED:NATIVE_CACHE_READY) && last_indexed==!small);
        CHECK(io.alias_reads==1u && io.pool_checks==1u && !io.opens && !io.reads && !io.publishes);
        if(small)CHECK(!memcmp(module,before,sizeof(module)));
    }
    /* An alias under the earlier name could repeat a scanned record of
     * another game: the combined module's names differ and it is not read. */
    char key[128],earlier[128];
    setup();dual_module(KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES);add_regular('a');
    CHECK(native_cache_alias_path(key,selected_image,&map,true,&package));
    earlier_alias_path(earlier,KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES);CHECK(strcmp(key,earlier));
    strcpy(io.alias_path,earlier);memcpy(io.alias_wire,nodes[0].wire,1024u);io.alias_present=true;
    CHECK(prepare(true)==NATIVE_CACHE_SKIPPED && io.alias_reads==1u && !io.opens && !io.publishes);
    /* The same record under the image's own name is the hint. */
    strcpy(io.alias_path,key);io.alias_reads=0u;
    CHECK(prepare(true)==NATIVE_CACHE_READY && last_indexed && io.alias_reads==1u && !io.opens);
    /* The Standard module's names are the earlier ones, unchanged. */
    setup();
    {
        char standard[128],normalized[KUI_GAME_LAUNCH_SETTINGS_PATH_CAP];
        CHECK(native_cache_alias_path(standard,selected_image,&map,false,&package));
        CHECK(kui_game_launch_settings_normalize(normalized,selected_image));
        const uint32_t words[]={KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH,map.boot_lba,map.boot_bytes,
            KUI_RETAIL_EXEC_ADDRESS,map.storage_transport,map.reader,0u,0u,map.gdi_crc32};
        struct kui_sha256 hash;kui_sha256_init(&hash);
        static const char domain[]="K-UI native mapping advisory alias v1";
        kui_sha256_update(&hash,domain,sizeof(domain));
        kui_sha256_update(&hash,normalized,strlen(normalized)+1u);
        for(unsigned i=0u;i<sizeof(words)/sizeof(words[0]);i++) {
            uint8_t word[4];for(unsigned k=0u;k<4u;k++)word[k]=(uint8_t)(words[i]>>(8u*k));
            kui_sha256_update(&hash,word,sizeof(word));
        }
        uint8_t value[32];char hex[65],expected[128];kui_sha256_digest(&hash,value);
        for(unsigned i=0u;i<32u;i++)snprintf(hex+2u*i,3u,"%02x",value[i]);
        CHECK(snprintf(expected,sizeof(expected),"0:/KUI/VMU/native-cache/v%u/hints/%s.nvr",
            KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH,hex)<(int)sizeof(expected));
        CHECK(!strcmp(standard,expected));
    }
    puts("PASS combined-module hints: only the image's own indexed record seeds a combined module; a scanned record, an alias under the earlier name and a record whose pool cannot spare the lease do not; the Standard module's scan and names are unchanged");
}
static void inspect_tests(void) {
    setup();add_regular('a');struct kui_vmu_native_resolution out,expected;
    mock(image,sizeof(image),&expected);memset(&out,0xa5,sizeof(out));
    CHECK(kui_vmu_native_resolution_cache_inspect_config(nodes[0].wire,1024u,&out));
    CHECK(!memcmp(&out,&expected,sizeof(out)));
    struct kui_vmu_native_resolution saved=out;nodes[0].wire[300]^=1u;
    CHECK(!kui_vmu_native_resolution_cache_inspect_config(nodes[0].wire,1024u,&out));CHECK(!memcmp(&saved,&out,sizeof(out)));
    CHECK(!kui_vmu_native_resolution_cache_inspect_config(nodes[0].wire,1023u,&out));
    CHECK(!kui_vmu_native_resolution_cache_inspect_config(nodes[0].wire,1024u,(void *)nodes[0].wire));
    CHECK(!kui_vmu_native_resolution_cache_inspect_config(nodes[0].wire,1024u,NULL));
}
static void selection_tests(void) {
    setup();CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    setup();add_regular('a');CHECK(prepare(false)==NATIVE_CACHE_READY);CHECK(io.logs==1u);
    const uint8_t *wire,*pin;struct kui_vmu_native_resolution out;
    CHECK(kui_vmu_native_cache_seed_read(module+128u,1120u,&wire,&pin));
    CHECK(kui_vmu_native_resolution_cache_replay(image,sizeof(image),load,wire,1024u,pin,&out));
    setup();add_regular('a');add_regular('b');CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    setup();add_regular('a');nodes[0].wire[200]^=1u;CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    setup();add_regular('a');nodes[0].wire[16]^=1u;seal(nodes[0].wire);CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    setup();add_regular('a');nodes[0].wire[752]=1u;seal(nodes[0].wire);CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    for(unsigned variant=0u;variant<9u;variant++) {
        setup();add_regular('a');
        if(variant==0u)nodes[0].name[0]='A';
        if(variant==1u)nodes[0].name[3]='g';
        if(variant==2u)strcpy(nodes[0].name+64u,".NVR");
        if(variant==3u)strcpy(nodes[0].name+64u,".nvr.tmp0");
        if(variant==4u)nodes[0].name[63]='\0';
        if(variant==5u)strcpy(nodes[0].name+64u,"0.nvr");
        if(variant==6u)nodes[0].attributes=AM_DIR;
        if(variant==7u)nodes[0].size=1023u;
        if(variant==8u)nodes[0].size=1025u;
        CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    }
    /* A malformed named candidate invalidates a prior selection; temporary
     * and unrelated files do not become candidates at all. */
    setup();add_regular('a');add_regular('b');nodes[1].wire[300]^=1u;CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    setup();add_regular('a');add_regular('b');strcpy(nodes[1].name,"notes.txt");CHECK(prepare(false)==NATIVE_CACHE_READY);
    setup();add_regular('a');io.directory_padding=255u;CHECK(prepare(false)==NATIVE_CACHE_READY);
    CHECK(io.reads==257u);
    setup();add_regular('a');io.directory_padding=256u;CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    CHECK(io.reads==257u);
    setup();struct kui_vmu_native_resolution record;mock(image,sizeof(image),&record);
    record.driver.image_bytes=record.heap.image_bytes=record.exits.image_bytes=768u;add(&record,'a');CHECK(prepare(false)==NATIVE_CACHE_READY);
    setup();mock(image,sizeof(image),&record);record.driver.load_address=record.heap.load=record.exits.load=load+4u;
    add(&record,'a');CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
}
static void module_tests(void) {
    struct kui_vmu_native_resolution record;
    setup();mock(image,sizeof(image),&record);record.heap.initializer_slot=record.heap.initializer_target=0u;
    record.call.return_pr=record.call.call+4u;add(&record,'a');CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    setup();mock(image,sizeof(image),&record);arena_record(&record);record.call.entry_bytes=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES;
    add(&record,'a');CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    setup();mock(image,sizeof(image),&record);arena_record(&record);record.call.entry_bytes=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES;
    add(&record,'a');dual_module(KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES);CHECK(prepare(true)==NATIVE_CACHE_SKIPPED);
    CHECK(own_alias(0u) && prepare(true)==NATIVE_CACHE_READY && last_indexed);
    setup();mock(image,sizeof(image),&record);arena_record(&record);record.call.entry_bytes=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES;
    add(&record,'a');dual_module(KUI_NATIVE_DUAL_GENERAL_LEASE_BYTES);CHECK(prepare(true)==NATIVE_CACHE_SKIPPED);
    CHECK(!own_alias(0u) && prepare(true)==NATIVE_CACHE_SKIPPED);
    setup();add_regular('a');map.reader=KUI_RETAIL_READER_ASYNC;CHECK(prepare(true)==NATIVE_CACHE_SKIPPED);
    setup();add_regular('a');dual_module(KUI_NATIVE_DUAL_GENERAL_LEASE_BYTES);CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    setup();add_regular('a');module[128u]^=1u;memcpy(before,module,sizeof(module));CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    for(unsigned variant=0u;variant<3u;variant++) {
        setup();add_regular('a');if(!variant)map.storage_transport=0u;
        if(variant==1u)map.flags|=KUI_RETAIL_IMAGE_CD;
        if(variant==2u)map.flags|=KUI_RETAIL_IMAGE_SCRAMBLED;
        CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    }
    setup();add_regular('a');CHECK(native_cache_hint_prepare(&map,false,&package,"/KUI/VMU/Game",
        "/KUI/VMU/Game/Test.gdi",NULL,logger,cancelled)==NATIVE_CACHE_SKIPPED);
    CHECK(!io.opens && !memcmp(module,before,sizeof(module)));
}
static void failure_tests(void) {
    for(unsigned variant=0u;variant<5u;variant++) {
        setup();add_regular('a');
        if(variant==0u)io.fail_open=true;
        if(variant==1u)io.fail_read_directory=true;
        if(variant==2u)io.fail_close=true;
        if(variant==3u)io.fail_read_file=true;
        if(variant==4u)io.fail_malloc=true;
        CHECK(prepare(false)==NATIVE_CACHE_SKIPPED);
    }
    for(unsigned cancel_at=1u;cancel_at<=4u;cancel_at++) {
        setup();add_regular('a');io.cancel_at=cancel_at;CHECK(prepare(false)==NATIVE_CACHE_CANCELLED);
    }
}
#if KUI_NATIVE_EXIT_RULE_FORMS
/* A record of an exit rule (family 12 to 20) gets no alias file, even where
 * the module publishes the family and K-UI holds the rule, so that the
 * admission of the record cannot be what refuses it. The same module and
 * image with a record of family 1 get their alias. */
static void exit_rule_alias_tests(void) {
    /* Family 21 also needs the module's pd 1.07 bit and K-UI's pd 1.07
     * admission, which this test does not hold; test_games_native_cache.c
     * covers its record (docs/cdda-early-sdk-pd107-spec.md 3.6). */
#if KUI_NATIVE_PD107
    const uint32_t last=KUI_VMU_NATIVE_EXIT_PD107_PAIR-1u;
#else
    const uint32_t last=KUI_VMU_NATIVE_EXIT_RULE_LAST;
#endif
    for(uint32_t family=KUI_VMU_NATIVE_EXIT_RULE_FIRST;family<=last;++family)
        for(unsigned rule=0u;rule<2u;++rule) {
            const uint32_t all=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_RULE_LAST+1u)-1u;
            const uint8_t entry[16]={'K','U','I','X','R','L','0','1',1,0,0,0,(uint8_t)all,(uint8_t)(all>>8),0,0};
            setup();memset(module,0x59,sizeof(module));
            kui_vmu_native_cache_seed_template(module+2560u);
            memcpy(module+KUI_NATIVE_EXIT_RULE_OFFSET,entry,sizeof(entry));
            dual_module(KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES);
            test_kui_exit_rule_bits=all;
            struct kui_vmu_native_resolution r;mock(image,sizeof(image),&r);
            if(rule)rule_exits(&r,family);
            uint8_t wire[1024];CHECK(kui_vmu_native_resolution_cache_encode(&r,wire,sizeof(wire)));
            CHECK(native_cache_hint_admitted(&map,true,&package,&r));
            CHECK(kui_vmu_native_cache_seed_find(module,sizeof(module))==2560u);
            CHECK(kui_vmu_native_cache_seed_fill(module+2560u,KUI_VMU_NATIVE_CACHE_SEED_BYTES,wire,1024u));
            CHECK(native_cache_alias_publish(selected_image,&map,true,&package,"/Games/Test",cancelled)==!rule);
            CHECK(io.alias_present==!rule && io.publishes==(rule?0u:1u));
            test_kui_exit_rule_bits=0u;
        }
}
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
/* The stored record's path (docs/cdda-f1-later-round-1b-spec.md 3.5): a
 * family 3 record of the second start-up form is a candidate only with bit
 * 23, the withdraw value 1 and the combined reader, as on the fresh path; a
 * first-form family 3 record and a family 2 record as before. */
static void form2_hint_tests(void) {
    for(unsigned c=0u;c<8u;c++) {
        const bool published=(c&1u)!=0u,allowed=(c&2u)!=0u,dual=(c&4u)!=0u;
        const uint32_t bits=published?KUI_NATIVE_EARLY_P2_FORM2_BIT:0u;
        const uint8_t entry[16]={'K','U','I','X','R','L','0','1',1,0,0,0,
            (uint8_t)bits,(uint8_t)(bits>>8),(uint8_t)(bits>>16),(uint8_t)(bits>>24)};
        setup();memset(module,0x59,sizeof(module));
        kui_vmu_native_cache_seed_template(module+2560u);
        memcpy(module+KUI_NATIVE_EXIT_RULE_OFFSET,entry,sizeof(entry));
        dual_module(KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES);
        test_kui_early_p2_form2_allowed=allowed;
        struct kui_vmu_native_resolution r;mock(image,sizeof(image),&r);
        r.driver.family=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1;
        r.call.call=load+0x100u;r.call.load=r.call.call-2u;r.call.return_pr=r.call.call+4u;
        r.layout.initializer_call=r.call.call+0x28u;
        CHECK(kui_native_reader_admits_sdk_proof(module,sizeof(module),dual,&r)==(published && allowed && dual));
        CHECK(native_cache_hint_admitted(&map,dual,&package,&r)==(published && allowed && dual));
        /* The first form's shape on the same driver: as before. */
        r.call.load=r.call.call-12u;r.layout.initializer_call=r.call.call+26u;
        CHECK(kui_native_reader_admits_sdk_proof(module,sizeof(module),dual,&r));
        /* A family 2 record with its load 2 bytes before its call: as before. */
        r.driver.family=KUI_VMU_NATIVE_FAMILY_EARLY_V1;r.call.load=r.call.call-2u;
        CHECK(kui_native_reader_admits_sdk_proof(module,sizeof(module),dual,&r));
    }
    test_kui_early_p2_form2_allowed=true;
    puts("PASS the second start-up form on the stored record's path: bit 23, the withdraw value 1 and the combined "
        "reader only; first-form and family 2 records as before");
}
#endif
static void stale_hint_tests(void) {
    setup();add_regular('a');CHECK(prepare(false)==NATIVE_CACHE_READY);
    CHECK(native_cache_alias_publish("/Games/Test/Test.gdi",&map,false,&package,"/Games/Test",cancelled));
    const uint8_t *wire,*pin;struct kui_vmu_native_resolution out;
    CHECK(kui_vmu_native_cache_seed_read(module+128u,1120u,&wire,&pin));
    image[500]^=1u;memset(&out,0xa5,sizeof(out));struct kui_vmu_native_resolution saved=out;
    io.opens=io.reads=io.closes=io.publishes=0u;
    CHECK(prepare(false)==NATIVE_CACHE_READY && last_indexed && !io.reads);
    /* Same bytes/load and a valid canonical record are deliberately not
     * sufficient: actual stage replay hashes the newly loaded image. */
    CHECK(!kui_vmu_native_resolution_cache_replay(image,sizeof(image),load,wire,1024u,pin,&out));
    CHECK(!memcmp(&saved,&out,sizeof(out)));
    uint8_t fresh[1024];memset(fresh,0xa5,sizeof(fresh));
    /* Exercise the stage's next operation with the actual full detector.
     * This authored image has no SDK: rediscovery refuses it safely. */
    CHECK(!kui_vmu_native_resolution_cache_build(image,sizeof(image),load,fresh,sizeof(fresh),&out));
    CHECK(!memcmp(&saved,&out,sizeof(out)));for(unsigned i=0u;i<sizeof(fresh);i++)CHECK(fresh[i]==0xa5u);
}
static void indexed_hint_tests(void) {
    char key[128],same[128],other[128];
    setup();CHECK(native_cache_alias_path(key,"/Games/Test/Test.gdi",&map,false,&package));
    CHECK(native_cache_alias_path(same,"0:\\games\\TEST\\test.GDI",&map,false,&package));
    CHECK(!strcmp(key,same) && strstr(key,"/v8/hints/") && strlen(key)<120u);
    for(unsigned field=0u;field<6u;field++) {
        struct kui_retail_manifest changed=map;
        if(field==0u)++changed.boot_lba;
        if(field==1u)++changed.boot_bytes;
        if(field==2u)++changed.storage_transport;
        if(field==3u)++changed.reader;
        if(field==4u)++changed.gdi_crc32;
        const char *selected=field==5u?"/Games/Other/Test.gdi":"/Games/Test/Test.gdi";
        CHECK(native_cache_alias_path(other,selected,&changed,false,&package) && strcmp(key,other));
    }
    strcpy(other,"unchanged");CHECK(!native_cache_alias_path(other,"/Games/../Test.gdi",&map,false,&package));
    CHECK(!strcmp(other,"unchanged"));
    dual_module(KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES);
    CHECK(native_cache_alias_path(key,"/Games/Test/Test.gdi",&map,true,&package));
    dual_module(KUI_NATIVE_DUAL_GENERAL_LEASE_BYTES);
    CHECK(native_cache_alias_path(other,"/Games/Test/Test.gdi",&map,true,&package) && strcmp(key,other));
    CHECK(native_cache_alias_path(other,"/Games/Test/Test.gdi",&map,false,&package) && strcmp(key,other));

    /* First discovery keeps the complete original bounded directory scan.
     * The next identical image uses one advisory file regardless of size. */
    setup();add_regular('a');io.directory_padding=255u;
    CHECK(prepare(false)==NATIVE_CACHE_READY && !last_indexed && io.reads==257u && io.canonical_reads==1u);
    CHECK(native_cache_alias_publish("/Games/Test/Test.gdi",&map,false,&package,"/Games/Test",cancelled));
    CHECK(io.publishes==1u && io.alias_present && !memcmp(io.alias_wire,nodes[0].wire,1024u));
    io.opens=io.reads=io.closes=io.publishes=io.alias_reads=io.canonical_reads=0u;
    io.directory_padding=10000u; /* Direct indexing is independent of scan limits. */
    CHECK(prepare(false)==NATIVE_CACHE_READY && last_indexed);
    CHECK(io.alias_reads==1u && !io.canonical_reads && !io.reads && !io.publishes);
    CHECK(native_cache_alias_publish("/Games/Test/Test.gdi",&map,false,&package,"/Games/Test",cancelled));
    CHECK(!io.publishes); /* A defensive publisher call still cannot rewrite unchanged bytes. */

    /* Malformed or incompatible alias bytes cannot change fallback policy. */
    for(unsigned fault=0u;fault<4u;fault++) {
        setup();add_regular('a');CHECK(prepare(false)==NATIVE_CACHE_READY);
        CHECK(native_cache_alias_publish("/Games/Test/Test.gdi",&map,false,&package,"/Games/Test",cancelled));
        if(fault==0u)io.alias_wire[300]^=1u;
        if(fault==1u)io.fail_alias_read=true;
        if(fault==2u)io.alias_path[0]='1';
        if(fault==3u) {
            struct kui_vmu_native_resolution record;mock(image,sizeof(image),&record);
            record.driver.image_bytes=record.heap.image_bytes=record.exits.image_bytes=1280u;
            CHECK(kui_vmu_native_resolution_cache_encode(&record,io.alias_wire,sizeof(io.alias_wire)));
        }
        io.opens=io.reads=io.closes=io.publishes=0u;
        CHECK(prepare(false)==NATIVE_CACHE_READY && !last_indexed && io.opens==1u && io.reads==2u);
    }
    for(unsigned fault=0u;fault<3u;fault++) {
        setup();add_regular('a');CHECK(prepare(false)==NATIVE_CACHE_READY);
        uint8_t saved[sizeof(module)];memcpy(saved,module,sizeof(saved));
        io.fail_publish=fault==0u;io.fail_directories=fault==1u;
        if(fault==2u){io.cancel_checks=0u;io.cancel_at=1u;}
        CHECK(!native_cache_alias_publish("/Games/Test/Test.gdi",&map,false,&package,"/Games/Test",cancelled));
        CHECK(!io.alias_present && !memcmp(saved,module,sizeof(saved)));
    }
    puts("PASS indexed native hints: canonical path/extent/epoch/class/lease keys,257-directory-call old control versus one direct read/no writes, unchanged NVR bytes, bad-alias fallback and failed publication");
}
/* The old production predicate discarded every reclaimed-program record
 * before the stage could check it. Keep that exact predicate as a control. */
#include "fixtures/native-hint-length-original.inc"
static void prefix_candidate_tests(void) {
    setup();struct kui_vmu_native_resolution record,out;mock(image,sizeof(image),&record);
    map.boot_bytes=sizeof(image)+512u;add(&record,'a');
    CHECK(!native_cache_hint_admitted_original(&map,false,&package,&record));
    CHECK(native_cache_hint_admitted(&map,false,&package,&record));
    CHECK(prepare(false)==NATIVE_CACHE_READY);
    CHECK(native_cache_alias_publish("/Games/Test/Test.gdi",&map,false,&package,"/Games/Test",cancelled));
    io.opens=io.reads=io.closes=io.publishes=io.alias_reads=io.canonical_reads=0u;
    CHECK(prepare(false)==NATIVE_CACHE_READY && last_indexed);
    const uint8_t *wire,*pin;CHECK(kui_vmu_native_cache_seed_read(module+128u,1120u,&wire,&pin));
    /* No reviewed suffix exists in this generated full source. The actual
     * lifetime proof keeps it whole, and exact-length replay must reject the
     * smaller advisory record. A source truncation cannot manufacture a
     * reviewed suffix; changing the hashed prefix also causes a SHA miss. */
    uint8_t full[sizeof(image)+512u];memcpy(full,image,sizeof(image));memset(full+sizeof(image),0,512u);
    size_t program=0u;CHECK(kui_vmu_native_program_extent(full,sizeof(full),load,&program) && program==sizeof(full));
    CHECK(!kui_vmu_native_resolution_cache_replay(full,program,load,wire,1024u,pin,&out));
    CHECK(kui_vmu_native_program_extent(full,sizeof(full)-1u,load,&program) && program==sizeof(full)-1u);
    CHECK(!kui_vmu_native_resolution_cache_replay(full,program,load,wire,1024u,pin,&out));
    full[500]^=1u;CHECK(!kui_vmu_native_resolution_cache_replay(full,sizeof(image),load,wire,1024u,pin,&out));
    record.driver.image_bytes=record.heap.image_bytes=record.exits.image_bytes=map.boot_bytes+1u;
    CHECK(!native_cache_hint_admitted(&map,false,&package,&record));
    puts("PASS shorter advisory record: old production equality rejects; shared directory/index selection succeeds; fresh full lifetime/length/SHA checks still reject unproved truncation and changed prefix");
}
static void actual_rediscovery(const char *path) {
    FILE *file=fopen(path,"rb");CHECK(file);CHECK(!fseek(file,0,SEEK_END));long length=ftell(file);CHECK(length>0);
    rewind(file);uint8_t *boot=malloc((size_t)length);CHECK(boot);CHECK(fread(boot,1,(size_t)length,file)==(size_t)length);CHECK(!fclose(file));
    size_t bytes;CHECK(kui_vmu_native_program_extent(boot,(size_t)length,load,&bytes));
    struct kui_vmu_native_resolution record,out;uint8_t fresh[1024];
    CHECK(kui_vmu_native_resolution_cache_build(boot,bytes,load,fresh,sizeof(fresh),&record));
    uint8_t proof_pin[32];CHECK(kui_vmu_native_resolution_cache_record_digest(fresh,sizeof(fresh),proof_pin));
    CHECK(kui_vmu_native_resolution_cache_replay(boot,bytes,load,fresh,sizeof(fresh),proof_pin,&out));
    /* A GUI candidate does not authorize the source's lifetime or prefix.
     * Reexecute the real stage's extent then exact-length/SHA boundary. */
    boot[0x200u]^=1u;size_t changed_extent=0u;
    if(kui_vmu_native_program_extent(boot,(size_t)length,load,&changed_extent))
        CHECK(!kui_vmu_native_resolution_cache_replay(boot,changed_extent,load,fresh,sizeof(fresh),proof_pin,&out));
    boot[0x200u]^=1u;
    if((size_t)length-bytes==0x8000u) {
        boot[(size_t)length-1u]^=1u;
        CHECK(!kui_vmu_native_program_extent(boot,(size_t)length,load,&changed_extent));
        boot[(size_t)length-1u]^=1u;
    }
    setup();map.boot_bytes=(uint32_t)length;
    CHECK(native_cache_hint_admitted(&map,true,&package,&record)==
        (record.heap.family!=KUI_VMU_NATIVE_HEAP_ARENA));
    if(bytes!=(size_t)length)CHECK(!native_cache_hint_admitted_original(&map,false,&package,&record));
    record.driver.image_sha256[0]^=1u;add(&record,'a');
    if(!record.heap.initializer_slot || record.heap.family==KUI_VMU_NATIVE_HEAP_ARENA) {
        dual_module(record.heap.family==KUI_VMU_NATIVE_HEAP_ARENA?record.call.entry_bytes:KUI_NATIVE_DUAL_GENERAL_LEASE_BYTES);
        /* A combined module's hint is the image's alias: here one that holds
         * a record of other bytes, which the stage must reject below. */
        CHECK(native_cache_alias_path(io.alias_path,selected_image,&map,true,&package));
        memcpy(io.alias_wire,nodes[0].wire,1024u);io.alias_present=true;
        CHECK(prepare(true)==NATIVE_CACHE_READY && last_indexed);
    } else CHECK(prepare(false)==NATIVE_CACHE_READY);
    const uint8_t *wire,*pin;CHECK(kui_vmu_native_cache_seed_read(module+128u,1120u,&wire,&pin));
    size_t fresh_bytes=0u;CHECK(kui_vmu_native_program_extent(boot,(size_t)length,load,&fresh_bytes) && fresh_bytes==bytes);
    CHECK(!kui_vmu_native_resolution_cache_replay(boot,fresh_bytes,load,wire,1024u,pin,&out));
    CHECK(kui_vmu_native_resolution_cache_build(boot,bytes,load,fresh,sizeof(fresh),&out));
    uint8_t expected[32];digest(boot,bytes,expected);CHECK(!memcmp(out.driver.image_sha256,expected,32u));
    printf("PASS actual advisory source: full_source_bytes=%lu freshly_proved_program_bytes=%lu; old equality refused shorter configuration; fresh extent/length/SHA, changed-prefix and suffix refusal retained\n",
        (unsigned long)length,(unsigned long)bytes);free(boot);
}
static void actual_module_slot(const char *path) {
    FILE *file=fopen(path,"rb");CHECK(file);CHECK(!fseek(file,0,SEEK_END));long total=ftell(file);CHECK(total>64);
    rewind(file);uint8_t *envelope=malloc((size_t)total);CHECK(envelope);
    CHECK(fread(envelope,1,(size_t)total,file)==(size_t)total && !fclose(file));
    CHECK(!memcmp(envelope,"KUIRUN1\0",8u) && get32(envelope+12u)==64u);
    size_t bytes=get32(envelope+16u);CHECK(bytes==(size_t)total-64u);
    CHECK(kui_crc32(0,envelope,60u)==get32(envelope+60u));
    CHECK(kui_crc32(0,envelope+64u,bytes)==get32(envelope+32u));
    uint8_t *payload=envelope+64u,*original=malloc(bytes);CHECK(original);memcpy(original,payload,bytes);
    size_t slot=kui_vmu_native_cache_seed_find(payload,bytes);CHECK(slot!=SIZE_MAX);
    bool dual=kui_native_dual_descriptor_find(payload,bytes,NULL)==1;
    setup();add_regular('a');package=(struct kui_runtime_image){.data=payload,.info={.payload_bytes=(uint32_t)bytes}};
    map.reader=dual?KUI_RETAIL_READER_ASYNC:KUI_RETAIL_READER_STANDARD;
    bool indexed=false;
    if(dual) {
        /* No scan for a combined module: the launcher's fresh check seeds it. */
        CHECK(native_cache_hint_prepare(&map,dual,&package,"/Games/Test","/Games/Test/Test.gdi",
            &indexed,logger,cancelled)==NATIVE_CACHE_SKIPPED && !indexed && !memcmp(payload,original,bytes));
        CHECK(kui_vmu_native_cache_seed_fill(payload+slot,KUI_VMU_NATIVE_CACHE_SEED_BYTES,nodes[0].wire,1024u));
    } else CHECK(native_cache_hint_prepare(&map,dual,&package,"/Games/Test","/Games/Test/Test.gdi",
        &indexed,logger,cancelled)==NATIVE_CACHE_READY && !indexed);
    CHECK(native_cache_alias_publish("/Games/Test/Test.gdi",&map,dual,&package,"/Games/Test",cancelled));
    memcpy(payload+slot,original+slot,KUI_VMU_NATIVE_CACHE_SEED_BYTES);
    io.opens=io.reads=io.closes=io.publishes=io.alias_reads=io.canonical_reads=0u;
    CHECK(native_cache_hint_prepare(&map,dual,&package,"/Games/Test","/Games/Test/Test.gdi",
        &indexed,logger,cancelled)==NATIVE_CACHE_READY && indexed);
    CHECK(io.alias_reads==1u && !io.opens && !io.reads && !io.canonical_reads && !io.publishes);
    CHECK(!memcmp(payload,original,slot));
    CHECK(!memcmp(payload+slot+KUI_VMU_NATIVE_CACHE_SEED_BYTES,original+slot+KUI_VMU_NATIVE_CACHE_SEED_BYTES,
        bytes-slot-KUI_VMU_NATIVE_CACHE_SEED_BYTES));
    printf("PASS actual native module %.12s advisory slot: %s; only its existing seed changed in RAM, indexed hit one read/no writes\n",
        envelope+40u,path);
    free(original);free(envelope);
}
int main(int argc,char **argv) {
    inspect_tests();tail_reader_capability();extended_reader_capability();overlapping_hint();combined_hint_tests();selection_tests();module_tests();failure_tests();stale_hint_tests();indexed_hint_tests();prefix_candidate_tests();
#if KUI_NATIVE_EXIT_RULE_FORMS
    exit_rule_alias_tests();
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
    form2_hint_tests();
#endif
    bool modules=argc>1 && !strcmp(argv[1],"--modules");
    if(modules) {CHECK(argc>2);for(int i=2;i<argc;i++)actual_module_slot(argv[i]);}
    else if(argc>1)actual_rediscovery(argv[1]);
    printf("Native mapping hints: %u checks passed%s\n",checks,argc>1?(modules?
        " including actual packaged module slots":" including successful actual-image rediscovery"):"");return 0;
}
