/* SPDX-License-Identifier: GPL-3.0-only */
#include "kui/game_vmu_tested.h"
#include "kui/games_retail.h"
#include "kui/games_retail_refusal.h"
#include "kui/game_launch_report.h"
#include "kui/game_launch_settings.h"
#include "kui/version.h"
/* Pack discs' readers, chosen by K-UI (docs/pack-auto-route-spec.md). */
#ifndef KUI_PACK_ROUTE
#define KUI_PACK_ROUTE 0
#endif
#ifndef KUI_BUILD_ID
#define KUI_BUILD_ID "unknown"
#endif
#include "kui/ce_load_plan.h"
#include "kui/armada_ce_excerpt_pool.h"
#include "kui/armada_ce_stream_seed.h"
#include "kui/armada_ce_vmu_sd_loan.h"
#include "kui/games.h"
#include "kui/game_metadata.h"
#include "kui/smash_native_child.h"
#include "kui/native_direct_start.h"
#include "kui/native_short_start.h"
#include "kui/pack_hook.h"
#include "kui/smash_menu_loader.h"
#include "kui/smash_menu_music.h"
#include "kui/smash_menu_loader_capability.h"
#include "kui/smash_menu_return.h"
#include "kui/smash_menu_collection.h"
#include "kui/smash_launch_timing.h"
#include "kui/vmu_launch_history.h"
/* Host-only users need no frontend coordinator. Production main references
 * it strongly; the normal GUI always links the shared app implementation. */
extern void kui_vmu_launch_history_begin_mounted(kui_log_fn,kui_cancel_fn) __attribute__((weak));
extern void kui_vmu_launch_history_end(void) __attribute__((weak));
/* The updater's record of a deliberately absent module; host tests link none. */
extern bool kui_update_runtime_absent(const char *logical) __attribute__((weak));
#include "kui/smash_reader_control.h"
#include "kui/retail_image.h"
#include "kui/retail_zso.h"
#include "kui/retail_loader_layout.h"
#include "kui/vmu_launch_package.h"
#include "kui/native_dual_reader.h"
#include "kui/native_map_capacity.h"
#include "kui/native_standalone_capability.h"
#include "kui/native_physical_capability.h"
#include "kui/native_standard_route.h"
#include "kui/native_background_route.h"
#include "kui/native_cart_lease.h"
#include "kui/native_exp_lease.h"
#include "kui/native_vmu_standard.h"
#include "kui/vmu_emulation_settings.h"
#include "kui/native_session_prepare.h"
#include "kui/native_session.h"
#include "kui/media.h"
#include "../core/games_cdda_profile.h"
#include "platform.h"
#ifdef KUI_SH_COMPILER
#include <dc/video.h>
#else
extern bool kui_games_host_vga_cable(void) __attribute__((weak));
#endif
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

_Static_assert(KUI_GAME_TRACK_MAX <= KUI_RETAIL_IMAGE_TRACKS, "a launch map holds every GDI's tracks");
struct files {
    char root[KUI_GAMES_FILE_CAP], open_name[KUI_GAME_NAME_CAP];
    kui_cancel_fn cancel;
    FIL reader;
    bool reader_open;
};
static bool close_reader(struct files *f) {
    if(!f->reader_open) return true;
    f->reader_open=false;
    return f_close(&f->reader)==FR_OK;
}
static bool stopped(const struct files *f) {return f->cancel && f->cancel();}
static bool join(const struct files *f,const char *name,char out[KUI_GAMES_FILE_CAP+3]) {
    if(!kui_destination_name_valid(name)) return false;
    int n=snprintf(out,KUI_GAMES_FILE_CAP+3,"0:%s%s%s",f->root,
        strcmp(f->root,"/")?"/":"",name);
    return n>0 && n<(int)KUI_GAMES_FILE_CAP+3;
}
static bool split(const char *path,struct files *files,char name[KUI_GAME_NAME_CAP]) {
    if(!path || path[0]!='/' || strlen(path)>=KUI_GAMES_FILE_CAP) return false;
    const char *slash=strrchr(path,'/');size_t n=(size_t)(slash-path),len=strlen(slash+1);
    if(n>=KUI_DEST_ROOT_CAP || len<=4 || len>=KUI_GAME_NAME_CAP) return false;
    if(!kui_game_image_name_supported(slash+1)) return false;
    char root[KUI_DEST_ROOT_CAP];
    if(!n) strcpy(root,"/");else {memcpy(root,path,n);root[n]=0;}
    if(!kui_destination_normalize(files->root,root) || strcmp(root,files->root) ||
        !kui_destination_name_valid(slash+1)) return false;
    strcpy(name,slash+1);return true;
}
static enum kui_game_result stat_file(void *ctx,const char *name,uint64_t *bytes) {
    struct files *f=ctx;char path[KUI_GAMES_FILE_CAP+3];FILINFO info;
    if(stopped(f)) return KUI_GAME_CANCELLED;
    if(!join(f,name,path)) return KUI_GAME_INVALID;
    FRESULT r=f_stat(path,&info);
    if(r!=FR_OK) return r==FR_NO_FILE || r==FR_NO_PATH?KUI_GAME_NOT_FOUND:KUI_GAME_IO;
    if(info.fattrib&AM_DIR) return KUI_GAME_FILE_SIZE;
    *bytes=info.fsize;return KUI_GAME_OK;
}
static enum kui_game_result read_file(void *ctx,const char *name,uint64_t offset,
    void *out,size_t bytes) {
    struct files *f=ctx;char path[KUI_GAMES_FILE_CAP+3];
    if(stopped(f)) return KUI_GAME_CANCELLED;
    if(!join(f,name,path) || bytes>UINT_MAX || (uint64_t)(FSIZE_t)offset!=offset) return KUI_GAME_INVALID;
    /* Keep the current track open while hashing. Reopening for every 2352
     * bytes made FatFs walk its allocation chain from the start each time. */
    if(f->reader_open && strcmp(f->open_name,name) && !close_reader(f)) return KUI_GAME_IO;
    if(!f->reader_open) {
        if(f_open(&f->reader,path,FA_READ)!=FR_OK) return KUI_GAME_IO;
        f->reader_open=true;
        snprintf(f->open_name,sizeof(f->open_name),"%s",name);
    }
    FIL *file=&f->reader;
    bool ok=offset<=f_size(file) && bytes<=f_size(file)-offset;
    UINT got=0;
    if(ok && f_tell(file)!=offset) {
        kui_smash_launch_timing_add(KUI_SMASH_UI_SOURCE_SEEKS,1u);
        ok=f_lseek(file,(FSIZE_t)offset)==FR_OK && f_tell(file)==offset;
    }
    if(ok) {
        kui_smash_launch_timing_add(KUI_SMASH_UI_SOURCE_READ_CALLBACKS,1u);
        ok=f_read(file,out,(UINT)bytes,&got)==FR_OK && got==bytes;
        kui_smash_launch_timing_add(KUI_SMASH_UI_SOURCE_READ_BYTES,got);
    }
    return stopped(f)?KUI_GAME_CANCELLED:ok?KUI_GAME_OK:KUI_GAME_IO;
}
static enum kui_game_metadata_io_result metadata_read(void *ctx,uint32_t lba,uint8_t out[2048]) {
    enum kui_game_result r=kui_game_image_read(ctx,lba,1,KUI_GAME_SECTOR_MODE1,out,2048);
    return r==KUI_GAME_OK?KUI_GAME_METADATA_IO_OK:
        r==KUI_GAME_CANCELLED?KUI_GAME_METADATA_IO_CANCELLED:KUI_GAME_METADATA_IO_ERROR;
}
static bool metadata_range(void *ctx,uint32_t lba,uint32_t count) {
    return kui_game_image_check(ctx,lba,count,KUI_GAME_SECTOR_MODE1)==KUI_GAME_OK;
}
/* A prepared full-image VGA patch is its own GDI with its own tracks.
 * Game options and disc-set membership continue to use the original selection. */
static bool vga_connected(void) {
#ifdef KUI_SH_COMPILER
    return vid_check_cable()==CT_VGA;
#else
    return kui_games_host_vga_cable && kui_games_host_vga_cable();
#endif
}
static unsigned vga_regions(const char *s) {
    unsigned mask=0;
    for(;*s;s++) {
        switch(*s) {
        case 'J': mask|=1u;break;
        case 'U': mask|=2u;break;
        case 'E': mask|=4u;break;
        case ' ': break;
        default: return 0;
        }
    }
    return mask;
}
static bool vga_same_release(const struct kui_game_metadata *original,
    const struct kui_game_metadata *candidate) {
    unsigned regions=vga_regions(original->region);
    return original->product[0] && !strcmp(original->product,candidate->product) &&
        original->version[0] && !strcmp(original->version,candidate->version) &&
        !strcmp(original->bootfile,candidate->bootfile) &&
        original->disc_number && original->disc_number==candidate->disc_number &&
        original->disc_total==candidate->disc_total &&
        original->native_gd==candidate->native_gd && original->windows_ce==candidate->windows_ce &&
        regions && (vga_regions(candidate->region)&regions)==regions;
}
static bool select_vga_companion(const char *name,struct files *files,
    struct kui_game_image *image,struct kui_game_metadata *metadata,uint32_t *descriptor_crc,
    char actual[KUI_GAMES_FILE_CAP+3],kui_log_fn log) {
    if(image->compressed || (!metadata->native_gd && !metadata->windows_ce) || !vga_connected())
        return false;
    struct files source={.cancel=files->cancel};
    int length=snprintf(source.root,sizeof(source.root),"%s%s.kui-vga/%s",
        files->root,strcmp(files->root,"/")?"/":"",name);
    if(length<0 || (size_t)length>=sizeof(source.root) || !join(&source,"disc.gdi",actual))
        return false;
    uint64_t size=0;
    enum kui_game_result result=stat_file(&source,"disc.gdi",&size);
    if(result==KUI_GAME_NOT_FOUND || result==KUI_GAME_CANCELLED)return false;
    uint8_t *descriptor=NULL,*sector=NULL;
    struct kui_game_image *candidate=NULL;
    struct kui_game_metadata alternate;
    const char *problem="invalid or unreadable GDI";
    bool accepted=false;
    if(result!=KUI_GAME_OK || !size || size>KUI_GAME_GDI_LIMIT)goto done;
    descriptor=malloc((size_t)size);candidate=malloc(sizeof(*candidate));sector=malloc(2048u);
    if(!descriptor || !candidate || !sector) {problem="insufficient memory";goto done;}
    const struct kui_game_file_ops ops={&source,stat_file,read_file};
    if(read_file(&source,"disc.gdi",0u,descriptor,(size_t)size)!=KUI_GAME_OK ||
       kui_game_image_open(descriptor,(size_t)size,&ops,candidate)!=KUI_GAME_OK)goto done;
    const struct kui_game_metadata_ops metadata_ops={candidate,metadata_read,metadata_range};
    if(kui_game_metadata_read(&metadata_ops,candidate->data_lba,&alternate)!=KUI_GAME_METADATA_OK ||
       !alternate.boot_valid || candidate->cd_image)goto done;
    problem="release identity differs";
    if(!vga_same_release(metadata,&alternate))goto done;
    uint8_t release_date[8];
    if(metadata_read(image,image->data_lba,sector)!=KUI_GAME_METADATA_IO_OK)goto done;
    memcpy(release_date,sector+0x50,sizeof(release_date));
    for(size_t i=0;i<sizeof(release_date);i++)if(release_date[i]<'0' || release_date[i]>'9')goto done;
    if(metadata_read(candidate,candidate->data_lba,sector)!=KUI_GAME_METADATA_IO_OK ||
       memcmp(release_date,sector+0x50,sizeof(release_date)))goto done;
    problem="cannot finish reading image";
    if(!close_reader(&source) || !close_reader(files) || stopped(files))goto done;
    /* Some patches broaden the target IP's area flags. Keep the selected
     * release's catalogue identity while using the new ISO's boot extents. */
    memcpy(alternate.region,metadata->region,sizeof(alternate.region));
    memcpy(alternate.title,metadata->title,sizeof(alternate.title));
    memcpy(alternate.japanese_title,metadata->japanese_title,sizeof(alternate.japanese_title));
    *metadata=alternate;
    strcpy(files->root,source.root);
    *image=*candidate;image->files.ctx=files;
    *descriptor_crc=kui_retail_crc32(0,descriptor,(size_t)size);
    accepted=true;
done:
    close_reader(&source);
    free(sector);free(candidate);free(descriptor);
    if(accepted)log("VGA companion: %s",actual+2);
    else if(!stopped(files))log("VGA companion: %s; using selected image",problem);
    return accepted;
}
static uint32_t le32(const uint8_t *p) {
    return (uint32_t)p[0]|(uint32_t)p[1]<<8|(uint32_t)p[2]<<16|(uint32_t)p[3]<<24;
}
/* Armada's IP.BIN (src/core/game_profile.c). Its Windows CE routes below admit
 * that exact disc, its known layout and its kernel; nothing is chosen by title. */
#define KUI_ARMADA_IP_CRC32 UINT32_C(0x684f8040)
/* Record of the generic Windows CE module, and of a CD music module for one
 * kernel, whose background reader has the larger map (src/loader/retail_entry.S). */
#define KUI_CE_MAP_RECORD_OFFSET 0x140u
/* Record of the Armada all-on module: KUIAVM01, version 1, its profile slot. */
#define KUI_CE_ARMADA_ALL_ON_RECORD_OFFSET 0x150u
#define KUI_CE_ARMADA_ALL_ON_PROFILE_BYTES 0x1000u
/* Record of a CD music module built for one kernel of a sound group other
 * than the group's reviewed kernel (src/loader/retail_entry.S): KUICDK01,
 * version 1, 64 bytes, the sound profile, the kernel's size, the stream
 * pool's start, zero and the kernel's SHA-256. */
#define KUI_CE_CDDA_KERNEL_RECORD_OFFSET 0x300u
#define KUI_CE_CDDA_KERNEL_RECORD_BYTES 64u
/* An optional module's state: FR_OK installed (or in this GUI's bundle),
 * FR_NO_FILE/FR_NO_PATH absent. A missing file in a selected bank, a directory
 * or an unresolvable path is an error, never "absent". */
static FRESULT installed_module_stat(const char *path) {
    FILINFO info;char resolved[192];
    if(!kui_runtime_resolve_path(path,resolved,sizeof(resolved))) return FR_INVALID_NAME;
    FRESULT r=f_stat(resolved,&info);
    if(r==FR_OK) return (info.fattrib&AM_DIR)?FR_INVALID_OBJECT:FR_OK;
    if((r==FR_NO_FILE || r==FR_NO_PATH) && strcmp(path,resolved)) return FR_INVALID_OBJECT;
    return r;
}
static FRESULT installed_module_status(const char *path) {
    if(kui_runtime_bundle_contains(path)) return FR_OK;
    if(kui_update_runtime_absent && kui_update_runtime_absent(path)) return FR_NO_FILE;
    return installed_module_stat(path);
}
/* ce: the Windows CE probe package, with its own magic and higher stage. */
static bool layout_codec(const struct kui_runtime_image *image,bool ce,bool zso,enum kui_zso_codec codec) {
    const uint32_t stage=ce?KUI_RETAIL_CE_STAGE_ADDRESS:KUI_RETAIL_STAGE_ADDRESS;
    const uint32_t begin=KUI_RETAIL_STAGE_BLOB_OFFSET,max=KUI_RETAIL_STAGE_MAX_BYTES;
    if(!image->data || image->info.payload_bytes<begin+4 || image->info.payload_bytes>begin+max ||
        image->info.memory_bytes!=image->info.payload_bytes) return false;
    const uint8_t *h=(const uint8_t *)image->data+KUI_RETAIL_HEADER_OFFSET;
    uint32_t n=le32(h+28);
    const uint32_t resident=le32(h+52),limit=le32(h+56);
    bool known_resident=(resident==KUI_RETAIL_LEGACY_RESIDENT_ADDRESS &&
                         limit==KUI_RETAIL_LEGACY_STANDARD_LIMIT) ||
                        (!ce && resident==KUI_RETAIL_LOW_RESIDENT_ADDRESS &&
                         (limit==KUI_RETAIL_LOW_STANDARD_LIMIT ||
                          limit==KUI_MDK2_CDDA_LOW_LIMIT));
    if(zso && (resident!=KUI_RETAIL_LOW_RESIDENT_ADDRESS || limit!=KUI_RETAIL_LOW_STANDARD_LIMIT)) return false;
    if(memcmp(h,zso?(codec==KUI_ZSO_LZO1X?KUI_RETAIL_LZO_PACKAGE_MAGIC:KUI_RETAIL_ZSO_PACKAGE_MAGIC):ce?KUI_RETAIL_CE_PACKAGE_MAGIC:KUI_RETAIL_PACKAGE_MAGIC,8) ||
        le32(h+8)!=KUI_RETAIL_PACKAGE_VERSION ||
        le32(h+12)!=KUI_RETAIL_HEADER_BYTES || le32(h+16)!=KUI_RETAIL_MAP_OFFSET ||
        le32(h+20)!=KUI_RETAIL_IMAGE_WIRE_BYTES || le32(h+24)!=stage ||
        !n || n%4 || n>max || begin+n!=image->info.payload_bytes ||
        le32(h+32)!=stage || le32(h+36)!=KUI_RETAIL_EXEC_ADDRESS ||
        le32(h+40)!=KUI_RETAIL_EXEC_MAX_BYTES || le32(h+44)!=KUI_RETAIL_STAGE_STACK ||
        le32(h+48)!=begin || !known_resident || le32(h+60)) return false;
    for(unsigned i=0;i<KUI_RETAIL_IMAGE_WIRE_BYTES;i++)
        if(((const uint8_t *)image->data)[KUI_RETAIL_MAP_OFFSET+i]) return false;
    return true;
}
static bool layout(const struct kui_runtime_image *image,bool ce) {return layout_codec(image,ce,false,KUI_ZSO_LZ4);}
/* Slots of a Windows CE module's background map. Blank: the 64-slot reader.
 * KUICEM01, version 1, 96: the 96-slot reader. Zero for any other record: it
 * names a reader this GUI cannot map. */
static uint32_t ce_background_map_slots(const struct kui_runtime_image *package) {
    static const uint8_t blank[16];
    const uint8_t *record=(const uint8_t *)package->data+KUI_CE_MAP_RECORD_OFFSET;
    if(!memcmp(record,blank,sizeof(blank))) return KUI_RETAIL_ASYNC_SLOTS;
    return !memcmp(record,"KUICEM01",8u) && le32(record+8u)==1u &&
        le32(record+12u)==KUI_RETAIL_CE_MAP_SLOTS?KUI_RETAIL_CE_MAP_SLOTS:0u;
}
/* A session-control module also copies maps into its disc-switch worker.
 * Its existing descriptor proves only the 64-slot session ABI. */
static unsigned native_background_map_slots(const struct kui_runtime_image *package) {
    unsigned slots=kui_native_map_capacity(package->data,package->info.payload_bytes);
    if(slots>KUI_NATIVE_MAP_LEGACY_SLOTS) {
        int session=kui_native_session_descriptor_find(package->data,package->info.payload_bytes,NULL);
        if(session<0)return 0;
        if(session)slots=KUI_NATIVE_MAP_LEGACY_SLOTS;
    }
    return slots;
}
/* The writable Armada A2 resident in retail_resident.S has four empty CE
 * kernel slots followed by its two callable SD loan services. The CD music
 * resident inserts a stream service between those slots and the descriptor.
 * These public fields survive personalizing the card profile. */
static bool armada_legacy_vmu(const struct kui_runtime_image *image) {
    const uint8_t *data=image->data;
    const size_t bytes=image->info.payload_bytes;
    static const uint8_t empty_kernel[16];
    for(size_t at=KUI_RETAIL_STAGE_BLOB_OFFSET+52u;
        at+KUI_ARMADA_CE_VMU_LOAN_DESCRIPTOR_BYTES<=bytes;at+=4u) {
        const uint8_t *desc=data+at;
        if(le32(desc)!=KUI_ARMADA_CE_VMU_LOAN_DESCRIPTOR_MAGIC ||
           le32(desc+4)!=KUI_ARMADA_CE_VMU_LOAN_DESCRIPTOR_VERSION ||
           le32(desc+8)!=KUI_ARMADA_CE_VMU_LOAN_DESCRIPTOR_BYTES ||
           memcmp(desc-16u,empty_kernel,sizeof(empty_kernel)))continue;
        /* In this non-stream entry the resident begins 52 bytes before the
         * descriptor. Its BSS start follows its code. */
        uint32_t code_end=le32(desc-28u),begin=le32(desc+12u),end=le32(desc+16u);
        uint32_t first=KUI_RETAIL_LEGACY_RESIDENT_ADDRESS+52u+KUI_ARMADA_CE_VMU_LOAN_DESCRIPTOR_BYTES;
        if(begin>=first && begin<code_end && end>=first && end<code_end &&
           begin!=end && !((begin|end)&1u) && code_end<=KUI_RETAIL_CE_ASYNC_HOOK_STACK &&
           code_end-KUI_RETAIL_LEGACY_RESIDENT_ADDRESS<=bytes-(at-52u))return true;
    }
    return false;
}
static enum kui_runtime_result read_ordinary_ce(const char **path,struct kui_runtime_image *package,
    kui_log_fn log,kui_cancel_fn cancel) {
    enum kui_runtime_result result=kui_runtime_read(*path,package,log,cancel);
    if(result==KUI_RUNTIME_OK && !strcmp(*path,KUI_GAMES_RETAIL_CE_ARMADA_LEGACY_PACKAGE) &&
       (!layout(package,true) || !armada_legacy_vmu(package))) {
        /* Old public cards installed the ordinary CE reader at ce-probe.kui. */
        kui_runtime_free(package);
        *path=KUI_GAMES_RETAIL_CE_PACKAGE;
        log("Using ordinary Windows CE reader for Armada");
        result=kui_runtime_read(*path,package,log,cancel);
    }
    return result;
}
static bool zso_path(const char *path) {
    if(!path) return false;
    size_t n=strlen(path);
    return n>4 && path[n-4]=='.' && (path[n-3]=='z' || path[n-3]=='Z') &&
        (path[n-2]=='s' || path[n-2]=='S') && (path[n-1]=='o' || path[n-1]=='O');
}
/* FatFs fast-seek link map: the table size, then (cluster count, first
 * cluster) pairs ending in zero. Room for more runs than a map can hold, so
 * an over-fragmented track fails on the slot limit, not on this table. */
