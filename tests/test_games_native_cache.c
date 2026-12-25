/* SPDX-License-Identifier: GPL-3.0-only */
/* Actual frontend include, actual seed/cache codecs and detector; bounded
 * fake file/image I/O injects failures at publication boundaries. */
#if KUI_NATIVE_EXIT_RULES
/* K-UI's own exit rule bits are a variable here, so that a test can drop
 * one, as K-UI does to withdraw a rule. */
#include <stdint.h>
static uint32_t test_kui_exit_rule_bits;
#define KUI_NATIVE_EXIT_RULE_KUI_BITS test_kui_exit_rule_bits
/* K-UI's data-word proof switch, a variable here so that a test can turn
 * it off as K-UI's recipe would (docs/cdda-data-word-proof.md). */
#include <stdbool.h>
static bool test_kui_data_word_proof=true;
#define KUI_NATIVE_DATA_WORD_PROOF test_kui_data_word_proof
/* K-UI's start-up pool rows switch (docs/cdda-f1-pool-table.md, 7.4), a
 * variable here so that a test can turn it off as K-UI's recipe would. */
static bool test_kui_start_rows=true;
#define KUI_NATIVE_START_ROWS test_kui_start_rows
#if KUI_NATIVE_HEAP_V201
/* K-UI's syMalloc2.01 withdraw value (docs/cdda-e1-allocator-spec.md 3.2),
 * a variable here so that a test can set it to 0 as K-UI's recipe would. */
static bool test_kui_heap_v201_allowed=true;
#define KUI_NATIVE_HEAP_V201_ALLOWED test_kui_heap_v201_allowed
#endif
#if defined(KUI_NATIVE_EARLY_SDK_DISCOVERY) && KUI_NATIVE_EARLY_SDK_DISCOVERY
/* K-UI's pd 1.09 withdraw value (docs/cdda-early-sdk-spec.md 3.4), a
 * variable here so that a test can set it to 0 as K-UI's recipe would. */
static bool test_kui_early_sdk_allowed=true;
#define KUI_NATIVE_EARLY_SDK_ALLOWED test_kui_early_sdk_allowed
#endif
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
/* K-UI's pd 1.07 withdraw value (docs/cdda-early-sdk-pd107-spec.md 3.6),
 * a variable here so that a test can set it to 0 as K-UI's recipe would. */
static bool test_kui_pd107_allowed=true;
#define KUI_NATIVE_PD107_ALLOWED test_kui_pd107_allowed
/* K-UI's withdraw value for pd 1.07's RAM-end tolerance
 * (docs/cdda-early-sdk-pd107-round-3-spec.md 3.4), the same way. */
static bool test_kui_pd107_ram_end_allowed=true;
#define KUI_NATIVE_PD107_RAM_END_ALLOWED test_kui_pd107_ram_end_allowed
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
/* K-UI's withdraw value for the zero-tail rows
 * (docs/cdda-f1-later-round-1-spec.md 3.5), the same way; a value given
 * on the command line is its start. */
#ifdef KUI_NATIVE_ZERO_TAIL_ALLOWED
static bool test_kui_zero_tail_allowed=KUI_NATIVE_ZERO_TAIL_ALLOWED;
#undef KUI_NATIVE_ZERO_TAIL_ALLOWED
#else
static bool test_kui_zero_tail_allowed=true;
#endif
#define KUI_NATIVE_ZERO_TAIL_ALLOWED test_kui_zero_tail_allowed
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
/* K-UI's withdraw value for the call rows
 * (docs/cdda-f1-later-round-2-spec.md 3.4), the same way; a value given on
 * the command line is its start. */
#ifdef KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED
static bool test_kui_heap_restart_call_allowed=KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED;
#undef KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED
#else
static bool test_kui_heap_restart_call_allowed=true;
#endif
#define KUI_NATIVE_HEAP_RESTART_CALL_ALLOWED test_kui_heap_restart_call_allowed
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
/* K-UI's withdraw value for the second start-up form's records
 * (docs/cdda-f1-later-round-1b-spec.md 3.5), the same way; a value given on
 * the command line is its start. */
#ifdef KUI_NATIVE_EARLY_P2_FORM2_ALLOWED
static bool test_kui_early_p2_form2_allowed=KUI_NATIVE_EARLY_P2_FORM2_ALLOWED;
#undef KUI_NATIVE_EARLY_P2_FORM2_ALLOWED
#else
static bool test_kui_early_p2_form2_allowed=true;
#endif
#define KUI_NATIVE_EARLY_P2_FORM2_ALLOWED test_kui_early_p2_form2_allowed
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
/* K-UI's withdraw value for the late programs
 * (docs/cdda-f1-later-round-3-spec.md 3.3), the same way; a value given on
 * the command line is its start. */
#ifdef KUI_NATIVE_LATE_ROUTE_ALLOWED
static bool test_kui_late_route_allowed=KUI_NATIVE_LATE_ROUTE_ALLOWED;
#undef KUI_NATIVE_LATE_ROUTE_ALLOWED
#else
static bool test_kui_late_route_allowed=true;
#endif
#define KUI_NATIVE_LATE_ROUTE_ALLOWED test_kui_late_route_allowed
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* K-UI's withdraw value for the DIRECT32 restart rows
 * (docs/cdda-f1-later-round-2b-spec.md 3.6), the same way; a value given on
 * the command line is its start. */
#ifdef KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED
static bool test_kui_heap_restart_direct_allowed=KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED;
#undef KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED
#else
static bool test_kui_heap_restart_direct_allowed=true;
#endif
#define KUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED test_kui_heap_restart_direct_allowed
#endif
/* K-UI's layout rule D3 withdraw value (docs/cdda-groups-b-d-after-e1-study.md,
 * commit 8), a variable here so that a test can set it to 0. */
static bool test_kui_layout_unaligned_allowed=true;
#define KUI_NATIVE_LAYOUT_UNALIGNED_ALLOWED test_kui_layout_unaligned_allowed
#endif
#define main resolution_cache_codec_main
#include "test_vmu_native_resolution_cache.c"
#undef main
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
#include "native_early_p2_form2_image.h"
#endif
#define KUI_PROBE_H
typedef void (*kui_log_fn)(const char *,...);
typedef bool (*kui_cancel_fn)(void);
#include <stdarg.h>
#include "kui/runtime.h"
#include "kui/retail_image.h"
#include "kui/retail_loader_layout.h"
#include "kui/vmu_native_cache_seed.h"
#include "kui/native_dual_reader.h"
#include "kui/sha256_prefix.h"

typedef unsigned UINT;
typedef unsigned FRESULT;
enum {FR_OK,FR_NO_FILE,FR_NO_PATH,FR_EXIST,FR_DISK_ERR,FR_DENIED};
enum {AM_DIR=16u,FA_READ=1u,FA_WRITE=2u,FA_CREATE_NEW=4u};
typedef struct {size_t fsize;unsigned fattrib;char fname[256];} FILINFO;
typedef struct {unsigned node;size_t at;} FIL;
struct fake_node {char path[128];uint8_t data[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES+64u];size_t size;bool directory,exists;};
static struct fake_node disk[20];
/* Twelve standard lookups plus up to five zero-tail keys. */
enum {GMCACHE_NAMES=20};
static struct {
    const uint8_t *boot;size_t bytes;unsigned reads,opens,closed,writes,syncs,renames,unlinks,builds,replays,logs;
    unsigned cancel_checks,cancel_at,allocation_at,allocation_also,allocations,stats,mkdirs;
    unsigned fail,cancel_when;bool cancelled;
    const uint8_t *runtime_boot;size_t runtime_bytes,source_sha_bytes;
    size_t forced_program_bytes;
    uint32_t forced_pool,forced_pool_bytes;
    unsigned source_sha_calls,extent_calls,vmu_path_lookups;
    /* A zero-tail row's prefix for the authored program (0: none listed),
     * and the row table's lookups. */
    size_t zero_tail_prefix;unsigned zero_tail_lookups;
    bool authored_resolution,fail_extent;
    /* The second start-up form (docs/cdda-f1-later-round-1b-spec.md 3.5):
     * the record the proof gives the authored program (0: the mock's). */
    unsigned form2;
    /* A program read in pieces: the piece (from 1) whose read fails or is
     * cancelled, and the largest piece seen. */
    unsigned fail_piece,cancel_piece,largest_piece;
    /* Exit rules: the family whose rule alone admits the authored program
     * (0: an ordinary program), and the bits the launch check handed over. */
    uint32_t rule_family,rules_seen;unsigned rule_builds;
    /* The data-word proof: the family a program gets only through it (0:
     * none), and whether the launch check asked for it. */
    uint32_t proof_family;bool proof_seen;
    /* The layout rules: the rule that alone finds the authored program's
     * layout (0: none), and whether the builder was asked for its passes. */
    uint32_t layout_rule;bool layout_seen;
    /* Layout rule D3: whether the builder was asked for its pass. */
    bool unaligned_seen;
    /* syMalloc2.01: whether the authored program has only a 2.01 allocator
     * (and needs the data-word proof beside it), and whether the builder
     * was asked for the 2.01 scan. */
    bool allocator,allocator_proof,allocator_seen;
    /* The start-up pool rows: whether the authored program is a listed row
     * image (only a row gives its record, through the proof), whether the
     * builder was handed the rows' flag, and the card's GMCACHE lookups. */
    bool start_row,rows_seen;
    /* pd 1.09: whether the authored program has only a family-4 driver
     * (and needs the data-word proof beside it), and whether the builder
     * was handed the pd 1.09 flag. */
    bool controller,controller_proof,early_seen;
    /* pd 1.07: whether the authored program has only a family-5 driver and
     * a syMalloc 1.01 allocator (and needs the data-word proof beside
     * them), and whether the builder was handed the pd 1.07 flag. */
    bool pd107,pd107_proof,pd107_seen,pd107_exit21,pd107_wrapper;
    unsigned gmcache_stats;char gmcache[GMCACHE_NAMES][120];bool gmcache_frozen;
    /* K2: the names the listing answered without the card. */
    unsigned gmcache_skipped;size_t gmcache_read_bytes;
} io;
/* K2's listing (docs/kui-launch-prep-speed-spec.md 5): how the fake folder
 * answers, kept across launches. fold: f_stat and f_open compare names as
 * FatFs does, ignoring ASCII case. */
struct fake_dir {
    unsigned open_error,close_error,fail_at,extra,name_count,opens,reads,closes;
    const char *names[4];bool fold;
};
static struct fake_dir dirfx;
void __real_kui_sha256_update(struct kui_sha256 *,const void *,size_t);
void __wrap_kui_sha256_update(struct kui_sha256 *sha,const void *data,size_t bytes) {
    uintptr_t at=(uintptr_t)data,first=(uintptr_t)io.runtime_boot;
    if(io.runtime_boot && at>=first && at-first<=io.runtime_bytes && bytes<=io.runtime_bytes-(at-first)) {
        io.source_sha_bytes+=bytes;++io.source_sha_calls;
    }
    __real_kui_sha256_update(sha,data,bytes);
}
enum {FAIL_NONE,FAIL_OPEN,FAIL_WRITE,FAIL_SHORT,FAIL_SYNC,FAIL_CLOSE,FAIL_READBACK,FAIL_RENAME,FAIL_MKDIR,
    FAIL_BOOT_READ,FAIL_BOOT_CANCEL};
static bool same_name(const char *a,const char *b) {
    if(!dirfx.fold)return !strcmp(a,b);
    for(;*a && *b;a++,b++) {
        const char x=*a>='A' && *a<='Z'?(char)(*a+32):*a,y=*b>='A' && *b<='Z'?(char)(*b+32):*b;
        if(x!=y)return false;
    }
    return *a==*b;
}
static int node_find(const char *path) {
    if(!strncmp(path,"0:/KUI/VMU",10u) && (!path[10] || path[10]=='/'))++io.vmu_path_lookups;
    for(unsigned i=0;i<20u;i++) if(disk[i].exists && same_name(disk[i].path,path)) return (int)i;
    return -1;
}
static unsigned node_add(const char *path,bool directory) {
    int existing=node_find(path);if(existing>=0) return (unsigned)existing;
    for(unsigned i=0;i<20u;i++) if(!disk[i].exists) {
        memset(&disk[i],0,sizeof(disk[i]));CHECK(strlen(path)<sizeof(disk[i].path));
        strcpy(disk[i].path,path);disk[i].exists=true;disk[i].directory=directory;return i;
    }
    CHECK(false);return 0;
}
static FRESULT f_stat(const char *path,FILINFO *out) {
    ++io.stats;
    if(!strncmp(path,"0:/KUI/GMCACHE/",15u) && !io.gmcache_frozen) {
        if(io.gmcache_stats<GMCACHE_NAMES)snprintf(io.gmcache[io.gmcache_stats],sizeof(io.gmcache[0]),"%s",path);
        ++io.gmcache_stats;
    }
    int n=node_find(path);if(n<0) return FR_NO_FILE;
    *out=(FILINFO){.fsize=disk[n].size,.fattrib=disk[n].directory?AM_DIR:0u};return FR_OK;
}
static FRESULT f_open(FIL *f,const char *path,unsigned flags) {
    if((flags&FA_WRITE) && io.fail==FAIL_OPEN) return FR_DENIED;
    int n=node_find(path);
    if(flags&FA_CREATE_NEW) {if(n>=0) return FR_EXIST;n=(int)node_add(path,false);}
    if(n<0 || disk[n].directory) return FR_NO_FILE;
    *f=(FIL){(unsigned)n,0};++io.opens;
    if((flags&FA_WRITE) && io.cancel_when==2u) io.cancelled=true;
    return FR_OK;
}
static FRESULT f_read(FIL *f,void *out,UINT size,UINT *got) {
    if(io.fail==FAIL_READBACK && strstr(disk[f->node].path,".tmp")) {*got=0;return FR_DISK_ERR;}
    if(strstr(disk[f->node].path,".tmp") && io.cancel_when==6u) io.cancelled=true;
    size_t take=disk[f->node].size-f->at;if(take>size) take=size;
    if(!strncmp(disk[f->node].path,"0:/KUI/GMCACHE/",15u))io.gmcache_read_bytes+=take;
    memcpy(out,disk[f->node].data+f->at,take);f->at+=take;*got=(UINT)take;return FR_OK;
}
static FRESULT f_write(FIL *f,const void *in,UINT size,UINT *put) {
    ++io.writes;CHECK(strstr(disk[f->node].path,".tmp"));CHECK(f->at+size<=sizeof(disk[0].data));
    if(io.cancel_when==3u) io.cancelled=true;
    if(io.fail==FAIL_WRITE) {*put=0;return FR_DISK_ERR;}
    UINT take=io.fail==FAIL_SHORT?size-1u:size;
    memcpy(disk[f->node].data+f->at,in,take);f->at+=take;disk[f->node].size=f->at;*put=take;return FR_OK;
}
static FRESULT f_sync(FIL *f) {
    (void)f;++io.syncs;if(io.cancel_when==4u) io.cancelled=true;
    return io.fail==FAIL_SYNC?FR_DISK_ERR:FR_OK;
}
static FRESULT f_close(FIL *f) {
    ++io.closed;
    if(strstr(disk[f->node].path,".tmp") && io.cancel_when==5u) io.cancelled=true;
    return io.fail==FAIL_CLOSE && strstr(disk[f->node].path,".tmp")?FR_DISK_ERR:FR_OK;
}
static FRESULT f_mkdir(const char *path) {
    ++io.mkdirs;
    if(io.cancel_when==1u) io.cancelled=true;
    if(io.fail==FAIL_MKDIR) return FR_DENIED;
    if(node_find(path)>=0) return FR_EXIST;
    (void)node_add(path,true);return FR_OK;
}
static FRESULT f_unlink(const char *path) {
    ++io.unlinks;int n=node_find(path);if(n<0) return FR_NO_FILE;
    if(!strstr(path,".tmp") && io.cancel_when==7u) io.cancelled=true;
    CHECK(!disk[n].directory);disk[n].exists=false;return FR_OK;
}
static FRESULT f_rename(const char *from,const char *to) {
    ++io.renames;if(io.fail==FAIL_RENAME) return FR_DISK_ERR;
    CHECK(node_find(to)<0);int n=node_find(from);CHECK(n>=0 && !disk[n].directory);
    CHECK(strstr(from,".tmp") && strstr(to,".nvr"));strcpy(disk[n].path,to);
    if(io.cancel_when==8u) io.cancelled=true;
    return FR_OK;
}
#if defined(KUI_NATIVE_GMCACHE_LIST) && KUI_NATIVE_GMCACHE_LIST
/* The folder's entries: the card's nodes directly under it, then dirfx's
 * synthetic record names, then its own names. */
typedef struct {unsigned at,extra,named;bool open;} DIR;
static FRESULT f_opendir(DIR *dir,const char *path) {
    CHECK(!strcmp(path,"0:/KUI/GMCACHE"));++dirfx.opens;
    if(dirfx.open_error)return dirfx.open_error;
    bool found=false;
    for(unsigned i=0;i<20u;i++) if(disk[i].exists && (!strcmp(disk[i].path,path) ||
        !strncmp(disk[i].path,"0:/KUI/GMCACHE/",15u)))found=true;
    if(!found && !dirfx.extra && !dirfx.name_count)return FR_NO_PATH;
    *dir=(DIR){0u,0u,0u,true};return FR_OK;
}
static FRESULT f_readdir(DIR *dir,FILINFO *info) {
    CHECK(dir->open);++dirfx.reads;
    if(dirfx.fail_at && dirfx.reads==dirfx.fail_at)return FR_DISK_ERR;
    memset(info,0,sizeof(*info));
    for(;dir->at<20u;dir->at++) {
        const struct fake_node *node=&disk[dir->at];
        if(!node->exists || strncmp(node->path,"0:/KUI/GMCACHE/",15u) || strchr(node->path+15,'/'))continue;
        snprintf(info->fname,sizeof(info->fname),"%s",node->path+15);
        info->fsize=node->size;info->fattrib=node->directory?AM_DIR:0u;dir->at++;return FR_OK;
    }
    if(dir->extra<dirfx.extra) {
        /* A record name no launch asks for: 64 hex digits from a counter. */
        uint32_t x=0x9e3779b9u*(++dir->extra);
        for(unsigned i=0;i<64u;i++) {x=x*1664525u+1013904223u;info->fname[i]="0123456789abcdef"[x>>28];}
        memcpy(info->fname+64,".nvr",5u);info->fsize=KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES;return FR_OK;
    }
    if(dir->named<dirfx.name_count)snprintf(info->fname,sizeof(info->fname),"%s",dirfx.names[dir->named++]);
    return FR_OK;
}
static FRESULT f_closedir(DIR *dir) {
    CHECK(dir->open);dir->open=false;++dirfx.closes;return dirfx.close_error;
}
/* A name the listing answered: f_stat would not have found it. */
static void fixture_repeat_skipped(const uint8_t key[32]) {
    char path[120],hex[65];
    for(unsigned i=0;i<32u;i++)snprintf(hex+2u*i,3u,"%02x",key[i]);
    snprintf(path,sizeof(path),"0:/KUI/GMCACHE/%s.nvr",hex);
    CHECK(node_find(path)<0);
    if(!io.gmcache_frozen) {
        if(io.gmcache_stats<GMCACHE_NAMES)snprintf(io.gmcache[io.gmcache_stats],sizeof(io.gmcache[0]),"%s",path);
        ++io.gmcache_stats;
    }
    ++io.gmcache_skipped;
}
#define NATIVE_REPEAT_SKIPPED(key) fixture_repeat_skipped(key)
#endif
enum kui_game_result kui_game_image_read(const struct kui_game_image *image,uint32_t lba,
    unsigned count,enum kui_game_sector_format format,void *out,size_t capacity) {
    (void)image;CHECK(lba>=100u && count && format==KUI_GAME_SECTOR_MODE1 && capacity==(size_t)count*2048u);
    size_t at=(size_t)(lba-100u)*2048u;CHECK(at<io.bytes);++io.reads;
    if(count!=(io.bytes+2047u)/2048u || lba!=100u) {
        /* Pieces, in order and without a gap: every one but the last is 16
         * sectors, and the last ends with the program. */
        CHECK(at==(size_t)(io.reads-1u)*16u*2048u && count<=16u);
        CHECK(count==16u || at+(size_t)count*2048u>=io.bytes);
        if(count>io.largest_piece)io.largest_piece=count;
        if(io.reads==io.fail_piece)return KUI_GAME_IO;
        if(io.reads==io.cancel_piece)return KUI_GAME_CANCELLED;
    } else {
        io.runtime_boot=out;io.runtime_bytes=io.bytes;
        if(io.fail==FAIL_BOOT_READ)return KUI_GAME_IO;
        if(io.fail==FAIL_BOOT_CANCEL)return KUI_GAME_CANCELLED;
    }
    /* A piece's last sector is padded with bytes that are not the program's. */
    size_t n=io.bytes-at;if(n>capacity)n=capacity;
    memset(out,io.largest_piece?0xee:0,capacity);memcpy(out,io.boot+at,n);
    return KUI_GAME_OK;
}
static bool fixture_replay_hashed(const void *image,size_t bytes,uint32_t address,const void *wire,size_t wire_bytes,
    const uint8_t pin[32],const uint8_t fresh[32],struct kui_vmu_native_resolution *out) {
    uint8_t expected[32];digest(io.boot,bytes,expected);CHECK(!memcmp(expected,fresh,sizeof(expected)));
    ++io.replays;return kui_vmu_native_resolution_cache_replay_hashed(image,bytes,address,wire,wire_bytes,pin,fresh,out);
}
static bool fixture_extent(const void *image,size_t bytes,uint32_t address,size_t *program_bytes) {
    ++io.extent_calls;
    if(io.fail_extent)return false;
    if(io.forced_program_bytes) {
        CHECK(io.forced_program_bytes<bytes);*program_bytes=io.forced_program_bytes;return true;
    }
    return kui_vmu_native_program_extent(image,bytes,address,program_bytes);
}
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
/* The second start-up form in K-UI's launch check
 * (docs/cdda-f1-later-round-1b-spec.md 3.5): an authored program with that
 * form (tests/native_early_p2_form2_image.h) through the data-word proof.
 * The test's seam makes its record family 3 of the second form, its call
 * and pool the closed form's, so that the real replay proves it again; or a
 * first-form family 3 record, or a family 2 record, for today's answers. */
enum {FORM2_SECOND=1u,FORM2_FIRST=2u,FORM2_FAMILY2=3u};
static void form2_record_fixture(struct kui_vmu_native_resolution *r,const void *image,size_t n) {
    if(io.form2==FORM2_FAMILY2) {
        r->driver.family=KUI_VMU_NATIVE_FAMILY_EARLY_V1;r->call.call=load+0x100u;r->call.load=r->call.call-2u;
        r->call.return_pr=r->call.call+4u;return;
    }
    r->driver.family=KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1;r->driver.lock_cell=F2_LOCK;
    if(io.form2==FORM2_FIRST) {
        r->call.call=load+0x100u;r->call.load=r->call.call-12u;r->call.return_pr=r->call.call+4u;
        r->layout.initializer_call=r->call.call+26u;return;
    }
    uint32_t f[6];CHECK(kui_vmu_native_early_p2_form2_call(image,n,&r->driver,f));
    r->heap.initializer_slot=f[0];r->heap.initializer_target=f[1];
    r->call.load=f[2];r->call.call=f[3];r->call.return_pr=f[3]+4u;r->call.entry_begin=f[4];r->call.entry_bytes=f[5];
    r->layout.initializer_call=f[3]+0x28u;
}
#endif
/* The default run supplies authored SDK metadata for this small generated
 * image. With an original executable the actual full detector is used. */
static bool fixture_build_prefixed(const void *image,size_t bytes,uint32_t address,void *wire,
    size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *marks) {
    ++io.builds;
    if(io.authored_resolution) {
        mock(image,bytes,out);
        if(io.forced_pool) {
            out->call.entry_begin=io.forced_pool;
            out->call.entry_bytes=io.forced_pool_bytes?io.forced_pool_bytes:0x100000u;
        }
        return kui_vmu_native_resolution_cache_encode(out,wire,wire_bytes);
    }
    return kui_vmu_native_resolution_cache_build_prefixed(image,bytes,address,wire,wire_bytes,out,marks);
}
#if KUI_NATIVE_EXIT_RULES
/* A program that only an exit rule admits: without that rule's bit the
 * builder refuses it, as today's check does; with it the record is the
 * rule's family, kind 6. */
static bool fixture_build_rules(const void *image,size_t bytes,uint32_t address,void *wire,
    size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *marks,uint32_t rules) {
    /* The rows' flag is no rule bit: the builder takes it off first. */
    if(rules&KUI_VMU_NATIVE_RESOLUTION_START_ROWS)io.rows_seen=true;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_START_ROWS;
    io.rules_seen=rules;++io.rule_builds;
    if(io.authored_resolution && io.rule_family) {
        ++io.builds;
        if(!(rules&KUI_VMU_NATIVE_EXIT_RULE_BIT(io.rule_family)))return false;
        mock(image,bytes,out);rule_exits(out,io.rule_family);
        if(io.forced_pool) {
            out->call.entry_begin=io.forced_pool;
            out->call.entry_bytes=io.forced_pool_bytes?io.forced_pool_bytes:0x100000u;
        }
        return kui_vmu_native_resolution_cache_encode(out,wire,wire_bytes);
    }
    if(io.authored_resolution)return fixture_build_prefixed(image,bytes,address,wire,wire_bytes,out,marks);
    ++io.builds;
    return kui_vmu_native_resolution_cache_build_rules(image,bytes,address,wire,wire_bytes,out,marks,rules);
}
#define kui_vmu_native_resolution_cache_build_rules fixture_build_rules
/* A program only the data-word proof admits: refused without its bit (or
 * without a rule bit beside it); with it the record of its family. */
static bool fixture_build_proof(const void *image,size_t bytes,uint32_t address,void *wire,
    size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *marks,uint32_t rules,
    bool *proof) {
    if(proof)*proof=false;
    if(rules&KUI_VMU_NATIVE_RESOLUTION_START_ROWS)io.rows_seen=true;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_START_ROWS;
    io.proof_seen=(rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF)!=0u;
    /* A zero-tail file: only its prefix has a call, as for the four
     * (docs/cdda-f1-later-round-1-spec.md 3.1); over the whole file the
     * builder finds none. */
    if(io.zero_tail_prefix && bytes!=io.zero_tail_prefix) {++io.builds;return false;}
    /* A listed row image: only the row gives its call, with the rows' flag
     * beside the proof's bit and a rule bit; the record is a proof record. */
    if(io.authored_resolution && io.start_row && !io.layout_rule) {
        io.rules_seen=rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF;++io.rule_builds;++io.builds;
        if(!io.rows_seen || !io.proof_seen || !io.rules_seen)return false;
        mock(image,bytes,out);
        if(io.forced_pool) {
            out->call.entry_begin=io.forced_pool;
            out->call.entry_bytes=io.forced_pool_bytes?io.forced_pool_bytes:0x100000u;
        }
        if(proof)*proof=true;
        return kui_vmu_native_resolution_cache_encode(out,wire,wire_bytes);
    }
    rules&=~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF;
    if(io.authored_resolution && io.proof_family) {
        io.rules_seen=rules;++io.rule_builds;++io.builds;
        if(!io.proof_seen || !rules ||
           (io.proof_family>=KUI_VMU_NATIVE_EXIT_RULE_FIRST &&
            !(rules&KUI_VMU_NATIVE_EXIT_RULE_BIT(io.proof_family))))return false;
        mock(image,bytes,out);
        if(io.proof_family>=KUI_VMU_NATIVE_EXIT_RULE_FIRST)rule_exits(out,io.proof_family);
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
        if(io.form2)form2_record_fixture(out,image,bytes);
#endif
        if(io.forced_pool) {
            out->call.entry_begin=io.forced_pool;
            out->call.entry_bytes=io.forced_pool_bytes?io.forced_pool_bytes:0x100000u;
        }
        if(proof)*proof=true;
        return kui_vmu_native_resolution_cache_encode(out,wire,wire_bytes);
    }
    return fixture_build_rules(image,bytes,address,wire,wire_bytes,out,marks,rules);
}
#define kui_vmu_native_resolution_cache_build_proof fixture_build_proof
#if KUI_NATIVE_LAYOUT_RULES
/* A program whose layout only a layout rule finds (docs/cdda-groups-c-d-study.md,
 * Round D-1): the builder runs the rule passes only with the proof's bit
 * beside a rule bit; then the record, and the rule named. */
