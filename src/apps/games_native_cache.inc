/* SPDX-License-Identifier: GPL-3.0-only */
/* A cache-bearing native module explicitly opts into this launch preflight.
 * Cache files have the same trust policy as ordinary local launch settings:
 * their hashes detect corruption, not a hostile rewrite by the card owner.
 * The stage rehashes the loaded executable and always rebinds live ownership. */
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
#include "kui/native_pool_buffers.h"
#endif
#include "kui/vmu_native_cache_seed.h"
#include "kui/vmu_native_resolution_cache.h"
#include "kui/vmu_native_stage_window.h"
#include "kui/vmu_native_program.h"
#if defined(KUI_NATIVE_DIRECT_TAIL) && KUI_NATIVE_DIRECT_TAIL
#if !KUI_NATIVE_EXIT_RULES
#error "The DIRECT32 suffix requires the data-word proof pass"
#endif
#include "kui/native_direct_tail.h"
#endif
#include "kui/native_scan_index.h"
#include "kui/native_sdk_sci_family.h"
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
#include "kui/native_sdk_sci_late.h"
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
/* Cleopatra Fortune's reader (docs/cdda-cleopatra-study.md 4.4, commit 7),
 * set and cleared where the CART route's flag below is. The capability
 * check admits a pd 2.02 record on this route alone. */
static bool native_cache_pd202_route;
#define KUI_NATIVE_PD202_ROUTE native_cache_pd202_route
#endif
#include "kui/native_sdk_proof_capability.h"
#include "kui/hash.h"
#include "kui/sha256_prefix.h"
#include "kui/core.h"
#include "kui/smash_launch_timing.h"

enum native_cache_result {NATIVE_CACHE_SKIPPED,NATIVE_CACHE_READY,NATIVE_CACHE_CANCELLED,
    NATIVE_CACHE_POOL_OVERLAP,NATIVE_CACHE_READER_TOO_OLD,NATIVE_CACHE_POOL_SMALL,
    NATIVE_CACHE_UNSUPPORTED,NATIVE_CACHE_UNCHECKED,NATIVE_CACHE_POOL_STAGE};
/* This reports only a completed source read, independently of whether an
 * optional SDK mapping can be built. It never grants cache/live ownership.
 * crc_known alone is a program read in pieces because it could not be held
 * whole: its CRC is proved, its SHA-256 was not computed. */