#define LEGACY_MAP_SLOTS 160u
#define LINK_MAP_WORDS (2u+2u*(LEGACY_MAP_SLOTS+1u))
#define CDDA_LINK_MAP_MAX_WORDS (2u+2u*8192u)
/* One I/O worker prepares at a time. Give the long map room for one
 * run more than its limit. Unchanged readers keep their old table limit. */
#if KUI_GUI_LONG_MAP
_Static_assert(KUI_RETAIL_MANIFEST_SLOTS>=KUI_NATIVE_LONG_MAP_SLOTS,
    "The long-map GUI needs the extended launch workspace");
static DWORD link_map[2u+2u*(KUI_NATIVE_LONG_MAP_SLOTS+1u)];
#else
static DWORD link_map[LINK_MAP_WORDS];
#endif
enum map_result {MAP_OK,MAP_FULL,MAP_FAILED};
enum map_reason {MAP_REASON_NONE,MAP_REASON_FILE,MAP_REASON_CANCEL,
    MAP_REASON_LINK_LIMIT,MAP_REASON_MEMORY,MAP_REASON_CHAIN,
    MAP_REASON_BOUNDS,MAP_REASON_CLOSE};
struct map_stats {
    uint32_t required_extents,required_slots,max_track_extents,largest_track,bad_track;
    uint32_t link_map_words,max_link_map_words;
    enum map_reason reason;
    bool complete;
};
static void map_failure(struct map_stats *stats,unsigned index,enum map_reason reason) {
    if(!stats) return;
    stats->complete=false;
    if(!stats->bad_track) {stats->bad_track=index+1u;stats->reason=reason;}
}
static const char *map_reason_name(enum map_reason reason) {
    switch(reason) {
    case MAP_REASON_FILE:return "missing or changed file";
    case MAP_REASON_CANCEL:return "cancelled";
    case MAP_REASON_LINK_LIMIT:return "allocation chain exceeds the bounded link table";
    case MAP_REASON_MEMORY:return "insufficient memory for allocation chain";
    case MAP_REASON_CHAIN:return "allocation-chain lookup failed";
    case MAP_REASON_BOUNDS:return "allocation chain outside file or card bounds";
    case MAP_REASON_CLOSE:return "cannot close mapped file";
    default:return "mapping capacity";
    }
}
/* Lists track index in map's slots and appends normalized physical runs.
 * A CDDA caller supplies stats to finish counting after its table fills;
 * ordinary callers retain the prior early refusal and audio fallback. */
static enum map_result map_track(struct files *files,FATFS *fs,const struct kui_volume *volume,
    const struct kui_game_image_track *track,struct kui_retail_manifest *map,unsigned index,
    uint32_t capacity,bool mapped,struct map_stats *stats) {
    uint32_t used=map->track_count+map->extent_count;
    struct kui_retail_track *t=&map->slots[index].track;
    *t=(struct kui_retail_track){.start_lba=track->start_lba,.end_lba=track->end_lba,
        .first_extent=(uint16_t)((used<256u?used:0u) |
            ((track->file_offset & 255u) << 8)),
        .control=(uint8_t)(track->control |
            (track->sector_bytes==KUI_GAME_DATA_BYTES?KUI_RETAIL_TRACK_COOKED:0u) |
            (track->sector_mode==2 && track->sector_bytes!=KUI_GAME_DATA_BYTES?KUI_RETAIL_TRACK_MODE2:0u) |
            (track->sector_bytes==2336u?KUI_RETAIL_TRACK_2336:0u) |
            (track->sector_bytes==2448u?KUI_RETAIL_TRACK_2448:0u) |
            (track->file_offset & 256u?KUI_RETAIL_TRACK_OFFSET_HIGH:0u))};
    if(!mapped) return stopped(files)?MAP_FAILED:MAP_OK;
    char path[KUI_GAMES_FILE_CAP+3];FIL file;
    if(stopped(files)) {map_failure(stats,index,MAP_REASON_CANCEL);return MAP_FAILED;}
    if(!join(files,track->name,path) || f_open(&file,path,FA_READ)!=FR_OK) {
        map_failure(stats,index,MAP_REASON_FILE);return MAP_FAILED;
    }
    enum map_result result=f_size(&file)==track->file_bytes && fs->csize?MAP_OK:MAP_FAILED;
    if(result==MAP_FAILED) map_failure(stats,index,MAP_REASON_FILE);
    uint64_t track_bytes=(uint64_t)(track->end_lba-track->start_lba)*track->sector_bytes;
    uint64_t skip=track->file_offset/512u;
    uint64_t total64=((track->file_offset & 511u)+track_bytes+511u)/512u;
    if(total64>UINT32_MAX) {result=MAP_FAILED;map_failure(stats,index,MAP_REASON_BOUNDS);}
    uint32_t total=(uint32_t)total64;
    DWORD *table=link_map,*allocated=NULL;
    uint32_t table_words=LINK_MAP_WORDS;
#if KUI_GUI_LONG_MAP
    if(capacity==KUI_NATIVE_LONG_MAP_SLOTS)table_words=sizeof(link_map)/sizeof(link_map[0]);
#endif
    table[0]=table_words;file.cltbl=table;
    if(result==MAP_OK) {
        FRESULT seek=f_lseek(&file,CREATE_LINKMAP);
        uint32_t required=(seek==FR_OK || seek==FR_NOT_ENOUGH_CORE)?table[0]:0u;
        if(stats) {
            stats->link_map_words=required;
            if(required>stats->max_link_map_words) stats->max_link_map_words=required;
        }
        /* FatFs reports the exact required word count even when its first
         * table is too small. Only CDDA expands, to a finite read-only heap
         * allocation; no track payload or FAT allocation is modified. */
        if(seek==FR_NOT_ENOUGH_CORE && stats && !stopped(files)) {
            if(required<4u || (required&1u) || required>CDDA_LINK_MAP_MAX_WORDS) {
                map_failure(stats,index,MAP_REASON_LINK_LIMIT);
            } else if(!(allocated=malloc((size_t)required*sizeof(*allocated)))) {
                map_failure(stats,index,MAP_REASON_MEMORY);
            } else {
                table=allocated;table_words=required;table[0]=required;file.cltbl=table;
                seek=f_lseek(&file,CREATE_LINKMAP);
                if(seek==FR_OK || seek==FR_NOT_ENOUGH_CORE) {
                    if(table[0]>stats->max_link_map_words) stats->max_link_map_words=table[0];
                    stats->link_map_words=table[0];
                }
            }
        }
        if(stopped(files)) {result=MAP_FAILED;map_failure(stats,index,MAP_REASON_CANCEL);}
        else if(seek==FR_NOT_ENOUGH_CORE) {
            result=stats?MAP_FAILED:MAP_FULL;
            map_failure(stats,index,allocated?MAP_REASON_CHAIN:MAP_REASON_LINK_LIMIT);
        } else if(seek!=FR_OK) {result=MAP_FAILED;map_failure(stats,index,MAP_REASON_CHAIN);}
        else if(table[0]<2u || (table[0]&1u) || table[0]>table_words) {
            result=MAP_FAILED;map_failure(stats,index,MAP_REASON_CHAIN);
        }
    }
    uint32_t block=0,normal_runs=0,last_stored=UINT32_MAX;
    uint64_t last_end=0;
    bool store=true;
    const DWORD *run=table+1,*table_end=table+table_words;
    while((result==MAP_OK || (stats && result==MAP_FULL)) && block<total) {
        if(run+1>=table_end || !run[0] || run[1]<2u || run[1]>=fs->n_fatent) {
            result=MAP_FAILED;map_failure(stats,index,MAP_REASON_CHAIN);break;
        }
        uint64_t sect=(uint64_t)fs->database+(uint64_t)(run[1]-2u)*fs->csize;
        uint64_t count=(uint64_t)run[0]*fs->csize;
        run+=2;
        if(skip>=count) {skip-=count;continue;}
        sect+=skip;count-=skip;skip=0;
        if(count>total-block) count=total-block;
        if(sect<fs->database || sect>=volume->count || sect+count>volume->count ||
           (uint64_t)volume->start+sect>UINT32_MAX ||
           (uint64_t)volume->start+sect+count>UINT64_C(0x100000000)) {
            result=MAP_FAILED;map_failure(stats,index,MAP_REASON_BOUNDS);break;
        }
        uint32_t card=volume->start+(uint32_t)sect;
        bool adjacent=normal_runs && last_end==card;
        if(!adjacent) ++normal_runs;
        if(store) {
            used=map->track_count+map->extent_count;
            if(adjacent && last_stored!=UINT32_MAX) map->slots[last_stored].extent.blocks+=(uint32_t)count;
            else if(used>=capacity || used>=KUI_RETAIL_MANIFEST_SLOTS || used>=256u ||
                    t->extent_count==UINT8_MAX) {
                result=MAP_FULL;store=false;
                if(!stats) break;
            } else {
                map->slots[used].extent=(struct kui_retail_extent){block,card,(uint32_t)count};
                last_stored=used;++map->extent_count;++t->extent_count;
            }
        }
        last_end=(uint64_t)card+count;
        block+=(uint32_t)count;
        if(stopped(files)) {result=MAP_FAILED;map_failure(stats,index,MAP_REASON_CANCEL);break;}
    }
    if(stats) {
        stats->required_extents+=normal_runs;
        stats->required_slots=map->track_count+stats->required_extents;
        if(normal_runs>stats->max_track_extents) {
            stats->max_track_extents=normal_runs;stats->largest_track=index+1u;
        }
    }
    file.cltbl=NULL;
    if(f_close(&file)!=FR_OK) {result=MAP_FAILED;map_failure(stats,index,MAP_REASON_CLOSE);}
    free(allocated);
    return result;
}
/* Count the pieces after both mapping attempts have failed, or after the CD
 * music reader's map held the data files alone. Every track needs a TOC
 * entry. A reader that plays the audio files needs their pieces too
 * (every); for any other, audio is omitted in the second attempt. K-UI
 * chooses that reader, so where no copy makes the audio files fit, the way
 * on is without it: a fresh copy, whose data files fit in the 160 places of
 * the Standard reader too, and both settings Off.
 * A failed walk cannot establish the total, even if earlier tracks were read. */
static const char *background_map_refusal(const char *reader,unsigned slots,bool every,struct files *files,
    FATFS *fs,const struct kui_volume *volume,const struct kui_game_image *image,
    struct kui_retail_manifest *map,kui_log_fn log) {
    static char text[192]; /* The storage worker owns the launch problem until cleanup. */
    unsigned counted=0u,pieces=0u,largest=0u,track=0u;
    bool complete=true;
    for(unsigned i=0;i<image->count && !stopped(files);++i) {
        if(!every && !image->tracks[i].control)continue;
        ++counted;
        struct map_stats stats={.complete=true};
        if(map_track(files,fs,volume,&image->tracks[i],map,i,0u,true,&stats)==MAP_FAILED) {
            complete=false;continue;
        }
        pieces+=stats.required_extents;
        if(stats.max_track_extents>largest) {largest=stats.max_track_extents;track=i+1u;}
    }
    if(largest>1u)log("Retail boot: track %u is in %u pieces on the card",track,largest);
    if(complete && !stopped(files)) {
        const bool fits=image->count+counted<=slots && largest>1u;
        int n=snprintf(text,sizeof(text),"%s map exceeds %u slots: %u tracks + %u %spieces need %u. ",
            reader,slots,image->count,pieces,every?"":"data ",image->count+pieces);
        if(every && fits)
            snprintf(text+n,sizeof(text)-(size_t)n,"Track %u is in %u pieces: copy its file again, then delete the old one.",track,largest);
        else snprintf(text+n,sizeof(text)-(size_t)n,"%s",fits?
            "A fresh copy may reduce fragmentation.":every?
            "Copy the game again, then delete the old copy. Set CD music Off and Background loading Off":
            "Use a reader with more map slots.");
    } else {
        snprintf(text,sizeof(text),"%s map exceeds %u slots for %u tracks; could not count all %spieces",
            reader,slots,image->count,every?"":"data ");
    }
    return text;
}
static enum map_result map_cdda_tracks(struct files *files,FATFS *fs,const struct kui_volume *volume,
    const struct kui_game_image *image,struct kui_retail_manifest *map,uint32_t capacity,
    struct map_stats *stats) {
    *stats=(struct map_stats){.required_slots=image->count,.complete=true};
    memset(map->slots,0,sizeof(map->slots));map->extent_count=0;
    enum map_result result=image->count>capacity?MAP_FULL:MAP_OK;
    for(unsigned i=0;i<image->count;i++) {
        enum map_result one=map_track(files,fs,volume,&image->tracks[i],map,i,capacity,true,stats);
        if(one==MAP_FAILED) return MAP_FAILED;
        if(one==MAP_FULL) result=MAP_FULL;
    }
    return result;
}
/* Maps every track's file within capacity slots when they fit; otherwise
 * the data tracks' and, where one audio track is asked for by its number
 * (wanted), that one's; otherwise lists audio tracks without their files:
 * K-UI plays no disc audio, and games read audio tracks only to play them.
 * With MAP_NO_AUDIO the last from the start. *audio says whether every file
 * is there. */
#define MAP_NO_AUDIO (~0u)
static enum map_result map_tracks(struct files *files,FATFS *fs,const struct kui_volume *volume,
    const struct kui_game_image *image,struct kui_retail_manifest *map,uint32_t capacity,unsigned wanted,bool *audio) {
    enum map_result result=MAP_FULL;*audio=false;
    if(image->count>capacity) return MAP_FULL;
    for(int with_audio=wanted==MAP_NO_AUDIO?0:2;with_audio>=0 && result==MAP_FULL;--with_audio) {
        if(with_audio==1 && !wanted)continue;
        memset(map->slots,0,sizeof(map->slots));map->extent_count=0;result=MAP_OK;
        for(unsigned i=0;i<image->count && result==MAP_OK;i++)
            result=map_track(files,fs,volume,&image->tracks[i],map,i,capacity,
                with_audio==2 || image->tracks[i].control || (with_audio && i+1u==wanted),NULL);
        *audio=with_audio==2;
    }
    return result;
}
/* Hash exact logical bytes. Raw boot tracks retain their address checks in
 * the stage; a cooked boot has no sector headers, so its expected executable
 * CRC is prepared here and checked against the detached physical read. */
static enum kui_game_result extent_crc(const struct kui_game_image *image,
    uint32_t lba,uint32_t bytes,uint32_t *crc,uint32_t *failed) {
    if(!bytes || !crc) return KUI_GAME_INVALID;
    enum kui_game_result result=kui_game_image_check(image,lba,bytes/2048u+(bytes%2048u!=0u),
        KUI_GAME_SECTOR_MODE1);
    if(result!=KUI_GAME_OK) return result;
    /* The temporary logical window lets every image layout use the common
     * bounded reader. Allocation failure retains the original stack path. */
    uint8_t sector[2048],*allocated=bytes>sizeof(sector)?malloc(16u*sizeof(sector)):NULL;
    uint8_t *buffer=allocated?allocated:sector;
    uint32_t capacity=allocated?16u*sizeof(sector):sizeof(sector),value=0;
    for(uint32_t done=0;done<bytes;) {
        if(failed) *failed=lba;
        uint32_t take=bytes-done;if(take>capacity)take=capacity;
        uint32_t count=take/2048u+(take%2048u!=0u);
        result=kui_game_image_read(image,lba,count,KUI_GAME_SECTOR_MODE1,buffer,(size_t)count*2048u);
        if(result!=KUI_GAME_OK) {
            /* A batched failure does not identify one sector. Only a
             * repeatable mode failure may supply an exact diagnostic LBA;
             * rereading never changes the original refusal to success. */
            if(failed && count>1u) {
                *failed=UINT32_MAX;
                if(result==KUI_GAME_MODE &&
                   !(image->files.read==read_file && stopped(image->files.ctx))) {
                    for(uint32_t i=0;i<count;i++) {
                        enum kui_game_result diagnostic=kui_game_image_read(image,lba+i,1u,
                            KUI_GAME_SECTOR_MODE1,sector,sizeof(sector));
                        if(diagnostic==KUI_GAME_MODE){*failed=lba+i;break;}
                        if(diagnostic!=KUI_GAME_OK)break;
                    }
                }
            }
            break;
        }
        value=kui_retail_crc32(value,buffer,take);done+=take;lba+=count;
    }
    free(allocated);if(result==KUI_GAME_OK)*crc=value;return result;
}
/* Name the sector an executable read stopped at, with its raw header, so an
 * unusual or damaged image can be told apart from an unsupported layout. */
static void log_bad_sector(const struct kui_game_image *image,uint32_t lba,kui_log_fn log) {
    if(lba==UINT32_MAX) {
        log("Retail boot: executable batch failed validation; no single failing LBA was identified");
        return;
    }
    for(unsigned i=0;i<image->count;i++) {
        const struct kui_game_image_track *t=&image->tracks[i];
        if(lba<t->start_lba || lba>=t->end_lba) continue;
        log("Retail boot: executable sector LBA %u, track %u %s: %u-byte %s sectors, mode %u",
            lba,t->number,t->name,t->sector_bytes,t->control?"data":"audio",t->sector_mode);
        static uint8_t raw[KUI_GAME_RAW_BYTES];
        if(t->sector_bytes!=KUI_GAME_DATA_BYTES &&
           kui_game_image_read(image,lba,1,KUI_GAME_SECTOR_RAW,raw,sizeof(raw))==KUI_GAME_OK) {
            char hex[49];
            for(unsigned j=0;j<24u;j++) snprintf(hex+2u*j,3,"%02x",raw[j]);
            log("Retail boot: its first 24 raw bytes %s",hex);
        }
        return;
    }
    log("Retail boot: executable sector LBA %u is outside every track",lba);
}
/* Hash the complete IP-selected kernel before choosing an ABI. File size,
 * product strings and a similar-looking header never select native addresses. */
static enum kui_game_result extent_sha_crc(const struct kui_game_image *image,
    uint32_t lba,uint32_t bytes,uint8_t digest[32],uint32_t *source_crc) {
    if(!bytes || !digest) return KUI_GAME_INVALID;
    enum kui_game_result result=kui_game_image_check(image,lba,bytes/2048u+(bytes%2048u!=0u),
        KUI_GAME_SECTOR_MODE1);
    if(result!=KUI_GAME_OK) return result;
    struct kui_sha256 hash;kui_sha256_init(&hash);
    uint8_t sector[2048],*allocated=bytes>sizeof(sector)?malloc(16u*sizeof(sector)):NULL;
    uint8_t *buffer=allocated?allocated:sector;
    uint32_t capacity=allocated?16u*sizeof(sector):sizeof(sector),crc=0u;
    for(uint32_t done=0;done<bytes;) {
        uint32_t take=bytes-done;if(take>capacity)take=capacity;
        uint32_t count=take/2048u+(take%2048u!=0u);
        result=kui_game_image_read(image,lba,count,KUI_GAME_SECTOR_MODE1,buffer,(size_t)count*2048u);
        if(result!=KUI_GAME_OK)break;
        kui_sha256_update(&hash,buffer,take);
        if(source_crc)crc=kui_retail_crc32(crc,buffer,take);
        done+=take;lba+=count;
    }
    free(allocated);if(result!=KUI_GAME_OK)return result;
    kui_sha256_digest(&hash,digest);if(source_crc)*source_crc=crc;return KUI_GAME_OK;
}
/* One complete, fresh source read may supply its exact-byte CRC later in
 * this exclusive preparation. Nothing is retained across jobs or learned
 * from a saved fingerprint. Consume even a refused proof exactly once. */
struct extent_crc_proof {
    const struct kui_game_image *image;
    uint64_t epoch;
    uint32_t lba,bytes,crc32;
    bool complete;
};
/* The disc and card every native CD music launch needs. A Standard (0x800)
 * and a New (X) (0x801) CD music request are refused alike where it fails. */