static bool fixture_build_layout(const void *image,size_t bytes,uint32_t address,void *wire,
    size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *marks,uint32_t rules,
    bool *proof,uint32_t *layout_rule) {
    if(layout_rule)*layout_rule=0u;
    if(rules&KUI_VMU_NATIVE_RESOLUTION_START_ROWS)io.rows_seen=true;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_START_ROWS;
    /* D3's flag (round 3) is no rule bit: the builder takes it off. */
    io.unaligned_seen=(rules&KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED)!=0u;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED;
    io.layout_seen=(rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF) &&
        (rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF);
    if(io.authored_resolution && io.layout_rule) {
        if(proof)*proof=false;
        io.proof_seen=(rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF)!=0u;
        io.rules_seen=rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF;++io.rule_builds;++io.builds;
        if(!io.layout_seen || (io.start_row && !io.rows_seen))return false;
        mock(image,bytes,out);
        if(io.layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D3 || io.layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D4) {
            /* D3's and D4's passes only with their flag; the record is the
             * uniform form with raw buffers 3 and 1 mod 4, rounded up as
             * the SDK does. */
            if(!io.unaligned_seen)return false;
            struct kui_vmu_native_layout *l=&out->layout;
            l->rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48;l->inputs=1u;
            l->input_values[0]=UINT32_C(0x8c0f0a07);l->indices[0]=UINT32_C(0x8c0fca25);
            l->rx_base=((l->input_values[0]+31u)&~31u)|0xa0000000u;
            l->tx_base=((l->indices[0]+31u)&~31u)|0xa0000000u;
        }
        if(io.forced_pool) {
            out->call.entry_begin=io.forced_pool;
            out->call.entry_bytes=io.forced_pool_bytes?io.forced_pool_bytes:0x100000u;
        }
        if(layout_rule)*layout_rule=io.layout_rule;
        /* A row image whose layout a rule found (Monaco: D2). */
        if(proof)*proof=io.start_row;
        return kui_vmu_native_resolution_cache_encode(out,wire,wire_bytes);
    }
    return fixture_build_proof(image,bytes,address,wire,wire_bytes,out,marks,rules,proof);
}
#define kui_vmu_native_resolution_cache_build_layout fixture_build_layout
#if KUI_NATIVE_HEAP_V201
/* A syMalloc2.01 record: family 5, layout 3, with geometry that passes the
 * record's metadata check, a slot and a direct start-up call. */
static void v201_heap(struct kui_vmu_native_resolution *r) {
    struct kui_vmu_native_heap *h=&r->heap;
    const uint32_t at=h->load+0x100u,sentinel=UINT32_C(0x8c200000);
    h->family=KUI_VMU_NATIVE_HEAP_V201;h->layout=KUI_VMU_NATIVE_HEAP_LAYOUT_V201;
    h->initializer=at;h->initializer_target=at;h->initializer_slot=h->load+0x388u;
    h->allocate=at+0xe4u;h->release=at+0x1b0u;
    h->sentinel=sentinel;h->dispatch_cell=sentinel-4u;h->dispatch_table=h->load+0x380u;
    h->cursor_cell=sentinel+0x20u;h->begin_cell=sentinel+0x24u;
    h->bytes_cell=sentinel+0x28u;h->begin_copy_cell=sentinel+0x2cu;
    r->call.return_pr=r->call.call+2u;
}
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
/* A syMalloc 1.01 record: family 7, layout 4, with geometry that passes the
 * record's metadata check (no dispatch cell or table), a slot and a direct
 * start-up call (its JSR 8 bytes after the load; not the wrapper form). */
static void v101_heap(struct kui_vmu_native_resolution *r) {
    struct kui_vmu_native_heap *h=&r->heap;
    const uint32_t at=h->load+0x100u,sentinel=UINT32_C(0x8c200000);
    h->family=KUI_VMU_NATIVE_HEAP_V101;h->layout=KUI_VMU_NATIVE_HEAP_LAYOUT_V101;
    h->initializer=at;h->initializer_target=at;h->initializer_slot=h->load+0x388u;
    h->allocate=at+0xaau;h->release=at+0x166u;
    h->sentinel=sentinel;h->dispatch_cell=0u;h->dispatch_table=0u;
    h->cursor_cell=sentinel+0x20u;h->begin_cell=sentinel+0x24u;
    h->bytes_cell=sentinel+0x28u;h->begin_copy_cell=sentinel+0x2cu;
    r->call.call=r->call.load+8u;r->call.return_pr=r->call.call+2u;
}
#endif
/* A program whose only allocator is syMalloc2.01: the builder finds it only
 * when asked for the 2.01 scan (and, for allocator_proof, with the data-word
 * proof's bit too); then the family-5 record. */
static bool fixture_build_heap(const void *image,size_t bytes,uint32_t address,void *wire,
    size_t wire_bytes,struct kui_vmu_native_resolution *out,const struct kui_sha256_prefix *marks,uint32_t rules,
    bool *proof,uint32_t *layout_rule,bool heap_v201) {
    io.allocator_seen=heap_v201;
    if(rules&KUI_VMU_NATIVE_RESOLUTION_START_ROWS)io.rows_seen=true;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_START_ROWS;
    /* The pd 1.09 flag is no rule bit: the builder takes it off first. */
    io.early_seen=(rules&KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK)!=0u;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK;
    /* Nor is the pd 1.07 flag. */
    io.pd107_seen=(rules&KUI_VMU_NATIVE_RESOLUTION_PD107)!=0u;
    rules&=~KUI_VMU_NATIVE_RESOLUTION_PD107;
#if defined(KUI_NATIVE_PD107_DISCOVERY) && KUI_NATIVE_PD107_DISCOVERY
    /* A program whose only driver is pd 1.07's and only allocator syMalloc
     * 1.01: the family-5 and family-7 record only with the flag (and the
     * proof's bit where it needs the proof). */
    if(io.authored_resolution && io.pd107) {
        if(proof)*proof=false;
        if(layout_rule)*layout_rule=0u;
        io.proof_seen=(rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF)!=0u;
        io.rules_seen=rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF;++io.rule_builds;++io.builds;
        if(!io.pd107_seen || (io.pd107_proof && (!io.proof_seen || !io.rules_seen)))return false;
        mock(image,bytes,out);out->driver.family=KUI_VMU_NATIVE_FAMILY_PD107_V1;v101_heap(out);
        /* The wrapper form (round 4 spec 3.3): the caller's JSR, before the
         * slot's load. */
        if(io.pd107_wrapper) {out->call.call=out->call.load-0x100u;out->call.return_pr=out->call.call+2u;}
        /* A pool in RAM, clear of the program and the reader's memory: the
         * mock's own call words are not RAM, which the family-7 span rule
         * refuses. */
        out->call.entry_begin=UINT32_C(0x8c400000);out->call.entry_bytes=0x400000u;
        if(io.pd107_exit21) {
            /* Rule 21's pair: two exits 18 bytes apart, no loader. */
            if(!(rules&KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PD107_PAIR)))return false;
            out->exits.family=KUI_VMU_NATIVE_EXIT_PD107_PAIR;out->exits.count=2u;
            out->exits.entries[0]=load+0x200u;out->exits.entries[1]=load+0x212u;
            out->exits.entries[2]=out->exits.entries[3]=out->exits.exec_thunk=0u;
        }
        if(io.forced_pool) {
            out->call.entry_begin=io.forced_pool;
            out->call.entry_bytes=io.forced_pool_bytes?io.forced_pool_bytes:0x100000u;
        }
        if(proof)*proof=io.pd107_proof;
        return kui_vmu_native_resolution_cache_encode(out,wire,wire_bytes);
    }
#endif
#if defined(KUI_NATIVE_EARLY_SDK_DISCOVERY) && KUI_NATIVE_EARLY_SDK_DISCOVERY
    /* A program whose only driver is pd 1.09's: the family-4 record only
     * with the flag (and the proof's bit where it needs the proof). */
    if(io.authored_resolution && io.controller) {
        if(proof)*proof=false;
        if(layout_rule)*layout_rule=0u;
        io.proof_seen=(rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF)!=0u;
        io.rules_seen=rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF;++io.rule_builds;++io.builds;
        if(!io.early_seen || (io.controller_proof && (!io.proof_seen || !io.rules_seen)))return false;
        mock(image,bytes,out);out->driver.family=KUI_VMU_NATIVE_FAMILY_PD109_V1;
        if(io.forced_pool) {
            out->call.entry_begin=io.forced_pool;
            out->call.entry_bytes=io.forced_pool_bytes?io.forced_pool_bytes:0x100000u;
        }
        if(proof)*proof=io.controller_proof;
        return kui_vmu_native_resolution_cache_encode(out,wire,wire_bytes);
    }
#endif
    if(io.authored_resolution && io.allocator) {
        if(proof)*proof=false;
        if(layout_rule)*layout_rule=0u;
        io.proof_seen=(rules&KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF)!=0u;
        io.rules_seen=rules&~KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF;++io.rule_builds;++io.builds;
        if(!heap_v201 || (io.allocator_proof && (!io.proof_seen || !io.rules_seen)))return false;
        mock(image,bytes,out);v201_heap(out);
        if(io.forced_pool) {
            out->call.entry_begin=io.forced_pool;
            out->call.entry_bytes=io.forced_pool_bytes?io.forced_pool_bytes:0x100000u;
        }
        if(proof)*proof=io.allocator_proof;
        if(layout_rule)*layout_rule=io.layout_rule;
        return kui_vmu_native_resolution_cache_encode(out,wire,wire_bytes);
    }
    return fixture_build_layout(image,bytes,address,wire,wire_bytes,out,marks,rules,proof,layout_rule);
}
#define kui_vmu_native_resolution_cache_build_heap fixture_build_heap
#endif
#endif
#endif
static void *fixture_malloc(size_t bytes) {
    ++io.allocations;
    if(io.allocations==io.allocation_at || io.allocations==io.allocation_also) return NULL;
    return malloc(bytes);
}
#if KUI_NATIVE_EXIT_RULES
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
/* Layout rule D16's list (docs/cdda-4-wheel-thunder-study.md, section 5):
 * the authored program is listed where the test says so (test_pool_row). An
 * original program takes the table's own answer. */
#include "kui/native_pool_buffers.h"
static bool test_pool_row;
static const struct kui_native_pool_buffers *fixture_pool_buffers(size_t bytes,const uint8_t sha256[32]) {
    static const struct kui_native_pool_buffers row={0};
    uint8_t expected[32];
    if(!io.authored_resolution)return kui_native_pool_buffers_image(bytes,sha256);
    if(!test_pool_row || !sha256 || bytes!=io.bytes)return NULL;
    digest(io.boot,io.bytes,expected);return memcmp(expected,sha256,32u)?NULL:&row;
}
#define kui_native_pool_buffers_image fixture_pool_buffers
#endif
/* No authored program carries a listed digest: the listed-image test is
 * the authored program's, where the test says so. */
static bool fixture_start_row_image(const uint8_t sha256[32],uint32_t bytes) {
    uint8_t expected[32];
    if(!io.start_row || !sha256 || bytes!=(io.zero_tail_prefix?io.zero_tail_prefix:io.bytes))return false;
    digest(io.boot,bytes,expected);return !memcmp(expected,sha256,32u);
}
#define kui_vmu_native_heap_start_row_image fixture_start_row_image
#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
/* No authored program is a listed call row: the authored program is listed
 * where the test says so (test_call_row), by its whole file's digest. An
 * original program takes the table's own answer. */
static bool test_call_row;
static bool fixture_restart_call_image(const uint8_t sha256[32],uint32_t bytes) {
    uint8_t expected[32];
    if(!io.authored_resolution)return kui_vmu_native_heap_restart_call_image(sha256,bytes);
    if(!test_call_row || !sha256 || bytes!=io.bytes)return false;
    digest(io.boot,io.bytes,expected);return !memcmp(expected,sha256,32u);
}
#define kui_vmu_native_heap_restart_call_image fixture_restart_call_image
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
/* No authored program is a listed zero-tail file: the row's prefix is the
 * test's, given for the authored program's whole file only. An original
 * program takes the table's own answer. */
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
static bool fixture_start_row_extent(const void *image,size_t n,uint32_t address,
    const struct kui_sha256_prefix *marks,size_t *out) {
    ++io.zero_tail_lookups;
    if(!io.authored_resolution)return kui_vmu_native_heap_start_row_extent(image,n,address,marks,out);
    (void)marks;
#else
static bool fixture_start_row_extent(const void *image,size_t n,uint32_t address,size_t *out) {
    ++io.zero_tail_lookups;
    if(!io.authored_resolution)return kui_vmu_native_heap_start_row_extent(image,n,address,out);
#endif
    if(!io.zero_tail_prefix || !image || !out || n!=io.bytes || address!=load || memcmp(image,io.boot,n))return false;
    *out=io.zero_tail_prefix;return true;
}
#define kui_vmu_native_heap_start_row_extent fixture_start_row_extent
#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && KUI_NATIVE_ZERO_TAIL_STORE
static bool fixture_start_row_whole(size_t n) {
    if(!io.authored_resolution)return kui_vmu_native_heap_start_row_whole(n);
    return io.zero_tail_prefix && io.bytes==n;
}
static bool fixture_start_row_prefix(size_t n,const uint8_t sha256[32],size_t bytes) {
    if(!io.authored_resolution)return kui_vmu_native_heap_start_row_prefix(n,sha256,bytes);
    return fixture_start_row_whole(n) && bytes==io.zero_tail_prefix && fixture_start_row_image(sha256,bytes);
}
#define kui_vmu_native_heap_start_row_whole fixture_start_row_whole
#define kui_vmu_native_heap_start_row_prefix fixture_start_row_prefix
#endif
#endif
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
/* The late table's seam (host builds only): no authored program is a
 * listed late program; the authored program is listed where the test says
 * so (test_late_row), by its whole file's digest. An original program takes
 * the table's own answer. */
#include "kui/native_sdk_sci_late.h"
static bool test_late_row;
static unsigned late_lookups;
static bool fixture_late_row(const uint8_t sha256[32],uint32_t bytes) {
    uint8_t expected[32];
    ++late_lookups;
    if(!io.authored_resolution)return kui_native_sdk_sci_late_row(sha256,bytes);
    if(!test_late_row || !sha256 || bytes!=io.bytes)return false;
    digest(io.boot,io.bytes,expected);return !memcmp(expected,sha256,32u);
}
#define kui_native_sdk_sci_late_row fixture_late_row
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* The DIRECT32 restart rows' seam (host builds only): no authored program
 * is a listed row; the authored program is listed where the test says so
 * (test_direct_row), by its whole file's digest. An original program takes
 * the table's own answer. */
static bool test_direct_row;
static bool fixture_restart_direct_image(const uint8_t sha256[32],uint32_t bytes) {
    uint8_t expected[32];
    if(!io.authored_resolution)return kui_vmu_native_heap_restart_direct_image(sha256,bytes);
    if(!test_direct_row || !sha256 || bytes!=io.bytes)return false;
    digest(io.boot,io.bytes,expected);return !memcmp(expected,sha256,32u);
}
#define kui_vmu_native_heap_restart_direct_image fixture_restart_direct_image
#endif
#define kui_vmu_native_resolution_cache_build_prefixed fixture_build_prefixed
#define kui_vmu_native_resolution_cache_replay_hashed fixture_replay_hashed
#define kui_vmu_native_program_extent fixture_extent
#define malloc fixture_malloc
#include "../src/apps/games_native_cache.inc"
#undef malloc
#undef kui_vmu_native_resolution_cache_build_prefixed
#undef kui_vmu_native_resolution_cache_build_rules
#undef kui_vmu_native_resolution_cache_build_proof
#undef kui_vmu_native_resolution_cache_build_layout
#undef kui_vmu_native_resolution_cache_replay_hashed
#undef kui_vmu_native_program_extent
#undef kui_vmu_native_heap_start_row_image
#undef kui_vmu_native_heap_start_row_extent
#undef kui_vmu_native_heap_start_row_whole
#undef kui_vmu_native_heap_start_row_prefix
#undef kui_native_sdk_sci_late_row
#undef kui_vmu_native_heap_restart_direct_image
#undef kui_native_pool_buffers_image

static struct kui_game_image game;
static struct kui_retail_manifest map;
static uint8_t module[4096],before[4096];
static struct kui_runtime_image package;
static struct native_cache_source_proof source_proof;
static bool cancelled(void) {
    ++io.cancel_checks;
    if(io.cancel_at && io.cancel_checks==io.cancel_at) io.cancelled=true;
    return io.cancelled;
}
static bool allow_persistent_cache=true;
/* The lines of one launch, each ended by a newline, for the tests that tie
 * a refusal to its line. */
static char log_text[4096];static size_t log_used;
static void logger(const char *format,...) {
    CHECK(format);++io.logs;
    va_list arguments;va_start(arguments,format);
    if(log_used<sizeof(log_text)-2u) {
        int n=vsnprintf(log_text+log_used,sizeof(log_text)-1u-log_used,format,arguments);
        if(n>0)log_used+=(size_t)n<sizeof(log_text)-1u-log_used?(size_t)n:sizeof(log_text)-2u-log_used;
        log_text[log_used++]='\n';log_text[log_used]=0;
    }
    va_end(arguments);
}
#if KUI_NATIVE_EXIT_RULES
static bool logged(const char *line) {
    const size_t n=strlen(line);
    for(const char *at=log_text;(at=strstr(at,line))!=NULL;at+=n)
        if((at==log_text || at[-1]=='\n') && at[n]=='\n')return true;
    return false;
}
#endif
static void setup(const uint8_t *boot,size_t bytes) {
    allow_persistent_cache=true;
    memset(&io,0,sizeof(io));memset(disk,0,sizeof(disk));io.boot=boot;io.bytes=bytes;
    memset(&game,0,sizeof(game));game.format=KUI_GAME_IMAGE_GDI;
    memset(&map,0,sizeof(map));map.storage_transport=KUI_STORAGE_SCI;map.boot_lba=100u;map.boot_bytes=(uint32_t)bytes;
    memset(module,0x59,sizeof(module));kui_vmu_native_cache_seed_template(module+128u);
    memcpy(before,module,sizeof(module));package=(struct kui_runtime_image){.data=module,.info={.payload_bytes=sizeof(module)}};
}
static void cache_path(char out[120],const uint8_t *boot,size_t bytes) {
    uint8_t hash[32];digest(boot,bytes,hash);char hex[65];
    for(unsigned i=0;i<32u;i++) snprintf(hex+2u*i,3u,"%02x",hash[i]);
    CHECK(snprintf(out,120,"0:/KUI/VMU/native-cache/v%u/%s.nvr",KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH,hex)<120);
}
static unsigned seed_cache(const uint8_t *boot,size_t bytes,bool actual) {
    char path[120];cache_path(path,boot,bytes);unsigned n=node_add(path,false);
    if(actual) {
        size_t program_bytes;CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
        CHECK(kui_vmu_native_resolution_cache_build(boot,program_bytes,load,disk[n].data,1024u,NULL));
    }
    else {struct kui_vmu_native_resolution source;mock(boot,bytes,&source);CHECK(kui_vmu_native_resolution_cache_encode(&source,disk[n].data,1024u));}
    disk[n].size=1024u;return n;
}
static enum native_cache_result prepare(bool native,uint32_t options,bool patches,const char *source) {
    source_proof=(struct native_cache_source_proof){.complete=true,.crc32=UINT32_MAX};
    bool standalone=true;
    enum native_cache_result result=native_cache_prepare(&game,&map,native,options,patches,&package,source,allow_persistent_cache,logger,cancelled,&source_proof,&standalone);
    CHECK(io.opens==io.closed);
    CHECK(!standalone); /* No fixture executable carries the SDK SCI family. */
    if(source_proof.complete) {
        CHECK(io.reads==1u);
        CHECK(io.extent_calls==1u);
        CHECK(source_proof.crc32==kui_crc32(0u,io.boot,io.bytes));
        uint8_t digest[32];struct kui_sha256 hash;kui_sha256_init(&hash);
        kui_sha256_update(&hash,io.boot,io.bytes);kui_sha256_digest(&hash,digest);
        CHECK(!memcmp(source_proof.sha256,digest,sizeof(digest)));
    } else CHECK(!source_proof.crc32);
    if(result!=NATIVE_CACHE_READY) CHECK(!memcmp(module,before,sizeof(module)));
    else {
        CHECK(!memcmp(module,before,128u) && !memcmp(module+128u+1120u,before+128u+1120u,sizeof(module)-128u-1120u));
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
        CHECK(kui_vmu_native_cache_seed_read(module+128u,1120u,&wire,&pin));
        size_t program_bytes=io.forced_program_bytes;
        if(!program_bytes)CHECK(kui_vmu_native_program_extent(io.boot,io.bytes,load,&program_bytes));
        CHECK(kui_vmu_native_resolution_cache_replay(io.boot,program_bytes,load,wire,1024u,pin,&out));
        CHECK(out.driver.image_bytes==program_bytes);
    }
    return result;
}
static void gates_and_hits(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++) boot[i]=(uint8_t)(i*17u+1u);
    setup(boot,sizeof(boot));seed_cache(boot,sizeof(boot),false);
    CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_READY);
    CHECK(io.reads==1u && io.replays==1u && !io.builds && !io.writes && !io.renames);
    CHECK(io.source_sha_bytes==sizeof(boot) && io.source_sha_calls==1u);
    /* Isolate the prefix identity boundary from the independently tested
     * lifetime detector: the source/cache filename still covers all bytes,
     * while the proved program and its trusted record cover only a prefix. */
    setup(boot,sizeof(boot));io.forced_program_bytes=768u;
    char prefix_path[120];cache_path(prefix_path,boot,sizeof(boot));
    unsigned prefix_node=node_add(prefix_path,false);struct kui_vmu_native_resolution prefix;
    mock(boot,io.forced_program_bytes,&prefix);
    CHECK(kui_vmu_native_resolution_cache_encode(&prefix,disk[prefix_node].data,1024u));
    disk[prefix_node].size=1024u;
    CHECK(prepare(true,0u,false,"/Games/Prefix")==NATIVE_CACHE_READY);
    CHECK(io.source_sha_bytes==sizeof(boot)+768u && io.source_sha_calls==2u &&
        io.replays==1u && !io.builds && io.reads==1u && io.extent_calls==1u);
    for(unsigned variant=0;variant<15u;variant++) {
        setup(boot,sizeof(boot));bool native=true,patched=false;uint32_t options=0;
        if(variant==0u) native=false; /* WinCE */
        if(variant==1u) options=1u; /* background */
        if(variant==2u) options=UINT32_C(0x20); /* music / other option */
        if(variant==3u) options=UINT32_C(0x40); /* forced encoding */
        if(variant==4u) patched=true;
        if(variant==5u) game.format=KUI_GAME_IMAGE_ZSO;
        if(variant==6u) game.compressed=true;
        if(variant==7u) game.scrambled=true;
        if(variant==8u) game.cd_image=true;
        if(variant==9u) map.storage_transport=KUI_STORAGE_SCIF;
        if(variant==10u) map.reader=KUI_RETAIL_READER_ASYNC;
        if(variant==11u) memset(module+128u,0,1120u);
        if(variant==12u) kui_vmu_native_cache_seed_template(module+2048u);
        if(variant==13u) module[128u+56u]=1u;
        if(variant==14u) memcpy(module+128u,"KUINVS01untyped coincidence",26u);
        memcpy(before,module,sizeof(module));
        CHECK(prepare(native,options,patched,"/Games/PS2")==NATIVE_CACHE_SKIPPED);
        CHECK(!io.reads && !io.opens && !io.writes && !io.builds && !io.replays);
    }
    for(unsigned allocation=1;allocation<=2u;allocation++) {
        setup(boot,sizeof(boot));io.allocation_at=allocation;
        CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_SKIPPED && !io.reads && !io.writes);
    }
    setup(boot,sizeof(boot));io.cancel_at=1u;
    CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_CANCELLED && !io.reads);
    setup(boot,sizeof(boot));seed_cache(boot,sizeof(boot),false);io.cancel_at=3u;
    CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_CANCELLED && !io.writes);
    setup(boot,sizeof(boot));CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_SKIPPED && io.builds==1u && !io.writes);
}
static void dual_gates_and_hits(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*17u+1u);
    const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
        1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,
        KUI_RETAIL_READER_ASYNC_EAGER,KUI_NATIVE_DUAL_LEASE_BYTES,0u};
    for(unsigned reader=KUI_RETAIL_READER_ASYNC;reader<=KUI_RETAIL_READER_ASYNC_EAGER;reader++) {
        setup(boot,sizeof(boot));map.reader=reader;memcpy(module+3072u,&cap,sizeof(cap));
        memcpy(before,module,sizeof(module));seed_cache(boot,sizeof(boot),false);
        CHECK(prepare(true,reader,false,"/Games/PS2")==NATIVE_CACHE_READY);
        CHECK(io.reads==1u && io.replays==1u && !io.builds && !io.writes);
        CHECK(io.source_sha_bytes==sizeof(boot) && io.source_sha_calls==1u);
        for(unsigned fault=0u;fault<16u;fault++) {
            setup(boot,sizeof(boot));map.reader=reader;memcpy(module+3072u,&cap,sizeof(cap));
            uint32_t options=reader;bool native=true,patched=false;
            if(fault==0u)memset(module+3072u,0,sizeof(cap));
            if(fault==1u)memcpy(module+3501u,&cap,sizeof(cap)); /* unaligned duplicate */
            if(fault>=2u && fault<10u)module[3072u+4u*(fault-2u)]^=1u;
            if(fault==10u)options=reader==1u?2u:1u;
            if(fault==11u)options|=0x20u;
            if(fault==12u)map.storage_transport=KUI_STORAGE_SCIF;
            if(fault==13u)native=false;
            if(fault==14u)patched=true;
            if(fault==15u)map.flags|=KUI_RETAIL_IMAGE_CD;
            memcpy(before,module,sizeof(module));
            CHECK(prepare(native,options,patched,"/Games/PS2")==NATIVE_CACHE_SKIPPED);
            CHECK(!io.reads && !io.opens && !io.writes && !io.builds && !io.replays);
        }
        setup(boot,sizeof(boot));map.reader=reader;memcpy(module+3072u,&cap,sizeof(cap));
        memcpy(before,module,sizeof(module));io.cancel_at=1u;
        CHECK(prepare(true,reader,false,"/Games/PS2")==NATIVE_CACHE_CANCELLED && !io.reads);
        for(unsigned fault=FAIL_BOOT_READ;fault<=FAIL_BOOT_CANCEL;fault++) {
            setup(boot,sizeof(boot));map.reader=reader;memcpy(module+3072u,&cap,sizeof(cap));
            memcpy(before,module,sizeof(module));io.fail=fault;
            CHECK(prepare(true,reader,false,"/Games/PS2")==
                (fault==FAIL_BOOT_CANCEL?NATIVE_CACHE_CANCELLED:NATIVE_CACHE_SKIPPED));
            CHECK(!source_proof.complete && !source_proof.crc32 && io.reads==1u && !io.builds);
        }
    }
    uint8_t tail[4097];for(unsigned i=0;i<sizeof(tail);i++)tail[i]=(uint8_t)(i*43u+3u);
    setup(tail,sizeof(tail));map.reader=KUI_RETAIL_READER_ASYNC;
    memcpy(module+3072u,&cap,sizeof(cap));memcpy(before,module,sizeof(module));
    /* The combined module's stage would stop on this executable after the
     * bootstrap: the preflight says so. The complete source read still
     * proves the bytes, and nothing is seeded or saved. */
    CHECK(prepare(true,KUI_RETAIL_READER_ASYNC,false,"/Games/Unknown")==NATIVE_CACHE_UNSUPPORTED);
    CHECK(source_proof.complete && io.reads==1u && io.builds==1u && !io.writes);
}
/* A fixed-arena record (kind 2) needs the combined module's trampoline. A
 * single-reader module is never seeded with one, even from a cache hit; the
 * combined module receives it for either background reader. */
static void fixed_arena_needs_dual(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*29u+7u);
    const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
        1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,
        KUI_RETAIL_READER_ASYNC_EAGER,KUI_NATIVE_DUAL_LEASE_BYTES,0u};
    for(unsigned reader=KUI_RETAIL_READER_STANDARD;reader<=KUI_RETAIL_READER_ASYNC_EAGER;reader++) {
        setup(boot,sizeof(boot));map.reader=reader;
        if(reader!=KUI_RETAIL_READER_STANDARD) memcpy(module+3072u,&cap,sizeof(cap));
        memcpy(before,module,sizeof(module));
        char path[120];cache_path(path,boot,sizeof(boot));unsigned n=node_add(path,false);
        struct kui_vmu_native_resolution source;mock(boot,sizeof(boot),&source);
        source.heap.initializer_slot=0u;source.heap.initializer_target=0u;source.call.return_pr=source.call.call+4u;
        CHECK(kui_vmu_native_resolution_cache_encode(&source,disk[n].data,1024u));
        CHECK(get32(disk[n].data+20u)==2u);disk[n].size=1024u;
        CHECK(prepare(true,reader,false,"/Games/Fixed")==
            (reader==KUI_RETAIL_READER_STANDARD?NATIVE_CACHE_SKIPPED:NATIVE_CACHE_READY));
        CHECK(io.reads==1u && io.replays==1u && !io.builds && !io.writes && !io.renames);
    }
}
/* An arena lease (kind 3) is the whole lease: only a combined module whose own
 * lease is exactly the record's arena is seeded with it, for either
 * background reader. A single-reader module, or a combined module with
 * another lease, is never seeded; a cache hit changes nothing. */