struct native_cache_source_proof {bool complete,crc_known;uint32_t crc32;uint8_t sha256[32];};
struct native_cache_workspace {
    uint8_t wire[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    uint8_t compare[KUI_VMU_NATIVE_RESOLUTION_CACHE_BYTES];
    uint8_t digest[32];
    struct kui_vmu_native_resolution resolution;
};
static bool native_cache_cancelled(kui_cancel_fn cancel) {return cancel && cancel();}
static bool native_cache_in_tree(const char *root,const char *reserved) {
    /* Each reserved subtree uses an 8.3 root name. Exclude descendants,
     * including any FAT short aliases for names below it. */
    if(!root) return true;
    if(root[0]=='0' && root[1]==':') root+=2;
    while(*reserved && *root) {
        unsigned char a=(unsigned char)*root++,b=(unsigned char)*reserved++;
        if(a>='A' && a<='Z') a=(unsigned char)(a+'a'-'A');
        if(a!=b) return false;
    }
    return !*reserved && (!*root || *root=='/');
}
static bool native_cache_source_conflict(const char *root) {return native_cache_in_tree(root,"/kui/vmu");}
static bool native_cache_read_bytes(const char *path,void *out,UINT bytes) {
    FILINFO info;FIL file;UINT got=0;
    if(f_stat(path,&info)!=FR_OK || (info.fattrib&AM_DIR) || info.fsize!=bytes ||
       f_open(&file,path,FA_READ)!=FR_OK) return false;
    bool read=f_read(&file,out,bytes,&got)==FR_OK && got==bytes;
    bool closed=f_close(&file)==FR_OK;
    return read && closed;
}
static bool native_cache_file_read(const char *path,uint8_t out[1024]) {
    return native_cache_read_bytes(path,out,1024u);
}
static bool native_cache_ensure_directory(const char *path) {
    FILINFO info;FRESULT result=f_mkdir(path);
    return (result==FR_OK || result==FR_EXIST) && f_stat(path,&info)==FR_OK && (info.fattrib&AM_DIR);
}
static bool native_cache_directories(void) {
    char epoch[64];
    int n=snprintf(epoch,sizeof(epoch),"0:/KUI/VMU/native-cache/v%u",KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH);
    if(n<0 || (size_t)n>=sizeof(epoch)) return false;
    const char *const paths[]={"0:/KUI","0:/KUI/VMU","0:/KUI/VMU/native-cache",epoch};
    for(unsigned i=0;i<sizeof(paths)/sizeof(paths[0]);i++) {
        if(!native_cache_ensure_directory(paths[i]))return false;
    }
    return true;
}
static bool native_cache_publish_bytes(const char *path,const void *wire,void *compare,
    UINT bytes,kui_cancel_fn cancel,const uint8_t *replace_key) {
    if(native_cache_cancelled(cancel)) return false;
    char temporary[128];FIL file;FRESULT opened=FR_EXIST;
    for(unsigned attempt=0;attempt<8u && opened==FR_EXIST;attempt++) {
        int n=snprintf(temporary,sizeof(temporary),"%s.tmp%u",path,attempt);
        if(n<0 || (size_t)n>=sizeof(temporary)) return false;
        opened=f_open(&file,temporary,FA_WRITE|FA_CREATE_NEW);
    }
    if(opened!=FR_OK) return false;
    UINT written=0;
    bool valid=!native_cache_cancelled(cancel) &&
        f_write(&file,wire,bytes,&written)==FR_OK && written==bytes;
    if(valid) valid=f_sync(&file)==FR_OK;
    bool closed=f_close(&file)==FR_OK;
    valid=valid && closed && !native_cache_cancelled(cancel) &&
        native_cache_read_bytes(temporary,compare,bytes) && !memcmp(wire,compare,bytes);
    if(valid && !native_cache_cancelled(cancel)) {
        FILINFO old;FRESULT present=f_stat(path,&old);
        /* A bad old record is replaceable configuration, never a directory.
         * Power loss between unlink and rename leaves a cache miss. The new
         * name is published only after a complete synced/readback record. */
        valid=present==FR_NO_FILE || present==FR_NO_PATH;
        if(present==FR_OK && !(old.fattrib&AM_DIR)) {
            /* A reader-cache filename alone does not own an existing file.
             * Preserve unfamiliar/truncated data and fall back to discovery. */
            bool owned=!replace_key || (old.fsize==bytes && native_cache_read_bytes(path,compare,bytes) &&
                !memcmp(compare,replace_key,32u));
            valid=owned && !native_cache_cancelled(cancel) && f_unlink(path)==FR_OK;
        }
        if(valid && !native_cache_cancelled(cancel)) valid=f_rename(temporary,path)==FR_OK;
        else valid=false;
    } else valid=false;
    if(!valid) (void)f_unlink(temporary);
    return valid;
}
static bool native_cache_file_publish(const char *path,const uint8_t wire[1024],
    uint8_t compare[1024],kui_cancel_fn cancel) {
    return !native_cache_cancelled(cancel) && native_cache_directories() &&
        native_cache_publish_bytes(path,wire,compare,1024u,cancel,NULL);
}
/* The combined module's stage refuses this executable. Only then may New
 * use the reader-only module, if its SDK family exists. */
static void native_cache_standalone(const uint8_t *boot,const struct kui_retail_manifest *map,
    bool *standalone) {
    struct kui_native_sdk_sci_family family;
    if(standalone && map->reader==KUI_RETAIL_READER_ASYNC &&
       kui_native_sdk_sci_family_find(boot,map->boot_bytes,KUI_RETAIL_EXEC_ADDRESS,&family)==1)
        *standalone=true;
}
/* Only the title routes use the 0x37000 descriptor. Keep CART distinct
 * because only the Expendable reader may use the DIRECT32 suffix here.
 * prepare_source clears both at its start and after its last use. */
static bool native_cache_cart_route,native_cache_exp_route;
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
/* The B1 trial reader's six programs (docs/cdda-b1-build-spec.md 4, commit
 * 6), set and cleared where the two above are. Its lease stays 0x47000, so
 * it takes the ordinary descriptor. */
static bool native_cache_b1_route;
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
/* The reader that has the rows of rules D17's and D18's programs
 * (docs/cdda-hidden-start-study.md), set and cleared where the others are. */
static bool native_cache_early_rows_route;
#endif
static int native_cache_dual_find(const struct kui_runtime_image *package,size_t *at) {
    return (native_cache_cart_route || native_cache_exp_route)?
        kui_native_dual_title_descriptor_find(package->data,package->info.payload_bytes,at):
        kui_native_dual_descriptor_find(package->data,package->info.payload_bytes,at);
}
/* The lease a combined module's stage allocates, from its own descriptor. */
static uint32_t native_cache_dual_lease(const struct kui_runtime_image *package) {
    size_t at=0u;
    if(native_cache_dual_find(package,&at)!=1) return 0u;
    return kui_native_dual_u32((const uint8_t *)package->data+at+24u);
}
/* The combined module's stage takes its lease, with a 32-byte header, from
 * the bottom of the game's own SDK pool. The pools seen are 4 MiB or more, or
 * 512 KiB or less and sized for the game alone: Tokyo Xtreme Racer asks its
 * 448 KiB pool for 458,480 bytes and stays black once a 284 KiB lease is
 * gone. A lease that would take more than a quarter of the pool is not
 * offered. A reviewed fixed arena and an arena lease are no SDK pool. */
static bool native_cache_pool_small(uint32_t lease,const struct kui_vmu_native_resolution *r) {
    return r->heap.family!=KUI_VMU_NATIVE_HEAP_ARENA && r->heap.initializer_slot &&
        lease && lease<=UINT32_MAX-32u && r->call.entry_bytes/4u<lease+32u;
}
/* What the launcher says when the combined module is not offered, or NULL to
 * go on. The reader-only module takes nothing from the game's pool and needs
 * no SDK check: it runs New (X) where the game has the SDK SCI family
 * (reader_only) and the module is installed. Otherwise the Standard reader
 * with Virtual VMU Off is the route that takes nothing. Each refusal names
 * one whole setting that starts the game. Its first sentence fills one
 * 76-column log line after "Retail boot: "; the setting is the next line. */
#define NATIVE_CACHE_SAYS_POOL "This game's memory pool is too small for the Background worker."
#define NATIVE_CACHE_SAYS_SDK "Background loading cannot recognize this game's system library."
#define NATIVE_CACHE_SAYS_LARGE "This game's program is too large for the Background reader yet."
#define NATIVE_CACHE_SAYS_STAGE "This game's SDK pool lies where the Background reader must run."
#define NATIVE_CACHE_SET_BOTH " Set Background loading Off and Virtual VMU Off; saves then need a real VMU"
#define NATIVE_CACHE_SET_VMU " Set Virtual VMU Off; saves then need a real VMU"
#define NATIVE_CACHE_SET_BACKGROUND " Set Background loading Off"
#define NATIVE_CACHE_SET_INSTALL " Install the standalone New reader, or set Background loading Off"
static const char *native_cache_refusal(enum native_cache_result result,bool vmu_on,bool reader_only,
    bool installed) {
    const bool runs=reader_only && installed;
    /* A small pool with Virtual VMU On: the reader-only module has no
     * virtual card, so the player turns Virtual VMU Off first. */
    if(result==NATIVE_CACHE_POOL_SMALL) {
        if(vmu_on)return runs?NATIVE_CACHE_SAYS_POOL NATIVE_CACHE_SET_VMU:
            NATIVE_CACHE_SAYS_POOL NATIVE_CACHE_SET_BOTH;
        if(!runs)return reader_only?NATIVE_CACHE_SAYS_POOL NATIVE_CACHE_SET_INSTALL:
            NATIVE_CACHE_SAYS_POOL NATIVE_CACHE_SET_BACKGROUND;
    }
    /* A pool in the stage's window: the same settings as a small pool. */
    if(result==NATIVE_CACHE_POOL_STAGE) {
        if(vmu_on)return runs?NATIVE_CACHE_SAYS_STAGE NATIVE_CACHE_SET_VMU:
            NATIVE_CACHE_SAYS_STAGE NATIVE_CACHE_SET_BOTH;
        if(!runs)return reader_only?NATIVE_CACHE_SAYS_STAGE NATIVE_CACHE_SET_INSTALL:
            NATIVE_CACHE_SAYS_STAGE NATIVE_CACHE_SET_BACKGROUND;
    }
    /* An executable the SDK check does not recognize runs with the
     * reader-only module under Virtual VMU On too, without a virtual card,
     * as before. */
    if(result==NATIVE_CACHE_UNSUPPORTED && !runs) {
        if(vmu_on)return NATIVE_CACHE_SAYS_SDK NATIVE_CACHE_SET_BOTH;
        return reader_only?NATIVE_CACHE_SAYS_SDK NATIVE_CACHE_SET_INSTALL:
            NATIVE_CACHE_SAYS_SDK NATIVE_CACHE_SET_BACKGROUND;
    }
    /* A program the launcher could not hold, and so could not check, is not
     * started with a Background reader (the owner, 27 November 2026): with
     * Virtual VMU On the combined module has no card and its stage stops;
     * with it Off the stage's own check refused every such program seen.
     * The reader-only module is not offered: its SCI family was not looked
     * for either. */
    if(result==NATIVE_CACHE_UNCHECKED)
        return vmu_on?NATIVE_CACHE_SAYS_LARGE NATIVE_CACHE_SET_BOTH:
            NATIVE_CACHE_SAYS_LARGE NATIVE_CACHE_SET_BACKGROUND;
    return NULL;
}
/* What the launcher says when the CD music reader's own check refuses this
 * executable, or the combined module would have fallen back to the
 * standalone reader, which has no CD music player. The CD music Off New
 * readers (f8807cb16561, and Main's) have the same lease and admit no proof
 * this reader refuses, so without a standalone candidate the same check
 * refuses them too: the setting that starts the game turns Background
 * loading Off as well. With a candidate, CD music Off starts the game only
 * where the standalone module is installed. NULL: go on (ready, or the
 * stage decides). */
#define NATIVE_CACHE_CDDA_SAYS_POOL "This game's pool is too small for the CD music reader's worker."
#define NATIVE_CACHE_CDDA_SAYS_SDK "The CD music reader can't recognize this game's system library."
#define NATIVE_CACHE_CDDA_SAYS_LARGE "This game's program is still too large for the CD music reader."
#define NATIVE_CACHE_CDDA_SAYS_OLD "This CD music reader is too old for this game's system library."
#define NATIVE_CACHE_CDDA_SAYS_OVERLAP "This game's SDK pool covers its program; no lease for CD music."
#define NATIVE_CACHE_CDDA_SAYS_STAGE "This game's SDK pool lies where the CD music reader has to run."
#define NATIVE_CACHE_CDDA_SAYS_STANDALONE "Only standalone New can take this game, but it has no CD music."
#define NATIVE_CACHE_CDDA_SET_MUSIC " Set CD music Off"
#define NATIVE_CACHE_CDDA_SET_BOTH " Set CD music Off and Background loading Off"
static const char *native_cache_cdda_refusal(enum native_cache_result result,bool standalone,
    bool installed) {
    if(result==NATIVE_CACHE_READY)return NULL;
    if(result==NATIVE_CACHE_CANCELLED)return "cancelled during native executable mapping";
    if(standalone)return installed?NATIVE_CACHE_CDDA_SAYS_STANDALONE NATIVE_CACHE_CDDA_SET_MUSIC:
        NATIVE_CACHE_CDDA_SAYS_STANDALONE NATIVE_CACHE_CDDA_SET_BOTH;
    switch(result) {
    case NATIVE_CACHE_POOL_SMALL:return NATIVE_CACHE_CDDA_SAYS_POOL NATIVE_CACHE_CDDA_SET_BOTH;
    case NATIVE_CACHE_UNSUPPORTED:return NATIVE_CACHE_CDDA_SAYS_SDK NATIVE_CACHE_CDDA_SET_BOTH;
    case NATIVE_CACHE_UNCHECKED:return NATIVE_CACHE_CDDA_SAYS_LARGE NATIVE_CACHE_CDDA_SET_BOTH;
    case NATIVE_CACHE_READER_TOO_OLD:return NATIVE_CACHE_CDDA_SAYS_OLD NATIVE_CACHE_CDDA_SET_BOTH;
    case NATIVE_CACHE_POOL_OVERLAP:return NATIVE_CACHE_CDDA_SAYS_OVERLAP NATIVE_CACHE_CDDA_SET_BOTH;
    case NATIVE_CACHE_POOL_STAGE:return NATIVE_CACHE_CDDA_SAYS_STAGE NATIVE_CACHE_CDDA_SET_BOTH;
    default:return NULL;
    }
}
/* A completed source read proves bytes/CRC only. Keep its eligibility shared
 * with checksum reuse; SDK resolution and live ownership stay independent. */
static bool native_cache_source_eligible(const struct kui_game_image *image,
    const struct kui_retail_manifest *map,bool native,uint32_t options,bool patched,
    const struct kui_runtime_image *package,bool dual) {
    return native && (!options || dual) && !patched && image && map && package && package->data &&
        image->format==KUI_GAME_IMAGE_GDI && !image->compressed && !image->scrambled && !image->cd_image &&
        map->storage_transport==KUI_STORAGE_SCI && (map->reader==KUI_RETAIL_READER_STANDARD || dual) &&
        !(map->flags&(KUI_RETAIL_IMAGE_CD|KUI_RETAIL_IMAGE_SCRAMBLED)) &&
        map->boot_bytes>=128u && map->boot_bytes<=KUI_RETAIL_IMAGE_BOOT_MAX &&
        map->boot_lba<KUI_GAME_LBA_LIMIT &&
        (map->boot_bytes+2047u)/2048u<=KUI_GAME_LBA_LIMIT-map->boot_lba;
}
#include "games_native_repeat.inc"
#if NATIVE_REPEAT_PD107
/* A pd 1.07 record (docs/cdda-early-sdk-pd107-spec.md 3.6): driver family 5,
 * heap family 7 or exit family 21. */
static bool native_cache_pd107_record(const struct kui_vmu_native_resolution *r) {
    return r->driver.family==KUI_VMU_NATIVE_FAMILY_PD107_V1 ||
        r->heap.family==KUI_VMU_NATIVE_HEAP_V101 ||
        r->exits.family==KUI_VMU_NATIVE_EXIT_PD107_PAIR;
}
#endif
#include "games_native_witness.inc"
/* The console leaves K-UI under 8 MiB, so a larger program is never held
 * whole. A host test names a stand-in that refuses the allocation there. */
#ifdef KUI_NATIVE_CACHE_CAPTURE
void KUI_NATIVE_CACHE_CAPTURE(const uint8_t *wire,const struct kui_vmu_native_resolution *record);
#endif
#ifdef KUI_NATIVE_CACHE_BOOT_ALLOC
void *KUI_NATIVE_CACHE_BOOT_ALLOC(size_t);
#else
#define KUI_NATIVE_CACHE_BOOT_ALLOC malloc
#endif
/* The launch's memory release: K-UI's menu songs can hold the room a large
 * program's whole-program check needs. An SD launch sets it for its
 * preparation (NULL clears it; src/dreamcast/main.c). It runs at most once
 * per setting, only when the whole program does not fit, and the
 * allocation is then tried again (docs/cdda-ab-r3-port.md). */
static void (*native_cache_release_memory)(void);
void kui_games_retail_set_memory_release(void (*release)(void));
void kui_games_retail_set_memory_release(void (*release)(void)) {native_cache_release_memory=release;}
#if defined(KUI_NATIVE_LARGE_ROWS) && KUI_NATIVE_LARGE_ROWS
/* N1 (docs/cdda-sg2-plasma-study.md 7.3): a program K-UI cannot hold whole,
 * or one whose record it cannot make on the console
 * (docs/cdda-stunt-gp-study.md), pinned in source by its size, CRC-32 and
 * SHA-256, with a reviewed record made on the host from production
 * discoveries (tools/native_large_rows.sh).
 * Each row's kind says which readers may take it
 * (docs/cdda-large-programs-study.md 6.3). A row of kind M is only for a
 * reader that publishes extension bit 2 (trial reader M), whose stage
 * applies the memory-fit rows that raise the program's SDK pool; its record
 * describes the raised pool. A row of kind ARENA (Mortal Kombat Gold,
 * docs/cdda-mk-gold-study.md) is of a program with no allocator, whose
 * record names the reader's own place: only on round B1's route, whose
 * readers have that place, and only for a reader whose lease is the place's
 * size. The record goes through the ordinary admission
 * gates in their order before it seeds the reader. The stage hashes its own
 * loaded copy and replays the record as for any seed. */
#include "kui/native_extension_capability.h"
#include "kui/vmu_native_stage_window.h"
#include "games_native_large_rows.inc"
#define NATIVE_LARGE_ROWS_PARAMS ,struct kui_runtime_image *package,size_t slot,uint32_t dual_lease
#define NATIVE_LARGE_ROWS_ARGS ,package,slot,dual_lease
/* The row for this size, only where the reader publishes what the row's kind
 * asks for. Row sizes are distinct (tests/test_games_native_large_rows.py). */
static const struct native_large_row *native_large_row_find(const struct kui_runtime_image *package,
    bool dual,uint32_t bytes) {
    if(!package || !package->data || !dual)return NULL;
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
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
        const bool arena=rules && native_cache_b1_route;
#else
        const bool arena=false;
#endif
        if(row->bytes==bytes && (row->kind==NATIVE_LARGE_RULES?rules:row->kind==NATIVE_LARGE_M?m:
            row->kind==NATIVE_LARGE_ARENA?arena:tail))return row;
    }
    return NULL;
}
/* The record's program: the whole file, or the file less the reviewed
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
/* The reviewed record of a program whose size, CRC-32 and SHA-256 equal
 * its row's, through the gates native_cache_prepare_repeat applies to a
 * discovered record, in its order; READY seeds the reader. */