static const char cdda_profile_refusal[]="unsupported CDDA profile; supported SCI/native GDI required";
static bool cdda_profile_supported(const struct kui_game_metadata *metadata,
    const struct kui_game_image *image,const struct kui_retail_manifest *map) {
    return !metadata->windows_ce && metadata->native_gd && image->format==KUI_GAME_IMAGE_GDI &&
        !image->cd_image && !image->scrambled && map->storage_transport==KUI_STORAGE_SCI;
}
static bool extent_crc_proof_take(struct extent_crc_proof *proof,
    const struct kui_game_image *image,uint32_t lba,uint32_t bytes,uint32_t *crc) {
    bool valid=proof->complete && proof->image==image && proof->lba==lba &&
        proof->bytes==bytes && proof->epoch==kui_media_mutation_epoch();
    proof->complete=false;
    if(valid)*crc=proof->crc32;
    return valid;
}
bool kui_games_retail_prepare(const char *path,struct kui_runtime_image *package,
    kui_log_fn log,kui_cancel_fn cancel) {
    return kui_games_retail_prepare_reader(path,KUI_RETAIL_READER_STANDARD,package,log,cancel);
}
static enum kui_wince_cdda_profile ce_music_profile(const struct kui_game_image *image,
        const struct kui_game_metadata *metadata) {
    if(image->format!=KUI_GAME_IMAGE_GDI || image->cd_image || image->scrambled ||
       !metadata->windows_ce || strcmp(metadata->bootfile,"0WINCEOS.BIN")) return KUI_WINCE_CDDA_NONE;
    for(enum kui_wince_cdda_profile profile=KUI_WINCE_CDDA_ARMADA;
            profile<=KUI_WINCE_CDDA_WORMS_WORLD_PARTY;profile++) {
        const struct kui_wince_cdda_disc *disc=kui_wince_cdda_disc(profile);
        if(image->count!=disc->track_count || metadata->boot_bytes!=disc->kernel_bytes ||
           (profile!=KUI_WINCE_CDDA_ARMADA && metadata->boot_lba!=disc->boot_lba) ||
           strcmp(metadata->product,disc->product)) continue;
        unsigned i=0;
        for(;i<disc->track_count;i++)
            if(image->tracks[i].start_lba!=disc->starts[i] || image->tracks[i].file_offset ||
               (image->tracks[i].sector_bytes!=2352u &&
                !(image->tracks[i].control==4u && image->tracks[i].sector_bytes==2048u &&
                  !image->tracks[i].data_offset)) ||
               image->tracks[i].control!=kui_wince_cdda_track_control(profile,i)) break;
        if(i==disc->track_count && (profile!=KUI_WINCE_CDDA_ARMADA ||
           image->tracks[3].end_lba>=KUI_ARMADA_CE_EXCERPT_START_LBA+KUI_ARMADA_CE_EXCERPT_SECTORS))
            return profile;
    }
    return KUI_WINCE_CDDA_NONE;
}
/* A WinCE GDI whose tracks the CD music modules can stream. */
static bool ce_music_image_valid(const struct kui_game_image *image,
        const struct kui_game_metadata *metadata) {
    if(!image || !metadata || image->format!=KUI_GAME_IMAGE_GDI || image->cd_image ||
       image->scrambled || !metadata->windows_ce || !metadata->boot_valid ||
       !image->count || image->count>KUI_GAME_TRACK_MAX) return false;
    struct kui_game_audio_info audio;
    if(kui_game_image_audio_info(image,&audio)!=KUI_GAME_OK ||
       audio.classification!=KUI_GAME_AUDIO_GD_HIGH_DENSITY || !audio.candidate_tracks)
        return false;
    for(unsigned i=0;i<image->count;i++) {
        const struct kui_game_image_track *track=&image->tracks[i];
        if(track->file_offset || track->end_lba<=track->start_lba ||
           (track->sector_bytes!=2352u && !(track->control==4u &&
             track->sector_bytes==2048u && !track->data_offset))) return false;
    }
    return true;
}
static enum kui_wince_cdda_profile ce_music_runtime_profile(const struct kui_game_image *image,
        const struct kui_game_metadata *metadata,const uint8_t sha[32]) {
    if(!ce_music_image_valid(image,metadata)) return KUI_WINCE_CDDA_NONE;
    return kui_wince_cdda_kernel_profile(metadata->boot_bytes,sha);
}
/* Another kernel of a sound group has its own module, named by the kernel:
 * ce-cdda-<first 12 hex digits of its SHA-256>.kui. */
#define KUI_CE_CDDA_KERNEL_PACKAGE_BYTES (sizeof(KUI_GAMES_RETAIL_CE_KERNEL_PACKAGE_PREFIX)+12u+4u)
static void ce_music_kernel_package(const uint8_t sha[32],char out[KUI_CE_CDDA_KERNEL_PACKAGE_BYTES]) {
    char hex[65];kui_hex(sha,32u,hex);
    snprintf(out,KUI_CE_CDDA_KERNEL_PACKAGE_BYTES,"%s%.12s.kui",KUI_GAMES_RETAIL_CE_KERNEL_PACKAGE_PREFIX,hex);
}
/* The module's record names this exact kernel, a sound profile and that
 * profile's stream pool. The stage admits the same kernel again by its
 * complete SHA-256 before Windows CE starts. */
static enum kui_wince_cdda_profile ce_music_kernel_record(const struct kui_runtime_image *package,
        uint32_t kernel_bytes,const uint8_t sha[32]) {
    if(!package || !package->data || !sha ||
       package->info.payload_bytes<KUI_CE_CDDA_KERNEL_RECORD_OFFSET+KUI_CE_CDDA_KERNEL_RECORD_BYTES)
        return KUI_WINCE_CDDA_NONE;
    const uint8_t *record=(const uint8_t *)package->data+KUI_CE_CDDA_KERNEL_RECORD_OFFSET;
    const uint32_t profile=le32(record+16u);
    if(memcmp(record,"KUICDK01",8u) || le32(record+8u)!=1u ||
       le32(record+12u)!=KUI_CE_CDDA_KERNEL_RECORD_BYTES ||
       profile<KUI_WINCE_CDDA_ARMADA || profile>KUI_WINCE_CDDA_WORMS_WORLD_PARTY ||
       le32(record+20u)!=kernel_bytes ||
       le32(record+24u)!=kui_wince_cdda_seed_pool((enum kui_wince_cdda_profile)profile) ||
       le32(record+28u) || memcmp(record+32u,sha,32u)) return KUI_WINCE_CDDA_NONE;
    return (enum kui_wince_cdda_profile)profile;
}
static bool armada_excerpt_seed(struct kui_runtime_image *package,
        const struct kui_game_image *image,kui_log_fn log) {
    uint8_t *data=package->data;size_t found=SIZE_MAX;
    const size_t bytes=KUI_ARMADA_CE_EXCERPT_SEED_BYTES+KUI_ARMADA_CE_EXCERPT_PCM_BYTES;
    /* Locate the one typed, initially empty seed in this trusted package.
     * Do not confuse an instruction literal with a writable PCM seed. */
    for(size_t at=KUI_RETAIL_STAGE_BLOB_OFFSET;at<=package->info.payload_bytes &&
            bytes<=package->info.payload_bytes-at;at+=4u) {
        const uint32_t *words=(const uint32_t *)(const void *)(data+at);
        if(!kui_armada_ce_excerpt_seed_valid(words) || words[KUI_ARMADA_CE_EXCERPT_SEED_PCM_CRC32]) continue;
        if(found!=SIZE_MAX) return false;
        found=at;
    }
    if(found==SIZE_MAX) return false;
    uint8_t *pcm=data+found+KUI_ARMADA_CE_EXCERPT_SEED_BYTES;
    for(size_t i=0;i<KUI_ARMADA_CE_EXCERPT_PCM_BYTES;i++) if(pcm[i]) return false;
    enum kui_game_result result=kui_game_image_read(image,KUI_ARMADA_CE_EXCERPT_START_LBA,
        KUI_ARMADA_CE_EXCERPT_SECTORS,KUI_GAME_SECTOR_RAW,pcm,KUI_ARMADA_CE_EXCERPT_PCM_BYTES);
    if(result!=KUI_GAME_OK) {log("CE music excerpt read failed: %s",kui_game_result_name(result));return false;}
    uint32_t *seed=(uint32_t *)(void *)(data+found);
    seed[KUI_ARMADA_CE_EXCERPT_SEED_PCM_CRC32]=kui_armada_ce_excerpt_crc32(pcm,KUI_ARMADA_CE_EXCERPT_PCM_BYTES);
    log("CE music test: preloaded seconds 2..4 of track 4 (%u bytes), CRC32=%08x",
        KUI_ARMADA_CE_EXCERPT_PCM_BYTES,seed[KUI_ARMADA_CE_EXCERPT_SEED_PCM_CRC32]);
    return true;
}
/* A unique typed blank CEX2 seed identifies the full-stream package. A
 * populated or malformed template cannot silently use the excerpt route. */
static size_t armada_stream_seed_find(const struct kui_runtime_image *package,
        enum kui_wince_cdda_profile profile) {
    size_t found=SIZE_MAX;
    if(!package || !package->data) return SIZE_MAX;
    const uint8_t *data=package->data;
    for(size_t at=KUI_RETAIL_STAGE_BLOB_OFFSET;at<=package->info.payload_bytes &&
            sizeof(struct kui_armada_ce_stream_seed)<=package->info.payload_bytes-at;at+=4u) {
        const uint32_t *words=(const uint32_t *)(const void *)(data+at);
        if(!kui_wince_cdda_seed_header_valid(words,profile)) continue;
        if(found!=SIZE_MAX) return SIZE_MAX;
        found=at;
    }
    return found;
}
static bool armada_stream_seed_fill(struct kui_runtime_image *package,size_t at,
        const struct kui_retail_manifest *map,enum kui_wince_cdda_profile profile,
        uint32_t kernel_bytes,kui_log_fn log) {
    if(at==SIZE_MAX || at>package->info.payload_bytes ||
       sizeof(struct kui_armada_ce_stream_seed)>package->info.payload_bytes-at ||
       !kui_wince_cdda_runtime_kernel_manifest_valid(map,kernel_bytes)) return false;
    struct kui_armada_ce_stream_seed *seed=(void *)((uint8_t *)package->data+at);
    if(!kui_wince_cdda_seed_header_valid(seed->words,profile) ||
       seed->words[KUI_ARMADA_CE_STREAM_MAP_CRC_WORD]) return false;
    for(unsigned i=0;i<sizeof(seed->wire);i++) if(seed->wire[i]) return false;
    if(kui_retail_manifest_encode(map,seed->wire)!=KUI_GAME_OK) return false;
    seed->words[KUI_ARMADA_CE_STREAM_MAP_CRC_WORD]=le32(seed->wire+16u);
    log("CE music: complete source map, %u tracks, %u extents, CRC32=%08x",
        map->track_count,map->extent_count,seed->words[KUI_ARMADA_CE_STREAM_MAP_CRC_WORD]);
    return true;
}
static bool fill_ram_patches(struct kui_runtime_image *package,
        const struct kui_game_ram_patches *patches,uint32_t exec_bytes) {
    if(!kui_game_ram_patches_enabled(patches)) return true;
    size_t found=SIZE_MAX;
    for(size_t at=KUI_RETAIL_STAGE_BLOB_OFFSET;
        at<=package->info.payload_bytes && KUI_GAME_RAM_PATCH_SEED_BYTES<=package->info.payload_bytes-at;at+=4u) {
        uint8_t *seed=(uint8_t *)package->data+at;
        /* SH literal pools can contain adjacent magic comparison words.
         * Select the complete typed header, not an eight-byte coincidence. */
        if(le32(seed)!=KUI_GAME_RAM_PATCH_SEED_MAGIC0 || le32(seed+4)!=KUI_GAME_RAM_PATCH_SEED_MAGIC1 ||
           le32(seed+8)!=KUI_GAME_RAM_PATCH_SEED_VERSION || le32(seed+12)!=KUI_GAME_RAM_PATCH_SEED_BYTES) continue;
        if(found!=SIZE_MAX || !kui_game_ram_patch_seed_blank(seed,KUI_GAME_RAM_PATCH_SEED_BYTES)) return false;
        found=at;
    }
    return found!=SIZE_MAX && kui_game_ram_patch_seed_encode((uint8_t *)package->data+found,
        KUI_GAME_RAM_PATCH_SEED_BYTES,patches,exec_bytes);
}
#include "games_cdda_trials.inc"
#include "games_native_cache.inc"
#include "games_native_cache_hint.inc"
#if KUI_VMU_GAME_CARDS
#include "games_native_owner_cache.inc"
#include "games_vmu_card.inc"
#include "vc2_ce_vmu_late_prepare.inc"
#include "vc2_ce_vmu_persist_prepare.inc"
#include "smash_native_child_prepare.inc"
#endif

static bool map_session_source(FATFS *fs,const struct kui_volume *volume,
    const char *path,uint32_t reader,struct kui_retail_manifest *out,
    char version[7],const char **problem,kui_log_fn log,kui_cancel_fn cancel,bool allow_vga,bool *selected_vga) {
    if(out)memset(out,0,sizeof(*out));
    if(version)version[0]=0;
    if(problem)*problem="invalid disc-set preparation request";
    if(!fs || !volume || !out || !version || !problem || !log || !cancel ||
       reader!=KUI_RETAIL_READER_ASYNC || kui_storage_active()!=KUI_STORAGE_SCI ||
       !volume->count || (uint64_t)volume->start+volume->count>UINT32_MAX)return false;
    struct files files={.cancel=cancel};char name[KUI_GAME_NAME_CAP];
    if(!split(path,&files,name) || stopped(&files))return false;
    struct kui_game_image *image=malloc(sizeof(*image));
    struct kui_retail_manifest *map=calloc(1,sizeof(*map));
    uint8_t *gdi=NULL;bool ok=false;
    if(!image || !map) {*problem="not enough memory to map another disc";goto done_session_map;}
    uint64_t bytes=0;
    if(stat_file(&files,name,&bytes)!=KUI_GAME_OK || !bytes || bytes>KUI_GAME_GDI_LIMIT) {
        *problem="disc-set member is missing or not a bounded GDI";goto done_session_map;
    }
    gdi=malloc((size_t)bytes);
    if(!gdi || read_file(&files,name,0,gdi,(size_t)bytes)!=KUI_GAME_OK) {
        *problem="cannot read disc-set GDI";goto done_session_map;
    }
    const struct kui_game_file_ops ops={&files,stat_file,read_file};
    enum kui_game_result r=kui_game_image_open_named(name,&ops,image);
    if(r!=KUI_GAME_OK) {*problem=kui_game_result_name(r);goto done_session_map;}
    if(image->format!=KUI_GAME_IMAGE_GDI || image->compressed || image->scrambled || image->cd_image) {
        *problem="disc switching requires original native GDI images";goto done_session_map;
    }
    struct kui_game_metadata metadata;
    const struct kui_game_metadata_ops metadata_ops={image,metadata_read,metadata_range};
    enum kui_game_metadata_status ms=kui_game_metadata_read(&metadata_ops,image->data_lba,&metadata);
    if(ms!=KUI_GAME_METADATA_OK) {*problem=kui_game_metadata_status_text(ms);goto done_session_map;}
    map->gdi_crc32=kui_retail_crc32(0,gdi,(size_t)bytes);
    char actual[KUI_GAMES_FILE_CAP+3];
    if(allow_vga)*selected_vga=select_vga_companion(name,&files,image,&metadata,&map->gdi_crc32,actual,log);
    struct kui_game_audio_info audio;
    if(!metadata.native_gd || metadata.windows_ce || !metadata.boot_valid ||
       kui_game_image_audio_info(image,&audio)!=KUI_GAME_OK || audio.candidate_tracks) {
        *problem="disc switching currently requires native GD without CDDA";goto done_session_map;
    }
    if(metadata.boot_bytes<KUI_RETAIL_TRAMPOLINE_BYTES || metadata.boot_bytes>KUI_RETAIL_EXEC_MAX_BYTES ||
       metadata.boot_lba<image->data_lba+16u ||
       kui_game_image_check(image,image->data_lba,16u,KUI_GAME_SECTOR_MODE1)!=KUI_GAME_OK) {
        *problem="disc-set boot extent is outside the admitted data session";goto done_session_map;
    }
    map->card_sectors=(uint64_t)volume->start+volume->count;
    map->partition_start=volume->start;map->partition_end=map->card_sectors;
    map->track_count=image->count;map->session_lba=image->data_lba;
    map->boot_lba=metadata.boot_lba;map->boot_bytes=metadata.boot_bytes;
    map->storage_transport=KUI_STORAGE_SCI;map->reader=reader;
    map->flags=KUI_RETAIL_IMAGE_BOOT_CRC;
    snprintf(map->title,sizeof(map->title),"%.127s",metadata.title);
    snprintf(map->product,sizeof(map->product),"%s",metadata.product);
    snprintf(map->region,sizeof(map->region),"%s",metadata.region);
    snprintf(map->bootfile,sizeof(map->bootfile),"%s",metadata.bootfile);
    r=extent_crc(image,map->session_lba,KUI_RETAIL_IP_BYTES,&map->ip_crc32,NULL);
    if(r==KUI_GAME_OK)r=extent_crc(image,map->boot_lba,map->boot_bytes,&map->boot_crc32,NULL);
    if(r!=KUI_GAME_OK) {*problem=kui_game_result_name(r);goto done_session_map;}
    if(!close_reader(&files)) {*problem="cannot close disc-set metadata reader";goto done_session_map;}
    bool audio_mapped=false;
    if(map_tracks(&files,fs,volume,image,map,KUI_RETAIL_ASYNC_SLOTS,0u,&audio_mapped)!=MAP_OK ||
       kui_retail_manifest_validate(map)!=KUI_GAME_OK) {
        *problem="disc-set member does not fit its checked 64-slot map";goto done_session_map;
    }
    if(stopped(&files)) {*problem="disc-set preparation cancelled";goto done_session_map;}
    *out=*map;snprintf(version,7,"%s",metadata.version);ok=true;
    *selected_vga=false; /* A close failure must not restart an accepted map. */
done_session_map:
    if(!close_reader(&files)) {ok=false;*problem="cannot close disc-set reader";}
    free(gdi);free(image);free(map);
    if(!ok) {memset(out,0,sizeof(*out));version[0]=0;}
    return ok;
}
bool kui_native_session_map_gdi(FATFS *fs,const struct kui_volume *volume,
    const char *path,uint32_t reader,struct kui_retail_manifest *out,
    char version[7],const char **problem,kui_log_fn log,kui_cancel_fn cancel) {
    bool used=false;
    if(map_session_source(fs,volume,path,reader,out,version,problem,log,cancel,true,&used))return true;
    if(!used || cancel())return false;
    log("VGA companion disc could not be prepared; using selected disc");
    return map_session_source(fs,volume,path,reader,out,version,problem,log,cancel,false,&used);
}
bool kui_native_session_map_file(FATFS *fs,const struct kui_volume *volume,
    const char *path,struct kui_retail_extent *extents,unsigned capacity,
    unsigned *count,uint64_t *file_bytes,const char **problem,kui_cancel_fn cancel) {
    if(count)*count=0;
    if(file_bytes)*file_bytes=0;
    if(problem)*problem="invalid return-file mapping request";
    if(!fs || !volume || !path || !extents || !capacity || capacity>=KUI_RETAIL_MANIFEST_SLOTS ||
       !count || !file_bytes || !problem || !cancel)return false;
    const char *source=!strncmp(path,"0:",2u)?path+2:path;
    const char *slash=strrchr(source,'/');
    if(source[0]!='/' || !slash || !slash[1] || strlen(slash+1)>=KUI_GAME_NAME_CAP ||
       !kui_destination_name_valid(slash+1))return false;
    struct files files={.cancel=cancel};
    size_t root_bytes=(size_t)(slash-source);
    if(root_bytes>=sizeof(files.root))return false;
    if(root_bytes) {memcpy(files.root,source,root_bytes);files.root[root_bytes]=0;}
    else strcpy(files.root,"/");
    char normalized[KUI_DEST_ROOT_CAP];
    if(!kui_destination_normalize(normalized,files.root) || strcmp(normalized,files.root))return false;
    uint64_t bytes=0;
    if(stat_file(&files,slash+1,&bytes)!=KUI_GAME_OK || !bytes || bytes>UINT32_MAX) {
        *problem="return runtime is missing or too large";return false;
    }
    struct kui_retail_manifest *map=calloc(1,sizeof(*map));
    if(!map) {*problem="not enough memory to map return runtime";return false;}
    map->track_count=1u;
    struct kui_game_image_track track={.start_lba=0u,.end_lba=(uint32_t)((bytes+511u)/512u),
        .number=1u,.control=4u,.sector_bytes=512u,.file_bytes=bytes};
    snprintf(track.name,sizeof(track.name),"%s",slash+1);
    bool ok=map_track(&files,fs,volume,&track,map,0u,capacity+1u,true,NULL)==MAP_OK;
    if(ok) {
        *count=map->extent_count;*file_bytes=bytes;
        for(unsigned i=0;i<*count;i++)extents[i]=map->slots[i+1u].extent;
    } else *problem="return runtime allocation exceeds its bounded map";
    free(map);return ok;
}
#if KUI_VMU_GAME_CARDS
/* The outer menu is native, but its supported VC2 child owns a separate CE
 * adapter. Select it only after exact source proof and an actual installed
 * capability; neither a product string nor the global native-VMU preference
 * can authorize the nested runtime on its own. */
/* 1=persistent CE adapter,3=explicit no-VMU control,0=ordinary module,
 * -1=contradictory or damaged comparison identity. */
static int smash_collection_capability(const struct kui_runtime_image *package) {
    if(!package)return 0;
    int control=kui_smash_reader_control_find(package->data,package->info.payload_bytes,NULL);
    if(control<0)return -1;
    if(kui_native_standard_module_find(package->data,package->info.payload_bytes)!=KUI_NATIVE_STANDARD_FOREGROUND)
        return control?-1:0;
    size_t at=0u;
    if(kui_native_foreground_descriptor_find(package->data,package->info.payload_bytes,&at)!=1)return control?-1:0;
    uint32_t flags=le32((const uint8_t *)package->data+at+28u);
    if(control)return flags==0u?3:-1;
    return flags==KUI_NATIVE_FOREGROUND_CAP_VC2_PERSIST?1:0;
}
static bool smash_collection_route(const struct kui_game_metadata *metadata,
    const struct kui_game_image *image,uint32_t transport,uint32_t options,
    bool patched,bool emulation_enabled,unsigned child,uint32_t ip_crc,
    const uint8_t menu_sha[32],const struct kui_runtime_image *package) {
    if(!metadata || !image || !package || !emulation_enabled || child || options || patched ||
       transport!=KUI_STORAGE_SCI || image->format!=KUI_GAME_IMAGE_GDI ||
       image->compressed || image->scrambled || image->cd_image ||
       !kui_smash_native_child_candidate(metadata) ||
       !kui_smash_native_child_menu_owner(ip_crc,metadata->boot_bytes,menu_sha))return false;
    return smash_collection_capability(package)>0;
}
struct smash_collection_request {
    struct files *files;
    const struct kui_game_metadata *metadata;
    struct kui_game_image *image;
    struct kui_retail_manifest *map;
    bool native_standard,patched,emulation_enabled;
    unsigned child;uint32_t options;
};
typedef enum kui_game_result (*smash_collection_proof_fn)(const struct smash_collection_request *,
    uint32_t *,uint8_t [32],uint32_t *);
static enum kui_game_result smash_collection_source_proof(const struct smash_collection_request *q,
    uint32_t *ip,uint8_t sha[32],uint32_t *crc) {
    enum kui_game_result result=extent_crc(q->image,q->map->session_lba,KUI_RETAIL_IP_BYTES,ip,NULL);
    return result==KUI_GAME_OK?extent_sha_crc(q->image,q->metadata->boot_lba,q->metadata->boot_bytes,sha,crc):result;
}
/* Execute the actual optional-module probe separately from later map/card
 * preparation. Source proof is an explicit read-only seam for host fixtures;
 * production always passes smash_collection_source_proof above. */