static void arena_needs_compact_dual(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*31u+11u);
    const uint32_t leases[]={0u,KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,KUI_NATIVE_DUAL_GENERAL_LEASE_BYTES,
        KUI_NATIVE_DUAL_DIAGNOSTIC_LEASE_BYTES};
    unsigned seeded=0u;
    for(unsigned reader=KUI_RETAIL_READER_STANDARD;reader<=KUI_RETAIL_READER_ASYNC_EAGER;reader++)
        for(unsigned lease=0u;lease<sizeof(leases)/sizeof(leases[0]);lease++) {
            setup(boot,sizeof(boot));map.reader=reader;
            if(leases[lease]) {
                const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
                    1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,
                    KUI_RETAIL_READER_ASYNC_EAGER,leases[lease],0u};
                memcpy(module+3072u,&cap,sizeof(cap));
            }
            memcpy(before,module,sizeof(module));
            char path[120];cache_path(path,boot,sizeof(boot));unsigned n=node_add(path,false);
            struct kui_vmu_native_resolution source;mock(boot,sizeof(boot),&source);arena_record(&source);
            source.call.entry_bytes=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES;
            CHECK(kui_vmu_native_resolution_cache_encode(&source,disk[n].data,1024u));
            CHECK(get32(disk[n].data+20u)==3u);disk[n].size=1024u;
            const bool ready=reader!=KUI_RETAIL_READER_STANDARD &&
                leases[lease]==KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES;
            CHECK(prepare(true,reader,false,"/Games/Arena")==(ready?NATIVE_CACHE_READY:NATIVE_CACHE_SKIPPED));
            /* A background reader without a combined module never reads. */
            const unsigned reads=reader==KUI_RETAIL_READER_STANDARD || leases[lease]?1u:0u;
            CHECK(io.reads==reads && io.replays==reads && !io.builds && !io.writes && !io.renames);
            seeded+=ready;
        }
    CHECK(seeded==2u);
}
/* The owner's arena executable (kind 3, no SDK allocator): the compact
 * combined module is seeded for either background reader. A combined module
 * with another lease is not; New then takes the reader-only module, which the
 * executable's SDK SCI family admits. A single-reader module never is. */
static void actual_arena_frontend(uint8_t *boot,size_t bytes) {
    const uint32_t leases[]={KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,KUI_NATIVE_DUAL_GENERAL_LEASE_BYTES};
    for(unsigned reader=KUI_RETAIL_READER_STANDARD;reader<=KUI_RETAIL_READER_ASYNC_EAGER;reader++)
        for(unsigned lease=0u;lease<2u;lease++) {
            setup(boot,bytes);map.reader=reader;
            const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
                1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,
                KUI_RETAIL_READER_ASYNC_EAGER,leases[lease],0u};
            memcpy(module+3072u,&cap,sizeof(cap));memcpy(before,module,sizeof(module));
            bool standalone=false;source_proof=(struct native_cache_source_proof){0};
            enum native_cache_result result=native_cache_prepare(&game,&map,true,reader,false,&package,
                "/Games/Arena",true,logger,cancelled,&source_proof,&standalone);
            const bool dual=reader!=KUI_RETAIL_READER_STANDARD;
            CHECK(io.opens==io.closed && io.builds==1u && io.renames==1u && source_proof.complete);
            CHECK(result==(dual && !lease?NATIVE_CACHE_READY:NATIVE_CACHE_SKIPPED));
            CHECK(standalone==(lease && reader==KUI_RETAIL_READER_ASYNC));
            if(result!=NATIVE_CACHE_READY) {CHECK(!memcmp(module,before,sizeof(module)));continue;}
            const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
            CHECK(kui_vmu_native_cache_seed_read(module+128u,1120u,&wire,&pin) && get32(wire+20u)==3u);
            CHECK(kui_vmu_native_resolution_cache_replay(boot,bytes,load,wire,1024u,pin,&out));
            CHECK(out.heap.family==KUI_VMU_NATIVE_HEAP_ARENA &&
                  out.call.entry_bytes==KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES);
        }
    free(boot);
}
/* Ready 2 Rumble's SDK pool begins 8 KiB inside the verified program.
 * The same placement decision applies to physical, P1 and P2 addresses.
 * Only the verified prefix stays live; overlap with a reclaimed tail is OK. */
static void pool_placement_tests(void) {
    uint8_t boot[0x9000]={0};
    const uint32_t live=0x8000u;
    const uint32_t aliases[]={0x0c010000u,0x8c010000u,0xac010000u};
    const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
        1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,KUI_RETAIL_READER_ASYNC_EAGER,
        KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,0u};
    for(unsigned i=0;i<sizeof(aliases)/sizeof(aliases[0]);++i) {
        for(unsigned overlap=0u;overlap<2u;++overlap) {
            setup(boot,sizeof(boot));allow_persistent_cache=false;
            map.reader=KUI_RETAIL_READER_ASYNC;
            memcpy(module+3072u,&cap,sizeof(cap));memcpy(before,module,sizeof(module));
            io.forced_program_bytes=live;io.forced_pool=aliases[i]+live-(overlap?8192u:0u);
            /* 4 MiB, the smallest general pool seen: placement alone decides. */
            io.forced_pool_bytes=0x400000u;
            io.authored_resolution=true;
            CHECK(prepare(true,map.reader,false,"/Games/Placement")==
                (overlap?NATIVE_CACHE_POOL_OVERLAP:NATIVE_CACHE_READY));
            CHECK(io.reads==1u && io.builds==1u && !io.writes && !io.vmu_path_lookups);
            if(overlap)CHECK(!memcmp(before,module,sizeof(module)));
        }
    }
    puts("PASS native pool placement: 8 KiB live overlap refuses every RAM alias; adjacent pool in reclaimed tail admits; single source read");
}
/* Tokyo Xtreme Racer's SDK pool is 448 KiB and its startup asks it for
 * 458,480 bytes: a combined module's lease is not offered where it would take
 * more than a quarter of the pool. The refusal changes no module byte and
 * costs one source read. Overlap is still reported first. */
static void pool_size_tests(void) {
    uint8_t boot[0x9000]={0};
    /* Below the stage window for every lease size (stage_window_tests). */
    const uint32_t live=0x8000u,begin=0x8c800000u;
    const uint32_t leases[]={KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,KUI_NATIVE_DUAL_GENERAL_LEASE_BYTES,
        KUI_NATIVE_DUAL_DIAGNOSTIC_LEASE_BYTES};
    unsigned small=0u,ready=0u;
    for(unsigned lease=0u;lease<sizeof(leases)/sizeof(leases[0]);++lease) {
        const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
            1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,KUI_RETAIL_READER_ASYNC_EAGER,
            leases[lease],0u};
        const uint32_t edge=4u*(leases[lease]+32u);
        /* Buzz 2000, Tokyo Xtreme Racer, Pro Yakyu; the edge; 4 MiB and 11 MiB. */
        const uint32_t pools[]={0x31ec0u,0x70000u,0x80000u,edge-32u,edge-1u,edge,edge+32u,0x400000u,0xb00000u};
        for(unsigned pool=0u;pool<sizeof(pools)/sizeof(pools[0]);++pool)
            for(unsigned reader=KUI_RETAIL_READER_ASYNC;reader<=KUI_RETAIL_READER_ASYNC_EAGER;++reader) {
                setup(boot,sizeof(boot));allow_persistent_cache=false;map.reader=reader;
                memcpy(module+3072u,&cap,sizeof(cap));memcpy(before,module,sizeof(module));
                io.forced_program_bytes=live;io.forced_pool=begin;io.forced_pool_bytes=pools[pool];
                io.authored_resolution=true;
                const bool expected=pools[pool]<edge;
                CHECK(prepare(true,reader,false,"/Games/Pool")==
                    (expected?NATIVE_CACHE_POOL_SMALL:NATIVE_CACHE_READY));
                CHECK(io.reads==1u && io.builds==1u && !io.writes && !io.vmu_path_lookups);
                if(expected)CHECK(!memcmp(before,module,sizeof(module)));
                small+=expected;ready+=!expected;
            }
    }
    CHECK(small==30u && ready==24u);
    /* A small pool that also overlaps the program keeps the overlap answer. */
    const struct kui_native_dual_capability compact={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
        1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,KUI_RETAIL_READER_ASYNC_EAGER,
        KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,0u};
    setup(boot,sizeof(boot));allow_persistent_cache=false;map.reader=KUI_RETAIL_READER_ASYNC;
    memcpy(module+3072u,&compact,sizeof(compact));memcpy(before,module,sizeof(module));
    io.forced_program_bytes=live;io.forced_pool=0x8c010000u+live-8192u;io.forced_pool_bytes=0x70000u;
    io.authored_resolution=true;
    CHECK(prepare(true,map.reader,false,"/Games/Pool")==NATIVE_CACHE_POOL_OVERLAP);
    /* With Virtual VMU On a refusal for the pool saves no record, like a
     * refusal for overlap; a 4 MiB pool saves its record as before. */
    for(unsigned general=0u;general<2u;++general) {
        setup(boot,sizeof(boot));map.reader=KUI_RETAIL_READER_ASYNC;
        memcpy(module+3072u,&compact,sizeof(compact));memcpy(before,module,sizeof(module));
        io.forced_program_bytes=live;io.forced_pool=begin;io.forced_pool_bytes=general?0x400000u:0x70000u;
        io.authored_resolution=true;
        CHECK(prepare(true,map.reader,false,"/Games/Pool")==(general?NATIVE_CACHE_READY:NATIVE_CACHE_POOL_SMALL));
        CHECK(io.reads==1u && io.builds==1u && io.renames==general && (io.writes!=0u)==general);
    }
    /* A record saved earlier (by the Standard module's launch) answers the
     * same way. The Standard module has its own lease and is not held to the
     * combined module's; a reviewed fixed arena is no pool. */
    uint8_t image[1024];for(unsigned i=0;i<sizeof(image);i++)image[i]=(uint8_t)(i*37u+5u);
    for(unsigned fixed=0u;fixed<2u;++fixed)
        for(unsigned reader=KUI_RETAIL_READER_STANDARD;reader<=KUI_RETAIL_READER_ASYNC_EAGER;++reader) {
            setup(image,sizeof(image));map.reader=reader;
            if(reader!=KUI_RETAIL_READER_STANDARD)memcpy(module+3072u,&compact,sizeof(compact));
            memcpy(before,module,sizeof(module));
            char path[120];cache_path(path,image,sizeof(image));unsigned n=node_add(path,false);
            struct kui_vmu_native_resolution source;mock(image,sizeof(image),&source);
            source.call.entry_begin=begin;source.call.entry_bytes=0x70000u;
            if(fixed) {
                source.heap.initializer_slot=0u;source.heap.initializer_target=0u;
                source.call.return_pr=source.call.call+4u;
            }
            CHECK(kui_vmu_native_resolution_cache_encode(&source,disk[n].data,1024u));
            CHECK(get32(disk[n].data+20u)==(fixed?2u:1u));disk[n].size=1024u;
            const bool dual=reader!=KUI_RETAIL_READER_STANDARD;
            CHECK(prepare(true,reader,false,"/Games/Pool")==
                (fixed?(dual?NATIVE_CACHE_READY:NATIVE_CACHE_SKIPPED):
                 (dual?NATIVE_CACHE_POOL_SMALL:NATIVE_CACHE_READY)));
            CHECK(io.reads==1u && io.replays==1u && !io.builds && !io.writes && !io.renames);
        }
    puts("PASS native pool size: a lease over a quarter of the SDK pool is refused for the combined module at three lease sizes; edge, fixed arena, Standard module and saved records keep their answers");
}
/* docs/cdda-sakatsuku-diagnosis.md (option A2). Every combined module's
 * stage runs at 8CE00000..8CF00000 when it takes its lease, with its header
 * and the placeholder's, from the bottom of the SDK pool. A pool whose lease
 * span meets that window is refused before launch (Sakatsuku's 8CE80000);
 * one that ends exactly at the window is admitted. A small pool keeps the
 * small answer. Nothing is written and the module is unchanged. */
static void stage_window_tests(void) {
    uint8_t boot[0x9000]={0};
    const uint32_t live=0x8000u,lease=KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,span=lease+64u;
    const struct kui_native_dual_capability compact={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
        1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,KUI_RETAIL_READER_ASYNC_EAGER,lease,0u};
    const struct {uint32_t begin,bytes;enum native_cache_result result;} cases[]={
        {0x8cdb0000u,0x180000u,NATIVE_CACHE_READY},
        {0x8ce00000u-span,0x180000u,NATIVE_CACHE_READY},
        {0x8ce00000u-span+32u,0x180000u,NATIVE_CACHE_POOL_STAGE},
        {0x8ce80000u,0x180000u,NATIVE_CACHE_POOL_STAGE},
        {0x0ce80000u,0x180000u,NATIVE_CACHE_POOL_STAGE},
        {0xace80000u,0x180000u,NATIVE_CACHE_POOL_STAGE},
        {0x8ce00000u,0x200000u,NATIVE_CACHE_POOL_STAGE},
        {0x8cefffe0u,0x100020u,NATIVE_CACHE_POOL_SMALL},
        {0x8c800000u,0x800000u,NATIVE_CACHE_READY}};
    unsigned refused=0u;
    for(unsigned i=0;i<sizeof(cases)/sizeof(cases[0]);++i)
        for(unsigned reader=KUI_RETAIL_READER_ASYNC;reader<=KUI_RETAIL_READER_ASYNC_EAGER;++reader)
            for(unsigned vmu=0u;vmu<2u;++vmu) {
                setup(boot,sizeof(boot));allow_persistent_cache=vmu;map.reader=reader;
                memcpy(module+3072u,&compact,sizeof(compact));memcpy(before,module,sizeof(module));
                io.forced_program_bytes=live;io.forced_pool=cases[i].begin;io.forced_pool_bytes=cases[i].bytes;
                io.authored_resolution=true;
                CHECK(prepare(true,reader,false,"/Games/Stage")==cases[i].result);
                const bool ready=cases[i].result==NATIVE_CACHE_READY;
                CHECK(io.reads==1u && io.builds==1u && (io.writes!=0u)==(ready && vmu));
                if(!ready) {CHECK(!memcmp(before,module,sizeof(module)));++refused;}
            }
    CHECK(refused==24u);
    /* The window is the whole stage range for every lease size; an arena
     * lease is the whole arena. */
    struct kui_vmu_native_resolution r={0};
    r.heap.family=KUI_VMU_NATIVE_HEAP_ARENA;r.call.entry_begin=0x8cf00000u;r.call.entry_bytes=lease;
    CHECK(!kui_vmu_native_pool_meets_stage(lease,&r));
    r.call.entry_begin=0x8ce00000u-lease+4u;CHECK(kui_vmu_native_pool_meets_stage(lease,&r));
    r.call.entry_begin=0x8ce00000u-lease;
    CHECK(!kui_vmu_native_pool_meets_stage(lease,&r));
    r.heap.family=KUI_VMU_NATIVE_HEAP_TAIL32;r.call.entry_begin=0x8ce00000u-span;
    CHECK(!kui_vmu_native_pool_meets_stage(lease,&r) && kui_vmu_native_pool_meets_stage(lease+4u,&r));
    puts("PASS native stage window: a pool whose lease span meets 8CE00000..8CF00000 is refused before launch in every alias, reader and Virtual VMU setting; the edge admits; a small pool stays small; nothing written");
}
/* The combined module's stage repeats this complete check on the loaded
 * executable and stops after the bootstrap where it fails. An unproved extent
 * or an unrecognized SDK is therefore the preflight's answer for either
 * Background reader and Virtual VMU setting: one source read, the module
 * unchanged, nothing saved. The Standard module's launch is not refused. */
static void unsupported_tests(void) {
    uint8_t boot[4097];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*43u+3u);
    const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
        1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,KUI_RETAIL_READER_ASYNC_EAGER,
        KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,0u};
    unsigned refused=0u;
    for(unsigned extent=0u;extent<2u;++extent)
        for(unsigned reader=KUI_RETAIL_READER_STANDARD;reader<=KUI_RETAIL_READER_ASYNC_EAGER;++reader)
            for(unsigned vmu=0u;vmu<2u;++vmu) {
                const bool dual=reader!=KUI_RETAIL_READER_STANDARD;
                setup(boot,sizeof(boot));map.reader=reader;allow_persistent_cache=vmu;
                if(dual)memcpy(module+3072u,&cap,sizeof(cap));
                memcpy(before,module,sizeof(module));io.fail_extent=extent;
                CHECK(prepare(true,dual?reader:0u,false,"/Games/Unknown")==
                    (dual?NATIVE_CACHE_UNSUPPORTED:NATIVE_CACHE_SKIPPED));
                CHECK(source_proof.complete && io.reads==1u && io.extent_calls==1u &&
                      io.builds==(extent?0u:1u) && !io.writes && !io.renames && !io.replays);
                CHECK(!memcmp(before,module,sizeof(module)));
                refused+=dual;
            }
    CHECK(refused==8u);
    /* No answer: a module without a seed is never asked, and a source that
     * could not be read leaves the decision to the stage as before. */
    setup(boot,sizeof(boot));map.reader=KUI_RETAIL_READER_ASYNC;
    memset(module,0x59,sizeof(module));memcpy(module+3072u,&cap,sizeof(cap));memcpy(before,module,sizeof(module));
    CHECK(prepare(true,KUI_RETAIL_READER_ASYNC,false,"/Games/Unknown")==NATIVE_CACHE_SKIPPED && !io.reads);
    setup(boot,sizeof(boot));map.reader=KUI_RETAIL_READER_ASYNC;
    memcpy(module+3072u,&cap,sizeof(cap));memcpy(before,module,sizeof(module));io.fail=FAIL_BOOT_READ;
    CHECK(prepare(true,KUI_RETAIL_READER_ASYNC,false,"/Games/Unknown")==NATIVE_CACHE_SKIPPED);
    CHECK(io.reads==1u && !io.builds && !source_proof.complete);
    puts("PASS native unsupported executable: unproved extent or unrecognized SDK answers for the combined module; Standard, seedless and unread launches keep theirs");
}
/* The discovery's own loop over a whole program, with the launcher's table. */
static bool witness_anywhere(const uint8_t *p,size_t n) {
    for(size_t site=0x53cu;site<n && n-site>=0x1b8u;site+=2u)
        if(native_witness_at(p+site))return true;
    return false;
}
static void witness_plant(uint8_t *p,size_t site) {
    for(unsigned i=0u;i<sizeof(native_witness_words)/sizeof(native_witness_words[0]);i++) {
        p[site+native_witness_words[i].offset]=(uint8_t)native_witness_words[i].value;
        p[site+native_witness_words[i].offset+1]=(uint8_t)(native_witness_words[i].value>>8);
    }
}
/* One launch of a program the launcher cannot hold: the first allocation,
 * the program's, is refused. large_cancel_at is the cancel visit (from 1)
 * at which the player cancels, or none. */
static unsigned large_cancel_at;
static enum native_cache_result large_launch(const uint8_t *boot,size_t bytes,unsigned reader,bool vmu_on,
    struct native_cache_source_proof *proof,bool want_proof) {
    const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
        1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,KUI_RETAIL_READER_ASYNC_EAGER,
        KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,0u};
    setup(boot,bytes);map.reader=reader;
    if(reader!=KUI_RETAIL_READER_STANDARD)memcpy(module+3072u,&cap,sizeof(cap));
    memcpy(before,module,sizeof(module));io.allocation_at=1u;io.cancel_at=large_cancel_at;
    bool standalone=true;*proof=(struct native_cache_source_proof){.complete=true,.crc_known=true,.crc32=1u};
    enum native_cache_result result=native_cache_prepare(&game,&map,true,
        reader==KUI_RETAIL_READER_STANDARD?0u:reader,false,&package,"/Games/Large",vmu_on,logger,cancelled,
        want_proof?proof:NULL,&standalone);
    /* Never seeded, never saved, never the reader-only route: the SCI family
     * cannot be looked for in a program that is not held. */
    CHECK(!standalone && !memcmp(module,before,sizeof(module)) && io.opens==io.closed);
    CHECK(!io.writes && !io.renames && !io.builds && !io.replays && !io.extent_calls && !io.source_sha_calls);
    return result;
}
/* A program the launcher cannot hold whole (the console leaves K-UI under
 * 8 MiB; Plasma Sword is 9.07 MiB) is read once in pieces. That read proves
 * its CRC, and finds or rules out the Maple discovery's witness: without one
 * the stage would stop, and that is the answer. With one the program stays
 * unchecked, which the launcher refuses for a Background reader too. */
static void large_program_tests(void) {
    enum {PIECE=16*2048};
    static uint8_t boot[5*PIECE+1235];
    struct native_cache_source_proof proof;
    unsigned refused=0u,undecided=0u;
    for(size_t i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*37u+(i>>9)+5u);
    CHECK(!witness_anywhere(boot,sizeof(boot)));
    const uint32_t crc=kui_crc32(0u,boot,sizeof(boot));
    /* No witness: the answer for either Background reader and Virtual VMU
     * setting, in six pieces and one pass. */
    for(unsigned reader=KUI_RETAIL_READER_ASYNC;reader<=KUI_RETAIL_READER_ASYNC_EAGER;++reader)
        for(unsigned vmu=0u;vmu<2u;++vmu) {
            CHECK(large_launch(boot,sizeof(boot),reader,vmu,&proof,true)==NATIVE_CACHE_UNSUPPORTED);
            CHECK(io.reads==6u && io.largest_piece==16u && !io.vmu_path_lookups);
            CHECK(proof.crc_known && !proof.complete && proof.crc32==crc);
            ++refused;
        }
    /* A witness at every kind of place: the first and last site the
     * discovery tests, and around each piece's edge, where its reach
     * spans two pieces. */
    const size_t last=(sizeof(boot)-0x1b8u)&~(size_t)1u;
    size_t sites[4*14+4];unsigned count=0u;
    sites[count++]=0x53cu;sites[count++]=0x53eu;sites[count++]=last-2u;sites[count++]=last;
    for(unsigned piece=1u;piece<=4u;++piece) {
        static const int around[14]={-1026,-1024,-628,-370,-368,-366,-260,-258,-256,-2,0,2,258,368};
        for(unsigned k=0u;k<14u;++k)sites[count++]=(size_t)((long)piece*PIECE+around[k]);
    }
    for(unsigned k=0u;k<count;++k) {
        static uint8_t planted[sizeof(boot)];
        memcpy(planted,boot,sizeof(boot));witness_plant(planted,sites[k]);
        CHECK(witness_anywhere(planted,sizeof(planted)));
        CHECK(large_launch(planted,sizeof(planted),KUI_RETAIL_READER_ASYNC,false,&proof,true)==NATIVE_CACHE_UNCHECKED);
        CHECK(io.reads==6u && proof.crc_known && !proof.complete &&
              proof.crc32==kui_crc32(0u,planted,sizeof(planted)));
        ++undecided;
    }
    CHECK(undecided==60u);
    /* Places the discovery never tests are no witness: before its first
     * site, after its last, and an odd offset. */
    const size_t never[3]={0x53au,last+2u,0x4001u};
    for(unsigned k=0u;k<3u;++k) {
        static uint8_t planted[sizeof(boot)];
        memcpy(planted,boot,sizeof(boot));witness_plant(planted,never[k]);
        CHECK(!witness_anywhere(planted,sizeof(planted)));
        CHECK(large_launch(planted,sizeof(planted),KUI_RETAIL_READER_ASYNC,true,&proof,true)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(proof.crc_known && proof.crc32==kui_crc32(0u,planted,sizeof(planted)));
    }
    /* One word of the table changed is no witness, for each of its words. */
    for(unsigned word=0u;word<sizeof(native_witness_words)/sizeof(native_witness_words[0]);++word) {
        static uint8_t planted[sizeof(boot)];
        memcpy(planted,boot,sizeof(boot));witness_plant(planted,2u*PIECE-200u);
        planted[2u*PIECE-200u+native_witness_words[word].offset]^=0x10u;
        CHECK(!witness_anywhere(planted,sizeof(planted)));
        CHECK(large_launch(planted,sizeof(planted),KUI_RETAIL_READER_ASYNC,false,&proof,true)==NATIVE_CACHE_UNSUPPORTED);
    }
    /* Lengths around a piece and a sector, and a program too short to hold
     * a site at all. */
    const size_t lengths[]={0x53cu+0x1b8u-2u,0x53cu+0x1b8u,2048u,PIECE-1u,PIECE,PIECE+1u,PIECE+2049u,2u*PIECE+1023u};
    for(unsigned k=0u;k<sizeof(lengths)/sizeof(lengths[0]);++k) {
        static uint8_t planted[sizeof(boot)];
        memcpy(planted,boot,sizeof(boot));
        CHECK(large_launch(planted,lengths[k],KUI_RETAIL_READER_ASYNC,false,&proof,true)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(proof.crc_known && proof.crc32==kui_crc32(0u,planted,lengths[k]));
        CHECK(io.reads==(lengths[k]+PIECE-1u)/PIECE);
        if(lengths[k]<0x53cu+0x1b8u)continue;
        const size_t site=(lengths[k]-0x1b8u)&~(size_t)1u;
        witness_plant(planted,site);
        CHECK(witness_anywhere(planted,lengths[k]));
        CHECK(large_launch(planted,lengths[k],KUI_RETAIL_READER_ASYNC,false,&proof,true)==NATIVE_CACHE_UNCHECKED);
        CHECK(proof.crc_known && proof.crc32==kui_crc32(0u,planted,lengths[k]));
    }
    /* No answer and no read: the Standard module, and a launch that needs no
     * CRC. A piece that cannot be read gives no answer and no CRC; a cancel
     * stops the launch. */
    CHECK(large_launch(boot,sizeof(boot),KUI_RETAIL_READER_STANDARD,true,&proof,true)==NATIVE_CACHE_SKIPPED);
    CHECK(!io.reads && !proof.crc_known && !proof.complete && !proof.crc32);
    CHECK(large_launch(boot,sizeof(boot),KUI_RETAIL_READER_ASYNC,true,&proof,false)==NATIVE_CACHE_SKIPPED);
    CHECK(!io.reads);
    for(unsigned piece=1u;piece<=6u;++piece) {
        setup(boot,sizeof(boot));
        io.fail_piece=piece;
        const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
            1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,KUI_RETAIL_READER_ASYNC_EAGER,
            KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,0u};
        map.reader=KUI_RETAIL_READER_ASYNC;memcpy(module+3072u,&cap,sizeof(cap));memcpy(before,module,sizeof(module));
        io.allocation_at=1u;bool standalone=false;
        for(unsigned cancel=0u;cancel<2u;++cancel) {
            io.reads=0u;io.allocations=0u;io.fail_piece=cancel?0u:piece;io.cancel_piece=cancel?piece:0u;
            CHECK(native_cache_prepare(&game,&map,true,KUI_RETAIL_READER_ASYNC,false,&package,"/Games/Large",
                false,logger,cancelled,&proof,&standalone)==(cancel?NATIVE_CACHE_CANCELLED:NATIVE_CACHE_SKIPPED));
            CHECK(io.reads==piece && !proof.crc_known && !proof.complete && !proof.crc32 && !standalone);
        }
    }
    /* The player cancels: seen before each of the six pieces and after the
     * last, the launch stops there without a CRC. */
    unsigned stopped_after=0u,cancel_visits=0u;
    for(large_cancel_at=1u;;++large_cancel_at) {
        const enum native_cache_result result=large_launch(boot,sizeof(boot),KUI_RETAIL_READER_ASYNC,false,&proof,true);
        if(result!=NATIVE_CACHE_CANCELLED) {
            CHECK(result==NATIVE_CACHE_UNSUPPORTED && proof.crc_known && proof.crc32==crc && io.reads==6u);
            break;
        }
        CHECK(!proof.crc_known && !proof.complete && !proof.crc32);
        CHECK(io.reads==stopped_after || io.reads==stopped_after+1u);
        stopped_after=io.reads;++cancel_visits;
    }
    large_cancel_at=0u;
    CHECK(stopped_after==6u && cancel_visits>=7u);
    /* The search never passes over a site whose reach it does not hold: a
     * site before the held bytes, or one whose earlier words are not held,
     * cannot be ruled out. */
    {
        uint8_t *held=malloc(2048u);CHECK(held);memset(held,0,2048u);
        uint32_t next=2000u;
        CHECK(native_witness_search(held,4096u,2048u,1u<<20,&next) && next==2000u);
        next=4096u+NATIVE_WITNESS_BEFORE-2u;
        CHECK(native_witness_search(held,4096u,2048u,1u<<20,&next) && next==4096u+NATIVE_WITNESS_BEFORE-2u);
        next=4096u+NATIVE_WITNESS_BEFORE;
        CHECK(!native_witness_search(held,4096u,2048u,1u<<20,&next) && next==4096u+2048u-NATIVE_WITNESS_AFTER+2u);
        /* Nothing is tested in a file too short for a site, or past its last one. */
        next=0u;CHECK(!native_witness_search(held,0u,2048u,NATIVE_WITNESS_FIRST+NATIVE_WITNESS_TAIL-1u,&next) && !next);
        next=0u;CHECK(!native_witness_search(held,0u,2048u,NATIVE_WITNESS_FIRST+NATIVE_WITNESS_TAIL,&next) &&
            next==NATIVE_WITNESS_FIRST+2u);
        free(held);
    }
    /* No memory for the pieces either, or for the workspace of a program
     * that was held: no answer, no read, no CRC. The allocations are the
     * program (1), the workspace (2) and the piece buffer (3). */
    for(unsigned failing=0u;failing<2u;++failing) {
        const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
            1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,KUI_RETAIL_READER_ASYNC_EAGER,
            KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,0u};
        setup(boot,sizeof(boot));
        map.reader=KUI_RETAIL_READER_ASYNC;memcpy(module+3072u,&cap,sizeof(cap));memcpy(before,module,sizeof(module));
        bool standalone=false;
        if(failing) {io.allocation_at=1u;io.allocation_also=3u;}
        else io.allocation_at=2u;
        CHECK(native_cache_prepare(&game,&map,true,KUI_RETAIL_READER_ASYNC,false,&package,"/Games/Large",
            false,logger,cancelled,&proof,&standalone)==NATIVE_CACHE_SKIPPED);
        CHECK(!io.reads && io.allocations==(failing?3u:2u) && !proof.crc_known && !proof.complete && !proof.crc32);
    }
    CHECK(refused==4u);
    printf("PASS native large program: read once in pieces for its CRC; no witness answers for the combined module, "
        "%u witness places and %u lengths are unchecked or answer as the whole-program loop does\n",
        undecided,(unsigned)(sizeof(lengths)/sizeof(lengths[0])));
}
/* The real discovery against the launcher's search. A site written to pass
 * all of sdk_at (its 32 words, the initializer's first words, its two
 * literals and the lock cell: the discovery's source, written out here on
 * its own, not the launcher's table) is a driver body the discovery counts;
 * with no wrapper it answers INCOMPLETE. Wherever the discovery finds one,
 * the launcher must have found a witness. One word changed: the discovery
 * finds nothing and the launcher refuses. */