static enum native_cache_result native_cache_large_admit(const struct native_large_row *row,
    const struct kui_retail_manifest *map,struct kui_runtime_image *package,size_t slot,
    uint32_t dual_lease,kui_log_fn log) {
    struct kui_vmu_native_resolution r;uint8_t digest[32];
    if(!kui_vmu_native_resolution_cache_record_digest(row->wire,sizeof(row->wire),digest) ||
       memcmp(digest,row->digest,32u) ||
       !kui_vmu_native_resolution_cache_inspect_config(row->wire,sizeof(row->wire),&r) ||
       r.driver.load_address!=KUI_RETAIL_EXEC_ADDRESS || !native_cache_large_extent(row,map,package,&r)) {
        if(log)log("Native reader: the reviewed record does not decode");
        return NATIVE_CACHE_UNSUPPORTED;
    }
    if(!kui_native_reader_admits_sdk_proof(package->data,package->info.payload_bytes,true,&r)) {
        if(log && !kui_native_exit_rule_admitted(package->data,package->info.payload_bytes,true,r.exits.family))
            log("Native reader: exit rule family %u is not accepted",(unsigned)r.exits.family);
        return NATIVE_CACHE_READER_TOO_OLD;
    }
    if(log && r.exits.family>=KUI_VMU_NATIVE_EXIT_RULE_FIRST)
        log("Native reader: exit rule family %u",(unsigned)r.exits.family);
#if NATIVE_REPEAT_EARLY_SDK
    if(log && r.driver.family==KUI_VMU_NATIVE_FAMILY_PD109_V1)
        log("Native reader: controller pd 1.09");
#endif
    if(kui_vmu_native_pool_overlaps_program(&r)) {
        if(log)log("Native reader: the SDK pool overlaps the live executable; the combined reader cannot reserve its lease");
        return NATIVE_CACHE_POOL_OVERLAP;
    }
    if(native_cache_pool_small(dual_lease,&r)) {
        if(log)log("Native reader: SDK pool %u KiB cannot spare the %u KiB lease",
            r.call.entry_bytes/1024u,dual_lease/1024u);
        return NATIVE_CACHE_POOL_SMALL;
    }
    if(kui_vmu_native_pool_meets_stage(dual_lease,&r)) {
        if(log)log("Native reader: SDK pool at %08X meets the reader's memory (8CE00000-8CF00000)",
            (unsigned)r.call.entry_begin);
        return NATIVE_CACHE_POOL_STAGE;
    }
    if(row->kind==NATIVE_LARGE_ARENA) {
        /* As native_cache_prepare_repeat's own rule for an arena. */
        if(r.heap.family!=KUI_VMU_NATIVE_HEAP_ARENA || native_cache_dual_lease(package)!=r.call.entry_bytes) {
            if(log)log("Native reader: the reviewed record's place is not this reader's");
            return NATIVE_CACHE_UNSUPPORTED;
        }
    } else if(r.heap.family==KUI_VMU_NATIVE_HEAP_ARENA || !r.heap.initializer_slot) {
        if(log)log("Native reader: the reviewed record has no SDK initializer to follow");
        return NATIVE_CACHE_UNSUPPORTED;
    }
    if(!kui_vmu_native_cache_seed_fill((uint8_t *)package->data+slot,KUI_VMU_NATIVE_CACHE_SEED_BYTES,
        row->wire,sizeof(row->wire)))return NATIVE_CACHE_SKIPPED;
    if(log)log("Native VMU mapping: reviewed record; the stage checks the image");
    return NATIVE_CACHE_READY;
}
#else
#define NATIVE_LARGE_ROWS_PARAMS
#define NATIVE_LARGE_ROWS_ARGS
#endif
/* A program K-UI cannot hold whole is read once, in pieces, as the launch
 * reads it for its CRC anyway. That pass proves the CRC and looks for the
 * Maple discovery's witness. Without one the combined module's stage would
 * stop, and the preflight says so. With one the rest of the check needs the
 * whole program: the answer is "unchecked", and the launcher does not start
 * a Background reader for it. (Started unchecked, as it was until K-UI
 * 53a33ec708ab, the module's stage ran the check with Virtual VMU Off and
 * stopped at storage start with it On, for want of a prepared card:
 * vmu_native_persist_stage.inc.) A piece that cannot be read gives no
 * answer and no CRC either; the launch's own CRC pass then reports the
 * sector. */
static enum native_cache_result native_cache_scan_large(const struct kui_game_image *image,
    const struct kui_retail_manifest *map,kui_log_fn log,kui_cancel_fn cancel,
    struct native_cache_source_proof *source_proof NATIVE_LARGE_ROWS_PARAMS) {
    enum {PIECE_SECTORS=16,KEEP=1024};
    _Static_assert(KEEP>=NATIVE_WITNESS_BEFORE+NATIVE_WITNESS_AFTER+2u && !(KEEP&1),
        "a site at a piece's edge keeps its whole reach");
    /* A piece is read to data+KEEP. The SD reader's direct block reads go
     * by the destination's 32-byte alignment; a kept span that is a whole
     * number of 512-byte blocks leaves it as the allocation's own, as in
     * the launch's CRC pass this read stands for. */
    _Static_assert(!(KEEP%512),"a piece's destination keeps the allocation's alignment");
    uint8_t *data=malloc((size_t)KEEP+PIECE_SECTORS*2048u);
    if(!data)return NATIVE_CACHE_SKIPPED;
    if(log)log("Native reader: %u-byte program is too large to hold; reading in pieces",map->boot_bytes);
    enum native_cache_result result=NATIVE_CACHE_SKIPPED;
    uint32_t crc=0u,base=0u,have=0u,next=0u,done=0u,lba=map->boot_lba;
    bool found=false;
#if defined(KUI_NATIVE_LARGE_ROWS) && KUI_NATIVE_LARGE_ROWS
    /* N1: a reviewed row for this size; the same pass then hashes it. */
    const struct native_large_row *row=native_large_row_find(package,true,map->boot_bytes);
    struct kui_sha256 sha;
    if(row)kui_sha256_init(&sha);
#endif
    while(done<map->boot_bytes) {
        if(native_cache_cancelled(cancel)) {result=NATIVE_CACHE_CANCELLED;goto finished;}
        uint32_t take=map->boot_bytes-done;
        if(take>PIECE_SECTORS*2048u)take=PIECE_SECTORS*2048u;
        const uint32_t count=(take+2047u)/2048u;
        enum kui_game_result read=kui_game_image_read(image,lba,count,KUI_GAME_SECTOR_MODE1,
            data+have,(size_t)count*2048u);
        if(read!=KUI_GAME_OK) {
            if(read==KUI_GAME_CANCELLED || native_cache_cancelled(cancel))result=NATIVE_CACHE_CANCELLED;
            goto finished;
        }
        crc=kui_crc32(crc,data+have,take);
#if defined(KUI_NATIVE_LARGE_ROWS) && KUI_NATIVE_LARGE_ROWS
        if(row)kui_sha256_update(&sha,data+have,take);
#endif
        have+=take;done+=take;lba+=count;
        if(!found)found=native_witness_search(data,base,have,map->boot_bytes,&next);
        if(have>KEEP) {memmove(data,data+have-KEEP,KEEP);base+=have-KEEP;have=KEEP;}
    }
    if(native_cache_cancelled(cancel)) {result=NATIVE_CACHE_CANCELLED;goto finished;}
    source_proof->crc_known=true;source_proof->crc32=crc;
#if defined(KUI_NATIVE_LARGE_ROWS) && KUI_NATIVE_LARGE_ROWS
    if(row) {
        uint8_t digest[32];kui_sha256_digest(&sha,digest);
        if(crc==row->crc && !memcmp(digest,row->sha256,32u)) {
            /* The whole program was read and hashed: its proof is complete. */
            source_proof->complete=true;memcpy(source_proof->sha256,digest,32u);
            result=native_cache_large_admit(row,map,package,slot,dual_lease,log);
            goto finished;
        }
        if(log)log("Native reader: this %u-byte program is not the reviewed one",map->boot_bytes);
    }
#endif
    if(found) {
        if(log)log("Native reader: the SDK's Maple code is in it; the full check needs it whole");
        result=NATIVE_CACHE_UNCHECKED;
    } else {
        if(log)log("Native reader: the SDK's Maple code is not in it; the stage would stop");
        result=NATIVE_CACHE_UNSUPPORTED;
    }
finished:
    free(data);return result;
}
#if defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS && KUI_NATIVE_ZERO_TAIL && KUI_NATIVE_EXIT_RULES
/* These ordinary allocator calls run on another stack. Only a reviewed
 * whole image may propose a prefix. Prove the marker, incoming references
 * and exact zero span again, including in the reader at launch. */
static bool native_cache_f3_extent(const void *boot,size_t bytes,const uint8_t digest[32],
    size_t *cut) {
    static const struct {uint32_t size; uint8_t digest[32];} images[]={
        /* 131-T40602N-CENTIPEDE */
        {3332420u,{
            0x02,0xc3,0xa4,0xd1,0x1a,0xb7,0x81,0x4e,
            0x42,0xbd,0xb0,0xd9,0xde,0x08,0x6b,0x4a,
            0x33,0x0b,0xc0,0xf1,0xe7,0x3f,0x3a,0xb4,
            0x1b,0x52,0xb0,0x1e,0xbb,0xaf,0xad,0x2e}},
        /* 1432-T36809D-50-WALT-DISNEY-WORLD-QUEST-MAGICAL-RACING-TOUR */
        {2510468u,{
            0x90,0xfa,0x5c,0xec,0xff,0x68,0x30,0xa2,
            0x3f,0xfa,0x87,0x61,0x26,0x96,0xb8,0x2a,
            0x38,0x2f,0xb6,0x2c,0x5e,0xbb,0x66,0xdc,
            0x9f,0x59,0xcd,0x2e,0xd1,0xac,0x8d,0x2c}},
        /* 1433-T36804N-WALT-DISNEY-WORLD-QUEST-MAGICAL-RACING-TOUR */
        {2510340u,{
            0xed,0x5b,0xc9,0xd0,0xa2,0xa1,0x91,0x4a,
            0x77,0xcb,0x90,0xa9,0x89,0x64,0x2c,0xe3,
            0x83,0x80,0x8f,0x86,0x39,0x36,0x2f,0xc2,
            0x9d,0x63,0xa2,0xa2,0x40,0x73,0xe6,0xdb}}
    };
    for(size_t i=0;i<sizeof(images)/sizeof(images[0]);i++) {
        if(bytes!=images[i].size || memcmp(digest,images[i].digest,32u)!=0)continue;
        if(!kui_vmu_native_program_zero_tail(boot,bytes,KUI_RETAIL_EXEC_ADDRESS,bytes-131044u))
            return false;
        *cut=bytes-131044u;
        return true;
    }
    return false;
}
#endif
#if KUI_PACK_ROUTE
/* A pack disc's first program is asked only for what the standalone New
 * reader needs; set for that one call. */
