/* SPDX-License-Identifier: GPL-3.0-only */
/* A completed ordinary reader preflight can preserve its *positive* result.
 * This record is local configuration, like the VMU mapping configuration.
 * Bind the complete source (including reclaimed suffixes), detector and
 * module to the checksummed record. Cached length/extent is meaningful only
 * after that binding matches; the current prefix bytes still have to replay.
 * The detached stage independently checks lifetime, image and live ownership.
 * No failed discovery or choice of standalone reader is ever persisted. */
#if KUI_NATIVE_LAYOUT_RULES && !KUI_NATIVE_EXIT_RULES
#error "The layout rules run beside the exit rules in K-UI's launch check"
#endif
/* syMalloc2.01 (docs/cdda-e1-allocator-spec.md 3.2) runs beside the layout
 * rules in K-UI's launch check; its records have keys of their own. */
#if defined(KUI_NATIVE_HEAP_V201) && KUI_NATIVE_HEAP_V201 && KUI_NATIVE_LAYOUT_RULES
#define NATIVE_REPEAT_HEAP_V201 1
#else
#define NATIVE_REPEAT_HEAP_V201 0
#if KUI_NATIVE_HEAP_V201_ALLOWED
#error "syMalloc2.01 records are allowed only in K-UI's launch check with the layout rules"
#endif
#endif
/* pd 1.09 (docs/cdda-early-sdk-spec.md 3.4) runs beside syMalloc2.01 in
 * K-UI's launch check; its records have keys of their own. */
#if defined(KUI_NATIVE_EARLY_SDK_DISCOVERY) && KUI_NATIVE_EARLY_SDK_DISCOVERY && NATIVE_REPEAT_HEAP_V201
#define NATIVE_REPEAT_EARLY_SDK 1
#else
#define NATIVE_REPEAT_EARLY_SDK 0
#if defined(KUI_NATIVE_EARLY_SDK_ALLOWED) && KUI_NATIVE_EARLY_SDK_ALLOWED
#error "pd 1.09 records are allowed only in K-UI's launch check with its discovery and syMalloc2.01"
#endif
#endif
/* pd 1.07 (docs/cdda-early-sdk-pd107-spec.md 3.6) runs beside pd 1.09 in
 * K-UI's launch check; its records have keys of their own. */
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY && NATIVE_REPEAT_EARLY_SDK
#define NATIVE_REPEAT_PD107 1
#define NATIVE_REPEAT_PD107_ARG(x) ,x
#else
#define NATIVE_REPEAT_PD107 0
#define NATIVE_REPEAT_PD107_ARG(x)
#if defined(KUI_NATIVE_PD107_ALLOWED) && KUI_NATIVE_PD107_ALLOWED
#error "pd 1.07 records are allowed only in K-UI's launch check with its discovery and pd 1.09's"
#endif
#endif
#if defined(KUI_NATIVE_VIVA_STACK) && KUI_NATIVE_VIVA_STACK
#if !(defined(KUI_NATIVE_VIVA_START) && KUI_NATIVE_VIVA_START)
#error "Viva's top stack is Viva's start row's (docs/cdda-viva-stack-spec.md 3)"
#endif
#include "kui/native_viva_stack.h"
#endif
struct native_repeat_record {
    uint8_t key[32],seal[32],wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
};
#if NATIVE_REPEAT_EARLY_SDK
/* The key with the pd 1.09 record's text where early_sdk is set; the key
 * below is this one without it. */