static void site_put32(uint8_t *p,uint32_t value) {
    for(unsigned i=0u;i<4u;i++)p[i]=(uint8_t)(value>>(8u*i));
}
static void sdk_site_plant(uint8_t *p,size_t site,size_t lock_at) {
    static const struct {int16_t offset;uint16_t value;} words[32]={
        {0,0x9028},{2,0x63e2},{4,0x023e},{6,0x12c6},{8,0x9029},{10,0x63e2},
        {84,0x10f4},{94,0x0fd8},{-192,0x401b},{-258,0x60e2},{-256,0x001e},
        {-254,0x8801},{-252,0x8d02},{-248,0xa0d3},{-246,0xe0fd},
        {266,0x0316},{272,0x2320},{22,0x22ca},{24,0x0326},{58,0x22ca},
        {60,0x0326},{170,0x03d6},{176,0x23d0},{198,0x024e},{200,0x2228},
        {214,0x5036},{216,0xc801},{230,0x401b},{232,0x8906},{248,0xe000},
        {328,0x420b},{366,0x430b}};
    static const uint16_t begin[5]={0x2fe6,0xde3e,0xd33e,0x9071,0x6233};
    const uint32_t load=KUI_RETAIL_EXEC_ADDRESS;
    const size_t init=site-0x53cu;
    for(unsigned i=0u;i<32u;i++) {
        p[site+words[i].offset]=(uint8_t)words[i].value;p[site+words[i].offset+1]=(uint8_t)(words[i].value>>8);
    }
    for(unsigned i=0u;i<5u;i++) {p[init+2u*i]=(uint8_t)begin[i];p[init+2u*i+1u]=(uint8_t)(begin[i]>>8);}
    const uint32_t manager=0x8c800000u,manager_cell=manager+0x10fcu,lock_cell=load+(uint32_t)lock_at;
    const size_t cell=((load+(uint32_t)init+6u)&~3u)-load+4u*0x3eu,object=((load+(uint32_t)init+8u)&~3u)-load+4u*0x3eu;
    site_put32(p+site+0x1a4u,manager_cell);site_put32(p+site+0x1a0u,lock_cell);
    site_put32(p+cell,manager_cell);site_put32(p+object,manager);site_put32(p+lock_at,lock_cell+4u);
}
static void large_program_discovery_tests(void) {
    enum {PIECE=16*2048};
    static uint8_t boot[5*PIECE+1235],image[sizeof(boot)];
    struct native_cache_source_proof proof;struct kui_vmu_native_discovery found;
    unsigned accepted=0u,same_slot=0u,broken=0u;
    for(size_t i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*37u+(i>>9)+5u);
    CHECK(kui_vmu_native_discover(boot,sizeof(boot),KUI_RETAIL_EXEC_ADDRESS,&found)==KUI_VMU_NATIVE_NOT_FOUND);
    for(size_t site=0x53cu;site+0x1b8u<=sizeof(boot);site+=2u) {
        /* Both ends, every site whose 32 words span a piece's edge, and a
         * sample of the rest. */
        const size_t in=site%PIECE;
        const bool near=in<=260u || in>=PIECE-370u || site<0x53cu+48u || site+0x1b8u+48u>sizeof(boot);
        if(!near && site%1021u)continue;
        memcpy(image,boot,sizeof(boot));
        sdk_site_plant(image,site,(site>sizeof(boot)/2u?4096u:sizeof(boot)-4096u)&~(size_t)3u);
        const enum kui_vmu_native_discovery_result real=
            kui_vmu_native_discover(image,sizeof(image),KUI_RETAIL_EXEC_ADDRESS,&found);
        /* Every site holds the 32 words: unchecked for the launcher. At a
         * site that is 2 mod 4 the initializer's two loads decode to one
         * slot and sdk_at cannot accept it; at every other the discovery
         * counts the body. */
        CHECK(real==(site%4u?KUI_VMU_NATIVE_NOT_FOUND:KUI_VMU_NATIVE_INCOMPLETE));
        CHECK(large_launch(image,sizeof(image),KUI_RETAIL_READER_ASYNC,false,&proof,true)==NATIVE_CACHE_UNCHECKED);
        CHECK(proof.crc_known && proof.crc32==kui_crc32(0u,image,sizeof(image)));
        if(site%4u)++same_slot;else ++accepted;
        /* One of the 32 words changed, a different one from site to site. */
        static const int16_t offsets[32]={0,2,4,6,8,10,84,94,-192,-258,-256,-254,-252,-248,-246,266,272,22,24,58,
            60,170,176,198,200,214,216,230,232,248,328,366};
        image[site+offsets[site/2u%32u]]^=0x04u;
        CHECK(kui_vmu_native_discover(image,sizeof(image),KUI_RETAIL_EXEC_ADDRESS,&found)==KUI_VMU_NATIVE_NOT_FOUND);
        CHECK(large_launch(image,sizeof(image),KUI_RETAIL_READER_ASYNC,false,&proof,true)==NATIVE_CACHE_UNSUPPORTED);
        ++broken;
    }
    CHECK(accepted>=700u && same_slot>=700u && broken==accepted+same_slot);
    printf("PASS native large program against the real discovery: %u driver bodies the discovery counts are all "
        "found in pieces, %u more hold the 32 words where it cannot accept, %u with one word changed are refused by both\n",
        accepted,same_slot,broken);
}
/* The launcher's answer for every result, Virtual VMU setting, reader-only
 * choice and installed state. Each refusal names one whole setting that
 * starts the game: with Virtual VMU On a small pool asks for Virtual VMU Off
 * only where the reader-only module then runs it, and otherwise for both
 * options Off; the module to install is offered only with Virtual VMU Off,
 * where installing it is enough. An executable the SDK check does not
 * recognize runs with the reader-only module under either setting. Every
 * other result is silent. */
static void refusal_tests(void) {
    static const char pool[]="This game's memory pool is too small for the Background worker.";
    static const char sdk[]="Background loading cannot recognize this game's system library.";
    static const char both[]=" Set Background loading Off and Virtual VMU Off; saves then need a real VMU";
    static const char vmu_off[]=" Set Virtual VMU Off; saves then need a real VMU";
    static const char background[]=" Set Background loading Off";
    static const char install[]=" Install the standalone New reader, or set Background loading Off";
    static const char large[]="This game's program is too large for the Background reader yet.";
    static const char stage[]="This game's SDK pool lies where the Background reader must run.";
    unsigned spoken=0u,silent=0u;
    for(int result=NATIVE_CACHE_SKIPPED;result<=NATIVE_CACHE_POOL_STAGE;++result)
        for(unsigned vmu=0u;vmu<2u;++vmu)for(unsigned reader_only=0u;reader_only<2u;++reader_only)
            for(unsigned installed=0u;installed<2u;++installed) {
                const char *said=native_cache_refusal((enum native_cache_result)result,vmu,reader_only,installed);
                const bool runs=reader_only && installed;
                const char *expected=NULL;
                if(result==NATIVE_CACHE_POOL_SMALL || result==NATIVE_CACHE_POOL_STAGE)
                    expected=vmu?(runs?vmu_off:both):runs?NULL:reader_only?install:background;
                if(result==NATIVE_CACHE_UNSUPPORTED)
                    expected=runs?NULL:vmu?both:reader_only?install:background;
                /* A program that could not be checked starts with no
                 * Background reader, whatever is installed. */
                if(result==NATIVE_CACHE_UNCHECKED)expected=vmu?both:background;
                if(!expected) {CHECK(!said);++silent;continue;}
                /* "Retail boot: " and the first sentence fill a 76-column line. */
                const char *first=result==NATIVE_CACHE_POOL_SMALL?pool:result==NATIVE_CACHE_UNCHECKED?large:
                    result==NATIVE_CACHE_POOL_STAGE?stage:sdk;
                CHECK(said && strlen(first)==76u-13u && !strncmp(said,first,strlen(first)));
                CHECK(!strcmp(said+strlen(first),expected) && strlen(expected)<=76u);
                ++spoken;
            }
    CHECK(spoken==28u && silent==44u);
    puts("PASS native refusal text: a pool (small or in the stage's memory), SDK or unchecked-program refusal names one whole setting that starts the game for each Virtual VMU, reader-only and installed state; every other result is silent");
}
/* Test 91: the CD music reader. Its own check refuses with the setting that
 * starts the game: CD music Off alone only where the standalone New module
 * would then take the launch, and is installed. */
static void cdda_refusal_tests(void) {
    static const char *const first[]={
        [NATIVE_CACHE_POOL_OVERLAP]="This game's SDK pool covers its program; no lease for CD music.",
        [NATIVE_CACHE_READER_TOO_OLD]="This CD music reader is too old for this game's system library.",
        [NATIVE_CACHE_POOL_SMALL]="This game's pool is too small for the CD music reader's worker.",
        [NATIVE_CACHE_UNSUPPORTED]="The CD music reader can't recognize this game's system library.",
        [NATIVE_CACHE_UNCHECKED]="This game's program is still too large for the CD music reader.",
        [NATIVE_CACHE_POOL_STAGE]="This game's SDK pool lies where the CD music reader has to run."};
    static const char standalone_first[]="Only standalone New can take this game, but it has no CD music.";
    static const char music[]=" Set CD music Off",both[]=" Set CD music Off and Background loading Off";
    unsigned spoken=0u,silent=0u;
    for(int result=NATIVE_CACHE_SKIPPED;result<=NATIVE_CACHE_POOL_STAGE;++result)
        for(unsigned standalone=0u;standalone<2u;++standalone)
            for(unsigned installed=0u;installed<2u;++installed) {
                const char *said=native_cache_cdda_refusal((enum native_cache_result)result,standalone,installed);
                if(result==NATIVE_CACHE_READY || (result==NATIVE_CACHE_SKIPPED && !standalone)) {
                    CHECK(!said);++silent;continue;
                }
                if(result==NATIVE_CACHE_CANCELLED) {
                    CHECK(said && !strcmp(said,"cancelled during native executable mapping"));++spoken;continue;
                }
                const char *sentence=standalone?standalone_first:first[result];
                const char *setting=standalone && installed?music:both;
                /* "Retail boot: " and the first sentence fill a 76-column line. */
                CHECK(sentence && strlen(sentence)==76u-13u && sentence[strlen(sentence)-1u]=='.');
                CHECK(said && !strncmp(said,sentence,strlen(sentence)) &&
                    !strcmp(said+strlen(sentence),setting) && strlen(setting)<=76u);
                ++spoken;
            }
    CHECK(spoken==30u && silent==6u);
    puts("PASS CD music reader refusal text: each refusal names the setting that starts the game; CD music Off alone only where the installed standalone New module takes it");
}
/* Exercise a new launch with the disk left intact but fresh package and RAM.
 * Both the source proof returned to the GUI and the seed validated by the
 * detached reader must still describe the original bytes after any cache hit. */
static unsigned repeat_launch(const uint8_t *boot,size_t bytes,const char *root,bool authored,
    bool vmu_on,unsigned expected_scans,bool accepted) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=authored;
    memcpy(module,before,sizeof(module));
    struct native_repeat_record *pending=NULL;
    bool standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,root,vmu_on,logger,cancelled,&proof,&standalone,&pending);
    /* The combined module is selected throughout: an executable its check
     * does not recognize is unsupported, never a silent unseeded launch. */
    CHECK(result==(accepted?NATIVE_CACHE_READY:NATIVE_CACHE_UNSUPPORTED));
    CHECK(io.reads==1u && io.extent_calls==expected_scans && io.builds==expected_scans);
    CHECK(proof.complete && proof.crc32==kui_crc32(0,boot,bytes));
    uint8_t expected[32];digest(boot,bytes,expected);CHECK(!memcmp(proof.sha256,expected,32u));
    if(accepted) {
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
        CHECK(!standalone && kui_vmu_native_cache_seed_read(module+128u,
            KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin));
        size_t program_bytes;CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
        CHECK(kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out));
    } else CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    CHECK(!io.vmu_path_lookups && io.opens==io.closed);
    return io.renames;
}
static void repeat_tests(uint8_t *boot,size_t bytes,bool authored) {
    const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
        1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,
        KUI_RETAIL_READER_ASYNC_EAGER,KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,0u};
    setup(boot,bytes);map.reader=KUI_RETAIL_READER_ASYNC;
    memcpy(module+3072u,&cap,sizeof(cap));memcpy(before,module,sizeof(module));
    memcpy(package.info.build,"0123456789ab",13u);package.info.crc32=kui_crc32(0,module,sizeof(module));
    const char *root="/Games/Native";
    CHECK(repeat_launch(boot,bytes,root,authored,false,1u,true)==1);
    CHECK(repeat_launch(boot,bytes,root,authored,false,0u,true)==0);
    unsigned saved=0u;
    while(saved<20u && !(disk[saved].exists && !disk[saved].directory &&
          !strncmp(disk[saved].path,"0:/KUI/GMCACHE/",15u)))++saved;
    CHECK(saved<20u);
    char stored_path[128];strcpy(stored_path,disk[saved].path);
    const struct fake_node original=disk[saved];
    for(unsigned damage=0;damage<4u;damage++) {
        int found=node_find(stored_path);CHECK(found>=0);saved=(unsigned)found;
        disk[saved]=original;
        if(damage==0u)disk[saved].size--;
        if(damage==1u)disk[saved].data[0]^=1u;
        if(damage==2u)disk[saved].directory=true;
        if(damage==3u)disk[saved].data[disk[saved].size-1u]^=1u;
        const struct fake_node damaged=disk[saved];
        bool owned=damage==3u;
        CHECK(repeat_launch(boot,bytes,root,authored,false,1u,true)==(unsigned)owned);
        if(owned)CHECK(repeat_launch(boot,bytes,root,authored,false,0u,true)==0);
        else CHECK(!memcmp(&damaged,&disk[saved],sizeof(damaged)));
    }
    /* An identical reader with VMU on may consume an existing Off record
     * after the GUI's separate advisory lookup misses. It must not publish. */
    CHECK(repeat_launch(boot,bytes,root,authored,true,0u,true)==0);
    const char *conflicts[]={"0:/kui/gmcache","/KUI/GMCACHE/disc","/KUI/VMU"};
    for(unsigned i=0;i<sizeof(conflicts)/sizeof(conflicts[0]);++i) {
        CHECK(repeat_launch(boot,bytes,conflicts[i],authored,false,1u,true)==0);
        CHECK(!io.stats && !io.opens && !io.mkdirs);
    }
    ++package.info.crc32;
    CHECK(repeat_launch(boot,bytes,root,authored,false,1u,true)==1);
    --package.info.crc32;
    map.reader=KUI_RETAIL_READER_ASYNC_EAGER;
    CHECK(repeat_launch(boot,bytes,root,authored,false,1u,true)==1);
    map.reader=KUI_RETAIL_READER_ASYNC;
    CHECK(repeat_launch(boot,bytes,root,authored,false,0u,true)==0);
    /* A different executable under the same GDI/path cannot inherit a
     * prior positive decision, even if it keeps the old executable length. */
    uint8_t *replacement=calloc(1,bytes);CHECK(replacement);
    CHECK(repeat_launch(replacement,bytes,root,false,false,1u,false)==0);
    free(replacement);
    if(!authored)printf("Original repeat: %zu original bytes read and CRC checked on every launch; "
        "GUI lifetime/discovery 1/1 cold, 0/0 warm; corruption and replacement missed\n",bytes);
}
static void actual_frontend(const char *path) {
    FILE *f=fopen(path,"rb");CHECK(f && !fseek(f,0,SEEK_END));long length=ftell(f);CHECK(length>128 && length<=0xc00000);rewind(f);
    size_t bytes=(size_t)length;uint8_t *boot=malloc(bytes);CHECK(boot && fread(boot,1,bytes,f)==bytes && !fclose(f));
    {
        uint8_t wire[1024];size_t program_bytes;
        CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
        if(kui_vmu_native_resolution_cache_build(boot,program_bytes,load,wire,sizeof(wire),NULL) &&
           get32(wire+20u)==3u) {actual_arena_frontend(boot,bytes);return;}
    }
    setup(boot,bytes);CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_READY);
    CHECK(io.builds==1u && io.writes==1u && io.syncs==1u && io.renames==1u);
    const unsigned cold_cancel_visits=io.cancel_checks;
    char name[120];cache_path(name,boot,bytes);int stored=node_find(name);CHECK(stored>=0 && disk[stored].size==1024u);
    setup(boot,bytes);seed_cache(boot,bytes,true);
    CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_READY);
    CHECK(io.replays==1u && !io.builds && !io.writes && !io.renames);
    size_t program_bytes;CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
    if(bytes-program_bytes==0x8000u) {
        /* A cache cannot authorize a changed or malformed source footer. */
        uint8_t saved=boot[bytes-1u];boot[bytes-1u]^=1u;setup(boot,bytes);
        CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_SKIPPED);
        CHECK(!io.builds && !io.replays && !io.writes && !io.renames);
        boot[bytes-1u]=saved;
    } else if(program_bytes!=bytes) {
        /* A reclaimed arena tail becomes heap once the game runs, but it is
         * still source: a changed tail names another record, so the stored
         * proof is never replayed and a fresh one is published. */
        setup(boot,bytes);seed_cache(boot,bytes,true);
        uint8_t saved=boot[bytes-1u];boot[bytes-1u]^=1u;
        CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && !io.replays && io.renames==1u);
        boot[bytes-1u]=saved;
    }
    /* Corrupt, truncated, old epoch and other-image records all rebuild and
     * replace the stale name; successful next launch no longer rescans. */
    for(unsigned corruption=0;corruption<4u;corruption++) {
        setup(boot,bytes);unsigned n=seed_cache(boot,bytes,true);
        if(corruption==0u) disk[n].data[600]^=1u;
        if(corruption==1u) disk[n].size--;
        if(corruption==2u) {disk[n].data[16]++;seal(disk[n].data);}
        if(corruption==3u) {disk[n].data[32]^=1u;seal(disk[n].data);}
        CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_READY && io.builds==1u && io.renames==1u);
        CHECK(node_find(name)>=0);
    }
    for(unsigned failure=FAIL_OPEN;failure<=FAIL_MKDIR;failure++) {
        setup(boot,bytes);io.fail=failure;
        CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_READY && io.builds==1u);
        CHECK(node_find(name)<0); /* no partial canonical cache publication */
    }
    const char *conflicts[]={"/KUI/VMU","/kui/vmu/native-cache/v1","/KUI/VMU/NATIVE~1/V1"};
    for(unsigned i=0;i<sizeof(conflicts)/sizeof(conflicts[0]);i++) {
        setup(boot,bytes);CHECK(prepare(true,0u,false,conflicts[i])==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && !io.opens && !io.writes && !io.renames);
    }
    for(unsigned cancel_at=1u;cancel_at<=cold_cancel_visits;cancel_at++) {
        setup(boot,bytes);io.cancel_at=cancel_at;
        CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_CANCELLED);
    }
    for(unsigned boundary=1u;boundary<=8u;boundary++) {
        setup(boot,bytes);
        if(boundary==7u) {unsigned n=seed_cache(boot,bytes,true);disk[n].data[600]^=1u;}
        io.cancel_when=boundary;
        CHECK(prepare(true,0u,false,"/Games/PS2")==NATIVE_CACHE_CANCELLED);
        CHECK(io.renames==(boundary==8u?1u:0u)); /* only a complete cache file may have been renamed */
    }
    /* Both native background choices share the actual detector/cache path,
     * while their distinct wire reader values remain bound to the request. */
    const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
        1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,
        KUI_RETAIL_READER_ASYNC_EAGER,KUI_NATIVE_DUAL_LEASE_BYTES,0u};
    for(unsigned reader=KUI_RETAIL_READER_ASYNC;reader<=KUI_RETAIL_READER_ASYNC_EAGER;reader++) {
        setup(boot,bytes);map.reader=reader;memcpy(module+3072u,&cap,sizeof(cap));
        memcpy(before,module,sizeof(module));
        CHECK(prepare(true,reader,false,"/Games/PS2")==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && io.writes==1u && io.syncs==1u && io.renames==1u);
        setup(boot,bytes);seed_cache(boot,bytes,true);map.reader=reader;
        memcpy(module+3072u,&cap,sizeof(cap));memcpy(before,module,sizeof(module));
        CHECK(prepare(true,reader,false,"/Games/PS2")==NATIVE_CACHE_READY);
        CHECK(io.replays==1u && !io.builds && !io.writes && !io.renames);
        size_t program_bytes;CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
        const size_t tail=program_bytes==bytes?0u:program_bytes%KUI_SHA256_PREFIX_STRIDE;
        CHECK(io.source_sha_bytes==bytes+tail);
        CHECK(io.source_sha_calls==(bytes+KUI_SHA256_PREFIX_STRIDE-1u)/KUI_SHA256_PREFIX_STRIDE+
            (program_bytes!=bytes) && io.extent_calls==1u);
        printf("  Native hot cache SHA: %s reader=%u source_bytes=%zu program_bytes=%zu before_bytes=%zu after_bytes=%zu fresh_reads=%u extent_calls=%u\n",
            path,reader,bytes,program_bytes,bytes+program_bytes,io.source_sha_bytes,io.reads,io.extent_calls);
    }
    /* VMU Off keeps both Background readers' complete executable proof in
     * RAM, and never even stats the VMU/cache tree. A damaged old cache is
     * deliberately present but must be irrelevant to this route. */
    for(unsigned reader=KUI_RETAIL_READER_STANDARD;reader<=KUI_RETAIL_READER_ASYNC_EAGER;reader++) {
        setup(boot,bytes);map.reader=reader;allow_persistent_cache=false;
        if(reader)memcpy(module+3072u,&cap,sizeof(cap));
        memcpy(before,module,sizeof(module));
        unsigned stale=seed_cache(boot,bytes,true);disk[stale].data[0]^=1u;
        io.fail=FAIL_OPEN;
        CHECK(prepare(true,reader,false,"/Games/PS2")==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && !io.replays && !io.stats && !io.mkdirs && !io.opens &&
            !io.writes && !io.syncs && !io.renames && !io.unlinks);
    }
    repeat_tests(boot,bytes,false);free(boot);
}
#if KUI_NATIVE_EXIT_RULES
/* K-UI's launch check and the exit rules (docs/cdda-group-b-exit-study.md,
 * "K-UI's check"). The module is a combined reader with its seed moved off
 * payload 0x150, where the rule record stands. */
enum {RULE_SEED_AT=1280u};
static void rule_module(const uint8_t *boot,size_t bytes,bool record,uint32_t module_bits) {
    const struct kui_native_dual_capability cap={KUI_NATIVE_DUAL_MAGIC0,KUI_NATIVE_DUAL_MAGIC1,
        1u,KUI_NATIVE_DUAL_CAPABILITY_BYTES,KUI_RETAIL_READER_ASYNC,
        KUI_RETAIL_READER_ASYNC_EAGER,KUI_NATIVE_DUAL_COMPACT_LEASE_BYTES,0u};
    setup(boot,bytes);map.reader=KUI_RETAIL_READER_ASYNC;
    memset(module,0x59,sizeof(module));kui_vmu_native_cache_seed_template(module+RULE_SEED_AT);
    memcpy(module+3072u,&cap,sizeof(cap));
    if(record) {
        const uint8_t entry[16]={'K','U','I','X','R','L','0','1',1,0,0,0,
            (uint8_t)module_bits,(uint8_t)(module_bits>>8),(uint8_t)(module_bits>>16),(uint8_t)(module_bits>>24)};
        memcpy(module+KUI_NATIVE_EXIT_RULE_OFFSET,entry,sizeof(entry));
    }
    memcpy(before,module,sizeof(module));
    memcpy(package.info.build,"0123456789ab",13u);package.info.crc32=kui_crc32(0,module,sizeof(module));
}
static bool cache_tree_touched(void) {
    for(unsigned i=0;i<20u;i++)
        if(disk[i].exists && !strncmp(disk[i].path,"0:/KUI/VMU",10u))return true;
    return false;
}
/* One launch on the disk as it stands, with a fresh package and fresh RAM. */
static enum native_cache_result rule_launch(const uint8_t *boot,size_t bytes,uint32_t family,bool vmu_on,
    uint32_t pool_bytes,bool publish) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;io.rule_family=family;
    if(pool_bytes) {io.forced_pool=UINT32_C(0x8cdb0000);io.forced_pool_bytes=pool_bytes;}
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Rules",vmu_on,logger,cancelled,&proof,&standalone,&pending);
    CHECK(io.reads==1u && proof.complete && io.opens==io.closed && !standalone);
    if(result==NATIVE_CACHE_READY) {
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
        CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin));
        size_t program_bytes;CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
        /* What the reader's stage does with the seed: a replay, word
         * against word. */
        CHECK(kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out));
        CHECK(out.exits.family==(family?family:KUI_VMU_NATIVE_EXIT_FAMILY) && get32(wire+20u)==(family?6u:1u));
    } else CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    if(pending) {if(publish)native_repeat_publish(pending,logger,cancelled);free(pending);}
    /* Virtual VMU On looks for a saved proof there, as for every program;
     * nothing is ever created there for a rule family's record. */
    CHECK(!cache_tree_touched() && (vmu_on || !io.vmu_path_lookups));
    return result;
}
#if defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS
/* Exit widening E2 (docs/cdda-looney-tunes-round-a-spec.md 2.3): a family
 * 19 or 20 record whose restart routine's begin literal (+ 0x44; the routine
 * at entries[2], or entries[3] for family 20) is not the image's end. The
 * authored image puts that literal at the end, as Kao's, or inside. */
static void crt_begin(uint8_t *boot,size_t bytes,uint32_t family,uint32_t begin) {
    const size_t at=(family==KUI_VMU_NATIVE_EXIT_PAIR_RESTART?0x300u:0x380u)+0x44u;CHECK(at+4u<=bytes);
    for(unsigned i=0;i<4u;i++)boot[at+i]=(uint8_t)(begin>>(8u*i));
}
#endif
static void exit_rule_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*17u+1u);
#if defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS
    /* With E2, families 19 and 20 are authored in Kao's form (the clear
     * begins at the image's end), so their records are stored as today;
     * E2's own form is crt_zero_bss_tests'. */
    crt_begin(boot,sizeof(boot),KUI_VMU_NATIVE_EXIT_PAIR_RESTART,load+(uint32_t)sizeof(boot));
    crt_begin(boot,sizeof(boot),KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART,load+(uint32_t)sizeof(boot));
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
    /* Rule 26 has no bit in a module's capability: the route admits it. */
    const uint32_t all=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_PD107_PAIR+1u)-1u;
#else
    const uint32_t all=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_RULE_LAST+1u)-1u;