static bool native_cache_standalone_only;
#endif
static enum native_cache_result native_cache_prepare_repeat(const struct kui_game_image *image,
    const struct kui_retail_manifest *map,bool native,uint32_t options,bool patched,
    struct kui_runtime_image *package,const char *source_root,bool allow_persistent_cache,kui_log_fn log,kui_cancel_fn cancel,
    struct native_cache_source_proof *source_proof,bool *standalone,struct native_repeat_record **pending) {
    if(pending)*pending=NULL;
    if(source_proof)*source_proof=(struct native_cache_source_proof){0};
    if(standalone)*standalone=false;
    size_t dual_at=0u;
    const bool dual=map && package && package->data &&
        kui_native_dual_reader_valid(map->reader,map->storage_transport) &&
        options==map->reader &&
        native_cache_dual_find(package,&dual_at)==1;
    /* The lease the combined module's stage takes, from its descriptor. */
    const uint32_t dual_lease=dual?kui_native_dual_u32((const uint8_t *)package->data+dual_at+24u):0u;
    if(!native_cache_source_eligible(image,map,native,options,patched,package,dual))
        return NATIVE_CACHE_SKIPPED;
    size_t slot=kui_vmu_native_cache_seed_find(package->data,package->info.payload_bytes);
    if(slot==SIZE_MAX) return NATIVE_CACHE_SKIPPED;
    kui_smash_launch_timing_phase(KUI_SMASH_UI_MDE_READ_HASH);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_MDE_BYTES,map->boot_bytes);
    if(native_cache_cancelled(cancel)) return NATIVE_CACHE_CANCELLED;
    const uint32_t boot_sectors=(map->boot_bytes+2047u)/2048u;
    const size_t boot_capacity=(size_t)boot_sectors*2048u;
    uint8_t *boot=KUI_NATIVE_CACHE_BOOT_ALLOC(boot_capacity);
    if(!boot && native_cache_release_memory) {
        void (*release)(void)=native_cache_release_memory;native_cache_release_memory=NULL;
        if(log)log("Native reader: %u-byte program does not fit; freeing the menu music",map->boot_bytes);
        release();
        boot=KUI_NATIVE_CACHE_BOOT_ALLOC(boot_capacity);
    }
    struct native_cache_workspace *work=malloc(sizeof(*work));
    if(!boot || !work) {
        const bool too_large=!boot;
        free(work);free(boot);
        /* Only for a combined module, and only where the launch reads the
         * program for its CRC in any case. */
        return too_large && dual && source_proof?
            native_cache_scan_large(image,map,log,cancel,source_proof NATIVE_LARGE_ROWS_ARGS):NATIVE_CACHE_SKIPPED;
    }
    enum native_cache_result result=NATIVE_CACHE_SKIPPED;
    struct native_repeat_record *repeat=NULL;
    uint8_t repeat_key[32];
    bool hit=false;
#if KUI_NATIVE_EXIT_RULES
    /* The data-word proof (docs/cdda-data-word-proof.md) runs where the exit
     * rules may run and K-UI's switch is on. Its reader has no virtual card,
     * so neither saved-proof writer (Virtual VMU On) ever sees its result. */
    const uint32_t exit_rules=kui_native_exit_rules_allowed(package->data,package->info.payload_bytes,dual);
    const bool proof_allowed=KUI_NATIVE_DATA_WORD_PROOF && exit_rules && !allow_persistent_cache;
    bool proof=false;uint8_t proof_key[32];
    /* The reviewed start-up pool rows (docs/cdda-f1-pool-table.md, 7.4):
     * where the data-word proof may run (the CD music reader, Virtual VMU
     * Off) and K-UI's switch is on. A row record is one through the proof
     * whose program is listed; it has a key of its own. */
    const bool rows_allowed=KUI_NATIVE_START_ROWS && proof_allowed;
    bool start_row=false;uint8_t row_key[32];
#if defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
    /* The zero-tail rows (docs/cdda-f1-later-round-1-spec.md 3.5): where
     * the rows may run and the reader publishes bit 26. */
    const bool zero_tail=rows_allowed &&
        kui_native_zero_tail_allowed(package->data,package->info.payload_bytes,dual);
    bool tail_row=false;
#endif
#endif
#if KUI_NATIVE_LAYOUT_RULES
    /* A record whose layout came from a rule pass, and the rule. */
    uint32_t layout_rule=0u;uint8_t rule_key[32];
    /* Layout rules D3 and D4 (docs/cdda-groups-b-d-after-e1-study.md, "The
     * spec", commits 8 and 9): only the CD music reader that publishes bit
     * 30, only with Virtual VMU Off. */
    const bool layout_unaligned=kui_native_layout_unaligned_allowed(package->data,package->info.payload_bytes,dual) &&
        !allow_persistent_cache;
#endif
#if NATIVE_REPEAT_HEAP_V201
    /* syMalloc2.01 (docs/cdda-e1-allocator-spec.md 3.2): only the CD music
     * reader that publishes bit 31, only with Virtual VMU Off. */
    const bool heap_v201=kui_native_heap_v201_allowed(package->data,package->info.payload_bytes,dual) &&
        !allow_persistent_cache;
    uint8_t heap_v201_key[32];
#endif
#if NATIVE_REPEAT_EARLY_SDK
    /* pd 1.09 (docs/cdda-early-sdk-spec.md 3.4): only the CD music reader
     * that publishes bit 29, only with Virtual VMU Off. */
    const bool early_sdk=kui_native_early_sdk_allowed(package->data,package->info.payload_bytes,dual) &&
        !allow_persistent_cache;
    uint8_t early_sdk_key[32];
#endif
#if NATIVE_REPEAT_PD107
    /* pd 1.07 (docs/cdda-early-sdk-pd107-spec.md 3.6): only the CD music
     * reader that publishes bit 28, only with Virtual VMU Off. A builder
     * flag, not a rule bit. */
    const bool pd107=kui_native_pd107_allowed(package->data,package->info.payload_bytes,dual) &&
        !allow_persistent_cache;
    /* pd 1.07's RAM-end tolerance (docs/cdda-early-sdk-pd107-round-3-spec.md
     * 3.4): also bit 27, so bits 28 and 27, the combined reader and Virtual
     * VMU Off. */
    const bool ram_end=kui_native_pd107_ram_end_allowed(package->data,package->info.payload_bytes,dual) &&
        pd107;
    uint8_t pd107_key[32];
#endif
    /* One SHA-256 pass over the executable also keeps resumable 64 KiB
     * states, so the proved program prefix needs at most 64 KiB more hashing
     * instead of a second pass over the whole executable. */
    uint8_t image_hash[32];struct kui_sha256_prefix image_marks={0};
    uint32_t source_crc=0u;
    if(log)log("Native VMU mapping: reading %u executable bytes",map->boot_bytes);
    KUI_SMASH_TIME_SPAN(source_read,KUI_SMASH_UI_EXEC_READ);
    enum kui_game_result read=kui_game_image_read(image,map->boot_lba,boot_sectors,
        KUI_GAME_SECTOR_MODE1,boot,boot_capacity);
    KUI_SMASH_TIME_END(source_read);
    if(read!=KUI_GAME_OK) {
        if(read==KUI_GAME_CANCELLED || native_cache_cancelled(cancel)) result=NATIVE_CACHE_CANCELLED;
        goto finished;
    }
    if(native_cache_cancelled(cancel)) {result=NATIVE_CACHE_CANCELLED;goto finished;}
#if KUI_NATIVE_SCAN_INDEX
    /* The scan index (docs/kui-launch-prep-speed-spec.md 3): built at the
     * first converted scan of this buffer, freed at finished. */
    kui_native_scan_index_attach(boot,map->boot_bytes);
#endif
    kui_smash_launch_timing_metric(KUI_SMASH_UI_EXEC_SOURCE_BYTES,map->boot_bytes);
#if KUI_PACK_ROUTE
    if(native_cache_standalone_only) {
        if(source_proof) {source_proof->crc_known=true;source_proof->crc32=kui_crc32(0u,boot,map->boot_bytes);}
        native_cache_standalone(boot,map,standalone);
        goto finished;
    }
#endif
    KUI_SMASH_TIME_SPAN(source_sha,KUI_SMASH_UI_EXEC_SHA);
    kui_sha256_prefix_hash(&image_marks,boot,map->boot_bytes,image_hash);
    KUI_SMASH_TIME_END(source_sha);
    kui_smash_launch_timing_add(KUI_SMASH_UI_EXEC_SHA_BYTES,map->boot_bytes);
    KUI_SMASH_TIME_SPAN(source_crc_time,KUI_SMASH_UI_EXEC_CRC);
    if(source_proof)source_crc=kui_crc32(source_crc,boot,map->boot_bytes);
    KUI_SMASH_TIME_END(source_crc_time);
    if(source_proof) {source_proof->complete=true;source_proof->crc32=source_crc;memcpy(source_proof->sha256,image_hash,32u);}
#if defined(KUI_NATIVE_DIRECT_TAIL) && KUI_NATIVE_DIRECT_TAIL
    const struct kui_native_direct_tail *direct_tail=proof_allowed && !native_cache_cart_route &&
        kui_native_direct_tail_allowed(package->data,package->info.payload_bytes,dual)?
        kui_native_direct_tail_image(map->boot_bytes,image_hash):NULL;
    /* File size and CRC select a candidate. Before looking up any record
     * require its whole program's SHA-256, including the six-byte suffix. */
    if(native_cache_exp_route && !direct_tail) {result=NATIVE_CACHE_UNSUPPORTED;goto finished;}
#endif
#if defined(KUI_NATIVE_LARGE_ROWS) && KUI_NATIVE_LARGE_ROWS
    /* A reviewed record for a program held whole (docs/cdda-stunt-gp-study.md
     * 6.3): the same row, readers and gates as for one read in pieces. Only
     * with Virtual VMU Off, as every record a CD music reader proves. */
    if(source_proof && !allow_persistent_cache) {
        const struct native_large_row *pinned=native_large_row_find(package,dual,map->boot_bytes);
        if(pinned && source_crc==pinned->crc && !memcmp(image_hash,pinned->sha256,32u)) {
            result=native_cache_large_admit(pinned,map,package,slot,dual_lease,log);
            goto finished;
        }
    }