static bool smash_collection_probe(const struct smash_collection_request *q,
    struct kui_runtime_image *package,bool *selected,uint32_t *menu_crc,
    const char **launch_package,const char **problem,kui_log_fn log,kui_cancel_fn cancel,
    smash_collection_proof_fn proof) {
    *selected=false;
    if(!q->native_standard || q->child || !q->emulation_enabled || q->options || q->patched ||
       q->map->storage_transport!=KUI_STORAGE_SCI || q->image->format!=KUI_GAME_IMAGE_GDI ||
       q->image->compressed || q->image->scrambled || q->image->cd_image ||
       !kui_smash_native_child_candidate(q->metadata))return true;
    const char *physical=kui_native_standard_package(false);FILINFO installed;char resolved[192];
    FRESULT present=kui_runtime_resolve_path(physical,resolved,sizeof(resolved))?
        f_stat(resolved,&installed):FR_INVALID_NAME;
    if(present==FR_NO_FILE || present==FR_NO_PATH)return true;
    if(present!=FR_OK) {*problem="cannot inspect the Smash Pack collection loader";return false;}
    if(installed.fattrib&AM_DIR) {*problem="Smash Pack collection loader path is a directory";return false;}
    if(!close_reader(q->files)) {*problem="cannot close metadata reader";return false;}
    enum kui_runtime_result result=kui_runtime_read(physical,package,log,cancel);
    if(result!=KUI_RUNTIME_OK) {*problem="Smash Pack collection loader is unreadable or corrupt";return false;}
    if(!layout_codec(package,false,false,KUI_ZSO_LZ4) ||
       kui_native_standard_module_find(package->data,package->info.payload_bytes)==KUI_NATIVE_STANDARD_REFUSED) {
        *problem="Smash Pack collection loader capability is invalid";return false;
    }
    int adapter=smash_collection_capability(package);
    if(adapter<0) {*problem="Smash Pack comparison03 tag is invalid or contradicts its loader capability";return false;}
    if(adapter>0) {
        uint8_t menu_sha[32];uint32_t ip=0u,crc=0u;
        enum kui_game_result source=proof(q,&ip,menu_sha,&crc);
        if(source!=KUI_GAME_OK) {*problem=kui_game_result_name(source);return false;}
        *selected=crc==KUI_SMASH_NATIVE_MENU_CRC32 && smash_collection_route(q->metadata,q->image,
            q->map->storage_transport,q->options,q->patched,q->emulation_enabled,q->child,ip,menu_sha,package);
        if(*selected) {
            q->map->ip_crc32=ip;*menu_crc=crc;*launch_package=physical;
            log(adapter==3?
                "Smash Pack: exact collection menu verified; selecting no-VMU/no-reservation comparison03 independently of the native VMU preference":
                "Smash Pack: exact collection menu verified; selecting VC2 shared-card loader independently of the native VMU preference");
        }
    }
    if(!*selected)kui_runtime_free(package);
    return true;
}
/* Prefer the separate native-menu adapter when it is installed. Its presence
 * is not source authority: the original IP and full menu SHA/CRC are checked
 * before routing. An absent adapter leaves the accepted CE collection path
 * available. An inspected different source needs no second menu hash. */
static bool smash_native_menu_probe(const struct smash_collection_request *q,
    struct kui_runtime_image *package,bool *selected,bool *examined,uint32_t *menu_crc,
    const char **launch_package,const char **problem,kui_log_fn log,kui_cancel_fn cancel,
    smash_collection_proof_fn proof) {
    *selected=false;*examined=false;
    if(!q->native_standard || q->child || !q->emulation_enabled || q->options || q->patched ||
       q->map->storage_transport!=KUI_STORAGE_SCI || q->image->format!=KUI_GAME_IMAGE_GDI ||
       q->image->compressed || q->image->scrambled || q->image->cd_image ||
       !kui_smash_native_child_candidate(q->metadata))return true;
    FILINFO installed;char resolved[192];
    bool bundled=kui_runtime_bundle_contains(KUI_SMASH_MENU_LOADER_PACKAGE);
    bool resolved_ok=kui_runtime_resolve_path(KUI_SMASH_MENU_LOADER_PACKAGE,resolved,sizeof(resolved));
    bool replacement=resolved_ok && strcmp(resolved,KUI_SMASH_MENU_LOADER_PACKAGE);
    FRESULT present=bundled?FR_OK:
        resolved_ok?
        f_stat(resolved,&installed):FR_INVALID_NAME;
    if((present==FR_NO_FILE || present==FR_NO_PATH) && !replacement)return true;
    *examined=true;
    if(present!=FR_OK) {*problem="cannot inspect the Smash Pack native menu loader";return false;}
    if(!bundled && (installed.fattrib&AM_DIR)) {*problem="Smash Pack native menu loader path is a directory";return false;}
    if(!close_reader(q->files)) {*problem="cannot close metadata reader";return false;}
    if(kui_runtime_read(KUI_SMASH_MENU_LOADER_PACKAGE,package,log,cancel)!=KUI_RUNTIME_OK) {
        *problem="Smash Pack native menu loader is unreadable or corrupt";return false;
    }
    size_t at=0u,cap_at=0u;
    if(!layout(package,false) ||
       kui_native_standard_module_find(package->data,package->info.payload_bytes)!=KUI_NATIVE_STANDARD_FOREGROUND ||
       kui_native_foreground_descriptor_find(package->data,package->info.payload_bytes,&at)!=1 ||
       le32((const uint8_t *)package->data+at+28u)!=KUI_NATIVE_FOREGROUND_CAP_SMASH_MENU ||
       kui_smash_reader_control_find(package->data,package->info.payload_bytes,NULL)!=0 ||
       kui_smash_menu_loader_capability_find(package->data,package->info.payload_bytes,&cap_at)!=1 ||
       (le32((const uint8_t *)package->data+cap_at+8u)==2u?
        kui_smash_menu_collection_find(package->data,package->info.payload_bytes):
        kui_smash_menu_loader_seed_find(package->data,package->info.payload_bytes))==SIZE_MAX ||
       kui_smash_menu_return_seed_find(package->data,package->info.payload_bytes)==SIZE_MAX) {
        *problem="Smash Pack native menu loader capability or blank seed is invalid";return false;
    }
    uint8_t sha[32];uint32_t ip=0u,crc=0u;
    enum kui_game_result source=proof(q,&ip,sha,&crc);
    if(source!=KUI_GAME_OK) {*problem=kui_game_result_name(source);return false;}
    *selected=crc==KUI_SMASH_NATIVE_MENU_CRC32 &&
        kui_smash_native_child_menu_owner(ip,q->metadata->boot_bytes,sha);
    if(*selected) {
        q->map->ip_crc32=ip;*menu_crc=crc;*launch_package=KUI_SMASH_MENU_LOADER_PACKAGE;
        log("Smash Pack: exact original menu verified; preparing native Genesis selections with the shared A1 card");
    } else kui_runtime_free(package);
    return true;
}
static bool smash_collection_select(const struct smash_collection_request *q,
    struct kui_runtime_image *package,bool *selected,bool *native_menu,uint32_t *menu_crc,
    const char **launch_package,const char **problem,kui_log_fn log,kui_cancel_fn cancel,
    smash_collection_proof_fn proof) {
    bool examined=false;*selected=false;*native_menu=false;
    if(!smash_native_menu_probe(q,package,native_menu,&examined,menu_crc,
        launch_package,problem,log,cancel,proof))return false;
    *selected=*native_menu;
    return examined || smash_collection_probe(q,package,selected,menu_crc,
        launch_package,problem,log,cancel,proof);
}
/* The manifest wire requires every byte after a text field's first NUL to
 * be zero. A shorter child filename must retire the original menu's tail. */
static void smash_native_boot_target(struct kui_game_metadata *metadata,
    struct kui_retail_manifest *map,uint32_t lba,uint32_t bytes) {
    metadata->boot_lba=map->boot_lba=lba;metadata->boot_bytes=map->boot_bytes=bytes;
    memset(metadata->bootfile,0,sizeof(metadata->bootfile));
    memset(map->bootfile,0,sizeof(map->bootfile));
    memcpy(metadata->bootfile,"MDE_US.BIN",sizeof("MDE_US.BIN"));
    memcpy(map->bootfile,"MDE_US.BIN",sizeof("MDE_US.BIN"));
}
#include "smash_menu_capsule_prepare.inc"
#include "games_pack_hook.inc"
#endif
#if KUI_PACK_ROUTE
#include "games_pack_route.inc"
#endif
static bool native_repeat_session_safe(const struct kui_native_session_request *session) {
    if(!session)return true;
    if(session->count>KUI_NATIVE_SESSION_DISC_MAX)return false;
    for(unsigned i=0u;i<session->count;++i) {
        const char *path=session->paths[i];
        if(!memchr(path,0,sizeof(session->paths[i])) || native_cache_in_tree(path,"/kui/gmcache"))
            return false;
    }
    return true;
}
static char last_refusal[192];
const char *kui_games_retail_last_refusal(void) {return last_refusal;}
/* Two more ways to prepare a launch again, beside the pack route's: with CD
 * music Off, on the game's own CD music reader and without the audio tracks'
 * files, so that it plays silence in their place (docs/cdda-music-off.md);
 * and as the settings say, for a copy that reader was not made for. */
enum {LAUNCH_SILENT=16u,LAUNCH_AS_SET};
#if KUI_VMU_GAME_CARDS
/* Only for what starts with CD music On as well; `options` are the reader's
 * bits as asked for. */