#endif
    char line[80],refused[80];
    /* Rule 21 (bit 9) with the pd 1.07 forms (docs/cdda-early-sdk-pd107-spec.md 3.5). */
    CHECK(all==(KUI_NATIVE_PD107?0x3ffu:0x1ffu));
    /* Family 21 is a pd 1.07 record, admitted only with bit 28: its own
     * test (pd107_tests). */
    for(uint32_t family=12u;family<=KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART;family++) {
        const uint32_t bit=KUI_VMU_NATIVE_EXIT_RULE_BIT(family);
        snprintf(line,sizeof(line),"Native reader: exit rule family %u",(unsigned)family);
        snprintf(refused,sizeof(refused),"Native reader: exit rule family %u is not accepted",(unsigned)family);
        /* A module without the record, or one of another version: today's
         * answer for a program only a rule admits. The builder gets no bit. */
        test_kui_exit_rule_bits=all;
        for(unsigned kind=0;kind<3u;kind++) {
            rule_module(boot,sizeof(boot),kind!=0u,all);
            if(kind==2u) {module[KUI_NATIVE_EXIT_RULE_OFFSET+8u]=2u;memcpy(before,module,sizeof(module));}
            CHECK(rule_launch(boot,sizeof(boot),family,false,0u,true)==(kind==1u?NATIVE_CACHE_READY:NATIVE_CACHE_UNSUPPORTED));
            if(kind!=1u) {
                CHECK(io.rule_builds==1u && !io.rules_seen && logged("Native reader: SDK not recognized; the stage would stop"));
                CHECK(!logged(line) && !logged(refused));
            }
        }
        /* The record and K-UI's bit: READY, the family's line, and the
         * repeat-launch record handed back and published. */
        rule_module(boot,sizeof(boot),true,all);
        CHECK(rule_launch(boot,sizeof(boot),family,false,0u,true)==NATIVE_CACHE_READY);
        CHECK(io.rule_builds==1u && io.rules_seen==all && logged(line) && !logged(refused));
        unsigned stored=0u;
        for(unsigned i=0;i<20u;i++)
            if(disk[i].exists && !disk[i].directory && !strncmp(disk[i].path,"0:/KUI/GMCACHE/",15u))++stored;
        CHECK(stored==1u);
        /* Read back, replayed and admitted, with the line again. */
        CHECK(rule_launch(boot,sizeof(boot),family,false,0u,true)==NATIVE_CACHE_READY);
        CHECK(!io.rule_builds && !io.builds && io.replays==1u && logged(line) && !logged(refused));
        /* The same stored record with K-UI's bit dropped: refused, with its
         * line and no family line. The bits K-UI does not hold are not
         * handed to the builder either. */
        test_kui_exit_rule_bits=all&~bit;
        CHECK(rule_launch(boot,sizeof(boot),family,false,0u,true)==NATIVE_CACHE_READER_TOO_OLD);
        CHECK(!io.rule_builds && io.replays==1u && logged(refused) && !logged(line));
        test_kui_exit_rule_bits=all;
        /* The same stored record and a module that lacks the bit. The
         * store's key names the module by build, size and checksum, so the
         * test keeps those: the record alone differs. */
        const uint32_t crc=package.info.crc32;
        module[KUI_NATIVE_EXIT_RULE_OFFSET+12u]=(uint8_t)(all&~bit);
        module[KUI_NATIVE_EXIT_RULE_OFFSET+13u]=(uint8_t)((all&~bit)>>8);memcpy(before,module,sizeof(module));
        package.info.crc32=crc;
        CHECK(rule_launch(boot,sizeof(boot),family,false,0u,true)==NATIVE_CACHE_READER_TOO_OLD);
        CHECK(!io.rule_builds && logged(refused) && !logged(line));
        /* Fresh, each way: the builder is handed the module's bits and
         * K-UI's own only, and answers as today without the rule's. */
        rule_module(boot,sizeof(boot),true,all&~bit);
        CHECK(rule_launch(boot,sizeof(boot),family,false,0u,true)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(io.rules_seen==(all&~bit) && !logged(line) && !logged(refused));
        rule_module(boot,sizeof(boot),true,all|UINT32_C(0xffffffc0));test_kui_exit_rule_bits=bit;
        CHECK(rule_launch(boot,sizeof(boot),family,false,0u,true)==NATIVE_CACHE_READY && io.rules_seen==bit);
#if NATIVE_REPEAT_EARLY_SDK
        /* That module publishes bit 29 too: the pd 1.09 flag goes with the
         * rule bits, never in them. */
        CHECK(io.early_seen);
#else
        CHECK(!io.early_seen);
#endif
        test_kui_exit_rule_bits=all&~bit;
        rule_module(boot,sizeof(boot),true,all);
        CHECK(rule_launch(boot,sizeof(boot),family,false,0u,true)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(io.rules_seen==(all&~bit) && !logged(line) && !logged(refused));
        test_kui_exit_rule_bits=all;
        /* A rule-admitted program that the pool rule then refuses still
         * logs its family, before the pool's line. */
        rule_module(boot,sizeof(boot),true,all);
        CHECK(rule_launch(boot,sizeof(boot),family,false,0x80000u,true)==NATIVE_CACHE_POOL_SMALL);
        CHECK(logged(line) && strstr(log_text,"cannot spare the") &&
            strstr(log_text,line)<strstr(log_text,"cannot spare the"));
        /* With the saved-proof file allowed (Virtual VMU On) a rule family's
         * record is still never written under KUI/VMU/native-cache. */
        rule_module(boot,sizeof(boot),true,all);
        CHECK(rule_launch(boot,sizeof(boot),family,true,0u,true)==NATIVE_CACHE_READY && logged(line));
        CHECK(!io.writes && !io.renames);
    }
    /* An ordinary program is not touched by any of this: the same record
     * and the same answer with and without the module's record. */
    for(unsigned record=0;record<2u;record++) {
        rule_module(boot,sizeof(boot),record!=0u,all);
        CHECK(rule_launch(boot,sizeof(boot),0u,false,0u,false)==NATIVE_CACHE_READY);
        CHECK(io.rules_seen==(record?all:0u) && !strstr(log_text,"exit rule family"));
    }
    /* A module that is not the combined reader gets no bit, record or not. */
    rule_module(boot,sizeof(boot),true,all);memset(module+3072u,0x59,sizeof(struct kui_native_dual_capability));
    memcpy(before,module,sizeof(module));map.reader=0u;
    {
        memset(&io,0,sizeof(io));io.boot=boot;io.bytes=sizeof(boot);io.authored_resolution=true;io.rule_family=12u;
        log_used=0u;log_text[0]=0;bool standalone=false;struct native_cache_source_proof proof={0};
        allow_persistent_cache=false;
        CHECK(native_cache_prepare(&game,&map,true,0u,false,&package,"/Games/Rules",false,logger,cancelled,
            &proof,&standalone)==NATIVE_CACHE_SKIPPED);
        CHECK(io.rule_builds==1u && !io.rules_seen && !strstr(log_text,"exit rule family"));
    }
    test_kui_exit_rule_bits=0u;
    puts("PASS exit rules in the launch check: module record and K-UI's bits, fresh and stored, refusals with their lines, the pool rule after the family's line, nothing under KUI/VMU/native-cache");
}
#endif
#if KUI_NATIVE_EXIT_RULES
/* The data-word proof in K-UI's launch check (docs/cdda-data-word-proof.md,
 * round 2's spec, K-UI items 1 to 5). */
static enum native_cache_result proof_launch(const uint8_t *boot,size_t bytes,uint32_t family,bool vmu_on,
    uint32_t pool_bytes) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;io.proof_family=family;
    if(pool_bytes) {io.forced_pool=UINT32_C(0x8cdb0000);io.forced_pool_bytes=pool_bytes;}
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Proof",vmu_on,logger,cancelled,&proof,&standalone,&pending);
    CHECK(io.reads==1u && proof.complete && io.opens==io.closed && !standalone);
    if(result==NATIVE_CACHE_READY) {
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
        CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin));
        size_t program_bytes;CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
        CHECK(kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out));
        const bool rule=family>=KUI_VMU_NATIVE_EXIT_RULE_FIRST;
        CHECK(out.exits.family==(rule?family:KUI_VMU_NATIVE_EXIT_FAMILY) && get32(wire+20u)==(rule?6u:1u));
    } else CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    CHECK(!cache_tree_touched() && (vmu_on || !io.vmu_path_lookups));
    return result;
}
#if KUI_NATIVE_LAYOUT_RULES
#if NATIVE_REPEAT_HEAP_V201
static bool stored_key_at(const uint8_t *boot,size_t bytes,bool proof,uint32_t rule,bool heap_v201) {
    uint8_t hash[32],key[32];char path[120];digest(boot,bytes,hash);
    native_repeat_key(key,hash,&map,&package,true,proof,false,rule,heap_v201);native_repeat_path(path,key);
    int at=node_find(path);return at>=0 && disk[at].exists;
}
static bool stored_rule_at(const uint8_t *boot,size_t bytes,bool proof,uint32_t rule) {
    return stored_key_at(boot,bytes,proof,rule,false);
}
#else
static bool stored_rule_at(const uint8_t *boot,size_t bytes,bool proof,uint32_t rule) {
    uint8_t hash[32],key[32];char path[120];digest(boot,bytes,hash);
    native_repeat_key(key,hash,&map,&package,true,proof,false,rule);native_repeat_path(path,key);
    int at=node_find(path);return at>=0 && disk[at].exists;
}
#endif
static bool stored_at(const uint8_t *boot,size_t bytes,bool proof) {return stored_rule_at(boot,bytes,proof,0u);}
#else
static bool stored_at(const uint8_t *boot,size_t bytes,bool proof) {
    uint8_t hash[32],key[32];char path[120];digest(boot,bytes,hash);
    native_repeat_key(key,hash,&map,&package,true,proof,false);native_repeat_path(path,key);
    int at=node_find(path);return at>=0 && disk[at].exists;
}
#endif
static unsigned stored_count(void) {
    unsigned stored=0u;
    for(unsigned i=0;i<20u;i++)
        if(disk[i].exists && !disk[i].directory && !strncmp(disk[i].path,"0:/KUI/GMCACHE/",15u))++stored;
    return stored;
}
static void data_word_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*17u+1u);
    const uint32_t all=63u;const char *line="Native reader: data-word proof";
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;
    const uint32_t families[]={KUI_VMU_NATIVE_EXIT_FAMILY,12u,14u,17u};
    for(unsigned f=0;f<sizeof(families)/sizeof(families[0]);f++) {
        const uint32_t family=families[f];const bool rule=family>=KUI_VMU_NATIVE_EXIT_RULE_FIRST;
        char family_line[80];snprintf(family_line,sizeof(family_line),"Native reader: exit rule family %u",(unsigned)family);
        /* A module without the record, or one of another version: no proof,
         * today's answer. */
        for(unsigned kind=0;kind<2u;kind++) {
            rule_module(boot,sizeof(boot),kind!=0u,all);
            if(kind) {module[KUI_NATIVE_EXIT_RULE_OFFSET+8u]=2u;memcpy(before,module,sizeof(module));}
            CHECK(proof_launch(boot,sizeof(boot),family,false,0u)==NATIVE_CACHE_UNSUPPORTED);
            CHECK(!io.proof_seen && !logged(line) && logged("Native reader: SDK not recognized; the stage would stop"));
        }
        /* The record, K-UI's switch, Virtual VMU Off: READY, the line, and
         * the repeat record under the proof's own key only. */
        rule_module(boot,sizeof(boot),true,all);
        CHECK(proof_launch(boot,sizeof(boot),family,false,0u)==NATIVE_CACHE_READY);
        CHECK(io.proof_seen && io.rules_seen==all && logged(line) && logged(family_line)==rule);
        CHECK(stored_count()==1u && stored_at(boot,sizeof(boot),true) && !stored_at(boot,sizeof(boot),false));
        if(rule) CHECK(strstr(log_text,family_line)<strstr(log_text,line));
        /* Read back, replayed and admitted, with the line again. */
        CHECK(proof_launch(boot,sizeof(boot),family,false,0u)==NATIVE_CACHE_READY);
        CHECK(!io.builds && io.replays==1u && logged(line) && logged(family_line)==rule);
        /* K-UI's switch off: the stored record is never read, the program
         * is refused as today, and nothing is asked of the builder. */
        test_kui_data_word_proof=false;
        CHECK(proof_launch(boot,sizeof(boot),family,false,0u)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(!io.replays && !io.proof_seen && io.builds==1u && !logged(line));
        test_kui_data_word_proof=true;
        /* K-UI's rule bits all dropped: no proof either. */
        test_kui_exit_rule_bits=0u;
        CHECK(proof_launch(boot,sizeof(boot),family,false,0u)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(!io.replays && !io.proof_seen && !logged(line));
        test_kui_exit_rule_bits=all;
        /* Virtual VMU On: the proof's reader has no virtual card; the proof
         * is not asked for and nothing is written under KUI/VMU/native-cache. */
        rule_module(boot,sizeof(boot),true,all);
        CHECK(proof_launch(boot,sizeof(boot),family,true,0u)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(!io.proof_seen && !logged(line));
        /* The pool rule refuses after the proof's line. */
        rule_module(boot,sizeof(boot),true,all);
        CHECK(proof_launch(boot,sizeof(boot),family,false,0x80000u)==NATIVE_CACHE_POOL_SMALL);
        CHECK(logged(line) && strstr(log_text,line)<strstr(log_text,"cannot spare the"));
        /* A rule family through the proof needs that rule's bit. */
        if(rule) {
            rule_module(boot,sizeof(boot),true,all&~KUI_VMU_NATIVE_EXIT_RULE_BIT(family));
            CHECK(proof_launch(boot,sizeof(boot),family,false,0u)==NATIVE_CACHE_UNSUPPORTED && !logged(line));
        }
    }
    /* An ordinary program and a rule's program: asked for nothing new, no
     * line, stored under the present key as before. */
    rule_module(boot,sizeof(boot),true,all);
    CHECK(rule_launch(boot,sizeof(boot),0u,false,0u,true)==NATIVE_CACHE_READY && !logged(line));
    CHECK(stored_count()==1u && stored_at(boot,sizeof(boot),false));
    rule_module(boot,sizeof(boot),true,all);
    CHECK(rule_launch(boot,sizeof(boot),13u,false,0u,true)==NATIVE_CACHE_READY && !logged(line));
    CHECK(stored_at(boot,sizeof(boot),false) && !stored_at(boot,sizeof(boot),true));
    test_kui_exit_rule_bits=0u;
    puts("PASS data-word proof in the launch check: module record, K-UI's switch and bits, Virtual VMU Off only, "
        "its own repeat key fresh and stored, the line before the pool rule, nothing under KUI/VMU/native-cache");
}
#endif
#if KUI_NATIVE_EXIT_RULES
/* The reviewed start-up pool rows in K-UI's launch check
 * (docs/cdda-f1-pool-table.md, 7.4 and 7.6 check 4). The authored program
 * stands for a listed row image: only the row gives its record, through the
 * proof, with the rows' flag beside the proof's bit and a rule bit. */
static void row_key_path(char path[120],const uint8_t *boot,size_t bytes,uint32_t rule) {
    uint8_t hash[32],key[32];digest(boot,bytes,hash);
    native_repeat_key(key,hash,&map,&package,true,true,true
#if KUI_NATIVE_LAYOUT_RULES
        ,rule
#endif
#if NATIVE_REPEAT_HEAP_V201
        ,false
#endif
        );
    (void)rule;native_repeat_path(path,key);
}
static bool stored_row_at(const uint8_t *boot,size_t bytes,uint32_t rule) {
    char path[120];row_key_path(path,boot,bytes,rule);
    int at=node_find(path);return at>=0 && disk[at].exists;
}
/* The last layout rule a list reads: D4, or D9 with K-UI's switch
 * (docs/cdda-group-e-round-1-spec.md 3.4). */
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
#define LAST_LAYOUT_RULE KUI_VMU_NATIVE_LAYOUT_RULE_D9
#else
#define LAST_LAYOUT_RULE 4u
#endif
/* Whether the launch asked the card for a row key, with any layout rule. */
static bool row_key_asked(const uint8_t *boot,size_t bytes) {
    for(uint32_t rule=0u;rule<=LAST_LAYOUT_RULE;rule++) {
        char path[120];row_key_path(path,boot,bytes,rule);
        for(unsigned i=0;i<io.gmcache_stats && i<GMCACHE_NAMES;i++)if(!strcmp(io.gmcache[i],path))return true;
    }
    return false;
}
/* Every lookup of the launch was of a row key. */
static bool only_row_keys_asked(const uint8_t *boot,size_t bytes) {
    CHECK(io.gmcache_stats<=GMCACHE_NAMES);
    for(unsigned i=0;i<io.gmcache_stats;i++) {
        bool row=false;
        for(uint32_t rule=0u;rule<=LAST_LAYOUT_RULE && !row;rule++) {
            char path[120];row_key_path(path,boot,bytes,rule);row=!strcmp(io.gmcache[i],path);
        }
        if(!row)return false;
    }
    return true;
}
static enum native_cache_result row_launch(const uint8_t *boot,size_t bytes,uint32_t rule,bool vmu_on,
    uint32_t pool,uint32_t pool_bytes) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;
    io.start_row=true;io.layout_rule=rule;
    if(pool) {io.forced_pool=pool;io.forced_pool_bytes=pool_bytes;}
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Rows",vmu_on,logger,cancelled,&proof,&standalone,&pending);
    CHECK(io.reads==1u && proof.complete && io.opens==io.closed && !standalone);
    if(result==NATIVE_CACHE_READY) {
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
        CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin));
        size_t program_bytes;CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
        CHECK(kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out));
    } else CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    /* The launch's own lookups only, not the publication's. */
    io.gmcache_frozen=true;
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    CHECK(!cache_tree_touched() && (vmu_on || !io.vmu_path_lookups));
    return result;
}
/* The card's lookups of one fresh launch of an ordinary or a proof program,
 * as the list of paths. */
static unsigned card_reads(const uint8_t *boot,size_t bytes,bool proof_program,char paths[GMCACHE_NAMES][120]) {
    for(unsigned i=0;i<20u;i++)disk[i].exists=false;
    rule_module(boot,bytes,true,63u);
    const enum native_cache_result result=proof_program?proof_launch(boot,bytes,KUI_VMU_NATIVE_EXIT_FAMILY,false,0u):
        rule_launch(boot,bytes,0u,false,0u,true);
    CHECK(result==NATIVE_CACHE_READY && io.gmcache_stats<=GMCACHE_NAMES);
    memcpy(paths,io.gmcache,sizeof(io.gmcache));
    return io.gmcache_stats;
}
static void start_row_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*23u+7u);
    const uint32_t all=63u;const char *line="Native reader: reviewed start-up pool";
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_start_rows=true;
#if KUI_NATIVE_LAYOUT_RULES
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
    /* Group E round 1: a row record whose layout D9 found as well. */
    const uint32_t rules[]={0u,KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D9};
    const unsigned fresh_reads=4u; /* the row key, then with D2, D1 and D9 */
    static const char *const rule_lines[]={"","Native reader: layout rule D2","","","",
        "Native reader: layout rule D9"};
#else
    const uint32_t rules[]={0u,KUI_VMU_NATIVE_LAYOUT_RULE_D2};
    const unsigned fresh_reads=3u; /* the row key, then with D2 and D1 */
    static const char *const rule_lines[]={"","Native reader: layout rule D2"};
#endif
#else
    const uint32_t rules[]={0u};
    const unsigned fresh_reads=1u;
#endif
    for(unsigned r=0;r<sizeof(rules)/sizeof(rules[0]);r++) {
        const uint32_t rule=rules[r];
        for(unsigned i=0;i<20u;i++)disk[i].exists=false;
        /* The CD music reader, Virtual VMU Off: READY with the new line,
         * stored under the row key only; the card asked for row keys only. */
        rule_module(boot,sizeof(boot),true,all);
        CHECK(row_launch(boot,sizeof(boot),rule,false,0u,0u)==NATIVE_CACHE_READY);
        CHECK(io.rows_seen && io.builds==1u && logged(line) && !logged("Native reader: data-word proof"));
#if KUI_NATIVE_LAYOUT_RULES
        CHECK(logged("Native reader: layout rule D2")==(rule==KUI_VMU_NATIVE_LAYOUT_RULE_D2));
        if(rule)CHECK(logged(rule_lines[rule]) && strstr(log_text,line)<strstr(log_text,rule_lines[rule]));
#endif
        CHECK(io.gmcache_stats==fresh_reads && only_row_keys_asked(boot,sizeof(boot)));
        CHECK(stored_count()==1u && stored_row_at(boot,sizeof(boot),rule) &&
            !stored_at(boot,sizeof(boot),true) && !stored_at(boot,sizeof(boot),false));
#if KUI_NATIVE_LAYOUT_RULES
        for(uint32_t other=0u;other<=LAST_LAYOUT_RULE;other++)
            CHECK(other==rule || !stored_row_at(boot,sizeof(boot),other));
#endif
        /* Read back from it: one card read, two with layout rule D2, four
         * with D9 (the row key, D2, D1, D9). */
        CHECK(row_launch(boot,sizeof(boot),rule,false,0u,0u)==NATIVE_CACHE_READY);
        CHECK(!io.builds && io.replays==1u && logged(line) &&
            io.gmcache_stats==(rule==KUI_VMU_NATIVE_LAYOUT_RULE_D2?2u:rule?4u:1u));
        CHECK(stored_count()==1u);
        /* Virtual VMU On, another reader (no exit-rule record), K-UI's switch
         * off: refused as today, no row key asked, the flag not handed over. */
        CHECK(row_launch(boot,sizeof(boot),rule,true,0u,0u)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(!io.rows_seen && !io.replays && !row_key_asked(boot,sizeof(boot)) && !logged(line));
        rule_module(boot,sizeof(boot),false,all);
        CHECK(row_launch(boot,sizeof(boot),rule,false,0u,0u)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(!io.rows_seen && !io.replays && !row_key_asked(boot,sizeof(boot)) && !logged(line));
        rule_module(boot,sizeof(boot),true,all);
        test_kui_start_rows=false;
        CHECK(row_launch(boot,sizeof(boot),rule,false,0u,0u)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(!io.rows_seen && !io.replays && !row_key_asked(boot,sizeof(boot)) && !logged(line));
        test_kui_start_rows=true;
        /* The three pool refusals still refuse a row record, after its line;
         * nothing more is stored. */
        for(unsigned i=0;i<20u;i++)disk[i].exists=false;
        CHECK(row_launch(boot,sizeof(boot),rule,false,load,0x400000u)==NATIVE_CACHE_POOL_OVERLAP);
        CHECK(logged(line) && strstr(log_text,line)<strstr(log_text,"overlaps the live executable"));
        CHECK(row_launch(boot,sizeof(boot),rule,false,UINT32_C(0x8cdb0000),0x80000u)==NATIVE_CACHE_POOL_SMALL);
        CHECK(logged(line) && strstr(log_text,line)<strstr(log_text,"cannot spare the"));
        CHECK(row_launch(boot,sizeof(boot),rule,false,UINT32_C(0x8ce80000),0x180000u)==NATIVE_CACHE_POOL_STAGE);
        CHECK(logged(line) && strstr(log_text,line)<strstr(log_text,"meets the reader's memory"));
        CHECK(!stored_count());
    }
    /* A file that is not a row image: exactly today's card reads, with the
     * switch on as with it off (which is today's K-UI), for an ordinary
     * program and one through the data-word proof. */
    for(unsigned kind=0;kind<2u;kind++) {
        static char on[GMCACHE_NAMES][120],off[GMCACHE_NAMES][120];
        const unsigned reads_on=card_reads(boot,sizeof(boot),kind!=0u,on);
        CHECK(io.rows_seen==(kind!=0u) || kind==0u);
        test_kui_start_rows=false;
        const unsigned reads_off=card_reads(boot,sizeof(boot),kind!=0u,off);
        CHECK(!io.rows_seen);
        test_kui_start_rows=true;
        CHECK(reads_on==reads_off && reads_on>=1u && !memcmp(on,off,sizeof(on)));
    }
    test_kui_exit_rule_bits=0u;
    puts("PASS start-up pool rows in the launch check: the CD music reader and Virtual VMU Off only, K-UI's switch, "
        "the line, the row key fresh and stored (one card read, two with D2), the three pool refusals, "
        "today's card reads for every other file");
}
#endif
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
/* Layout rule D16 in the launch check (docs/cdda-4-wheel-thunder-study.md,
 * section 5): the authored program stands for a listed one. Its record is
 * the start-up row's with rule D16, under a key of its own; the card is
 * asked for that key alone, and no record without D16 is accepted for it. */
static void pool_buffers_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*13u+5u);
    const uint32_t all=63u;const char *line="Native reader: layout rule D16",*row="Native reader: reviewed start-up pool";
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_start_rows=true;test_pool_row=true;
    for(unsigned i=0;i<20u;i++)disk[i].exists=false;
    rule_module(boot,sizeof(boot),true,all);
    char key[120];row_key_path(key,boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D16);
    /* A key text of its own. */
    const uint32_t others[]={0u,KUI_VMU_NATIVE_LAYOUT_RULE_D1,KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D3,
        KUI_VMU_NATIVE_LAYOUT_RULE_D4,KUI_VMU_NATIVE_LAYOUT_RULE_D9,KUI_VMU_NATIVE_LAYOUT_RULE_D13};
    for(unsigned i=0;i<sizeof(others)/sizeof(others[0]);i++) {
        char other[120];row_key_path(other,boot,sizeof(boot),others[i]);CHECK(strcmp(other,key));
    }
    /* The first launch: READY with both lines, D16's key asked and stored. */
    CHECK(row_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D16,false,0u,0u)==NATIVE_CACHE_READY);
    CHECK(io.rows_seen && io.builds==1u && !io.replays && logged(row) && logged(line));
    CHECK(io.gmcache_stats==1u && !strcmp(io.gmcache[0],key));
    CHECK(stored_count()==1u && stored_row_at(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D16));
    /* The next: from its record, with one name asked and no proof. */
    CHECK(row_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D16,false,0u,0u)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(line) && io.gmcache_stats==1u && !strcmp(io.gmcache[0],key));
    CHECK(stored_count()==1u);
    /* Virtual VMU On, a reader without the rules' record and K-UI's switch
     * for the rows off: the record is not asked for, and nothing is ready. */
    CHECK(row_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D16,true,0u,0u)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.replays && !logged(line));
    rule_module(boot,sizeof(boot),false,all);
    CHECK(row_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D16,false,0u,0u)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.replays && !logged(line));
    rule_module(boot,sizeof(boot),true,all);test_kui_start_rows=false;
    CHECK(row_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D16,false,0u,0u)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.replays && !logged(line));test_kui_start_rows=true;
    /* A listed program whose record comes without the rule, or by another
     * one, is refused; the same record is accepted for any other program. */
    const uint32_t without[]={0u,KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D9};
    for(unsigned i=0;i<sizeof(without)/sizeof(without[0]);i++) for(unsigned listed=0;listed<2u;listed++) {
        for(unsigned k=0;k<20u;k++)disk[k].exists=false;
        test_pool_row=listed!=0u;
        const enum native_cache_result result=row_launch(boot,sizeof(boot),without[i],false,0u,0u);
        CHECK(result==(listed?NATIVE_CACHE_READER_TOO_OLD:NATIVE_CACHE_READY));
        CHECK(stored_count()==(listed?0u:1u) && !logged(line));
    }
    /* An unlisted program does not ask for D16's key. */
    for(unsigned k=0;k<20u;k++)disk[k].exists=false;
    test_pool_row=false;
    CHECK(row_launch(boot,sizeof(boot),0u,false,0u,0u)==NATIVE_CACHE_READY && io.gmcache_stats>1u);
    for(unsigned i=0;i<io.gmcache_stats && i<GMCACHE_NAMES;i++)CHECK(strcmp(io.gmcache[i],key));
    /* The pool rules refuse after the line; nothing is stored. */
    test_pool_row=true;for(unsigned k=0;k<20u;k++)disk[k].exists=false;
    CHECK(row_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D16,false,UINT32_C(0x8cdb0000),0x80000u)==
        NATIVE_CACHE_POOL_SMALL);
    CHECK(logged(line) && strstr(log_text,line)<strstr(log_text,"cannot spare the") && !stored_count());
    test_pool_row=false;test_kui_exit_rule_bits=0u;
    puts("PASS layout rule D16 in the launch check: a listed program's row record with its line, one key of its own "
        "fresh and stored, no proof the second time; refused without D16, with Virtual VMU On, another reader or the "
        "rows' switch off; no other program asks for the key");
}
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
/* The zero-tail rows in K-UI's launch check (docs/cdda-f1-later-round-1-spec.md
 * 3.5): an authored program of 1024 bytes whose row lists a 768-byte
 * prefix, its pool from the prefix's end. */
enum {ZERO_TAIL_PREFIX=768u};
static enum native_cache_result zero_tail_launch(const uint8_t *boot,size_t bytes,bool vmu_on,bool listed) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;
    io.start_row=listed;io.proof_family=KUI_VMU_NATIVE_EXIT_FAMILY;io.zero_tail_prefix=ZERO_TAIL_PREFIX;
    io.forced_pool=load+ZERO_TAIL_PREFIX;io.forced_pool_bytes=0x400000u;
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Tail",vmu_on,logger,cancelled,&proof,&standalone,&pending);
    CHECK(io.reads==1u && proof.complete && io.opens==io.closed && !standalone);
    if(result==NATIVE_CACHE_READY) {
        /* The record replays over the prefix, and names it. */
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
        CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin));
        CHECK(kui_vmu_native_resolution_cache_replay(boot,ZERO_TAIL_PREFIX,load,wire,1024u,pin,&out));
        CHECK(out.driver.image_bytes==ZERO_TAIL_PREFIX && get32(wire+24u)==ZERO_TAIL_PREFIX);
        CHECK(!kui_vmu_native_resolution_cache_replay(boot,bytes,load,wire,1024u,pin,&out));
    } else CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    io.gmcache_frozen=true;
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    CHECK(!cache_tree_touched() && (vmu_on || !io.vmu_path_lookups));
    return result;
}
static void tail_clear(void) {for(unsigned i=0;i<20u;i++)disk[i].exists=false;}
#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && NATIVE_REPEAT_HEAP_V201
/* Construct the proposed on-card record independently of the store switch,
 * so the old lookup can be run against exactly the same card. */