#endif
    if(pending && !native_cache_source_conflict(source_root) &&
       !native_cache_in_tree(source_root,"/kui/gmcache")) {
        repeat=malloc(sizeof(*repeat));
        if(repeat) {
            native_repeat_key(repeat_key,image_hash,map,package,dual
#if KUI_NATIVE_EXIT_RULES
                ,false,false
#endif
#if KUI_NATIVE_LAYOUT_RULES
                ,0u
#endif
#if NATIVE_REPEAT_HEAP_V201
                ,false
#endif
                );
            kui_smash_launch_timing_phase(KUI_SMASH_UI_MDE_PROOF);
            KUI_SMASH_TIME_SPAN(repeat_replay,KUI_SMASH_UI_SDK_REPLAY);
#if KUI_NATIVE_EXIT_RULES
            /* A listed program's record can only be a row record: the card
             * is asked for the row keys only, in place of the reads below.
             * The whole file's size and hash: a row's extent is its file. */
            const bool row_image=rows_allowed &&
                kui_vmu_native_heap_start_row_image(image_hash,map->boot_bytes);
#if KUI_NATIVE_GMCACHE_LIST
            /* K2: list the folder once only where more than one name can
             * be asked; a one-name route does exactly today's I/O. */
            {
                bool several=row_image || proof_allowed;
#if NATIVE_REPEAT_HEAP_V201
                several=several || heap_v201;
#endif
#if NATIVE_REPEAT_EARLY_SDK
                several=several || early_sdk;
#endif
#if NATIVE_REPEAT_PD107
                several=several || pd107;
#endif
                if(several)native_repeat_list();
            }
#endif
#if KUI_NATIVE_MH2_LAYOUT && KUI_NATIVE_MH2_WRAPPER
            if(row_image && kui_vmu_native_heap_mh2_image(image_hash,map->boot_bytes)) {
                native_repeat_key(row_key,image_hash,map,package,dual,true,true,KUI_VMU_NATIVE_LAYOUT_RULE_D11
#if NATIVE_REPEAT_HEAP_V201
                    ,false
#endif
                    );
                proof=hit=native_repeat_read(repeat,row_key,boot,map,package,dual,&image_marks,image_hash,work);
                if(hit)layout_rule=KUI_VMU_NATIVE_LAYOUT_RULE_D11;
            } else
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
            if(row_image && kui_native_pool_buffers_image(map->boot_bytes,image_hash)) {
                native_repeat_key(row_key,image_hash,map,package,dual,true,true,KUI_VMU_NATIVE_LAYOUT_RULE_D16
#if NATIVE_REPEAT_HEAP_V201
                    ,false
#endif
                    );
                proof=hit=native_repeat_read(repeat,row_key,boot,map,package,dual,&image_marks,image_hash,work);
                if(hit)layout_rule=KUI_VMU_NATIVE_LAYOUT_RULE_D16;
            } else
#endif
            if(row_image) {
                /* Not read: the key a record through the data-word proof
                 * would be stored under if the builder gave no row. */
                native_repeat_key(proof_key,image_hash,map,package,dual,true,false
#if KUI_NATIVE_LAYOUT_RULES
                    ,0u
#endif
#if NATIVE_REPEAT_HEAP_V201
                    ,false
#endif
                    );
                native_repeat_key(row_key,image_hash,map,package,dual,true,true
#if KUI_NATIVE_LAYOUT_RULES
                    ,0u
#endif
#if NATIVE_REPEAT_HEAP_V201
                    ,false
#endif
                    );
                proof=hit=native_repeat_read(repeat,row_key,boot,map,package,dual,&image_marks,image_hash,work);
#if KUI_NATIVE_LAYOUT_RULES
                /* Then with each layout rule this reader may use, in the
                 * order of the reads below. */
                static const uint32_t row_rules[]={KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D1,
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
                    /* D9 (docs/cdda-group-e-round-1-spec.md 3.4), for every reader. */
                    KUI_VMU_NATIVE_LAYOUT_RULE_D9,KUI_VMU_NATIVE_LAYOUT_RULE_D3,KUI_VMU_NATIVE_LAYOUT_RULE_D4};
                for(unsigned r=0;!hit && r<(layout_unaligned?5u:3u);r++) {
#else
                    KUI_VMU_NATIVE_LAYOUT_RULE_D3,KUI_VMU_NATIVE_LAYOUT_RULE_D4};
                for(unsigned r=0;!hit && r<(layout_unaligned?4u:2u);r++) {
#endif
                    native_repeat_key(row_key,image_hash,map,package,dual,true,true,row_rules[r]
#if NATIVE_REPEAT_HEAP_V201
                        ,false
#endif
                        );
                    if(native_repeat_read(repeat,row_key,boot,map,package,dual,&image_marks,image_hash,work)) {
                        proof=hit=true;layout_rule=row_rules[r];
                    }
                }
#endif
            }
#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && KUI_NATIVE_ZERO_TAIL_STORE
            /* Try the prefix record before the ordinary keys. Failed
             * replays fall through to the same cold path as a miss. */
            else if(zero_tail && kui_vmu_native_heap_start_row_whole(map->boot_bytes)) {
                static const uint32_t rules[]={0u,KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D1,
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
                    /* D9 (docs/cdda-group-e-round-1-spec.md 0, 3.4): a stored
                     * zero-tail row record may have its layout from D9. */
                    KUI_VMU_NATIVE_LAYOUT_RULE_D9,KUI_VMU_NATIVE_LAYOUT_RULE_D3,KUI_VMU_NATIVE_LAYOUT_RULE_D4};
                for(unsigned r=0;r<(layout_unaligned?6u:4u);r++) {
#else
                    KUI_VMU_NATIVE_LAYOUT_RULE_D3,KUI_VMU_NATIVE_LAYOUT_RULE_D4};
                for(unsigned r=0;r<(layout_unaligned?5u:3u);r++) {
#endif
                    uint8_t tail_key[32];
                    native_repeat_key(row_key,image_hash,map,package,dual,true,true,rules[r],false);
                    native_repeat_tail_key(tail_key,row_key);
                    if(!native_repeat_read(repeat,tail_key,boot,map,package,dual,&image_marks,image_hash,work))
                        continue;
                    if(!kui_vmu_native_heap_start_row_prefix(map->boot_bytes,work->resolution.driver.image_sha256,
                        work->resolution.driver.image_bytes)) continue;
                    proof=hit=tail_row=true;
                    layout_rule=rules[r];
                    break;
                }
            }
            if(!row_image && !hit)
#else
            if(!row_image)
#endif
#endif
            hit=native_repeat_read(repeat,repeat_key,boot,map,package,dual,&image_marks,image_hash,work);
#if KUI_NATIVE_EXIT_RULES
            /* Then a record stored through the data-word proof, under its
             * own key; a K-UI without the proof never reads it. */
            if(!hit && proof_allowed && !row_image) {
                native_repeat_key(proof_key,image_hash,map,package,dual,true,false
#if KUI_NATIVE_LAYOUT_RULES
                    ,0u
#endif
#if NATIVE_REPEAT_HEAP_V201
                    ,false
#endif
                    );
                proof=hit=native_repeat_read(repeat,proof_key,boot,map,package,dual,&image_marks,image_hash,work);
            }
#endif
#if KUI_NATIVE_LAYOUT_RULES
            /* Then a record whose layout came from a rule, under its rule's
             * key; a K-UI without the rules never reads it. D3's and D4's
             * keys are read only where K-UI allows them for this reader. */
            static const uint32_t layout_rules[]={KUI_VMU_NATIVE_LAYOUT_RULE_D2,KUI_VMU_NATIVE_LAYOUT_RULE_D1,
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
                KUI_VMU_NATIVE_LAYOUT_RULE_D9,KUI_VMU_NATIVE_LAYOUT_RULE_D3,KUI_VMU_NATIVE_LAYOUT_RULE_D4};
            const unsigned layout_rule_count=layout_unaligned?5u:3u;
#else
                KUI_VMU_NATIVE_LAYOUT_RULE_D3,KUI_VMU_NATIVE_LAYOUT_RULE_D4};
            const unsigned layout_rule_count=layout_unaligned?4u:2u;
#endif
            for(unsigned r=0;!hit && proof_allowed && !row_image && r<layout_rule_count;r++) {
                native_repeat_key(rule_key,image_hash,map,package,dual,true,false,layout_rules[r]
#if NATIVE_REPEAT_HEAP_V201
                    ,false
#endif
                    );
                if(native_repeat_read(repeat,rule_key,boot,map,package,dual,&image_marks,image_hash,work)) {
                    hit=true;layout_rule=layout_rules[r];
                }
            }
#endif
#if NATIVE_REPEAT_HEAP_V201
            /* Then a syMalloc2.01 record under its own key, and with the
             * data-word proof under that key with the proof's text too. A
             * K-UI that does not allow the rule never reads either. */
            if(!hit && heap_v201 && !row_image) {
                native_repeat_key(heap_v201_key,image_hash,map,package,dual,false,false,0u,true);
                hit=native_repeat_read(repeat,heap_v201_key,boot,map,package,dual,&image_marks,image_hash,work);
            }
            if(!hit && heap_v201 && proof_allowed && !row_image) {
                native_repeat_key(heap_v201_key,image_hash,map,package,dual,true,false,0u,true);
                proof=hit=native_repeat_read(repeat,heap_v201_key,boot,map,package,dual,&image_marks,image_hash,work);
            }
#endif
#if NATIVE_REPEAT_EARLY_SDK
            /* Then a pd 1.09 record under its own key, and with the
             * data-word proof under that key with the proof's text too. A
             * K-UI that does not allow it for this reader never reads either. */
            if(!hit && early_sdk && !row_image) {
                native_repeat_key_text(early_sdk_key,image_hash,map,package,dual,false,false,0u,false,true
                    NATIVE_REPEAT_PD107_ARG(false));
                hit=native_repeat_read(repeat,early_sdk_key,boot,map,package,dual,&image_marks,image_hash,work);
            }
            if(!hit && early_sdk && proof_allowed && !row_image) {
                native_repeat_key_text(early_sdk_key,image_hash,map,package,dual,true,false,0u,false,true
                    NATIVE_REPEAT_PD107_ARG(false));
                proof=hit=native_repeat_read(repeat,early_sdk_key,boot,map,package,dual,&image_marks,image_hash,work);
            }
#endif
#if NATIVE_REPEAT_PD107
            /* Then a pd 1.07 record under its own key, and with the
             * data-word proof under that key with the proof's text too. A
             * K-UI that does not allow it for this reader never reads either. */
            if(!hit && pd107 && !row_image) {
                native_repeat_key_text(pd107_key,image_hash,map,package,dual,false,false,0u,false,false,true);
                hit=native_repeat_read(repeat,pd107_key,boot,map,package,dual,&image_marks,image_hash,work);
            }
            if(!hit && pd107 && proof_allowed && !row_image) {
                native_repeat_key_text(pd107_key,image_hash,map,package,dual,true,false,0u,false,false,true);
                proof=hit=native_repeat_read(repeat,pd107_key,boot,map,package,dual,&image_marks,image_hash,work);
            }
#endif
#if defined(KUI_NATIVE_DIRECT_TAIL) && KUI_NATIVE_DIRECT_TAIL
            /* Recheck both the whole-file authority and the exact prefix.
             * A stale or inconsistent record takes the ordinary cold path. */
            if(hit && (direct_tail || (work->resolution.heap.family==KUI_VMU_NATIVE_HEAP_DIRECT32 &&
               map->boot_bytes-work->resolution.driver.image_bytes==KUI_DIRECT_TAIL_BYTES)) &&
               (!kui_native_direct_tail_record(direct_tail,&work->resolution) || proof!=direct_tail->proof)) {
                hit=proof=start_row=false;
#if KUI_NATIVE_LAYOUT_RULES
                layout_rule=0u;
#endif
            }
#endif
            KUI_SMASH_TIME_END(repeat_replay);
            if(hit) {
                kui_smash_launch_timing_metric(KUI_SMASH_UI_PROGRAM_BYTES,work->resolution.driver.image_bytes);
                kui_smash_launch_timing_metric(KUI_SMASH_UI_CACHE_HIT,1u);
#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && KUI_NATIVE_ZERO_TAIL_STORE
                if(log && tail_row)log("Native reader: reviewed zero tail; executable %u of %u bytes",
                    (unsigned)work->resolution.driver.image_bytes,(unsigned)map->boot_bytes);
#endif
                if(log)log("Native reader mapping: reused proof for the verified executable and reader");
                goto admit;
            }
        }
    }
    kui_smash_launch_timing_phase(KUI_SMASH_UI_MDE_EXTENT);
    /* The cache filename binds the complete source read above. Its record
     * describes only the caller-proven live program, matching stage replay.
     * Do not shorten a source based on a cached record or an arbitrary tail. */
    size_t program_bytes;
    if(log)log("Native VMU mapping: validating executable lifetime extent");
    KUI_SMASH_TIME_SPAN(program_extent,KUI_SMASH_UI_PROGRAM_EXTENT);
    bool extent_valid=kui_vmu_native_program_extent(boot,map->boot_bytes,KUI_RETAIL_EXEC_ADDRESS,&program_bytes);
    KUI_SMASH_TIME_END(program_extent);
    /* The combined module's stage runs this same complete check on the
     * loaded executable and stops after the bootstrap where it fails. The
     * launcher says so before the launch instead. A read that failed, a
     * module without a seed or a launch that is not eligible gave no answer
     * and still leaves the decision to the stage. */
    if(!extent_valid) {
        if(dual) {
            if(log)log("Native reader: executable extent not proved; the stage would stop");
            result=NATIVE_CACHE_UNSUPPORTED;
        }
        goto finished;
    }