static bool needs_own_reader(const struct kui_game_metadata *metadata,const struct kui_game_image *image,
    const struct kui_retail_manifest *map,uint32_t options) {
    struct kui_game_audio_info audio;
    const struct cdda_trial *own=options<=KUI_RETAIL_READER_ASYNC_EAGER &&
        cdda_profile_supported(metadata,image,map)?cdda_trial_find(metadata):NULL;
    return own && own->bytes==metadata->boot_bytes && cdda_trial_always(own,options) &&
        kui_game_image_audio_info(image,&audio)==KUI_GAME_OK &&
        audio.classification==KUI_GAME_AUDIO_GD_HIGH_DENSITY && audio.candidate_tracks;
}
#endif
/* A refusal without its advice to set CD music Off, which it is. */
static const char *refusal_silent(const char *problem) {
    static char text[192]; /* The storage worker owns it until cleanup. */
    const char *advice=strstr(problem,", or set CD music Off");
    if(!advice)advice=strstr(problem,". Set CD music Off");
    if(!advice)return problem;
    snprintf(text,sizeof(text),"%.*s",(int)(advice-problem),problem);
    return text;
}
static bool prepare_source(const char *path,uint32_t reader,const struct kui_game_ram_patches *patches,
    const struct kui_vmu_game_selection *selection,const struct kui_native_session_request *session,
    bool reporting,struct kui_runtime_image *package,kui_log_fn log,kui_cancel_fn cancel,unsigned smash_child,bool allow_vga,bool *selected_vga,unsigned *pack_route) {
#if KUI_PACK_ROUTE
    const unsigned pack_way=*pack_route;
#endif
    const bool silent=*pack_route==LAUNCH_SILENT;
    last_refusal[0]=0;
    native_cache_cart_route=native_cache_exp_route=false;
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
    native_cache_b1_route=false;
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
    native_cache_pd202_route=false;
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
    native_cache_early_rows_route=false;
#endif
    if(!package) return false;
    *package=(struct kui_runtime_image){0};
    if(!log || !cancel) return false;
    kui_smash_launch_timing_phase(KUI_SMASH_UI_METADATA);
    const struct kui_game_ram_patches off={0};
    if(!patches) patches=&off;
    if(!kui_game_ram_patches_valid(patches)) {log("RAM patches: invalid address or duplicate target");return false;}
    const bool patched=kui_game_ram_patches_enabled(patches);
    const bool smash_native=smash_child!=KUI_SMASH_NATIVE_CHILD_NONE;
#if !KUI_VMU_GAME_CARDS
    if(smash_native) {log("Smash Pack native test needs the matching Games UI");return false;}
#endif
    if(smash_native && (!kui_smash_native_child_name(smash_child) || reader || patched)) {
        log("Smash Pack native test requires Standard, original boot, CD music and RAM patches Off");return false;
    }
    /* The virtual card's slot chooses the module; it is not a launch option.
     * An A1 game takes the same preparation, proofs and card as A2. */
    const uint32_t requested_options=reader&~KUI_GAMES_RETAIL_VIRTUAL_A1;
    struct kui_game_ram_patches applied_patches={0};
    const bool zso=zso_path(path);
    const enum kui_zso_codec codec=(reader&KUI_GAMES_RETAIL_LZO)?KUI_ZSO_LZO1X:KUI_ZSO_LZ4;
    if(codec!=KUI_ZSO_LZ4 && !zso) {log("LZO codec selection requires a ZSO image");return false;}
    const bool ce=(reader&KUI_GAMES_RETAIL_CE_PROBE)!=0;
    const bool descramble=(reader&KUI_GAMES_RETAIL_DESCRAMBLE)!=0;
    const bool plain=(reader&KUI_GAMES_RETAIL_BOOT_PLAIN)!=0;
    const bool cdda=(reader&KUI_GAMES_RETAIL_CDDA)!=0;
    const bool ce_excerpt=(reader&KUI_GAMES_RETAIL_CE_EXCERPT)!=0;
    const bool virtual_a1=(reader&KUI_GAMES_RETAIL_VIRTUAL_A1)!=0;
    if(patched && (ce || cdda || ce_excerpt)) {
        log("RAM patches require a native game with CD music Off");return false;
    }
    reader&=~(KUI_GAMES_RETAIL_CE_PROBE | KUI_GAMES_RETAIL_DESCRAMBLE | KUI_GAMES_RETAIL_BOOT_PLAIN |
        KUI_GAMES_RETAIL_CDDA | KUI_GAMES_RETAIL_CE_EXCERPT | KUI_GAMES_RETAIL_LZO | KUI_GAMES_RETAIL_VIRTUAL_A1);
    if(zso && (ce || cdda || ce_excerpt || patched || reader!=KUI_RETAIL_READER_STANDARD)) {
        log("ZSO needs native Standard reader, CD music Off and RAM patches Off");return false;
    }
    if(ce_excerpt && (!ce || cdda || descramble || plain || reader!=KUI_RETAIL_READER_ASYNC)) {
        log("CE CD music requires its separate background profile");return false;
    }
    if(cdda && (ce || descramble || plain ||
       (reader!=KUI_RETAIL_READER_STANDARD && reader!=KUI_RETAIL_READER_ASYNC))) {
        log("CDDA launch: unsupported profile; use native GDI, standard reader and original boot encoding");
        return false;
    }
    if((ce && (descramble || plain)) || (descramble && plain)) {
        log("Retail boot: invalid boot encoding choice");return false;
    }
    const bool native_dual=!ce && !cdda && !ce_excerpt && !zso &&
        (reader==KUI_RETAIL_READER_ASYNC || reader==KUI_RETAIL_READER_ASYNC_EAGER);
    const bool native_standard=!ce && !cdda && !ce_excerpt && !zso && reader==KUI_RETAIL_READER_STANDARD;
    /* CD music with Background New (X): the CD music reader, decided once the
     * executable is known. Toy Commander and MDK2 keep their adapters. */
    bool cdda_reader=false,cdda_adapter_kept=false;
    /* The title routes share a lease size, but use different readers. */
    bool cdda_cart=false,cdda_exp=false;
    /* C-L batch 1: a listed pressing takes its own trial reader. */
    const struct cdda_trial *trial=NULL;
    struct extent_crc_proof cdda_binding_proof={0};
    /* The admitted CD music reader, named again last in the log, where the
     * Diagnostics page shows it beside the result. */
    struct kui_runtime_info cdda_reader_module={0};bool cdda_reader_admitted=false;
#if KUI_VMU_GAME_CARDS
    bool standard_virtual_a2=false,foreground_control=false,vc2_late=false,vc2_persist=false;
    bool smash_collection=false,smash_native_menu=false;uint32_t smash_menu_crc=0u;
    uint32_t foreground_slots=KUI_RETAIL_ASYNC_SLOTS;
#endif
    if(native_dual && patched) {
        log("Native virtual-A2 background testing requires RAM patches Off");return false;
    }
    struct files files={.cancel=cancel};char name[KUI_GAME_NAME_CAP];
    if(!split(path,&files,name) || stopped(&files)) {log("Retail boot: invalid path or cancelled");return false;}
    /* A failure report is subject to the same reserved-directory rule as
     * a successful launch. Establish it before native timing is activated. */
    char report_root[KUI_GAME_LAUNCH_SETTINGS_PATH_CAP];
    bool report_safe=!strcmp(files.root,"/") ||
        (kui_game_launch_settings_normalize(report_root,files.root) && strcmp(report_root,"/kui/apps/games"));
    kui_smash_launch_timing_report_allowed(report_safe);
    if(!kui_sd_connect()) {log("Retail boot: storage unavailable");return false;}
    FATFS fs;bool ok=false,prepare_again=false;const char *problem="cannot mount storage";
    struct kui_retail_manifest *map=NULL;struct kui_game_image *image=NULL;uint8_t *gdi=NULL;
    struct extent_crc_proof ce_kernel_proof={0};
    struct native_repeat_record *pending_repeat=NULL;
    /* The generic Windows CE module's map capacity (its 0x140 record), and
     * Armada's CD music route with its virtual card. */
    uint32_t background_slots=KUI_RETAIL_ASYNC_SLOTS;
    bool all_on=false;
    struct kui_retail_zso_manifest *zso_map=NULL;
    const char *vmu_package=NULL;
    enum kui_vmu_launch_route vmu_route=KUI_VMU_LAUNCH_ORDINARY;
    if(!kui_mount(&fs,log)) goto done;
    bool emulation_enabled=true;
    /* This preference controls native virtual cards. Separate WinCE modules
     * neither consult it nor inherit a failure from damaged native settings. */
    if(!ce && !ce_excerpt && !smash_native) {
        if(!kui_vmu_emulation_settings_load(&emulation_enabled,log)) {
            problem="cannot read the saved VMU emulation setting; check VMU tools";goto done;
        }
        log("Native VMU emulation: %s; background reader selection is unchanged",emulation_enabled?"On":"Off");
    }
    if(kui_vmu_launch_history_begin_mounted) {
        KUI_SMASH_TIME_SPAN(early_resume_time,KUI_SMASH_UI_EARLY_RESUME);
        kui_vmu_launch_history_begin_mounted(log,cancel);
        KUI_SMASH_TIME_END(early_resume_time);
    }
#if !KUI_VMU_GAME_CARDS
    if(native_dual && !emulation_enabled) {
        problem="VMU Off needs the matching toggle-capable Games UI and native module";goto done;
    }
#endif
    uint64_t size=0;
    if(stat_file(&files,name,&size)!=KUI_GAME_OK || !size) {
        problem="selected image missing or unreadable";goto done;
    }
    size_t fingerprint_bytes=size>KUI_GAME_GDI_LIMIT?KUI_GAME_GDI_LIMIT:(size_t)size;
    map=calloc(1,sizeof(*map));image=malloc(sizeof(*image));gdi=malloc(fingerprint_bytes);
    if(!map || !image || !gdi) {problem="insufficient memory to prepare selected image";goto done;}
    if(read_file(&files,name,0,gdi,fingerprint_bytes)!=KUI_GAME_OK) {problem="cannot read image header";goto done;}
    struct kui_game_file_ops file_ops={&files,stat_file,read_file};
    enum kui_game_result r=kui_game_image_open_named_codec(name,&file_ops,codec,image);
    if(r!=KUI_GAME_OK) {
        problem=r==KUI_GAME_UNSUPPORTED?
            "unsupported image layout; compressed images need the import tool":kui_game_result_name(r);
        goto done;
    }
    if(image->compressed!=zso) {problem="compressed image/backend mismatch";goto done;}
    map->storage_transport=kui_storage_active();
    if(zso && map->storage_transport!=KUI_STORAGE_SCI) {
        problem="ZSO direct launch needs SCI microSD";goto done;
    }
    if(map->storage_transport>KUI_STORAGE_IDE) {problem="storage transport not selected";goto done;}
    if(native_dual && map->storage_transport!=KUI_STORAGE_SCI) {
        problem="native X/Y virtual-A2 readers require SCI microSD";goto done;
    }
    log("Retail boot storage: %s",map->storage_transport==KUI_STORAGE_SCIF?"SCIF microSD":
        map->storage_transport==KUI_STORAGE_SCI?"SCI microSD":"IDE / CF");
    struct kui_game_metadata metadata;struct kui_game_metadata_ops metadata_ops={image,metadata_read,metadata_range};
    enum kui_game_metadata_status ms=kui_game_metadata_read(&metadata_ops,image->data_lba,&metadata);
    if(ms!=KUI_GAME_METADATA_OK) {problem=kui_game_metadata_status_text(ms);goto done;}
#if KUI_VMU_GAME_CARDS
#if KUI_PACK_ROUTE
    if(!emulation_enabled && !smash_native && pack_route_own_card(&metadata,image,map->storage_transport,
       requested_options,patched,log))emulation_enabled=true;
#endif
    /* On covers the games run with it on a console. Every other game is
     * launched exactly as with the preference Off. */
    if(emulation_enabled && !ce && !ce_excerpt && !smash_native && !kui_game_vmu_tested(metadata.product)) {
        emulation_enabled=false;
        log("Native VMU emulation: not tested with this game; the real VMU is used");
    }
#endif
#if KUI_PACK_ROUTE
    /* A pack disc's launch is prepared again from the start, with its
     * reader's options: every check then sees what it launches. */
    if(pack_way==PACK_ROUTE_NONE && !smash_native) {
        *pack_route=pack_route_choose(&metadata,image,map->storage_transport,requested_options,
            patched,emulation_enabled,log);
        if(*pack_route!=PACK_ROUTE_NONE) {prepare_again=true;goto done;}
    }
#endif
#if KUI_VMU_GAME_CARDS
    if(!*pack_route && !smash_native && !patched && !emulation_enabled &&
       needs_own_reader(&metadata,image,map,requested_options)) {
        log("CD music Off: this game still takes its own CD music reader, without music");
        *pack_route=LAUNCH_SILENT;prepare_again=true;goto done;
    }
#endif
    map->gdi_crc32=kui_retail_crc32(0,gdi,fingerprint_bytes);
    char companion_path[KUI_GAMES_FILE_CAP+3];
    if(allow_vga)*selected_vga=select_vga_companion(name,&files,image,&metadata,&map->gdi_crc32,companion_path,log);
    const char *source_path=allow_vga && *selected_vga?companion_path+2:path;
    map->track_count=image->count;map->session_lba=image->data_lba;
    if(image->cd_image)map->flags|=KUI_RETAIL_IMAGE_CD;
    log("Retail image: %s, session LBA %u",kui_game_image_format_name(image->format),map->session_lba);
    if(cdda && reader==KUI_RETAIL_READER_ASYNC) {
        /* CD music with Background New (X). A disc or card no CD music
         * launch can use is refused as a 0x800 launch is, before the program
         * or a module is read. Only these sizes can bind an exact adapter
         * (native_cdda_compat.h): such an executable keeps its adapter, with
         * the Standard reader, on the image that launches, and its CRC is
         * read once. Every other one takes the CD music reader, which has no
         * virtual VMU. The US Toy Commander takes it too with Virtual VMU
         * Off, as the PAL one does (the reader's rule knows both programs);
         * with Virtual VMU On it keeps its adapter, which has one. */
        if(!cdda_profile_supported(&metadata,image,map)) {problem=cdda_profile_refusal;goto done;}
        enum kui_native_cdda_binding binding=KUI_NATIVE_CDDA_NONE;
        if(metadata.boot_bytes==748444u || metadata.boot_bytes==750804u) {
            uint32_t crc=0u,failed=metadata.boot_lba;
            const uint64_t epoch=kui_media_mutation_epoch();
            r=extent_crc(image,metadata.boot_lba,metadata.boot_bytes,&crc,&failed);
            if(r==KUI_GAME_MODE) log_bad_sector(image,failed,log);
            if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
            binding=kui_native_cdda_boot_binding(metadata.boot_bytes,crc);
            if(binding==KUI_NATIVE_CDDA_TOY && !emulation_enabled) {
                log("CD music: the US Toy Commander takes the CD music reader");
                binding=KUI_NATIVE_CDDA_NONE;
            }
            if(binding!=KUI_NATIVE_CDDA_NONE && epoch==kui_media_mutation_epoch())
                cdda_binding_proof=(struct extent_crc_proof){image,epoch,
                    metadata.boot_lba,metadata.boot_bytes,crc,true};
        }
        if(binding!=KUI_NATIVE_CDDA_NONE) {
            log("CD music: this executable keeps its %s adapter",binding==KUI_NATIVE_CDDA_MDK2?"MDK2":"Toy Commander");
            reader=KUI_RETAIL_READER_STANDARD;cdda_adapter_kept=true;
        } else if(emulation_enabled) {
            problem="This CD music reader has no virtual VMU, and Virtual VMU is On."
                " Set CD music Off, or Virtual VMU Off; saves then need a real VMU";goto done;
        } else {
            cdda_reader=true;
            trial=cdda_trial_find(&metadata);
            if(trial && trial->bytes!=metadata.boot_bytes) {
                problem="This copy's program is not the size its CD music reader was made for."
                    " Set CD music Off to play it";goto done;
            }
            /* The two small-lease readers each take listed programs only, by
             * size and then CRC-32: CART's, and Expendable US and PAL's
             * (docs/cdda-r3-merge-spec.md). Every other program takes the
             * standard reader. */
            if(!trial && (kui_native_exp_lease_size(metadata.boot_bytes) || kui_native_cart_lease_size(metadata.boot_bytes))) {
                uint32_t crc=0u,failed=metadata.boot_lba;
                r=extent_crc(image,metadata.boot_lba,metadata.boot_bytes,&crc,&failed);
                if(r==KUI_GAME_MODE) log_bad_sector(image,failed,log);
                if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
                cdda_exp=kui_native_exp_lease_program(metadata.boot_bytes,crc);
                cdda_cart=!cdda_exp && kui_native_cart_lease_program(metadata.boot_bytes,crc);
                if(cdda_exp) {
                    native_cache_exp_route=true;
                    log("CD music: this program takes the Expendable lease reader");
                }
                if(cdda_cart) {
                    native_cache_cart_route=true;
                    log("CD music: this program takes the CART lease reader");
                }
            }
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
            if(trial && (trial->reader==&trial_b1 || trial->reader==&trial_fp)) {
                native_cache_b1_route=true;
                log("CD music: this program takes the B1 arena reader");
            }
#endif
#if defined(KUI_NATIVE_ROGUE_SPEAR) && KUI_NATIVE_ROGUE_SPEAR
            /* Its record is round B1's kind (docs/cdda-rogue-spear-study.md 6.3). */
            if(trial && trial->reader==&trial_r) {
                native_cache_b1_route=true;
                log("CD music: this program takes Rogue Spear's reader");
            }
#endif
#if defined(KUI_NATIVE_QUAKE3) && KUI_NATIVE_QUAKE3
            /* Its record is round B1's kind (docs/pack-quake3-cdda-spec.md 5.2). */
            if(trial && trial->reader==&trial_q3) {
                native_cache_b1_route=true;
                log("CD music: this program takes Quake III's reader");
            }
#endif
#if defined(KUI_NATIVE_VRALLY) && KUI_NATIVE_VRALLY
            /* Their records are round B1's kind (docs/cdda-v-rally-study.md 7.3). */
            if(trial && trial->reader==&trial_vr) {
                native_cache_b1_route=true;
                log("CD music: this program takes the V-Rally reader");
            }
#endif
#if defined(KUI_NATIVE_B2_ARENA) && KUI_NATIVE_B2_ARENA
            /* Their records are round B1's kind (docs/cdda-b2-build.md). */
            if(trial && trial->reader==&trial_b2) {
                native_cache_b1_route=true;
                log("CD music: this program takes the B2 arena reader");
            }
#endif
#if (defined(KUI_NATIVE_MK_GOLD) && KUI_NATIVE_MK_GOLD) || (defined(KUI_NATIVE_RALLY_LOCK) && KUI_NATIVE_RALLY_LOCK)
            if(trial && trial->reader==&trial_mk) {
                native_cache_b1_route=true;
                log("CD music: this program takes the Mortal Kombat Gold reader");
            }
#endif
#if defined(KUI_NATIVE_MK_EUROPE) && KUI_NATIVE_MK_EUROPE
            if(trial && trial->reader==&trial_mke) {
                native_cache_b1_route=true;
                log("CD music: this program takes Mortal Kombat Gold's European reader");
            }
#endif
#if defined(KUI_NATIVE_HOOPZ) && KUI_NATIVE_HOOPZ
            if(trial && trial->reader==&trial_hs) {
                native_cache_b1_route=true;
                log("CD music: this program takes the NBA Hoopz and Worldwide Soccer reader");
            }
#endif
#if defined(KUI_NATIVE_RALLY_EUROPE) && KUI_NATIVE_RALLY_EUROPE
            if(trial && trial->reader==&trial_spe) {
                native_cache_b1_route=true;
                log("CD music: this program takes South Park Rally's European reader");
            }
#endif
#if defined(KUI_NATIVE_DEEP_FIGHTER) && KUI_NATIVE_DEEP_FIGHTER
            if(trial && trial->reader==&trial_df) {
                native_cache_b1_route=true;
                log("CD music: this program takes Deep Fighter's reader");
            }
#endif
#if defined(KUI_NATIVE_FISHEYES) && KUI_NATIVE_FISHEYES
            if(trial && trial->reader==&trial_few) {
                native_cache_b1_route=true;
                log("CD music: this program takes Fisheyes Wild's reader");
            }
#endif
#if defined(KUI_NATIVE_GGX_ARENA) && KUI_NATIVE_GGX_ARENA
            if(trial && trial->reader==&trial_ggx) {
                native_cache_b1_route=true;
                log("CD music: this program takes Guilty Gear X's reader");
            }
#endif
#if defined(KUI_NATIVE_GGS_ARENA) && KUI_NATIVE_GGS_ARENA
            if(trial && trial->reader==&trial_ggs) {
                native_cache_b1_route=true;
                log("CD music: this program takes the Guilty Gear X sample's reader");
            }
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
            if(trial && trial->reader==&trial_pd202) {
                native_cache_pd202_route=true;
                log("CD music: this program takes the pd 2.02 reader");
            }
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
            if(trial && trial->reader==&trial_w) {
                native_cache_early_rows_route=true;
                log("CD music: this program takes the early rows reader");
            }
#endif
            if(trial)log("CD music C-L trial: %s %s",metadata.product,trial->reader->build);
            else if(!cdda_cart && !cdda_exp)
                log("CD music: New (X) with Virtual VMU Off takes the CD music reader");
#if defined(KUI_NATIVE_GGX_ARENA) && KUI_NATIVE_GGX_ARENA
            if(trial && trial->reader==&trial_ggx)
                log("CD music reader: music plays with the game's AICADRV driver");
            else
#endif
#if defined(KUI_NATIVE_GGS_ARENA) && KUI_NATIVE_GGS_ARENA
            if(trial && trial->reader==&trial_ggs)
                log("CD music reader: music plays with the game's AICADRV driver");
            else
#endif
            log("CD music reader: music plays with MANATEE, NAMIHEI or AUDIO64 drivers only");
            /* The owner's images have raw tracks; cooked ones are untested. */
            for(unsigned i=0;i<image->count;i++)
                if(image->tracks[i].sector_bytes==KUI_GAME_DATA_BYTES) {
                    log("CD music reader: cooked data tracks found; only raw ones are tested");break;
                }
        }
    }
    if((native_standard || native_dual || cdda_reader) && metadata.native_gd)
        kui_smash_launch_timing_native(source_path,KUI_BUILD_ID,metadata.product,
            silent?"CD music reader, silent":cdda_reader?"CD music reader, New (X)":native_dual?
            (reader==KUI_RETAIL_READER_ASYNC?"Background New":"Background Legacy"):"Standard",
            emulation_enabled,0u,0u);
    enum kui_wince_cdda_profile music_profile=KUI_WINCE_CDDA_NONE;
    /* CD music for another kernel of a sound group: its own module. */
    bool ce_kernel_module=false;
    uint8_t ce_kernel_sha[32]={0};
    char ce_kernel_package[KUI_CE_CDDA_KERNEL_PACKAGE_BYTES]="";
    char ce_kernel_label[64]="";
    const char *launch_package=zso?(codec==KUI_ZSO_LZO1X?KUI_GAMES_RETAIL_LZO_PACKAGE:KUI_GAMES_RETAIL_ZSO_PACKAGE):ce?KUI_GAMES_RETAIL_CE_PACKAGE:KUI_GAMES_RETAIL_PACKAGE;
    /* With Virtual VMU Off neither module emulates a card, so Off always
     * takes the A2 module and its unchanged reader. */
    const bool dual_a1=native_dual && virtual_a1 && emulation_enabled;
    if(native_dual)launch_package=kui_native_background_package(reader,dual_a1);
    if(cdda_reader)launch_package=trial?trial->reader->path:cdda_exp?KUI_GAMES_RETAIL_NATIVE_CDDA_EXP_PACKAGE:
        cdda_cart?KUI_GAMES_RETAIL_NATIVE_CDDA_CART_PACKAGE:KUI_GAMES_RETAIL_NATIVE_CDDA_PACKAGE;
    if(dual_a1) log("Virtual card in A1 for this game: %s",launch_package);
#if KUI_VMU_GAME_CARDS
    if(native_standard) launch_package=smash_native?KUI_SMASH_NATIVE_CHILD_PACKAGE:kui_native_standard_package(emulation_enabled);
#if KUI_PACK_ROUTE
    if(pack_way==PACK_ROUTE_READER)launch_package=KUI_GAMES_RETAIL_PACK_PACKAGE;
#endif
#else
    (void)native_standard;
#endif
    enum kui_runtime_result rr=KUI_RUNTIME_OK;
#if KUI_VMU_GAME_CARDS
    kui_smash_launch_timing_phase(KUI_SMASH_UI_MENU_PROOF);
    const struct smash_collection_request request={&files,&metadata,image,map,
        native_standard,patched,emulation_enabled,smash_child,requested_options};
    if(!smash_collection_select(&request,package,&smash_collection,&smash_native_menu,&smash_menu_crc,
        &launch_package,&problem,log,cancel,smash_collection_source_proof))goto done;
    if(smash_native_menu)kui_smash_launch_timing_native(source_path,KUI_BUILD_ID,metadata.product,
        "Smash Pack / Standard",emulation_enabled,package->info.crc32,package->info.payload_bytes);
#endif
    /* The CD music reader's file, as a manual copy: what to copy, or the
     * setting that leaves it out. */
    static const char cdda_reader_file[]="The CD music reader file is missing or unreadable on this card."
        " Copy KUI/apps/games/retail-native-cdda.kui, or set CD music Off";
    static const char cdda_reader_refused[]="The file at the CD music reader's path is not one K-UI can use."
        " Recopy KUI/apps/games/retail-native-cdda.kui, or set CD music Off";
    static const char cdda_cart_file[]="The CART lease reader file is missing or unreadable on this card."
        " Copy KUI/apps/games/retail-native-cdda-cart.kui, or set CD music Off";
    static const char cdda_cart_refused[]="The file at the CART lease reader's path is not one K-UI can use."
        " Recopy KUI/apps/games/retail-native-cdda-cart.kui, or set CD music Off";
    static const char cdda_exp_file[]="Expendable reader missing or unreadable."
        " Copy KUI/apps/games/retail-native-cdda-exp.kui, or set CD music Off";
    static const char cdda_exp_refused[]="Expendable reader does not match this K-UI."
        " Recopy KUI/apps/games/retail-native-cdda-exp.kui, or set CD music Off";
    /* A game with a reader of its own: only a hand-copied file brings it. */
    const char *const cdda_file_problem=trial?cdda_trial_problem(trial->reader,false):
        cdda_exp?cdda_exp_file:cdda_cart?cdda_cart_file:cdda_reader_file;
    const char *const cdda_refused_problem=trial?cdda_trial_problem(trial->reader,true):
        cdda_exp?cdda_exp_refused:cdda_cart?cdda_cart_refused:cdda_reader_refused;
    if((!cdda || cdda_reader) && !ce_excerpt && !ce) {
        if(!close_reader(&files)) {problem="cannot close metadata reader";goto done;}
        kui_smash_launch_timing_phase(KUI_SMASH_UI_MODULE_LOAD);
#if KUI_VMU_GAME_CARDS
        if(!smash_collection)
#endif
            rr=kui_runtime_read(launch_package,package,log,cancel);
        if(rr!=KUI_RUNTIME_OK) {
            problem=cdda_reader?cdda_file_problem:
                native_dual?"Background module missing or unreadable; install the matching update":
                kui_runtime_result_name(rr);goto done;
        }
        if(trial && !cdda_reader_id_is(&package->info,trial->reader->build,trial->reader->bytes,trial->reader->crc)) {
            const char *runs=cdda_trial_runs_build(trial->reader,&package->info);
            if(!runs) {problem=cdda_refused_problem;goto done;}
            log("CD music C-L trial: its reader with runs, %s",runs);
        }
        kui_smash_launch_timing_phase(KUI_SMASH_UI_MODULE_VERIFY);
        kui_smash_launch_timing_metric(KUI_SMASH_UI_MODULE_CRC32,package->info.crc32);
        kui_smash_launch_timing_metric(KUI_SMASH_UI_MODULE_BYTES,package->info.payload_bytes);
        if(!layout_codec(package,ce,zso,codec)) {
            problem=cdda_reader?cdda_refused_problem:"unsupported game-launch package layout";goto done;
        }
#if KUI_VMU_GAME_CARDS
        if(native_standard) {
            if(!emulation_enabled || smash_collection) {
                enum kui_native_standard_module module=kui_native_standard_module_find(
                    package->data,package->info.payload_bytes);
                if(module==KUI_NATIVE_STANDARD_REFUSED) {
                    problem="physical Standard module capability missing or ambiguous; reinstall this update";goto done;
                }
                foreground_control=module==KUI_NATIVE_STANDARD_FOREGROUND;
                if(foreground_control) {
                    size_t at=0u;
                    if(kui_native_foreground_descriptor_find(package->data,package->info.payload_bytes,&at)!=1) {
                        problem="foreground control capability changed during preparation";goto done;
                    }
                    const uint8_t *cap=(const uint8_t *)package->data+at;
                    foreground_slots=le32(cap+20u);
                    vc2_late=le32(cap+28u)==KUI_NATIVE_FOREGROUND_CAP_VC2_LATE;
                    vc2_persist=le32(cap+28u)==KUI_NATIVE_FOREGROUND_CAP_VC2_PERSIST;
                }
#if KUI_PACK_ROUTE
                if(pack_way==PACK_ROUTE_READER && !foreground_control) {
                    problem="The file at the pack reader's path is not one that K-UI can use."
                        " Recopy KUI/apps/games/retail-native-foreground.kui";goto done;
                }
#endif
                if(foreground_control && patched) {
                    problem="foreground control requires RAM patches Off";goto done;
                }
            } else {
                standard_virtual_a2=smash_native?smash_native_seed_slot(package)!=SIZE_MAX:kui_native_vmu_standard_recognize(package,NULL);
                if(!standard_virtual_a2) {
                    problem="Standard virtual VMU module does not match this K-UI build; reinstall the update";goto done;
                }
            }
        }
#endif
        if(native_dual && kui_native_dual_descriptor_find(package->data,package->info.payload_bytes,NULL)!=1) {
            problem="native X/Y module capability missing or ambiguous; install the matching candidate";goto done;
        }
        if(native_dual && !(background_slots=native_background_map_slots(package))) {
            problem="unsupported native Background map capability";goto done;
        }
#if KUI_PACK_ROUTE
        /* This launch never stays on the combined reader: list what the
         * largest New reader holds. The one it takes is checked below. */
        if(native_dual && pack_route_new(pack_way))background_slots=KUI_NATIVE_MAP_STANDALONE_SLOTS;
#endif
        if(native_dual && !kui_native_background_module_matches(reader,package->data,package->info.payload_bytes)) {
            problem="Background module does not match the selected reader; reinstall the matching update";goto done;
        }
#if KUI_VMU_GAME_CARDS
        if(native_dual && !games_card_emulation_mode(package,emulation_enabled,&problem)) goto done;
#endif
        /* The CD music reader is admitted as the combined New module is, with
         * Virtual VMU Off, and has no in-game session controls to prepare. */
        if(cdda_reader && (cdda_cart || cdda_exp)) {
#if KUI_VMU_GAME_CARDS
            /* CART and Expendable share the title descriptor. Refuse swapped
             * files and bind this route to the reviewed Expendable payload. */
            const unsigned exp_reader=cdda_exp_reader(&package->info);
            if((exp_reader!=0u)!=cdda_exp || (cdda_exp && (exp_reader!=2u ||
               !kui_native_direct_tail_allowed(package->data,package->info.payload_bytes,true))) ||
               kui_native_dual_title_descriptor_find(package->data,package->info.payload_bytes,NULL)!=1 ||
               kui_native_session_descriptor_find(package->data,package->info.payload_bytes,NULL)!=0 ||
               !(background_slots=native_background_map_slots(package)) ||
               !kui_native_cart_module_matches(reader,package->data,package->info.payload_bytes) ||
               !games_card_emulation_mode_lease(package,false,&problem,KUI_NATIVE_DUAL_CART_LEASE_BYTES)) {
                problem=cdda_refused_problem;goto done;
            }
            cdda_reader_module=package->info;cdda_reader_admitted=true;
#else
            problem="VMU Off needs the matching toggle-capable Games UI and native module";goto done;
#endif
        } else if(cdda_reader) {
#if KUI_VMU_GAME_CARDS
            if(kui_native_dual_descriptor_find(package->data,package->info.payload_bytes,NULL)!=1 ||
               kui_native_session_descriptor_find(package->data,package->info.payload_bytes,NULL)!=0 ||
               !(background_slots=native_background_map_slots(package)) ||
               !kui_native_background_module_matches(reader,package->data,package->info.payload_bytes) ||
               !games_card_emulation_mode(package,false,&problem)) {problem=cdda_refused_problem;goto done;}
            cdda_reader_module=package->info;cdda_reader_admitted=true;
#else
            problem="VMU Off needs the matching toggle-capable Games UI and native module";goto done;
#endif
        }
    }
#if KUI_VMU_GAME_CARDS
    if(native_standard && !emulation_enabled &&
       !kui_native_physical_launch_valid(reader,map->storage_transport)) {
        problem="physical Standard module does not support this storage transport";goto done;
    }
    if(foreground_control && map->storage_transport!=KUI_STORAGE_SCI) {
        problem="foreground control needs SCI microSD";goto done;
    }
    if(standard_virtual_a2 && map->storage_transport!=KUI_STORAGE_SCI) {
        problem="paced Standard virtual VMU requires SCI microSD";goto done;
    }
#endif
    if(native_dual && (metadata.windows_ce || !metadata.native_gd ||
        image->format!=KUI_GAME_IMAGE_GDI || image->compressed || image->scrambled || image->cd_image)) {
        problem="native X/Y virtual-A2 testing requires a native GDI with original boot encoding";goto done;
    }
    if(cdda && !cdda_profile_supported(&metadata,image,map)) {problem=cdda_profile_refusal;goto done;}
    if(ce_excerpt) {
        if(map->storage_transport!=KUI_STORAGE_SCI || !metadata.windows_ce ||
           image->format!=KUI_GAME_IMAGE_GDI || image->cd_image || image->scrambled ||
           metadata.boot_bytes>KUI_RETAIL_EXEC_MAX_BYTES) {
            problem="Experimental WinCE CD music requires a WinCE GDI on SCI microSD";goto done;
        }
        uint8_t *kernel_sha=ce_kernel_sha;uint32_t kernel_crc=0u;
        uint64_t kernel_epoch=kui_media_mutation_epoch();
        kui_smash_launch_timing_phase(KUI_SMASH_UI_MDE_READ_HASH);
        log("Experimental CE CD music: checking the complete native kernel identity");
        r=extent_sha_crc(image,metadata.boot_lba,metadata.boot_bytes,kernel_sha,&kernel_crc);
        if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
        if(kernel_epoch==kui_media_mutation_epoch())
            ce_kernel_proof=(struct extent_crc_proof){image,kernel_epoch,
                metadata.boot_lba,metadata.boot_bytes,kernel_crc,true};
        music_profile=ce_music_runtime_profile(image,&metadata,kernel_sha);
        if(music_profile==KUI_WINCE_CDDA_NONE && ce_music_image_valid(image,&metadata)) {
            /* Another kernel of a sound group: its own module, if installed.
             * Its record, read with the module, names the sound profile. */
            ce_music_kernel_package(kernel_sha,ce_kernel_package);
            FRESULT installed=installed_module_status(ce_kernel_package);
            if(installed==FR_OK) ce_kernel_module=true;
            else if(installed!=FR_NO_FILE && installed!=FR_NO_PATH) {
                problem="cannot inspect the installed CD music module for this WinCE runtime";goto done;
            }
        }
        if(music_profile==KUI_WINCE_CDDA_NONE && !ce_kernel_module) {
            char hex[65];kui_hex(kernel_sha,32u,hex);
            log("CE music unsupported runtime: boot bytes=%u SHA256=%s",metadata.boot_bytes,hex);
            if(ce_kernel_package[0]) log("CE music: no %s installed",ce_kernel_package+2);
            problem="Experimental CD music: unrecognized WinCE runtime; turn CD music Off to launch";goto done;
        }
        if(ce_kernel_module) {
            launch_package=ce_kernel_package;
            log("CE CD music: this WinCE runtime's own module %s; experimental image / untested",
                ce_kernel_package+2);
        } else {
            log("CE CD music: %s native runtime; %s",kui_wince_cdda_disc(music_profile)->name,
                ce_music_profile(image,&metadata)==music_profile?"known disc layout":"experimental image / untested");
            launch_package=music_profile==KUI_WINCE_CDDA_WORMS_WORLD_PARTY?
                KUI_GAMES_RETAIL_CE_WWP_PACKAGE:music_profile==KUI_WINCE_CDDA_WORMS_ARMAGEDDON?
                KUI_GAMES_RETAIL_CE_WORMS_PACKAGE:music_profile==KUI_WINCE_CDDA_BUST_A_MOVE_4?
                KUI_GAMES_RETAIL_CE_BAM4_PACKAGE:KUI_GAMES_RETAIL_CE_EXCERPT_PACKAGE;
            log("CE CD music: %s profile",kui_wince_cdda_disc(music_profile)->name);
        }
        kui_smash_launch_timing_phase(KUI_SMASH_UI_PREPARE_OTHER);
    }
    /* The owner's IP/ISO metadata selects the executable. Titles and boot
     * filenames are not compatibility gates; native GD bytes stay verbatim. */
    if(ce) {
        /* The CE boot test: the boot file is a 2048-byte load prefix
         * followed by the kernel body. The stage checks the rest. */
        if(!metadata.windows_ce) {problem="the Windows CE boot test needs a Windows CE image";goto done;}
        /* Only the SCI resident is built CE-safe (see Makefile.dc). */
        if(map->storage_transport!=KUI_STORAGE_SCI) {problem="the Windows CE boot test needs SCI microSD";goto done;}
        if(metadata.boot_bytes<=KUI_CE_LOAD_PREFIX_BYTES) {
            problem="Windows CE boot file must be larger than its 2048-byte prefix";goto done;
        }
    } else {
        if(metadata.windows_ce) {problem="Windows CE game launching is not supported";goto done;}
        if(!metadata.native_gd && !metadata.native_cd) {problem="valid native IP peripheral flags required";goto done;}
        if((image->scrambled && !plain) || descramble) {
            if(!(map->flags & KUI_RETAIL_IMAGE_CD)) {problem="descrambling requires a CD image";goto done;}
            map->flags|=KUI_RETAIL_IMAGE_SCRAMBLED;
        }
    }
    if(metadata.boot_bytes<KUI_RETAIL_TRAMPOLINE_BYTES ||
        metadata.boot_bytes>KUI_RETAIL_EXEC_MAX_BYTES ||
        metadata.boot_bytes>KUI_RETAIL_IMAGE_BOOT_MAX) {
        problem="boot executable must be 128 bytes to 12 MiB";goto done;
    }
    if(metadata.boot_lba<map->session_lba+16u ||
        kui_game_image_check(image,map->session_lba,16,KUI_GAME_SECTOR_MODE1)!=KUI_GAME_OK) {
        problem="boot executable and full IP must be in the selected data session";goto done;
    }
    map->boot_lba=metadata.boot_lba;map->boot_bytes=metadata.boot_bytes;
    uint32_t patch_offsets[KUI_GAME_RAM_PATCHES_COUNT];
    if(!kui_game_ram_patches_plan(patches,map->boot_bytes,patch_offsets)) {
        problem="RAM patch target lies outside the selected boot executable";goto done;
    }
    for(unsigned i=0;i<KUI_GAME_RAM_PATCHES_COUNT;i++) if(patches->entries[i].enabled)
        applied_patches.entries[i]=(struct kui_game_ram_patch){
            KUI_GAME_RAM_PATCH_EXEC_ADDRESS+patch_offsets[i],patches->entries[i].value,true};
    snprintf(map->title,sizeof(map->title),"%.127s",metadata.title[0]?metadata.title:"Untitled game");
    snprintf(map->product,sizeof(map->product),"%s",metadata.product);
    snprintf(map->region,sizeof(map->region),"%s",metadata.region);
    snprintf(map->bootfile,sizeof(map->bootfile),"%s",metadata.bootfile);
    bool optional_virtual=emulation_enabled && !native_dual;
#if KUI_VMU_GAME_CARDS
    if(standard_virtual_a2 || smash_collection) optional_virtual=false;
#endif
    if(optional_virtual && (kui_vmu_launch_silver_candidate(map) || kui_vmu_launch_toy_candidate(map))) {
        bool silver=kui_vmu_launch_silver_candidate(map);
        const char *optional_path=silver?KUI_GAMES_RETAIL_VMU_SILVER_PACKAGE:KUI_GAMES_RETAIL_VMU_TOY_PACKAGE;
        FILINFO optional;char resolved[192];
        FRESULT present=kui_runtime_resolve_path(optional_path,resolved,sizeof(resolved))?
            f_stat(resolved,&optional):FR_INVALID_NAME;
        if(present!=FR_OK && present!=FR_NO_FILE && present!=FR_NO_PATH) {
            problem="cannot inspect optional virtual-card module; launch refused";goto done;
        }
        if(present==FR_OK) {vmu_package=optional_path;vmu_route=silver?KUI_VMU_LAUNCH_SILVER:KUI_VMU_LAUNCH_TOY;}
        if(vmu_package && (optional.fattrib&AM_DIR)) {
            problem="optional virtual-card module path is a directory; launch refused";goto done;
        }
        if(vmu_package && (requested_options || patched ||
           image->format!=KUI_GAME_IMAGE_GDI || image->compressed || image->scrambled ||
           metadata.windows_ce || map->storage_transport!=KUI_STORAGE_SCI)) {
            problem="Virtual card requires original GDI, SCI/Standard, Auto encoding, CD music and RAM patches Off";goto done;
        }
    }
    log("Retail boot: %.100s; product=%s version=%s region=%s",map->title,metadata.product,
        metadata.version,metadata.region);
    struct kui_game_audio_info audio_info;
    r=kui_game_image_audio_info(image,&audio_info);
    if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
    if(cdda && (audio_info.classification!=KUI_GAME_AUDIO_GD_HIGH_DENSITY ||
        !audio_info.candidate_tracks || audio_info.candidate_tracks>KUI_GAME_TRACK_MAX)) {
        problem="unsupported CDDA profile; no known playable high-density audio tracks";goto done;
    }
    if(!cdda && !ce_excerpt && audio_info.candidate_tracks)
        log("Retail warning: CD audio playback is unsupported (%u candidate tracks); commands are acknowledged silently, so music using them is absent",
            audio_info.candidate_tracks);
    else if(!cdda && !ce_excerpt && audio_info.classification==KUI_GAME_AUDIO_UNKNOWN)
        log("Retail audio: bare ISO/raw image has no original audio-track inventory; CD audio playback remains unsupported");
#if KUI_VMU_GAME_CARDS
    if(!smash_collection)
#endif
    {
        kui_smash_launch_timing_phase(KUI_SMASH_UI_IP_CHECK);
        r=extent_crc(image,map->session_lba,KUI_RETAIL_IP_BYTES,&map->ip_crc32,NULL);
    }
    if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
    if(ce && !ce_excerpt) {
        /* Armada's own disc, layout and kernel keep its legacy virtual VMU
         * module when that module is installed; every other game, and Armada
         * without it, uses the generic module. */
        if(reader==KUI_RETAIL_READER_ASYNC && map->ip_crc32==KUI_ARMADA_IP_CRC32 &&
           ce_music_profile(image,&metadata)==KUI_WINCE_CDDA_ARMADA) {
            uint8_t kernel_sha[32];uint32_t kernel_crc=0u;
            uint64_t kernel_epoch=kui_media_mutation_epoch();
            r=extent_sha_crc(image,metadata.boot_lba,metadata.boot_bytes,kernel_sha,&kernel_crc);
            if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
            if(kernel_epoch==kui_media_mutation_epoch())
                ce_kernel_proof=(struct extent_crc_proof){image,kernel_epoch,
                    metadata.boot_lba,metadata.boot_bytes,kernel_crc,true};
            if(kui_wince_cdda_kernel_profile(metadata.boot_bytes,kernel_sha)==KUI_WINCE_CDDA_ARMADA) {
                FRESULT legacy=installed_module_status(KUI_GAMES_RETAIL_CE_ARMADA_LEGACY_PACKAGE);
                if(legacy==FR_OK) launch_package=KUI_GAMES_RETAIL_CE_ARMADA_LEGACY_PACKAGE;
                else if(legacy!=FR_NO_FILE && legacy!=FR_NO_PATH) {
                    problem="cannot inspect installed Armada legacy virtual VMU module";goto done;
                }
            }
        }
        if(!close_reader(&files)) {problem="cannot close metadata reader";goto done;}
        kui_smash_launch_timing_phase(KUI_SMASH_UI_MODULE_LOAD);
        rr=read_ordinary_ce(&launch_package,package,log,cancel);
        if(rr!=KUI_RUNTIME_OK) {problem=kui_runtime_result_name(rr);goto done;}
        kui_smash_launch_timing_phase(KUI_SMASH_UI_MODULE_VERIFY);
        kui_smash_launch_timing_metric(KUI_SMASH_UI_MODULE_CRC32,package->info.crc32);
        kui_smash_launch_timing_metric(KUI_SMASH_UI_MODULE_BYTES,package->info.payload_bytes);
        if(!layout_codec(package,ce,zso,codec)) {problem="unsupported game-launch package layout";goto done;}
        if(!strcmp(launch_package,KUI_GAMES_RETAIL_CE_PACKAGE) &&
           !(background_slots=ce_background_map_slots(package))) {
            problem="unsupported ordinary Windows CE map descriptor";goto done;
        }
    }
    if(ce_excerpt) {
        if(!close_reader(&files)) {problem="cannot close metadata reader";goto done;}
        kui_smash_launch_timing_phase(KUI_SMASH_UI_MODULE_LOAD);
#if KUI_VMU_GAME_CARDS
        /* Armada's exact disc with the all-on module installed: the virtual
         * VMU setting chooses it, and its own dedicated test card. */
        if(music_profile==KUI_WINCE_CDDA_ARMADA && map->ip_crc32==KUI_ARMADA_IP_CRC32 &&
           ce_music_profile(image,&metadata)==KUI_WINCE_CDDA_ARMADA) {
            FRESULT installed=installed_module_status(KUI_GAMES_RETAIL_CE_ARMADA_ALL_ON_PACKAGE);
            if(installed==FR_OK) {
                bool virtual_vmu=false;
                if(!kui_vmu_emulation_settings_load(&virtual_vmu,log)) {
                    problem="cannot read the saved VMU emulation setting; check VMU tools";goto done;
                }
                if(virtual_vmu) {launch_package=KUI_GAMES_RETAIL_CE_ARMADA_ALL_ON_PACKAGE;all_on=true;}
            } else if(installed!=FR_NO_FILE && installed!=FR_NO_PATH) {
                problem="cannot inspect installed Armada all-on module";goto done;
            }
        }
#endif
        rr=kui_runtime_read(launch_package,package,log,cancel);
        if(rr!=KUI_RUNTIME_OK) {problem=kui_runtime_result_name(rr);goto done;}
        kui_smash_launch_timing_phase(KUI_SMASH_UI_MODULE_VERIFY);
        if(!layout(package,ce)) {
            problem="unsupported CE CD music package layout";
            log("Replace %s with the selected game-launch package",launch_package+2);goto done;
        }
        if(ce_kernel_module) {
            music_profile=ce_music_kernel_record(package,metadata.boot_bytes,ce_kernel_sha);
            if(music_profile==KUI_WINCE_CDDA_NONE) {
                problem="CD music module record does not name this WinCE runtime";
                log("Replace %s with the module built for this kernel",launch_package+2);goto done;
            }
            if(!(background_slots=ce_background_map_slots(package))) {
                problem="unsupported CD music module map descriptor";goto done;
            }
            char hex[65];kui_hex(ce_kernel_sha,32u,hex);
            snprintf(ce_kernel_label,sizeof(ce_kernel_label),"%s sound, kernel %.12s",
                kui_wince_cdda_disc(music_profile)->name,hex);
            log("CE CD music: %s",ce_kernel_label);
        }
        if(all_on) {
            const uint8_t *record=(const uint8_t *)package->data+KUI_CE_ARMADA_ALL_ON_RECORD_OFFSET;
            if(memcmp(record,"KUIAVM01",8u) || le32(record+8u)!=1u ||
               le32(record+12u)!=KUI_CE_ARMADA_ALL_ON_PROFILE_BYTES) {
                problem="Armada all-on module capability is missing or invalid";goto done;
            }
        }
        kui_smash_launch_timing_wince(source_path,KUI_BUILD_ID,metadata.product,all_on,
            package->info.crc32,package->info.payload_bytes);
        kui_smash_launch_timing_phase(KUI_SMASH_UI_PREPARE_OTHER);
    }
#if KUI_VMU_GAME_CARDS
    if(smash_native) {
        uint8_t menu_sha[32];uint32_t engine_lba=0u,engine_bytes=0u,dir_lba=0u,dir_bytes=0u,rom_lba=0u,rom_bytes=0u;
        if(image->format!=KUI_GAME_IMAGE_GDI || image->compressed || image->scrambled || image->cd_image ||
           map->storage_transport!=KUI_STORAGE_SCI || !kui_smash_native_child_candidate(&metadata) ||
           extent_sha_crc(image,metadata.boot_lba,metadata.boot_bytes,menu_sha,NULL)!=KUI_GAME_OK ||
           !kui_smash_native_child_menu_owner(map->ip_crc32,metadata.boot_bytes,menu_sha)) {
            problem="Smash Pack native test requires the exact verified original release";goto done;
        }
        if(kui_game_metadata_find(&metadata_ops,&metadata,"MDE_US.BIN",KUI_SMASH_NATIVE_ENGINE_BYTES,
           &engine_lba,&engine_bytes)!=KUI_GAME_METADATA_OK || engine_bytes!=KUI_SMASH_NATIVE_ENGINE_BYTES ||
           kui_game_metadata_find_directory(&metadata_ops,&metadata,kui_smash_native_child_folder(smash_child),
           &dir_lba,&dir_bytes)!=KUI_GAME_METADATA_OK) {
            problem="Smash Pack native engine or selected ROM directory is unavailable";goto done;
        }
        struct kui_game_metadata directory=metadata;directory.root_lba=dir_lba;directory.root_bytes=dir_bytes;
        uint32_t expected=smash_child==KUI_SMASH_NATIVE_CHILD_SHINING_FORCE?1572864u:786432u;
        if(kui_game_metadata_find(&metadata_ops,&directory,kui_smash_native_child_rom(smash_child),expected,
           &rom_lba,&rom_bytes)!=KUI_GAME_METADATA_OK || rom_bytes!=expected) {
            problem="selected Smash Pack RPG ROM has an unexpected file layout";goto done;
        }
        uint8_t header[2048];
        if(kui_game_image_read(image,rom_lba,1u,KUI_GAME_SECTOR_MODE1,header,sizeof(header))!=KUI_GAME_OK ||
           header[0x1b0]!='R' || header[0x1b1]!='A' || header[0x1b3]!=0x20u ||
           (header[0x1b2]!=0xf0u && header[0x1b2]!=0xf8u && header[0x1b2]!=0xe0u)) {
            problem="selected Smash Pack RPG ROM has no supported cartridge save header";goto done;
        }
        smash_native_boot_target(&metadata,map,engine_lba,engine_bytes);
        log("Smash Pack native test: %s; verified original menu, directory and cartridge header",kui_smash_native_child_name(smash_child));
    }
#endif
#if KUI_VMU_GAME_CARDS
    /* A reviewed pack disc (docs/pack-quake3-background-spec.md, 4.2): its
     * launcher starts more programs, which the combined New reader does not
     * outlive. With New (X) and Virtual VMU Off it takes the standalone one. */
    const struct kui_pack_disc *pack_disc=NULL;char pack_reader[KUI_PACK_HOOK_TEXT]="";
    if(native_dual && reader==KUI_RETAIL_READER_ASYNC && !emulation_enabled && !smash_native &&
       !smash_collection && !smash_native_menu) {
        const struct kui_pack_disc *row=kui_pack_disc_candidate(&metadata);
        if(row) {
            uint8_t launcher_sha[32];
            r=extent_sha_crc(image,metadata.boot_lba,metadata.boot_bytes,launcher_sha,NULL);
            if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
            if(kui_pack_disc_launcher(row,map->ip_crc32,launcher_sha))pack_disc=row;
            else log("Pack disc: this launcher is not the reviewed one; it starts as any game");
        }
    }
#endif
#if KUI_NATIVE_DIRECT_START
    /* Direct start (docs/cdda-f2-handover-spec.md, 5.3): with the CD music
     * reader, a reviewed launcher disc starts its game program in place of
     * its launcher. From here on the boot CRC, the record, the launch check
     * and the launch map all see the game program. */
    const struct kui_native_direct_start *direct=NULL;
    static const char direct_text_a[]="CD music starts this disc's game program in place of its launcher;"
        " RAM patches cannot follow. Turn the RAM patches off, or set CD music Off";
    static const char direct_text_b[]="This disc's game program is not the reviewed one, so CD music cannot"
        " start it. Set CD music Off";
    if(cdda_reader && !smash_native) {
        const struct kui_native_direct_start *row=kui_native_direct_start_candidate(&metadata);
        if(row) {
            uint8_t launcher_sha[32];
            r=extent_sha_crc(image,metadata.boot_lba,metadata.boot_bytes,launcher_sha,NULL);
            if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
            if(!kui_native_direct_start_launcher(row,map->ip_crc32,launcher_sha)) {
                log("CD music: this launcher is not the reviewed one; it starts as it is");
            } else {
                if(patched) {problem=direct_text_a;goto done;}
                /* A row's folder is searched as the root directory of a copied
                 * record (kui_game_metadata_find_directory). */
                struct kui_game_metadata folder,*where=&metadata;
                const char *in=row->folder?row->folder:"",*slash=row->folder?"/":"";
                if(row->folder) {
                    folder=metadata;where=&folder;
                    const enum kui_game_metadata_status folder_found=kui_game_metadata_find_directory(&metadata_ops,
                        &metadata,row->folder,&folder.root_lba,&folder.root_bytes);
                    if(folder_found!=KUI_GAME_METADATA_OK) {
                        log("CD music: the folder %s is not in the root directory as reviewed (%s)",row->folder,
                            kui_game_metadata_status_text(folder_found));
                        problem=direct_text_b;goto done;
                    }
                }
                uint32_t target_lba=0u,target_bytes=0u;
                const enum kui_game_metadata_status found=kui_game_metadata_find(&metadata_ops,where,
                    row->target,row->target_bytes,&target_lba,&target_bytes);
                if(found!=KUI_GAME_METADATA_OK || strlen(row->target)>=sizeof(metadata.bootfile)) {
                    log("CD music: %s is not in the %s%s as reviewed (%s)",row->target,
                        row->folder?"folder ":"root directory",in,kui_game_metadata_status_text(found));
                    problem=direct_text_b;goto done;
                }
                if(target_bytes!=row->target_bytes) {
                    log("CD music: %s%s%s has %u bytes, not the reviewed %u",in,slash,row->target,target_bytes,
                        row->target_bytes);
                    problem=direct_text_b;goto done;
                }
                if(target_lba<map->session_lba+16u) {
                    log("CD music: %s%s%s lies before the data session's program area",in,slash,row->target);
                    problem=direct_text_b;goto done;
                }
                /* As smash_native_boot_target: every byte after the name is zero. */
                metadata.boot_lba=map->boot_lba=target_lba;metadata.boot_bytes=map->boot_bytes=target_bytes;
                memset(metadata.bootfile,0,sizeof(metadata.bootfile));
                memset(map->bootfile,0,sizeof(map->bootfile));
                memcpy(metadata.bootfile,row->target,strlen(row->target));
                memcpy(map->bootfile,row->target,strlen(row->target));
                direct=row;
                log("CD music: this disc's launcher is skipped; starting %s%s%s",in,slash,row->target);
            }
        }
    }
#endif
#if KUI_NATIVE_SHORT_START
    /* Short start (docs/cdda-4-wheel-thunder-study.md, section 5): with the
     * CD music reader, a reviewed boot file starts without the unused bytes
     * at its end. From here on the boot CRC, the record, the launch check and
     * the launch map all see the program alone, from the same sector. */
    const struct kui_native_short_start *shorter=NULL;
    static const char short_text[]="This disc's game program is not the reviewed one, so CD music cannot"
        " start it. Set CD music Off";
    if(cdda_reader && !smash_native && !patched
#if KUI_NATIVE_DIRECT_START
       && !direct
#endif
      ) {
        shorter=kui_native_short_start_candidate(&metadata,map->ip_crc32);
        if(shorter) {
            metadata.boot_bytes=map->boot_bytes=shorter->program_bytes;
            log("CD music: this disc's program starts without its unused last %u bytes",
                shorter->file_bytes-shorter->program_bytes);
        }
    }
#endif
    r=kui_game_image_check(image,map->boot_lba,(map->boot_bytes+2047u)/2048u,KUI_GAME_SECTOR_MODE1);
    if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
    const uint32_t boot_end=map->boot_lba+(map->boot_bytes+2047u)/2048u;
    bool cooked_boot=false;
    for(unsigned i=0;i<image->count;i++)
        if(image->tracks[i].sector_bytes==KUI_GAME_DATA_BYTES &&
            image->tracks[i].start_lba<boot_end && image->tracks[i].end_lba>map->boot_lba)
            cooked_boot=true;
    const bool required_boot_crc=patched || cdda || cooked_boot || vmu_package || image->format!=KUI_GAME_IMAGE_GDI;
    const bool need_boot_crc=reporting || required_boot_crc;
    /* Standard cache-bearing VMU modules also read the full source for SHA
     * and SDK preflight. Reuse that read's exact-byte CRC as X/Y already do.
     * An absent/incomplete source proof still takes the full CRC fallback;
     * one-sector I/O and the detached checksum checks remain unchanged. */
    const bool standard_cache_source=reader==KUI_RETAIL_READER_STANDARD &&
        native_cache_source_eligible(image,map,!ce && metadata.native_gd,
            requested_options,patched,package,false) &&
        kui_vmu_native_cache_seed_find(package->data,package->info.payload_bytes)!=SIZE_MAX;
    const bool defer_boot_crc=need_boot_crc && (native_dual || cdda_reader || standard_cache_source);
    if(need_boot_crc) {
        map->flags|=KUI_RETAIL_IMAGE_BOOT_CRC;
        if(!defer_boot_crc) {
            log("Retail boot: checking exact executable CRC before detached launch");
            uint32_t failed=map->boot_lba;
#if KUI_VMU_GAME_CARDS
            if(smash_collection)map->boot_crc32=smash_menu_crc;
            else
#endif
            /* Toy Commander's or MDK2's CD music binding may have read these
             * bytes already, as the CE kernel check may: one read either way. */
            if(!extent_crc_proof_take(&cdda_binding_proof,image,map->boot_lba,map->boot_bytes,&map->boot_crc32)) {
                if(!extent_crc_proof_take(&ce_kernel_proof,image,map->boot_lba,map->boot_bytes,&map->boot_crc32))
                    r=extent_crc(image,map->boot_lba,map->boot_bytes,&map->boot_crc32,&failed);
            }
            if(r==KUI_GAME_MODE) log_bad_sector(image,failed,log);
            if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
            log("Retail boot: executable CRC32=%08x",map->boot_crc32);
        }
    }
    if(!close_reader(&files)) {problem="cannot close image reader";goto done;}
    const struct kui_volume volume=*kui_media_volume();
    if(!volume.count || (uint64_t)volume.start+volume.count>UINT32_MAX) {problem="invalid partition bounds";goto done;}
    map->partition_start=volume.start;map->partition_end=(uint64_t)volume.start+volume.count;
    map->card_sectors=map->partition_end; /* detached stage checks actual capacity */
    kui_smash_launch_timing_phase(KUI_SMASH_UI_TRACK_MAP);
    log("Retail boot: mapping %u tracks",image->count);
    bool background=reader!=KUI_RETAIL_READER_STANDARD,audio=true;
    if(background && map->storage_transport!=KUI_STORAGE_SCI) {
        log("Retail boot: the background reader needs SCI microSD; using the standard reader");
        background=false;
    }
    enum map_result mapped=MAP_FULL;
    const unsigned cdda_capacity=kui_games_cdda_mapping_capacity(image,map);
    struct map_stats cdda_stats={0};
    if(zso) {
        /* map_track operates on physical file blocks here, never on decoded
         * sector geometry. Restore the one logical ISO track afterwards. */
        struct kui_game_image_track source=image->tracks[0];
        source.start_lba=0;source.end_lba=(uint32_t)(((uint64_t)image->zso.file_bytes+511u)/512u);
        source.sector_bytes=512u;source.file_offset=0;source.file_bytes=image->zso.file_bytes;
        mapped=map_track(&files,&fs,&volume,&source,map,0,KUI_RETAIL_ZSO_SLOTS,true,NULL);
        struct kui_retail_track *track=&map->slots[0].track;
        track->start_lba=image->tracks[0].start_lba;track->end_lba=image->tracks[0].end_lba;
        track->control=4u|KUI_RETAIL_TRACK_COOKED;track->first_extent=1;
    } else if(cdda && !cdda_reader) {
        /* CDDA requires every audio file. Capacity belongs to the selected
         * executable adapter; the Toy payload still has its original limit. */
        log("CDDA map capacity: %u slots (%u available for file extents)",
            cdda_capacity,cdda_capacity>image->count?cdda_capacity-image->count:0u);
        mapped=map_cdda_tracks(&files,&fs,&volume,image,map,cdda_capacity,&cdda_stats);
        if(cdda_stats.complete)
            log("CDDA complete map: %u tracks need %u file extents, %u slots; largest T%02u has %u extents",
                image->count,cdda_stats.required_extents,cdda_stats.required_slots,
                cdda_stats.largest_track,cdda_stats.max_track_extents);
        else
            log("CDDA mapping incomplete at T%02u: %s; CLMT reported %u words (limit %u), %u extents counted",
                cdda_stats.bad_track,map_reason_name(cdda_stats.reason),
                cdda_stats.link_map_words,CDDA_LINK_MAP_MAX_WORDS,cdda_stats.required_extents);
    } else if(background) {
        static char refusal[128];
        const uint32_t slots=background_slots;
        if(ce && slots<=image->count) {
            snprintf(refusal,sizeof(refusal),"Windows CE background map has %u slots for %u tracks and their data extents",
                (unsigned)slots,(unsigned)image->count);
            problem=refusal;goto done;
        }
        mapped=map_tracks(&files,&fs,&volume,image,map,slots,silent?MAP_NO_AUDIO:0u,&audio);
        if(mapped==MAP_FULL) {
            if(ce || native_dual || cdda_reader) {
                problem=background_map_refusal(ce?"Windows CE background":cdda_reader?"CD music reader":"Background",slots,
                    cdda_reader && !silent,&files,&fs,&volume,image,map,log);
                goto done;
            }
            log("Retail boot: the map needs more than the background reader's %u slots; using the standard reader",
                KUI_RETAIL_ASYNC_SLOTS);
            background=false;
        }
    }
    if(!zso && !cdda && !background && mapped!=MAP_FAILED) {
        uint32_t capacity=LEGACY_MAP_SLOTS;
        unsigned music_track=0u;
#if KUI_VMU_GAME_CARDS
        if(smash_native_menu)music_track=KUI_SMASH_MENU_MUSIC_TRACK;
        capacity=(smash_native || smash_native_menu)?48u:
            foreground_control?foreground_slots:kui_native_standard_map_capacity(false);
#endif
        /* The menu of Smash Pack plays one track (docs/smash-menu-music-spec.md). */
        mapped=map_tracks(&files,&fs,&volume,image,map,capacity,music_track,&audio);
    }
    if(mapped!=MAP_OK) {
        if(cdda && !cdda_reader && mapped==MAP_FULL) {
            log("CDDA map requires %u slots (%u file extents); this adapter holds %u",
                cdda_stats.required_slots,cdda_stats.required_extents,cdda_capacity);
            problem="CDDA track map exceeds this adapter's capacity";
        } else if(cdda && !cdda_reader) {
            problem=map_reason_name(cdda_stats.reason);
        } else if(zso) problem=mapped==MAP_FULL?
            "ZSO compressed file exceeds 31 physical extents; defragment or use offline import":
            "ZSO physical file map failed: changed file, I/O or bounds";
#if KUI_VMU_GAME_CARDS
        else if(foreground_control)problem=mapped==MAP_FULL?
            "foreground control track map exceeds the selected module capacity":
            "foreground control track map failed: changed file, I/O or bounds";
#endif
        else problem=mapped==MAP_FULL?"track files too fragmented for the launch map (160 slots)":
            "track map failed: changed file, I/O or bounds";
        goto done;
    }
    for(unsigned i=0;i<image->count;i++) if(map->slots[i].track.extent_count)
    {
        log("Retail map T%02u: %u-byte sectors, %u extents",image->tracks[i].number,
            image->tracks[i].sector_bytes,map->slots[i].track.extent_count);
    }
    kui_smash_launch_timing_phase(KUI_SMASH_UI_PREPARE_OTHER);
    /* CD music Off would take the installed New module, whose map is not
     * larger (64 slots as shipped): only Background loading Off as well
     * starts a game this map cannot hold. */
    if(!audio && cdda_reader && !silent) {
        /* In one piece each, this disc's files would fit: name the file to
         * copy again. Written while the old one still stands, it cannot land
         * in the same places. Else no copy of the disc fits this reader. */
        problem=2u*image->count<=background_slots?
            background_map_refusal("CD music reader",background_slots,true,&files,&fs,&volume,image,map,log):
            "This CD music reader's map cannot hold this game's audio files."
            " Set CD music Off and Background loading Off";goto done;
    }
    if(!audio && !silent)
        log("Retail boot: audio tracks listed without their files to fit %u tracks; their sectors cannot be read",
            image->count);
    if(background) {
        map->reader=reader;
        if(ce) log("Retail boot reader: background SCI stream (test, Windows CE interrupts)");
        else if(cdda_reader)log("Retail boot reader: CD music reader, New (X), physical VMUs");
        else if(native_dual)log("Retail boot reader: %s with virtual %s; SDK families are checked at startup",
            reader==KUI_RETAIL_READER_ASYNC?"New background (X)":"Legacy background (Y)",dual_a1?"A1":"A2");
        else log("Retail boot reader: background SCI stream (test, %s)",
            reader==KUI_RETAIL_READER_ASYNC_EAGER?"25 blocks per call":"20 blocks per call");
    }
#if KUI_VMU_GAME_CARDS
    if(foreground_control) {
        if(!kui_native_foreground_manifest_valid(map)) {
            problem="foreground control needs a plain SCI Standard map with at most64 slots";goto done;
        }
        log("Foreground control selected: %s; physical VMUs, no SDK callbacks",launch_package);
    }
#endif
    if(cdda && !cdda_reader) {
        enum kui_games_cdda_profile profile=kui_games_cdda_compatible_profile(image,map);
        const char *package_path=kui_games_cdda_package(profile);
        if(!package_path) {
            log("Native CD music: boot bytes=%u CRC32=%08x; no compatible executable binding",map->boot_bytes,map->boot_crc32);
            problem="Experimental CD music: unrecognized native runtime; turn CD music Off to launch";goto done;
        }
        struct kui_runtime_image candidate={0};
        rr=kui_runtime_read(package_path,&candidate,log,cancel);
        /* Old exact native modules were delivered separately. An absent old
         * file may use the newly built checked compatibility adapter. Never
         * hide corruption, cancellation or a read error with a fallback. */
        if(rr==KUI_RUNTIME_IO && !kui_games_cdda_is_experimental(profile)) {
            FILINFO old_info;char resolved[192];
            FRESULT exists=kui_runtime_resolve_path(package_path,resolved,sizeof(resolved))?
                f_stat(resolved,&old_info):FR_INVALID_NAME;
            enum kui_games_cdda_profile fallback=kui_games_cdda_package_fallback(profile,
                exists==FR_NO_FILE || exists==FR_NO_PATH);
            if(fallback!=profile) {
                profile=fallback;
                package_path=kui_games_cdda_package(profile);
                log("CD music: exact module absent; selecting Experimental checked native adapter");
                rr=kui_runtime_read(package_path,&candidate,log,cancel);
            }
        }
        if(rr!=KUI_RUNTIME_OK) {problem=kui_runtime_result_name(rr);goto done;}
        if(!layout(&candidate,false) || !kui_games_cdda_package_admit(profile,&candidate)) {
            kui_runtime_free(&candidate);
            problem="CDDA package identity or layout mismatch; reinstall the selected package";goto done;
        }
        /* Publish only the verified allocation; failures never expose a
         * partial replacement or silently use the ordinary loader. */
        kui_runtime_free(package);*package=candidate;launch_package=package_path;
        log("CDDA launch: %s %s %s binding; executable SHA, driver and hook guards remain mandatory",
            kui_games_cdda_is_experimental(profile)?"experimental":"known-disc",
            profile==KUI_GAMES_CDDA_MDK2_RAW || profile==KUI_GAMES_CDDA_MDK2_RAW_COMPAT?"MDK2":"Toy Commander",
            profile==KUI_GAMES_CDDA_TOY_COOKED || profile==KUI_GAMES_CDDA_TOY_COOKED_COMPAT?"cooked DATA":"raw GDI");
    }
    if(ce_excerpt) {
        size_t stream_seed=armada_stream_seed_find(package,music_profile);
        struct kui_retail_manifest *full=NULL;
        if(stream_seed!=SIZE_MAX) {
            kui_smash_launch_timing_phase(KUI_SMASH_UI_TRACK_MAP);
            full=malloc(sizeof(*full));
            if(!full) {problem="not enough memory for the complete CE audio map";goto done;}
            *full=*map;full->reader=KUI_RETAIL_READER_STANDARD;
            struct map_stats stats;
            enum map_result complete=map_cdda_tracks(&files,&fs,&volume,image,full,
                KUI_RETAIL_MANIFEST_SLOTS,&stats);
            bool admitted=complete==MAP_OK && stats.complete &&
                armada_stream_seed_fill(package,stream_seed,full,music_profile,
                    ce_kernel_module?metadata.boot_bytes:kui_wince_cdda_disc(music_profile)->kernel_bytes,log);
            kui_smash_launch_timing_phase(KUI_SMASH_UI_PREPARE_OTHER);
            if(!admitted) {
                log("CE audio map: %u slots required; %s",stats.required_slots,
                    complete==MAP_FULL?"mapping capacity exceeded":map_reason_name(stats.reason));
                kui_smash_launch_timing_phase(KUI_SMASH_UI_PREPARE_OTHER);
                free(full);problem="complete CE audio source map is unavailable";goto done;
            }
        } else if(all_on) {
            problem="Armada all-on module has no complete CD music seed";goto done;
        } else if(ce_kernel_module || music_profile!=KUI_WINCE_CDDA_ARMADA || !armada_excerpt_seed(package,image,log)) {
            problem="CE music seed is missing, invalid, stopped or unreadable";goto done;
        }
#if KUI_VMU_GAME_CARDS
        if(all_on) {
            /* The all-on route's card is its own test card, never Armada's
             * product card: the complete map's copy carries the card's key.
             * Every file of the image stays out of the card's placement. */
            kui_smash_launch_timing_phase(KUI_SMASH_UI_CARD);
            memset(full->product,0,sizeof(full->product));memcpy(full->product,"KUIARMCD",9u);
            bool carded=close_reader(&files);
            if(!carded) problem="cannot close image reader";
            else carded=games_card_prepare_selected(full,package,&fs,NULL,&problem,log,cancel);
            if(carded) log("Armada all-on: CD music and dedicated virtual A2 test card");
            kui_smash_launch_timing_phase(KUI_SMASH_UI_PREPARE_OTHER);
            free(full);
            if(!carded) goto done;
            full=NULL;
        }
#endif
        free(full);
    }
    if(vmu_package) {
        struct kui_runtime_image candidate={0};
        rr=kui_runtime_read(vmu_package,&candidate,log,cancel);
        if(rr!=KUI_RUNTIME_OK) {
            problem="optional virtual-card module is unreadable or corrupt; launch refused";goto done;
        }
        bool valid=layout(&candidate,false) &&
            candidate.info.payload_bytes>=KUI_VMU_LAUNCH_CAP_OFFSET+KUI_VMU_LAUNCH_CAP_BYTES &&
            kui_vmu_launch_package_route(map,requested_options,
                image->format==KUI_GAME_IMAGE_GDI && !image->compressed && !image->scrambled,
                patched,true,(const uint8_t *)candidate.data+KUI_VMU_LAUNCH_CAP_OFFSET,
                KUI_VMU_LAUNCH_CAP_BYTES)==vmu_route;
        if(!valid) {
            kui_runtime_free(&candidate);
            problem="virtual-card module capability or exact game mapping refused; reinstall a matching module";goto done;
        }
        kui_runtime_free(package);*package=candidate;
        launch_package=vmu_package;
        log("Virtual card: separate persistent A1 module selected; startup will show its card path");
    }
    struct native_cache_source_proof source_proof={0};bool standalone_candidate=false;
    /* A saved mapping is only a candidate, not source identity. Native GDI
     * launches with an optional CRC, or a mandatory cooked-source CRC, may
     * send a unique candidate directly to the unchanged stage. That stage
     * reads the source, proves its extent, hashes its own bytes and rebinds
     * live ownership; a different image causes normal fresh discovery.
     * Cooked sources retain their mandatory fresh GUI CRC. Patch/CDDA/special-
     * module CRC and Smash's full SHA owner proof retain fresh preflight.
     * No cached digest enters source_proof. */
    const bool hint_allowed=emulation_enabled &&
        (!required_boot_crc || (cooked_boot && !patched && !cdda && !vmu_package)) &&
        !smash_native &&
#if KUI_VMU_GAME_CARDS
        !smash_collection &&
#endif
        kui_native_session_descriptor_find(package->data,package->info.payload_bytes,NULL)==0 &&
        native_cache_source_eligible(image,map,!ce && metadata.native_gd,
            requested_options,patched,package,native_dual);
    bool indexed_hint=false;
    enum native_cache_result cache=hint_allowed?
        native_cache_hint_prepare(map,native_dual,package,files.root,source_path,&indexed_hint,log,cancel):NATIVE_CACHE_SKIPPED;
    const bool mapping_hint=cache==NATIVE_CACHE_READY;
    bool optional_crc_to_stage=false;
    if(mapping_hint) {
        kui_smash_launch_timing_metric(KUI_SMASH_UI_MDE_BYTES,map->boot_bytes);
        kui_smash_launch_timing_metric(KUI_SMASH_UI_CACHE_HIT,1u);
    }
#if KUI_VMU_GAME_CARDS
    /* The check is for the combined reader, which a pack disc does not use. */
    if(pack_disc)standalone_candidate=true;
    else
#endif
    if(cache==NATIVE_CACHE_SKIPPED) {
        bool ordinary_reader=(native_dual || native_standard || cdda_reader) && !smash_native && !vmu_package;
#if KUI_VMU_GAME_CARDS
        ordinary_reader=ordinary_reader && !smash_collection;
#endif
#if KUI_PACK_ROUTE
        native_cache_standalone_only=pack_route_new(pack_way);
#endif
        cache=native_cache_prepare_repeat(image,map,!ce && metadata.native_gd,
            cdda_reader?KUI_RETAIL_READER_ASYNC:requested_options,patched,package,files.root,emulation_enabled,log,cancel,
            defer_boot_crc?&source_proof:NULL,(native_dual || cdda_reader)?&standalone_candidate:NULL,
            ordinary_reader?&pending_repeat:NULL);
#if KUI_PACK_ROUTE
        native_cache_standalone_only=false;
        if(pack_route_new(pack_way) && cache!=NATIVE_CACHE_CANCELLED && !standalone_candidate) {
            log("Pack disc: the New reader does not know its first program");
            *pack_route=pack_route_foreground(PACK_ROUTE_AS_SET,log);
            prepare_again=true;goto done;
        }
#endif
    }
#if KUI_NATIVE_DIRECT_START
    /* The game's hash: the record's read of the program filled source_proof.
     * Before any other refusal. */
    if(direct && source_proof.complete &&
       !kui_native_direct_start_target(direct,map->boot_bytes,source_proof.sha256)) {
        log("CD music: %s is not the reviewed program",direct->target);
        problem=direct_text_b;goto done;
    }
#endif
#if KUI_NATIVE_SHORT_START
    /* The shortened program's hash, from the same read of the program. */
    if(shorter && source_proof.complete &&
       !kui_native_short_start_program(shorter,map->boot_bytes,source_proof.sha256)) {
        log("CD music: the shortened program is not the reviewed one");
        problem=short_text;goto done;
    }
#endif
    /* A C-L trial reader runs only its listed pressing, checked whole. */
    if(trial && cache!=NATIVE_CACHE_CANCELLED) {
        if(source_proof.complete && (source_proof.crc32!=trial->crc ||
           memcmp(source_proof.sha256,trial->sha256,32u))) {
            /* A VGA companion gives way to the selected image first. */
            if(silent && !*selected_vga) {*pack_route=LAUNCH_AS_SET;prepare_again=true;}
            problem="This copy's program is not the one its CD music reader was made for."
                " Set CD music Off to play it";goto done;
        }
        if(!source_proof.complete || cache!=NATIVE_CACHE_READY) {
            problem="K-UI could not check this game's whole program for CD music."
                " Try again, or set CD music Off";goto done;
        }
    }
    /* The Expendable reader runs only its two programs, checked whole: their
     * whole-file SHA-256 is pinned by the direct-tail rows the check needs. */
    if(cdda_exp && cache!=NATIVE_CACHE_CANCELLED) {
        if(source_proof.complete && !kui_native_exp_lease_program(metadata.boot_bytes,source_proof.crc32)) {
            problem="Expendable reader: game checksum mismatch. Check the original disc revision.";goto done;
        }
        if(!source_proof.complete || cache!=NATIVE_CACHE_READY) {
            problem="Expendable reader: SDK check incomplete. Check the source and free memory.";goto done;
        }
    }
    if(smash_native && (cache!=NATIVE_CACHE_READY || !source_proof.complete ||
       source_proof.crc32!=KUI_SMASH_NATIVE_ENGINE_CRC32 ||
       !kui_smash_native_child_engine_owner(map->boot_bytes,source_proof.sha256))) {
        problem="Smash Pack native engine identity or guarded SDK mapping refused";goto done;
    }
    /* No standalone fallback with CD music: that reader has no player. Its
     * file is only looked for, never opened, to name the setting. */
    if(cdda_reader) {
        bool standalone_installed=false;
        if(standalone_candidate && cache!=NATIVE_CACHE_READY && cache!=NATIVE_CACHE_CANCELLED) {
            FILINFO optional;char resolved[192];
            FRESULT present=kui_runtime_resolve_path(KUI_GAMES_RETAIL_NATIVE_STANDALONE_PACKAGE,
                resolved,sizeof(resolved))?f_stat(resolved,&optional):FR_INVALID_NAME;
            if(present!=FR_OK && present!=FR_NO_FILE && present!=FR_NO_PATH) {
                problem="cannot inspect the standalone New module; launch refused";goto done;
            }
            standalone_installed=present==FR_OK;
        }
        const char *cdda_refused=native_cache_cdda_refusal(cache,standalone_candidate,standalone_installed);
        if(cdda_refused) {problem=cdda_refused;goto done;}
#if KUI_NATIVE_DIRECT_START
        /* A direct start never goes on without the game's hash. */
        if(direct && !source_proof.complete) {
            log("CD music: %s was not hashed in full",direct->target);
            problem=direct_text_b;goto done;
        }
#endif
#if KUI_NATIVE_SHORT_START
        /* Nor does a short start. */
        if(shorter && !source_proof.complete) {
            log("CD music: the shortened program was not hashed in full");
            problem=short_text;goto done;
        }
#endif
    }
    if(cache==NATIVE_CACHE_CANCELLED) {
        problem="cancelled during native executable mapping";goto done;
    }
    if(cache==NATIVE_CACHE_READER_TOO_OLD && (emulation_enabled || !standalone_candidate)) {
        problem="Install the updated Background reader for this game's SDK";goto done;
    }
    if(cache==NATIVE_CACHE_POOL_OVERLAP) {
        if(emulation_enabled || reader!=KUI_RETAIL_READER_ASYNC) {
            problem="SDK pool overlaps the game. Standalone New requires New (X) and Virtual VMU Off";goto done;
        }
        if(!standalone_candidate) {
            problem="SDK pool overlaps the game and the standalone New reader cannot admit this executable";goto done;
        }
    }
    /* The combined module is not offered and the reader-only module cannot
     * take the launch: the refusal names the setting that starts the game. */
    const char *refused=standalone_candidate?NULL:native_cache_refusal(cache,emulation_enabled,false,false);
    if(refused) {problem=refused;goto done;}
    /* New only: the combined module would refuse this executable, which has
     * the SDK SCI family. An installed reader-only module runs it instead;
     * without one the launcher says what to install or set. (An arena that
     * needs the compact module is still left to the stage.) */
    bool native_standalone=false;
    if(standalone_candidate) {
        FILINFO optional;
        char resolved[192];
        const char *standalone_path=KUI_GAMES_RETAIL_NATIVE_STANDALONE_PACKAGE;
#if KUI_PACK_ROUTE
        if(pack_way==PACK_ROUTE_PACK_NEW)standalone_path=KUI_GAMES_RETAIL_PACK_NEW_PACKAGE;
#endif
        FRESULT present=kui_runtime_resolve_path(standalone_path,
            resolved,sizeof(resolved))?f_stat(resolved,&optional):FR_INVALID_NAME;
        if(present!=FR_OK && present!=FR_NO_FILE && present!=FR_NO_PATH) {
            problem="cannot inspect the standalone New module; launch refused";goto done;
        }
        if(present!=FR_OK && cache==NATIVE_CACHE_POOL_OVERLAP) {
            problem="SDK pool overlaps the game. Install the standalone New reader for Virtual VMU Off";goto done;
        }
        if(present!=FR_OK && cache==NATIVE_CACHE_READER_TOO_OLD) {
            problem="Install the updated Background or standalone New reader for this game";goto done;
        }
#if KUI_VMU_GAME_CARDS
        if(present!=FR_OK && pack_disc) {
            problem="This disc starts more programs after its launcher." NATIVE_CACHE_SET_INSTALL;goto done;
        }
#endif
        refused=native_cache_refusal(cache,emulation_enabled,true,present==FR_OK);
        if(refused) {problem=refused;goto done;}
        if(present==FR_OK) {
            struct kui_runtime_image candidate={0};
            rr=(optional.fattrib&AM_DIR)?KUI_RUNTIME_IO:
                kui_runtime_read(standalone_path,&candidate,log,cancel);
            if(rr!=KUI_RUNTIME_OK || !layout(&candidate,false) ||
               kui_native_standalone_descriptor_find(candidate.data,candidate.info.payload_bytes,NULL)!=1) {
                kui_runtime_free(&candidate);
                problem="standalone New module unreadable or capability missing; reinstall it";goto done;
            }
            background_slots=native_background_map_slots(&candidate);
            if(!background_slots) {
                kui_runtime_free(&candidate);problem="unsupported standalone New map capability";goto done;
            }
            /* The selected standalone reader can have a smaller map than
             * the dual reader. Reuse the normal all-tracks/data-only retry. */
            if(map->track_count+map->extent_count>background_slots) {
                enum map_result remapped=map_tracks(&files,&fs,&volume,image,map,background_slots,0u,&audio);
                if(remapped!=MAP_OK) {
                    kui_runtime_free(&candidate);
                    problem=remapped==MAP_FULL?
                        background_map_refusal("Standalone New",background_slots,false,&files,&fs,&volume,image,map,log):
                        "standalone New track map failed: changed file, I/O or bounds";
                    goto done;
                }
                if(!audio)log("Standalone New map: kept all track numbers with audio sectors unmapped");
            }
            kui_runtime_free(package);*package=candidate;
            launch_package=standalone_path;native_standalone=true;
#if KUI_VMU_GAME_CARDS
            if(pack_disc)log("New reader: this disc starts %u more programs; using standalone New without virtual VMU",
                (unsigned)pack_disc->program_count);
            else
#endif
#if KUI_PACK_ROUTE
            if(pack_route_new(pack_way))log("New reader: a pack disc; using standalone New without virtual VMU");
            else
#endif
            log("New reader: virtual-A2 module cannot admit this executable; using standalone New without virtual VMU");
            log("Standalone New supports gameplay without recording a stream survey");
        }
    }
    /* A fresh cooked full proof already supplied its CRC in one source pass.
     * Do not add an optional alias write that would invalidate that proof
     * and force a second pass; a later advisory hit can publish the alias. */
    if(cache==NATIVE_CACHE_READY && hint_allowed && !indexed_hint &&
       (!required_boot_crc || mapping_hint)) {
        uint64_t alias_epoch=kui_media_mutation_epoch();
        bool published=native_cache_alias_publish(source_path,map,native_dual,package,files.root,cancel);
        if(alias_epoch!=kui_media_mutation_epoch()) {
            /* A successful advisory index write cannot preserve a GUI source
             * receipt. Raw report-only CRC has the same stage authority as
             * an advisory hit; do not reread the complete source merely for
             * that optional report field. Failed publication keeps fallback. */
            optional_crc_to_stage=published && source_proof.complete && !required_boot_crc;
            source_proof=(struct native_cache_source_proof){0};
        }
    }
    /* All module replacements are complete. Preserve the checked source
     * envelope identity before card, map and session bytes are personalized;
     * the final launch report must not describe the discarded dual reader. */
    const struct kui_runtime_info source_module=package->info;
    if(native_standalone)kui_smash_launch_timing_native(source_path,KUI_BUILD_ID,metadata.product,
        "Background New (X), no virtual VMU",false,source_module.crc32,source_module.payload_bytes);
    kui_smash_launch_timing_source_module(launch_package,source_module.build,
        source_module.crc32,source_module.payload_bytes);
#if KUI_VMU_GAME_CARDS
    if(standard_virtual_a2) {
        char product[12];
        if(cache!=NATIVE_CACHE_READY || !kui_vmu_game_card_key(map->product,product)) {
            problem="Standard virtual VMU needs a supported native game and current game card; installed card fallback is disabled";goto done;
        }
    }
    const bool virtual_a2=emulation_enabled &&
        ((native_dual && !native_standalone && cache==NATIVE_CACHE_READY) || standard_virtual_a2);
    /* Verified collection adapters bind their own shared KUIVC2TEST card.
     * An outer-menu MK-51146 native-card assignment cannot divert that card. */
    if(!smash_collection &&
       !games_card_route(map,emulation_enabled,virtual_a2,native_standalone,&problem,cancel)) goto done;
    /* The virtual-A2 module will run this game: hand it the game's own card.
     * Its raw ownership scan unmounts FatFs, so no image file stays open. */
    if(virtual_a2) {
        kui_smash_launch_timing_phase(KUI_SMASH_UI_CARD);
        if(!close_reader(&files)) {problem="cannot close image reader";goto done;}
        bool prepared=smash_native?smash_native_card_prepare(map,package,&fs,&problem,log,cancel):
            selection && selection->selected?
            games_card_prepare_selected(map,package,&fs,selection,&problem,log,cancel):
            games_card_prepare(map,package,&fs,&problem,log,cancel);
        if(!prepared) goto done;
    }
    if(!emulation_enabled && native_dual && !native_standalone)
        log("Virtual A2 Off: physical VMUs pass through; the full reader cache remains reserved");
#else
    (void)cache;(void)selection;
#endif
    if((mapping_hint || optional_crc_to_stage) && !required_boot_crc) {
        /* This flag existed only for reporting in this branch. Never copy
         * an old CRC into a fresh manifest or claim a completed source read. */
        map->flags&=~KUI_RETAIL_IMAGE_BOOT_CRC;
        log(mapping_hint?"Native mapping hint: executable identity will be freshly checked by the detached stage":
            "Native mapping index published: optional executable identity will be freshly checked by the detached stage");
    } else if(defer_boot_crc) {
        if(source_proof.complete || source_proof.crc_known)map->boot_crc32=source_proof.crc32;
        else {
            log("Retail boot: checking exact executable CRC after native preflight skipped");
            uint32_t failed=map->boot_lba;
            r=extent_crc(image,map->boot_lba,map->boot_bytes,&map->boot_crc32,&failed);
            if(r==KUI_GAME_MODE) log_bad_sector(image,failed,log);
            if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
        }
        log("Retail boot: executable CRC32=%08x",map->boot_crc32);
    }
    if(!close_reader(&files)) {problem="cannot close reader before preparing in-game controls";goto done;}
    kui_smash_launch_timing_phase(KUI_SMASH_UI_SESSION_PREPARE);
    if(!ce && !cdda && !ce_excerpt && !zso &&
       !kui_native_session_prepare(&fs,&volume,path,session,map,metadata.version,package,&problem,log,cancel))goto done;
#if KUI_VMU_GAME_CARDS
    if(smash_native_menu) {
        if(!smash_menu_capsule_prepare(&files,image,&metadata_ops,&metadata,map,&fs,&volume,
            package->info.build,package,&problem,log,cancel))goto done;
    }
    kui_smash_launch_timing_phase(KUI_SMASH_UI_REPORT_CLEANUP);
    if(smash_native && !smash_native_seed_fill(package,smash_child,&problem))goto done;
    if(vc2_late && !vc2_ce_vmu_late_prepare(&fs,&volume,package,&problem,log,cancel))goto done;
    if(vc2_persist && !vc2_ce_vmu_persist_prepare_launch(&fs,&volume,map,package,&problem,log,cancel))goto done;
    if(pack_disc && native_standalone) {
        pack_hook_prepare(&files,image,pack_disc,&metadata_ops,&metadata,map,background_slots,&fs,&volume,pack_reader,log);
        if(stopped(&files)) {problem="cancelled before retail handoff";goto done;}
    }
#endif
    if(zso) {
        zso_map=malloc(sizeof(*zso_map));
        if(!zso_map) {problem="not enough memory for ZSO launch map";goto done;}
        zso_map->manifest=*map;zso_map->zso=image->zso;
        r=kui_retail_zso_manifest_encode(zso_map,(uint8_t *)package->data+KUI_RETAIL_MAP_OFFSET);
    } else r=kui_retail_manifest_encode_capacity(map,(uint8_t *)package->data+KUI_RETAIL_MAP_OFFSET,background_slots);
    if(r!=KUI_GAME_OK) {problem=kui_game_result_name(r);goto done;}
    if(!fill_ram_patches(package,&applied_patches,map->boot_bytes)) {
        problem="RAM patches need a matching ordinary native loader; reinstall the game-launch package";goto done;
    }
    if(patched) log("RAM patches: validated one-time writes inside %u executable bytes",map->boot_bytes);
    /* Track names are sibling components. Keeping all source files outside
     * the report directory also excludes FAT short-name aliases of either
     * report filename, without guessing which spelling refers to a file. */
    kui_smash_launch_timing_report_allowed(report_safe);
    if(reporting && !report_safe)
        log("Launch report skipped: selected image shares the reserved report directory");
    if(reporting && report_safe && !stopped(&files)) {
#if KUI_VMU_GAME_CARDS
        char smash_profile[64];
        snprintf(smash_profile,sizeof(smash_profile),"Smash Pack menu: track 39 %s%s",
            map->slots[KUI_SMASH_MENU_MUSIC_TRACK-1u].track.extent_count?"mapped":"not mapped",smash_vc2_music_note);
#endif
        struct kui_game_launch_report report={
            .version=KUI_VERSION,.build_id=KUI_BUILD_ID,.image_path=source_path,
            .reader=silent?"CD music reader, silent (chosen by K-UI)":
                cdda_reader?"CD music reader, New (X)":native_standalone?"Background New (X), no virtual VMU":
                native_dual?(map->reader==KUI_RETAIL_READER_ASYNC?"Background New (X)":"Background Legacy (Y)"):
                map->reader==KUI_RETAIL_READER_ASYNC?"Background":
                map->reader==KUI_RETAIL_READER_ASYNC_EAGER?"Background (more work)":"Standard",
            .storage=map->storage_transport==KUI_STORAGE_SCIF?"SCIF microSD":
                map->storage_transport==KUI_STORAGE_SCI?"SCI microSD":"IDE / CF",
            .encoding=ce?"Windows CE prefix + body":(map->flags&KUI_RETAIL_IMAGE_SCRAMBLED)?"Scrambled (decode)":"Plain",
            .cdda=(cdda && !silent) || ce_excerpt,.cdda_profile=silent?"Off":
#if KUI_VMU_GAME_CARDS
                smash_native_menu?smash_profile:
#endif
                all_on?"Armada CD music + virtual A2":
                ce_kernel_module?ce_kernel_label:ce_excerpt?kui_wince_cdda_disc(music_profile)->name:
                cdda_reader?"CD music reader":cdda_adapter_kept?"Native admitted profile (New (X) chosen)":
                cdda?"Native admitted profile":"Off",.package_path=launch_package,
            .module_build=source_module.build,.module_crc32=source_module.crc32,
            .module_bytes=source_module.payload_bytes,
            .product=map->product,.title=map->title,.bootfile=map->bootfile,
            .ip_crc32=map->ip_crc32,.ip_bytes=KUI_RETAIL_IP_BYTES,
            .executable_crc32=map->boot_crc32,.executable_bytes=map->boot_bytes,.patches=&applied_patches};
#if KUI_VMU_GAME_CARDS
        if(pack_reader[0])report.reader=pack_reader;
#if KUI_PACK_ROUTE
        else if(pack_route_new(pack_way))report.reader="Background New (X) for a pack disc (chosen by K-UI)";
        else if(pack_way==PACK_ROUTE_READER)report.reader="Pack reader (chosen by K-UI)";
#endif
#endif
        if(!kui_game_launch_report_save(&report,log,cancel))
            log("Launch report unavailable; continuing without a new saved report");
    }
    if(cdda_reader_admitted)
        log("%s %s CRC32 %08X %u bytes",cdda_exp?"Expendable lease reader":cdda_cart?"CART lease reader":"CD music reader",cdda_reader_module.build,
            (unsigned)cdda_reader_module.crc32,(unsigned)cdda_reader_module.payload_bytes);
    log("%s prepared: %u tracks, %u extents; IP CRC32=%08x, %s=%u bytes checked at load",
        ce_excerpt?(all_on?"Armada all-on":"Windows CE CD music"):ce?"Windows CE boot test":"Retail boot",
        map->track_count,map->extent_count,map->ip_crc32,map->bootfile,map->boot_bytes);
    cdda_reader_admitted=false; /* named above */
    *selected_vga=false; /* Never retry a published preparation on cleanup failure. */
    ok=true;
done:
    kui_smash_launch_timing_phase(KUI_SMASH_UI_FILE_CLEANUP);
    if(kui_vmu_launch_history_end)kui_vmu_launch_history_end();
    if(!close_reader(&files)) {ok=false;problem="cannot close image reader";}
    /* All launch checks have consumed the fresh source receipt. This optional
     * write is staged only for launches without virtual-card ownership. */
    if(pending_repeat && ok && !stopped(&files) && native_repeat_session_safe(session))
        native_repeat_publish(pending_repeat,log,cancel);
    free(pending_repeat);
    native_cache_cart_route=native_cache_exp_route=false;
#if defined(KUI_NATIVE_B1_ARENA) && KUI_NATIVE_B1_ARENA
    native_cache_b1_route=false;
#endif
#if defined(KUI_NATIVE_PD202) && KUI_NATIVE_PD202
    native_cache_pd202_route=false;
#endif
#if defined(KUI_NATIVE_EARLY_ROWS) && KUI_NATIVE_EARLY_ROWS
    native_cache_early_rows_route=false;
#endif
    if(f_mount(NULL,"0:",0)!=FR_OK) {ok=false;problem="cannot release filesystem";}
    kui_sd_disconnect();free(zso_map);free(gdi);free(image);free(map);
    if(stopped(&files)) {ok=false;problem="cancelled before retail handoff";}
    if(!ok) {
        if(silent)problem=refusal_silent(problem);
        if(cdda_reader_admitted)
            log("%s %s CRC32 %08X %u bytes",cdda_exp?"Expendable lease reader":cdda_cart?"CART lease reader":"CD music reader",cdda_reader_module.build,
                (unsigned)cdda_reader_module.crc32,(unsigned)cdda_reader_module.payload_bytes);
        kui_runtime_free(package);
        if(!prepare_again || stopped(&files)) {
            log("Retail boot: %s",problem);
            snprintf(last_refusal,sizeof(last_refusal),"%s",problem);
        }
    }
    return ok;
}