static void tail_record(struct native_repeat_record *record,const uint8_t *boot,size_t whole,size_t bytes) {
    static const char domain[]="K-UI zero-tail row record 1";
    uint8_t input[sizeof(domain)+32u],file_hash[32];
    memcpy(input,domain,sizeof(domain));digest(boot,whole,file_hash);
    native_repeat_key(input+sizeof(domain),file_hash,&map,&package,true,true,true,0u,false);
    digest(input,sizeof(input),record->key);
    struct kui_vmu_native_resolution r;mock(boot,bytes,&r);
    r.call.entry_begin=load+(uint32_t)bytes;r.call.entry_bytes=0x400000u;
    CHECK(kui_vmu_native_resolution_cache_encode(&r,record->wire,sizeof(record->wire)));
    native_repeat_seal(record,record->seal);
}
static void tail_store_tests(void) {
    uint8_t boot[1024]={0};
    for(unsigned i=0;i<ZERO_TAIL_PREFIX;i++)boot[i]=(uint8_t)(i*13u+5u);
    rule_module(boot,sizeof(boot),true,UINT32_C(0xff8003ff));
    struct native_repeat_record expected;char path[120];
    tail_record(&expected,boot,sizeof(boot),ZERO_TAIL_PREFIX);
    native_repeat_path(path,expected.key);
    CHECK(zero_tail_launch(boot,sizeof(boot),false,true)==NATIVE_CACHE_READY);
    CHECK(io.extent_calls==1u && io.zero_tail_lookups==1u && io.builds==1u);
    uint8_t seed[KUI_VMU_NATIVE_CACHE_SEED_BYTES];memcpy(seed,module+RULE_SEED_AT,sizeof(seed));
#if KUI_NATIVE_ZERO_TAIL_STORE
    CHECK(io.writes==1u && io.renames==1u && stored_count()==1u);
    CHECK(!strcmp(io.gmcache[0],path));
#if NATIVE_REPEAT_PD107
    CHECK(io.gmcache_stats==17u);
#endif
#if KUI_NATIVE_GMCACHE_LIST
    CHECK(io.gmcache_skipped==io.gmcache_stats);
#endif
#else
    CHECK(!io.writes && !stored_count());
#if NATIVE_REPEAT_PD107
    CHECK(io.gmcache_stats==12u);
#endif
    native_repeat_publish(&expected,logger,cancelled);
#endif
    int at=node_find(path);
    CHECK(at>=0 && disk[at].size==sizeof(expected) && !memcmp(disk[at].data,&expected,sizeof(expected)));
    CHECK(zero_tail_launch(boot,sizeof(boot),false,true)==NATIVE_CACHE_READY);
    CHECK(!memcmp(seed,module+RULE_SEED_AT,sizeof(seed)) && !io.writes && !io.renames);
    CHECK(logged("Native reader: reviewed zero tail; executable 768 of 1024 bytes"));
    CHECK(logged("Native reader: reviewed start-up pool"));
#if KUI_NATIVE_ZERO_TAIL_STORE
    CHECK(io.gmcache_stats==1u && !strcmp(io.gmcache[0],path) && io.replays==1u);
    CHECK(!io.extent_calls && !io.zero_tail_lookups && !io.builds);
    /* Whole and unlisted prefix records have valid seals and replayable
     * bytes. Neither authorizes the stored cut. A wrong key is unowned. */
    enum {WHOLE,UNLISTED,BAD_SEAL,BAD_KEY};
    for(unsigned fault=WHOLE;fault<=BAD_KEY;fault++) {
        struct native_repeat_record bad=expected;
        if(fault==WHOLE || fault==UNLISTED)
            tail_record(&bad,boot,sizeof(boot),fault==WHOLE?sizeof(boot):ZERO_TAIL_PREFIX+32u);
        if(fault==BAD_SEAL)bad.seal[0]^=1u;
        if(fault==BAD_KEY) {bad.key[0]^=1u;native_repeat_seal(&bad,bad.seal);}
        at=node_find(path);CHECK(at>=0);memcpy(disk[at].data,&bad,sizeof(bad));
        CHECK(zero_tail_launch(boot,sizeof(boot),false,true)==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && io.extent_calls==1u && io.zero_tail_lookups==1u);
        CHECK(!memcmp(seed,module+RULE_SEED_AT,sizeof(seed)) && stored_count()==1u);
        at=node_find(path);CHECK(at>=0);
        CHECK(!memcmp(disk[at].data,fault==BAD_KEY?&bad:&expected,sizeof(expected)));
        CHECK(io.renames==(fault!=BAD_KEY));
    }
    /* Same prefix but a changed suffix must miss the old name. */
    memcpy(disk[at].data,&expected,sizeof(expected));boot[sizeof(boot)-1u]=1u;
    CHECK(zero_tail_launch(boot,sizeof(boot),false,false)==NATIVE_CACHE_READY);
    CHECK(io.builds==1u && !io.replays && !io.writes && stored_count()==1u);
    tail_record(&expected,boot,sizeof(boot),ZERO_TAIL_PREFIX);
    char changed[120];native_repeat_path(changed,expected.key);
    CHECK(strcmp(changed,path) && io.gmcache_stats && !strcmp(io.gmcache[0],changed));
    puts("PASS S3: stored prefix, exact repeat seed, rejection and fallback, full-file key");
#else
    CHECK(!io.replays && io.builds==1u && io.gmcache_stats<=GMCACHE_NAMES);
    for(unsigned i=0;i<io.gmcache_stats;i++)CHECK(strcmp(io.gmcache[i],path));
    puts("PASS S3 disabled: the stored tail key is ignored and discovery runs again");
#endif
}
#endif
static void zero_tail_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*13u+5u);
    const uint32_t all=63u,bit=UINT32_C(0x04000000);
    const char *line="Native reader: reviewed zero tail; executable 768 of 1024 bytes";
    const char *today="Native reader: SDK not recognized; the stage would stop";
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_start_rows=true;test_kui_zero_tail_allowed=true;
    tail_clear();
    /* Bit 26, the withdraw value 1, Virtual VMU Off: READY over the prefix,
     * the new line before the proof's, nothing stored; a second launch
     * builds it again. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(zero_tail_launch(boot,sizeof(boot),false,false)==NATIVE_CACHE_READY);
    CHECK(io.zero_tail_lookups==1u && io.builds==1u && logged(line) && !logged(today));
    CHECK(logged("Native reader: data-word proof") &&
        strstr(log_text,line)<strstr(log_text,"Native reader: data-word proof"));
    CHECK(!stored_count());
    CHECK(zero_tail_launch(boot,sizeof(boot),false,false)==NATIVE_CACHE_READY);
    CHECK(io.builds==1u && !io.replays && logged(line) && !stored_count());
    /* Without bit 26: today's sentence, no lookup, nothing stored. */
    tail_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(zero_tail_launch(boot,sizeof(boot),false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.zero_tail_lookups && logged(today) && !logged(line) && !stored_count());
    /* The withdraw value 0: the same. */
    tail_clear();rule_module(boot,sizeof(boot),true,all|bit);
    test_kui_zero_tail_allowed=false;
    CHECK(zero_tail_launch(boot,sizeof(boot),false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.zero_tail_lookups && logged(today) && !logged(line) && !stored_count());
    test_kui_zero_tail_allowed=true;
    /* Virtual VMU On: refused, no lookup, no line. */
    tail_clear();rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(zero_tail_launch(boot,sizeof(boot),true,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.zero_tail_lookups && !logged(line) && !stored_count());
#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && NATIVE_REPEAT_HEAP_V201
    tail_store_tests();
#endif
    tail_clear();
    test_kui_exit_rule_bits=0u;
    puts("PASS the zero-tail rows in the launch check: bit 26 and the withdraw value 1 admit the prefix with the "
        "new line, no record without a listed start row; without bit 26, with the withdraw value 0 and with Virtual VMU On today's answer");
}
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
/* The call rows in K-UI's launch check (docs/cdda-f1-later-round-2-spec.md
 * 3.4): an authored program through the data-word proof, listed as a call
 * row by the test's seam. A record's key names the module, so a stored
 * record without bit 24 is one stored while the program was not listed. */
static void call_row_clear(void) {for(unsigned i=0;i<20u;i++)disk[i].exists=false;}
static enum native_cache_result call_row_launch(const uint8_t *boot,size_t bytes) {
    return proof_launch(boot,bytes,KUI_VMU_NATIVE_EXIT_FAMILY,false,0u);
}
static void call_row_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*29u+3u);
    const uint32_t all=63u,bit=KUI_NATIVE_HEAP_RESTART_CALL_BIT;
    const char *line="Native reader: second heap call";
    const char *refusal="Native reader: the game starts its heap again through a second call; this reader does not follow it";
    const char *proof="Native reader: data-word proof";
    CHECK(bit==UINT32_C(0x01000000));
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_heap_restart_call_allowed=true;
    test_call_row=true;call_row_clear();
    /* Listed, bit 24, the withdraw value 1: READY with the line after the
     * proof's, stored; read back, READY with the line again. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(call_row_launch(boot,sizeof(boot))==NATIVE_CACHE_READY);
    CHECK(io.builds==1u && logged(line) && !logged(refusal) && logged(proof) &&
        strstr(log_text,proof)<strstr(log_text,line));
    CHECK(stored_count()==1u && stored_at(boot,sizeof(boot),true));
    CHECK(call_row_launch(boot,sizeof(boot))==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(line) && !logged(refusal) && stored_count()==1u);
    /* Stored, the withdraw value 0: refused with the new line. */
    test_kui_heap_restart_call_allowed=false;
    CHECK(call_row_launch(boot,sizeof(boot))==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.builds && io.replays==1u && logged(refusal) && !logged(line) && stored_count()==1u);
    /* Fresh, the withdraw value 0: refused with the new line, nothing stored. */
    call_row_clear();
    CHECK(call_row_launch(boot,sizeof(boot))==NATIVE_CACHE_UNSUPPORTED);
    CHECK(io.builds==1u && logged(refusal) && !logged(line) && !stored_count());
    test_kui_heap_restart_call_allowed=true;
    /* Fresh, without bit 24: the same. */
    call_row_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(call_row_launch(boot,sizeof(boot))==NATIVE_CACHE_UNSUPPORTED);
    CHECK(io.builds==1u && logged(refusal) && !logged(line) && !stored_count());
    /* Stored without bit 24 (stored while not listed): read back and
     * refused with the new line. */
    test_call_row=false;
    CHECK(call_row_launch(boot,sizeof(boot))==NATIVE_CACHE_READY && stored_count()==1u);
    test_call_row=true;
    CHECK(call_row_launch(boot,sizeof(boot))==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.builds && io.replays==1u && logged(refusal) && !logged(line) && stored_count()==1u);
    /* Not listed: as before with and without bit 24 and with either
     * withdraw value: READY with the proof's line, neither new line,
     * stored. */
    test_call_row=false;
    for(unsigned c=0u;c<4u;c++) {
        call_row_clear();rule_module(boot,sizeof(boot),true,(c&1u)?all|bit:all);
        test_kui_heap_restart_call_allowed=(c&2u)!=0u;
        CHECK(call_row_launch(boot,sizeof(boot))==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && logged(proof) && !logged(line) && !logged(refusal) && stored_count()==1u);
        CHECK(call_row_launch(boot,sizeof(boot))==NATIVE_CACHE_READY);
        CHECK(!io.builds && io.replays==1u && !logged(line) && !logged(refusal));
    }
    call_row_clear();
    test_kui_heap_restart_call_allowed=true;test_kui_exit_rule_bits=0u;
    puts("PASS the call rows in the launch check: bit 24 and the withdraw value 1 admit a listed record with the "
        "new line, fresh and stored; without bit 24 or with the withdraw value 0 the new refusal, fresh and stored; "
        "an unlisted record as before");
}
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
static void form2_clear(void) {for(unsigned i=0;i<20u;i++)disk[i].exists=false;}
static enum native_cache_result form2_launch(const uint8_t *boot,size_t bytes,unsigned form,bool dual) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;
    io.proof_family=KUI_VMU_NATIVE_EXIT_FAMILY;io.form2=form;
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,dual,map.reader,false,
        &package,"/Games/Form2",false,logger,cancelled,&proof,&standalone,&pending);
    if(result==NATIVE_CACHE_READY) {
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
        CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin));
        /* The real replay proves the second form again on the authored
         * image; a first-form record has no first-form head to prove. */
        if(form!=FORM2_FIRST) {
            CHECK(kui_vmu_native_resolution_cache_replay(boot,bytes,load,wire,1024u,pin,&out));
            CHECK(out.driver.family==(form==FORM2_FAMILY2?KUI_VMU_NATIVE_FAMILY_EARLY_V1:KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1));
        }
    } else CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    return result;
}
static void form2_tests(void) {
    static uint8_t boot[F2_BYTES];f2_image(boot,NULL);
    const uint32_t all=63u,bit=KUI_NATIVE_EARLY_P2_FORM2_BIT;
    const char *line="Native reader: controller start-up, second form";
    const char *proof="Native reader: data-word proof";
    CHECK(bit==UINT32_C(0x00800000));
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_early_p2_form2_allowed=true;
    form2_clear();
    /* Bit 23, the withdraw value 1, the combined reader: READY with the
     * line after the proof's, stored; read back (the real replay proves the
     * form again), READY with the line again. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(form2_launch(boot,sizeof(boot),FORM2_SECOND,true)==NATIVE_CACHE_READY);
    CHECK(io.builds==1u && logged(line) && logged(proof) && strstr(log_text,proof)<strstr(log_text,line));
    CHECK(stored_count()==1u && stored_at(boot,sizeof(boot),true));
    CHECK(form2_launch(boot,sizeof(boot),FORM2_SECOND,true)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(line) && stored_count()==1u);
    /* Stored, the withdraw value 0: READER_TOO_OLD, no line. */
    test_kui_early_p2_form2_allowed=false;
    CHECK(form2_launch(boot,sizeof(boot),FORM2_SECOND,true)==NATIVE_CACHE_READER_TOO_OLD);
    CHECK(!io.builds && io.replays==1u && !logged(line) && stored_count()==1u);
    /* Fresh, the withdraw value 0: the same, nothing stored. */
    form2_clear();
    CHECK(form2_launch(boot,sizeof(boot),FORM2_SECOND,true)==NATIVE_CACHE_READER_TOO_OLD);
    CHECK(io.builds==1u && !logged(line) && !stored_count());
    test_kui_early_p2_form2_allowed=true;
    /* Fresh, without bit 23 (round 2's word): the same. */
    form2_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(form2_launch(boot,sizeof(boot),FORM2_SECOND,true)==NATIVE_CACHE_READER_TOO_OLD);
    CHECK(io.builds==1u && !logged(line) && !stored_count());
    /* Not the combined reader, with bit 23: not READY, no line. */
    form2_clear();rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(form2_launch(boot,sizeof(boot),FORM2_SECOND,false)!=NATIVE_CACHE_READY);
    CHECK(!logged(line) && !stored_count());
    /* A first-form family 3 record and a family 2 record: READY as before
     * with and without bit 23 and with either withdraw value, no line. */
    for(unsigned form=FORM2_FIRST;form<=FORM2_FAMILY2;form++) for(unsigned c=0u;c<4u;c++) {
        form2_clear();rule_module(boot,sizeof(boot),true,(c&1u)?all|bit:all);
        test_kui_early_p2_form2_allowed=(c&2u)!=0u;
        CHECK(form2_launch(boot,sizeof(boot),form,true)==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && logged(proof) && !logged(line));
    }
    form2_clear();
    test_kui_early_p2_form2_allowed=true;test_kui_exit_rule_bits=0u;
    puts("PASS the second start-up form in the launch check: bit 23, the withdraw value 1 and the combined reader "
        "admit it with the new line, fresh and stored; without bit 23, with the withdraw value 0 or another module "
        "refused; first-form and family 2 records as before");
}
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
/* The late programs in K-UI's launch check (docs/cdda-f1-later-round-3-spec.md
 * 3.3): an authored program through the data-word proof, listed in the late
 * table by the test's seam. A record's key names the module, so a stored
 * record without bit 25 is one stored while the program was not listed. */
static void late_clear(void) {for(unsigned i=0;i<20u;i++)disk[i].exists=false;}
static bool late_standalone;
static enum native_cache_result late_launch(const uint8_t *boot,size_t bytes,bool dual) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;
    io.proof_family=KUI_VMU_NATIVE_EXIT_FAMILY;
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;late_standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,dual,map.reader,false,
        &package,"/Games/Late",false,logger,cancelled,&proof,&late_standalone,&pending);
    if(result!=NATIVE_CACHE_READY)CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    return result;
}
static void late_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*31u+7u);
    const uint32_t all=63u,bit=KUI_NATIVE_LATE_ROUTE_BIT;
    const char *line="Native reader: late serial route";
    const char *refusal="Native reader: the game sets its interrupt table up after its start; this reader binds its serial route at the start only";
    const char *proof="Native reader: data-word proof";
    CHECK(bit==UINT32_C(0x02000000));
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_late_route_allowed=true;
    test_late_row=true;late_clear();
    /* Listed, bit 25, the withdraw value 1, the combined reader: READY with
     * the line after the proof's, stored; read back, READY with the line
     * again. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(late_launch(boot,sizeof(boot),true)==NATIVE_CACHE_READY);
    CHECK(io.builds==1u && logged(line) && !logged(refusal) && logged(proof) &&
        strstr(log_text,proof)<strstr(log_text,line));
    CHECK(stored_count()==1u && stored_at(boot,sizeof(boot),true));
    CHECK(late_launch(boot,sizeof(boot),true)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(line) && !logged(refusal) && stored_count()==1u);
    /* Stored, the withdraw value 0: refused with the new line and the CD
     * music sentence. */
    test_kui_late_route_allowed=false;
    CHECK(late_launch(boot,sizeof(boot),true)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.builds && io.replays==1u && logged(refusal) && !logged(line) && stored_count()==1u);
    CHECK(native_cache_cdda_refusal(NATIVE_CACHE_UNSUPPORTED,late_standalone,true)!=NULL);
    /* Fresh, the withdraw value 0: the same, nothing stored. */
    late_clear();
    CHECK(late_launch(boot,sizeof(boot),true)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(io.builds==1u && logged(refusal) && !logged(line) && !stored_count());
    test_kui_late_route_allowed=true;
    /* Fresh, without bit 25 (round 1b's word): the same. */
    late_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(late_launch(boot,sizeof(boot),true)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(io.builds==1u && logged(refusal) && !logged(line) && !stored_count());
    /* Stored without bit 25 (stored while not listed): read back and
     * refused with the new line. */
    test_late_row=false;
    CHECK(late_launch(boot,sizeof(boot),true)==NATIVE_CACHE_READY && stored_count()==1u);
    test_late_row=true;
    CHECK(late_launch(boot,sizeof(boot),true)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.builds && io.replays==1u && logged(refusal) && !logged(line) && stored_count()==1u);
    /* Not the combined reader, listed, with bit 25: the check is not asked,
     * and the answer is the unlisted one. */
    for(unsigned listed=0u;listed<2u;listed++) {
        late_clear();rule_module(boot,sizeof(boot),true,all|bit);test_late_row=listed!=0u;
        const enum native_cache_result answer=late_launch(boot,sizeof(boot),false);
        static enum native_cache_result unlisted;
        if(!listed)unlisted=answer;else CHECK(answer==unlisted);
        CHECK(!logged(line) && !logged(refusal));
    }
    /* Not listed: as before with and without bit 25 and with either
     * withdraw value: READY with the proof's line, neither new line,
     * stored. */
    test_late_row=false;
    for(unsigned c=0u;c<4u;c++) {
        late_clear();rule_module(boot,sizeof(boot),true,(c&1u)?all|bit:all);
        test_kui_late_route_allowed=(c&2u)!=0u;
        CHECK(late_launch(boot,sizeof(boot),true)==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && logged(proof) && !logged(line) && !logged(refusal) && stored_count()==1u);
        CHECK(late_launch(boot,sizeof(boot),true)==NATIVE_CACHE_READY);
        CHECK(!io.builds && io.replays==1u && !logged(line) && !logged(refusal));
    }
    late_clear();
    test_kui_late_route_allowed=true;test_kui_exit_rule_bits=0u;
    puts("PASS the late programs in the launch check: bit 25, the withdraw value 1 and the combined reader admit a "
        "listed record with the new line, fresh and stored; without bit 25 or with the withdraw value 0 the new "
        "refusal and the CD music sentence, fresh and stored; another module and an unlisted record as before");
}
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
/* The DIRECT32 restart rows in K-UI's launch check
 * (docs/cdda-f1-later-round-2b-spec.md 3.6): an authored program through the
 * data-word proof, listed as a DIRECT32 restart row by the test's seam. A
 * record's key names the module, so a stored record without bit 22 is one
 * stored while the program was not listed. */
static void direct_clear(void) {for(unsigned i=0;i<20u;i++)disk[i].exists=false;}
static enum native_cache_result direct_launch(const uint8_t *boot,size_t bytes,bool dual) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;
    io.proof_family=KUI_VMU_NATIVE_EXIT_FAMILY;
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,dual,map.reader,false,
        &package,"/Games/Direct",false,logger,cancelled,&proof,&standalone,&pending);
    if(result!=NATIVE_CACHE_READY)CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    return result;
}
static void direct_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*37u+11u);
    const uint32_t all=63u,bit=KUI_NATIVE_HEAP_RESTART_DIRECT_BIT;
    const char *line="Native reader: second heap start, DIRECT32";
    const char *refusal="Native reader: the game starts its DIRECT32 heap again; this reader does not follow it";
    const char *proof="Native reader: data-word proof";
    CHECK(bit==UINT32_C(0x00400000));
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_heap_restart_direct_allowed=true;
    test_direct_row=true;direct_clear();
    /* Listed, bit 22, the withdraw value 1, the combined reader: READY with
     * the line after the proof's, stored; read back, READY with the line
     * again. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(direct_launch(boot,sizeof(boot),true)==NATIVE_CACHE_READY);
    CHECK(io.builds==1u && logged(line) && !logged(refusal) && logged(proof) &&
        strstr(log_text,proof)<strstr(log_text,line));
    CHECK(stored_count()==1u && stored_at(boot,sizeof(boot),true));
    CHECK(direct_launch(boot,sizeof(boot),true)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(line) && !logged(refusal) && stored_count()==1u);
    /* Stored, the withdraw value 0: refused with the new line. */
    test_kui_heap_restart_direct_allowed=false;
    CHECK(direct_launch(boot,sizeof(boot),true)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.builds && io.replays==1u && logged(refusal) && !logged(line) && stored_count()==1u);
    /* Fresh, the withdraw value 0: the same, nothing stored. */
    direct_clear();
    CHECK(direct_launch(boot,sizeof(boot),true)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(io.builds==1u && logged(refusal) && !logged(line) && !stored_count());
    test_kui_heap_restart_direct_allowed=true;
    /* Fresh, without bit 22 (A1's word): the same. */
    direct_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(direct_launch(boot,sizeof(boot),true)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(io.builds==1u && logged(refusal) && !logged(line) && !stored_count());
    /* Stored without bit 22 (stored while not listed): read back and
     * refused with the new line. */
    test_direct_row=false;
    CHECK(direct_launch(boot,sizeof(boot),true)==NATIVE_CACHE_READY && stored_count()==1u);
    test_direct_row=true;
    CHECK(direct_launch(boot,sizeof(boot),true)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.builds && io.replays==1u && logged(refusal) && !logged(line) && stored_count()==1u);
    /* Not the combined reader, listed, with bit 22: the check is not asked,
     * and the answer is the unlisted one. */
    for(unsigned listed=0u;listed<2u;listed++) {
        direct_clear();rule_module(boot,sizeof(boot),true,all|bit);test_direct_row=listed!=0u;
        const enum native_cache_result answer=direct_launch(boot,sizeof(boot),false);
        static enum native_cache_result unlisted;
        if(!listed)unlisted=answer;else CHECK(answer==unlisted);
        CHECK(!logged(line) && !logged(refusal));
    }
    /* Not listed: as before with and without bit 22 and with either
     * withdraw value: READY with the proof's line, neither new line,
     * stored. */
    test_direct_row=false;
    for(unsigned c=0u;c<4u;c++) {
        direct_clear();rule_module(boot,sizeof(boot),true,(c&1u)?all|bit:all);
        test_kui_heap_restart_direct_allowed=(c&2u)!=0u;
        CHECK(direct_launch(boot,sizeof(boot),true)==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && logged(proof) && !logged(line) && !logged(refusal) && stored_count()==1u);
        CHECK(direct_launch(boot,sizeof(boot),true)==NATIVE_CACHE_READY);
        CHECK(!io.builds && io.replays==1u && !logged(line) && !logged(refusal));
    }
    direct_clear();
    test_kui_heap_restart_direct_allowed=true;test_kui_exit_rule_bits=0u;
    puts("PASS the DIRECT32 restart rows in the launch check: bit 22, the withdraw value 1 and the combined reader "
        "admit a listed record with the new line, fresh and stored; without bit 22 or with the withdraw value 0 the "
        "new refusal, fresh and stored; another module and an unlisted record as before");
}
#endif
#if KUI_NATIVE_LAYOUT_RULES
/* The layout rules in K-UI's launch check (docs/cdda-groups-c-d-study.md,
 * Round D-1, "Where the rules run"). */
static enum native_cache_result layout_launch(const uint8_t *boot,size_t bytes,uint32_t rule,bool vmu_on,
    uint32_t pool_bytes) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;io.layout_rule=rule;
    if(pool_bytes) {io.forced_pool=UINT32_C(0x8cdb0000);io.forced_pool_bytes=pool_bytes;}
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Layout",vmu_on,logger,cancelled,&proof,&standalone,&pending);
    CHECK(io.reads==1u && proof.complete && io.opens==io.closed && !standalone);
    if(result==NATIVE_CACHE_READY) {
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
        CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin));
        size_t program_bytes;CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
        CHECK(kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out));
    } else CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    CHECK(!cache_tree_touched() && (vmu_on || !io.vmu_path_lookups));
    return result;
}
static void layout_rule_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*29u+3u);
    const uint32_t all=63u;
    /* Round 3 (docs/cdda-groups-b-d-after-e1-study.md, commits 8 and 9): D3
     * and D4 as well, for a module that publishes bit 30. */
    const uint32_t rules[]={KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D1,KUI_VMU_NATIVE_LAYOUT_RULE_D3,
        KUI_VMU_NATIVE_LAYOUT_RULE_D4
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
        /* Group E round 1 (docs/cdda-group-e-round-1-spec.md 3.4): D9, for
         * every reader, under its own key. */
        ,KUI_VMU_NATIVE_LAYOUT_RULE_D9
#endif
        };
    static const char *const lines[]={"","Native reader: layout rule D2","Native reader: layout rule D1",
        "Native reader: layout rule D3","Native reader: layout rule D4","Native reader: layout rule D9"};
    for(unsigned r=0;r<sizeof(rules)/sizeof(rules[0]);r++) {
        const uint32_t rule=rules[r];
        const bool d3=rule==KUI_VMU_NATIVE_LAYOUT_RULE_D3 || rule==KUI_VMU_NATIVE_LAYOUT_RULE_D4;
        const uint32_t module_bits=all|(d3?(uint32_t)KUI_NATIVE_LAYOUT_UNALIGNED_BIT:0u);
        const char *line=lines[rule];
        test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;
        for(unsigned i=0;i<20u;i++)disk[i].exists=false;
        /* A module without the exit-rule record: no rule passes, refused. */
        rule_module(boot,sizeof(boot),false,all);
        CHECK(layout_launch(boot,sizeof(boot),rule,false,0u)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(!io.layout_seen && !io.unaligned_seen && !logged(line));
        if(d3) {
            /* The record without bit 30: D2 and D1 asked for, never D3;
             * refused. And with bit 30 but K-UI's D3 value 0: the same. */
            rule_module(boot,sizeof(boot),true,all);
            CHECK(layout_launch(boot,sizeof(boot),rule,false,0u)==NATIVE_CACHE_UNSUPPORTED);
            CHECK(io.layout_seen && !io.unaligned_seen && !logged(line) && !stored_count());
            test_kui_layout_unaligned_allowed=false;
            rule_module(boot,sizeof(boot),true,module_bits);
            CHECK(layout_launch(boot,sizeof(boot),rule,false,0u)==NATIVE_CACHE_UNSUPPORTED);
            CHECK(io.layout_seen && !io.unaligned_seen && !logged(line) && !stored_count());
            test_kui_layout_unaligned_allowed=true;
        }
        /* The record, K-UI's switch, Virtual VMU Off: READY, the line, and
         * the repeat record under the rule's own key only. */
        rule_module(boot,sizeof(boot),true,module_bits);
        CHECK(layout_launch(boot,sizeof(boot),rule,false,0u)==NATIVE_CACHE_READY);
        CHECK(io.layout_seen && io.unaligned_seen==d3 && logged(line) && !logged("Native reader: data-word proof"));
        CHECK(stored_count()==1u && stored_rule_at(boot,sizeof(boot),true,rule) &&
            !stored_at(boot,sizeof(boot),true) && !stored_at(boot,sizeof(boot),false));
        /* No other rule's key and no plain or proof key names that file. So
         * D9's record, under "layout rule D9 1", is under none of the keys a
         * K-UI without KUI_NATIVE_ENTRY_ROOT asks (its lists are D2, D1, D3
         * and D4): that K-UI reads none. */
        for(uint32_t other=1u;other<=LAST_LAYOUT_RULE;other++)
            CHECK(other==rule || !stored_rule_at(boot,sizeof(boot),true,other));
        /* Read back under that key, replayed and admitted, with the line. */
        CHECK(layout_launch(boot,sizeof(boot),rule,false,0u)==NATIVE_CACHE_READY);
        CHECK(!io.builds && io.replays==1u && logged(line));
        if(d3) {
            /* K-UI's D3 value 0: the stored record is never read, D3's pass
             * is not asked for, and the program is refused. */
            test_kui_layout_unaligned_allowed=false;
            CHECK(layout_launch(boot,sizeof(boot),rule,false,0u)==NATIVE_CACHE_UNSUPPORTED);
            CHECK(!io.replays && io.layout_seen && !io.unaligned_seen && !logged(line));
            test_kui_layout_unaligned_allowed=true;
        }
        /* K-UI's proof switch off: the stored record is never read, the
         * rule passes are not asked for, and the program is refused. */
        test_kui_data_word_proof=false;
        CHECK(layout_launch(boot,sizeof(boot),rule,false,0u)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(!io.replays && !io.layout_seen && io.builds==1u && !logged(line));
        test_kui_data_word_proof=true;
        /* K-UI's rule bits all dropped: no rule passes either. */
        test_kui_exit_rule_bits=0u;
        CHECK(layout_launch(boot,sizeof(boot),rule,false,0u)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(!io.replays && !io.layout_seen && !logged(line));
        test_kui_exit_rule_bits=all;
        /* Virtual VMU On: no rule passes, nothing written under
         * KUI/VMU/native-cache. */
        rule_module(boot,sizeof(boot),true,module_bits);
        CHECK(layout_launch(boot,sizeof(boot),rule,true,0u)==NATIVE_CACHE_UNSUPPORTED);
        CHECK(!io.layout_seen && !io.unaligned_seen && !logged(line));
        /* The pool rule refuses after the rule's line. */
        rule_module(boot,sizeof(boot),true,module_bits);
        CHECK(layout_launch(boot,sizeof(boot),rule,false,0x80000u)==NATIVE_CACHE_POOL_SMALL);
        CHECK(logged(line) && strstr(log_text,line)<strstr(log_text,"cannot spare the"));
    }
    /* The admission of a record whose uniform raw buffers are not both
     * 4-aligned, fresh or stored: only a combined reader with bit 30, and
     * only with K-UI's D3 value 1. The same record 4-aligned is not D3's. */
    {
        struct kui_vmu_native_resolution r;mock(boot,sizeof(boot),&r);
        struct kui_vmu_native_layout *l=&r.layout;
        l->rx_layout=KUI_VMU_NATIVE_RX_UNIFORM48;l->inputs=1u;
        const uint32_t raws[][2]={{0x8c0f0a07u,0x8c0fca27u},{0x8c0f0a05u,0x8c0fca20u},{0x8c0f0a00u,0x8c0fca22u}};
        struct kui_vmu_native_resolution a=r;
        a.layout.input_values[0]=0x8c0f0a00u;a.layout.indices[0]=0x8c0fca20u;
        for(unsigned i=0;i<3u;i++) {
            l->input_values[0]=raws[i][0];l->indices[0]=raws[i][1];
            for(unsigned m=0;m<3u;m++) for(unsigned dual=0;dual<2u;dual++) for(unsigned allowed=0;allowed<2u;allowed++) {
                rule_module(boot,sizeof(boot),m!=0u,all|(m==2u?(uint32_t)KUI_NATIVE_LAYOUT_UNALIGNED_BIT:0u));
                test_kui_layout_unaligned_allowed=allowed!=0u;
                /* The aligned record answers as before whatever the bit;
                 * the unaligned one the same, and only where D3 is allowed. */
                const bool before=kui_native_reader_admits_sdk_proof(module,sizeof(module),dual!=0u,&a);
                CHECK(kui_native_reader_admits_sdk_proof(module,sizeof(module),dual!=0u,&r)==
                    (before && m==2u && dual && allowed));
                if(m==2u && dual)CHECK(before);
            }
            test_kui_layout_unaligned_allowed=true;
        }
    }
    test_kui_exit_rule_bits=0u;
    puts("PASS layout rules in the launch check: module record, K-UI's switch and bits, Virtual VMU Off only, "
        "the rule's own repeat key fresh and stored, the line before the pool rule; D3 and D4 only with bit 30 and "
        "K-UI's value, unaligned records admitted only there");
}
#endif
#if NATIVE_REPEAT_HEAP_V201
/* syMalloc2.01 in K-UI's launch check (docs/cdda-e1-allocator-spec.md 3.2
 * and check 6). The reader publishes bit 31 beside its exit-rule bits. */
static enum native_cache_result allocator_launch(const uint8_t *boot,size_t bytes,bool vmu_on,
    uint32_t pool_bytes,bool with_proof,uint32_t rule) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;
    io.allocator=true;io.allocator_proof=with_proof;io.layout_rule=rule;
    if(pool_bytes) {io.forced_pool=UINT32_C(0x8cdb0000);io.forced_pool_bytes=pool_bytes;}
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Allocator",vmu_on,logger,cancelled,&proof,&standalone,&pending);
    CHECK(io.reads==1u && proof.complete && io.opens==io.closed);
    if(result==NATIVE_CACHE_READY) {
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
        CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin));
        size_t program_bytes;CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
        /* What the reader's stage does with the seed: a replay of the
         * family-5 record, layout 3. */
        CHECK(kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out));
        CHECK(out.heap.family==KUI_VMU_NATIVE_HEAP_V201 && out.heap.layout==KUI_VMU_NATIVE_HEAP_LAYOUT_V201);
    } else if(result!=NATIVE_CACHE_READER_TOO_OLD) CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    CHECK(!cache_tree_touched() && (vmu_on || !io.vmu_path_lookups));
    return result;
}
static void allocator_clear(void) {for(unsigned i=0;i<20u;i++)disk[i].exists=false;}
/* Moves the stored record at one key to another key, sealed again: a
 * record a K-UI never writes there, planted for the test. */