static void native_repeat_key_text(uint8_t key[32],const uint8_t image_hash[32],
#else
static void native_repeat_key(uint8_t key[32],const uint8_t image_hash[32],
#endif
    const struct kui_retail_manifest *map,const struct kui_runtime_image *package,bool dual
#if KUI_NATIVE_EXIT_RULES
    ,bool proof,bool start_row
#endif
#if KUI_NATIVE_LAYOUT_RULES
    ,uint32_t layout_rule
#endif
#if NATIVE_REPEAT_HEAP_V201
    ,bool heap_v201
#endif
#if NATIVE_REPEAT_EARLY_SDK
    ,bool early_sdk
#endif
    NATIVE_REPEAT_PD107_ARG(bool pd107)
    ) {
    /* Bump the format domain for incompatible lifetime/receipt semantics,
     * even if the underlying NVR detector and module did not change. */
    static const char domain[]="K-UI complete native reader proof v1";
    const uint32_t identity[]={KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH,map->boot_bytes,
        KUI_RETAIL_EXEC_ADDRESS,map->storage_transport,map->reader,dual?native_cache_dual_lease(package):0u,
        package->info.payload_bytes,package->info.memory_bytes,package->info.crc32};
    struct kui_sha256 hash;kui_sha256_init(&hash);
    kui_sha256_update(&hash,domain,sizeof(domain));
#if KUI_NATIVE_EXIT_RULES
#if defined(KUI_NATIVE_DIRECT_TAIL) && KUI_NATIVE_DIRECT_TAIL
    /* Older and withdrawn GUIs must never find a shortened record under
     * the ordinary whole-image key, even when the reader is unchanged. */
    if(!native_cache_cart_route && kui_native_direct_tail_allowed(package->data,package->info.payload_bytes,dual) &&
       kui_native_direct_tail_image(map->boot_bytes,image_hash)) {
        static const char direct_tail[]="DIRECT32 six-byte suffix 1";
        kui_sha256_update(&hash,direct_tail,sizeof(direct_tail));
    }
#endif
    /* A record through the data-word proof has its own key: the domain with
     * this text added. Only a K-UI with the proof reads it. */
    static const char data_word[]="data-word proof 1";
#if KUI_NATIVE_LAYOUT_RULES
    /* A record whose layout came from a rule pass (docs/cdda-groups-c-d-study.md,
     * Round D-1) has a key of its own that names the proof and the rule. */
    static const char rule_d2[]="layout rule D2 1",rule_d1[]="layout rule D1 1";
    /* Round 3 (docs/cdda-groups-b-d-after-e1-study.md): D3's and D4's own
     * texts. */
    static const char rule_d3[]="layout rule D3 1",rule_d4[]="layout rule D4 1";
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
    /* Group E round 1 (docs/cdda-group-e-round-1-spec.md 3.4): D9's own
     * text. */
    static const char rule_d9[]="layout rule D9 1";
#endif
    if(proof || layout_rule)kui_sha256_update(&hash,data_word,sizeof(data_word));
    if(layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D2)kui_sha256_update(&hash,rule_d2,sizeof(rule_d2));
    else if(layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D3)kui_sha256_update(&hash,rule_d3,sizeof(rule_d3));
    else if(layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D4)kui_sha256_update(&hash,rule_d4,sizeof(rule_d4));
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
    else if(layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D9)kui_sha256_update(&hash,rule_d9,sizeof(rule_d9));
#endif
#if KUI_NATIVE_MH2_LAYOUT
    else if(layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D11)
        kui_sha256_update(&hash,"layout rule D11 1",sizeof("layout rule D11 1"));
#endif
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
    else if(layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_R14)
        kui_sha256_update(&hash,"layout rule R14 1",sizeof("layout rule R14 1"));
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
    else if(layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D16)
        kui_sha256_update(&hash,"layout rule D16 1",sizeof("layout rule D16 1"));
#endif
    else if(layout_rule)kui_sha256_update(&hash,rule_d1,sizeof(rule_d1));
#if NATIVE_REPEAT_HEAP_V201
    /* A syMalloc2.01 record: this text after the proof's. Never with a
     * layout rule: no read asks for that key. */
    static const char heap_v201_text[]="allocator syMalloc 2.01 1";
    if(heap_v201)kui_sha256_update(&hash,heap_v201_text,sizeof(heap_v201_text));
#endif
#if NATIVE_REPEAT_EARLY_SDK
    /* A pd 1.09 record (driver family 4): this text after the proof's.
     * Never with a layout rule, a start-up row or syMalloc2.01: no read
     * asks for those keys. */
    static const char early_sdk_text[]="controller pd 1.09 1";
    if(early_sdk)kui_sha256_update(&hash,early_sdk_text,sizeof(early_sdk_text));
#if defined(KUI_NATIVE_TWIN_START) && KUI_NATIVE_TWIN_START
    /* A twin start-up row's record (docs/cdda-early-sdk-leftovers-spec.md
     * 3.5): its own key. The number is the table's version: a stored
     * record is replayed without these checks, so a change to a listed
     * row's values raises it. */
    static const char twin_text[]="twin start-up row 1";
    if(early_sdk && kui_vmu_native_twin_start_row(image_hash,map->boot_bytes))
        kui_sha256_update(&hash,twin_text,sizeof(twin_text));
#endif
#endif
#if NATIVE_REPEAT_PD107
    /* A pd 1.07 record (driver family 5, heap family 7 or exit family 21):
     * this text after the proof's and pd 1.09's. Never with a layout rule,
     * a start-up row, syMalloc2.01 or pd 1.09: no read asks for those keys. */
    static const char pd107_text[]="pd 1.07 1";
    if(pd107)kui_sha256_update(&hash,pd107_text,sizeof(pd107_text));
#endif
#else
    if(proof)kui_sha256_update(&hash,data_word,sizeof(data_word));
#endif
#if KUI_NATIVE_ISLAND_PAIR
    if(proof && kui_vmu_native_exit_pair_image(image_hash,map->boot_bytes))
        kui_sha256_update(&hash,"literal pool pair 1",sizeof("literal pool pair 1"));
#endif
    /* A record through a reviewed start-up pool row (docs/cdda-f1-pool-table.md,
     * 7.4): this text after every other. Always asked with proof set. The
     * number is the table's version: a stored record is replayed without
     * proving the call again, so a change to a listed row's values raises
     * it. Adding or removing a row needs no change. */
    static const char start_row_text[]="start-up pool row 1";
    if(start_row)kui_sha256_update(&hash,start_row_text,sizeof(start_row_text));
#if defined(KUI_NATIVE_VIVA_STACK) && KUI_NATIVE_VIVA_STACK
    /* docs/cdda-viva-stack-spec.md 2: Viva's record with the top stack's
     * pool size has a key of its own. Only Viva's image hash asks for it:
     * no other program's key changes. */
    static const char viva_stack_text[]="viva top stack 1";
    if(kui_native_viva_stack_image(image_hash,map->boot_bytes))
        kui_sha256_update(&hash,viva_stack_text,sizeof(viva_stack_text));
#endif
#endif
    /* Give each title route its own key, keeping existing CART records. */
    static const char cart_route_text[]="CART lease route 1";
    if(native_cache_cart_route)kui_sha256_update(&hash,cart_route_text,sizeof(cart_route_text));
    static const char exp_route_text[]="Expendable lease route 1";
    if(native_cache_exp_route)kui_sha256_update(&hash,exp_route_text,sizeof(exp_route_text));
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
    /* A stored record is replayed without the checks that only this route
     * runs (round B2's exits, docs/cdda-b2-build.md): a change to one of
     * them raises this number. */
    static const char b1_route_text[]="B1 arena route 1";
    if(native_cache_b1_route)kui_sha256_update(&hash,b1_route_text,sizeof(b1_route_text));
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
    static const char pd202_route_text[]="pd 2.02 route 1";
    if(native_cache_pd202_route)kui_sha256_update(&hash,pd202_route_text,sizeof(pd202_route_text));
#endif
    kui_sha256_update(&hash,image_hash,32u);
    kui_sha256_update(&hash,package->info.build,sizeof(package->info.build));
    for(unsigned i=0u;i<sizeof(identity)/sizeof(identity[0]);++i) {
        uint8_t word[4];
        for(unsigned j=0u;j<4u;++j)word[j]=(uint8_t)(identity[i]>>(8u*j));
        kui_sha256_update(&hash,word,sizeof(word));
    }
    kui_sha256_digest(&hash,key);
}
#if NATIVE_REPEAT_EARLY_SDK
static void native_repeat_key(uint8_t key[32],const uint8_t image_hash[32],
    const struct kui_retail_manifest *map,const struct kui_runtime_image *package,bool dual,
    bool proof,bool start_row,uint32_t layout_rule,bool heap_v201) {
    native_repeat_key_text(key,image_hash,map,package,dual,proof,start_row,layout_rule,heap_v201,false
        NATIVE_REPEAT_PD107_ARG(false));
}
#endif
#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && KUI_NATIVE_ZERO_TAIL_STORE
#if !NATIVE_REPEAT_HEAP_V201 || !(defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL)
#error "S3's key is a zero-tail row record's (docs/cdda-s3-zero-tail-store-spec.md 3.2)"
#endif
/* Keep prefix records out of older GUIs' lookups. The input already
 * binds the complete image, reader, layout and start-row version. */
static void native_repeat_tail_key(uint8_t key[32],const uint8_t row_key[32]) {
    static const char domain[]="K-UI zero-tail row record 1";
    struct kui_sha256 hash;kui_sha256_init(&hash);
    kui_sha256_update(&hash,domain,sizeof(domain));
    kui_sha256_update(&hash,row_key,32u);
    kui_sha256_digest(&hash,key);
}
#endif
static void native_repeat_seal(const struct native_repeat_record *record,uint8_t digest[32]) {
    struct kui_sha256 hash;kui_sha256_init(&hash);
    kui_sha256_update(&hash,record->key,sizeof(record->key));
    kui_sha256_update(&hash,record->wire,sizeof(record->wire));
    kui_sha256_digest(&hash,digest);
}
static void native_repeat_path(char path[120],const uint8_t key[32]) {
    char hex[65];kui_hex(key,32u,hex);
    snprintf(path,120,"0:/KUI/GMCACHE/%s.nvr",hex);
}
/* image_hash and marks were both computed from this private boot allocation
 * in this invocation. For a reclaimed suffix, hash exactly the program
 * prefix, resuming from its final 64 KiB checkpoint where available. */
static bool native_cache_replay_program(const uint8_t *boot,size_t source_bytes,size_t program_bytes,
    const struct kui_sha256_prefix *marks,const uint8_t image_hash[32],struct native_cache_workspace *work) {
    uint8_t prefix[32];const uint8_t *digest=image_hash;
    if(program_bytes!=source_bytes) {
        size_t rehashed=0u;
        KUI_SMASH_TIME_SPAN(prefix_sha,KUI_SMASH_UI_EXEC_SHA);
        bool valid=kui_sha256_prefix_digest(marks,boot,program_bytes,prefix,&rehashed);
        KUI_SMASH_TIME_END(prefix_sha);
        if(!valid)return false;
        kui_smash_launch_timing_add(KUI_SMASH_UI_EXEC_SHA_BYTES,rehashed);
        digest=prefix;
    }
    return kui_vmu_native_resolution_cache_replay_hashed(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,
        work->wire,sizeof(work->wire),work->digest,digest,&work->resolution);
}
#ifndef KUI_NATIVE_GMCACHE_LIST
#define KUI_NATIVE_GMCACHE_LIST 0
#endif
#if KUI_NATIVE_GMCACHE_LIST
/* K2 (docs/kui-launch-prep-speed-spec.md 5): where more than one name can be
 * asked, one listing of 0:/KUI/GMCACHE first. A record's name is 64 hex
 * digits and .nvr; each listed one, in any letter case, sets the bit of its
 * key's first 15 bits. A clear bit is a name f_stat would not find, so its
 * read fails as today without a card access. No map (NULL): ask the card. */
enum {GMCACHE_MAP_BYTES=4096};
/* A test's seam: a name the map answered without the card. */
#ifndef NATIVE_REPEAT_SKIPPED
#define NATIVE_REPEAT_SKIPPED(key) ((void)(key))
#endif
static uint8_t *native_repeat_listed;
static unsigned native_repeat_skipped;
static int native_repeat_nibble(char c) {
    if(c>='0' && c<='9')return c-'0';
    if(c>='a' && c<='f')return c-'a'+10;
    if(c>='A' && c<='F')return c-'A'+10;
    return -1;
}
static void native_repeat_list(void) {
    free(native_repeat_listed);native_repeat_listed=NULL;native_repeat_skipped=0u;
    uint8_t *listed=calloc(GMCACHE_MAP_BYTES,1u);
    if(!listed)return;
    DIR dir;FILINFO info;
    FRESULT result=f_opendir(&dir,"0:/KUI/GMCACHE");
    /* No folder: every name is absent, as f_stat answers today. */
    if(result==FR_NO_PATH || result==FR_NO_FILE) {native_repeat_listed=listed;return;}
    if(result!=FR_OK) {free(listed);return;}
    bool known=true;
    while(known) {
        if(f_readdir(&dir,&info)!=FR_OK) {known=false;break;}
        const char *name=info.fname;
        if(!name[0])break;
        size_t length=0u;
        /* FatFs folds names before it compares them; a name outside ASCII
         * leaves the map unknown rather than miss one f_stat would find. */
        for(;name[length];length++) if((unsigned char)name[length]>=0x80u) known=false;
        if(!known || length!=68u || name[64]!='.' || (name[65]|0x20)!='n' || (name[66]|0x20)!='v' ||
           (name[67]|0x20)!='r')continue;
        unsigned first=0u;bool hex=true;
        for(unsigned i=0;i<64u;i++) {
            const int nibble=native_repeat_nibble(name[i]);
            if(nibble<0) {hex=false;break;}
            if(i<4u)first=first<<4|(unsigned)nibble;
        }
        if(hex) {first>>=1;listed[first>>3]|=(uint8_t)(1u<<(first&7u));}
    }
    if(f_closedir(&dir)!=FR_OK)known=false;
    if(known)native_repeat_listed=listed;
    else free(listed);
}
static unsigned native_repeat_unlist(bool *listed) {
    *listed=native_repeat_listed!=NULL;
    free(native_repeat_listed);native_repeat_listed=NULL;
    return native_repeat_skipped;
}
#endif
static bool native_repeat_read(struct native_repeat_record *record,const uint8_t key[32],
    const uint8_t *boot,const struct kui_retail_manifest *map,const struct kui_runtime_image *package,
    bool dual,const struct kui_sha256_prefix *marks,const uint8_t image_hash[32],
    struct native_cache_workspace *work) {
#if KUI_NATIVE_GMCACHE_LIST
    if(native_repeat_listed) {
        const unsigned bit=(unsigned)key[0]<<7|key[1]>>1;
        if(!(native_repeat_listed[bit>>3]>>(bit&7u)&1u)) {
            NATIVE_REPEAT_SKIPPED(key);++native_repeat_skipped;return false;
        }
    }
#endif
    char path[120];native_repeat_path(path,key);
    if(!native_cache_read_bytes(path,record,sizeof(*record)) || memcmp(record->key,key,32u))return false;
    uint8_t seal[32];native_repeat_seal(record,seal);
    if(memcmp(record->seal,seal,32u) ||
       !kui_vmu_native_resolution_cache_inspect_config(record->wire,sizeof(record->wire),&work->resolution) ||
       !kui_vmu_native_resolution_cache_record_digest(record->wire,sizeof(record->wire),work->digest))return false;
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J
    /* The stage always rechecks the zero tail. Reject a V8J prefix record
     * here as well if a changed tail is presented under a new sealed key.
     * image_hash is already available from the mandatory full-file pass. */
    if(work->resolution.exits.family==KUI_VMU_NATIVE_EXIT_V8J) {
        static const uint8_t whole[32]={
            0x3a,0x25,0x5b,0x47,0x7b,0x78,0xbb,0xd5,0xe3,0x29,0xbf,0x00,0xf2,0xf7,0xc8,0x48,
            0x2e,0x69,0xe4,0x35,0x26,0x37,0xf6,0xe5,0x67,0x4b,0x5a,0xb8,0xef,0x33,0xe3,0x99};
        if(map->boot_bytes!=3556324u || memcmp(image_hash,whole,32u))return false;
    }
#endif
    const size_t bytes=work->resolution.driver.image_bytes;
    const bool arena=work->resolution.heap.family==KUI_VMU_NATIVE_HEAP_ARENA;
    if(!bytes || bytes>map->boot_bytes || work->resolution.driver.load_address!=KUI_RETAIL_EXEC_ADDRESS ||
       (!dual && (arena || !work->resolution.heap.initializer_slot)) ||
       (arena && native_cache_dual_lease(package)!=work->resolution.call.entry_bytes))return false;
    memcpy(work->wire,record->wire,sizeof(work->wire));
    return native_cache_replay_program(boot,map->boot_bytes,bytes,marks,image_hash,work);
}
/* Called only after the current launch has consumed its fresh CRC and its
 * source files are closed. Failure is a cold repeat, never a launch failure. */
static inline void native_repeat_publish(const struct native_repeat_record *record,kui_log_fn log,kui_cancel_fn cancel) {
    if(!record || native_cache_cancelled(cancel))return;
    struct native_repeat_record *check=malloc(sizeof(*check));
    if(!check)return;
    char path[120];native_repeat_path(path,record->key);
    bool valid=native_cache_ensure_directory("0:/KUI") && native_cache_ensure_directory("0:/KUI/GMCACHE") &&
        native_cache_publish_bytes(path,record,check,sizeof(*record),cancel,record->key);
    if(!valid && log)log("Native reader mapping could not be saved; next launch will check it again");
    free(check);
}