static bool prepare_launch(const char *path,uint32_t reader,const struct kui_game_ram_patches *patches,
    const struct kui_vmu_game_selection *selection,const struct kui_native_session_request *session,
    bool reporting,struct kui_runtime_image *package,kui_log_fn log,kui_cancel_fn cancel,unsigned smash_child) {
    bool used=false;unsigned route=0u;
    bool ok=prepare_source(path,reader,patches,selection,session,reporting,package,log,cancel,smash_child,true,&used,&route);
    /* Once more with the chosen reader, and once more again where it was New
     * and New does not know the program, or where the game's own CD music
     * reader was not made for this copy. */
    const uint32_t asked=reader;
    for(unsigned tried=0u;!ok && route!=tried && package && log && cancel && !cancel();) {
        tried=route;
        reader=route==LAUNCH_SILENT?KUI_RETAIL_READER_ASYNC|KUI_GAMES_RETAIL_CDDA:asked;
#if KUI_PACK_ROUTE
        if(route<LAUNCH_SILENT)reader=pack_route_options(route,asked);
#endif
        ok=prepare_source(path,reader,patches,selection,session,reporting,package,log,cancel,smash_child,true,&used,&route);
    }
    if(ok)return true;
    if(!used || cancel())return false;
    log("VGA companion could not be prepared; starting the selected image");
    return prepare_source(path,reader,patches,selection,session,reporting,package,log,cancel,smash_child,false,&used,&route);
}