static void allocator_plant(const uint8_t *boot,size_t bytes,bool from_proof,bool to_heap) {
    uint8_t hash[32],from[32],to[32];char path[120];digest(boot,bytes,hash);
    native_repeat_key(from,hash,&map,&package,true,from_proof,false,0u,true);
    native_repeat_key(to,hash,&map,&package,true,false,false,0u,to_heap);
    native_repeat_path(path,from);int at=node_find(path);CHECK(at>=0);
    struct native_repeat_record record;CHECK(disk[at].size==sizeof(record));
    memcpy(&record,disk[at].data,sizeof(record));disk[at].exists=false;
    memcpy(record.key,to,sizeof(to));native_repeat_seal(&record,record.seal);
    native_repeat_path(path,to);unsigned n=node_add(path,false);
    memcpy(disk[n].data,&record,sizeof(record));disk[n].size=sizeof(record);
}
static void allocator_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*13u+5u);
    const uint32_t all=63u,bit=UINT32_C(0x80000000);const char *line="Native reader: allocator syMalloc 2.01";
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_heap_v201_allowed=true;
    allocator_clear();
    /* No record: today's text, nothing asked. */
    rule_module(boot,sizeof(boot),false,all|bit);
    CHECK(allocator_launch(boot,sizeof(boot),false,0u,false,0u)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.allocator_seen && !logged(line) && logged("Native reader: SDK not recognized; the stage would stop"));
    /* A reader that publishes 0x3F only: not asked. */
    rule_module(boot,sizeof(boot),true,all);
    CHECK(allocator_launch(boot,sizeof(boot),false,0u,false,0u)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.allocator_seen && !logged(line));
    /* Bit 31 with Virtual VMU On: not asked, nothing under KUI/VMU/native-cache. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(allocator_launch(boot,sizeof(boot),true,0u,false,0u)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.allocator_seen && !logged(line));
    /* Bit 31, Virtual VMU Off: READY, the line, stored under the 2.01 key
     * only, then read back, replayed and admitted with the line again. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(allocator_launch(boot,sizeof(boot),false,0u,false,0u)==NATIVE_CACHE_READY);
    CHECK(io.allocator_seen && logged(line) && !logged("Native reader: data-word proof"));
    CHECK(stored_count()==1u && stored_key_at(boot,sizeof(boot),false,0u,true) &&
        !stored_key_at(boot,sizeof(boot),true,0u,true) && !stored_at(boot,sizeof(boot),false) &&
        !stored_at(boot,sizeof(boot),true));
    CHECK(allocator_launch(boot,sizeof(boot),false,0u,false,0u)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(line));
    /* Withdraw value 0: the stored record is not read, no 2.01 scan, and
     * the program is refused as today. */
    test_kui_heap_v201_allowed=false;
    CHECK(allocator_launch(boot,sizeof(boot),false,0u,false,0u)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.replays && !io.allocator_seen && io.builds==1u && !logged(line));
    /* A family-5 record planted under the plain key: read, and refused at
     * admission, READER_TOO_OLD. */
    allocator_plant(boot,sizeof(boot),false,false);
    CHECK(allocator_launch(boot,sizeof(boot),false,0u,false,0u)==NATIVE_CACHE_READER_TOO_OLD);
    CHECK(io.replays==1u && !io.builds && !logged(line));
    test_kui_heap_v201_allowed=true;
    allocator_clear();
    /* The pool rule refuses after the line (Jeremy McGrath). */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(allocator_launch(boot,sizeof(boot),false,0x80000u,false,0u)==NATIVE_CACHE_POOL_SMALL);
    CHECK(logged(line) && strstr(log_text,line)<strstr(log_text,"cannot spare the") && !stored_count());
    /* With the data-word proof beside it: READY, stored under the 2.01 key
     * with the proof's text, read back. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(allocator_launch(boot,sizeof(boot),false,0u,true,0u)==NATIVE_CACHE_READY);
    CHECK(io.allocator_seen && io.proof_seen && logged(line) && logged("Native reader: data-word proof"));
    CHECK(stored_count()==1u && stored_key_at(boot,sizeof(boot),true,0u,true));
    CHECK(allocator_launch(boot,sizeof(boot),false,0u,true,0u)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(line));
    /* Not read with K-UI's proof switch off, or with its rule bits dropped:
     * today's result each time. */
    test_kui_data_word_proof=false;
    CHECK(allocator_launch(boot,sizeof(boot),false,0u,true,0u)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.replays && !io.proof_seen && !logged(line));
    test_kui_data_word_proof=true;
    test_kui_exit_rule_bits=0u;
    CHECK(allocator_launch(boot,sizeof(boot),false,0u,true,0u)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.replays && !logged(line));
    test_kui_exit_rule_bits=all;
    /* A 2.01 record whose layout came from a rule: READY, and nothing
     * stored. */
    for(unsigned r=0;r<2u;r++) {
        const uint32_t rule=r?KUI_VMU_NATIVE_LAYOUT_RULE_D1:KUI_VMU_NATIVE_LAYOUT_RULE_D2;
        allocator_clear();rule_module(boot,sizeof(boot),true,all|bit);
        CHECK(allocator_launch(boot,sizeof(boot),false,0u,false,rule)==NATIVE_CACHE_READY);
        CHECK(logged(line) && logged(rule==KUI_VMU_NATIVE_LAYOUT_RULE_D2?"Native reader: layout rule D2":
            "Native reader: layout rule D1") && !stored_count());
    }
    allocator_clear();
    test_kui_exit_rule_bits=0u;
    puts("PASS syMalloc 2.01 in the launch check: bit 31, the withdraw value, Virtual VMU Off only, "
        "its own repeat keys fresh and stored, READER_TOO_OLD under the plain key, the line before the pool rule, "
        "the proof's switch and bits, no record stored for a rule's layout");
}
#endif
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS
/* E2 in K-UI's launch check: a family 19 or 20 record whose clear begins
 * inside the image is admitted and never stored, so each launch builds it
 * again; one whose clear begins at the image's end (Kao's form) is stored
 * and read back as today. */
static void crt_zero_bss_tests(void) {
    uint8_t boot[1024];
    const uint32_t all=KUI_VMU_NATIVE_EXIT_RULE_BIT(KUI_VMU_NATIVE_EXIT_RULE_LAST+1u)-1u;
    test_kui_exit_rule_bits=all;
    for(uint32_t family=KUI_VMU_NATIVE_EXIT_PAIR_RESTART;family<=KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART;family++) {
        char line[80];snprintf(line,sizeof(line),"Native reader: exit rule family %u",(unsigned)family);
        for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*19u+3u);
        /* Kao's form: stored, then read back. */
        crt_begin(boot,sizeof(boot),family,load+(uint32_t)sizeof(boot));
        for(unsigned i=0;i<20u;i++)disk[i].exists=false;
        rule_module(boot,sizeof(boot),true,all);
        CHECK(rule_launch(boot,sizeof(boot),family,false,0u,true)==NATIVE_CACHE_READY);
        CHECK(io.rule_builds==1u && logged(line) && stored_count()==1u);
        CHECK(rule_launch(boot,sizeof(boot),family,false,0u,true)==NATIVE_CACHE_READY);
        CHECK(!io.rule_builds && io.replays==1u && logged(line));
        /* E2's form, in each alias of the begin: READY with the line, nothing
         * stored, built again on the next launch. */
        for(unsigned a=0;a<3u;a++) {
            static const uint32_t areas[]={0u,UINT32_C(0x80000000),UINT32_C(0xa0000000)};
            crt_begin(boot,sizeof(boot),family,((load+0x3f0u)&UINT32_C(0x1fffffff))|areas[a]);
            for(unsigned i=0;i<20u;i++)disk[i].exists=false;
            rule_module(boot,sizeof(boot),true,all);
            for(unsigned launch=0;launch<2u;launch++) {
                CHECK(rule_launch(boot,sizeof(boot),family,false,0u,true)==NATIVE_CACHE_READY);
                CHECK(io.rule_builds==1u && !io.replays && logged(line) && !stored_count());
            }
        }
    }
    for(unsigned i=0;i<20u;i++)disk[i].exists=false;
    test_kui_exit_rule_bits=0u;
    puts("PASS exit widening E2 in the launch check: a family 19 or 20 record whose clear begins inside the image "
        "is admitted and never stored (built again on each launch); Kao's form, begin at the image's end, stored "
        "and read back as today");
}
#endif
#if KUI_NATIVE_LAYOUT_RULES && NATIVE_REPEAT_HEAP_V201 && \
    defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT
/* Layout rule D13 in K-UI's launch check (docs/cdda-looney-tunes-round-a-spec.md
 * 2.2): the record is admitted with its line and never stored, with or
 * without an allocator, so each launch builds it again; no key is added, and
 * a D9 or a D2 record is stored and read under its own key as before. */
/* The launch's own lookups: the names asked before a publication's
 * temporary file (a stored record's writes follow them). */
static unsigned launch_lookups(void) {
    unsigned n=0;
    while(n<io.gmcache_stats && n<GMCACHE_NAMES && !strstr(io.gmcache[n],".tmp"))++n;
    return n;
}
static bool same_lookups(char asked[GMCACHE_NAMES][120],unsigned count) {
    if(launch_lookups()!=count)return false;
    for(unsigned i=0;i<count;i++)if(strcmp(io.gmcache[i],asked[i]))return false;
    return true;
}
static void hook_entry_root_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*31u+9u);
    const uint32_t all=63u,bit=UINT32_C(0x80000000);const char *line="Native reader: layout rule D13";
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_heap_v201_allowed=true;
    /* The paths a fresh launch asks with D2's record, from a card whose
     * records were all removed (the folder left, as after any store); D9's
     * and D13's fresh launches below ask the same paths, so D13 adds no key. */
    char asked_d2[GMCACHE_NAMES][120];unsigned asked_d2_count;
    allocator_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(layout_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D2,false,0u)==NATIVE_CACHE_READY);
    allocator_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(layout_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D2,false,0u)==NATIVE_CACHE_READY);
    CHECK(io.builds==1u && !io.replays);
    asked_d2_count=launch_lookups();memcpy(asked_d2,io.gmcache,sizeof(asked_d2));
    CHECK(asked_d2_count>=3u && asked_d2_count<io.gmcache_stats);
    CHECK(stored_count()==1u && stored_rule_at(boot,sizeof(boot),true,KUI_VMU_NATIVE_LAYOUT_RULE_D2));
    /* D2's record is read back under its key, as before. */
    CHECK(layout_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D2,false,0u)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged("Native reader: layout rule D2"));
    /* D9's record: stored under D9's key and read back, as before. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(layout_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D9,false,0u)==NATIVE_CACHE_READY);
    CHECK(same_lookups(asked_d2,asked_d2_count));
    CHECK(stored_count()==1u && stored_rule_at(boot,sizeof(boot),true,KUI_VMU_NATIVE_LAYOUT_RULE_D9));
    CHECK(layout_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D9,false,0u)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged("Native reader: layout rule D9"));
    /* D13's record without an allocator: READY with its line, the same paths
     * asked, nothing stored; the next launch builds it again. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all);
    for(unsigned launch=0;launch<2u;launch++) {
        CHECK(layout_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D13,false,0u)==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && !io.replays && logged(line) && !stored_count());
        CHECK(same_lookups(asked_d2,asked_d2_count));
    }
    /* D13's record with syMalloc 2.01 (Looney Tunes Space Race's): READY with
     * both lines, nothing stored, built again. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit);
    for(unsigned launch=0;launch<2u;launch++) {
        CHECK(allocator_launch(boot,sizeof(boot),false,0u,false,KUI_VMU_NATIVE_LAYOUT_RULE_D13)==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && !io.replays && logged(line) && logged("Native reader: allocator syMalloc 2.01") &&
            !stored_count());
    }
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT
    /* D19's record (docs/cdda-speed-devils-online-study.md, 9.3), without an
     * allocator and with syMalloc 2.01 (Speed Devils Online's): READY with
     * its line, the same paths asked, nothing stored, built again. */
    for(unsigned heap=0;heap<2u;heap++) for(unsigned launch=0;launch<2u;launch++) {
        if(!launch) {allocator_clear();rule_module(boot,sizeof(boot),true,heap?all|bit:all);}
        CHECK((heap?allocator_launch(boot,sizeof(boot),false,0u,false,KUI_VMU_NATIVE_LAYOUT_RULE_D19):
            layout_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D19,false,0u))==NATIVE_CACHE_READY);
        CHECK(io.builds==1u && !io.replays && logged("Native reader: layout rule D19") && !stored_count());
        CHECK(logged("Native reader: allocator syMalloc 2.01")==(heap!=0u));
        CHECK(heap || same_lookups(asked_d2,asked_d2_count));
    }
#endif
    /* The pool rule refuses after D13's line. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(layout_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D13,false,0x80000u)==NATIVE_CACHE_POOL_SMALL);
    CHECK(logged(line) && strstr(log_text,line)<strstr(log_text,"cannot spare the") && !stored_count());
    allocator_clear();
    test_kui_exit_rule_bits=0u;
    puts("PASS layout rule D13 in the launch check: admitted with its line, never stored with or without "
        "syMalloc 2.01 (built again on each launch), no key added; D2's and D9's records stored and read as before");
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT
    puts("PASS layout rule D19 in the launch check: admitted with its line, never stored, no key added");
#endif
}
#endif
#if NATIVE_REPEAT_EARLY_SDK
/* pd 1.09 in K-UI's launch check (docs/cdda-early-sdk-spec.md 3.4). The
 * reader publishes bit 29 beside its exit-rule bits. */
static enum native_cache_result controller_launch(const uint8_t *boot,size_t bytes,bool vmu_on,
    uint32_t pool_bytes,bool with_proof) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;
    io.controller=true;io.controller_proof=with_proof;
    if(pool_bytes) {io.forced_pool=UINT32_C(0x8cdb0000);io.forced_pool_bytes=pool_bytes;}
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Controller",vmu_on,logger,cancelled,&proof,&standalone,&pending);
    CHECK(io.reads==1u && proof.complete && io.opens==io.closed);
    if(result==NATIVE_CACHE_READY) {
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
        CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin));
        size_t program_bytes;CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
        /* What the reader's stage does with the seed: a replay of the
         * family-4 record. */
        CHECK(kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out));
        CHECK(out.driver.family==KUI_VMU_NATIVE_FAMILY_PD109_V1);
    } else if(result!=NATIVE_CACHE_READER_TOO_OLD) CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    CHECK(!cache_tree_touched() && (vmu_on || !io.vmu_path_lookups));
    return result;
}
static bool controller_stored_at(const uint8_t *boot,size_t bytes,bool proof) {
    uint8_t hash[32],key[32];char path[120];digest(boot,bytes,hash);
    native_repeat_key_text(key,hash,&map,&package,true,proof,false,0u,false,true NATIVE_REPEAT_PD107_ARG(false));
    native_repeat_path(path,key);
    int at=node_find(path);return at>=0 && disk[at].exists;
}
/* Moves the stored pd 1.09 record to the plain key, sealed again: a record
 * a K-UI never writes there, planted for the test. */
static void controller_plant(const uint8_t *boot,size_t bytes) {
    uint8_t hash[32],from[32],to[32];char path[120];digest(boot,bytes,hash);
    native_repeat_key_text(from,hash,&map,&package,true,false,false,0u,false,true NATIVE_REPEAT_PD107_ARG(false));
    native_repeat_key(to,hash,&map,&package,true,false,false,0u,false);
    native_repeat_path(path,from);int at=node_find(path);CHECK(at>=0);
    struct native_repeat_record record;CHECK(disk[at].size==sizeof(record));
    memcpy(&record,disk[at].data,sizeof(record));disk[at].exists=false;
    memcpy(record.key,to,sizeof(to));native_repeat_seal(&record,record.seal);
    native_repeat_path(path,to);unsigned n=node_add(path,false);
    memcpy(disk[n].data,&record,sizeof(record));disk[n].size=sizeof(record);
}
static void controller_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*13u+5u);
    const uint32_t all=63u,bit=UINT32_C(0x20000000);const char *line="Native reader: controller pd 1.09";
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_heap_v201_allowed=true;
    test_kui_early_sdk_allowed=true;
    allocator_clear();
    /* A reader without bit 29 (bit 31 only beside the rules): no flag, today's text. */
    rule_module(boot,sizeof(boot),true,all|UINT32_C(0x80000000));
    CHECK(controller_launch(boot,sizeof(boot),false,0u,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.early_seen && !logged(line) && !stored_count());
    /* Bit 29 with Virtual VMU On: no flag, nothing under KUI/VMU/native-cache. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(controller_launch(boot,sizeof(boot),true,0u,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.early_seen && !logged(line) && !stored_count());
    /* Bit 29, Virtual VMU Off: READY, the line, stored under the pd 1.09
     * key only, then read back, replayed and admitted with the line again. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(controller_launch(boot,sizeof(boot),false,0u,false)==NATIVE_CACHE_READY);
    CHECK(io.early_seen && logged(line) && !logged("Native reader: data-word proof") &&
        !logged("Native reader: allocator syMalloc 2.01"));
    CHECK(stored_count()==1u && controller_stored_at(boot,sizeof(boot),false) &&
        !controller_stored_at(boot,sizeof(boot),true) && !stored_at(boot,sizeof(boot),false) &&
        !stored_at(boot,sizeof(boot),true) && !stored_key_at(boot,sizeof(boot),false,0u,true));
    CHECK(controller_launch(boot,sizeof(boot),false,0u,false)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(line));
    /* Withdraw value 0: the stored record is not read, no flag, and the
     * program is refused as today. */
    test_kui_early_sdk_allowed=false;
    CHECK(controller_launch(boot,sizeof(boot),false,0u,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.replays && !io.early_seen && io.builds==1u && !logged(line));
    /* A family-4 record planted under the plain key: read, and refused at
     * admission, READER_TOO_OLD. */
    controller_plant(boot,sizeof(boot));
    CHECK(controller_launch(boot,sizeof(boot),false,0u,false)==NATIVE_CACHE_READER_TOO_OLD);
    CHECK(io.replays==1u && !io.builds && !logged(line));
    test_kui_early_sdk_allowed=true;
    allocator_clear();
    /* The pool rule refuses after the line. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(controller_launch(boot,sizeof(boot),false,0x80000u,false)==NATIVE_CACHE_POOL_SMALL);
    CHECK(logged(line) && strstr(log_text,line)<strstr(log_text,"cannot spare the") && !stored_count());
    /* With the data-word proof beside it: READY, stored under the pd 1.09
     * key with the proof's text, read back. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(controller_launch(boot,sizeof(boot),false,0u,true)==NATIVE_CACHE_READY);
    CHECK(io.early_seen && io.proof_seen && logged(line) && logged("Native reader: data-word proof"));
    CHECK(stored_count()==1u && controller_stored_at(boot,sizeof(boot),true));
    CHECK(controller_launch(boot,sizeof(boot),false,0u,true)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(line));
    allocator_clear();
    test_kui_exit_rule_bits=0u;
    puts("PASS pd 1.09 in the launch check: bit 29, the withdraw value, Virtual VMU Off only, "
        "its own repeat keys fresh and stored, READER_TOO_OLD under the plain key, "
        "the line before the pool rule, the proof's text");
}
#endif
#if NATIVE_REPEAT_PD107
/* The next pd107_launch's record has the wrapper form's call. */
static bool pd107_wrapper_next;
/* pd 1.07 in K-UI's launch check (docs/cdda-early-sdk-pd107-spec.md 3.6,
 * 3.10). The reader publishes bit 28 beside its exit-rule bits. */
static enum native_cache_result pd107_launch(const uint8_t *boot,size_t bytes,bool vmu_on,
    uint32_t pool,uint32_t pool_bytes,bool with_proof,bool exit21) {
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;
    io.pd107=true;io.pd107_proof=with_proof;io.pd107_exit21=exit21;io.pd107_wrapper=pd107_wrapper_next;
    if(pool) {io.forced_pool=pool;io.forced_pool_bytes=pool_bytes;}
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;
    struct native_cache_source_proof proof={0};
    enum native_cache_result result=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/PenPen",vmu_on,logger,cancelled,&proof,&standalone,&pending);
    CHECK(io.reads==1u && proof.complete && io.opens==io.closed);
    if(result==NATIVE_CACHE_READY) {
        const uint8_t *wire=NULL,*pin=NULL;struct kui_vmu_native_resolution out;
        CHECK(kui_vmu_native_cache_seed_read(module+RULE_SEED_AT,KUI_VMU_NATIVE_CACHE_SEED_BYTES,&wire,&pin));
        size_t program_bytes;CHECK(kui_vmu_native_program_extent(boot,bytes,load,&program_bytes));
        /* What the reader's stage does with the seed: a replay of the
         * family-5 and family-7 record. */
        CHECK(kui_vmu_native_resolution_cache_replay(boot,program_bytes,load,wire,1024u,pin,&out));
        CHECK(out.driver.family==KUI_VMU_NATIVE_FAMILY_PD107_V1 && out.heap.family==KUI_VMU_NATIVE_HEAP_V101);
        CHECK(out.exits.family==(exit21?KUI_VMU_NATIVE_EXIT_PD107_PAIR:KUI_VMU_NATIVE_EXIT_FAMILY));
    } else if(result!=NATIVE_CACHE_READER_TOO_OLD) CHECK(!pending && !memcmp(before,module,sizeof(module)));
    CHECK(!io.writes && !io.renames);
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    CHECK(!cache_tree_touched() && (vmu_on || !io.vmu_path_lookups));
    return result;
}
static bool pd107_stored_at(const uint8_t *boot,size_t bytes,bool proof) {
    uint8_t hash[32],key[32];char path[120];digest(boot,bytes,hash);
    native_repeat_key_text(key,hash,&map,&package,true,proof,false,0u,false,false,true);native_repeat_path(path,key);
    int at=node_find(path);return at>=0 && disk[at].exists;
}
/* Moves the stored pd 1.07 record to the plain key, sealed again: a record
 * a K-UI never writes there, planted for the test. */
static void pd107_plant(const uint8_t *boot,size_t bytes) {
    uint8_t hash[32],from[32],to[32];char path[120];digest(boot,bytes,hash);
    native_repeat_key_text(from,hash,&map,&package,true,false,false,0u,false,false,true);
    native_repeat_key(to,hash,&map,&package,true,false,false,0u,false);
    native_repeat_path(path,from);int at=node_find(path);CHECK(at>=0);
    struct native_repeat_record record;CHECK(disk[at].size==sizeof(record));
    memcpy(&record,disk[at].data,sizeof(record));disk[at].exists=false;
    memcpy(record.key,to,sizeof(to));native_repeat_seal(&record,record.seal);
    native_repeat_path(path,to);unsigned n=node_add(path,false);
    memcpy(disk[n].data,&record,sizeof(record));disk[n].size=sizeof(record);
}
static void pd107_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*11u+3u);
    const uint32_t all=63u|0x1c0u|0x200u,bit=UINT32_C(0x10000000);const char *line="Native reader: controller pd 1.07";
    const char *past="Native reader: SDK pool 8C100020+15728640 ends past main RAM";
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_heap_v201_allowed=true;
    test_kui_early_sdk_allowed=true;test_kui_pd107_allowed=true;
    allocator_clear();
    /* A reader without bit 28 (bit 29 only beside the rules): no flag,
     * today's text and answer. */
    rule_module(boot,sizeof(boot),true,all|UINT32_C(0x20000000));
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.pd107_seen && io.early_seen && !logged(line) && !stored_count());
    /* Bit 28 with Virtual VMU On: no flag, nothing under KUI/VMU/native-cache. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(pd107_launch(boot,sizeof(boot),true,0u,0u,false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.pd107_seen && !logged(line) && !stored_count());
    /* Bit 28, Virtual VMU Off: READY, the line, the flag beside the rule
     * bits and never in them, stored under the pd 1.07 key only, then read
     * back, replayed and admitted with the line again. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,false,false)==NATIVE_CACHE_READY);
    CHECK(io.pd107_seen && !io.early_seen && io.rules_seen==all && logged(line) &&
        !logged("Native reader: controller pd 1.09") && !logged("Native reader: data-word proof") &&
        !logged("Native reader: allocator syMalloc 2.01"));
    CHECK(stored_count()==1u && pd107_stored_at(boot,sizeof(boot),false) &&
        !pd107_stored_at(boot,sizeof(boot),true) && !stored_at(boot,sizeof(boot),false) &&
        !stored_at(boot,sizeof(boot),true) && !stored_key_at(boot,sizeof(boot),false,0u,true) &&
        !controller_stored_at(boot,sizeof(boot),false));
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,false,false)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(line));
    /* Withdraw value 0: the stored record is not read, no flag, and the
     * program is refused as today. */
    test_kui_pd107_allowed=false;
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.replays && !io.pd107_seen && io.builds==1u && !logged(line));
    /* A pd 1.07 record planted under the plain key: read, and refused at
     * admission, READER_TOO_OLD. */
    pd107_plant(boot,sizeof(boot));
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,false,false)==NATIVE_CACHE_READER_TOO_OLD);
    CHECK(io.replays==1u && !io.builds && !logged(line));
    test_kui_pd107_allowed=true;
    allocator_clear();
    /* syMalloc 1.01's pool begins 32 bytes past R4: R4 + R5 at the end of
     * RAM is a pool that ends past it, refused before launch with today's
     * sentence, the check named in the log, and nothing stored. */
    rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c100000),0x00f00000u,false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(logged(line) && logged(past) && strstr(log_text,line)<strstr(log_text,past) && !stored_count());
    /* 32 bytes lower, the pool ends at the end of RAM: admitted. */
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c0fffe0),0x00f00000u,false,false)==NATIVE_CACHE_READY);
    CHECK(logged(line) && !strstr(log_text,"ends past main RAM") && stored_count()==1u);
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit);
    /* The pool size rule refuses after the line. */
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8cdb0000),0x80000u,false,false)==NATIVE_CACHE_POOL_SMALL);
    CHECK(logged(line) && strstr(log_text,line)<strstr(log_text,"cannot spare the") && !stored_count());
    /* With the data-word proof beside it: READY, stored under the pd 1.07
     * key with the proof's text, read back. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,true,false)==NATIVE_CACHE_READY);
    CHECK(io.pd107_seen && io.proof_seen && logged(line) && logged("Native reader: data-word proof"));
    CHECK(stored_count()==1u && pd107_stored_at(boot,sizeof(boot),true));
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,true,false)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(line));
    /* A family-21 exit record (rule 21, bit 9) beside them: READY with the
     * rule's line where K-UI and the module hold bit 9; without bit 9 the
     * builder is not handed it and the program is refused as today. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,false,true)==NATIVE_CACHE_READY);
    CHECK(logged(line) && logged("Native reader: exit rule family 21") && stored_count()==1u &&
        pd107_stored_at(boot,sizeof(boot),false));
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,false,true)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged("Native reader: exit rule family 21"));
    allocator_clear();rule_module(boot,sizeof(boot),true,(all&~0x200u)|bit);
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,false,true)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(io.pd107_seen && !logged("Native reader: exit rule family 21") && !stored_count());
    allocator_clear();
    test_kui_exit_rule_bits=0u;
    puts("PASS pd 1.07 in the launch check: bit 28, the withdraw value, Virtual VMU Off only, "
        "its own repeat keys fresh and stored, READER_TOO_OLD under the plain key, the line before the pool rules, "
        "syMalloc 1.01's pool past RAM refused with today's sentence, the proof's text, rule 21's record and line");
}
/* pd 1.07's RAM-end tolerance in K-UI's launch check
 * (docs/cdda-early-sdk-pd107-round-3-spec.md 3.4, check 3): a family-7 pool
 * with R4 + R5 = 0D000000 ends at 0D000020. */