#if KUI_NATIVE_EXIT_RULES && defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
    /* A listed file's executable is its row's prefix: the rest is the
     * start-up stack's empty memory, which the game's own pool covers from
     * the prefix's end (docs/cdda-f1-later-round-1-spec.md 3.5). Only the
     * whole file, as today's proof gave it, is looked up. */
    if(zero_tail && program_bytes==map->boot_bytes) {
        size_t cut;
#if defined(KUI_NATIVE_ZERO_TAIL_MARKS) && KUI_NATIVE_ZERO_TAIL_MARKS
        /* docs/cdda-s2-prefix-sha-spec.md 3.3: the prefix's SHA-256 from
         * the marks of the pass above, at most 64 KiB more. */
        if(kui_vmu_native_heap_start_row_extent(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,&image_marks,&cut)) {
#else
        if(kui_vmu_native_heap_start_row_extent(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,&cut)) {
#endif
            if(log)log("Native reader: reviewed zero tail; executable %u of %u bytes",(unsigned)cut,
                (unsigned)program_bytes);
            program_bytes=cut;tail_row=true;
        }
#if defined(KUI_NATIVE_F3_TAILS) && KUI_NATIVE_F3_TAILS
        /* Require at least the Re-Volt reader generation in addition to
         * the zero-tail contract. Do not create a start-row cache entry
         * for a call proved by the ordinary discovery path. */
        else if(KUI_NATIVE_F3_ALLOWED && !allow_persistent_cache && kui_native_reader_uses_sdk(map->reader) &&
                (kui_native_exit_rules_published(package->data,package->info.payload_bytes)&
                    (KUI_NATIVE_EARLY_P2_FORM3_BIT|KUI_NATIVE_F3_BIT))==
                    (KUI_NATIVE_EARLY_P2_FORM3_BIT|KUI_NATIVE_F3_BIT) &&
                native_cache_f3_extent(boot,program_bytes,image_hash,&cut)) {
            if(log)log("Native reader: reviewed F3 stack; executable %u of %u bytes",
                (unsigned)cut,(unsigned)program_bytes);
            program_bytes=cut;tail_row=true;
        }
#endif
    }
#endif
#if defined(KUI_NATIVE_DIRECT_TAIL) && KUI_NATIVE_DIRECT_TAIL
    if(direct_tail && program_bytes==map->boot_bytes &&
       kui_vmu_native_program_direct_tail(boot,program_bytes,image_hash)) {
        program_bytes-=KUI_DIRECT_TAIL_BYTES;
        if(log)log("Native reader: reviewed DIRECT32 suffix; executable %u of %u bytes",
            (unsigned)program_bytes,(unsigned)map->boot_bytes);
    }
#endif
    kui_smash_launch_timing_metric(KUI_SMASH_UI_PROGRAM_BYTES,program_bytes);
    kui_smash_launch_timing_phase(KUI_SMASH_UI_MDE_PROOF);
    char path[120],hex[65];
    for(unsigned i=0;i<32u;i++) snprintf(hex+2u*i,3u,"%02x",image_hash[i]);
    int length=snprintf(path,sizeof(path),"0:/KUI/VMU/native-cache/v%u/%s.nvr",
        KUI_VMU_NATIVE_RESOLUTION_DETECTOR_EPOCH,hex);
    if(length<0 || (size_t)length>=sizeof(path)) goto finished;
    /* VMU Off never searches or creates the VMU tree. Background still
     * receives the complete proof built from the selected executable in RAM. */
    bool disk=allow_persistent_cache && !native_cache_source_conflict(source_root);
    /* This copied digest is explicitly trusted local configuration. It is
     * kept separate from the record, never passed as an aliased self-hash. */
    if(log)log("Native VMU mapping: checking saved proof");
    KUI_SMASH_TIME_SPAN(replay_time,KUI_SMASH_UI_SDK_REPLAY);
    hit=disk && native_cache_file_read(path,work->wire) &&
        kui_vmu_native_resolution_cache_record_digest(work->wire,sizeof(work->wire),work->digest);
    if(hit)hit=native_cache_replay_program(boot,map->boot_bytes,program_bytes,
        &image_marks,image_hash,work);
    KUI_SMASH_TIME_END(replay_time);
    kui_smash_launch_timing_metric(KUI_SMASH_UI_CACHE_HIT,hit?1u:0u);
    if(!hit) {
        if(native_cache_cancelled(cancel)) {result=NATIVE_CACHE_CANCELLED;goto finished;}
        if(log)log("Native VMU mapping: scanning SDK families");
        KUI_SMASH_TIME_SPAN(discover_time,KUI_SMASH_UI_SDK_DISCOVERY);
#if KUI_NATIVE_EXIT_RULES
        /* The exit rules (docs/cdda-group-b-exit-study.md, "Round 1's spec"):
         * for a combined reader that publishes their record, the builder
         * runs the exit check a second time where today's check fails, with
         * the rules the module accepts and K-UI knows. With no bit this is
         * the call below. */
#if KUI_NATIVE_LAYOUT_RULES
        /* With the proof's bit the builder also runs the layout rules'
         * passes (docs/cdda-groups-c-d-study.md, Round D-1). */
#if NATIVE_REPEAT_HEAP_V201
        /* And with the reader's bit 31 the syMalloc2.01 scan, as its own
         * argument (docs/cdda-e1-allocator-spec.md 3.2). With its bit 30,
         * layout rule D3's and D4's passes as well (round 3). */
        bool resolved=kui_vmu_native_resolution_cache_build_heap(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,
            work->wire,sizeof(work->wire),&work->resolution,&image_marks,
            exit_rules|(proof_allowed?KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF:0u)|
            (rows_allowed?KUI_VMU_NATIVE_RESOLUTION_START_ROWS:0u)|
            (layout_unaligned?KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED:0u)
#if NATIVE_REPEAT_EARLY_SDK
            /* And with the reader's bit 29 the pd 1.09 driver, where the
             * layout proof finds none (docs/cdda-early-sdk-spec.md 3.4). */
            |(early_sdk?KUI_VMU_NATIVE_RESOLUTION_EARLY_SDK:0u)
#endif
#if NATIVE_REPEAT_PD107
            /* And with the reader's bit 28 the pd 1.07 driver and syMalloc
             * 1.01, where both above find none
             * (docs/cdda-early-sdk-pd107-spec.md 3.6). */
            |(pd107?KUI_VMU_NATIVE_RESOLUTION_PD107:0u)
#endif
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
            /* And on the B1 reader's route its arena table, before any
             * allocator scan (docs/cdda-b1-build-spec.md 4). */
            |(native_cache_b1_route?KUI_VMU_NATIVE_RESOLUTION_B1_ARENA:0u)
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
            /* And on the pd 2.02 reader's route its driver, where every one
             * above finds none (docs/cdda-cleopatra-study.md 4.4). */
            |(native_cache_pd202_route?KUI_VMU_NATIVE_RESOLUTION_PD202:0u)
#endif
            ,&proof,&layout_rule,heap_v201);
#else
        bool resolved=kui_vmu_native_resolution_cache_build_layout(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,
            work->wire,sizeof(work->wire),&work->resolution,&image_marks,
            exit_rules|(proof_allowed?KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF:0u)|
            (rows_allowed?KUI_VMU_NATIVE_RESOLUTION_START_ROWS:0u)|
            (layout_unaligned?KUI_VMU_NATIVE_RESOLUTION_LAYOUT_UNALIGNED:0u),&proof,&layout_rule);
#endif
#else
        bool resolved=kui_vmu_native_resolution_cache_build_proof(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,
            work->wire,sizeof(work->wire),&work->resolution,&image_marks,
            exit_rules|(proof_allowed?KUI_VMU_NATIVE_RESOLUTION_DATA_WORD_PROOF:0u)|
            (rows_allowed?KUI_VMU_NATIVE_RESOLUTION_START_ROWS:0u),&proof);
#endif
#else
        bool resolved=kui_vmu_native_resolution_cache_build_prefixed(boot,program_bytes,KUI_RETAIL_EXEC_ADDRESS,
            work->wire,sizeof(work->wire),&work->resolution,&image_marks);
#endif
        KUI_SMASH_TIME_END(discover_time);
#if defined(KUI_NATIVE_GGX6) && KUI_NATIVE_GGX6
        /* Six controller lists (kui/native_ggx6.h) only on the way to the
         * game's own reader. Everywhere else the answer stays today's, the
         * stand-alone reader among them. */
        if(resolved && work->resolution.layout.inputs==6u && !native_cache_b1_route)resolved=false;
#endif
        if(!resolved) {
            native_cache_standalone(boot,map,standalone);
            if(dual) {
                if(log)log("Native reader: SDK not recognized; the stage would stop");
                result=NATIVE_CACHE_UNSUPPORTED;
            }
            goto finished;
        }
        if(native_cache_cancelled(cancel)) {result=NATIVE_CACHE_CANCELLED;goto finished;}
        /* A launch this preflight refuses leaves no record on the card, and
         * a record of an exit rule (family 12 or higher) is never saved
         * here: this file is for Virtual VMU On, where no reader takes one.
         * Nor is a record through the data-word proof, or one whose layout
         * came from a rule. */
        if(disk && work->resolution.exits.family<KUI_VMU_NATIVE_EXIT_RULE_FIRST &&
#if KUI_NATIVE_EXIT_RULES
           !proof &&
#endif
#if KUI_NATIVE_LAYOUT_RULES
           !layout_rule &&
#endif
#if NATIVE_REPEAT_HEAP_V201
           work->resolution.heap.family!=KUI_VMU_NATIVE_HEAP_V201 &&
#endif
#if NATIVE_REPEAT_EARLY_SDK
           work->resolution.driver.family!=KUI_VMU_NATIVE_FAMILY_PD109_V1 &&
#endif
#if NATIVE_REPEAT_PD107
           !native_cache_pd107_record(&work->resolution) &&
#endif
           (!dual || (!kui_vmu_native_pool_overlaps_program(&work->resolution) &&
                              !native_cache_pool_small(dual_lease,&work->resolution) &&
                              !kui_vmu_native_pool_meets_stage(dual_lease,&work->resolution))) &&
           kui_native_reader_admits_sdk_proof(package->data,package->info.payload_bytes,dual,&work->resolution) &&
           !native_cache_file_publish(path,work->wire,work->compare,cancel)) {
            if(native_cache_cancelled(cancel)) {result=NATIVE_CACHE_CANCELLED;goto finished;}
            if(log) log("Native VMU cache persistence unavailable; using the complete in-memory proof");
        }
    }
admit:
    if(native_cache_cancelled(cancel)) {result=NATIVE_CACHE_CANCELLED;goto finished;}
#if defined(KUI_NATIVE_DIRECT_TAIL) && KUI_NATIVE_DIRECT_TAIL
    if(work->resolution.heap.family==KUI_VMU_NATIVE_HEAP_DIRECT32 &&
       map->boot_bytes-work->resolution.driver.image_bytes==KUI_DIRECT_TAIL_BYTES &&
       (!kui_native_direct_tail_record(direct_tail,&work->resolution) || proof!=direct_tail->proof)) {
        result=NATIVE_CACHE_UNSUPPORTED;goto finished;
    }
#endif
    /* Cached and freshly discovered proofs have the same reader requirements. */
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
    /* This exact typed variant is always an F1 row, never a VMU mapping. */
    if(work->resolution.layout.version==KUI_VMU_NATIVE_LAYOUT_COMPUTED_VERSION &&
       (!rows_allowed || !proof || !early_sdk || allow_persistent_cache ||
        !kui_vmu_native_heap_start_row_image(work->resolution.driver.image_sha256,map->boot_bytes))) {
        result=NATIVE_CACHE_UNSUPPORTED;
        goto finished;
    }
#endif
    if(
#if KUI_NATIVE_MH2_LAYOUT && KUI_NATIVE_MH2_WRAPPER && KUI_NATIVE_EXIT_RULES
       (kui_vmu_native_heap_mh2_image(work->resolution.driver.image_sha256,map->boot_bytes) &&
        (!dual || !rows_allowed || !proof || layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D11 ||
         !(kui_native_exit_rules_published(package->data,package->info.payload_bytes)&KUI_NATIVE_EARLY_P2_FORM3_BIT))) ||
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
       (kui_native_pool_buffers_image(map->boot_bytes,work->resolution.driver.image_sha256) &&
        (!dual || !rows_allowed || !proof || layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D16)) ||
#endif
#if KUI_NATIVE_ISLAND_PAIR && KUI_NATIVE_EXIT_RULES
       (kui_vmu_native_exit_pair_image(work->resolution.driver.image_sha256,map->boot_bytes) &&
        (!dual || !proof_allowed || !proof ||
         work->resolution.exits.family!=KUI_VMU_NATIVE_EXIT_PAIR_FIRMWARE_RESTART ||
         !(kui_native_exit_rules_published(package->data,package->info.payload_bytes)&KUI_NATIVE_EARLY_P2_FORM3_BIT))) ||
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
       (kui_native_vpoint_image(map->boot_bytes,image_hash) &&
        (!dual || !rows_allowed || !heap_v201 || !proof ||
         layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D10 || native_cache_cart_route)) ||
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
       /* Both programs stop under any reader without their rows: one at its
        * second heap start, one at the controller driver's lock pointer. */
       ((layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D17 || layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D18) &&
        !native_cache_early_rows_route) ||
#endif
#if defined(KUI_NATIVE_V8J) && KUI_NATIVE_V8J && KUI_NATIVE_EXIT_RULES
       /* The exact record is valid only on the proved zero-tail path. */
       (work->resolution.exits.family==KUI_VMU_NATIVE_EXIT_V8J &&
        (!zero_tail || !tail_row || !rows_allowed || !proof || map->boot_bytes!=3556324u)) ||
#endif
       !kui_native_reader_admits_sdk_proof(package->data,package->info.payload_bytes,dual,&work->resolution)) {
        if(log && !kui_native_exit_rule_admitted(package->data,package->info.payload_bytes,dual,
            work->resolution.exits.family))
            log("Native reader: exit rule family %u is not accepted",(unsigned)work->resolution.exits.family);
        if(dual) {
            native_cache_standalone(boot,map,standalone);
            result=NATIVE_CACHE_READER_TOO_OLD;
        }
        goto finished;
    }
    /* Ties a console note to its rule, also for a program the pool rules
     * below then refuse. */
    if(log && work->resolution.exits.family>=KUI_VMU_NATIVE_EXIT_RULE_FIRST)
        log("Native reader: exit rule family %u",(unsigned)work->resolution.exits.family);
#if KUI_NATIVE_EXIT_RULES
    /* A row record (docs/cdda-f1-pool-table.md, 7.4): one through the proof
     * whose program is listed, where rows are allowed. */
    start_row=rows_allowed && proof && kui_vmu_native_heap_start_row_image(work->resolution.driver.image_sha256,
        work->resolution.driver.image_bytes);
    /* The same for a result through the data-word proof, fresh or stored. */
    if(log && proof)log(start_row?"Native reader: reviewed start-up pool":
        kui_vmu_native_heap_reviewed_image(work->resolution.driver.image_sha256,
        work->resolution.driver.image_bytes)?"Native reader: reviewed second heap start":
        "Native reader: data-word proof");
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM3) && KUI_NATIVE_EARLY_P2_FORM3
    if(log && work->resolution.driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 &&
       work->resolution.call.load==work->resolution.call.call-8u)
        log("Native reader: separate heap and controller startup calls");