bool kui_games_retail_prepare_reader(const char *path,uint32_t reader,
    struct kui_runtime_image *image,kui_log_fn log,kui_cancel_fn cancelled) {
    return prepare_launch(path,reader,NULL,NULL,NULL,false,image,log,cancelled,KUI_SMASH_NATIVE_CHILD_NONE);
}
bool kui_games_retail_prepare_launch(const char *path,uint32_t reader,
    const struct kui_game_ram_patches *patches,struct kui_runtime_image *image,
    kui_log_fn log,kui_cancel_fn cancelled) {
    return prepare_launch(path,reader,patches,NULL,NULL,true,image,log,cancelled,KUI_SMASH_NATIVE_CHILD_NONE);
}
bool kui_games_retail_prepare_launch_card(const char *path,uint32_t reader,
    const struct kui_game_ram_patches *patches,const struct kui_vmu_game_selection *selection,
    struct kui_runtime_image *image,kui_log_fn log,kui_cancel_fn cancelled) {
    return prepare_launch(path,reader,patches,selection,NULL,true,image,log,cancelled,KUI_SMASH_NATIVE_CHILD_NONE);
}
bool kui_games_retail_prepare_launch_session_card(const char *path,uint32_t reader,
    const struct kui_game_ram_patches *patches,const struct kui_vmu_game_selection *selection,
    const struct kui_native_session_request *session,struct kui_runtime_image *image,
    kui_log_fn log,kui_cancel_fn cancelled) {
    return prepare_launch(path,reader,patches,selection,session,true,image,log,cancelled,KUI_SMASH_NATIVE_CHILD_NONE);
}

bool kui_games_smash_native_prepare(unsigned child,const char *path,uint32_t reader,
    const struct kui_game_ram_patches *patches,const struct kui_vmu_game_selection *selection,
    const struct kui_native_session_request *session,struct kui_runtime_image *image,
    kui_log_fn log,kui_cancel_fn cancelled) {
    return prepare_launch(path,reader,patches,selection,session,true,image,log,cancelled,child);
}
bool kui_games_retail_check_launch(const char *path,uint32_t reader,
    const struct kui_game_ram_patches *patches,kui_log_fn log,kui_cancel_fn cancelled) {
    return kui_games_retail_check_launch_card(path,reader,patches,NULL,log,cancelled);
}
bool kui_games_retail_check_launch_card(const char *path,uint32_t reader,
    const struct kui_game_ram_patches *patches,const struct kui_vmu_game_selection *selection,
    kui_log_fn log,kui_cancel_fn cancelled) {
    struct kui_runtime_image staged={0};
    bool ok=kui_games_retail_prepare_launch_card(path,reader,patches,selection,&staged,log,cancelled);
    kui_runtime_free(&staged);
    if(ok && cancelled && cancelled())ok=false;
    if(ok && log)log("Executable check passed; staged package released without handoff");
    return ok;
}