static void pd107_ram_end_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*11u+3u);
    const uint32_t all=63u|0x1c0u|0x200u,bit=UINT32_C(0x10000000),ram_end=UINT32_C(0x08000000);
    const char *line="Native reader: controller pd 1.07";
    const char *tolerated="Native reader: SDK pool 8C100020+15728640 ends 32 bytes past main RAM (1.01's last unit)";
    const char *past="Native reader: SDK pool 8C100020+15728640 ends past main RAM";
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_heap_v201_allowed=true;
    test_kui_early_sdk_allowed=true;test_kui_pd107_allowed=true;test_kui_pd107_ram_end_allowed=true;
    allocator_clear();
    /* Bits 28 and 27, the withdraw value 1, Virtual VMU Off: READY with the
     * new line after the controller's, stored under the pd 1.07 key, then
     * read back and admitted again with the line. */
    rule_module(boot,sizeof(boot),true,all|bit|ram_end);
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c100000),0x00f00000u,false,false)==NATIVE_CACHE_READY);
    CHECK(logged(line) && logged(tolerated) && strstr(log_text,line)<strstr(log_text,tolerated) && !logged(past));
    CHECK(stored_count()==1u && pd107_stored_at(boot,sizeof(boot),false));
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c100000),0x00f00000u,false,false)==NATIVE_CACHE_READY);
    CHECK(!io.builds && io.replays==1u && logged(tolerated) && !logged(past));
    /* Withdraw value 0: the stored record is read and refused at admission
     * with today's sentence. */
    test_kui_pd107_ram_end_allowed=false;
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c100000),0x00f00000u,false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(io.replays==1u && logged(past) && !logged(tolerated));
    test_kui_pd107_ram_end_allowed=true;
    /* Without bit 27: today's sentence, nothing stored. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c100000),0x00f00000u,false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(logged(line) && logged(past) && !logged(tolerated) && !stored_count());
    /* Bit 27 without bit 28: no pd 1.07 record at all. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|ram_end);
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c100000),0x00f00000u,false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.pd107_seen && !logged(line) && !logged(tolerated) && !stored_count());
    /* The withdraw value 0 on a fresh record: today's sentence. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit|ram_end);
    test_kui_pd107_ram_end_allowed=false;
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c100000),0x00f00000u,false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(logged(line) && logged(past) && !logged(tolerated) && !stored_count());
    test_kui_pd107_ram_end_allowed=true;
    /* Virtual VMU On: no pd 1.07 flag, refused, no line. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit|ram_end);
    CHECK(pd107_launch(boot,sizeof(boot),true,UINT32_C(0x8c100000),0x00f00000u,false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(!io.pd107_seen && !logged(line) && !logged(tolerated) && !stored_count());
    /* A family-7 pool ending at 0D000040: today's sentence. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit|ram_end);
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c100020),0x00f00000u,false,false)==NATIVE_CACHE_UNSUPPORTED);
    CHECK(logged("Native reader: SDK pool 8C100040+15728640 ends past main RAM") &&
        !strstr(log_text,"ends 32 bytes past main RAM") && !stored_count());
    /* Such a pool that meets the program (8C010000): an overlap, after the
     * new line. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit|ram_end);
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c00ffe0),0x00ff0020u,false,false)==NATIVE_CACHE_POOL_OVERLAP);
    CHECK(logged("Native reader: SDK pool 8C010000+16711712 ends 32 bytes past main RAM (1.01's last unit)") &&
        logged("Native reader: the SDK pool overlaps the live executable; the combined reader cannot reserve its lease") &&
        !stored_count());
    /* A pool inside RAM keeps today's answer with bit 27. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit|ram_end);
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c0fffe0),0x00f00000u,false,false)==NATIVE_CACHE_READY);
    CHECK(logged(line) && !strstr(log_text,"past main RAM") && stored_count()==1u);
    allocator_clear();
    test_kui_exit_rule_bits=0u;
    puts("PASS pd 1.07's RAM-end tolerance in the launch check: bits 28 and 27 and the withdraw value 1 admit "
        "the pool to 0D000020 with the new line, fresh and stored; without bit 27, with the withdraw value 0, "
        "with Virtual VMU On and for the pool to 0D000040 today's answer; such a pool over the program an overlap");
}
/* A syMalloc 1.01 start-up call through the wrapper form in K-UI's launch
 * check (docs/cdda-early-sdk-pd107-round-4-spec.md 3.7): admitted with the
 * new line after the controller's and never stored, so each launch builds
 * it again; a direct family-7 record is stored as today, with no new line. */
static void pd107_wrapper_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*11u+3u);
    const uint32_t all=63u|0x1c0u|0x200u,bit=UINT32_C(0x10000000),ram_end=UINT32_C(0x08000000);
    const char *line="Native reader: controller pd 1.07",*wrapper="Native reader: start-up call through a wrapper";
    const char *tolerated="Native reader: SDK pool 8C100020+15728640 ends 32 bytes past main RAM (1.01's last unit)";
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;test_kui_heap_v201_allowed=true;
    test_kui_early_sdk_allowed=true;test_kui_pd107_allowed=true;test_kui_pd107_ram_end_allowed=true;
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit);
    pd107_wrapper_next=true;
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,false,false)==NATIVE_CACHE_READY);
    CHECK(logged(line) && logged(wrapper) && strstr(log_text,line)<strstr(log_text,wrapper) && !stored_count());
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,false,false)==NATIVE_CACHE_READY);
    CHECK(io.builds==1u && !io.replays && logged(wrapper) && !stored_count());
    /* With exit rule 21 and the RAM-end pool, as Godzilla's: READY with
     * both lines, not stored. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit|ram_end);
    CHECK(pd107_launch(boot,sizeof(boot),false,UINT32_C(0x8c100000),0x00f00000u,false,true)==NATIVE_CACHE_READY);
    CHECK(logged("Native reader: exit rule family 21") && logged(wrapper) && logged(tolerated) &&
        strstr(log_text,wrapper)<strstr(log_text,tolerated) && !stored_count());
    pd107_wrapper_next=false;
    /* A direct family-7 record: stored, no new line. */
    allocator_clear();rule_module(boot,sizeof(boot),true,all|bit);
    CHECK(pd107_launch(boot,sizeof(boot),false,0u,0u,false,false)==NATIVE_CACHE_READY);
    CHECK(logged(line) && !logged(wrapper) && stored_count()==1u && pd107_stored_at(boot,sizeof(boot),false));
    allocator_clear();
    test_kui_exit_rule_bits=0u;
    puts("PASS the wrapper form in the launch check: admitted with the new line after the controller's, "
        "never stored (built again on each launch); a direct family-7 record stored as today");
}
#endif
#ifndef KUI_GAMES_NATIVE_CACHE_TEST_MAIN
#define KUI_GAMES_NATIVE_CACHE_TEST_MAIN main
#endif
static void advisory_alias_publication_faults(void) {
    uint8_t boot[1024],wire[1024],compare[1024];
    for(unsigned i=0u;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*17u+1u);
    struct kui_vmu_native_resolution record;mock(boot,sizeof(boot),&record);
    CHECK(kui_vmu_native_resolution_cache_encode(&record,wire,sizeof(wire)));
    static const char path[]="0:/KUI/VMU/native-cache/v8/hints/0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef.nvr";
    for(unsigned fault=FAIL_NONE;fault<=FAIL_MKDIR;fault++) {
        setup(boot,sizeof(boot));CHECK(f_mkdir("0:/KUI/VMU/native-cache/v8/hints")==FR_OK);
        io.fail=fault;
        bool saved=native_cache_file_publish(path,wire,compare,cancelled);
        CHECK(saved==(fault==FAIL_NONE) && io.opens==io.closed);
        int final=node_find(path);
        if(saved)CHECK(final>=0 && disk[final].size==1024u && !memcmp(disk[final].data,wire,1024u));
        else CHECK(final<0);
    }
    for(unsigned cancel_when=1u;cancel_when<=8u;cancel_when++) {
        setup(boot,sizeof(boot));CHECK(f_mkdir("0:/KUI/VMU/native-cache/v8/hints")==FR_OK);
        io.cancel_when=cancel_when;
        (void)native_cache_file_publish(path,wire,compare,cancelled);
        int final=node_find(path);
        CHECK(io.opens==io.closed);
        CHECK(final<0 || (disk[final].size==1024u && !memcmp(disk[final].data,wire,1024u)));
    }
    puts("PASS actual advisory alias publisher: nested path, temporary/sync/exact readback/rename, every I/O failure and cancellation boundary; no partial final record");
}
#if defined(KUI_NATIVE_GMCACHE_LIST) && KUI_NATIVE_GMCACHE_LIST && KUI_NATIVE_EXIT_RULES
/* K2 (docs/kui-launch-prep-speed-spec.md 5, 9.5): each card launches twice
 * from the same state, once with the map unknown (the listing fails: today's
 * I/O) and once with the listing. Same result, names asked in order, card
 * opens and bytes read, log, seed and card after; the listing only drops
 * f_stat calls for names the card does not have. */
struct k2_outcome {
    enum native_cache_result result;unsigned names,skipped,stats,opens,closed,builds,replays;size_t read_bytes;
    char gmcache[GMCACHE_NAMES][120];char log[sizeof(log_text)];uint8_t module[sizeof(module)];struct fake_node disk[20];
};
static struct k2_outcome k2_today,k2_listed;static struct fake_node k2_start[20];static unsigned k2_skip;
static void k2_run(struct k2_outcome *out,const uint8_t *boot,size_t bytes) {
    /* proof_launch's launch, with the card's I/O taken before the record is
     * published. */
    memcpy(disk,k2_start,sizeof(disk));
    memset(&io,0,sizeof(io));io.boot=boot;io.bytes=bytes;io.authored_resolution=true;
    io.proof_family=KUI_VMU_NATIVE_EXIT_FAMILY;
    memcpy(module,before,sizeof(module));log_used=0u;log_text[0]=0;
    struct native_repeat_record *pending=NULL;bool standalone=false;
    struct native_cache_source_proof proof={0};
    out->result=native_cache_prepare_repeat(&game,&map,true,map.reader,false,
        &package,"/Games/Proof",false,logger,cancelled,&proof,&standalone,&pending);
    CHECK(io.reads==1u && proof.complete && io.opens==io.closed && !standalone && !io.writes);
    out->names=io.gmcache_stats;out->skipped=io.gmcache_skipped;out->stats=io.stats;
    out->opens=io.opens;out->closed=io.closed;out->builds=io.builds;out->replays=io.replays;
    out->read_bytes=io.gmcache_read_bytes;memcpy(out->gmcache,io.gmcache,sizeof(out->gmcache));
    memcpy(out->module,module,sizeof(out->module));
    if(pending) {native_repeat_publish(pending,logger,cancelled);free(pending);}
    memcpy(out->log,log_text,sizeof(out->log));memcpy(out->disk,disk,sizeof(out->disk));
}
/* Returns the names the listing skipped. */
static unsigned k2_case(const uint8_t *boot,size_t bytes,const struct fake_dir *fx) {
    dirfx=*fx;dirfx.open_error=FR_DISK_ERR;k2_run(&k2_today,boot,bytes);
    CHECK(dirfx.opens==1u && !dirfx.reads && !dirfx.closes && !k2_today.skipped);
    dirfx=*fx;k2_run(&k2_listed,boot,bytes);
    CHECK(dirfx.opens==1u && dirfx.closes==(fx->open_error?0u:dirfx.reads?1u:0u));
    const struct k2_outcome *a=&k2_today,*b=&k2_listed;
    CHECK(a->result==b->result && a->names==b->names && a->names>1u && a->names<=GMCACHE_NAMES);
    CHECK(!memcmp(a->gmcache,b->gmcache,sizeof(a->gmcache)));
    CHECK(a->opens==b->opens && a->closed==b->closed && a->read_bytes==b->read_bytes);
    CHECK(a->builds==b->builds && a->replays==b->replays && !strcmp(a->log,b->log));
    CHECK(!memcmp(a->module,b->module,sizeof(a->module)) && !memcmp(a->disk,b->disk,sizeof(a->disk)));
    CHECK(a->stats==b->stats+b->skipped && b->skipped<b->names+1u);
    return b->skipped;
}
static void k2_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*17u+1u);
    const uint32_t all=63u;test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;
    rule_module(boot,sizeof(boot),true,all);
    const struct fake_dir plain={0};
    /* No folder: every name answered absent without the card; the first
     * launch builds and stores its record. */
    memset(disk,0,sizeof(disk));memcpy(k2_start,disk,sizeof(disk));
    k2_skip=k2_case(boot,sizeof(boot),&plain);CHECK(k2_skip==k2_listed.names && k2_listed.result==NATIVE_CACHE_READY);
    CHECK(k2_listed.builds==1u && !k2_listed.replays && !k2_listed.opens);
    const unsigned first_names=k2_listed.names;char asked[120];strcpy(asked,k2_listed.gmcache[0]);
    struct fake_node stored[20];memcpy(stored,k2_listed.disk,sizeof(stored));
    memcpy(disk,stored,sizeof(disk));CHECK(stored_count()==1u);
    unsigned record=20u;
    for(unsigned i=0;i<20u;i++)if(stored[i].exists && !stored[i].directory &&
        !strncmp(stored[i].path,"0:/KUI/GMCACHE/",15u))record=i;
    CHECK(record<20u);
    /* An empty folder. */
    memset(disk,0,sizeof(disk));(void)node_add("0:/KUI/GMCACHE",true);memcpy(k2_start,disk,sizeof(disk));
    k2_skip=k2_case(boot,sizeof(boot),&plain);CHECK(k2_skip==first_names);
    /* Entries that are not record names are ignored. */
    {
        struct fake_dir fx=plain;fx.name_count=4u;
        fx.names[0]="readme.txt";fx.names[1]="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcde.nvr";
        fx.names[2]="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdefg.nvr";
        fx.names[3]="0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef.nvr.tmp";
        k2_skip=k2_case(boot,sizeof(boot),&fx);CHECK(k2_skip==first_names);
    }
    /* The record stored: a hit, with the same opens and bytes; only the
     * names before it that the card lacks are skipped. */
    memcpy(k2_start,stored,sizeof(stored));
    k2_skip=k2_case(boot,sizeof(boot),&plain);CHECK(k2_skip==k2_listed.names-1u);
    CHECK(k2_listed.result==NATIVE_CACHE_READY && k2_listed.replays==1u && !k2_listed.builds && k2_listed.read_bytes);
    /* Upper-case names: FatFs finds them, and so does the listing. */
    {
        memcpy(k2_start,stored,sizeof(stored));
        for(char *c=k2_start[record].path+15;*c && *c!='.';c++)if(*c>='a' && *c<='f')*c=(char)(*c-32);
        char *nvr=strstr(k2_start[record].path,".nvr");CHECK(nvr);memcpy(nvr,".NVR",4u);
        struct fake_dir fx=plain;fx.fold=true;
        k2_skip=k2_case(boot,sizeof(boot),&fx);CHECK(k2_skip==k2_listed.names-1u);
        CHECK(k2_listed.replays==1u && !k2_listed.builds);
        fx.fold=false;(void)k2_case(boot,sizeof(boot),&fx);CHECK(k2_listed.builds==1u);
    }
    /* A directory named like the record: asked, refused as today. */
    memcpy(k2_start,stored,sizeof(stored));k2_start[record].directory=true;k2_start[record].size=0u;
    k2_skip=k2_case(boot,sizeof(boot),&plain);CHECK(k2_skip==first_names-1u && k2_listed.builds==1u && !k2_listed.replays);
    /* A record of the wrong size: asked, refused as today. */
    memcpy(k2_start,stored,sizeof(stored));k2_start[record].size--;
    k2_skip=k2_case(boot,sizeof(boot),&plain);CHECK(k2_skip==first_names-1u && k2_listed.builds==1u && !k2_listed.replays);
    /* A name outside ASCII, a listing that fails midway, a close that fails:
     * the map is unknown and every name is asked as today. */
    {
        memcpy(k2_start,stored,sizeof(stored));
        struct fake_dir fx=plain;fx.name_count=1u;fx.names[0]="\xc3\xa9t\xc3\xa9.nvr";
        k2_skip=k2_case(boot,sizeof(boot),&fx);CHECK(!k2_skip && k2_listed.replays==1u);
        fx=plain;fx.extra=5u;fx.fail_at=3u;
        k2_skip=k2_case(boot,sizeof(boot),&fx);CHECK(!k2_skip && k2_listed.replays==1u);
        fx=plain;fx.close_error=FR_DISK_ERR;
        k2_skip=k2_case(boot,sizeof(boot),&fx);CHECK(!k2_skip && k2_listed.replays==1u);
        memcpy(k2_start,stored,sizeof(stored));k2_start[record].exists=false;
        fx=plain;fx.extra=5u;fx.fail_at=1u;
        k2_skip=k2_case(boot,sizeof(boot),&fx);CHECK(!k2_skip && k2_listed.builds==1u);
    }
    /* 1,000 other records: the same answers, on the first launch and the hit. */
    {
        struct fake_dir fx=plain;fx.extra=1000u;
        memset(disk,0,sizeof(disk));memcpy(k2_start,disk,sizeof(disk));
        k2_skip=k2_case(boot,sizeof(boot),&fx);CHECK(k2_skip<=first_names && k2_listed.builds==1u && dirfx.reads==1001u);
        memcpy(k2_start,stored,sizeof(stored));
        k2_skip=k2_case(boot,sizeof(boot),&fx);CHECK(k2_skip<k2_listed.names && k2_listed.replays==1u);
    }
    /* A false hit: a name that shares an asked name's first 15 bits. That
     * name is asked of the card, which does not have it, as today. */
    {
        static char near[80];CHECK(strlen(asked)==15u+68u);strcpy(near,asked+15);
        near[63]=near[63]=='0'?'1':'0';
        struct fake_dir fx=plain;fx.name_count=1u;fx.names[0]=near;
        memset(disk,0,sizeof(disk));memcpy(k2_start,disk,sizeof(disk));
        k2_skip=k2_case(boot,sizeof(boot),&fx);CHECK(k2_skip==first_names-1u && !strcmp(k2_listed.gmcache[0],asked));
        near[3]^=1;
        k2_skip=k2_case(boot,sizeof(boot),&fx);CHECK(k2_skip==first_names-1u);
        near[3]^=1;near[2]=near[2]=='0'?'1':'0';
        k2_skip=k2_case(boot,sizeof(boot),&fx);CHECK(k2_skip==first_names);
    }
    /* Virtual VMU On asks one name: no listing. */
    dirfx=plain;memcpy(disk,stored,sizeof(stored));
    (void)proof_launch(boot,sizeof(boot),KUI_VMU_NATIVE_EXIT_FAMILY,true,0u);
    CHECK(!dirfx.opens && !io.gmcache_skipped);
    memset(&dirfx,0,sizeof(dirfx));
    test_kui_exit_rule_bits=0u;
    puts("PASS K2's GMCACHE listing: no folder, an empty one, other entries, a hit, upper-case names, a directory named like a key, a wrong size, a non-ASCII name, a listing or close that fails, 1,000 entries and a false hit each give today's answers, names, opens, bytes, log, seed and card; only absent names skip f_stat; one-name routes do not list");
}
#endif
#if KUI_NATIVE_LAYOUT_RULES && NATIVE_REPEAT_HEAP_V201 && \
    defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT && \
    defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
/* The rules of single programs in the launch check
 * (docs/cdda-hidden-start-study.md 7.5): only the route to the reader that
 * has the program's row admits the record; it is never stored, and no key is
 * asked for it. */
static void early_rows_tests(void) {
    uint8_t boot[1024];for(unsigned i=0;i<sizeof(boot);i++)boot[i]=(uint8_t)(i*37u+5u);
    static const struct {uint32_t rule;const char *line;} rows[]={
        {KUI_VMU_NATIVE_LAYOUT_RULE_D17,"Native reader: layout rule D17"},
        {KUI_VMU_NATIVE_LAYOUT_RULE_D18,"Native reader: layout rule D18"},
    };
    const uint32_t all=63u;
    test_kui_exit_rule_bits=all;test_kui_data_word_proof=true;
    CHECK(!native_cache_early_rows_route);
    char asked[GMCACHE_NAMES][120];unsigned asked_count;
    allocator_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(layout_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D2,false,0u)==NATIVE_CACHE_READY);
    allocator_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(layout_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D2,false,0u)==NATIVE_CACHE_READY);
    asked_count=launch_lookups();memcpy(asked,io.gmcache,sizeof(asked));
    for(unsigned i=0;i<sizeof(rows)/sizeof(rows[0]);i++) {
        for(unsigned launch=0;launch<4u;launch++) {
            /* Without the route, with it twice, and without it again. */
            const bool route=launch==1u || launch==2u;
            if(!launch) {allocator_clear();rule_module(boot,sizeof(boot),true,all);}
            native_cache_early_rows_route=route;
            CHECK(layout_launch(boot,sizeof(boot),rows[i].rule,false,0u)==
                (route?NATIVE_CACHE_READY:NATIVE_CACHE_READER_TOO_OLD));
            CHECK(io.builds==1u && !io.replays && !stored_count() && logged(rows[i].line)==route);
            CHECK(same_lookups(asked,asked_count));
        }
        /* With the route and Virtual VMU On no rule passes: as today. */
        native_cache_early_rows_route=true;
        CHECK(layout_launch(boot,sizeof(boot),rows[i].rule,true,0u)==NATIVE_CACHE_UNSUPPORTED);
        native_cache_early_rows_route=false;
    }
    /* The route admits nothing else and changes no other rule's record. */
    native_cache_early_rows_route=true;
    allocator_clear();rule_module(boot,sizeof(boot),true,all);
    CHECK(layout_launch(boot,sizeof(boot),KUI_VMU_NATIVE_LAYOUT_RULE_D2,false,0u)==NATIVE_CACHE_READY);
    CHECK(stored_count()==1u && stored_rule_at(boot,sizeof(boot),true,KUI_VMU_NATIVE_LAYOUT_RULE_D2));
    native_cache_early_rows_route=false;
    allocator_clear();test_kui_exit_rule_bits=0u;
    puts("PASS the single programs' layout rules in the launch check: refused as too old without their route, admitted "
        "with it and their line, never stored, no key added");
}
#endif
int KUI_GAMES_NATIVE_CACHE_TEST_MAIN(int argc,char **argv) {
    CHECK(argc>=1 && argc<=4);codec_and_trust_tests();gates_and_hits();dual_gates_and_hits();
    fixed_arena_needs_dual();arena_needs_compact_dual();pool_placement_tests();pool_size_tests();unsupported_tests();large_program_tests();
    large_program_discovery_tests();refusal_tests();cdda_refusal_tests();
    advisory_alias_publication_faults();
#if KUI_NATIVE_EXIT_RULES
    exit_rule_tests();
    data_word_tests();
#if defined(KUI_NATIVE_GMCACHE_LIST) && KUI_NATIVE_GMCACHE_LIST
    k2_tests();
#endif
    start_row_tests();
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
    pool_buffers_tests();
#endif
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
    zero_tail_tests();
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
    call_row_tests();
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
    form2_tests();
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
    late_tests();
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    direct_tests();
#endif
#endif
#if KUI_NATIVE_LAYOUT_RULES
    layout_rule_tests();
#endif
#if NATIVE_REPEAT_HEAP_V201
    allocator_tests();
#endif
#if KUI_NATIVE_LAYOUT_RULES && NATIVE_REPEAT_HEAP_V201 && \
    defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT
    hook_entry_root_tests();
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
    early_rows_tests();
#endif
#endif
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS
    crt_zero_bss_tests();
#endif
#if NATIVE_REPEAT_EARLY_SDK
    controller_tests();
#endif
#if NATIVE_REPEAT_PD107
    pd107_tests();pd107_ram_end_tests();pd107_wrapper_tests();
#endif
    stage_window_tests();
    uint8_t authored[1024];
    for(unsigned i=0;i<sizeof(authored);i++)authored[i]=(uint8_t)(i*17u+1u);
    repeat_tests(authored,sizeof(authored),true);
    for(int i=1;i<argc;i++) actual_frontend(argv[i]);
    printf("Native launcher cache: %u checks passed%s\n",checks,argc>1?" including actual-image rebuild/publication faults":"");return 0;
}