#endif
#if defined(KUI_NATIVE_EARLY_P2_FORM2) && KUI_NATIVE_EARLY_P2_FORM2
    /* A family 3 record of the second start-up form, fresh or stored, which
     * kui_native_reader_admits_sdk_proof() admitted above only for a reader
     * that publishes bit 23 (docs/cdda-f1-later-round-1b-spec.md 3.5). */
    if(log && work->resolution.driver.family==KUI_VMU_NATIVE_FAMILY_EARLY_P2_V1 &&
       work->resolution.call.load==work->resolution.call.call-2u)
#if defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK
        log(work->resolution.heap.family==KUI_VMU_NATIVE_HEAP_ARENA?
            "Native reader: controller lock normalized at start-up":"Native reader: controller start-up, second form");
#else
        log("Native reader: controller start-up, second form");
#endif
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_CALL) && KUI_NATIVE_HEAP_RESTART_CALL
    /* A listed second heap call (docs/cdda-f1-later-round-2-spec.md 3.4),
     * fresh or stored: only for a reader that publishes bit 24. Any other
     * combined reader leaves the second slot to the initializer, whose entry
     * it guards, so the game would stop at its second start: K-UI refuses
     * before launch with today's sentence. */
    if(dual && kui_vmu_native_heap_restart_call_image(work->resolution.driver.image_sha256,
        work->resolution.driver.image_bytes)) {
        if(!kui_native_heap_restart_call_allowed(package->data,package->info.payload_bytes,dual)) {
            if(log)log("Native reader: the game starts its heap again through a second call; this reader does not follow it");
            native_cache_standalone(boot,map,standalone);
            result=NATIVE_CACHE_UNSUPPORTED;
            goto finished;
        }
        if(log)log("Native reader: second heap call");
    }
#endif
#if defined(KUI_NATIVE_TWIN_START) && KUI_NATIVE_TWIN_START
    /* A twin start-up row's record (docs/cdda-shutokou-trial-study.md),
     * fresh or stored: the game starts cold through its first start-up copy
     * and again, at each restart, through the second, with its own slot for
     * the same DIRECT32 initializer. Only for a reader that publishes bits
     * 24 and 22: any other combined reader stops at the first restart. */
    if(dual && kui_vmu_native_twin_start_row(work->resolution.driver.image_sha256,
        work->resolution.driver.image_bytes)) {
        if(!kui_native_heap_restart_call_allowed(package->data,package->info.payload_bytes,dual) ||
           !kui_native_heap_restart_direct_allowed(package->data,package->info.payload_bytes,dual)) {
            if(log)log("Native reader: the game restarts through a second start-up copy; this reader does not follow it");
            native_cache_standalone(boot,map,standalone);
            result=NATIVE_CACHE_UNSUPPORTED;
            goto finished;
        }
        if(log)log("Native reader: two start-up copies");
    }
#endif
#if defined(KUI_NATIVE_HEAP_RESTART_DIRECT) && KUI_NATIVE_HEAP_RESTART_DIRECT
    /* A listed DIRECT32 restart row (docs/cdda-f1-later-round-2b-spec.md
     * 3.6), fresh or stored: only for a reader that publishes bit 22. Any
     * other combined reader's stage binds no row for it, so the game would
     * stop at its second start: K-UI refuses before launch. */
    if(dual && kui_vmu_native_heap_restart_direct_image(work->resolution.driver.image_sha256,
        work->resolution.driver.image_bytes)) {
#if KUI_NATIVE_BURRRN
        /* The T36901M record is pinned to its own paired permission. */
        if(work->resolution.exits.family==KUI_VMU_NATIVE_EXIT_BURRRN) {
            if(!kui_native_exit_rule_admitted(package->data,package->info.payload_bytes,dual,
                KUI_VMU_NATIVE_EXIT_BURRRN)) {
                native_cache_standalone(boot,map,standalone);
                result=NATIVE_CACHE_UNSUPPORTED;
                goto finished;
            }
        } else
#endif
        if(!kui_native_heap_restart_direct_allowed(package->data,package->info.payload_bytes,dual)) {
            if(log)log("Native reader: the game starts its DIRECT32 heap again; this reader does not follow it");
            native_cache_standalone(boot,map,standalone);
            result=NATIVE_CACHE_UNSUPPORTED;
            goto finished;
        }
        if(log)log("Native reader: second heap start, DIRECT32");
    }
#endif
#if defined(KUI_NATIVE_LATE_ROUTE) && KUI_NATIVE_LATE_ROUTE
    /* A listed late program (docs/cdda-f1-later-round-3-spec.md 3.3), fresh
     * or stored: only for a reader that publishes bit 25. Any other
     * combined reader's stage would stop at its route bind (phase 0xA,
     * detail 7), so K-UI refuses before launch with today's sentence. */
    if(dual && kui_native_sdk_sci_late_row(work->resolution.driver.image_sha256,
        work->resolution.driver.image_bytes)) {
        if(!kui_native_late_route_allowed(package->data,package->info.payload_bytes,dual)) {
            if(log)log("Native reader: the game sets its interrupt table up after its start; this reader binds its serial route at the start only");
            native_cache_standalone(boot,map,standalone);
            result=NATIVE_CACHE_UNSUPPORTED;
            goto finished;
        }
        if(log)log("Native reader: late serial route");
    }
#endif
#if KUI_NATIVE_LAYOUT_RULES
    /* And for a layout a rule found, fresh or stored. */
    if(log && layout_rule)log("Native reader: layout rule %s",
#if KUI_NATIVE_MH2_LAYOUT
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D11?"D11":
#endif
#if defined(KUI_NATIVE_VPOINT) && KUI_NATIVE_VPOINT
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D10?"D10":
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D17?"D17":layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D18?"D18":
#endif
#if defined(KUI_NATIVE_POOL_BUFFERS) && KUI_NATIVE_POOL_BUFFERS
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D16?"D16":
#endif
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D19?"D19":
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D14?"D14":layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D20?"D20":
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D15?"D15":
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D21?"D21":
#endif
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D2?"D2":layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D1?"D1":
#if defined(KUI_NATIVE_ENTRY_ROOT) && KUI_NATIVE_ENTRY_ROOT
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D3?"D3":
#if defined(KUI_NATIVE_EXIT_J) && KUI_NATIVE_EXIT_J
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_R14?"R14":
#endif
#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D13?"D13":
#endif
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D9?"D9":"D4");
#else
        layout_rule==KUI_VMU_NATIVE_LAYOUT_RULE_D3?"D3":"D4");
#endif
#endif
#if NATIVE_REPEAT_HEAP_V201
    /* And for a syMalloc2.01 record, fresh or stored. */
    if(log && work->resolution.heap.family==KUI_VMU_NATIVE_HEAP_V201)
        log("Native reader: allocator syMalloc 2.01");
#endif
#if NATIVE_REPEAT_EARLY_SDK
    /* And for a pd 1.09 record, fresh or stored. */
    if(log && work->resolution.driver.family==KUI_VMU_NATIVE_FAMILY_PD109_V1)
        log("Native reader: controller pd 1.09");
#endif
#if NATIVE_REPEAT_PD107
    /* And for a pd 1.07 record, fresh or stored. */
    if(log && work->resolution.driver.family==KUI_VMU_NATIVE_FAMILY_PD107_V1)
        log("Native reader: controller pd 1.07");
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
    /* And for a pd 2.02 record, fresh or stored. */
    if(log && work->resolution.driver.family==KUI_VMU_NATIVE_FAMILY_PD202_V1)
        log("Native reader: controller pd 2.02");
#endif
    /* And for a syMalloc 1.01 start-up call through the wrapper form
     * (docs/cdda-early-sdk-pd107-round-4-spec.md 3.7), fresh or stored. */
    if(log && kui_vmu_native_heap_call_is_wrapper(&work->resolution.heap,&work->resolution.call))
        log("Native reader: start-up call through a wrapper");
    /* syMalloc 1.01's pool begins 32 bytes past the R4 its call passes
     * (docs/cdda-early-sdk-pd107-spec.md 3.10): one that ends past main
     * RAM is refused before launch, with today's sentence, unless it ends
     * exactly at 0D000020 and the reader takes that pool (round 3 spec 3.4). */
    if(dual && KUI_VMU_NATIVE_HEAP_IS_V101(work->resolution.heap.family) &&
       !kui_vmu_native_pool_in_ram(&work->resolution)) {
        if(ram_end && kui_vmu_native_pool_ram_end(&work->resolution)) {
            if(log)log("Native reader: SDK pool %08X+%u ends 32 bytes past main RAM (1.01's last unit)",
                (unsigned)kui_vmu_native_pool_first(&work->resolution),(unsigned)work->resolution.call.entry_bytes);
        } else {
            if(log)log("Native reader: SDK pool %08X+%u ends past main RAM",
                (unsigned)kui_vmu_native_pool_first(&work->resolution),(unsigned)work->resolution.call.entry_bytes);
            native_cache_standalone(boot,map,standalone);
            result=NATIVE_CACHE_UNSUPPORTED;
            goto finished;
        }
    }
#endif
    /* A reviewed fixed arena (no initializer slot) borrows a startup call
     * that only the combined module's stage redirects. Other modules are
     * never seeded with one; their stage refuses the game as before. An
     * arena lease (an executable without an SDK allocator) borrows the same
     * call and is the whole lease: only a combined module whose own lease is
     * exactly that arena installs it; otherwise New may use the reader-only
     * module, as for an executable without any proof. */
#ifdef KUI_NATIVE_CACHE_CAPTURE
    /* Host tools only (tools/native_large_rows.c): the record this path
     * built or read, just before the pool rules. K-UI never defines it. */
    KUI_NATIVE_CACHE_CAPTURE(work->wire,&work->resolution);
#endif
    if(dual && kui_vmu_native_pool_overlaps_program(&work->resolution)) {
        if(log)log("Native reader: the SDK pool overlaps the live executable; the combined reader cannot reserve its lease");
        native_cache_standalone(boot,map,standalone);
        result=NATIVE_CACHE_POOL_OVERLAP;
        goto finished;
    }
    if(dual && native_cache_pool_small(dual_lease,&work->resolution)) {
        if(log)log("Native reader: SDK pool %u KiB cannot spare the %u KiB lease",
            work->resolution.call.entry_bytes/1024u,dual_lease/1024u);
        native_cache_standalone(boot,map,standalone);
        result=NATIVE_CACHE_POOL_SMALL;
        goto finished;
    }
    /* docs/cdda-sakatsuku-diagnosis.md: the stage still runs where it takes
     * the lease, and its own placement check would stop after the bootstrap. */
    if(dual && kui_vmu_native_pool_meets_stage(dual_lease,&work->resolution)) {
        if(log)log("Native reader: SDK pool at %08X meets the reader's memory (8CE00000-8CF00000)",
            (unsigned)work->resolution.call.entry_begin);
        native_cache_standalone(boot,map,standalone);
        result=NATIVE_CACHE_POOL_STAGE;
        goto finished;
    }
    const bool arena=work->resolution.heap.family==KUI_VMU_NATIVE_HEAP_ARENA;
    if(!dual && (arena || !work->resolution.heap.initializer_slot)) {
        if(log) log(arena?"Native VMU mapping: this executable's RAM arena needs the compact Background module":
            "Native VMU mapping: this executable's fixed arena needs the New virtual-A2 module");
        goto finished;
    }
    if(arena && native_cache_dual_lease(package)!=work->resolution.call.entry_bytes) {
        if(log) log("Native VMU mapping: this executable's RAM arena needs the compact Background module");
        native_cache_standalone(boot,map,standalone);
        goto finished;
    }
    if(kui_vmu_native_cache_seed_fill((uint8_t *)package->data+slot,
        KUI_VMU_NATIVE_CACHE_SEED_BYTES,work->wire,sizeof(work->wire))) {
        result=NATIVE_CACHE_READY;
#if NATIVE_REPEAT_HEAP_V201
        /* A syMalloc2.01 record goes under its own key. One whose layout
         * came from a rule is not stored, since no read asks for its key. */
        const bool allocator=work->resolution.heap.family==KUI_VMU_NATIVE_HEAP_V201;
#if NATIVE_REPEAT_EARLY_SDK
        /* A pd 1.09 record goes under its own key. One with a start-up row,
         * syMalloc2.01 or a layout rule is not stored: no read asks for it. */
        const bool controller=work->resolution.driver.family==KUI_VMU_NATIVE_FAMILY_PD109_V1;
#if NATIVE_REPEAT_PD107
        /* A pd 1.07 record goes under its own key. One with a start-up row,
         * syMalloc2.01, a layout rule or pd 1.09 is not stored: no read
         * asks for it. */
        const bool record107=native_cache_pd107_record(&work->resolution);
        /* Nor is one whose start-up call goes through the wrapper form
         * (round 4 spec 3.7): an earlier K-UI would replay it under the
         * same key without proving the call again. */
        const bool wrapper=kui_vmu_native_heap_call_is_wrapper(&work->resolution.heap,&work->resolution.call);
#else
        const bool record107=false,wrapper=false;
#endif
        if(repeat && !hit && !allow_persistent_cache && !(allocator && layout_rule) &&
#if defined(KUI_NATIVE_HOOK_ENTRY_ROOT) && KUI_NATIVE_HOOK_ENTRY_ROOT
           layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D13 &&
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
           /* Nor D17's or D18's: no read asks for one. */
           layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D17 && layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D18 &&
#endif
#if defined(KUI_NATIVE_SWAP_ROOT) && KUI_NATIVE_SWAP_ROOT
           layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D19 &&
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
           layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D14 && layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D20 &&
#endif
#if defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD
           layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D15 &&
#endif
#if defined(KUI_NATIVE_SOCCER) && KUI_NATIVE_SOCCER
           layout_rule!=KUI_VMU_NATIVE_LAYOUT_RULE_D21 &&
#endif
#if defined(KUI_NATIVE_CRT_ZERO_BSS) && KUI_NATIVE_CRT_ZERO_BSS
           !kui_vmu_native_exit_crt_zero_bss(boot,program_bytes,&work->resolution.exits) &&
#endif
#if defined(KUI_NATIVE_AIRFORCE) && KUI_NATIVE_AIRFORCE
           /* These three rows use the existing whole-image row key. */
           !(controller && ((start_row && work->resolution.layout.version!=KUI_VMU_NATIVE_LAYOUT_COMPUTED_VERSION) ||
                            allocator || layout_rule)) &&
#else
           !(controller && (start_row || allocator || layout_rule)) &&
#endif
           !(record107 && (start_row || allocator || layout_rule || controller || wrapper))
#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && KUI_NATIVE_ZERO_TAIL_STORE
           && (!tail_row || start_row)
#elif defined(KUI_NATIVE_ZERO_TAIL) && KUI_NATIVE_ZERO_TAIL
           /* Nor a zero-tail row's (round 1 spec 3.5): the row keys are
            * asked by the whole file's SHA-256, and its row lists the
            * prefix's. */
           && !tail_row
#endif
           ) {
#else
        if(repeat && !hit && !allow_persistent_cache && !(allocator && layout_rule)) {
#endif
            /* A row record goes under its row key, with its layout rule
             * where it has one (docs/cdda-f1-pool-table.md, 7.4). */
            if(start_row) {
                native_repeat_key(row_key,image_hash,map,package,dual,true,true,layout_rule,false);
#if defined(KUI_NATIVE_ZERO_TAIL_STORE) && KUI_NATIVE_ZERO_TAIL_STORE
                if(tail_row)native_repeat_tail_key(row_key,row_key);
#endif
            }
            else if(allocator)native_repeat_key(heap_v201_key,image_hash,map,package,dual,proof,false,0u,true);
            else if(layout_rule)native_repeat_key(rule_key,image_hash,map,package,dual,true,false,layout_rule,false);
#if NATIVE_REPEAT_EARLY_SDK
            else if(controller)native_repeat_key_text(early_sdk_key,image_hash,map,package,dual,proof,false,0u,false,true
                NATIVE_REPEAT_PD107_ARG(false));
#if NATIVE_REPEAT_PD107
            else if(record107)native_repeat_key_text(pd107_key,image_hash,map,package,dual,proof,false,0u,false,false,true);
            memcpy(repeat->key,start_row?row_key:allocator?heap_v201_key:layout_rule?rule_key:
                controller?early_sdk_key:record107?pd107_key:proof?proof_key:repeat_key,sizeof(repeat->key));
#else
            memcpy(repeat->key,start_row?row_key:allocator?heap_v201_key:layout_rule?rule_key:
                controller?early_sdk_key:proof?proof_key:repeat_key,sizeof(repeat->key));
#endif
#else
            memcpy(repeat->key,start_row?row_key:allocator?heap_v201_key:layout_rule?rule_key:proof?proof_key:repeat_key,
                sizeof(repeat->key));
#endif
#else
        if(repeat && !hit && !allow_persistent_cache) {
#if KUI_NATIVE_LAYOUT_RULES
            if(start_row)native_repeat_key(row_key,image_hash,map,package,dual,true,true,layout_rule);
            else if(layout_rule)native_repeat_key(rule_key,image_hash,map,package,dual,true,false,layout_rule);
            memcpy(repeat->key,start_row?row_key:layout_rule?rule_key:proof?proof_key:repeat_key,sizeof(repeat->key));
#elif KUI_NATIVE_EXIT_RULES
            if(start_row)native_repeat_key(row_key,image_hash,map,package,dual,true,true);
            memcpy(repeat->key,start_row?row_key:proof?proof_key:repeat_key,sizeof(repeat->key));
#else
            memcpy(repeat->key,repeat_key,sizeof(repeat->key));
#endif
#endif
            memcpy(repeat->wire,work->wire,sizeof(repeat->wire));
            native_repeat_seal(repeat,repeat->seal);
            *pending=repeat;repeat=NULL;
        }
        if(log) log("Native VMU mapping: %s complete executable proof; live ownership remains checked",
            hit?"cached":"resolved");
    }
finished:
#if KUI_NATIVE_GMCACHE_LIST
    {
        bool listed;const unsigned skipped=native_repeat_unlist(&listed);
        if(listed)kui_smash_launch_timing_metric(KUI_SMASH_UI_GMCACHE_SKIPPED,skipped);
        (void)skipped;
    }
#endif
#if KUI_NATIVE_SCAN_INDEX
    {
        const uint32_t scan_entries=kui_native_scan_index_detach();
        kui_smash_launch_timing_metric(KUI_SMASH_UI_SCAN_INDEX_ENTRIES,scan_entries);(void)scan_entries;
    }
#endif
    kui_sha256_prefix_free(&image_marks);
    free(repeat);free(work);free(boot);return result;
}

/* Exact-owner adapters have their own proof and persistence policy. */
static inline enum native_cache_result native_cache_prepare(const struct kui_game_image *image,
    const struct kui_retail_manifest *map,bool native,uint32_t options,bool patched,
    struct kui_runtime_image *package,const char *source_root,bool allow_persistent_cache,
    kui_log_fn log,kui_cancel_fn cancel,struct native_cache_source_proof *source_proof,bool *standalone) {
    return native_cache_prepare_repeat(image,map,native,options,patched,package,source_root,
        allow_persistent_cache,log,cancel,source_proof,standalone,NULL);
}
